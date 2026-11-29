import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[3]


class PackagePathsTests(unittest.TestCase):
    def test_absolute_build_override_keeps_default_package_beside_that_build(self):
        with tempfile.TemporaryDirectory() as tmp:
            task = Path(tmp).resolve()
            script = task / 'tools/metal/build.sh'
            script.parent.mkdir(parents=True)
            shutil.copy2(ROOT / 'tools/metal/build.sh', script)
            build = task / 'absolute build'
            build.mkdir()
            (build / 'CMakeCache.txt').touch()
            commands = task / 'bin'
            commands.mkdir()
            (commands / 'uname').write_text('#!/bin/sh\ncase "$1" in -s) echo Darwin;; -m) echo arm64;; esac\n')
            (commands / 'cpack').write_text('#!/usr/bin/env python3\nimport json,os,sys\nfrom pathlib import Path\nPath(os.environ["AL_PACKAGE_TEST_CAPTURE"]).write_text(json.dumps(sys.argv[1:]))\n')
            for command in commands.iterdir():
                command.chmod(0o755)
            capture = task / 'arguments.json'
            env = dict(os.environ, PATH=str(commands) + os.pathsep + os.environ['PATH'],
                       AL_METAL_MODE='release', AL_METAL_BUILD_DIR=str(build),
                       AL_PACKAGE_TEST_CAPTURE=str(capture))
            env.pop('AL_METAL_PACKAGE_DIR', None)
            subprocess.run(['bash', str(script), 'package'], env=env, check=True,
                           capture_output=True, text=True)
            args = json.loads(capture.read_text())
            self.assertEqual(str(build / 'package'), args[args.index('-B') + 1])
