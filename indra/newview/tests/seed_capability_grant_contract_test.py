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


def body(source, name):
    # Preserve production bytes; mask comments/literals only while locating braces.
    masked = re.sub(r'//[^\n]*|/\*[\s\S]*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'',
                    lambda m: re.sub(r'[^\n]', ' ', m[0]), source)
    match = re.search(r'(?m)^[^\n;{}]*\b' + re.escape(name) + r'\s*\(', masked)
    if not match:
        return None
    start = match.start()
    if not masked[start:masked.index(name, start)].strip():
        start = masked.rfind('\n', 0, start - 1) + 1
    opening = masked.index('{', match.end())
    depth = 0
    for index in range(opening, len(masked)):
        depth += (masked[index] == '{') - (masked[index] == '}')
        if not depth:
            return source[start:index + 1]
    raise ValueError('Unclosed production body: ' + name)


def generate(root, revision=None):
    def read(path):
        if revision:
            return subprocess.check_output(['git', '-C', str(root), 'show', f'{revision}:{path}'], text=True)
        return (root / path).read_text()
    source = read('indra/newview/llviewerregion.cpp')
    names = [
        'LLViewerRegionImpl::getSeedCapabilityRegion',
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
    ]
    optional = {'LLViewerRegionImpl::getSeedCapabilityRegion',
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
    fixture = fixture.replace('// @CAPABILITY_MAP@', alias[0])
    fixture = fixture.replace('// @PRODUCTION_BODIES@', '\n\n'.join(parts.values()))
    fixture = ('#define HAS_GRANT_HELPER ' + str(int('LLViewerRegionImpl::applySeedCapabilityGrant' in parts)) + '\n' + fixture)
    return fixture, {name: hashlib.sha256(value.encode()).hexdigest() for name, value in parts.items()}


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
