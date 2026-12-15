#!/usr/bin/env python3
"""Execute the viewer's actual reconstruction admission expressions.

GPU allocation/encoding, sky availability and view ownership are controlled
boundaries. Actual water preparation and motion binding execute against those
controlled owners. This fixture does not establish a rendered-frame result.
"""

import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile


def statement(source, beginning):
    start = source.index(beginning)
    end = source.index(";", start) + 1
    return source[start:end]


def block(source, beginning, start=0):
    begin = source.index(beginning, start)
    opening = source.index("{", begin)
    depth = 1
    end = opening + 1
    while depth:
        depth += (source[end] == "{") - (source[end] == "}")
        end += 1
    return source[begin:end]


def generate(root, revision=None):
    def read(path):
        return (subprocess.check_output(["git", "-C", str(root), "show", f"{revision}:{path}"], text=True)
                if revision else (root / path).read_text())
    source = read("indra/newview/pipeline.cpp")
    reconstruction = read("indra/newview/pipeline_temporal_reconstruction_native.inl")
    temporal_state = read("indra/newview/pipeline_temporal_state_native.inl")
    # Interpolation shares the real motion owner across Temporal and Spatial.
    # Older retained revisions still bind water in the reconstruction include.
    motion_source = (block(temporal_state, "bool encodeRealMotion(")
                     if "bool encodeRealMotion(" in temporal_state else reconstruction)
    start = source.index("    using Fallback = ALMainResolutionStatus::Fallback;")
    end = source.index("    std::string temporal_error;", start)
    blocks = {
        "temporal_eligibility": source[start:end].rstrip(),
        "ordinary_material_view": statement(source, "const bool ordinary_material_view ="),
        "fixed_scaled_scene": statement(source, "const bool fixed_scaled_scene ="),
        "ordinary_scaled_view": statement(source, "const bool ordinary_scaled_view ="),
        "temporal_water_preparation": block(source, "if (scene.water_surface)",
                                            source.index("std::vector<ALMetalWorldSimpleBatch> temporal_color_batches;")),
        "temporal_water_motion": block(motion_source, "if (scene.water_surface"),
    }
    # Keep the new assertions when comparing their behavior against an older
    # production revision or another checkout's integration candidate.
    fixture = Path(__file__).with_name("reconstruction_eligibility_fixture.cpp").read_text()
    for name, value in blocks.items():
        marker = "@" + name + "@"
        if fixture.count(marker) != 1:
            raise ValueError(f"Expected one fixture marker: {marker}")
        fixture = fixture.replace(marker, value)
    return fixture, {name: hashlib.sha256(value.encode()).hexdigest() for name, value in blocks.items()}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-root", type=Path, default=Path(__file__).resolve().parents[3])
    parser.add_argument("--revision")
    parser.add_argument("--emit-source", type=Path)
    parser.add_argument("--output-dir", type=Path)
    parser.add_argument("--compiler", default="clang++")
    args = parser.parse_args()
    root = args.source_root.resolve()
    rendered, hashes = generate(root, args.revision)
    if args.emit_source:
        args.emit_source.parent.mkdir(parents=True, exist_ok=True)
        args.emit_source.write_text(rendered)
        return 0
    out = args.output_dir or Path(tempfile.mkdtemp(prefix="alchemy-reconstruction-eligibility-"))
    out.mkdir(parents=True, exist_ok=True)
    cpp = out / "actual.cpp"
    cpp.write_text(rendered)
    binary = out / "actual-test"
    command = [args.compiler, "-std=c++20", "-Wall", "-Wextra", "-Werror",
               "-fsanitize=address,undefined", "-fno-sanitize-recover=undefined", "-fno-omit-frame-pointer",
               "-I" + str(root / "indra/llcommon"), "-I" + str(root / "indra/alrender"),
               "-I" + str(root / "indra/newview"), str(cpp), "-o", str(binary)]
    compiled = subprocess.run(command, capture_output=True, text=True)
    (out / "compile.log").write_text(compiled.stdout + compiled.stderr)
    tested = subprocess.run([str(binary)], capture_output=True, text=True) if compiled.returncode == 0 else None
    if tested:
        (out / "test.log").write_text(tested.stdout + tested.stderr)
    receipt = {"source_root": str(root), "revision": args.revision or "working tree",
               "body_sha256": hashes, "compile_command": command, "compile_exit": compiled.returncode,
               "test_exit": tested.returncode if tested else None,
               "scope": "Actual viewer eligibility, water preparation/motion bindings and production mode/status headers; controlled view, sky, settings and allocation boundaries; no GPU or viewer runtime"}
    (out / "receipt.json").write_text(json.dumps(receipt, indent=2) + "\n")
    print((tested.stdout + tested.stderr) if tested else compiled.stderr, end="")
    return tested.returncode if tested else compiled.returncode


if __name__ == "__main__":
    raise SystemExit(main())
