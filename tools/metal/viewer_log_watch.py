#!/usr/bin/env python3
"""Read-only viewer log watcher. Never launches, signals, or closes the viewer.

Scan from byte zero, then follow appends/rotation until the exact process exits.
All input bytes are retained privately; structured findings contain code locations
and fixed categories, not raw messages. Log evidence is not a rendering/FPS pass.
"""
from __future__ import annotations

import argparse
from collections import Counter
import hashlib
import json
import math
import os
from pathlib import Path
import re
import signal
import subprocess
import time

import viewer_session as session


LINE = re.compile(r'^(?P<utc>\d{4}-\d\d-\d\dT\S+)\s+'
                  r'(?P<level>DEBUG|INFO|WARNING|WARN|ERROR|FATAL)\s+(?P<prefix>.*?) : (?P<message>.*)$')
LOCATION = re.compile(r'(?P<file>(?:[\w.-]+/)*[\w.-]+\.(?:cpp|mm|h|py))\((?P<line>\d+)\)\s+'
                      r'(?P<function>[\w:~<>,.*&() =-]+)$')
SIMPLE = re.compile(r'^(?P<level>FATAL|ERROR|WARNING|WARN|INFO|DEBUG)\s*:\s*(?P<message>.*)$')
INTERESTING = re.compile(r'\b(fail(?:ed|ure)?|withheld|incomplete|discarded|rejected|unavailable|warming|'
                         r'fallback|retains? the previous)\b', re.I)
RENDER_FAILURE = re.compile(r'command.?buffer.*(?:fail|error)|MTLCommandBufferError|'
                            r'(?:failed to (?:create|encode|submit)|shader validation error).*'
                            r'(?:Metal|pipeline|shader)|native.*(?:capture|render).*failed', re.I)
CRASH = re.compile(r'\b(?:SIGSEGV|SIGBUS|SIGABRT|EXC_BAD_ACCESS|EXC_CRASH)\b|'
                   r'^(?:Exception Type|Termination Reason|Crashed Thread):')
AUDITED_EVENTPOLL_SHA256 = "a1f1cb55f8553a50c0888c062f4d70ef474a789ec0b45fbdaba81841a4370357"
MAIN_LIGHTING_FIELDS = ('requested', 'prepared', 'owner_excluded', 'encoded',
                        'structural_declined', 'failed_after_prefix', 'serial_failed', 'inputs_missing')
MAIN_LIGHTING_PREFIX = 'Native main lighting render-pass: ' + '/'.join(MAIN_LIGHTING_FIELDS) + '='


def main_lighting_counters(message):
    values = message[len(MAIN_LIGHTING_PREFIX):].split(',', 1)[0]
    if not re.fullmatch(r'[0-9]+(?:/[0-9]+){7}', values):
        return None
    return dict(zip(MAIN_LIGHTING_FIELDS, map(int, values.split('/'))))


def now():
    return session.utc_now().isoformat()


def contract(source_root):
    path = Path(source_root) / 'indra/newview/lleventpoll.cpp'
    try:
        digest = hashlib.sha256(path.read_bytes()).hexdigest()
    except OSError:
        digest = None
    return {'eventpoll_source_sha256': digest,
            'matches_audited_source': digest == AUDITED_EVENTPOLL_SHA256,
            'binary_source_match_proven_by_watcher': False}


def process_identity(pid):
    """Existing kernel-path/start-token helpers; no argv or signal probe."""
    try:
        token = session.process_token(pid)
    except subprocess.CalledProcessError as error:
        if error.returncode == 1:
            return {'state': 'absent'}
        return {'state': 'unavailable'}
    except (OSError, subprocess.SubprocessError, session.QAError):
        return {'state': 'unavailable'}
    executable = session.process_executable(pid)
    if not executable:
        return {'state': 'unavailable'}
    return {'state': 'running', 'process_token': token, 'binary_path': os.path.realpath(executable)}


def parse(line):
    found = LINE.match(line)
    if found:
        row = found.groupdict()
        location = LOCATION.search(row.pop('prefix'))
        row['caller'] = (location['file'] + '(' + location['line'] + ') ' + location['function']) if location else 'unparsed'
        row['source_file'] = location['file'] if location else None
    else:
        found = SIMPLE.match(line)
        if not found:
            if CRASH.search(line):
                return {'utc': None, 'level': 'FATAL', 'message': '', 'caller': 'crash_metadata', 'source_file': None}
            return None
        row = {**found.groupdict(), 'utc': None, 'caller': 'unparsed', 'source_file': None}
    if row['level'] == 'WARN':
        row['level'] = 'WARNING'
    return row


class Census:
    def __init__(self, source_contract):
        self.source_contract = source_contract
        self.poll_endpoints = set()
        self.severities = Counter()
        self.families = {}
        self.lines = 0
        self.invalid_utf8_lines = 0
        self.goodbye = False
        self.crash_indicated = False

    def consume(self, data, segment, number):
        self.lines += 1
        line = data.decode('utf-8', errors='replace').rstrip('\r\n')
        self.invalid_utf8_lines += '\ufffd' in line
        row = parse(line)
        if not row:
            return None
        level, message, source = row['level'], row['message'], row['source_file'] or ''
        self.severities[level] += 1
        category, attention, evidence = 'other', 'review', None
        if source.endswith('lleventpoll.cpp') and ' with  url ' in message:
            endpoint = re.search(r"url '([^']+)", message)
            if endpoint:
                self.poll_endpoints.add(hashlib.sha256(endpoint[1].encode()).hexdigest())
        if source.endswith('llappviewer.cpp') and message.strip() in ('Goodbye', 'Goodbye!'):
            self.goodbye = True
            category, attention = 'safe_quit_marker', 'lifecycle'
        elif level == 'FATAL' or CRASH.search(message):
            self.crash_indicated = True
            category, attention = 'fatal_or_crash_indication', 'critical'
        elif level == 'ERROR':
            category, attention = 'error', 'critical'
        elif level == 'INFO' and source.endswith('pipeline.cpp') and message.startswith(MAIN_LIGHTING_PREFIX):
            counters = main_lighting_counters(message)
            if counters is None:
                category = 'main_lighting_census_unparsed'
            else:
                failed = [key for key in ('failed_after_prefix', 'serial_failed') if counters[key] != 0]
                evidence = {'reported_counters': counters, 'nonzero_failure_counters': failed,
                            'counter_scope': 'cumulative_owner_acceptance_not_gpu_completion_or_fps'}
                if failed:
                    category, attention = 'main_lighting_reported_failures', 'critical'
                elif counters['inputs_missing']:
                    category = 'main_lighting_inputs_missing'
                else:
                    category, attention = 'main_lighting_census', 'context'
        elif RENDER_FAILURE.search(message):
            category, attention = 'render_execution_failure', 'critical'
        elif source.endswith('lleventpoll.cpp') and level == 'WARNING':
            # Includes HTTP200/null-body and missing events/id. Never call it a timeout.
            category = 'event_poll_warning'
        elif (source.endswith('lleventpoll.cpp') and level == 'DEBUG'
              and message.startswith('No events, from:') and 'status:' in message):
            category, attention = 'event_poll_consumer_no_events', 'context'
            evidence = {'audited_consumer_branch_source_matches': self.source_contract['matches_audited_source'],
                        'expected_no_events_proven': False}
        elif (level == 'INFO' and source.endswith('llcorehttputil.cpp') and '[Easy_28]' in message
              and 'cannot POST url' in message):
            endpoint = re.search(r"url '([^']+)'", message)
            match = bool(endpoint and hashlib.sha256(endpoint[1].encode()).hexdigest() in self.poll_endpoints)
            category = 'event_poll_timeout_context' if match else 'http_timeout_unattributed'
            evidence = {'exact_event_poll_endpoint_seen': match,
                        'source_contract_matches': self.source_contract['matches_audited_source'],
                        'request_held_duration_proven': False, 'expected_no_events_proven': False}
        elif '[Easy_28]' in message or '(Easy_28)' in message:
            category = 'http_timeout_unattributed'
        elif 'Material asset retries exhausted' in message:
            category = 'material_retries_exhausted'
        elif 'Error getting material asset data' in message:
            category = 'material_fetch_failed'
        elif 'CURL GET FAILED' in message:
            category = 'texture_http_failed'
        elif 'Marking image as missing' in message or 'Fetch failure, setting as missing' in message:
            category = 'texture_missing'
        elif 'No callback found for:' in message:
            category = 'ui_callback_missing'
        elif INTERESTING.search(message) and ('Metal' in message or source.endswith('pipeline.cpp')):
            category = 'render_withheld_or_retained'
        elif level not in ('WARNING', 'ERROR', 'FATAL') and not INTERESTING.search(message):
            return None
        else:
            category = 'warning' if level == 'WARNING' else 'informational_failure_or_fallback'
        key = level + '|' + category + '|' + row['caller']
        first = key not in self.families
        family = self.families.setdefault(key, {
            'id': hashlib.sha256(key.encode()).hexdigest()[:16], 'severity': level,
            'category': category, 'caller': row['caller'], 'attention': attention, 'count': 0,
            'first_log_timestamp': row['utc'], 'last_log_timestamp': row['utc']})
        family['count'] += 1
        family['last_log_timestamp'] = row['utc']
        event = {'kind': 'log_finding', 'family': dict(family), 'new_family': first,
                 'segment': segment, 'line_in_segment': number}
        if evidence:
            event['evidence'] = evidence
        return event

    def summary(self):
        return {'lines': self.lines, 'invalid_utf8_lines': self.invalid_utf8_lines,
                'severity_counts': dict(self.severities),
                'families': sorted(self.families.values(), key=lambda row: (-row['count'], row['id'])),
                'safe_quit_marker_seen': self.goodbye, 'fatal_or_crash_indication_seen': self.crash_indicated,
                'interpretation': 'Counts are emitted log rows, including throttled messages; no recovery, frame, decoder, or performance proof'}


class Follower:
    """Binary stream follower. Chunk size bounds IO, never the retained file size."""
    def __init__(self, source, output, census, emit):
        self.source, self.output, self.census, self.emit = source, output, census, emit
        self.stream = self.raw = None
        self.identity = None
        self.offset = 0
        self.pending = b''
        self.anchor = b''
        self.number = 0
        self.segments = []

    def _partial(self):
        if self.pending:
            self._line(self.pending)
            self.pending = b''

    def _line(self, data):
        self.number += 1
        event = self.census.consume(data, len(self.segments) - 1, self.number)
        if event:
            self.emit(event)

    def _new(self, stream, stat, reason):
        if self.stream:
            self._partial()
            self.raw.close()
            self.stream.close()
            self.emit({'kind': 'input_discontinuity', 'reason': reason, 'unobserved_overwritten_bytes_possible': True})
        self.stream = stream
        self.identity = (stat.st_dev, stat.st_ino)
        self.offset, self.number, self.pending, self.anchor = 0, 0, b'', b''
        name = f'raw-{len(self.segments):03d}.log'
        descriptor = os.open(self.output / name, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
        self.raw = os.fdopen(descriptor, 'wb', buffering=0)
        self.segments.append({'raw_file': name, 'input_device': stat.st_dev, 'input_inode': stat.st_ino,
                              'bytes': 0, 'sha256': None, 'reason': reason})
        self.digest = hashlib.sha256()

    def pump(self):
        total = 0
        # A final drain must consume every replacement it opens. Bound only
        # repeated discontinuities, never bytes retained from a stable file.
        for _ in range(16):
            count, replacement_opened = self._pump_once()
            total += count
            if not replacement_opened:
                return total
        self.emit({'kind': 'input_discontinuity_limit', 'reading_stopped': True})
        raise ValueError('Input is continuously rotating')

    def _pump_once(self):
        try:
            stat = self.source.stat()
        except FileNotFoundError:
            stat = None
        if self.stream is None:
            if stat is None:
                return 0, False
            stream = self.source.open('rb')
            self._new(stream, os.fstat(stream.fileno()), 'initial_scan_from_byte_zero')
        elif stat is not None and (stat.st_dev, stat.st_ino) == self.identity:
            rewritten = stat.st_size < self.offset
            if self.anchor and not rewritten:
                rewritten = os.pread(self.stream.fileno(), len(self.anchor), self.offset - len(self.anchor)) != self.anchor
            if rewritten:
                stream = self.source.open('rb')
                self._new(stream, os.fstat(stream.fileno()), 'truncation_or_rewrite')
        # Drain the old descriptor before following a renamed replacement.
        read = 0
        # A finite EOF snapshot prevents an active writer from starving PID,
        # stop, and checkpoint checks. Later appends are read on the next poll.
        end = os.fstat(self.stream.fileno()).st_size
        while self.offset < end:
            data = self.stream.read(min(64 * 1024, end - self.offset))
            if not data:
                break
            self.raw.write(data)
            self.digest.update(data)
            self.offset += len(data)
            read += len(data)
            self.segments[-1]['bytes'] += len(data)
            self.segments[-1]['sha256'] = self.digest.hexdigest()
            self.anchor = (self.anchor + data)[-64:]
            complete = (self.pending + data).split(b'\n')
            self.pending = complete.pop()
            for line in complete:
                self._line(line)
        try:
            stat = self.source.stat()
        except FileNotFoundError:
            stat = None
        if stat is not None:
            renamed = (stat.st_dev, stat.st_ino) != self.identity
            if renamed:
                stream = self.source.open('rb')
                self._new(stream, os.fstat(stream.fileno()), 'rotation')
                return read, True
        return read, False

    def close(self):
        self._partial()
        if self.stream:
            self.raw.close()
            self.stream.close()
            self.raw = self.stream = None


def private_json(path, value):
    temporary = path.with_suffix(path.suffix + '.tmp')
    with temporary.open('w') as stream:
        temporary.chmod(0o600)
        json.dump(value, stream, indent=2)
        stream.write('\n')
    temporary.replace(path)


def watch(args, probe=process_identity, sleep=time.sleep, monotonic=time.monotonic, stopped=lambda: False):
    for label in ('log', 'binary', 'output_dir'):
        if not Path(getattr(args, label)).is_absolute():
            raise ValueError(f'--{label.replace("_", "-")} must be absolute')
    if not math.isfinite(args.poll_seconds) or not 0.05 <= args.poll_seconds <= 60:
        raise ValueError('--poll-seconds must be between 0.05 and 60')
    if args.pid <= 0:
        raise ValueError('--pid must be positive')
    binary = Path(args.binary).resolve(strict=True)
    binary_hash = session.sha_file(binary)
    source = Path(args.log).resolve()
    initial = probe(args.pid)
    if initial.get('state') != 'running' or initial.get('binary_path') != str(binary):
        raise ValueError('Cannot establish the exact live PID/kernel executable identity')
    output = Path(args.output_dir)
    output.mkdir(mode=0o700)
    census = Census(contract(args.source_root))
    events_fd = os.open(output / 'events.jsonl', os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
    events = os.fdopen(events_fd, 'w', buffering=1)

    def emit(event):
        event = {'observed_at_utc': now(), **event}
        events.write(json.dumps(event, sort_keys=True) + '\n')
        if event.get('new_family') or event.get('kind') != 'log_finding' or event.get('family', {}).get('attention') == 'critical':
            print(json.dumps(event, sort_keys=True), flush=True)

    follower = Follower(source, output, census, emit)
    base = {'schema': 1, 'pid': args.pid, 'binary_path': str(binary),
            'binary_sha256': binary_hash, 'process_token': initial['process_token'],
            'input_log': str(source), 'started_at_utc': now(), 'source_contract': census.source_contract,
            'process_log_binding': 'Explicit log/PID supplied by launcher or owner; writer FD not independently verified',
            'viewer_control': 'none'}
    private_json(output / 'identity.json', base)
    end_reason, departed_at = 'watching', None
    last_identity = initial
    try:
        while True:
            follower.pump()
            current = probe(args.pid)
            last_identity = current
            if current.get('state') == 'absent':
                if departed_at is None:
                    departed_at = monotonic()
                if monotonic() - departed_at >= 1:
                    end_reason = 'process_absent'
            elif current != initial:
                end_reason = 'pid_identity_changed' if current.get('state') == 'running' else 'process_identity_unavailable'
            else:
                departed_at = None
            if stopped():
                end_reason = 'watcher_stopped_viewer_not_signalled'
            report = {**base, 'updated_at_utc': now(), 'end_reason': end_reason,
                      'segments': follower.segments, **census.summary()}
            private_json(output / 'summary.json', report)
            if end_reason != 'watching':
                break
            sleep(args.poll_seconds)
        follower.pump()
    except (OSError, ValueError) as error:
        end_reason = 'watcher_io_error'
        emit({'kind': 'watcher_error', 'exception_type': type(error).__name__})
    finally:
        follower.close()
        if end_reason == 'process_absent':
            outcome = ('crash_or_fatal_indicated' if census.crash_indicated else
                       'normal_quit_observed' if census.goodbye else 'exit_without_safe_quit_marker_crash_unproved')
        else:
            outcome = end_reason
        report = {**base, 'updated_at_utc': now(), 'end_reason': end_reason, 'outcome': outcome,
                  'last_process_state': last_identity.get('state'), 'segments': follower.segments, **census.summary()}
        private_json(output / 'summary.json', report)
        emit({'kind': 'watch_end', 'end_reason': end_reason, 'outcome': outcome,
              'severity_counts': dict(census.severities)})
        events.close()
    return report


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--log', required=True, help='Exact absolute --logfile of this viewer run')
    parser.add_argument('--pid', required=True, type=int)
    parser.add_argument('--binary', required=True, help='Exact absolute executable, not an app name')
    parser.add_argument('--output-dir', required=True, help='New private directory; never overwritten')
    parser.add_argument('--poll-seconds', type=float, default=1)
    parser.add_argument('--source-root', type=Path, default=Path(__file__).resolve().parents[2],
                        help='Source tree for narrow EventPoll contract verification; not binary-source proof')
    args = parser.parse_args(argv)
    stopping = False

    def request_stop(number, frame):
        nonlocal stopping
        stopping = True

    signal.signal(signal.SIGINT, request_stop)
    signal.signal(signal.SIGTERM, request_stop)
    try:
        report = watch(args, stopped=lambda: stopping)
    except (OSError, ValueError) as error:
        parser.exit(2, f'Log watcher could not start: {type(error).__name__}\n')
    return 2 if report['end_reason'] not in ('process_absent', 'watcher_stopped_viewer_not_signalled') else 0


if __name__ == '__main__':
    raise SystemExit(main())
