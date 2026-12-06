#!/usr/bin/env python3
"""PPD783: execute actual WebRTC provisioning/state bodies with CPU boundaries."""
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
    path = 'indra/newview/llvoicewebrtc.cpp'
    source = (subprocess.check_output(['git', 'show', f'{args.revision}:{path}'], cwd=ROOT, text=True)
              if args.revision else (ROOT / path).read_text())
    signatures = [
        'void LLWebRTCVoiceClient::OnConnectionFailure(',
        'void LLWebRTCVoiceClient::OnConnectionShutDown(',
        'void LLVoiceWebRTCConnection::breakVoiceConnectionCoro(',
        'void LLVoiceWebRTCSpatialConnection::requestVoiceConnection()',
        'void LLVoiceWebRTCConnection::OnVoiceConnectionRequestSuccess(',
        'bool LLVoiceWebRTCConnection::connectionStateMachine()',
        'void LLVoiceWebRTCAdHocConnection::requestVoiceConnection()',
    ]
    bodies = []
    for signature in signatures:
        start = source.index(signature)
        bodies.append(source[start:source.index('\n}', start) + 2])
    cpp = (HERE / 'voice_provisioning_fixture.cpp').read_text().replace('// @PRODUCTION_BODIES@', '\n\n'.join(bodies))

    def run(out):
        out.mkdir(parents=True, exist_ok=True)
        translation = out / 'voice_provisioning_actual.cpp'
        binary = out / 'voice_provisioning_actual'
        translation.write_text(cpp)
        subprocess.run(['clang++', '-std=c++20', '-Wall', '-Wextra', '-Werror',
                        '-Wno-unused-parameter', '-fsanitize=address,undefined',
                        '-fno-sanitize-recover=undefined', '-fno-omit-frame-pointer', '-g',
                        str(translation), '-o', str(binary)], check=True)
        result = subprocess.run([str(binary)])
        null_result = subprocess.run([str(binary), '--null-region'])
        return result.returncode or null_result.returncode
    if args.output_dir:
        return run(args.output_dir.resolve())
    with tempfile.TemporaryDirectory(prefix='alchemy-voice-provisioning-') as directory:
        return run(Path(directory))


if __name__ == '__main__':
    raise SystemExit(main())
