#!/usr/bin/env python3
"""Provide the exact baseline analyzer without changing a Homebrew keg or opt link."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import shutil
import subprocess
import sys
import tarfile
import tempfile
import urllib.error
import urllib.parse
import urllib.request

ROOT = Path(__file__).resolve().parents[2]
PIN = Path(__file__).with_name('llvm-toolchain.json')


def sha256(path):
    digest = hashlib.sha256()
    with Path(path).open('rb') as stream:
        for data in iter(lambda: stream.read(1024 * 1024), b''):
            digest.update(data)
    return digest.hexdigest()


def expected_version(baseline, pin, allow_upgrade=False):
    expected = baseline.get('tool_version')
    if expected != pin['tool_version'] and not allow_upgrade:
        raise ValueError('Toolchain pin and analyzer baseline differ; complete the reviewed upgrade procedure')
    return pin['tool_version']


def check_version(tool, expected):
    actual = subprocess.check_output([str(tool), '--version'], text=True).strip()
    if actual != expected:
        raise ValueError(f'Exact analyzer version mismatch: expected {expected!r}; got {actual!r}')
    return actual


def platform_spec(pin, macos=None, machine=None):
    machine = machine or platform.machine()
    macos = macos or platform.mac_ver()[0]
    if machine != 'arm64' or not macos:
        raise ValueError('Pinned analyzer requires native Apple Silicon macOS')
    major = macos.split('.')[0]
    if major not in pin['platforms']:
        raise ValueError(f'No reviewed analyzer bottle for macOS {macos}; do not substitute another OS bottle')
    return pin['platforms'][major]


def fetch_bottle(package, spec, tag, downloads):
    """Anonymous public GHCR access; bearer values never enter receipts or argv."""
    name = f'{package}--{spec["version"]}.{tag}.bottle.tar.gz'
    archive = downloads / name
    if archive.exists():
        if sha256(archive) != spec['sha256']:
            raise ValueError(f'Cached bottle checksum mismatch: {archive}; remove that file and retry')
        return archive
    scope = f'repository:homebrew/core/{package}:pull'
    query = urllib.parse.urlencode({'service': 'ghcr.io', 'scope': scope})
    token_request = urllib.request.Request('https://ghcr.io/token?' + query,
                                           headers={'User-Agent': 'Alchemy-quality-toolchain'})
    with urllib.request.urlopen(token_request, timeout=60) as response:
        token = json.load(response)['token']
    url = f'https://ghcr.io/v2/homebrew/core/{package}/blobs/sha256:{spec["sha256"]}'
    request = urllib.request.Request(url, headers={'Authorization': 'Bearer ' + token,
                                                   'User-Agent': 'Alchemy-quality-toolchain'})
    temporary = archive.with_suffix(archive.suffix + '.partial')
    digest = hashlib.sha256()
    total = 0
    try:
        with urllib.request.urlopen(request, timeout=60) as response, temporary.open('wb') as output:
            for data in iter(lambda: response.read(1024 * 1024), b''):
                total += len(data)
                if total > 1024 * 1024 * 1024:
                    raise ValueError(f'{package} bottle exceeds the reviewed 1GiB download bound')
                digest.update(data)
                output.write(data)
        if digest.hexdigest() != spec['sha256']:
            raise ValueError(f'Downloaded {package} bottle checksum mismatch')
        temporary.replace(archive)
    finally:
        temporary.unlink(missing_ok=True)
    return archive


def wanted_member(name, package, version):
    prefix = f'{package}/{version}/'
    if not name.startswith(prefix):
        return False
    relative = name[len(prefix):]
    if package == 'llvm':
        return (relative in ('bin/clang-tidy', 'lib/libLLVM.23.1.dylib',
                             'lib/libclang-cpp.23.1.dylib', '.brew/llvm.rb',
                             'INSTALL_RECEIPT.json', 'LICENSE.TXT')
                or relative.startswith('lib/clang/23/include/'))
    return (relative.startswith(f'lib/lib{package}') and '.dylib' in relative
            or relative in ('LICENSE', 'LICENSE.txt', 'LICENSE.TXT', 'INSTALL_RECEIPT.json'))


def extract_tools(archive, package, spec, destination):
    count = 0
    total = 0
    with tarfile.open(archive, 'r|gz') as stream:
        for member in stream:
            if not wanted_member(member.name, package, spec['version']):
                continue
            if not (member.isfile() or member.isdir() or member.issym()):
                raise ValueError(f'Unexpected selected archive entry: {member.name}')
            total += member.size
            if total > 2 * 1024 * 1024 * 1024:
                raise ValueError(f'Selected {package} tool files exceed the reviewed extraction bound')
            stream.extract(member, path=destination, filter='data')
            count += 1
    if not count:
        raise ValueError(f'Pinned bottle has no expected {package} tool files')


def file_receipts(directory):
    receipts = {}
    for path in sorted(directory.rglob('*')):
        relative = path.relative_to(directory).as_posix()
        if relative == 'receipt.json' or path.is_dir():
            continue
        if path.is_symlink():
            receipts[relative] = dict(symlink=os.readlink(path))
        elif path.is_file():
            receipts[relative] = dict(sha256=sha256(path))
    return receipts


def verify_cache(directory, pin_hash, expected):
    receipt = json.loads((directory / 'receipt.json').read_text())
    if receipt.get('pin_sha256') != pin_hash or receipt.get('files') != file_receipts(directory):
        raise ValueError(f'Analyzer cache contents do not match their pinned receipt: {directory}')
    check_version(directory / 'clang-tidy', expected)
    return directory / 'clang-tidy'


def install(pin, spec, cache, pin_hash, expected):
    downloads = cache / 'downloads'
    downloads.mkdir(parents=True, exist_ok=True)
    target = cache / f'{spec["tag"]}-{pin_hash[:16]}'
    if target.exists():
        return verify_cache(target, pin_hash, expected)
    with tempfile.TemporaryDirectory(prefix='install-', dir=cache) as temporary:
        staging = Path(temporary)
        for package, package_spec in spec['packages'].items():
            print(f'Preparing pinned {package} {package_spec["version"]} ({spec["tag"]})', file=sys.stderr)
            archive = fetch_bottle(package, package_spec, spec['tag'], downloads)
            extract_tools(archive, package, package_spec, staging)
        llvm = staging / 'llvm' / pin['version']
        required = [llvm / 'bin/clang-tidy', llvm / 'lib/libLLVM.23.1.dylib',
                    llvm / 'lib/libclang-cpp.23.1.dylib', llvm / 'lib/clang/23/include/stddef.h']
        required += [staging / name / item['version'] / 'lib' for name, item in spec['packages'].items()
                     if name != 'llvm']
        if any(not path.exists() for path in required):
            raise ValueError('Pinned bottles did not supply all analyzer libraries/resources')
        # Preserve the Homebrew binaries and their hashes. dyld searches these
        # private library directories, including for the bottles' absolute opt
        # dependencies, without pouring, relinking or editing any host keg.
        launcher = '''#!/usr/bin/env python3
import os
from pathlib import Path
import sys
root = Path(__file__).resolve().parent
paths = [root / %r, root / %r, root / %r]
env = dict(os.environ, DYLD_LIBRARY_PATH=os.pathsep.join(map(str, paths)))
os.execve(str(root / %r), [str(root / %r)] + sys.argv[1:], env)
''' % (f'llvm/{pin["version"]}/lib', f'z3/{spec["packages"]["z3"]["version"]}/lib',
       f'zstd/{spec["packages"]["zstd"]["version"]}/lib',
       f'llvm/{pin["version"]}/bin/clang-tidy', f'llvm/{pin["version"]}/bin/clang-tidy')
        (staging / 'clang-tidy').write_text(launcher)
        (staging / 'clang-tidy').chmod(0o755)
        check_version(staging / 'clang-tidy', expected)
        receipt = dict(pin_sha256=pin_hash, tool_version=expected, platform=spec['tag'],
                       formula_revision=pin['formula_revision'], packages=spec['packages'],
                       installation='isolated selected bottle files; private dyld library search; host Homebrew unchanged',
                       files=file_receipts(staging))
        (staging / 'receipt.json').write_text(json.dumps(receipt, indent=2) + '\n')
        shutil.move(str(staging), target)
    return verify_cache(target, pin_hash, expected)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--install', action='store_true', help='prepare the isolated pinned public bottles if absent')
    parser.add_argument('--allow-tool-upgrade', action='store_true',
                        help='deliberate reviewed pin upgrade; requires --install; never used by ordinary CI')
    parser.add_argument('--clang-tidy', type=Path, help='validate this explicitly selected existing analyzer instead')
    parser.add_argument('--cache-dir', type=Path, default=ROOT / '.cache/quality-llvm')
    parser.add_argument('--baseline', type=Path, default=ROOT / 'tools/quality/baseline.json')
    args = parser.parse_args()
    if args.allow_tool_upgrade and not args.install:
        parser.error('--allow-tool-upgrade requires --install')
    try:
        pin = json.loads(PIN.read_text())
        expected = expected_version(json.loads(args.baseline.read_text()), pin, args.allow_tool_upgrade)
        if args.clang_tidy:
            tool = args.clang_tidy.expanduser().resolve()
            check_version(tool, expected)
        else:
            if platform.system() != 'Darwin':
                raise ValueError('Pinned analyzer requires native Apple Silicon macOS')
            spec = platform_spec(pin)
            cache = args.cache_dir.expanduser().resolve()
            pin_hash = sha256(PIN)
            target = cache / f'{spec["tag"]}-{pin_hash[:16]}'
            if target.exists():
                tool = verify_cache(target, pin_hash, expected)
            elif args.install:
                tool = install(pin, spec, cache, pin_hash, expected)
            else:
                raise ValueError('Pinned analyzer is not prepared; rerun with --install or provide --clang-tidy')
        # stdout is intentionally only the explicit path for CI capture.
        print(tool)
        return 0
    except (OSError, ValueError, KeyError, subprocess.CalledProcessError,
            tarfile.TarError, urllib.error.URLError) as exc:
        print(f'Analyzer provisioning unavailable: {exc}', file=sys.stderr)
        return 2


if __name__ == '__main__':
    sys.exit(main())
