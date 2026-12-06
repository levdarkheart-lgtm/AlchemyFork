#!/usr/bin/env python3
"""PPD784: actual voice-channel and initVoiceChannel bodies under ASan/UBSan."""
import argparse
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[3]
HERE = Path(__file__).resolve().parent


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--revision')
    parser.add_argument('--output-dir', type=Path)
    args = parser.parse_args()

    def read(path):
        return (subprocess.check_output(['git', 'show', f'{args.revision}:{path}'], cwd=ROOT, text=True)
                if args.revision else (ROOT / path).read_text())

    source = read('indra/newview/llvoicechannel.cpp')
    header = read('indra/newview/llvoicechannel.h')
    handled = 'public LLHandleProvider<LLVoiceChannel>' in header
    dispatched = 'void LLVoiceChannelGroup::handleVoiceCallCapResult(' in source
    joined = 'void LLVoiceChannelGroup::joinNonSpatialChannel(' in source
    bodies = []
    signatures = [
        'LLVoiceChannel::LLVoiceChannel(', 'LLVoiceChannel::~LLVoiceChannel()',
        'LLVoiceChannel* LLVoiceChannel::getChannelByID(', 'void LLVoiceChannel::updateSessionID(',
        'void LLVoiceChannel::suspend()', 'void LLVoiceChannel::resume()',
        'void LLVoiceChannelGroup::activate()', 'void LLVoiceChannelGroup::requestChannelInfo()',
        'void LLVoiceChannelGroup::setChannelInfo(', 'void LLVoiceChannelGroup::voiceCallCapCoro(',
        'void LLVoiceChannelProximal::activate()',
    ]
    if joined:
        signatures.append('void LLVoiceChannelGroup::joinNonSpatialChannel(')
    if dispatched:
        signatures.append('void LLVoiceChannelGroup::handleVoiceCallCapResult(')
    for signature in signatures:
        start = source.index(signature)
        bodies.append(source[start:source.index('\n}', start) + 2])
    im = read('indra/newview/llimview.cpp')
    start = im.index('void LLIMModel::LLIMSession::initVoiceChannel(')
    bodies.append(im[start:im.index('\n}', start) + 2])
    cpp = (HERE / 'voice_channel_lifetime_fixture.cpp').read_text()
    cpp = f'#define HAS_HANDLE {int(handled)}\n#define HAS_DISPATCH {int(dispatched)}\n#define HAS_JOIN {int(joined)}\n' + cpp.replace('// @PRODUCTION_BODIES@', '\n\n'.join(bodies))

    def run(out):
        out.mkdir(parents=True, exist_ok=True)
        translation = out / 'voice_channel_actual.cpp'
        binary = out / 'voice_channel_actual'
        translation.write_text(cpp)
        subprocess.run(['clang++', '-std=c++20', '-Wall', '-Wextra', '-Werror', '-Wno-reorder-ctor',
                        '-Wno-unused-parameter', '-fsanitize=address,undefined',
                        '-fno-sanitize-recover=undefined', '-fno-omit-frame-pointer', '-g',
                        str(translation), '-o', str(binary)], check=True)
        codes = [subprocess.run([str(binary)] + mode).returncode
                 for mode in [[], ['--null-suspend'], ['--unregistered-update'], ['--delete-during-http']]]
        return next((code for code in codes if code), 0)

    if args.output_dir:
        return run(args.output_dir.resolve())
    with tempfile.TemporaryDirectory(prefix='alchemy-voice-channel-') as directory:
        return run(Path(directory))


if __name__ == '__main__':
    raise SystemExit(main())
