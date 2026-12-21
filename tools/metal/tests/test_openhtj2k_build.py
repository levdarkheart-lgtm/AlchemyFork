"""Exercise the CPU-test reference CMake receipt gate with isolated external-tool fixtures."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[3]
GATE = ROOT / "indra/cmake/OpenHTJ2K.cmake"
REVISION = "72ea0450d2b522a88e7dbb9c1a9c164fb029c1f2"


@unittest.skipUnless(shutil.which("cmake"), "CMake is required for the actual receipt gate")
class OpenHTReceiptGateTests(unittest.TestCase):
    def configure(self, change=None, *, legacy=False, dirty=False):
        with tempfile.TemporaryDirectory() as directory:
            base = Path(directory).resolve()
            source, tools = base / "source", base / "bin"
            source.mkdir(); tools.mkdir()
            library = base / "libopenhtj2k.a"
            library.write_bytes(b"!<arch>\nreceipt-validation fixture")
            receipt = dict(schema_version=1, source_revision=REVISION, source_clean=True,
                           architecture="arm64", configuration="Release", deployment_target="26.0",
                           source_dir=str(source), library_path=str(library),
                           library_sha256=hashlib.sha256(library.read_bytes()).hexdigest())
            if change: change(receipt)
            receipt_path = base / "receipt.json"
            receipt_path.write_text(json.dumps(receipt))
            git = tools / "git"
            git.write_text("#!/usr/bin/env python3\nimport sys\n"
                           f"print({REVISION!r} if 'rev-parse' in sys.argv else "
                           f"{' M source/core/coding/changed.cpp' if dirty else ''!r})\n")
            git.chmod(0o755)
            xcrun = tools / "xcrun"
            xcrun.write_text("#!/usr/bin/env python3\nprint('arm64')\n")
            xcrun.chmod(0o755)
            project = base / "project"
            project.mkdir()
            content = "cmake_minimum_required(VERSION 4.0)\nproject(OpenHTReceipt LANGUAGES CXX)\n"
            content += (f'set(AL_OPENHTJ2K_SOURCE_DIR "{source}")\n'
                       f'set(AL_OPENHTJ2K_LIBRARY "{library}")\n')
            if not legacy: content += f'set(AL_OPENHTJ2K_BUILD_RECEIPT "{receipt_path}")\n'
            content += f'include("{GATE}")\n'
            content += ('if(NOT TARGET ll::openhtj2k)\n'
                        '  message(FATAL_ERROR "Required OpenHTJ2K reference target is missing")\nendif()\n')
            (project / "CMakeLists.txt").write_text(content)
            environment = dict(os.environ, PATH=str(tools) + os.pathsep + os.environ["PATH"])
            result = subprocess.run(["cmake", "-S", str(project), "-B", str(base / "build")],
                                    env=environment, capture_output=True, text=True)
            return result.returncode, result.stdout + result.stderr

    def test_matching_rebuilt_archive_receipt_is_accepted(self):
        code, output = self.configure()
        self.assertEqual(0, code, output)

    def test_pnj_is_the_only_production_decoder_and_openht_is_test_only(self):
        source = (ROOT / "indra/llimagej2coj/llimagej2coj.cpp").read_text()
        self.assertIn('#include "pnj2k.h"', source)
        self.assertNotIn('#include "decoder.hpp"', source)
        self.assertNotIn("open_htj2k::", source)
        self.assertNotIn("opj_decode(", source)
        self.assertNotIn("opj_end_decompress(", source)
        self.assertIn("opj_read_header(", source)
        self.assertIn("opj_encode(", source)
        build = (ROOT / "indra/llimagej2coj/CMakeLists.txt").read_text()
        self.assertIn("include(PNJ2K)", build)
        self.assertIn("ll::pnj2k", build)
        self.assertNotIn("OpenHTJ2K", build)
        self.assertNotIn("AL_EXPERIMENTAL_PNJ2K", build)
        tests = (ROOT / "indra/llimage/CMakeLists.txt").read_text()
        self.assertIn("include(OpenHTJ2K)", tests)
        self.assertIn("ll::openhtj2k", tests)
        self.assertLess(tests.index("if(AL_BUILD_TESTS)"), tests.index("include(OpenHTJ2K)"))
        notices = json.loads((ROOT / "indra/cmake/attribution.json").read_text())
        records = next(value for value in notices.values() if isinstance(value, list) and
                       any(isinstance(row, dict) and row.get("name") == "pnj2k and Rust runtime" for row in value))
        self.assertNotIn("when", next(row for row in records if row.get("name") == "pnj2k and Rust runtime"))
        self.assertFalse(any(row.get("name") == "OpenHTJ2K" for row in records if isinstance(row, dict)))
        install = (ROOT / "indra/cmake/ViewerInstall.cmake").read_text()
        self.assertIn('PNJ2K.txt', install)
        self.assertNotIn('OpenHTJ2K.txt', install)
        self.assertNotIn('if(AL_EXPERIMENTAL_PNJ2K)', install)

    def test_changed_archive_digest_is_rejected(self):
        code, output = self.configure(lambda receipt: receipt.update(library_sha256="0" * 64))
        self.assertNotEqual(0, code)
        self.assertIn("receipt does not match", output)

    def test_foreign_architecture_receipt_is_rejected(self):
        code, output = self.configure(lambda receipt: receipt.update(architecture="x86_64"))
        self.assertNotEqual(0, code)
        self.assertIn("receipt does not match", output)

    def test_wrong_source_revision_is_rejected(self):
        code, output = self.configure(lambda receipt: receipt.update(source_revision="a" * 40))
        self.assertNotEqual(0, code)
        self.assertIn("receipt does not match", output)

    def test_mismatched_receipt_path_is_rejected(self):
        code, output = self.configure(lambda receipt: receipt.update(library_path="/another/libopenhtj2k.a"))
        self.assertNotEqual(0, code)
        self.assertIn("receipt does not match", output)

    def test_dirty_source_is_rejected(self):
        code, output = self.configure(dirty=True)
        self.assertNotEqual(0, code)
        self.assertIn("entirely clean", output)

    def test_unconfirmed_source_clean_value_is_rejected(self):
        code, output = self.configure(lambda receipt: receipt.update(source_clean="true"))
        self.assertNotEqual(0, code)
        self.assertIn("receipt does not match", output)

    def test_legacy_archive_identity_guard_remains_strict(self):
        code, output = self.configure(legacy=True)
        self.assertNotEqual(0, code)
        self.assertIn("differs from the benchmarked ARM64 Release archive", " ".join(output.split()))


if __name__ == "__main__":
    unittest.main()
