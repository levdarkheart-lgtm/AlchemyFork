import importlib.util
from pathlib import Path
import tempfile
import unittest
import subprocess

path = Path(__file__).resolve().parents[2] / 'quality/analyze.py'
spec = importlib.util.spec_from_file_location('quality_runner', path)
quality = importlib.util.module_from_spec(spec)
spec.loader.exec_module(quality)


class QualityTests(unittest.TestCase):
    def test_shipping_command_wins_over_test_variant_in_either_order(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            scope = dict(files=['indra/a.cpp'], configuration='Release', exclude_test_targets=True)
            args = ['clang++', '-DCMAKE_INTDIR="Release"', '-arch', 'arm64']
            shipping = dict(file=str(root / 'indra/a.cpp'), directory=tmp,
                            arguments=args + ['-o', 'CMakeFiles/owner.dir/Release/a.cpp.o'])
            test = dict(shipping, arguments=args + ['-Itest-stubs', '-o', 'CMakeFiles/owner_test.dir/Release/a.cpp.o'])
            for entries in ([shipping, test], [test, shipping]):
                selected, excluded = quality.select_commands(entries, root, scope)
                self.assertNotIn('-Itest-stubs', selected['indra/a.cpp']['arguments'])
                self.assertEqual(1, excluded['test_target'])

    def test_dirty_source_receipt_distinguishes_tracked_and_untracked_contents(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            subprocess.run(['git', 'init', '-q', tmp], check=True)
            (root / 'indra').mkdir()
            path = root / 'indra/a.cpp'
            path.write_text('int a;\n')
            subprocess.run(['git', '-C', tmp, 'add', '.'], check=True)
            subprocess.run(['git', '-C', tmp, '-c', 'user.name=Fixture', '-c', 'user.email=fixture@example.invalid',
                            'commit', '-qm', 'fixture'], check=True)
            clean = quality.source_provenance(root)
            self.assertEqual([], clean['source_dirty'])
            path.write_text('int b;\n')
            (root / 'indra/b.h').write_text('int c;\n')
            dirty = quality.source_provenance(root)
            self.assertEqual(2, len(dirty['source_dirty']))
            self.assertNotEqual(clean['source_diff_sha256'], dirty['source_diff_sha256'])
            self.assertIn('indra/b.h', dirty['untracked_source_sha256'])

    def test_scope_or_mode_drift_cannot_reuse_baseline(self):
        baseline = dict(tool_version='23', config_sha256='a', scope_sha256='b',
                        scope='initial', selected_paths=['indra/a.cpp'])
        self.assertTrue(quality.baseline_compatible(baseline, dict(baseline)))
        for key, value in [('scope_sha256', 'new'), ('scope', 'all'), ('selected_paths', [])]:
            changed = dict(baseline, **{key: value})
            self.assertFalse(quality.baseline_compatible(baseline, changed))

    def test_nested_vendor_and_header_exclusions_match(self):
        self.assertTrue(quality.excluded_source('indra/llprimitive/third_party/fixture.cpp'))
        self.assertTrue(quality.excluded_source('indra/llcommon/tests/fixture.h'))
        self.assertFalse(quality.excluded_source('indra/llcommon/production.cpp'))

    def test_apple_pch_removed_but_textual_include_retained(self):
        args = ['clang++', '-Xclang', '-include-pch', '-Xclang', '/tmp/pch',
                '-Xclang', '-include', '-Xclang', '/tmp/pch.hxx', '-arch', 'arm64', '-Werror']
        clean = quality.clean_arguments(args)
        self.assertNotIn('-include-pch', clean)
        self.assertNotIn('/tmp/pch', clean)
        self.assertIn('/tmp/pch.hxx', clean)
        self.assertIn('-Wno-error', clean)

    def test_selection_requires_actual_native_release_commands(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            scope = dict(files=['indra/a.cpp'], configuration='Release')
            entry = dict(file=str(root / 'indra/a.cpp'), directory=tmp,
                         arguments=['clang++', '-DCMAKE_INTDIR="Release"', '-arch', 'arm64'])
            selected, _ = quality.select_commands([entry], root, scope)
            self.assertEqual(['indra/a.cpp'], list(selected))
            entry['arguments'][-1] = 'x86_64'
            with self.assertRaisesRegex(ValueError, 'Not a native ARM64'):
                quality.select_commands([entry], root, scope)
            with self.assertRaisesRegex(ValueError, 'missing'):
                quality.select_commands([], root, scope)

    def test_parse_error_is_failure_not_inherited_finding(self):
        findings, errors = quality.normalize_diagnostics(dict(Diagnostics=[dict(
            DiagnosticName='clang-diagnostic-error', Level='Error',
            DiagnosticMessage=dict(Message='header unavailable', FilePath=''))]), Path('/tmp'))
        self.assertEqual([], findings)
        self.assertEqual(['header unavailable'], errors)

    def test_line_movement_does_not_hide_new_duplicate_or_new_defect(self):
        baseline = dict(findings=[dict(fingerprint='old')])
        findings = [dict(fingerprint='old', line=99), dict(fingerprint='old', line=100),
                    dict(fingerprint='new', line=1)]
        self.assertEqual(findings[1:], quality.new_findings(findings, baseline))
