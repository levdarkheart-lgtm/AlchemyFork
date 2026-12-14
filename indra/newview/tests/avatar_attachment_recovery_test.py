#!/usr/bin/env python3
"""PPD-837: execute actual avatar/region recovery bodies over controlled I/O."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile
from seed_capability_grant_contract_test import body

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]


def generate(root):
    avatar = (root / 'indra/newview/llvoavatar.cpp').read_text()
    region = (root / 'indra/newview/llviewerregion.cpp').read_text()
    names = [(avatar, 'LLVOAvatar::updateAttachmentRecovery'),
             (region, 'LLViewerRegion::requestAttachmentRecovery'),
             (region, 'LLViewerRegion::cancelAttachmentRecovery'),
             (region, 'LLViewerRegion::resetInterestList')]
    parts = {name: body(source, name) for source, name in names}
    if not all(parts.values()):
        raise ValueError('Missing actual recovery owner body')
    # Fail closed if lifecycle/caller integration disappears. These checks do
    # not replace execution of the actual poll/dispatch/retirement bodies below.
    idle = body(avatar, 'LLVOAvatar::idleUpdate')
    if idle.count('updateAttachmentRecovery();') != 1 or idle.index('updateAttachmentRecovery();') > idle.index('updateCharacter('):
        raise ValueError('Recovery must run before throttled character/loading work')
    for name in ['LLViewerRegion::setSeedCapability', 'LLViewerRegion::setCapability',
                 'LLViewerRegion::setInterestListMode', 'LLViewerRegion::~LLViewerRegion',
                 'LLViewerRegion::updateNetStats']:
        text = body(region, name)
        if not text or 'cancelAttachmentRecovery();' not in text:
            raise ValueError('Missing cancellation integration: ' + name)
    fixture = (HERE / 'avatar_attachment_recovery_fixture.cpp').read_text()
    return fixture.replace('// @PRODUCTION@', '\n\n'.join(parts.values())), {
        name: hashlib.sha256(text.encode()).hexdigest() for name, text in parts.items()}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source-root', type=Path, default=ROOT)
    parser.add_argument('--emit-source', type=Path)
    parser.add_argument('--negative-control', action='store_true', help='Also verify that the former mismatched visibility clock fails')
    args = parser.parse_args()
    source, hashes = generate(args.source_root.resolve())
    print(json.dumps({'body_sha256': hashes, 'boundaries': 'controlled UUID/object/world/HTTP/coroutine I/O; actual owner methods and production fixed-storage policy'}))
    if args.emit_source:
        args.emit_source.parent.mkdir(parents=True, exist_ok=True)
        args.emit_source.write_text(source)
        return 0
    with tempfile.TemporaryDirectory(prefix='alchemy-attachment-recovery-') as name:
        path = Path(name)
        cpp, exe = path/'fixture.cpp', path/'fixture'
        cpp.write_text(source)
        subprocess.run(['clang++', '-std=c++20', '-Wall', '-Wextra', '-Werror',
                        '-fsanitize=address,undefined', '-fno-sanitize-recover=undefined',
                        '-fno-omit-frame-pointer', '-g', '-I'+str(args.source_root.resolve()/'indra/newview'),
                        str(cpp), '-o', str(exe)], check=True)
        result = subprocess.run([str(exe)])
        if result.returncode or not args.negative_control:
            return result.returncode
        bad = source.replace('static_cast<U32>(LLDrawable::getCurrentFrame())', 'gFrameCount', 1)
        if bad == source:
            raise ValueError('Missing actual visibility gate for negative control')
        cpp.write_text(bad)
        subprocess.run(['clang++', '-std=c++20', '-Wall', '-Wextra', '-Werror',
                        '-fsanitize=address,undefined', '-fno-sanitize-recover=undefined',
                        '-fno-omit-frame-pointer', '-g', '-I'+str(args.source_root.resolve()/'indra/newview'),
                        str(cpp), '-o', str(exe)], check=True)
        rejected = subprocess.run([str(exe)], capture_output=True, text=True)
        if rejected.returncode != 1 or 'LLCoros::pending.size() == 1' not in rejected.stderr:
            raise RuntimeError('Bad visibility-clock control did not fail the affected owner gate: '+rejected.stderr)
        print('Negative control: mismatched visibility clock rejected by actual avatar recovery gate')
        return 0


if __name__ == '__main__':
    raise SystemExit(main())
