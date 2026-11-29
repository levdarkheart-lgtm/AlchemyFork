import importlib.util
import json
from pathlib import Path
import tempfile
import unittest

TOOLS = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('maintenance_harness', TOOLS / 'validate_harness.py')
harness = importlib.util.module_from_spec(spec)
spec.loader.exec_module(harness)


class MaintenanceHarnessTests(unittest.TestCase):
    def recovery(self, root, sha='a' * 40):
        for relative, headings in [
            ('docs/metal/state/CURRENT.md', ['Observed baseline', 'Validation', 'Next actions']),
            ('docs/maintenance/WORK.md', ['Scope', 'Work', 'Next actions']),
        ]:
            path = root / relative
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(f'**Native baseline:** `{sha}`\n' + '\n'.join('## ' + h for h in headings))

    def test_recovery_accepts_scoped_task_without_product_milestones(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            self.recovery(root)
            self.assertEqual([], harness.validate_current_documents(root))

    def test_baseline_identity_mismatch_is_rejected(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            self.recovery(root)
            path = root / 'docs/maintenance/WORK.md'
            path.write_text(path.read_text().replace('a' * 40, 'b' * 40))
            self.assertTrue(any('commits differ' in e for e in harness.validate_current_documents(root)))

    def test_compact_index_cannot_hide_open_record(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            register = root / harness.DEFECT_DOCUMENT
            register.parent.mkdir(parents=True)
            register.write_text('## PPD-001 — Evidence needed\n- Status: open\n- Next action: Reproduce.\n')
            index = root / 'docs/maintenance/open-defects.json'
            index.parent.mkdir(parents=True)
            index.write_text(json.dumps(dict(source=harness.DEFECT_DOCUMENT, defects=[])))
            self.assertTrue(harness.validate_defect_index(root))
            index.write_text(json.dumps(dict(source=harness.DEFECT_DOCUMENT,
                defects=[dict(id='PPD-001', title='Evidence needed', status='open', next_action='Reproduce.')])))
            self.assertEqual([], harness.validate_defect_index(root))

    def test_preserved_evidence_identity_must_match_native_baseline(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            folder = root / 'docs/maintenance'
            folder.mkdir(parents=True)
            (folder / 'baseline.json').write_text(json.dumps(dict(native_source='a' * 40)))
            manifest = folder / 'HISTORY_IDENTITIES.json'
            manifest.write_text(json.dumps(dict(source_commit='b' * 40,
                files=[dict(path='docs/metal/evidence.md', sha256='c' * 64)])))
            self.assertTrue(any('differs' in e for e in harness.validate_historical_identities(root)))
            manifest.write_text(json.dumps(dict(source_commit='a' * 40,
                files=[dict(path='../outside.md', sha256='not-a-hash')])) )
            errors = harness.validate_historical_identities(root)
            self.assertTrue(any('Invalid historical SHA256' in e for e in errors))
            self.assertTrue(any('escapes' in e for e in errors))

    def test_archive_links_are_checked_without_reviving_old_commands(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            guide = root / 'docs/old.md'
            guide.parent.mkdir(parents=True)
            guide.write_text('Historical `tools/metal/retired.sh`. [old](missing.md)')
            errors = harness.validate_archive_links(root, ['docs/old.md'])
            self.assertEqual(1, len(errors))
            self.assertIn('missing.md', errors[0])
            (root / 'docs/missing.md').write_text('retained evidence')
            self.assertEqual([], harness.validate_archive_links(root, ['docs/old.md']))

    def test_new_guide_command_paths_are_checked(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / 'AGENTS.md').write_text('Read `doc/MISSING.md`; run `tools/quality/missing.py`.')
            errors = harness.validate_live_references(root, ['AGENTS.md'])
            self.assertTrue(any('doc/MISSING.md' in e for e in errors))
            self.assertTrue(any('tools/quality/missing.py' in e for e in errors))
