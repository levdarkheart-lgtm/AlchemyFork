#!/usr/bin/env python3
"""Compile actual texture HTTP failure/route branches under ASan/UBSan, no network."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[3]
HERE = Path(__file__).resolve().parent


def block(source, signature):
    start = source.index(signature)
    opening = source.index('{', start)
    depth = 0
    for index in range(opening, len(source)):
        if source[index] == '{':
            depth += 1
        elif source[index] == '}':
            depth -= 1
            if depth == 0:
                return source[start:index + 1]
    raise ValueError(f'Unclosed actual source block: {signature}')


def generate(source_file):
    source = source_file.read_text()
    # Keep both outer production predicates and every failure arm. Only the
    # unrelated successful-body copy/decode suffix is omitted from this fixture.
    start = source.index('    if (mState == WAIT_HTTP_REQ)')
    end = source.index('            // Clear the url since we\'re done with the fetch', start)
    failure = source[start:end] + '\n        }\n    }\n    return false;'
    constants_start = source.index('    static const LLCore::HttpStatus http_not_found')
    constants_end = source.index('    LLMutexLock lock(&mWorkMutex)', constants_start)
    constants = source[constants_start:constants_end]
    bodies = ['bool LLTextureFetchWorker::waitStep(S32 param)\n{\n' + constants + failure + '\n}',
              'bool LLTextureFetchWorker::loadStep()\n{\n' + block(source, '    if (mState == LOAD_FROM_NETWORK)') + '\nreturn false;\n}',
              'bool LLTextureFetchWorker::resourceStep()\n{\n' + block(source, '    if (mState == WAIT_HTTP_RESOURCE)') + '\nreturn false;\n}']
    semaphores = '\n'.join(block(source, signature) for signature in
                           ('    bool acquireHttpSemaphore()', '    void releaseHttpSemaphore()'))
    fixture = (HERE / 'texture_http_route_fixture.cpp').read_text()
    return fixture.replace('// @SEMAPHORES@', semaphores).replace('// @PRODUCTION@', '\n\n'.join(bodies))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source-file', type=Path, default=ROOT / 'indra/newview/lltexturefetch.cpp')
    parser.add_argument('--emit-source', type=Path)
    parser.add_argument('--output-dir', type=Path)
    args = parser.parse_args()
    source = generate(args.source_file.resolve())
    if args.emit_source:
        args.emit_source.parent.mkdir(parents=True, exist_ok=True)
        args.emit_source.write_text(source)
        return 0

    def run(directory):
        directory.mkdir(parents=True, exist_ok=True)
        generated, binary = directory / 'texture_http_route_actual.cpp', directory / 'texture_http_route_actual'
        generated.write_text(source)
        receipt = {'source_file': str(args.source_file.resolve()),
                   'source_sha256': hashlib.sha256(args.source_file.read_bytes()).hexdigest(),
                   'fixture_sha256': hashlib.sha256((HERE / 'texture_http_route_fixture.cpp').read_bytes()).hexdigest(),
                   'generated_sha256': hashlib.sha256(source.encode()).hexdigest(),
                   'scope': 'Actual WAIT_HTTP_REQ failure prefix, LOAD_FROM_NETWORK, WAIT_HTTP_RESOURCE and acquire/release bodies; facades only for transport/image/settings/region boundaries.',
                   'network_or_device_requests': False, 'runs': []}
        commands = [('compile', ['/usr/bin/c++', '-std=c++20', '-O1', '-g', '-Wall', '-Wextra', '-Werror',
                                  '-Wno-unused-parameter', '-fsanitize=address,undefined', '-fno-sanitize-recover=undefined',
                                  '-fno-omit-frame-pointer', str(generated), '-o', str(binary)])]
        for mode in ('routing-only', 'semaphore-only', 'all'):
            commands.append((mode, [str(binary)] + ([] if mode == 'all' else ['--' + mode])))
        result_code = 0
        for name, command in commands:
            result = subprocess.run(command, text=True, capture_output=True)
            (directory / f'{name}.stdout').write_text(result.stdout)
            (directory / f'{name}.stderr').write_text(result.stderr)
            receipt['runs'].append({'stage': name, 'command': command, 'exit': result.returncode})
            (directory / 'receipt.json').write_text(json.dumps(receipt, indent=2) + '\n')
            print(name, 'exit', result.returncode)
            print(result.stdout, end='')
            if result.returncode:
                result_code = result.returncode
                if name == 'compile':
                    print(result.stderr, end=''); break
        return result_code

    if args.output_dir:
        return run(args.output_dir.resolve())
    with tempfile.TemporaryDirectory(prefix='alchemy-texture-http-route-') as directory:
        return run(Path(directory))


if __name__ == '__main__':
    raise SystemExit(main())
