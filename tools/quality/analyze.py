#!/usr/bin/env python3
"""Run selected clang-tidy/Clang Analyzer checks on real native compile commands."""
import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import shlex
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]


def excluded_source(relative):
    parts = Path(relative).parts
    return (any(part in ('tests', 'test', 'dullahan', 'luau', 'generated') for part in parts)
            or relative.startswith('indra/llprimitive/third_party/'))


def baseline_compatible(baseline, result):
    return all(baseline.get(field) == result.get(field) for field in
               ('tool_version', 'config_sha256', 'scope_sha256', 'scope', 'selected_paths'))


def check_tool_version(executable, baseline, scope, allow_upgrade=False):
    """Reject tool drift before reading a database, creating output or running TUs."""
    version = subprocess.check_output([str(executable), '--version'], text=True).strip()
    if not re.search(rf'LLVM version {scope["llvm_major"]}\.', version):
        raise ValueError(f'Expected LLVM {scope["llvm_major"]}.x clang-tidy; got {version}')
    expected = baseline.get('tool_version')
    if not allow_upgrade and version != expected:
        raise ValueError(f'Exact analyzer baseline requires {expected!r}; got {version!r}. '
                         'Use the pinned toolchain; a deliberate upgrade requires '
                         '--write-baseline --allow-tool-upgrade and review of the new evidence.')
    return version


def source_provenance(root):
    dirty = subprocess.check_output(['git', '-C', str(root), 'status', '--porcelain',
                                     '--untracked-files=all', '--', 'indra'], text=True).splitlines()
    diff = subprocess.check_output(['git', '-C', str(root), 'diff', '--binary', 'HEAD', '--', 'indra'])
    untracked = subprocess.check_output(['git', '-C', str(root), 'ls-files', '--others',
                                         '--exclude-standard', '--', 'indra'], text=True).splitlines()
    return dict(source_dirty=dirty, source_diff_sha256=hashlib.sha256(diff).hexdigest(),
                untracked_source_sha256={path: hashlib.sha256((root / path).read_bytes()).hexdigest()
                                         for path in untracked if (root / path).is_file()})


def clean_arguments(arguments):
    """Remove compiled PCH use: Apple PCHs cannot be loaded by upstream LLVM."""
    result = []
    i = 0
    while i < len(arguments):
        if arguments[i:i + 3] == ['-Xclang', '-include-pch', '-Xclang']:
            i += 4
        elif arguments[i] == '-include-pch':
            i += 2
        elif arguments[i] in ('-Werror', '-fpch-instantiate-templates'):
            i += 1
        else:
            result.append(arguments[i])
            i += 1
    return result + ['-Wno-error']


def select_commands(database, root, scope, all_files=False):
    selected = {}
    excluded = Counter()
    wanted = set(scope['files'])
    for entry in database:
        file = Path(entry['file'])
        if not file.is_absolute():
            file = Path(entry['directory']) / file
        try:
            relative = file.resolve().relative_to(root.resolve()).as_posix()
        except ValueError:
            excluded['outside_checkout'] += 1
            continue
        args = entry.get('arguments') or shlex.split(entry['command'])
        if not any('CMAKE_INTDIR' in arg and scope['configuration'] in arg for arg in args):
            excluded['other_configuration'] += 1
            continue
        output = entry.get('output', '')
        if not output and '-o' in args:
            output = args[args.index('-o') + 1]
        if scope.get('exclude_test_targets') and re.search(r'(?:^|/)CMakeFiles/[^/]+_tests?\.dir/', output):
            excluded['test_target'] += 1
            continue
        if not relative.startswith('indra/') or file.suffix not in ('.c', '.cpp', '.mm', '.m'):
            excluded['non_cfamily'] += 1
            continue
        if excluded_source(relative):
            excluded['vendor_generated_or_test'] += 1
            continue
        if not all_files and relative not in wanted and not any(
                relative.startswith(rule['path']) and file.suffix in rule['extensions']
                for rule in scope.get('prefixes', [])):
            excluded['outside_initial_scope'] += 1
            continue
        if '-arch' not in args or args[args.index('-arch') + 1] != 'arm64':
            raise ValueError(f'Not a native ARM64 compile command: {relative}')
        selected[relative] = dict(entry, file=str(file.resolve()), arguments=clean_arguments(args))
        selected[relative].pop('command', None)
    missing = wanted - selected.keys() if not all_files else set()
    if missing:
        raise ValueError('Scope files missing from Release compilation database: ' + ', '.join(sorted(missing)))
    if not selected:
        raise ValueError('No translation units selected; empty analysis cannot pass')
    return selected, dict(excluded)


def normalize_diagnostics(document, root):
    findings = []
    errors = []
    for diagnostic in document.get('Diagnostics', []):
        name = diagnostic['DiagnosticName']
        message = diagnostic['DiagnosticMessage']
        if diagnostic.get('Level') in ('Error', 'Fatal') or name == 'clang-diagnostic-error':
            errors.append(message['Message'])
            continue
        # Compiler warnings are still visible in the raw per-TU logs. They are
        # governed by the real compiler build; this gate selects tidy checks.
        if name.startswith('clang-diagnostic-'):
            continue
        file = Path(message.get('FilePath', ''))
        try:
            relative = file.resolve().relative_to(root.resolve()).as_posix()
        except ValueError:
            continue
        if not relative.startswith('indra/') or excluded_source(relative):
            continue
        data = file.read_bytes()
        offset = int(message.get('FileOffset', 0))
        line = data[:offset].count(b'\n') + 1
        lines = data.splitlines()
        source_line = lines[line - 1].decode(errors='replace').strip() if line <= len(lines) else ''
        identity = [relative, name, message['Message'], source_line]
        fingerprint = hashlib.sha256(json.dumps(identity).encode()).hexdigest()
        findings.append(dict(path=relative, line=line, check=name,
                             message=message['Message'], source_line=source_line,
                             fingerprint=fingerprint))
    return findings, errors


def new_findings(findings, baseline):
    allowed = Counter(item['fingerprint'] for item in baseline.get('findings', []))
    result = []
    for finding in findings:
        key = finding['fingerprint']
        if allowed[key]:
            allowed[key] -= 1
        else:
            result.append(finding)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build-dir', type=Path)
    parser.add_argument('--clang-tidy', default=os.environ.get('CLANG_TIDY', 'clang-tidy'))
    parser.add_argument('--output', type=Path, default=ROOT / 'artifacts/quality')
    parser.add_argument('--baseline', type=Path, default=ROOT / 'tools/quality/baseline.json')
    parser.add_argument('--write-baseline', action='store_true', help='explicit intentional baseline update; review the diff')
    parser.add_argument('--allow-tool-upgrade', action='store_true',
                        help='deliberate reviewed upgrade only; requires --write-baseline')
    parser.add_argument('--check-toolchain', action='store_true',
                        help='check exact analyzer identity only, before configure/build/scan')
    parser.add_argument('--all', action='store_true', help='analyze all first-party Release TUs in database; broader than initial baseline')
    parser.add_argument('--jobs', type=int, default=2)
    parser.add_argument('--timeout', type=int, default=300, help='per-TU seconds; timeout is an error')
    args = parser.parse_args()
    if platform.system() != 'Darwin' or platform.machine() != 'arm64':
        parser.error('Analysis requires native Apple Silicon macOS and its real compilation database')
    if args.jobs < 1 or args.timeout < 1:
        parser.error('jobs and timeout must be positive')
    if args.allow_tool_upgrade and not args.write_baseline:
        parser.error('--allow-tool-upgrade requires --write-baseline')
    if not args.check_toolchain and args.build_dir is None:
        parser.error('--build-dir is required unless --check-toolchain is selected')
    try:
        scope = json.loads((ROOT / 'tools/quality/scope.json').read_text())
        baseline = json.loads(args.baseline.read_text()) if args.baseline.exists() else {}
        version = check_tool_version(args.clang_tidy, baseline, scope, args.allow_tool_upgrade)
        if args.check_toolchain:
            print(f'Analyzer toolchain preflight passed: {version.splitlines()[0]}')
            return 0
        import yaml
        database = json.loads((args.build_dir / 'compile_commands.json').read_text())
        selected, excluded = select_commands(database, ROOT, scope, args.all)
        provenance = source_provenance(ROOT)
        if args.write_baseline and provenance['source_dirty']:
            raise ValueError('Baseline writes require clean indra sources; commit or isolate source changes first')
        args.output.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(prefix='alchemy-analysis-') as temp:
            temp = Path(temp)
            (temp / 'compile_commands.json').write_text(json.dumps(list(selected.values())))
            def run(item):
                relative, entry = item
                stem = relative.replace('/', '_')
                receipt = args.output / (stem + '.yaml')
                receipt.unlink(missing_ok=True)
                command = [args.clang_tidy, entry['file'], '-p', str(temp),
                           '--config-file=' + str(ROOT / '.clang-tidy'),
                           '--export-fixes=' + str(receipt.resolve())]
                try:
                    proc = subprocess.run(command, capture_output=True, text=True, timeout=args.timeout)
                    (args.output / (stem + '.log')).write_text(proc.stdout + proc.stderr)
                    document = yaml.safe_load(receipt.read_text()) if receipt.exists() else {}
                    findings, errors = normalize_diagnostics(document or {}, ROOT)
                    if proc.returncode:
                        errors.append(f'clang-tidy exit {proc.returncode}; see {stem}.log')
                    return dict(path=relative, findings=findings, errors=errors)
                except (OSError, subprocess.TimeoutExpired, ValueError, yaml.YAMLError) as exc:
                    return dict(path=relative, findings=[], errors=[str(exc)])
            with ThreadPoolExecutor(max_workers=args.jobs) as pool:
                receipts = list(pool.map(run, sorted(selected.items())))
        # Shared header findings are emitted by several TUs. Count each source
        # location once, while preserving distinct repeated diagnostics per file.
        unique = {}
        for receipt in receipts:
            for item in receipt['findings']:
                unique[(item['fingerprint'], item['line'])] = item
        findings = sorted(unique.values(), key=lambda item: (item['path'], item['line'], item['check']))
        failures = [dict(path=item['path'], errors=item['errors']) for item in receipts if item['errors']]
        config_hash = hashlib.sha256((ROOT / '.clang-tidy').read_bytes()).hexdigest()
        result = dict(version=1, source_commit=subprocess.check_output(['git', '-C', str(ROOT), 'rev-parse', 'HEAD'], text=True).strip(),
                      source_tree=subprocess.check_output(['git', '-C', str(ROOT), 'rev-parse', 'HEAD:indra'], text=True).strip(),
                      tool_version=version, config_sha256=config_hash, scope='all' if args.all else 'initial',
                      scope_sha256=hashlib.sha256((ROOT / 'tools/quality/scope.json').read_bytes()).hexdigest(),
                      selected_paths=sorted(selected), **provenance,
                      database_entries=len(database), selected=len(selected), analyzed=len(receipts) - len(failures),
                      excluded=excluded, units=[dict(path=item['path'], errors=item['errors']) for item in receipts],
                      failures=failures, findings=findings)
        if args.write_baseline and not failures:
            args.baseline.write_text(json.dumps(result, indent=2) + '\n')
        baseline = json.loads(args.baseline.read_text()) if args.baseline.exists() else {}
        if not baseline_compatible(baseline, result):
            failures.append(dict(path='baseline', errors=['Tool, checks or selected coverage differs; explicit reviewed baseline refresh required']))
        added = new_findings(findings, baseline)
        result['new_findings'] = added
        (args.output / 'report.json').write_text(json.dumps(result, indent=2) + '\n')
        print(f'Analysis: {result["analyzed"]}/{len(selected)} TUs; {len(findings)} selected findings, {len(added)} new; {len(failures)} failures')
        print(f'Report: {args.output / "report.json"}')
        for item in added:
            print(f'{item["path"]}:{item["line"]}: {item["check"]}: {item["message"]}')
        return 1 if failures or added else 0
    except (OSError, ValueError, KeyError, ImportError, subprocess.CalledProcessError) as exc:
        print(f'Analysis unavailable: {exc}', file=sys.stderr)
        return 2


if __name__ == '__main__':
    sys.exit(main())
