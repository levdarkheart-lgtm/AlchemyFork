#!/usr/bin/env python3
"""Exercise actual bridge visibility and markNotCulled bodies without a viewer."""

import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[3]
HERE = Path(__file__).resolve().parent


def block(source, signature):
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    for index in range(opening, len(source)):
        depth += (source[index] == "{") - (source[index] == "}")
        if not depth:
            return source[start:index + 1]
    raise ValueError(f"Unterminated production block: {signature}")


def generate(root, revision=None):
    def read(path):
        if revision:
            return subprocess.check_output(
                ["git", "-C", str(root), "show", f"{revision}:{path}"], text=True)
        return (root / path).read_text()

    drawable = read("indra/newview/lldrawable.cpp")
    pipeline = read("indra/newview/pipeline.cpp")
    bodies = {
        "bridge_visitor": block(drawable, "class LLOctreeMarkNotCulled:") + ";",
        "bridge_visibility": block(drawable, "void LLSpatialBridge::setVisible("),
        "mark_not_culled": block(pipeline, "void LLPipeline::markNotCulled("),
    }
    source = (HERE / "lldrawable_bridge_camera_fixture.cpp").read_text()
    for name, body in bodies.items():
        marker = "@" + name + "@"
        if source.count(marker) != 1:
            raise ValueError(f"Expected exactly one fixture marker: {marker}")
        source = source.replace(marker, body)
    return source, {name: hashlib.sha256(body.encode()).hexdigest()
                    for name, body in bodies.items()}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-root", type=Path, default=ROOT)
    parser.add_argument("--revision")
    parser.add_argument("--emit-source", type=Path)
    parser.add_argument("--output-dir", type=Path)
    args = parser.parse_args()
    source, hashes = generate(args.source_root.resolve(), args.revision)
    if args.emit_source:
        args.emit_source.parent.mkdir(parents=True, exist_ok=True)
        args.emit_source.write_text(source)
        return 0

    def run(directory):
        directory.mkdir(parents=True, exist_ok=True)
        cpp, binary = directory / "bridge_camera.cpp", directory / "bridge_camera"
        cpp.write_text(source)
        commands = [
            (["/usr/bin/c++", "-std=c++20", "-O1", "-g", "-Wall", "-Wextra", "-Werror",
              "-Wno-unused-parameter", "-fsanitize=address,undefined",
              "-fno-sanitize-recover=undefined", "-fno-omit-frame-pointer",
              str(cpp), "-o", str(binary)], "compile"),
            ([str(binary)], "run"),
        ]
        receipt = {"production_sha256": hashes,
                   "generated_sha256": hashlib.sha256(source.encode()).hexdigest(), "runs": []}
        for command, name in commands:
            result = subprocess.run(command, capture_output=True, text=True, timeout=60)
            (directory / f"{name}.stdout").write_text(result.stdout)
            (directory / f"{name}.stderr").write_text(result.stderr)
            receipt["runs"].append({"command": command, "exit": result.returncode})
            (directory / "receipt.json").write_text(json.dumps(receipt, indent=2) + "\n")
            print(result.stdout, end="")
            print(result.stderr, end="")
            if result.returncode:
                return result.returncode
        return 0

    if args.output_dir:
        return run(args.output_dir.resolve())
    with tempfile.TemporaryDirectory(prefix="alchemy-bridge-camera-") as temporary:
        return run(Path(temporary))


if __name__ == "__main__":
    raise SystemExit(main())
