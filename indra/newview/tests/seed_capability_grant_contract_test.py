#!/usr/bin/env python3
"""Generate actual region seed-coroutine/setter bodies over controlled I/O."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess

HERE = Path(__file__).resolve().parent
DEFAULT_ROOT = HERE.parents[2]


def masked_cpp(source):
    # Preserve production bytes; mask comments/literals only while locating braces.
    return re.sub(r'//[^\n]*|/\*[\s\S]*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'',
                  lambda m: re.sub(r'[^\n]', ' ', m[0]), source)


def through_closing_brace(source, masked, start, opening):
    depth = 0
    for index in range(opening, len(masked)):
        depth += (masked[index] == '{') - (masked[index] == '}')
        if not depth:
            return source[start:index + 1]
    raise ValueError('Unclosed production declaration')


def body(source, name):
    masked = masked_cpp(source)
    match = re.search(r'(?m)^[^\n;{}]*\b' + re.escape(name) + r'\s*\(', masked)
    if not match:
        return None
    start = match.start()
    if not masked[start:masked.index(name, start)].strip():
        start = masked.rfind('\n', 0, start - 1) + 1
    opening = masked.index('{', match.end())
    return through_closing_brace(source, masked, start, opening)


def readiness_declarations(header):
    public = re.search(r'(?m)^[ \t]*typedef boost::signals2::signal<[^\n]+> caps_received_signal_t;', header)
    member = re.search(r'(?m)^[ \t]*(\w+) mCapabilitiesReceivedSignal;', header)
    if not public or not member:
        raise ValueError('Missing production readiness signal declarations')
    declarations = {'LLViewerRegion::caps_received_signal_t': public[0],
                    'LLViewerRegion::mCapabilitiesReceivedSignal': member[0]}
    if member[1] != 'caps_received_signal_t':
        if member[1] != 'capability_ready_signal_t':
            raise ValueError('Unknown production readiness signal type: ' + member[1])
        masked = masked_cpp(header)
        combiner = re.search(r'(?m)^[ \t]*struct CapabilityReadyCombiner\s*\{', masked)
        alias = re.search(r'(?m)^[ \t]*using capability_ready_signal_t\s*=\s*boost::signals2::signal<[\s\S]*?>;', header)
        if not combiner or not alias:
            raise ValueError('Missing actual production readiness combiner/alias')
        declaration = through_closing_brace(header, masked, combiner.start(), masked.index('{', combiner.start()))
        declarations['LLViewerRegion::CapabilityReadyCombiner'] = declaration + ';'
        declarations['LLViewerRegion::capability_ready_signal_t'] = alias[0]
    return declarations


def generate(root, revision=None):
    def read(path):
        if revision:
            return subprocess.check_output(['git', '-C', str(root), 'show', f'{revision}:{path}'], text=True)
        return (root / path).read_text()
    source = read('indra/newview/llviewerregion.cpp')
    names = [
        'LLViewerRegionImpl::getSeedCapabilityRegion',
        'LLViewerRegionImpl::validSeedCapabilityGrant',
        'LLViewerRegionImpl::applySeedCapabilityGrant',
        'LLViewerRegionImpl::requestBaseCapabilitiesCoro',
        'LLViewerRegionImpl::requestBaseCapabilitiesCompleteCoro',
        'LLViewerRegion::setSeedCapability', 'LLViewerRegion::setCapability',
        'LLViewerRegion::requestSimulatorFeatures',
        'LLViewerRegion::setCapabilityDebug', 'LLViewerRegion::getCapabilityDebug',
        'LLViewerRegion::getCapability', 'LLViewerRegion::isSpecialCapabilityName',
        'LLViewerRegion::isCapabilityAvailable', 'LLViewerRegion::capabilitiesReceived',
        'LLViewerRegion::capabilitiesError', 'LLViewerRegion::setCapabilitiesError',
        'LLViewerRegion::setCapabilitiesReceived',
        'LLViewerRegion::setCapabilitiesReceivedCallback',
    ]
    optional = {'LLViewerRegionImpl::getSeedCapabilityRegion',
                'LLViewerRegionImpl::validSeedCapabilityGrant',
                'LLViewerRegionImpl::applySeedCapabilityGrant',
                'LLViewerRegion::setCapabilityDebug', 'LLViewerRegion::getCapabilityDebug'}
    parts = {}
    for name in names:
        value = body(source, name)
        if value is None and name not in optional:
            raise ValueError('Missing production body: ' + name)
        if value is not None:
            parts[name] = value
    parts['get_base_cap_url'] = body(read('indra/llcorehttp/llhttpconstants.cpp'), 'get_base_cap_url')
    if not parts['get_base_cap_url']:
        raise ValueError('Missing production URL-base helper')
    alias = re.search(r'^typedef boost::unordered_map[^\n]+ CapabilityMap;', source, re.M)
    if not alias:
        raise ValueError('Missing production CapabilityMap type')
    fixture = (HERE / 'seed_capability_grant_contract_fixture.cpp').read_text()
    declarations = readiness_declarations(read('indra/newview/llviewerregion.h'))
    signal_declarations = [value for name, value in declarations.items()
                           if name != 'LLViewerRegion::mCapabilitiesReceivedSignal']
    fixture = fixture.replace('// @CAPABILITY_MAP@', alias[0])
    fixture = fixture.replace('// @CAPABILITY_SIGNAL_DECLARATIONS@', '\n'.join(signal_declarations))
    fixture = fixture.replace('// @READINESS_SIGNAL_DECLARATION@', declarations['LLViewerRegion::mCapabilitiesReceivedSignal'])
    fixture = fixture.replace('// @PRODUCTION_BODIES@', '\n\n'.join(parts.values()))
    fixture = ('#define HAS_GRANT_HELPER ' + str(int('LLViewerRegionImpl::applySeedCapabilityGrant' in parts)) + '\n' + fixture)
    return fixture, {name: hashlib.sha256(value.encode()).hexdigest() for name, value in (parts | declarations).items()}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source-root', type=Path, default=DEFAULT_ROOT)
    parser.add_argument('--revision', help='Optional historical production source for a red control')
    parser.add_argument('--emit-source', required=True, type=Path)
    args = parser.parse_args()
    source, hashes = generate(args.source_root.resolve(), args.revision)
    args.emit_source.parent.mkdir(parents=True, exist_ok=True)
    args.emit_source.write_text(source)
    print(json.dumps({'revision': args.revision or 'working-tree', 'body_sha256': hashes,
                      'services': 'real LLSD/UUID, actual region routing, controlled HTTP/world/service boundaries'}))


if __name__ == '__main__':
    main()
