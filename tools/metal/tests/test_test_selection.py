"""Exercise actual CTest selection through the canonical native wrapper.

Only uname is synthetic so these policy fixtures can run in portable tooling CI.
They do not claim a native viewer compile, GPU run or benchmark qualification.
"""
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest


WRAPPER = Path(__file__).resolve().parents[1] / "build.sh"


class OrdinaryTestSelectionTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory(prefix="alchemy-ctest-policy-")
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name)
        self.source = self.root / "test project"
        self.build = self.root / "configured tests"
        self.markers = self.root / "markers"
        self.commands = self.root / "commands"
        for path in (self.source, self.markers, self.commands):
            path.mkdir()
        tools = Path(sys.executable).parent
        cmake = tools / "cmake"
        if not cmake.is_file():
            found = shutil.which("cmake")
            self.assertIsNotNone(found, "Install tools/metal/build-requirements.txt for CMake/CTest")
            cmake = Path(found)
        self.cmake = cmake
        self.environment = os.environ.copy()
        self.environment.update(
            PATH=str(self.commands) + os.pathsep + str(cmake.parent) + os.pathsep + self.environment.get("PATH", ""),
            AL_METAL_MODE="tests",
            AL_METAL_PRESET="ninja-os-arm64",
            AL_METAL_BUILD_DIR=str(self.build),
            AL_METAL_CONFIG="Release",
            AL_METAL_INCLUDE_MANUAL="0",
        )
        uname = self.commands / "uname"
        uname.write_text('#!/bin/sh\ncase "$1" in -s) echo Darwin;; -m) echo arm64;; esac\n')
        uname.chmod(0o755)
        tests = [
            ("llcommon_tests/ordinary", "ordinary", "cpu"),
            ("llcommon_tests/slow", "slow", "cpu;slow"),
            ("other_tests/ordinary", "other", "cpu"),
            ("llcommon_tests/manual_benchmark", "manual", "cpu;benchmark;manual"),
            ("llcommon_tests/pending", "pending", "cpu;combined_pending"),
            ("llcommon_tests/combined", "combined", "cpu;combined_pending;manual"),
        ]
        lines = ["cmake_minimum_required(VERSION 3.29)", "project(TestSelection NONE)", "enable_testing()"]
        for name, marker, labels in tests:
            lines.append(
                f'add_test(NAME "{name}" COMMAND "${{CMAKE_COMMAND}}" -E touch "{self.markers / marker}")'
            )
            lines.append(f'set_tests_properties("{name}" PROPERTIES LABELS "{labels}")')
        (self.source / "CMakeLists.txt").write_text("\n".join(lines) + "\n")
        subprocess.run(
            [str(cmake), "-S", str(self.source), "-B", str(self.build)],
            check=True, capture_output=True, text=True,
        )

    def run_wrapper(self, *arguments, include="0"):
        for marker in self.markers.iterdir():
            marker.unlink()
        environment = dict(self.environment, AL_METAL_INCLUDE_MANUAL=include)
        result = subprocess.run(
            ["bash", str(WRAPPER), "test", *arguments],
            env=environment, capture_output=True, text=True,
        )
        return result, {path.name for path in self.markers.iterdir()}

    def assert_selection(self, expected, *arguments, include="0"):
        result, ran = self.run_wrapper(*arguments, include=include)
        self.assertEqual(0, result.returncode, result.stdout + result.stderr)
        self.assertEqual(set(expected), ran)

    def test_default_excludes_manual_and_pending_independently(self):
        self.assert_selection({"ordinary", "slow", "other"})

    def test_cpu_name_filter_keeps_default_exclusions(self):
        self.assert_selection({"ordinary", "slow"}, "-R", "^llcommon_tests/")

    def test_caller_label_exclusions_cannot_weaken_default(self):
        for arguments in (("-LE", "slow"), ("--label-exclude", "slow")):
            with self.subTest(arguments=arguments):
                self.assert_selection({"ordinary", "other"}, *arguments)

    def test_caller_exclusion_files_are_preserved(self):
        first = self.root / "first exclusions.txt"
        second = self.root / "second exclusions.txt"
        first.write_text("llcommon_tests/ordinary\n")
        second.write_text("other_tests/ordinary\n")
        self.assert_selection(
            {"slow"}, "--exclude-from-file", str(first), "--exclude-from-file", str(second),
        )

    def test_explicit_opt_in_includes_manual_and_pending(self):
        self.assert_selection(
            {"ordinary", "slow", "manual", "pending", "combined"},
            "-R", "^llcommon_tests/", include="1",
        )

    def test_opt_in_preserves_caller_filters(self):
        self.assert_selection({"manual", "combined"}, "-L", "manual", include="1")
        self.assert_selection({"pending", "combined"}, "-L", "combined_pending", include="1")

    def test_selecting_only_manual_without_opt_in_fails_no_tests(self):
        result, ran = self.run_wrapper("-R", "^llcommon_tests/manual_benchmark$")
        self.assertNotEqual(0, result.returncode)
        self.assertEqual(set(), ran)

    def test_invalid_opt_in_cannot_silently_enable_suites(self):
        result, ran = self.run_wrapper(include="true")
        self.assertEqual(2, result.returncode)
        self.assertEqual(set(), ran)

    def test_caller_cannot_switch_discovery_tree_before_running_manual_test(self):
        source = self.root / "alternate project"
        build = self.root / "alternate tests"
        source.mkdir()
        (source / "CMakeLists.txt").write_text(
            'cmake_minimum_required(VERSION 3.29)\nproject(Alternate NONE)\nenable_testing()\n'
            f'add_test(NAME alternate_manual COMMAND "${{CMAKE_COMMAND}}" -E touch "{self.markers / "alternate"}")\n'
            'set_tests_properties(alternate_manual PROPERTIES LABELS manual)\n'
        )
        subprocess.run(
            [str(self.cmake), "-S", str(source), "-B", str(build)],
            check=True, capture_output=True, text=True,
        )
        for arguments in (("--test-dir", str(build)), (f"--test-dir={build}",)):
            with self.subTest(arguments=arguments):
                result, ran = self.run_wrapper(*arguments)
                self.assertEqual(2, result.returncode, result.stdout + result.stderr)
                self.assertIn("AL_METAL_BUILD_DIR", result.stderr)
                self.assertEqual(set(), ran)

    def test_caller_cannot_switch_discovery_configuration_before_running_manual_test(self):
        with (self.source / "CMakeLists.txt").open("a") as stream:
            stream.write(
                f'add_test(NAME debug_manual CONFIGURATIONS Debug COMMAND "${{CMAKE_COMMAND}}" -E touch "{self.markers / "debug"}")\n'
                'set_tests_properties(debug_manual PROPERTIES LABELS manual)\n'
            )
        subprocess.run(
            [str(self.cmake), "-S", str(self.source), "-B", str(self.build)],
            check=True, capture_output=True, text=True,
        )
        for arguments in (("-C", "Debug"), ("-CDebug",), ("-C=Debug",),
                          ("--build-config", "Debug"), ("--build-config=Debug",)):
            with self.subTest(arguments=arguments):
                result, ran = self.run_wrapper(*arguments)
                self.assertEqual(2, result.returncode, result.stdout + result.stderr)
                self.assertIn("AL_METAL_CONFIG", result.stderr)
                self.assertEqual(set(), ran)

    def test_script_modes_cannot_run_a_separate_manual_population_without_opt_in(self):
        source = self.root / "script project"
        build = self.root / "script tests"
        source.mkdir()
        (source / "CMakeLists.txt").write_text(
            'cmake_minimum_required(VERSION 3.29)\nproject(Script NONE)\nenable_testing()\n'
            f'add_test(NAME script_manual COMMAND "${{CMAKE_COMMAND}}" -E touch "{self.markers / "script"}")\n'
            'set_tests_properties(script_manual PROPERTIES LABELS manual)\n'
        )
        subprocess.run(
            [str(self.cmake), "-S", str(source), "-B", str(build)],
            check=True, capture_output=True, text=True,
        )
        script = self.root / "dashboard.cmake"
        script.write_text(
            f'set(CTEST_SOURCE_DIRECTORY "{source}")\nset(CTEST_BINARY_DIRECTORY "{build}")\n'
            f'ctest_start(Experimental)\nctest_test(BUILD "{build}" RETURN_VALUE result)\n'
            'if(result)\nmessage(FATAL_ERROR "Tests failed")\nendif()\n'
        )
        for arguments in (("-S", str(script)), ("-SP", str(script)),
                          ("--script", str(script)), (f"--script={script}",),
                          ("--script-new-process", str(script)), (f"--script-new-process={script}",)):
            with self.subTest(arguments=arguments):
                result, ran = self.run_wrapper(*arguments)
                self.assertEqual(2, result.returncode, result.stdout + result.stderr)
                self.assertIn("AL_METAL_INCLUDE_MANUAL=1", result.stderr)
                self.assertEqual(set(), ran)
        self.assert_selection({"script"}, "-S", str(script), include="1")

    def test_build_and_test_cannot_run_a_separate_manual_population_without_opt_in(self):
        source = self.root / "build-and-test project"
        build = self.root / "build-and-test tests"
        source.mkdir()
        (source / "CMakeLists.txt").write_text(
            'cmake_minimum_required(VERSION 3.29)\nproject(BuildAndTest NONE)\nenable_testing()\n'
            f'add_test(NAME other_manual COMMAND "${{CMAKE_COMMAND}}" -E touch "{self.markers / "build-and-test"}")\n'
            'set_tests_properties(other_manual PROPERTIES LABELS manual)\n'
        )
        arguments = ("--build-and-test", str(source), str(build), "--build-generator", "Ninja",
                     "--test-command", str(self.cmake.parent / "ctest"), "--output-on-failure")
        result, ran = self.run_wrapper(*arguments)
        self.assertEqual(2, result.returncode, result.stdout + result.stderr)
        self.assertIn("AL_METAL_INCLUDE_MANUAL=1", result.stderr)
        self.assertEqual(set(), ran)
        self.assert_selection({"build-and-test"}, *arguments, include="1")

    def test_failed_manual_population_cannot_bypass_ordinary_exclusions(self):
        with (self.source / "CMakeLists.txt").open("a") as stream:
            stream.write(
                'add_test(NAME "manual_failure" COMMAND "${CMAKE_COMMAND}" -E false)\n'
                'set_tests_properties("manual_failure" PROPERTIES LABELS "manual")\n'
            )
        subprocess.run(
            [str(self.cmake), "-S", str(self.source), "-B", str(self.build)],
            check=True, capture_output=True, text=True,
        )
        ctest = self.cmake.parent / "ctest"
        seeded = subprocess.run(
            [str(ctest), "--test-dir", str(self.build), "-R", "^manual_failure$"],
            capture_output=True, text=True,
        )
        self.assertNotEqual(0, seeded.returncode, seeded.stdout + seeded.stderr)
        last = self.build / "Testing/Temporary/LastTest.log"
        before = last.read_bytes()
        result, ran = self.run_wrapper("--rerun-failed")
        self.assertEqual(2, result.returncode, result.stdout + result.stderr)
        self.assertEqual(set(), ran)
        self.assertEqual(before, last.read_bytes(), "An ordinary rerun must not invoke the failed manual test")


if __name__ == "__main__":
    unittest.main()
