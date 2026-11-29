import argparse
import importlib.util
import io
import json
import os
from pathlib import Path
import plistlib
import subprocess
import tempfile
import unittest
from unittest import mock

TOOLS = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('viewer_session', TOOLS / 'viewer_session.py')
qa = importlib.util.module_from_spec(spec)
spec.loader.exec_module(qa)


class SessionLifecycleTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        self.base = Path(self.temporary.name)
        self.app = self.base / 'Alchemy Review.app'
        self.exe = self.app / 'Contents/MacOS/Alchemy Review'
        self.exe.parent.mkdir(parents=True)
        self.exe.write_text('#!/bin/sh\nexit 0\n')
        self.exe.chmod(0o755)
        with (self.app / 'Contents/Info.plist').open('wb') as stream:
            plistlib.dump({'CFBundleExecutable': 'Alchemy Review',
                          'CFBundleShortVersionString': '26.4.0.1'}, stream)

    def test_review_app_identity_is_supported_by_profile_preflight(self):
        spec = importlib.util.spec_from_file_location('cua_preflight', TOOLS / 'cua_preflight.py')
        preflight = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(preflight)
        identity, errors = preflight.app_identity(self.app)
        self.assertEqual([], errors)
        self.assertEqual('Alchemy Review', identity['channel'])

    def test_legacy_receipt_cannot_close_an_owner_session(self):
        args = argparse.Namespace(run_dir=str(self.base))
        qa.write_json(self.base / 'run.json', {'pid': os.getpid()})
        with mock.patch.object(qa.os, 'kill') as kill:
            with self.assertRaisesRegex(qa.QAError, 'ownership'):
                qa.close_owned(args)
            kill.assert_not_called()

    def test_reused_pid_is_rejected_before_process_path_can_pass(self):
        with mock.patch.object(qa, 'process_token', return_value='new-owner-time'):
            with self.assertRaisesRegex(qa.QAError, 'no longer identifies'):
                qa.ensure_process_alive({'pid': os.getpid(), 'process_token': 'old-owner-time'})

    def test_sibling_census_uses_kernel_path_not_argv(self):
        result = argparse.Namespace(stdout='123 python --binary /Applications/Alchemy.app/Contents/MacOS/Alchemy\n')
        with mock.patch.object(qa.subprocess, 'run', return_value=result):
            with mock.patch.object(qa, 'process_executable', return_value='/usr/bin/python3'):
                qa.refuse_sibling_viewer()
            with mock.patch.object(qa, 'process_executable', return_value='/Applications/Alchemy.app/Contents/MacOS/Alchemy'):
                with self.assertRaisesRegex(qa.QAError, 'Another viewer'):
                    qa.refuse_sibling_viewer()

    def test_same_raw_executable_is_a_sibling_even_outside_app(self):
        result = argparse.Namespace(stdout='123 /absolute/build/Viewer\n')
        with mock.patch.object(qa.subprocess, 'run', return_value=result), \
             mock.patch.object(qa, 'process_executable', return_value='/absolute/build/Viewer'):
            with self.assertRaisesRegex(qa.QAError, 'selected executable'):
                qa.refuse_sibling_viewer('/absolute/build/Viewer')

    def test_owned_fixture_process_closes_and_retains_receipt(self):
        process = subprocess.Popen(['/bin/sleep', '30'])
        self.addCleanup(lambda: process.poll() is None and process.wait(timeout=5))
        self.addCleanup(lambda: process.poll() is None and process.terminate())
        receipt = {'pid': process.pid, 'owned_by': 'viewer_session',
                   'process_token': qa.process_token(process.pid),
                   'identity': {'binary_path': qa.process_executable(process.pid)}}
        qa.write_json(self.base / 'run.json', receipt)
        with mock.patch('sys.stdout', new=io.StringIO()):
            qa.close_owned(argparse.Namespace(run_dir=str(self.base), wait=2))
        process.wait(timeout=5)
        self.assertTrue(json.loads((self.base / 'closed.json').read_text())['process_absent'])

    def test_login_smoke_dry_run_checks_hash_without_creating_profile(self):
        run = self.base / 'private-run'
        args = argparse.Namespace(binary=str(self.app), expected_sha256=qa.sha_file(self.exe),
                                  run_dir=str(run), settings=None, dry_run=True)
        with mock.patch('sys.stdout', new=io.StringIO()):
            qa.launch_smoke(args)
        self.assertFalse(run.exists())
        args.expected_sha256 = '0' * 64
        with self.assertRaisesRegex(qa.QAError, 'does not match'):
            qa.launch_smoke(args)

    def test_login_smoke_records_owned_isolated_profile(self):
        run = self.base / 'owned-run'
        args = argparse.Namespace(binary=str(self.app), expected_sha256=qa.sha_file(self.exe),
                                  run_dir=str(run), settings=None, dry_run=False)
        process = argparse.Namespace(pid=999999)
        with mock.patch.object(qa.platform, 'system', return_value='Darwin'), \
             mock.patch.object(qa, 'refuse_sibling_viewer'), \
             mock.patch.object(qa, 'process_token', return_value='uid-time'), \
             mock.patch.object(qa, 'ensure_process_alive'), \
             mock.patch.object(qa.subprocess, 'Popen', return_value=process) as popen, \
             mock.patch('sys.stdout', new=io.StringIO()):
            qa.launch_smoke(args)
        receipt = json.loads((run / 'run.json').read_text())
        self.assertEqual('viewer_session', receipt['owned_by'])
        self.assertEqual('uid-time', receipt['process_token'])
        self.assertEqual(str(run / 'profile'), popen.call_args.kwargs['env']['ALCHEMYNEXT_USER_DIR'])
        self.assertTrue((run / 'attempt.json').exists())
        self.assertEqual(0o700, run.stat().st_mode & 0o777)
        self.assertEqual(0o600, (run / 'run.json').stat().st_mode & 0o777)

    def test_invalid_close_deadline_does_not_signal(self):
        qa.write_json(self.base / 'run.json', {'pid': 123, 'owned_by': 'viewer_session',
                                              'process_token': 'uid-time'})
        with mock.patch.object(qa, 'ensure_process_alive'), mock.patch.object(qa.os, 'kill') as kill:
            with self.assertRaisesRegex(qa.QAError, '--wait'):
                qa.close_owned(argparse.Namespace(run_dir=str(self.base), wait=float('nan')))
            kill.assert_not_called()


if __name__ == '__main__':
    unittest.main()
