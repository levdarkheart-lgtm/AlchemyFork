"""Compile the production setters and geometry routing with controlled scene state."""
import argparse
from pathlib import Path
from seed_capability_grant_contract_test import body


def generate():
    here = Path(__file__).resolve().parent
    cpp = (here.parent / 'llvovolume.cpp').read_text()
    # Select the RGBA overload, since RGB delegates to it.
    rgba = cpp[cpp.index('S32 LLVOVolume::setTEColor(const U8 te, const LLColor4&'):]
    methods = [body(rgba, 'LLVOVolume::setTEColor')]
    for name in ('setTEGlow', 'canRefreshRiggedGlow', 'updateGeometry'):
        methods.append(body(cpp, 'LLVOVolume::' + name))
    if not all(methods):
        raise ValueError('Missing rigged appearance owner method')
    fixture = (here / 'rigged_appearance_fixture.cpp').read_text()
    return fixture.replace('// @PRODUCTION@', '\n\n'.join(methods))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--emit-source', type=Path, required=True)
    parser.parse_args().emit_source.write_text(generate())
