#!/usr/bin/env python3
"""Exercise the viewer's material dispatch for simulator-counted and split mesh faces."""

import argparse
from pathlib import Path
import subprocess
import tempfile

from vocache_recovery_contract_test import extract


HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--revision", help="Use the retained pre-fix source as a negative control")
    args = parser.parse_args()

    def read(path):
        if args.revision:
            return subprocess.check_output(["git", "show", f"{args.revision}:{path}"], cwd=ROOT, text=True)
        return (ROOT / path).read_text()

    primitive = read("indra/llprimitive/llprimitive.cpp")
    viewer = read("indra/newview/llviewerobject.cpp")
    bodies = [extract(primitive, signature) for signature in (
        "bool LLRenderMaterialParams::pack(",
        "bool LLRenderMaterialParams::unpack(",
        "void LLRenderMaterialParams::setMaterial(",
        "const LLUUID& LLRenderMaterialParams::getMaterial(",
    )]
    bodies.extend(extract(viewer, signature) for signature in (
        "const LLUUID& LLViewerObject::getRenderMaterialID(",
        "void LLViewerObject::setRenderMaterialID(S32",
        "void LLViewerObject::setRenderMaterialIDs(const LLRenderMaterialParams*",
        "void LLViewerObject::onRenderMaterialFetched(",
    ))
    for source, signature in (
        (primitive, "const LLUUID& LLRenderMaterialParams::getMaterialFor("),
        (primitive, "const LLUUID* LLRenderMaterialParams::findMaterial("),
        (primitive, "bool LLRenderMaterialParams::hasMaterial("),
        (viewer, "U8 LLViewerObject::getRegionFaceCount("),
    ):
        if signature in source:  # These helpers do not exist in the negative control.
            bodies.append(extract(source, signature))

    template = (HERE / "algltfsplitfaces_fixture.cpp").read_text()
    with tempfile.TemporaryDirectory(prefix="alchemy-splitfaces-") as directory:
        source = Path(directory) / "splitfaces.cpp"
        binary = Path(directory) / "splitfaces"
        source.write_text(template.replace("// @PRODUCTION_BODIES@", "\n\n".join(bodies)))
        subprocess.run([
            "clang++", "-std=c++20", "-Wall", "-Wextra", "-Werror", "-Wno-sign-compare",
            "-fsanitize=address,undefined", "-fno-sanitize-recover=undefined",
            "-fno-omit-frame-pointer", "-g", str(source), "-o", str(binary),
        ], check=True)
        return subprocess.run([str(binary)]).returncode


if __name__ == "__main__":
    raise SystemExit(main())
