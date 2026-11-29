#!/usr/bin/env python3
"""Generate the actual glTF fetch owners over controlled I/O boundaries."""
import argparse
from pathlib import Path
import re


HERE = Path(__file__).resolve().parent


def block(source, start, type_definition=False):
    first = source.index("{", start)
    depth = 0
    for index in range(first, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[start:index + 1] + (";" if type_definition else "")
    raise ValueError("Unclosed source block")


def generate():
    fetched = (HERE.parent / "llfetchedgltfmaterial.cpp").read_text()
    material_list = (HERE.parent / "llgltfmateriallist.cpp").read_text()
    types = []
    for name, path in (
        ("LLFetchedGLTFMaterial", "llfetchedgltfmaterial.h"),
        ("LLGLTFMaterialList", "llgltfmateriallist.h"),
    ):
        header = (HERE.parent / path).read_text()
        match = re.search(r"^class " + name + r"\s*[:{]", header, re.MULTILINE)
        types.append(block(header, match.start(), True))
    methods = []
    for source, signatures in (
        (fetched, (
            "LLFetchedGLTFMaterial::LLFetchedGLTFMaterial()",
            "LLFetchedGLTFMaterial::LLFetchedGLTFMaterial(const LLFetchedGLTFMaterial&",
            "LLFetchedGLTFMaterial::~LLFetchedGLTFMaterial()",
            "LLFetchedGLTFMaterial& LLFetchedGLTFMaterial::operator=",
            "void LLFetchedGLTFMaterial::materialBegin(",
            "void LLFetchedGLTFMaterial::materialComplete(",
            "void LLFetchedGLTFMaterial::onMaterialComplete(",
            "void LLFetchedGLTFMaterial::onRenderMaterialComplete(",
        )),
        (material_list, (
            "void LLGLTFMaterialList::applyOverrideMessage(",
            "void LLGLTFMaterialList::applyQueuedOverrides(",
            "void LLGLTFMaterialList::addSelectionUpdateCallback(",
            "void LLGLTFMaterialList::onAssetLoadComplete(",
            "void LLGLTFMaterialList::fetchAsset(",
            "LLFetchedGLTFMaterial* LLGLTFMaterialList::findFetchingMaterial(",
            "void LLGLTFMaterialList::onFetchComplete(",
            "void LLGLTFMaterialList::retryFailedMaterials(",
            "void LLGLTFMaterialList::cancelFetch(",
            "LLFetchedGLTFMaterial* LLGLTFMaterialList::getMaterial(",
            "void LLGLTFMaterialList::addMaterial(",
            "void LLGLTFMaterialList::removeMaterial(",
            "void LLGLTFMaterialList::flushMaterials(",
        )),
    ):
        methods.extend(block(source, source.index(signature)) for signature in signatures)
    for name in ("AssetLoadUserData", "MaterialDecode"):
        match = re.search(r"\b(?:class|struct) " + name + r"\s*\{", material_list)
        types.append(block(material_list, match.start(), True))
    methods.insert(0, block(material_list, material_list.index("MaterialDecode readMaterialAsset(")))
    methods.insert(0, block(material_list, material_list.index("class LLGLTFMaterialOverrideDispatchHandler"), True)
                   + "\nLLGLTFMaterialOverrideDispatchHandler handle_gltf_override_message;")
    return ((HERE / "algltfmaterialfetch_fixture.cpp").read_text()
            .replace("// @PRODUCTION_TYPES@", "\n\n".join(types))
            .replace("// @PRODUCTION_METHODS@", "\n\n".join(methods)))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--emit-source", required=True, type=Path)
    args = parser.parse_args()
    args.emit_source.parent.mkdir(parents=True, exist_ok=True)
    args.emit_source.write_text(generate())


if __name__ == "__main__":
    main()
