"""Guard bounded CI scope and owner-controlled release publication."""
import pathlib
import re
import shlex
import unittest

import yaml

ROOT = pathlib.Path(__file__).resolve().parents[3]


def workflow(name):
    return yaml.load((ROOT / '.github/workflows' / name).read_text(), Loader=yaml.BaseLoader)


class ManualWorkflowTests(unittest.TestCase):
    def test_release_only_runs_when_dispatched(self):
        release = workflow('tag-release.yaml')
        self.assertEqual(set(release['on']), {'workflow_dispatch'})
        inputs = release['on']['workflow_dispatch']['inputs']
        self.assertEqual(inputs['publish']['default'], 'false')
        self.assertEqual(inputs['source_ref']['default'], 'main')
        self.assertIn('channel', inputs)
        publisher = next(step for step in release['jobs']['release']['steps']
                         if 'gh release create' in step.get('run', ''))
        self.assertEqual(publisher['if'], '${{ inputs.publish }}')
        self.assertIn('--verify-tag --draft --prerelease', publisher['run'])

    def test_release_is_single_arm64_job_with_review_artifacts(self):
        release = workflow('tag-release.yaml')
        self.assertEqual(set(release['jobs']), {'release'})
        job = release['jobs']['release']
        self.assertEqual(job['runs-on'], 'macos-26')
        self.assertNotIn('strategy', job)
        self.assertEqual(release['concurrency']['cancel-in-progress'], 'false')
        artifact = next(step for step in job['steps'] if 'actions/upload-artifact' in step.get('uses', ''))
        self.assertEqual(artifact['if'], '${{ !inputs.publish }}')
        self.assertEqual(artifact['with']['retention-days'], '7')
        self.assertIn('provenance', artifact['with']['path'])

    def test_harness_installs_numeric_dependency_before_testing(self):
        steps = workflow('metal-harness.yml')['jobs']['validate-harness']['steps']
        install = next(i for i, step in enumerate(steps) if 'pip install' in step.get('run', ''))
        tests = next(i for i, step in enumerate(steps) if 'unittest discover' in step.get('run', ''))
        self.assertIn('-r tools/metal/build-requirements.txt', steps[install]['run'])
        requirements = (ROOT / 'tools/metal/build-requirements.txt').read_text()
        self.assertIn('cmake==', requirements)
        self.assertIn('-r requirements.txt', requirements)
        self.assertLess(install, tests)

    def test_pr_jobs_have_no_publication_credentials_or_gpu_claim(self):
        native = workflow('native-pr.yml')
        self.assertIn('pull_request', native['on'])
        self.assertEqual(native['permissions']['contents'], 'read')
        job = native['jobs']['native-compile-cpu']
        runs = '\n'.join(step.get('run', '') for step in job['steps'])
        self.assertIn('tools/metal/build.sh build --target alchemy-bin llcommon_tests llcorehttp_tests', runs)
        build = next(shlex.split(step['run']) for step in job['steps']
                     if step.get('run', '').startswith('tools/metal/build.sh build --target'))
        self.assertCountEqual(build[build.index('--target') + 1:], [
            'alchemy-bin', 'llcommon_tests', 'llcorehttp_tests',
            'seed_capability_grant_contract_test', 'avatar_attachment_recovery_test',
            'reconstruction_eligibility_test',
            'llprimitive_tests', 'llcircuit_test', 'lltinygltfhelper_tests',
            'seated_crossing_kill_contract_test', 'inventory_focus_contract_test',
        ])
        selection = next(shlex.split(step['run']) for step in job['steps']
                         if step.get('run', '').startswith('tools/metal/build.sh test -R'))
        pattern = selection[selection.index('-R') + 1]
        exact_tests = (
            'llprimitive_tests/llmodel_test', 'llcircuit_test/llcircuit_test',
            'lltinygltfhelper_tests/lltinygltfhelper_test',
            'newview/seed_capability_grant_contract', 'newview/avatar_attachment_recovery',
            'newview/reconstruction_eligibility',
            'newview/voice_provisioning_contract', 'newview/voice_channel_lifetime_contract',
            'newview/conference_invitation_contract', 'newview/seated_crossing_kill_contract',
            'newview/inventory_focus_contract',
        )
        for name in ('llcommon_tests/llsd', 'llcorehttp_tests/httprequest') + exact_tests:
            self.assertIsNotNone(re.search(pattern, name), name)
        for name in ('almetal_tests/almetal_world_test', 'newview/other_test',
                     'llprimitive_tests/llmaterial_test', 'llprimitive_tests/stray_cases',
                     'llcircuit_test/stray_cases', 'lltinygltfhelper_tests/stray_cases'
                     ) + tuple(f'{name}_extra' for name in exact_tests):
            self.assertIsNone(re.search(pattern, name), name)
        self.assertNotIn('gh release', runs)
        for step in job['steps']:
            if 'secrets.' in str(step):
                self.assertEqual(step['if'], "${{ github.event_name == 'workflow_dispatch' && inputs.sonar }}")
        self.assertEqual(native['on']['workflow_dispatch']['inputs']['sonar']['default'], 'false')
        self.assertIn('pull_request', workflow('metal-harness.yml')['on'])


if __name__ == '__main__':
    unittest.main()
