#!/usr/bin/env python3
"""Exact-build viewer sessions and fail-closed visual evidence gate (stdlib only).

This does not claim to inspect renderer state itself. Pass independently collected
runtime observations to `verify`; `gate` blocks captures without current proof.
"""
from __future__ import annotations

import argparse
import copy
import ctypes
import datetime as dt
import hashlib
import json
import math
import os
from pathlib import Path
import platform
import plistlib
import re
import shlex
import signal
import subprocess
import sys
import time
import urllib.parse
import xml.etree.ElementTree as ET


class QAError(Exception):
    pass


def fail(message: str) -> None:
    raise QAError(message)


def utc_now() -> dt.datetime:
    return dt.datetime.now(dt.timezone.utc)


def timestamp(value: str) -> dt.datetime:
    try:
        result = dt.datetime.fromisoformat(value.replace('Z', '+00:00'))
        if result.tzinfo is None:
            raise ValueError('timestamp requires timezone')
        return result.astimezone(dt.timezone.utc)
    except (TypeError, ValueError) as exc:
        fail(f'invalid UTC timestamp {value!r}: {exc}')


def sha_file(path: Path) -> str:
    h = hashlib.sha256()
    with path.open('rb') as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b''):
            h.update(block)
    return h.hexdigest()


def sha_data(data: object) -> str:
    return hashlib.sha256(json.dumps(data, sort_keys=True, separators=(',', ':')).encode()).hexdigest()


def absolute_file(value: str, what: str) -> Path:
    p = Path(value).expanduser()
    if not p.is_absolute():
        fail(f'{what} must use an explicit absolute path, not {value!r}')
    if not p.is_file():
        fail(f'{what} does not exist as a file: {p}')
    return p.resolve(strict=True)


def resolve_binary(value: str) -> dict:
    p = Path(value).expanduser()
    if not p.is_absolute():
        fail(f'Viewer path must be absolute: {value!r}')
    bundle = None
    bundle_id = None
    bundle_version = None
    if p.name.endswith('.app'):
        bundle = p.resolve(strict=True)
        try:
            with (bundle / 'Contents' / 'Info.plist').open('rb') as stream:
                info = plistlib.load(stream)
            name = info['CFBundleExecutable']
            if not isinstance(name, str) or name in ('', '.', '..') or '/' in name or '\\' in name:
                fail('Unsafe or missing CFBundleExecutable in Info.plist')
            exe = (bundle / 'Contents' / 'MacOS' / name).resolve(strict=True)
            root = (bundle / 'Contents' / 'MacOS').resolve(strict=True)
            if os.path.commonpath((str(exe), str(root))) != str(root):
                fail(f'CFBundleExecutable resolves outside app bundle: {exe}')
            bundle_id = info.get('CFBundleIdentifier')
            bundle_version = info.get('CFBundleShortVersionString')
        except (OSError, ValueError, KeyError, plistlib.InvalidFileException) as exc:
            fail(f'Invalid macOS .app bundle {bundle}: {exc}')
    else:
        exe = absolute_file(value, 'Viewer executable')
    if not exe.is_file() or not os.access(exe, os.X_OK):
        fail(f'Viewer executable is not executable: {exe}')
    return {'source_path': str(p), 'binary_path': str(exe), 'binary_sha256': sha_file(exe),
            'bundle_path': str(bundle) if bundle else None,
            'bundle_id': bundle_id, 'bundle_version': bundle_version}


def parse_slurl(s: str) -> dict:
    u = urllib.parse.urlsplit(s)
    if u.scheme.lower() != 'secondlife' or not u.netloc or u.username or u.password or u.port:
        fail('Require an explicit secondlife://REGION/X/Y/Z SLURL (no home/last or app command)')
    if u.query or u.fragment:
        fail('SLURL must not contain query or fragment')
    region = urllib.parse.unquote(u.netloc)
    parts = u.path.lstrip('/').split('/')
    if not region.strip() or len(parts) != 3:
        fail('SLURL must contain a region and all three coordinates: X/Y/Z')
    try:
        xyz = [float(x) for x in parts]
    except ValueError:
        fail('SLURL coordinates must be numeric')
    if not all(math.isfinite(x) for x in xyz) or not (0 <= xyz[0] <= 256 and 0 <= xyz[1] <= 256 and -1000 <= xyz[2] <= 10000):
        fail('SLURL coordinates are invalid or outside configured reasonable bounds')
    canonical = 'secondlife://' + urllib.parse.quote(region, safe='') + '/' + '/'.join(parts)
    return {'region': region, 'position': xyz, 'canonical_slurl': canonical}


def viewer_settings(viewer: dict, which: str) -> dict:
    """Validate explicit per-viewer LLControl overrides used for QA diagnostics."""
    settings = viewer.get('settings', {})
    if not isinstance(settings, dict):
        fail(f'viewers.{which}.settings must be a mapping')
    normalized = {}
    for key, value in settings.items():
        if not isinstance(key, str) or not re.fullmatch(r'[A-Za-z][A-Za-z0-9_.-]{0,127}', key):
            fail(f'Invalid viewers.{which}.settings control name {key!r}')
        if any(word in key.casefold() for word in ('password', 'credential', 'secret', 'token')):
            fail(f'Refusing sensitive-looking launch setting {key!r}')
        if isinstance(value, bool):
            normalized[key] = value
        elif isinstance(value, int):
            normalized[key] = value
        elif isinstance(value, float) and math.isfinite(value):
            normalized[key] = value
        elif isinstance(value, str) and len(value) <= 1024 and '\n' not in value and '\r' not in value:
            normalized[key] = value
        else:
            fail(f'Invalid scalar value for viewers.{which}.settings.{key}')
    return normalized


def command_setting_value(value) -> str:
    if isinstance(value, bool):
        return 'true' if value else 'false'
    return str(value)


def read_llsd_map(path: Path) -> dict:
    try:
        root = ET.parse(path).getroot()
    except (OSError, ET.ParseError) as exc:
        fail(f'Preset XML unreadable: {path}: {exc}')
    if root.tag != 'llsd' or len(root) != 1 or root[0].tag != 'map':
        fail(f'Expected <llsd><map>... in preset {path}')
    entries = []
    elts = list(root[0])
    if len(elts) % 2:
        fail(f'Ill-formed LLSD map (missing value) in {path}')
    for n in range(0, len(elts), 2):
        key, value = elts[n], elts[n + 1]
        if key.tag != 'key' or not key.text or value.tag != 'map':
            fail(f'Invalid control entry in {path}')
        if key.text in [e[0] for e in entries]:
            fail(f'Duplicate control {key.text!r} in {path}')
        values = list(value)
        fields = {}
        if len(values) % 2:
            fail(f'Invalid control map for {key.text!r} in {path}')
        for m in range(0, len(values), 2):
            if values[m].tag != 'key':
                fail(f'Invalid field in {key.text!r}')
            fields[values[m].text] = values[m + 1]
        if 'Value' not in fields or 'Type' not in fields:
            fail(f'Control {key.text!r} lacks Value or Type in {path}')
        entries.append((key.text, copy.deepcopy(value)))
    if not entries:
        fail(f'Preset contains no settings: {path}')
    return dict(entries)


def read_llsd_value(node: ET.Element):
    tag, value = node.tag, node.text or ''
    if tag in ('string', 'uri', 'uuid', 'date'):
        return value
    if tag == 'integer':
        return int(value)
    if tag == 'real':
        return float(value)
    if tag == 'boolean':
        return value.strip().lower() in ('true', '1')
    if tag == 'undef':
        return None
    if tag == 'array':
        return [read_llsd_value(child) for child in node]
    if tag == 'map':
        out = {}
        parts = list(node)
        if len(parts) % 2:
            fail('Malformed nested LLSD map')
        for n in range(0, len(parts), 2):
            if parts[n].tag != 'key':
                fail('Malformed nested LLSD map key')
            out[parts[n].text] = read_llsd_value(parts[n + 1])
        return out
    fail(f'Unsupported LLSD XML value type: {tag}')


def profile_values(controls: dict) -> dict:
    out = {}
    for key, node in controls.items():
        children = list(node)
        fields = {}
        for n in range(0, len(children), 2):
            fields[children[n].text] = children[n + 1]
        value = read_llsd_value(fields['Value'])
        declared_type = read_llsd_value(fields['Type'])
        out[key] = normalize_control_value(key, value, declared_type)
    return out


def normalize_control_value(key: str, value, declared_type):
    """Honor the LLControl Type even when a preset serialized Value as text."""
    kind = str(declared_type).upper()
    try:
        if kind in ('F32', 'F64'):
            if isinstance(value, bool):
                raise ValueError
            return float(value)
        if kind in ('S32', 'U32'):
            if isinstance(value, bool):
                raise ValueError
            number = int(value)
            if isinstance(value, float) and not value.is_integer():
                raise ValueError
            if kind == 'U32' and number < 0:
                raise ValueError
            return number
        if kind in ('BOOL', 'BOOLEAN') and isinstance(value, str):
            lowered = value.strip().lower()
            if lowered in ('true', '1'):
                return True
            if lowered in ('false', '0'):
                return False
            raise ValueError
    except (TypeError, ValueError):
        fail(
            f'Control {key!r} has Value {value!r} incompatible with '
            f'declared Type {declared_type!r}'
        )
    return value


def combined_profile(config: dict) -> tuple[ET.ElementTree, dict, dict]:
    graphics = config.get('graphics')
    if not isinstance(graphics, dict):
        fail('Missing graphics configuration')
    preset = absolute_file(graphics.get('preset', ''), 'Graphics preset')
    sources = [preset]
    if graphics.get('looks_preset'):
        sources.append(absolute_file(graphics['looks_preset'], 'Looks preset'))
    merged = {}
    for source in sources:
        for key, entry in read_llsd_map(source).items():
            if key in merged:
                prev = profile_values({key: merged[key]})[key]
                other = profile_values({key: entry})[key]
                if not same_value(prev, other):
                    fail(f'Conflicting graphics/Looks preset value {key!r}: {prev!r} != {other!r}; reconcile profiles')
            merged[key] = entry
    assert_keys = graphics.get('assert_keys')
    if not isinstance(assert_keys, list) or not assert_keys or any(not isinstance(k, str) or not k for k in assert_keys):
        fail('graphics.assert_keys must be a non-empty list of critical control names')
    values = profile_values(merged)
    if any(k == 'PresetGraphicActive' for k in assert_keys):
        fail('PresetGraphicActive is only a name indicator, not a rendering assertion')
    missing = [k for k in assert_keys if k not in values]
    if missing:
        fail(f'Critical settings absent from preset: {missing}')
    root = ET.Element('llsd')
    settings = ET.SubElement(root, 'map')
    for key in sorted(merged):
        ET.SubElement(settings, 'key').text = key
        settings.append(copy.deepcopy(merged[key]))
    doc = ET.ElementTree(root)
    return doc, {k: values[k] for k in assert_keys}, {'profiles': [{'path': str(f), 'sha256': sha_file(f)} for f in sources], 'all_settings': len(values)}


def same_value(a, b) -> bool:
    if isinstance(a, bool) or isinstance(b, bool):
        return type(a) is bool and type(b) is bool and a == b
    numeric = []
    for value in (a, b):
        if isinstance(value, (int, float)):
            numeric.append(float(value))
            continue
        if isinstance(value, str):
            try:
                numeric.append(float(value.strip()))
                continue
            except ValueError:
                pass
        numeric.append(None)
    if all(value is not None for value in numeric):
        return math.isclose(*numeric, abs_tol=1e-4, rel_tol=1e-6)
    return a == b



def same_control_value(expected, actual, declared_type) -> bool:
    # LLControl Boolean values can arrive over LEAP as LLSD integer 0/1.
    # Use the immutable session declaration; never coerce numeric controls.
    if str(declared_type).upper() in ('BOOL', 'BOOLEAN'):
        def boolean(value):
            if type(value) is bool:
                return value
            if type(value) is int and value in (0, 1):
                return bool(value)
            return None
        left, right = boolean(expected), boolean(actual)
        return left is not None and right is not None and left == right
    return same_value(expected, actual)


def load_config(file: str) -> tuple[dict, Path, str]:
    path = absolute_file(file, 'QA configuration JSON')
    try:
        config = json.loads(path.read_text('utf-8'))
    except (ValueError, OSError) as exc:
        fail(f'Invalid QA JSON: {exc}')
    if config.get('version') != 1:
        fail('QA config version must be 1')
    if not isinstance(config.get('viewers'), dict):
        fail('Missing viewers mapping')
    target = config.get('target', {})
    if not isinstance(target.get('slurl'), str):
        fail('Missing target.slurl')
    parse_slurl(target['slurl'])
    if config.get('leap_python') is not None and not isinstance(config['leap_python'], str):
        fail('leap_python must be a path to Python with the llsd dependency installed')
    if config.get('login_mode', 'manual') != 'manual':
        fail('New isolated profiles require manual login; reuse an authorized saved session separately')
    for k in ('xy_tolerance_m', 'z_tolerance_m'):
        value = target.get(k, 3.0 if k.startswith('xy') else 10.0)
        if not isinstance(value, (int, float)) or isinstance(value, bool) or not 0 <= value <= 100:
            fail(f'Invalid target.{k}')
    ttl = config.get('evidence_max_age_seconds', 45)
    if not isinstance(ttl, (int, float)) or not 1 <= ttl <= 300:
        fail('evidence_max_age_seconds must be 1..300')
    return config, path, sha_file(path)


def preflight(config: dict, which: str, override_binary: str | None = None) -> dict:
    if which not in ('reference', 'candidate'):
        fail('Viewer label must be reference or candidate')
    viewers = config['viewers']
    if which not in viewers or not isinstance(viewers[which], dict):
        fail(f'Missing viewers.{which} object')
    v = viewers[which]
    path = override_binary or v.get('path')
    if not isinstance(path, str) or not path:
        fail(f'viewers.{which}.path must be an explicit absolute .app or binary path')
    identity = resolve_binary(path)
    expected_hash = v.get('sha256')
    if expected_hash and identity['binary_sha256'].lower() != expected_hash.lower():
        fail(f'{which} binary SHA256 differs from pinned config; stale/wrong build')
    doc, asserted, sources = combined_profile(config)
    launch_settings = viewer_settings(v, which)
    for key, value in launch_settings.items():
        if key in asserted and not same_value(asserted[key], value):
            fail(f'viewers.{which}.settings conflicts with asserted profile value {key!r}')
        asserted[key] = value
    target = parse_slurl(config['target']['slurl'])
    return {'viewer': which, 'identity': identity, 'asserted_graphics': asserted,
            'profile_sources': sources, 'target': target, 'config': config, 'settings_doc': doc,
            'launch_settings': launch_settings}


def process_executable(pid: int) -> str | None:
    if sys.platform == 'darwin':
        try:
            libproc = ctypes.CDLL('/usr/lib/libproc.dylib')
            buf = ctypes.create_string_buffer(4096)
            libproc.proc_pidpath.argtypes = (ctypes.c_int, ctypes.c_void_p, ctypes.c_uint32)
            libproc.proc_pidpath.restype = ctypes.c_int
            length = libproc.proc_pidpath(pid, buf, ctypes.sizeof(buf))
            return os.path.realpath(os.fsdecode(buf.value)) if length > 0 else None
        except (OSError, ValueError):
            return None
    if sys.platform.startswith('linux'):
        try:
            return os.path.realpath(os.readlink(f'/proc/{pid}/exe'))
        except OSError:
            return None
    return None


def process_token(pid: int) -> str:
    """Kernel process start/owner identity supplements PID/path against PID reuse."""
    result = subprocess.run(['/bin/ps', '-p', str(pid), '-o', 'uid=,lstart='],
                            capture_output=True, text=True, check=True, timeout=5)
    token = result.stdout.strip()
    if not token:
        fail('Cannot establish process start identity')
    return token


def refuse_sibling_viewer(selected_executable: str | None = None) -> None:
    """Do not start a second viewer sharing this login/GPU without noticing it."""
    result = subprocess.run(['/bin/ps', '-www', '-axo', 'pid=,command='],
                            capture_output=True, text=True, check=True, timeout=5)
    for line in result.stdout.splitlines():
        parts = line.strip().split(None, 1)
        if not parts or not parts[0].isdigit():
            continue
        actual = process_executable(int(parts[0]))
        if actual and selected_executable and os.path.realpath(actual) == os.path.realpath(selected_executable):
            fail('Another viewer is running from the selected executable; reuse its authorized session')
        if not actual or '.app/Contents/MacOS/' not in actual:
            continue
        name = actual.split('.app/Contents/MacOS/')[0].rsplit('/', 1)[-1].lower()
        if name.startswith(('rezium', 'alchemy', 'second life', 'firestorm')):
            fail('Another viewer is running; reuse its authorized session or end it through its owner first')


def ensure_process_alive(run: dict) -> None:
    pid = run.get('pid')
    if not isinstance(pid, int) or pid <= 0:
        fail('Run has no valid PID')
    try:
        os.kill(pid, 0)
    except OSError as exc:
        fail(f'Viewer PID {pid} is no longer running: {exc}')
    if run.get('process_token') and process_token(pid) != run['process_token']:
        fail('PID no longer identifies the process launched by this workflow')
    current = process_executable(pid)
    expected = os.path.realpath(run['identity']['binary_path'])
    if not current:
        fail(f'Cannot identify running executable for PID {pid}; do not assume this is the correct viewer')
    if current != expected:
        fail(f'Running executable mismatch: {current} != {expected}')


def write_json(path: Path, data: dict) -> None:
    path.write_text(json.dumps(data, indent=2, sort_keys=True) + '\n', 'utf-8')
    path.chmod(0o600)


def launch(args):
    config, config_path, config_sha = load_config(args.config)
    plan = preflight(config, args.viewer, args.binary)
    other = 'candidate' if args.viewer == 'reference' else 'reference'
    if other in config['viewers'] and Path(config['viewers'][other].get('path', '')).exists():
        other_identity = resolve_binary(config['viewers'][other]['path'])
        if other_identity['binary_path'] == plan['identity']['binary_path']:
            fail('Reference and candidate resolve to the same executable. Specify distinct build paths.')
    run_dir = Path(args.run_dir).expanduser().absolute()
    command = [plan['identity']['binary_path'], '--sessionsettings', str(run_dir / 'session-settings.xml'),
               '--logfile', str(run_dir / 'viewer.log')]
    leap_python = config.get('leap_python')
    if leap_python:
        interpreter = Path(leap_python).expanduser()
        if not interpreter.is_absolute() or not interpreter.is_file():
            fail('leap_python must be an absolute path to an existing interpreter')
        # Keep interpreter symlink: venv Python detects its environment via argv[0].
        if not os.access(interpreter, os.X_OK):
            fail(f'LEAP Python is not executable: {interpreter}')
        if not args.dry_run:
            check = subprocess.run([str(interpreter), '-c', 'import llsd'], stdout=subprocess.DEVNULL,
                                   stderr=subprocess.PIPE, text=True)
            if check.returncode:
                fail(f'LEAP Python lacks llsd. Install with {interpreter} -m pip install llsd')
        probe = Path(__file__).resolve().with_name('leap_probe.py')
        probe_args = [str(interpreter), str(probe), '--run-dir', str(run_dir)]
        command.extend(['--leap', shlex.join(probe_args)])
    for key in sorted(plan['launch_settings']):
        command.extend(['--set', key, command_setting_value(plan['launch_settings'][key])])
    # last_option means that --url and its SLURL MUST be last.
    command.extend(['--url', plan['target']['canonical_slurl']])
    print(json.dumps({'viewer': args.viewer, 'binary': plan['identity'],
                     'location': plan['target'], 'profile_sources': plan['profile_sources'],
                     'asserted_graphics': plan['asserted_graphics'], 'argv': command,
                     'shell_preview': shlex.join(command), 'dry_run': args.dry_run}, indent=2))
    if args.dry_run:
        return
    if platform.system() != 'Darwin':
        fail('Actual GUI launch requires macOS; --dry-run is supported elsewhere')
    refuse_sibling_viewer(plan['identity']['binary_path'])
    if run_dir.exists():
        fail(f'Run output directory already exists: {run_dir} (create a fresh run for each launch)')
    run_dir.parent.mkdir(parents=True, exist_ok=True)
    run_dir.mkdir(mode=0o700)
    settings_file = run_dir / 'session-settings.xml'
    plan['settings_doc'].write(str(settings_file), encoding='utf-8', xml_declaration=True)
    settings_file.chmod(0o600)
    profile = run_dir / 'profile'
    profile.mkdir(mode=0o700)
    environment = os.environ.copy()
    environment['ALCHEMYNEXT_USER_DIR'] = str(profile)
    stdout_log = (run_dir / 'stdout-stderr.log').open('ab', buffering=0)
    (run_dir / 'stdout-stderr.log').chmod(0o600)
    write_json(run_dir / 'attempt.json', {'identity': plan['identity'],
                                         'created_at_utc': utc_now().isoformat(),
                                         'profile': str(profile), 'argv': command})
    try:
        proc = subprocess.Popen(command, cwd=str(Path(plan['identity']['binary_path']).parent),
                                stdout=stdout_log, stderr=subprocess.STDOUT, start_new_session=True, env=environment)
    finally:
        stdout_log.close()
    time.sleep(0.3)
    if proc.poll() is not None:
        fail(f'Viewer exited immediately (code {proc.returncode}); inspect {run_dir / "stdout-stderr.log"}')
    run = {'schema_version': 1, 'viewer': args.viewer, 'identity': plan['identity'],
           'profile_sources': plan['profile_sources'], 'settings_file_sha256': sha_file(settings_file),
           'asserted_graphics': plan['asserted_graphics'], 'target': plan['target'],
           'pid': proc.pid, 'owned_by': 'viewer_session', 'process_token': process_token(proc.pid),
           'profile': str(profile), 'created_at_utc': utc_now().isoformat(),
           'config_path': str(config_path), 'config_sha256': config_sha,
           'launch_argv': command, 'login_mode': config.get('login_mode', 'manual'),
           'launch_settings': plan['launch_settings']}
    write_json(run_dir / 'run.json', run)
    print(f'LAUNCHED {args.viewer} PID {proc.pid} from {plan["identity"]["binary_path"]}')
    print('NOT VERIFIED. Obtain live runtime observations, then run verify; never capture yet.')


def check_observed(run_dir: Path, config: dict, run: dict, obs_path: Path) -> dict:
    if run['config_sha256'] != sha_file(Path(run['config_path'])):
        fail('QA config changed since viewer launch; relaunch')
    identity = run['identity']
    exe = Path(identity['binary_path'])
    if not exe.is_file() or sha_file(exe) != identity['binary_sha256']:
        fail('Selected viewer binary changed on disk since launch')
    for source in run['profile_sources']['profiles']:
        preset = Path(source['path'])
        if not preset.is_file() or sha_file(preset) != source['sha256']:
            fail('Graphics or Looks preset changed since launch')
    settings = run_dir / 'session-settings.xml'
    if not settings.is_file() or sha_file(settings) != run['settings_file_sha256']:
        fail('Effective session-settings XML changed since launch')
    ensure_process_alive(run)
    try:
        obs = json.loads(obs_path.read_text('utf-8'))
    except (OSError, ValueError) as exc:
        fail(f'Cannot read runtime observation JSON {obs_path}: {exc}')
    if obs.get('source') not in ('viewer-runtime', 'leap', 'ui-inspected'):
        fail('Evidence source must be viewer-runtime, leap, or ui-inspected (not launch args/settings file)')
    if obs.get('pid') != run['pid'] or obs.get('logged_in') is not True:
        fail('Runtime evidence does not confirm this PID is actually logged in')
    age = (utc_now() - timestamp(obs.get('observed_at_utc', ''))).total_seconds()
    if age < -5 or age > config.get('evidence_max_age_seconds', 45):
        fail(f'Runtime evidence is stale/future-dated ({age:.1f}s); obtain fresh state before capture')
    if timestamp(obs['observed_at_utc']) < timestamp(run['created_at_utc']):
        fail('Evidence predates the viewer launch')
    target = run['target']
    expected_global = config['target'].get('global_position')
    if expected_global is not None:
        if not isinstance(expected_global, list) or len(expected_global) != 3 or not all(
                isinstance(n, (int, float)) and math.isfinite(n) for n in expected_global):
            fail('target.global_position must be a numeric [x,y,z] list')
        actual_global = obs.get('global_position')
        if not isinstance(actual_global, list) or len(actual_global) != 3 or not all(
                isinstance(n, (int, float)) and math.isfinite(n) for n in actual_global):
            fail('Missing current global coordinates in LEAP/runtime observation')
        global_xy_error = math.hypot(actual_global[0] - expected_global[0], actual_global[1] - expected_global[1])
        if global_xy_error > config['target'].get('xy_tolerance_m', 3):
            fail(f'Wrong world position: global XY error {global_xy_error:.2f}m; wrong region or landing point')
    else:
        if str(obs.get('region', '')).casefold() != target['region'].casefold():
            fail(f'Wrong logged-in region: {obs.get("region")!r} != {target["region"]!r}')
        if obs.get('source') in ('leap', 'ui-inspected'):
            screenshot = obs.get('region_proof_path')
            if not screenshot or not Path(screenshot).is_file():
                fail('LEAP does not report region name; require UI region screenshot evidence or known target.global_position')
            if obs.get('region_proof_sha256') != sha_file(Path(screenshot)):
                fail('Region UI proof screenshot hash missing/mismatched')
    pos = obs.get('position')
    if not isinstance(pos, list) or len(pos) != 3 or not all(isinstance(n, (int, float)) and not isinstance(n, bool) and math.isfinite(n) for n in pos):
        fail('Runtime position must be a 3-element numeric [x,y,z] list')
    xy_tol = float(config['target'].get('xy_tolerance_m', 3))
    z_tol = float(config['target'].get('z_tolerance_m', 10))
    xy_dist = math.hypot(pos[0] - target['position'][0], pos[1] - target['position'][1])
    z_dist = abs(pos[2] - target['position'][2])
    if xy_dist > xy_tol or z_dist > z_tol:
        fail(f'Wrong landing coordinates: {pos}; xy error={xy_dist:.2f}m (max {xy_tol}), z error={z_dist:.2f}m (max {z_tol})')
    graphic = obs.get('graphics')
    if not isinstance(graphic, dict):
        fail('Missing live graphics map in evidence')
    control_types = {key: read_llsd_value(node)['Type']
                     for key, node in read_llsd_map(settings).items()}
    mismatches = {}
    for key, expected in run['asserted_graphics'].items():
        actual = graphic.get(key, '<MISSING>')
        if not same_control_value(expected, actual, control_types.get(key)):
            mismatches[key] = {'expected': expected, 'observed': actual}
    if mismatches:
        fail('Active graphics settings differ from preset: ' + json.dumps(mismatches, sort_keys=True))
    return obs



def observe(args):
    """Attach independently inspected UI region evidence to a live LEAP sample."""
    run_dir, run = read_run(args.run_dir)
    sample_file = run_dir / 'leap-latest.json'
    try:
        sample = json.loads(sample_file.read_text('utf-8'))
    except (OSError, ValueError) as exc:
        fail(f'No live LEAP sample. Configure leap_python and log in first: {exc}')
    if sample.get('pid') != run['pid'] or sample.get('source') != 'leap':
        fail('LEAP sample is not from the selected viewer PID')
    if args.region or args.region_screenshot:
        if not args.region or not args.region_screenshot:
            fail('Region proof needs BOTH --region (read from UI, not copied from config) and --region-screenshot')
        image_path = absolute_file(args.region_screenshot, 'UI region screenshot')
        image_age = utc_now().timestamp() - image_path.stat().st_mtime
        if image_age < -5 or image_age > 45:
            fail('UI region screenshot is too old: capture current viewer top bar now')
        sample['region'] = args.region
        sample['region_proof_path'] = str(image_path)
        sample['region_proof_sha256'] = sha_file(image_path)
    output = run_dir / 'observed.json'
    write_json(output, sample)
    print(f'OBSERVED: {output}. Validate with verify; do not assume UI region correct without visually inspecting screenshot.')


def read_run(run_dir_arg: str) -> tuple[Path, dict]:
    run_dir = Path(run_dir_arg).expanduser().resolve()
    try:
        run = json.loads((run_dir / 'run.json').read_text('utf-8'))
    except (OSError, ValueError) as exc:
        fail(f'Missing/invalid run.json in {run_dir}: {exc}')
    return run_dir, run


def verify(args):
    run_dir, run = read_run(args.run_dir)
    config, _, _ = load_config(run['config_path'])
    obs_path = absolute_file(args.observed, 'Runtime observation JSON')
    obs = check_observed(run_dir, config, run, obs_path)
    verified = {'viewer': run['viewer'], 'pid': run['pid'], 'run_json_sha256': sha_file(run_dir / 'run.json'),
                'observed_path': str(obs_path), 'observed_sha256': sha_file(obs_path),
                'verified_at_utc': utc_now().isoformat(), 'region': obs['region'],
                'position': obs['position'], 'graphics': run['asserted_graphics']}
    write_json(run_dir / 'verified.json', verified)
    print(f'VERIFIED {run["viewer"]}: binary, live region/coordinates and {len(run["asserted_graphics"])} graphics settings')
    print('Re-run verify with freshly sampled runtime observations immediately before each snapshot.')


def gate(args):
    run_dir, run = read_run(args.run_dir)
    try:
        verified = json.loads((run_dir / 'verified.json').read_text('utf-8'))
    except (OSError, ValueError) as exc:
        fail(f'No valid verification marker: {exc}')
    if verified['run_json_sha256'] != sha_file(run_dir / 'run.json') or verified['pid'] != run['pid']:
        fail('Verification marker does not match current run')
    observed_path = Path(verified['observed_path'])
    if not observed_path.is_file() or verified['observed_sha256'] != sha_file(observed_path):
        fail('Runtime evidence changed since verification; reverify')
    config, _, _ = load_config(run['config_path'])
    check_observed(run_dir, config, run, observed_path)
    print(f'CAPTURE GATE PASS: {run["viewer"]} PID {run["pid"]}, runtime evidence still fresh')


def inspect_app(args):
    identity = resolve_binary(args.binary)
    print(json.dumps(identity, indent=2, sort_keys=True))


def launch_smoke(args):
    """Launch to the login screen without account, location or settings assumptions."""
    identity = resolve_binary(args.binary)
    if not re.fullmatch(r'[0-9a-fA-F]{64}', args.expected_sha256):
        fail('--expected-sha256 must be a complete SHA-256')
    if identity['binary_sha256'] != args.expected_sha256.lower():
        fail('Selected executable does not match expected SHA-256')
    run_dir = Path(args.run_dir).expanduser()
    if not run_dir.is_absolute():
        fail('--run-dir must be absolute')
    if run_dir.exists():
        fail('Use a new run directory; existing evidence/profile will not be overwritten')
    command = [identity['binary_path'], '--logfile', str(run_dir / 'viewer.log')]
    settings = absolute_file(args.settings, 'Session settings') if args.settings else None
    if settings:
        read_llsd_map(settings)
        command.extend(['--sessionsettings', str(run_dir / 'session-settings.xml')])
    if args.dry_run:
        print(json.dumps({'identity': identity, 'argv': command,
                          'profile': str(run_dir / 'profile'), 'dry_run': True}, indent=2))
        return
    if platform.system() != 'Darwin':
        fail('Actual GUI launch requires macOS')
    refuse_sibling_viewer(identity['binary_path'])
    run_dir.parent.mkdir(parents=True, exist_ok=True)
    run_dir.mkdir(mode=0o700)
    profile = run_dir / 'profile'
    profile.mkdir(mode=0o700)
    if settings:
        (run_dir / 'session-settings.xml').write_bytes(settings.read_bytes())
        (run_dir / 'session-settings.xml').chmod(0o600)
    environment = os.environ.copy()
    environment['ALCHEMYNEXT_USER_DIR'] = str(profile)
    write_json(run_dir / 'attempt.json', {'identity': identity,
                                         'created_at_utc': utc_now().isoformat(),
                                         'profile': str(profile), 'argv': command})
    with (run_dir / 'stdout-stderr.log').open('ab', buffering=0) as output:
        (run_dir / 'stdout-stderr.log').chmod(0o600)
        process = subprocess.Popen(command, cwd=str(Path(identity['binary_path']).parent),
                                   stdout=output, stderr=subprocess.STDOUT,
                                   env=environment, start_new_session=True)
    run = {'schema_version': 1, 'viewer': 'smoke', 'identity': identity,
           'pid': process.pid, 'owned_by': 'viewer_session',
           'process_token': process_token(process.pid), 'profile': str(profile),
           'created_at_utc': utc_now().isoformat(), 'launch_argv': command}
    write_json(run_dir / 'run.json', run)
    ensure_process_alive(run)
    print(json.dumps({'pid': process.pid, 'run_dir': str(run_dir),
                      'state': 'launched; readiness and dimensions require observation'}, indent=2))


def status(args):
    run_dir, run = read_run(args.run_dir)
    ensure_process_alive(run)
    if sha_file(Path(run['identity']['binary_path'])) != run['identity']['binary_sha256']:
        fail('Executable changed since launch')
    print(json.dumps({'pid': run['pid'], 'binary': run['identity'],
                      'profile': run.get('profile'), 'process_verified': True,
                      'readiness': 'not attested by process identity',
                      'window_dimensions': 'not observed by this helper'}, indent=2))


def close_owned(args):
    run_dir, run = read_run(args.run_dir)
    if run.get('owned_by') != 'viewer_session' or not run.get('process_token'):
        fail('This receipt does not establish process ownership; use the session owner')
    ensure_process_alive(run)
    if not math.isfinite(args.wait) or not 0 <= args.wait <= 60:
        fail('--wait must be finite and between 0 and 60 seconds')
    os.kill(run['pid'], signal.SIGTERM)
    deadline = time.monotonic() + args.wait
    while time.monotonic() < deadline:
        if process_executable(run['pid']) != os.path.realpath(run['identity']['binary_path']):
            write_json(run_dir / 'closed.json', {'pid': run['pid'], 'closed_at_utc': utc_now().isoformat(),
                                               'method': 'SIGTERM', 'process_absent': True})
            print('Owned viewer process exited; retained profile and evidence were not deleted')
            return
        time.sleep(0.2)
    fail('Owned viewer did not exit within the bound; no force kill was sent')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest='command', required=True)
    launch_p = commands.add_parser('launch', help='Preflight and launch an exact macOS viewer binary')
    launch_p.add_argument('--config', required=True)
    launch_p.add_argument('--viewer', required=True, choices=('reference', 'candidate'))
    launch_p.add_argument('--run-dir', required=True, help='New, non-existing artifact directory')
    launch_p.add_argument('--binary', help='Optional explicit absolute binary/.app override for this run')
    launch_p.add_argument('--dry-run', action='store_true')
    launch_p.set_defaults(func=launch)
    verify_p = commands.add_parser('verify', help='Check actual runtime observation and create evidence marker')
    verify_p.add_argument('--run-dir', required=True)
    verify_p.add_argument('--observed', required=True)
    verify_p.set_defaults(func=verify)
    obs_p = commands.add_parser('observe', help='Copy live LEAP observation; optionally attach region evidence screenshot')
    obs_p.add_argument('--run-dir', required=True)
    obs_p.add_argument('--region', help='ACTUAL region label read from current viewer UI')
    obs_p.add_argument('--region-screenshot', help='Screen capture proving the region label')
    obs_p.set_defaults(func=observe)
    gate_p = commands.add_parser('gate', help='Enforce live evidence freshness immediately before screenshot')
    gate_p.add_argument('--run-dir', required=True)
    gate_p.set_defaults(func=gate)
    identity_p = commands.add_parser('identity', help='Resolve exact app/executable identity without launch')
    identity_p.add_argument('--binary', required=True)
    identity_p.set_defaults(func=inspect_app)
    smoke_p = commands.add_parser('launch-smoke', help='Owned isolated login-screen session; no automatic login')
    smoke_p.add_argument('--binary', required=True)
    smoke_p.add_argument('--expected-sha256', required=True)
    smoke_p.add_argument('--run-dir', required=True)
    smoke_p.add_argument('--settings', help='Optional LLSD session settings; copied to private run')
    smoke_p.add_argument('--dry-run', action='store_true')
    smoke_p.set_defaults(func=launch_smoke)
    status_p = commands.add_parser('status', help='Check receipt PID/start identity and executable')
    status_p.add_argument('--run-dir', required=True)
    status_p.set_defaults(func=status)
    close_p = commands.add_parser('close', help='SIGTERM only a process launched by this workflow; never force kill')
    close_p.add_argument('--run-dir', required=True)
    close_p.add_argument('--wait', type=float, default=10)
    close_p.set_defaults(func=close_owned)
    args = parser.parse_args()
    try:
        args.func(args)
    except (QAError, OSError, KeyError, ValueError, TypeError, subprocess.SubprocessError) as exc:
        print(f'BLOCKED: {exc}', file=sys.stderr)
        return 2
    return 0


if __name__ == '__main__':
    sys.exit(main())
