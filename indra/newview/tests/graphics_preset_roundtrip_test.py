#!/usr/bin/env python3
"""Generate actual preset save/load/watch bodies over real control/XML services."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[3]
HERE = Path(__file__).resolve().parent


def block(source, signature):
    start = source.index(signature)
    opening = source.index('{', start)
    depth = 0
    for index in range(opening, len(source)):
        depth += (source[index] == '{') - (source[index] == '}')
        if depth == 0:
            return source[start:index + 1]
    raise ValueError('unclosed production body: ' + signature)


def generate(revision=None):
    def read(name):
        if revision:
            return subprocess.check_output(['git', 'show', f'{revision}:{name}'], cwd=ROOT, text=True)
        return (ROOT / name).read_text()
    source = read('indra/newview/llpresetsmanager.cpp')
    signatures = (
        'std::string LLPresetsManager::getPresetsDir(',
        'void LLPresetsManager::getGraphicsControlNames(',
        'void LLPresetsManager::startWatching(',
        'void LLPresetsManager::graphicsSettingChanged(',
        'bool LLPresetsManager::savePreset(',
        'void LLPresetsManager::loadPreset(',
        'bool LLPresetsManager::isDefaultCameraPreset(',
        'bool LLPresetsManager::isTemplateCameraPreset(',
        'LLPresetsManager::~LLPresetsManager()',
    )
    methods = '\n\n'.join(block(source, name) for name in signatures)
    preferences = read('indra/newview/llfloaterpreference.cpp')
    methods += '\n\n' + '\n\n'.join(block(preferences, name) for name in (
        'void LLPanelPreference::saveSettings()', 'void LLPanelPreference::cancel('))
    settings = list(ET.fromstring(read('indra/newview/app_settings/settings.xml')).find('map'))
    declared = {key.text: value for key, value in zip(settings[::2], settings[1::2])}
    aurora = list(declared['RenderAuroraSharpness'])
    fields = {key.text: value for key, value in zip(aurora[::2], aurora[1::2])}
    assert fields['Type'].text == 'S32' and fields['Persist'].text == '1'
    advanced = ET.fromstring(read('indra/newview/skins/default/xui/en/floater_preferences_graphics_advanced.xml'))
    binding = advanced.find(".//slider[@name='RenderAuroraSharpness']").get('control_name')
    assert binding == 'RenderAuroraSharpness'
    temporal_binding = advanced.find(".//slider[@name='RenderMetalFXTemporalSharpness']").get('control_name')
    assert temporal_binding == 'RenderMetalFXTemporalSharpness'
    temporal = list(declared[temporal_binding])
    temporal_fields = {key.text: value for key, value in zip(temporal[::2], temporal[1::2])}
    assert temporal_fields['Type'].text == 'S32' and temporal_fields['Persist'].text == '1'
    assert temporal_fields['Value'].text == '0'
    ssao_binding = advanced.find(".//combo_box[@name='SSAOResolution']").get('control_name')
    ssao = list(declared[ssao_binding])
    ssao_fields = {key.text: value for key, value in zip(ssao[::2], ssao[1::2])}
    assert ssao_fields['Type'].text == 'S32' and ssao_fields['Persist'].text == '1'
    header = read('indra/newview/llpresetsmanager.h')
    constants = '\n'.join(re.findall(r'^static const std::string [A-Z_]+ = .*?;', header, re.MULTILINE))
    camera_enum = block(read('indra/newview/llagentcamera.h'), 'enum ECameraPreset') + ';'
    fixture = (HERE / 'graphics_preset_roundtrip_fixture.cpp').read_text()
    generated = fixture.replace('// @PRESET_CONSTANTS@', constants)
    generated = generated.replace('// @CAMERA_PRESET_ENUM@', camera_enum)
    generated = generated.replace('// @PRODUCTION_METHODS@', methods)
    generated = generated.replace('// @AURORA_SETTING@',
        'constexpr const char* AURORA = ' + json.dumps(binding) + ';\n' +
        'constexpr S32 AURORA_DEFAULT = ' + str(int(fields['Value'].text)) + ';')
    generated = generated.replace('// @SSAO_SETTING@',
        'constexpr const char* SSAO = ' + json.dumps(ssao_binding) + ';\n' +
        'constexpr S32 SSAO_DEFAULT = ' + str(int(ssao_fields['Value'].text)) + ';')
    generated = generated.replace('// @METALFX_TEMPORAL_SETTING@',
        'constexpr const char* METALFX_TEMPORAL = ' + json.dumps(temporal_binding) + ';\n' +
        'constexpr S32 METALFX_TEMPORAL_DEFAULT = ' + str(int(temporal_fields['Value'].text)) + ';')
    return generated


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--emit-source', required=True, type=Path)
    parser.add_argument('--revision', help='Optional historical source for discrimination')
    args = parser.parse_args()
    generated = generate(args.revision)
    args.emit_source.parent.mkdir(parents=True, exist_ok=True)
    args.emit_source.write_text(generated)
    print(json.dumps({'source': str(args.emit_source), 'revision': args.revision or 'working-tree',
        'sha256': hashlib.sha256(generated.encode()).hexdigest(),
        'services': 'real LLControlGroup/LLSD serialization and actual preset-manager method bodies'}))


if __name__ == '__main__':
    main()
