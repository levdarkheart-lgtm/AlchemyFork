#!/usr/bin/env python3
"""PPD789: actual ChatterBox invitation handler with deterministic IM boundaries."""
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
    path = 'indra/newview/llimview.cpp'
    source = (subprocess.check_output(['git', 'show', f'{args.revision}:{path}'], cwd=ROOT, text=True)
              if args.revision else (ROOT / path).read_text())
    start = source.index('class LLViewerChatterBoxInvitation :')
    handler = source[start:source.index('\n};', start) + 3]
    cpp = (HERE / 'conference_invitation_fixture.cpp').read_text().replace('// @PRODUCTION_HANDLER@', handler)

    def run(out):
        out.mkdir(parents=True, exist_ok=True)
        translation = out / 'conference_invitation_actual.cpp'
        binary = out / 'conference_invitation_actual'
        translation.write_text(cpp)
        subprocess.run(['clang++', '-std=c++20', '-Wall', '-Wextra', '-Werror',
                        '-Wno-unused-parameter', '-fsanitize=address,undefined',
                        '-fno-sanitize-recover=undefined', '-fno-omit-frame-pointer', '-g',
                        str(translation), '-o', str(binary)], check=True)
        return subprocess.run([str(binary)]).returncode

    if args.output_dir:
        return run(args.output_dir.resolve())
    with tempfile.TemporaryDirectory(prefix='alchemy-conference-invitation-') as directory:
        return run(Path(directory))


if __name__ == '__main__':
    raise SystemExit(main())
