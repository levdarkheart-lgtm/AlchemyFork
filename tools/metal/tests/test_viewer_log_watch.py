import argparse
import importlib.util
import io
import json
import os
from pathlib import Path
import sys
import tempfile
import unittest
from unittest import mock

TOOLS = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('viewer_log_watch', TOOLS / 'viewer_log_watch.py')
watcher = importlib.util.module_from_spec(spec)
with mock.patch.object(sys, 'path', [str(TOOLS), *sys.path]):
    spec.loader.exec_module(watcher)


def line(message, severity='WARNING', source='newview/test.cpp(10) work'):
    return f'2026-12-03T15:00:00Z {severity} #Test# {source} : {message}\n'.encode()


def lighting_census(values='3960/3960/0/3960/0/0/0/0'):
    return ('Native main lighting render-pass: requested/prepared/owner_excluded/encoded/'
            'structural_declined/failed_after_prefix/serial_failed/inputs_missing=' + values
            + ', decline_reason(scope/diagnostic/inputs/preflight)=0/0/0/0, points/projectors=0/0,'
              ' scope=cumulative_owner_acceptance_not_gpu_completion_or_fps')


class CensusTests(unittest.TestCase):
    def census(self, proof=True):
        return watcher.Census({'matches_audited_source': proof})

    def test_findings_include_info_errors_fatal_and_preserve_warning_totals(self):
        census = self.census()
        events = [census.consume(line(message, severity, source), 0, number)
                  for number, (message, severity, source) in enumerate([
                      ('Native display exactness withheld', 'INFO', 'newview/pipeline.cpp(1) render'),
                      ('Metal command buffer failed', 'INFO', 'newview/pipeline.cpp(2) complete'),
                      ('unexpected', 'ERROR', 'newview/test.cpp(3) work'),
                      ('unexpected', 'FATAL', 'newview/test.cpp(4) work'),
                      ('ordinary warning', 'WARNING', 'newview/test.cpp(5) work')])]
        self.assertTrue(all(events))
        self.assertEqual('render_withheld_or_retained', events[0]['family']['category'])
        self.assertEqual('critical', events[1]['family']['attention'])
        self.assertEqual({'INFO': 2, 'ERROR': 1, 'FATAL': 1, 'WARNING': 1}, dict(census.severities))
        self.assertTrue(census.crash_indicated)

    def test_zero_main_lighting_failure_census_is_context(self):
        census = self.census()
        event = census.consume(line(lighting_census(), 'INFO', 'newview/pipeline.cpp(3496) render'), 0, 1)
        self.assertEqual('main_lighting_census', event['family']['category'])
        self.assertEqual('context', event['family']['attention'])
        self.assertEqual(0, event['evidence']['reported_counters']['failed_after_prefix'])
        self.assertEqual(3960, event['evidence']['reported_counters']['encoded'])

    def test_main_lighting_reported_failures_are_actionable_numeric_evidence(self):
        for index, name in [(5, 'failed_after_prefix'), (6, 'serial_failed')]:
            values = [3960, 3960, 0, 3960, 0, 0, 0, 0]
            values[index] = 2
            event = self.census().consume(line(lighting_census('/'.join(map(str, values))), 'INFO',
                                              'newview/pipeline.cpp(3496) render'), 0, 1)
            self.assertEqual('main_lighting_reported_failures', event['family']['category'])
            self.assertEqual('critical', event['family']['attention'])
            self.assertEqual([name], event['evidence']['nonzero_failure_counters'])
            self.assertIn('not_gpu_completion', event['evidence']['counter_scope'])

    def test_main_lighting_missing_inputs_are_distinct_from_structural_fallback(self):
        missing = self.census().consume(line(lighting_census('4/3/0/3/0/0/0/1'), 'INFO',
                                            'newview/pipeline.cpp(3496) render'), 0, 1)
        self.assertEqual('main_lighting_inputs_missing', missing['family']['category'])
        self.assertEqual('review', missing['family']['attention'])
        fallback = self.census().consume(line(lighting_census('4/4/0/4/2/0/0/0'), 'INFO',
                                             'newview/pipeline.cpp(3496) render'), 0, 1)
        self.assertEqual('context', fallback['family']['attention'])

    def test_census_rule_preserves_real_failures_errors_and_unknown_warnings(self):
        for severity in ('ERROR', 'FATAL'):
            event = self.census().consume(line(lighting_census(), severity, 'newview/pipeline.cpp(3496) render'), 0, 1)
            self.assertEqual('critical', event['family']['attention'])
        failed = self.census().consume(line('Native main lighting render-pass failed after prefix', 'INFO',
                                           'newview/pipeline.cpp(3496) render'), 0, 1)
        self.assertEqual('render_execution_failure', failed['family']['category'])
        warning = self.census().consume(line('unrecognized renderer condition'), 0, 1)
        self.assertEqual('WARNING', warning['family']['severity'])
        self.assertEqual('review', warning['family']['attention'])

    def test_endpoints_are_context_only_and_generic_timeout_is_never_hidden(self):
        census = self.census()
        private_url = 'https://private.example/cap/aaaaaaaa-bbbb-cccc-dddd-eeeeeeeeeeee'
        census.consume(line("coro with  url '" + private_url, 'INFO', 'newview/lleventpoll.cpp(127) start'), 0, 1)
        core = census.consume(line('HTTP request 0x123 failed (Easy_28)', source='llcorehttp/_httppolicy.cpp(458) stageAfterCompletion'), 0, 2)
        context = census.consume(line("Possible failure [Easy_28] cannot POST url '" + private_url + "' because Timeout was reached", 'INFO', 'llmessage/llcorehttputil.cpp(289) onCompleted'), 0, 3)
        self.assertEqual('http_timeout_unattributed', core['family']['category'])
        self.assertEqual('event_poll_timeout_context', context['family']['category'])
        self.assertTrue(context['evidence']['exact_event_poll_endpoint_seen'])
        self.assertFalse(context['evidence']['expected_no_events_proven'])
        warned = census.consume(line("Possible failure [Easy_28] cannot POST url '" + private_url + "'", 'WARNING', 'llmessage/llcorehttputil.cpp(289) onCompleted'), 0, 4)
        self.assertEqual('http_timeout_unattributed', warned['family']['category'])
        self.assertNotIn('evidence', warned)
        public = json.dumps([core, context, census.summary()])
        self.assertNotIn('private.example', public)
        self.assertNotIn('aaaaaaaa', public)
        self.assertEqual(2, census.severities['WARNING'])

    def test_consumer_no_events_source_context_does_not_prove_binary_expectedness(self):
        for proof in (True, False):
            census = self.census(proof)
            event = census.consume(line('No events, from: private-address status: 28', 'DEBUG', 'newview/lleventpoll.cpp(225) eventPollCoro'), 0, 1)
            self.assertFalse(event['evidence']['expected_no_events_proven'])
            self.assertEqual(proof, event['evidence']['audited_consumer_branch_source_matches'])
            self.assertNotIn('private-address', json.dumps(event))
        event = census.consume(line('received event poll with no events or id key; status200 contentnull', source='newview/lleventpoll.cpp(303) eventPollCoro'), 0, 2)
        self.assertEqual('event_poll_warning', event['family']['category'])
        self.assertNotIn('evidence', event)
        self.assertEqual('review', event['family']['attention'])

    def test_goodbye_must_be_exact_viewer_cleanup_marker(self):
        census = self.census()
        census.consume(line('Goodbye!', 'INFO'), 0, 1)
        self.assertFalse(census.goodbye)
        census.consume(line('Goodbye!', 'INFO', 'newview/llappviewer.cpp(1) cleanup'), 0, 2)
        self.assertTrue(census.goodbye)

    def test_no_sensitive_message_is_stored_in_structured_output(self):
        census = self.census()
        event = census.consume(line('private-avatar /Users/account/profile token=secret https://cap.example/id'), 0, 1)
        output = json.dumps([event, census.summary()])
        for value in ('private-avatar', '/Users', 'secret', 'cap.example'):
            self.assertNotIn(value, output)


class FollowTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.log = self.root / 'viewer.log'
        self.output = self.root / 'private'
        self.output.mkdir()
        self.events = []
        self.census = watcher.Census({'matches_audited_source': False})
        self.follow = watcher.Follower(self.log, self.output, self.census, self.events.append)
        self.addCleanup(self.follow.close)

    def test_initial_scan_and_partial_utf8_append_are_lossless_without_duplicates(self):
        payload = line('café')
        split = payload.index('é'.encode()) + 1
        self.log.write_bytes(payload[:split])
        self.follow.pump()
        self.assertEqual(0, self.census.lines)
        with self.log.open('ab') as stream:
            stream.write(payload[split:] + line('next'))
        self.follow.pump(); self.follow.pump()
        self.assertEqual(2, self.census.lines)
        self.assertEqual(0, self.census.invalid_utf8_lines)
        self.assertEqual(payload + line('next'), (self.output / 'raw-000.log').read_bytes())
        self.assertEqual(0o600, (self.output / 'raw-000.log').stat().st_mode & 0o777)

    def test_rotation_retains_old_and_new_inputs(self):
        first, second = line('first'), line('second', 'ERROR')
        self.log.write_bytes(first); self.follow.pump()
        self.log.rename(self.root / 'old.log'); self.log.write_bytes(second)
        self.follow.pump(); self.follow.pump()
        self.assertEqual(first, (self.output / 'raw-000.log').read_bytes())
        self.assertEqual(second, (self.output / 'raw-001.log').read_bytes())
        self.assertEqual({'WARNING': 1, 'ERROR': 1}, dict(self.census.severities))
        self.assertTrue(any(event['kind'] == 'input_discontinuity' for event in self.events))

    def test_same_inode_rewrite_that_grows_past_old_eof_is_detected_before_read(self):
        self.log.write_bytes(line('old')); self.follow.pump()
        replacement = line('new long message ' + 'x' * 100)
        self.log.write_bytes(replacement); self.follow.pump()
        self.assertEqual(replacement, (self.output / 'raw-001.log').read_bytes())
        self.assertEqual(2, self.census.severities['WARNING'])

    def test_initial_missing_file_waits_and_final_unterminated_line_is_counted(self):
        self.assertEqual(0, self.follow.pump())
        self.log.write_bytes(line('unterminated').rstrip(b'\n'))
        self.follow.pump(); self.follow.close()
        self.assertEqual(1, self.census.severities['WARNING'])


class WatchLifecycleTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.binary = self.root / 'viewer'; self.binary.write_text('fixture identity only')
        self.log = self.root / 'viewer.log'
        self.args = argparse.Namespace(log=str(self.log), binary=str(self.binary), pid=42,
                                       output_dir=str(self.root / 'watch'), poll_seconds=0.1, source_root=self.root)
        self.alive = {'state': 'running', 'process_token': 'start-one', 'binary_path': str(self.binary.resolve())}

    def run_watch(self, states, stopped=lambda: False):
        calls = iter(states)
        current = states[-1]
        def probe(pid):
            nonlocal current
            current = next(calls, current)
            return current
        ticks = iter(index * 0.6 for index in range(100))
        with mock.patch('sys.stdout', new=io.StringIO()), mock.patch.object(watcher.session.os, 'kill') as kill:
            report = watcher.watch(self.args, probe=probe, sleep=lambda _: None,
                                   monotonic=lambda: next(ticks), stopped=stopped)
            kill.assert_not_called()
        return report

    def test_normal_quit_requires_marker_and_actual_process_departure(self):
        self.log.write_bytes(line('Goodbye!', 'INFO', 'newview/llappviewer.cpp(1) cleanup'))
        report = self.run_watch([self.alive, {'state': 'absent'}])
        self.assertEqual('normal_quit_observed', report['outcome'])
        self.assertEqual(0o700, Path(self.args.output_dir).stat().st_mode & 0o777)
        self.assertEqual(0o600, (Path(self.args.output_dir) / 'summary.json').stat().st_mode & 0o777)

    def test_exit_without_marker_is_not_an_asserted_crash(self):
        self.log.write_bytes(line('ordinary warning'))
        report = self.run_watch([self.alive, {'state': 'absent'}])
        self.assertEqual('exit_without_safe_quit_marker_crash_unproved', report['outcome'])

    def test_fatal_plus_departure_is_reported_as_crash_indication(self):
        self.log.write_bytes(line('fatal failure', 'FATAL'))
        report = self.run_watch([self.alive, {'state': 'absent'}])
        self.assertEqual('crash_or_fatal_indicated', report['outcome'])

    def test_pid_reuse_and_stopping_watcher_do_not_close_viewer(self):
        self.log.write_bytes(line('Goodbye!', 'INFO', 'newview/llappviewer.cpp(1) cleanup'))
        report = self.run_watch([self.alive, {**self.alive, 'process_token': 'start-two'}])
        self.assertEqual('pid_identity_changed', report['outcome'])
        self.args.output_dir = str(self.root / 'second-watch')
        report = self.run_watch([self.alive], stopped=lambda: True)
        self.assertEqual('watcher_stopped_viewer_not_signalled', report['outcome'])

    def test_wrong_initial_executable_and_existing_output_fail_closed(self):
        with self.assertRaises(ValueError):
            self.run_watch([{**self.alive, 'binary_path': '/another/viewer'}])
        self.assertFalse(Path(self.args.output_dir).exists())
        Path(self.args.output_dir).mkdir()
        with self.assertRaises(FileExistsError):
            self.run_watch([self.alive], stopped=lambda: True)

    def test_rotation_first_seen_in_final_drain_is_fully_consumed(self):
        self.log.write_bytes(line('initial warning'))
        replacement = line('late error', 'ERROR') + line('Goodbye!', 'INFO', 'newview/llappviewer.cpp(1) cleanup')
        calls = 0
        def probe(pid):
            nonlocal calls
            calls += 1
            if calls == 1:
                return self.alive
            if calls == 3:
                self.log.rename(self.root / 'old.log')
                self.log.write_bytes(replacement)
            return {'state': 'absent'}
        ticks = iter(index * 0.6 for index in range(100))
        with mock.patch('sys.stdout', new=io.StringIO()):
            report = watcher.watch(self.args, probe=probe, sleep=lambda _: None,
                                   monotonic=lambda: next(ticks))
        self.assertEqual(1, report['severity_counts'].get('ERROR', 0))
        self.assertTrue(report['safe_quit_marker_seen'])
        self.assertEqual(replacement, (Path(self.args.output_dir) / 'raw-001.log').read_bytes())
        self.assertEqual(len(replacement), report['segments'][1]['bytes'])

    def test_absence_grace_restarts_when_exact_identity_returns(self):
        self.log.write_bytes(line('initial warning'))
        calls = 0
        def probe(pid):
            nonlocal calls
            calls += 1
            return self.alive if calls in (1, 3) else {'state': 'absent'}
        ticks = iter(index * 0.6 for index in range(100))
        with mock.patch('sys.stdout', new=io.StringIO()):
            watcher.watch(self.args, probe=probe, sleep=lambda _: None,
                          monotonic=lambda: next(ticks))
        self.assertGreaterEqual(calls, 5)


if __name__ == '__main__':
    unittest.main()
