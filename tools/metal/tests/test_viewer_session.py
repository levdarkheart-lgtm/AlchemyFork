import copy
import datetime as dt
import importlib.util
import io
import json
import os
from pathlib import Path
import plistlib
import shutil
import subprocess
import sys
import tempfile
import unittest
import xml.etree.ElementTree as ET

MODULE = Path(__file__).resolve().parents[1] / 'viewer_session.py'
spec = importlib.util.spec_from_file_location('alchemy_qa', MODULE)
qa = importlib.util.module_from_spec(spec)
spec.loader.exec_module(qa)


def xml_preset(path, controls):
    root = ET.Element('llsd')
    data = ET.SubElement(root, 'map')
    for key, (tag, val) in controls.items():
        ET.SubElement(data, 'key').text = key
        control = ET.SubElement(data, 'map')
        ET.SubElement(control, 'key').text = 'Comment'
        ET.SubElement(control, 'string').text = 'Test fixture'
        ET.SubElement(control, 'key').text = 'Type'
        ET.SubElement(control, 'string').text = {'real': 'F32', 'integer': 'S32', 'boolean': 'Boolean', 'string': 'String'}[tag]
        ET.SubElement(control, 'key').text = 'Value'
        ET.SubElement(control, tag).text = str(val)
        ET.SubElement(control, 'key').text = 'Persist'
        ET.SubElement(control, 'integer').text = '1'
    ET.ElementTree(root).write(path, encoding='utf-8', xml_declaration=True)


class TestAlchemyQA(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.base = Path(self.temp.name)
        self.base_app, self.base_exe = self.bundle('Alchemy Release.app', 'AlchemyRelease')
        self.dev_app, self.dev_exe = self.bundle('Alchemy Dev.app', 'AlchemyDev')
        self.preset = self.base / 'My QA Graphics.xml'
        xml_preset(self.preset, {'RenderFarClip': ('real', '256.0'),
                                 'RenderShadowDetail': ('integer', '2'),
                                 'RenderScreenSpaceReflections': ('boolean', '1')})
        self.config_path = self.base / 'qa.json'
        self.config = {'version': 1, 'target': {'slurl': 'secondlife://QA%20Region/128/128/30',
                                                'xy_tolerance_m': 3, 'z_tolerance_m': 8},
                       'login_mode': 'manual',
                       'graphics': {'preset': str(self.preset),
                                    'assert_keys': ['RenderFarClip', 'RenderShadowDetail', 'RenderScreenSpaceReflections']},
                       'viewers': {'reference': {'path': str(self.base_app)},
                                   'candidate': {'path': str(self.dev_app)}}}
        self.save_config()

    def bundle(self, folder, name):
        app = self.base / folder
        exe = app / 'Contents' / 'MacOS' / name
        exe.parent.mkdir(parents=True)
        with (app / 'Contents' / 'Info.plist').open('wb') as fp:
            plistlib.dump({'CFBundleExecutable': name, 'CFBundleIdentifier': 'test.viewer.' + name}, fp)
        exe.write_text('#!/bin/sh\nexit 0\n')
        exe.chmod(0o755)
        return app, exe

    def save_config(self):
        self.config_path.write_text(json.dumps(self.config))

    def test_resolves_exact_mac_app_not_registered_name(self):
        ident = qa.resolve_binary(str(self.dev_app))
        self.assertEqual(ident['binary_path'], str(self.dev_exe.resolve()))
        self.assertEqual(ident['bundle_id'], 'test.viewer.AlchemyDev')
        self.assertEqual(len(ident['binary_sha256']), 64)

    def test_rejects_relative_and_missing_binary(self):
        with self.assertRaisesRegex(qa.QAError, 'absolute'):
            qa.resolve_binary('Alchemy Viewer.app')
        with self.assertRaises(FileNotFoundError):
            qa.resolve_binary(str(self.base / 'missing.app'))

    def test_canonical_slurl_and_malformed(self):
        target = qa.parse_slurl('secondlife://QA%20Region/128/128/30')
        self.assertEqual(target['region'], 'QA Region')
        self.assertEqual(target['position'], [128, 128, 30])
        with self.assertRaises(qa.QAError):
            qa.parse_slurl('secondlife:///app/login')
        with self.assertRaises(qa.QAError):
            qa.parse_slurl('secondlife://QA/last')

    def test_graphic_controls_parsed_and_asserted(self):
        c, _, _ = qa.load_config(str(self.config_path))
        plan = qa.preflight(c, 'candidate')
        self.assertEqual(plan['asserted_graphics']['RenderFarClip'], 256.0)
        self.assertEqual(plan['asserted_graphics']['RenderShadowDetail'], 2)
        self.assertIs(plan['asserted_graphics']['RenderScreenSpaceReflections'], True)
        self.assertEqual(plan['profile_sources']['all_settings'], 3)

    def test_declared_numeric_type_normalizes_serialized_string(self):
        preset = self.base / 'String-valued F32.xml'
        xml_preset(preset, {'RenderLensFlareStrength': ('string', '0')})
        tree = ET.parse(preset)
        fields = list(tree.getroot()[0][1])
        for n in range(0, len(fields), 2):
            if fields[n].text == 'Type':
                fields[n + 1].text = 'F32'
        tree.write(preset, encoding='utf-8', xml_declaration=True)
        self.config['graphics'] = {
            'preset': str(preset),
            'assert_keys': ['RenderLensFlareStrength'],
        }
        _, expected, _ = qa.combined_profile(self.config)
        self.assertEqual(expected['RenderLensFlareStrength'], 0.0)

    def test_incompatible_declared_numeric_type_blocks(self):
        preset = self.base / 'Invalid F32.xml'
        xml_preset(preset, {'RenderLensFlareStrength': ('string', 'off')})
        tree = ET.parse(preset)
        fields = list(tree.getroot()[0][1])
        for n in range(0, len(fields), 2):
            if fields[n].text == 'Type':
                fields[n + 1].text = 'F32'
        tree.write(preset, encoding='utf-8', xml_declaration=True)
        self.config['graphics'] = {
            'preset': str(preset),
            'assert_keys': ['RenderLensFlareStrength'],
        }
        with self.assertRaisesRegex(qa.QAError, 'incompatible'):
            qa.combined_profile(self.config)

    def test_numeric_runtime_strings_compare_by_value(self):
        self.assertTrue(qa.same_value(3, '3'))
        self.assertTrue(qa.same_value(0.0, '0'))
        self.assertFalse(qa.same_value(3, '4'))
        self.assertFalse(qa.same_value(False, '0'))

    def test_declared_boolean_accepts_only_boolean_or_native_integer_bits(self):
        for expected, actual in [(True, 1), (False, 0), (1, True), (0, False),
                                 (True, True), (False, False)]:
            self.assertTrue(qa.same_control_value(expected, actual, 'Boolean'))
        for actual in [2, -1, 1.0, 0.0, '1', 'true', None]:
            self.assertFalse(qa.same_control_value(True, actual, 'Boolean'))
        self.assertFalse(qa.same_control_value(True, 0, 'Boolean'))
        self.assertFalse(qa.same_control_value(False, 1, 'Boolean'))
        self.assertFalse(qa.same_control_value(1, True, 'S32'))
        self.assertFalse(qa.same_control_value(True, 1, None))

    def test_live_boolean_integer_uses_hashed_session_type(self):
        config, run_dir, run, observation, obs = self.make_observed()
        obs['graphics']['RenderScreenSpaceReflections'] = 1
        qa.write_json(observation, obs)
        qa.check_observed(run_dir, config, run, observation)
        obs['graphics']['RenderScreenSpaceReflections'] = 0
        qa.write_json(observation, obs)
        with self.assertRaisesRegex(qa.QAError, 'settings differ'):
            qa.check_observed(run_dir, config, run, observation)

    def test_looks_conflict_blocks(self):
        looks = self.base / 'Looks.xml'
        xml_preset(looks, {'RenderFarClip': ('real', '128.0')})
        self.config['graphics']['looks_preset'] = str(looks)
        with self.assertRaisesRegex(qa.QAError, 'Conflicting'):
            qa.combined_profile(self.config)

    def test_assertion_missing_blocks(self):
        self.config['graphics']['assert_keys'].append('UnknownSetting')
        with self.assertRaisesRegex(qa.QAError, 'absent'):
            qa.combined_profile(self.config)

    def test_dry_run_uses_requested_development_executable(self):
        self.config['viewers']['candidate']['settings'] = {
            'ALMetalHeroMirrorSnapshotValidation': True,
        }
        self.save_config()
        args = ['launch', '--config', str(self.config_path), '--viewer', 'candidate',
                '--run-dir', str(self.base / 'run'), '--dry-run']
        capture = subprocess.run([sys.executable, str(MODULE), *args], text=True, capture_output=True)
        self.assertEqual(capture.returncode, 0, capture.stderr)
        data = json.loads(capture.stdout)
        self.assertEqual(data['argv'][0], str(self.dev_exe.resolve()))
        self.assertEqual(data['argv'][-2:], ['--url', 'secondlife://QA%20Region/128/128/30'])
        self.assertIn('--sessionsettings', data['argv'])
        self.assertNotIn('--autologin', data['argv'])
        set_index = data['argv'].index('--set')
        self.assertEqual(data['argv'][set_index:set_index + 3],
                         ['--set', 'ALMetalHeroMirrorSnapshotValidation', 'true'])
        self.assertIs(data['asserted_graphics']['ALMetalHeroMirrorSnapshotValidation'], True)

    def test_viewer_settings_are_typed_assertions_and_reject_secrets(self):
        self.config['viewers']['candidate']['settings'] = {
            'ALMetalHeroMirrorSnapshotValidation': True,
            'RenderFarClip': 256,
        }
        plan = qa.preflight(self.config, 'candidate')
        self.assertEqual(plan['launch_settings'], self.config['viewers']['candidate']['settings'])
        self.assertIs(plan['asserted_graphics']['ALMetalHeroMirrorSnapshotValidation'], True)
        self.config['viewers']['candidate']['settings'] = {'Password': 'do-not-record'}
        with self.assertRaisesRegex(qa.QAError, 'sensitive-looking'):
            qa.preflight(self.config, 'candidate')

    def test_wrong_pinned_binary_blocks(self):
        self.config['viewers']['candidate']['sha256'] = '0' * 64
        with self.assertRaisesRegex(qa.QAError, 'stale/wrong'):
            qa.preflight(self.config, 'candidate')

    def make_observed(self):
        # Inspect a live, simple executable using the platform process-identity
        # gate (macOS proc_pidpath or Linux /proc) during unit testing.
        sleep = shutil.which('sleep')
        if not sleep or not (sys.platform == 'darwin' or sys.platform.startswith('linux')):
            self.skipTest('Process inspection test requires macOS or Linux')
        process = subprocess.Popen([sleep, '60'])
        self.addCleanup(lambda: (process.terminate(), process.wait(timeout=5)))
        run_dir = self.base / 'run'
        run_dir.mkdir()
        config, _, digest = qa.load_config(str(self.config_path))
        plan = qa.preflight(config, 'candidate')
        settings = run_dir / 'session-settings.xml'
        plan['settings_doc'].write(str(settings), encoding='utf-8', xml_declaration=True)
        identity = qa.resolve_binary(sleep)
        run = {'viewer': 'candidate', 'identity': identity, 'pid': process.pid,
               'profile_sources': plan['profile_sources'],
               'settings_file_sha256': qa.sha_file(settings),
               'asserted_graphics': plan['asserted_graphics'], 'target': plan['target'],
               'created_at_utc': (qa.utc_now() - dt.timedelta(seconds=2)).isoformat(),
               'config_path': str(self.config_path), 'config_sha256': digest}
        qa.write_json(run_dir / 'run.json', run)
        proof = run_dir / 'topbar.png'
        proof.write_bytes(b'fixture screenshot bytes')
        obs = {'source': 'leap', 'pid': process.pid, 'logged_in': True,
               'region': 'QA Region', 'region_proof_path': str(proof),
               'region_proof_sha256': qa.sha_file(proof),
               'position': [128.1, 127.8, 31],
               'global_position': [25728, 26368, 31],
               'graphics': copy.deepcopy(plan['asserted_graphics']),
               'observed_at_utc': qa.utc_now().isoformat()}
        observed_file = run_dir / 'observed.json'
        qa.write_json(observed_file, obs)
        return config, run_dir, run, observed_file, obs

    def test_runtime_gates_accept_valid_live_evidence(self):
        config, run_dir, run, observation, _ = self.make_observed()
        self.assertIn('region', qa.check_observed(run_dir, config, run, observation))
        args = type('Args', (), {'run_dir': str(run_dir), 'observed': str(observation)})()
        qa.verify(args)
        qa.gate(type('Args', (), {'run_dir': str(run_dir)})())

    def test_runtime_gates_block_wrong_region_and_settings(self):
        config, run_dir, run, observation, obs = self.make_observed()
        obs['region'] = 'Wrong Region'
        qa.write_json(observation, obs)
        with self.assertRaisesRegex(qa.QAError, 'Wrong logged-in region'):
            qa.check_observed(run_dir, config, run, observation)
        obs['region'] = 'QA Region'
        obs['graphics']['RenderFarClip'] = 16
        qa.write_json(observation, obs)
        with self.assertRaisesRegex(qa.QAError, 'differ'):
            qa.check_observed(run_dir, config, run, observation)

    def test_runtime_gate_can_use_pinned_world_position(self):
        config, run_dir, run, observation, obs = self.make_observed()
        config['target']['global_position'] = [25728, 26368, 31]
        self.config['target']['global_position'] = [25728, 26368, 31]
        self.save_config()
        run['config_sha256'] = qa.sha_file(self.config_path)
        qa.write_json(run_dir / 'run.json', run)
        obs['region'] = None
        del obs['region_proof_path']
        del obs['region_proof_sha256']
        qa.write_json(observation, obs)
        qa.check_observed(run_dir, config, run, observation)
        obs['global_position'][0] += 1000
        qa.write_json(observation, obs)
        with self.assertRaisesRegex(qa.QAError, 'Wrong world position'):
            qa.check_observed(run_dir, config, run, observation)


if __name__ == '__main__':
    unittest.main()
