#!/usr/bin/env python3
"""Compile the regional material owner's actual class and queue/response methods."""
import argparse
from pathlib import Path


HERE = Path(__file__).resolve().parent


def block(source, signature):
    start = source.index(signature)
    first = source.index("{", start)
    depth = 0
    for index in range(first, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if not depth:
                return source[start:index + 1]
    raise ValueError(f"Unclosed source block: {signature}")


def generate(source_root):
    source = (source_root / "llmaterialmgr.cpp").read_text()
    header = (source_root / "llmaterialmgr.h").read_text()
    types = header[header.index("class TEMaterialPair"):header.rindex("#endif")]
    # Test-only access changes no member, method or algorithm. The production
    # class and selected method bodies otherwise compile without rewriting.
    types = types.replace("LLSINGLETON(LLMaterialMgr);",
                          "LLSINGLETON(LLMaterialMgr);\n    friend struct ll_test::MaterialMgrProbe;")
    constants = source[source.index("#define MATERIALS_CAPABILITY_NAME"):
                       source.index("class LLMaterialHttpHandler")]
    signatures = [
        "bool LLMaterialMgr::isGetAllPending(",
        "void LLMaterialMgr::getAll(",
        "boost::signals2::connection LLMaterialMgr::getAll(",
        "const LLMaterialPtr LLMaterialMgr::setMaterial(",
        "void LLMaterialMgr::setMaterialCallbacks(",
        "void LLMaterialMgr::onGetAllResponse(",
        "void LLMaterialMgr::processGetAllQueue()",
        "void LLMaterialMgr::clearGetQueues(",
    ]
    # Allow the same regression cases to compile against the pre-repair owner.
    if "void LLMaterialMgr::onGetAllFailed(" in source:
        signatures.append("void LLMaterialMgr::onGetAllFailed(")
    methods = "\n\n".join(block(source, signature) for signature in signatures)
    return ((HERE / "llmaterialmgr_fixture.cpp").read_text()
            .replace("// @PRODUCTION_TYPES@", types)
            .replace("// @PRODUCTION_CONSTANTS@", constants)
            .replace("// @PRODUCTION_METHODS@", methods))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--emit-source", required=True, type=Path)
    parser.add_argument("--source-root", type=Path, default=HERE.parent)
    args = parser.parse_args()
    args.emit_source.parent.mkdir(parents=True, exist_ok=True)
    args.emit_source.write_text(generate(args.source_root))


if __name__ == "__main__":
    main()
