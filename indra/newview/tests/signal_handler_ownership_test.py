#!/usr/bin/env python3
"""Generate the real SDL signal-restoration body over native signal/process I/O.

Link the generated source to llcommon. The only substituted boundary is the
sigaction call made by restoreErrorTrap: it normally calls the real syscall,
and can inject a deterministic failed installation. No viewer is launched.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[3]
HERE = Path(__file__).resolve().parent


def extract(source):
    masked = re.sub(r'//[^\n]*|/\*[\s\S]*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'',
                    lambda match: re.sub(r'[^\n]', ' ', match[0]), source)
    signature = 'bool LLAppViewerSDL::restoreErrorTrap()'
    start = masked.index(signature)
    opening = masked.index('{', start)
    depth = 0
    for end in range(opening, len(masked)):
        depth += (masked[end] == '{') - (masked[end] == '}')
        if not depth:
            return source[start:end + 1]
    raise ValueError('Unclosed production restoreErrorTrap body')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source-root', type=Path, default=ROOT)
    parser.add_argument('--revision', help='Historical production body for a red control')
    parser.add_argument('--emit-source', required=True, type=Path)
    args = parser.parse_args()
    root = args.source_root.resolve()
    path = 'indra/newview/llappviewersdl.cpp'
    source = (subprocess.check_output(['git', '-C', str(root), 'show', f'{args.revision}:{path}'], text=True)
              if args.revision else (root / path).read_text())
    body = extract(source)
    fixture = (HERE / 'signal_handler_ownership_fixture.cpp').read_text()
    assert fixture.count('// @PRODUCTION_RESTORE@') == 1
    args.emit_source.parent.mkdir(parents=True, exist_ok=True)
    args.emit_source.write_text(fixture.replace('// @PRODUCTION_RESTORE@', body))
    print(json.dumps({'revision': args.revision or 'working-tree',
                      'body_sha256': hashlib.sha256(body.encode()).hexdigest(),
                      'source': str(args.emit_source),
                      'boundary': 'actual SDL restore body, real sigaction/LLProcess/Boost, injectable syscall failure'}))


if __name__ == '__main__':
    main()
