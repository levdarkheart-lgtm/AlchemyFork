import os
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[3]


class DoctorTests(unittest.TestCase):
    def test_toolchain_mode_does_not_require_unavailable_device(self):
        with tempfile.TemporaryDirectory() as tmp:
            commands = Path(tmp)
            fixtures = {
                'uname': 'case "$1" in -s) echo Darwin;; -m) echo arm64;; esac\n',
                'sysctl': 'echo fixture\n',
                'sw_vers': 'echo 27.2.1\n',
                'xcode-select': 'echo /fixture/Xcode\n',
                'xcodebuild': 'echo Xcode-fixture\n',
                'cmake': 'echo cmake-fixture\n',
                'git': 'echo git-fixture\n',
                'xcrun': 'if [ "$1" = swift ]; then echo "No Metal device" >&2; exit 2; fi\necho /fixture/tool\n',
            }
            for name, body in fixtures.items():
                path = commands / name
                path.write_text('#!/bin/sh\n' + body)
                path.chmod(0o755)
            env = dict(os.environ, PATH=str(commands) + os.pathsep + os.environ['PATH'])
            command = ['bash', str(ROOT / 'tools/metal/doctor.sh')]
            full = subprocess.run(command, cwd=ROOT, env=env, capture_output=True, text=True)
            self.assertEqual(2, full.returncode)
            self.assertIn('No Metal device', full.stderr)
            headless = subprocess.run(command + ['--toolchain-only'], cwd=ROOT, env=env,
                                      capture_output=True, text=True)
            self.assertEqual(0, headless.returncode, headless.stderr)
            self.assertIn('hardware/GPU validation remains unverified', headless.stdout)
            self.assertNotIn('No Metal device', headless.stderr)
