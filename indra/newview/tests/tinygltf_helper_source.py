#!/usr/bin/env python3
"""Compile the actual texture lookup with real tinygltf types in CPU tests.

The rest of lltinygltfhelper.cpp owns viewer texture I/O. Extract only this pure
lookup verbatim rather than faking that I/O or copying its bounds into a test.
"""

import argparse
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
SOURCE = "indra/newview/lltinygltfhelper.cpp"
SIGNATURE = "const tinygltf::Image * LLTinyGLTFHelper::getImageFromTextureIndex("


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--emit-source", required=True, type=Path)
    args = parser.parse_args()
    source = (ROOT / SOURCE).read_text()
    start = source.index(SIGNATURE)
    function = source[start:source.index("\n}", start) + 2]
    args.emit_source.parent.mkdir(parents=True, exist_ok=True)
    args.emit_source.write_text('''// Generated verbatim from lltinygltfhelper.cpp.
#include "linden_common.h"
#include <tiny_gltf.h>
namespace LLTinyGLTFHelper
{
    const tinygltf::Image* getImageFromTextureIndex(const tinygltf::Model&, S32);
}

''' + function + "\n")


if __name__ == "__main__":
    main()
