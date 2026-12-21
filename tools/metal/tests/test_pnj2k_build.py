"""Exercise the required PNJ2K CMake receipt gate with tool fixtures.

No codec is built or linked here. The fake Git/lipo tools isolate the gate's
source/receipt decisions; the actual ARM64 archive is qualified by the native
dependency build and image tests.
"""
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[3]
GATE = ROOT / "indra/cmake/PNJ2K.cmake"
REVISION = "79ea20a8f5e14b0086538a2f9615972b3724b388"


@unittest.skipUnless(shutil.which("cmake"), "CMake is required for the actual receipt gate")
class PNJReceiptGateTests(unittest.TestCase):
    def configure(self, change=None, *, dependency_present=True, retired_switch=None, dirty=False,
                  actual_revision=REVISION, actual_arch="arm64", abi=7,
                  archive=b"!<arch>\nPNJ2K receipt gate fixture",
                  receipt_present=True, remove_field=None,
                  platform=True, architectures="arm64", post_write=None, kakadu=False):
        with tempfile.TemporaryDirectory() as directory:
            base = Path(directory).resolve()
            source, tools = base / "source", base / "bin"
            tools.mkdir()
            header = source / "crates/pnj2k-capi/include/pnj2k.h"
            header.parent.mkdir(parents=True)
            header.write_text(f"#define PNJ2K_ABI_VERSION {abi}\n")
            lock = source / "Cargo.lock"
            lock.write_text("version = 4\n# fixture only\n")
            (source / "LICENSE-MIT").write_text("MIT fixture\n")
            (source / "LICENSE-APACHE").write_text("Apache fixture\n")
            library = base / "libpnj2k_capi.a"
            library.write_bytes(archive)
            digest = lambda path: hashlib.sha256(path.read_bytes()).hexdigest()
            receipt = dict(schema_version=1, source_revision=REVISION,
                           source_clean=True, success=True, architecture="arm64",
                           target="aarch64-apple-darwin", configuration="Release",
                           deployment_target="26.0", source_dir=str(source),
                           library_path=str(library), library_sha256=digest(library),
                           header_sha256=digest(header), cargo_lock_sha256=digest(lock),
                           version="0.3.0", abi_version=7, crate_type="staticlib",
                           cpu_tuning="generic-arm64-runtime-simd", features=[],
                           native_static_libs=["-lSystem", "-lc", "-lm"],
                           rustc_release="1.100.1", cargo_release="1.100.1",
                           license_mit_sha256=digest(source / "LICENSE-MIT"),
                           license_apache_sha256=digest(source / "LICENSE-APACHE"))
            if change:
                change(receipt)
            if remove_field:
                receipt.pop(remove_field)
            receipt_path = base / "receipt.json"
            receipt_path.write_text(json.dumps(receipt))
            if post_write:
                post_write(source, library)
            calls = base / "git-calls"
            git = tools / "git"
            git.write_text("#!/usr/bin/env python3\nimport pathlib,sys\n"
                           f"with pathlib.Path({str(calls)!r}).open('a') as f: f.write('called\\n')\n"
                           f"print({actual_revision!r} if 'rev-parse' in sys.argv else "
                           f"{' M crates/pnj2k/src/lib.rs' if dirty else ''!r})\n")
            git.chmod(0o755)
            xcrun = tools / "xcrun"
            xcrun.write_text(f"#!/usr/bin/env python3\nprint({actual_arch!r})\n")
            xcrun.chmod(0o755)
            project = base / "project"
            project.mkdir()
            content = ("cmake_minimum_required(VERSION 4.0)\n"
                       "project(PNJReceiptGate LANGUAGES CXX)\n"
                       f"set(APPLE {'TRUE' if platform else 'FALSE'})\n"
                       f'set(CMAKE_OSX_ARCHITECTURES "{architectures}")\n')
            content += f"set(AL_USE_KDU {'ON' if kakadu else 'OFF'})\n"
            if retired_switch is not None:
                content += f"set(AL_EXPERIMENTAL_PNJ2K {retired_switch})\n"
            if dependency_present:
                content += (f'set(AL_PNJ2K_SOURCE_DIR "{source}")\n'
                            f'set(AL_PNJ2K_LIBRARY "{library}")\n')
                if receipt_present:
                    content += f'set(AL_PNJ2K_BUILD_RECEIPT "{receipt_path}")\n'
            content += f'include("{GATE}")\n'
            content += ('if(NOT TARGET ll::pnj2k)\n'
                        ' message(FATAL_ERROR "Required PNJ2K target missing")\nendif()\n')
            (project / "CMakeLists.txt").write_text(content)
            environment = dict(os.environ, PATH=str(tools) + os.pathsep + os.environ["PATH"])
            result = subprocess.run(["cmake", "-S", str(project), "-B", str(base / "build")],
                                    env=environment, capture_output=True, text=True, timeout=30)
            return result.returncode, result.stdout + result.stderr, calls.exists()

    def test_unsupported_header_encoding_backend_is_rejected(self):
        code, output, called = self.configure(kakadu=True)
        self.assertNotEqual(0, code)
        self.assertIn("requires the open-source JPEG2000 header/encoding", output)
        self.assertFalse(called)

    def test_explicit_matching_native_release_is_accepted(self):
        code, output, called = self.configure()
        self.assertEqual(0, code, output)
        self.assertTrue(called)
        self.assertIn("PNJ2K 0.3.0 ABI7", output)

    def test_dependency_is_required_without_a_selector(self):
        code, output, _ = self.configure(dependency_present=False)
        self.assertNotEqual(0, code)
        self.assertIn("AL_PNJ2K_SOURCE_DIR", output)
        for retired in ("ON", "OFF"):
            with self.subTest(retired=retired):
                code, output, called = self.configure(retired_switch=retired)
                self.assertEqual(0, code, output)
                self.assertTrue(called)
                self.assertIn("Required JPEG2000 pixel decode", output)

    def test_receipt_is_mandatory(self):
        code, output, _ = self.configure(receipt_present=False)
        self.assertNotEqual(0, code)
        self.assertIn("AL_PNJ2K_BUILD_RECEIPT", output)

    def test_source_revision_and_cleanliness_are_checked(self):
        for options, message in ((dict(actual_revision="a" * 40), "pinned"),
                                 (dict(dirty=True), "entirely clean")):
            with self.subTest(options=options):
                code, output, _ = self.configure(**options)
                self.assertNotEqual(0, code)
                self.assertIn(message, output)

    def test_receipt_identity_and_supported_configuration_cannot_drift(self):
        changes = {
            "schema_version": 2, "source_revision": "0" * 40,
            "source_clean": False, "success": False, "architecture": "x86_64",
            "target": "x86_64-apple-darwin", "configuration": "Debug",
            "deployment_target": "27.3", "source_dir": "/other/source",
            "library_path": "/other/libpnj2k_capi.a", "library_sha256": "0" * 64,
            "header_sha256": "0" * 64, "cargo_lock_sha256": "0" * 64,
            "version": "0.3.1", "abi_version": 8, "crate_type": "cdylib",
            "cpu_tuning": "native", "features": ["parallel"],
            "rustc_release": "1.100.0", "cargo_release": "1.101.0",
            "license_mit_sha256": "0" * 64, "license_apache_sha256": "0" * 64,
        }
        for field, value in changes.items():
            with self.subTest(field=field):
                code, output, _ = self.configure(lambda r: r.update({field: value}))
                self.assertNotEqual(0, code)
                self.assertIn("receipt does not match", output)

    def test_missing_receipt_field_is_not_defaulted(self):
        code, output, _ = self.configure(remove_field="header_sha256")
        self.assertNotEqual(0, code)
        self.assertIn("invalid or missing header_sha256", output)

    def test_claimed_booleans_must_be_boolean(self):
        for field in ("source_clean", "success"):
            with self.subTest(field=field):
                code, output, _ = self.configure(lambda r: r.update({field: "true"}))
                self.assertNotEqual(0, code)
                self.assertIn("receipt does not match", output)

    def test_feature_and_link_fields_must_be_arrays(self):
        for field, value in (("features", {}), ("features", ""),
                             ("native_static_libs", {"0": "-lSystem", "1": "-lc", "2": "-lm"})):
            with self.subTest(field=field, value=value):
                code, output, _ = self.configure(lambda r: r.update({field: value}))
                self.assertNotEqual(0, code)
                self.assertIn("receipt", output)

    def test_native_link_set_is_the_reviewed_system_only_set(self):
        for value in (["-lc", "-lc", "-lc"], ["-lSystem", "-lc", "-lforeign"],
                      ["-lSystem", "-lc"], ["-lSystem", "-lc", "-lm", "-lforeign"]):
            with self.subTest(value=value):
                code, output, _ = self.configure(lambda r: r.update(native_static_libs=value))
                self.assertNotEqual(0, code)
                self.assertIn("PNJ2K", output)
        code, output, _ = self.configure(lambda r: r.update(native_static_libs=["-lm", "-lc", "-lSystem"]))
        self.assertEqual(0, code, output)

    def test_source_header_and_lock_bytes_match_receipt(self):
        for mutate in (
            lambda source, library: library.write_bytes(library.read_bytes() + b"changed"),
            lambda source, library: (source / "Cargo.lock").write_text("changed\n"),
            lambda source, library: (source / "LICENSE-MIT").write_text("changed\n"),
            lambda source, library: (source / "LICENSE-APACHE").write_text("changed\n"),
            lambda source, library: (source / "crates/pnj2k-capi/include/pnj2k.h").write_text(
                "#define PNJ2K_ABI_VERSION 7\n// changed header bytes\n"),
        ):
            with self.subTest(mutate=mutate):
                code, output, _ = self.configure(post_write=mutate)
                self.assertNotEqual(0, code)
                self.assertIn("receipt does not match", output)

    def test_wrong_abi_header_is_rejected_even_with_matching_hash(self):
        code, output, _ = self.configure(abi=8)
        self.assertNotEqual(0, code)
        self.assertIn("C ABI7", output)

    def test_actual_archive_shape_and_architecture_are_checked(self):
        for options in (dict(archive=b"not a static archive"),
                        dict(actual_arch="arm64 x86_64"), dict(actual_arch="x86_64")):
            with self.subTest(options=options):
                code, output, _ = self.configure(**options)
                self.assertNotEqual(0, code)
                self.assertIn("static archive containing only native arm64", output)

    def test_candidate_rejects_foreign_platform_or_fat_configuration(self):
        for options in (dict(platform=False), dict(architectures="arm64;x86_64")):
            with self.subTest(options=options):
                code, output, _ = self.configure(**options)
                self.assertNotEqual(0, code)
                self.assertIn("native macOS ARM64", output)


class PNJBuildHelperTests(unittest.TestCase):
    def test_wrong_rust_or_cargo_retires_stale_success_before_build(self):
        # Execute the shipped helper body; only the host identity and tools are
        # fixtures so this failure/cleanup contract is also checked on Linux CI.
        helper = ROOT / "tools/metal/build_pnj2k.sh"
        payload = helper.read_text().split("<<'PY'\n", 1)[1].rsplit("\nPY", 1)[0]
        for rust_version, cargo_version in (("1.100.0", "1.100.1"), ("1.100.1", "1.101.0")):
            with self.subTest(rust=rust_version, cargo=cargo_version), tempfile.TemporaryDirectory() as temporary:
                base = Path(temporary).resolve()
                source, tools = base / "source", base / "bin"
                tools.mkdir()
                header = source / "crates/pnj2k-capi/include/pnj2k.h"
                header.parent.mkdir(parents=True)
                header.write_text("#define PNJ2K_ABI_VERSION 7\n")
                (source / "Cargo.lock").write_text("version = 4\n")
                for name in ("LICENSE-MIT", "LICENSE-APACHE"):
                    (source / name).write_text(name + " fixture\n")
                scripts = {
                    "git": "import sys\n" + f"print({REVISION!r} if 'rev-parse' in sys.argv else '')\n",
                    "rustc": f"print('rustc {rust_version} (fixture)\\nrelease: {rust_version}')\n",
                    "cargo": "import sys\nassert sys.argv[1:] == ['--version']\n" +
                             f"print('cargo {cargo_version} (fixture)')\n",
                }
                for name, body in scripts.items():
                    tool = tools / name
                    tool.write_text("#!/usr/bin/env python3\n" + body)
                    tool.chmod(0o755)
                wrapper = base / "helper.py"
                wrapper.write_text("import platform\nplatform.system = lambda: 'Darwin'\n"
                                   "platform.machine = lambda: 'arm64'\n" +
                                   f"exec(compile({payload!r}, {str(helper)!r}, 'exec'))\n")
                receipt = base / "receipt.json"
                receipt.write_text('{"success": true, "previous": "must not survive failed rebuild"}')
                environment = dict(os.environ, PATH=str(tools) + os.pathsep + os.environ["PATH"])
                result = subprocess.run([shutil.which("python3"), str(wrapper),
                                         "--source-dir", str(source), "--build-dir", str(base / "build"),
                                         "--receipt", str(receipt)], env=environment,
                                        capture_output=True, text=True, timeout=15)
                self.assertEqual(1, result.returncode, result.stdout + result.stderr)
                self.assertIn("requires Rust/Cargo 1.100.1", result.stderr)
                self.assertFalse(receipt.exists(), "Failed rebuild must not retain an earlier success receipt")
                attempt = json.loads(receipt.with_name("receipt.json.attempt.json").read_text())
                self.assertFalse(attempt["success"])
                self.assertIn("requires Rust/Cargo", attempt["error"])
                self.assertFalse(any(command["argv"][1:2] == ["rustc"] for command in attempt["commands"]))



if __name__ == "__main__":
    unittest.main()
