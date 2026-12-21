#!/usr/bin/env python3
"""Exercise actual native IM session methods with captured asynchronous services."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[3]
HERE = Path(__file__).resolve().parent
METHODS = (
    'bool LLFloaterIMSession::usesNativeIMTranslation(',
    'void LLFloaterIMSession::initNativeIMTranslation(',
    'void LLFloaterIMSession::nativeIMTranslationChanged(',
    'void LLFloaterIMSession::cancelNativeIMTranslation(',
    'bool LLFloaterIMSession::translateOutgoingIM(',
    'void LLFloaterIMSession::translateIncomingIM(',
    'void LLFloaterIMSession::sendMsg(',
    'void LLFloaterIMSession::initIMSession(',
    'void LLFloaterIMSession::addP2PSessionParticipants(',
    'void LLFloaterIMSession::onClose(',
)
OPTIONAL_METHODS = (
    'bool LLFloaterIMSession::supportsNativeIMTranslation(',
    'bool LLFloaterIMSession::canSendIMToSession(',
    'bool LLFloaterIMSession::canSendNativeIM(',
)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--revision', help='Historical production bodies; fixture and policy remain current')
    parser.add_argument('--source-root', type=Path, default=ROOT)
    parser.add_argument('--manager-revision', help='Historical addSession body only, for isolated promotion controls')
    parser.add_argument('--emit-source', type=Path)
    parser.add_argument('--output-dir', type=Path)
    args = parser.parse_args()
    root = args.source_root.resolve()
    path = 'indra/newview/llfloaterimsession.cpp'
    source = (subprocess.check_output(['git', 'show', f'{args.revision}:{path}'], cwd=root, text=True)
              if args.revision else (root / path).read_text())
    methods = []
    incoming_signature_adapter = False
    signatures = tuple(name for name in OPTIONAL_METHODS if name in source) + METHODS
    for signature in signatures:
        start = source.index(signature)
        # Production member definitions end at column zero, unlike inner blocks.
        method = source[start:source.index('\n}', start) + 2]
        if signature.startswith('void LLFloaterIMSession::translateIncomingIM(') and 'message_token' not in method[:method.index('{')]:
            method = method.replace('bool is_region_msg)', 'bool is_region_msg, const std::string& /*message_token*/)', 1)
            incoming_signature_adapter = True
        methods.append(method)
    manager_path = 'indra/newview/llimview.cpp'
    manager_revision = args.manager_revision or args.revision
    manager_source = (subprocess.check_output(['git', 'show', f'{manager_revision}:{manager_path}'], cwd=root, text=True)
                      if manager_revision else (root / manager_path).read_text())
    manager_signature = ('LLUUID LLIMMgr::addSession(\n    const std::string& name,\n'
                         '    EInstantMessage dialog,\n    const LLUUID& other_participant_id,\n'
                         '    const std::vector<LLUUID>& ids,')
    start = manager_source.index(manager_signature)
    manager_method = manager_source[start:manager_source.index('\n}', start) + 2]
    generated = (HERE / 'alnativeimtranslationsession_test.cpp').read_text().replace(
        '// @PRODUCTION_SESSION_METHODS@', '\n\n'.join(methods)).replace(
        '// @PRODUCTION_IM_MANAGER_METHOD@', manager_method)
    receipt = {
        'revision': args.revision or 'working_tree',
        'source_root': str(root),
        'source_sha': subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=root, text=True).strip(),
        'source_sha256': hashlib.sha256(source.encode()).hexdigest(),
        'manager_revision': manager_revision or 'working_tree',
        'manager_source_sha256': hashlib.sha256(manager_source.encode()).hexdigest(),
        'manager_method_sha256': hashlib.sha256(manager_method.encode()).hexdigest(),
        'methods': {name: hashlib.sha256(body.encode()).hexdigest() for name, body in zip(signatures, methods)},
        'fixture_sha256': hashlib.sha256((HERE / 'alnativeimtranslationsession_test.cpp').read_bytes()).hexdigest(),
        'policy_sha256': hashlib.sha256((root / 'indra/newview/alnativeimtranslationpolicy.h').read_bytes()).hexdigest(),
        'boundaries': 'Captured translation requests/results, controls, session rows/model sends, session map/creation notifications and floater registry; no Apple service, UI or network',
        'baseline_incoming_signature_adapter_only': incoming_signature_adapter,
    }

    def emit(path):
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(generated)
        path.with_suffix('.json').write_text(json.dumps(receipt, indent=2) + '\n')

    if args.emit_source:
        emit(args.emit_source.resolve())
        return 0

    def run(directory):
        directory.mkdir(parents=True, exist_ok=True)
        cpp = directory / 'native_im_session_actual.cpp'
        binary = directory / 'native_im_session_actual'
        emit(cpp)
        command = ['clang++', '-std=c++23', '-Wall', '-Wextra', '-Werror',
                   '-Wno-unused-parameter', '-fsanitize=address,undefined',
                   '-fno-sanitize-recover=undefined', '-fno-omit-frame-pointer', '-g',
                   '-I', str(root / 'indra/newview'), str(cpp), '-o', str(binary)]
        receipt['compile_command'] = command
        def execute(command, name):
            result = subprocess.run(command, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
            (directory / f'{name}.log').write_text(result.stdout)
            print(result.stdout, end='')
            return result

        result = execute(command, 'compile')
        receipt['compile_exit'] = result.returncode
        if not result.returncode:
            receipt['run_command'] = [str(binary)]
            result = execute([str(binary)], 'run')
            receipt['run_exit'] = result.returncode
            receipt['run_summary'] = result.stdout.strip()
        cpp.with_suffix('.json').write_text(json.dumps(receipt, indent=2) + '\n')
        return result.returncode

    if args.output_dir:
        return run(args.output_dir.resolve())
    with tempfile.TemporaryDirectory(prefix='alchemy-native-im-session-') as directory:
        return run(Path(directory))


if __name__ == '__main__':
    raise SystemExit(main())
