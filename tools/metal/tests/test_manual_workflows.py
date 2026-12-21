"""Guard bounded CI scope and owner-controlled release publication."""
import os
import pathlib
import re
import shlex
import subprocess
import tempfile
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
        self.assertEqual(job['runs-on'], 'xcode-27')
        self.assertNotIn('strategy', job)
        self.assertEqual(release['concurrency']['cancel-in-progress'], 'false')
        artifact = next(step for step in job['steps'] if 'actions/upload-artifact' in step.get('uses', ''))
        self.assertEqual(artifact['if'], '${{ !inputs.publish }}')
        self.assertEqual(artifact['with']['retention-days'], '7')
        self.assertIn('provenance', artifact['with']['path'])

    def test_native_ci_pins_the_qualified_xcode_without_raising_runtime_target(self):
        for name, job_name in (('tag-release.yaml', 'release'),
                               ('native-pr.yml', 'native-compile-cpu')):
            with self.subTest(workflow=name):
                job = workflow(name)['jobs'][job_name]
                self.assertEqual(job['runs-on'], 'xcode-27')
                self.assertEqual(job['env']['DEVELOPER_DIR'],
                                 '/Applications/Xcode_27.2.app/Contents/Developer')
                for step in job['steps']:
                    self.assertNotIn('DEVELOPER_DIR=', step.get('run', ''))
        target = (ROOT / 'indra/cmake/AlchemyTarget.cmake').read_text()
        self.assertRegex(target, r'set\(AL_MACOS_DEPLOYMENT_TARGET\s+26\.0\)')
        release_steps = workflow('tag-release.yaml')['jobs']['release']['steps']
        toolchain = next(step['run'] for step in release_steps
                         if step.get('id') == 'toolchain')
        self.assertIn('-target arm64-apple-macosx26.0', toolchain)

    def test_native_ci_checks_the_actual_sdk_and_fails_closed(self):
        release_steps = workflow('tag-release.yaml')['jobs']['release']['steps']
        release_guard = next(step['run'] for step in release_steps
                             if step.get('id') == 'toolchain')
        setup = yaml.load((ROOT / '.github/actions/setup-native/action.yaml').read_text(),
                          Loader=yaml.BaseLoader)
        setup_guard = setup['runs']['steps'][0]['run']
        # Execute the shipped shell, without a real toolchain, downloads or native work.
        stubs = r'''
uname() { case "$1" in -s) echo Darwin;; -m) echo arm64;; *) return 91;; esac; }
xcodebuild() { echo 'Xcode 27.2'; }
sw_vers() { echo 'ProductVersion: 27.3'; }
xcrun() {
  case "$*" in
    '--find metal') echo /mock/metal;;
    '--sdk macosx --show-sdk-version') printf '%s\n' "$TEST_SDK";;
    '--sdk macosx --show-sdk-path') echo /mock/MacOSX.sdk;;
    '--sdk macosx swiftc '*) return 0;;
    *) return 92;;
  esac
}
git() { echo 0123456789abcdef; }
xcode-select() { echo 'Unexpected global Xcode selection' >&2; return 93; }
'''
        for guard_name, guard in (('release', release_guard), ('setup-native', setup_guard)):
            for sdk in ('26.5', '26.4', '27.0', '27.2', '27.2.1', '28.0',
                        '', 'unknown', '27.2-invalid', '27.2\n26.5'):
                with self.subTest(guard=guard_name, sdk=sdk), tempfile.TemporaryDirectory() as tmp:
                    env = dict(os.environ, TEST_SDK=sdk, RUNNER_TEMP=tmp,
                               DEVELOPER_DIR='/mock/Xcode_27.2.app/Contents/Developer',
                               GITHUB_ENV=str(pathlib.Path(tmp) / 'environment'),
                               GITHUB_OUTPUT=str(pathlib.Path(tmp) / 'output'))
                    result = subprocess.run(['/bin/bash', '-c', stubs + guard], env=env,
                                            capture_output=True, text=True, timeout=10)
                    supported = sdk in ('27.0', '27.2', '27.2.1', '28.0')
                    if supported:
                        self.assertEqual(result.returncode, 0, result.stderr + result.stdout)
                    else:
                        self.assertNotEqual(result.returncode, 0, result.stdout)
                        self.assertIn('::error::', result.stdout)

    def test_native_ci_provisions_exact_pnj_toolchain_without_changing_global_default(self):
        setup = yaml.load((ROOT / '.github/actions/setup-native/action.yaml').read_text(),
                          Loader=yaml.BaseLoader)
        provision = next(step['run'] for step in setup['runs']['steps']
                         if 'toolchain install' in step.get('run', ''))
        self.assertIn('brew "rustup"', (ROOT / 'tools/metal/Brewfile').read_text())
        with tempfile.TemporaryDirectory() as temporary:
            base = pathlib.Path(temporary)
            rustbin = base / 'rustup/bin'
            rustbin.mkdir(parents=True)
            toolchain = base / 'toolchain/bin'
            toolchain.mkdir(parents=True)
            for executable in ('rustc', 'cargo'):
                path = toolchain / executable
                path.write_text(f'#!/bin/sh\nprintf "%s\\n" "{executable} 1.100.1 (fixture)"\n')
                path.chmod(0o755)
            rustup = rustbin / 'rustup'
            rustup.write_text('#!/bin/bash\nset -eu\n'
                              'printf "%s\\n" "$*" >> "$TEST_CALLS"\n'
                              'case "$*" in\n'
                              ' "toolchain install 1.100.1 --profile minimal --no-self-update") exit 0;;\n'
                              ' "which --toolchain 1.100.1 rustc") printf "%s\\n" "$TEST_RUSTC";;\n'
                              ' *) exit 91;;\nesac\n')
            rustup.chmod(0o755)
            stubs = 'brew() { printf "%s\\n" "$TEST_RUSTUP_PREFIX"; }\n'
            environment = dict(os.environ, TEST_RUSTUP_PREFIX=str(base / 'rustup'),
                               TEST_RUSTC=str(toolchain / 'rustc'), TEST_CALLS=str(base / 'calls'),
                               GITHUB_PATH=str(base / 'github-path'))
            result = subprocess.run(['/bin/bash', '-c', stubs + provision], env=environment,
                                    capture_output=True, text=True, timeout=10)
            self.assertEqual(0, result.returncode, result.stdout + result.stderr)
            self.assertEqual(str(toolchain), (base / 'github-path').read_text().strip())
            self.assertEqual(['toolchain install 1.100.1 --profile minimal --no-self-update',
                              'which --toolchain 1.100.1 rustc'], (base / 'calls').read_text().splitlines())

    def test_release_requires_production_pnj_provenance(self):
        release = workflow('tag-release.yaml')['jobs']['release']
        package = next(step['run'] for step in release['steps']
                       if step.get('id') == 'package')
        self.assertIn('--pnj-receipt "$AL_METAL_DEPS_DIR/pnj2k/build-receipt.json"', package)
        self.assertNotIn('--openht-receipt', package)
        for name, job in (('native-pr.yml', 'native-compile-cpu'), ('tag-release.yaml', 'release')):
            steps = workflow(name)['jobs'][job]['steps']
            cache = next(step for step in steps if 'actions/cache' in step.get('uses', '') and 'with' in step)
            self.assertIn('pnj79ea20-rust1.100.1', cache['with']['key'])
            self.assertIn('tools/metal/build_pnj2k.sh', cache['with']['key'])
            self.assertIn('indra/cmake/PNJ2K.cmake', cache['with']['key'])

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
            'llimage_tests', 'alpnj2k_test',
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
            'llimage_tests/alopenhtj2k_test', 'alpnj2k_test/alpnj2k_test',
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
