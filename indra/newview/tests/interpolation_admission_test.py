#!/usr/bin/env python3
"""Run actual mode admission and coalescing bodies with controlled Surface/device boundaries.

This CPU test does not execute MetalFX, native callbacks or the viewer. Source
wiring checks join the exercised getter to actual main/UI/packet admissions.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
import tempfile


def block(source, signature):
    try:
        start = source.index(signature)
    except ValueError as error:
        raise ValueError(f"Selected source lacks required admission owner: {signature}") from error
    opening = source.index("{", start)
    depth = 1
    end = opening + 1
    while depth and end < len(source):
        depth += (source[end] == "{") - (source[end] == "}")
        end += 1
    if depth:
        raise ValueError(f"Unclosed production body: {signature}")
    return source[start:end]


def statement(source, beginning):
    start = source.index(beginning)
    return source[start:source.index(";", start) + 1]


def arguments(source, call):
    for match in re.finditer(re.escape(call) + r"\s*\(", source):
        start = match.end()
        depth = 1
        end = start
        while depth and end < len(source):
            depth += (source[end] == "(") - (source[end] == ")")
            end += 1
        if depth:
            raise ValueError(f"Unclosed production call: {call}")
        yield source[start:end - 1]


def generate(root, revision=None):
    def read(path):
        return (subprocess.check_output(["git", "-C", str(root), "show", f"{revision}:{path}"], text=True)
                if revision else (root / path).read_text())
    pipeline = read("indra/newview/pipeline.cpp")
    render = read("indra/llrender/llrender.cpp")
    methods = {
        "pipeline": "\n\n".join(block(pipeline, signature) for signature in (
            "ALMainResolutionControls LLPipeline::getMetalMainResolutionControls() const",
            "bool LLPipeline::isMetalFrameInterpolationAvailable() const",
            "bool LLPipeline::isMetalFrameInterpolationEnabled() const")),
        "presentation": "\n\n".join(block(render, signature) for signature in (
            "void LLRender::pumpMetalPresentationHandoff()",
            "bool LLRender::coalesceMetalDisplayForPendingCopies(")),
    }
    for filename in ("llappviewer.cpp", "llviewerdisplay.cpp"):
        source = read("indra/newview/" + filename)
        calls = list(arguments(source, "gGL.coalesceMetalDisplayForPendingCopies"))
        assert calls, f"{filename}: missing ordinary/deferred presentation admission"
        for call in calls:
            first = call.split(",", 1)[0].strip()
            assert first == "false" or "gPipeline.isMetalFrameInterpolationEnabled()" in first, (
                f"{filename}: coalescing bypasses supported-mode admission: {first}")
    assert re.search(r"const bool interpolation_selected\s*=\s*isMetalFrameInterpolationEnabled\(\);", pipeline), (
        "UI packet request bypasses supported-mode admission")
    assert re.search(r"interpolation\.requested\s*=\s*interpolation_selected\s*&&\s*hasPresentedMetalStartupWorld\(\);", pipeline), (
        "UI packet no longer shares effective admission and startup real-frame authority")
    begin_ui = block(pipeline, "bool LLPipeline::beginMetalWorldUICompositionCapture()")
    assert "isMetalFrameInterpolationEnabled() && hasPresentedMetalStartupWorld()" in begin_ui, (
        "UI replay bypasses supported-mode admission")
    # The only direct pipeline preference read belongs in the tested getter.
    without_getter = pipeline.replace(block(pipeline, "bool LLPipeline::isMetalFrameInterpolationEnabled() const"), "")
    assert '"RenderMetalFrameInterpolation"' not in without_getter, "pipeline has a raw-setting admission bypass"
    state = read("indra/newview/pipeline_temporal_state_native.inl")
    assert '"RenderMetalFrameInterpolation"' not in state, "motion preparation has a raw-setting admission bypass"
    assert "gPipeline.isMetalFrameInterpolationEnabled()" in state, "motion preparation lost shared admission"
    assert "ALMetalFrameInterpolator::supportsInfiniteProjection(*interpolation_device)" in pipeline, (
        "cached capability omits infinite-projection support")
    methods["spatial_motion"] = statement(state, "const bool spatial_motion =")
    methods["retained_ui_redraw"] = statement(pipeline, "interpolation.retained_ui_redraw =")

    # Snapshot complete production headers, including the actual enum/policy.
    # The compiled candidate cannot drift if an independent edit lands mid-test.
    headers = {Path(path).name: read(path) for path in (
        "indra/newview/almainresolutionstatus.h", "indra/alrender/alrenderresourceinputs.h",
        "indra/llcommon/stdtypes.h")}
    fixture = Path(__file__).with_name("interpolation_admission_fixture.cpp").read_text()
    for marker, key in (("// @PIPELINE_METHODS@", "pipeline"), ("// @PRESENTATION_METHODS@", "presentation"),
                        ("// @SPATIAL_MOTION@", "spatial_motion"), ("// @RETAINED_UI_REDRAW@", "retained_ui_redraw")):
        assert fixture.count(marker) == 1
        fixture = fixture.replace(marker, methods[key])
    hashes = {name: hashlib.sha256(body.encode()).hexdigest()
              for name, body in {**methods, **headers}.items()}
    return fixture, headers, hashes


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-root", type=Path, default=Path(__file__).resolve().parents[3])
    parser.add_argument("--revision")
    parser.add_argument("--output-dir", type=Path)
    parser.add_argument("--emit-source", type=Path)
    parser.add_argument("--compiler", default="clang++")
    args = parser.parse_args()
    root = args.source_root.resolve()

    def run(out):
        out.mkdir(parents=True, exist_ok=True)
        receipt = {"source_root": str(root), "revision": args.revision or "working tree",
                   "scope": "Actual main-resolution headers, pipeline admission getters, Spatial motion and retained-UI predicates, and LLRender coalescing; controlled settings/device capability/Surface; no GPU or viewer runtime"}
        try:
            fixture, headers, hashes = generate(root, args.revision)
        except (ValueError, AssertionError, subprocess.CalledProcessError) as error:
            receipt["generation_error"] = str(error)
            (out / "receipt.json").write_text(json.dumps(receipt, indent=2) + "\n")
            print(f"Interpolation admission generation failed: {error}")
            return 1
        receipt["body_sha256"] = hashes
        include = out / "include"
        include.mkdir(exist_ok=True)
        for name, body in headers.items():
            (include / name).write_text(body)
        cpp = args.emit_source or out / "actual.cpp"
        cpp.parent.mkdir(parents=True, exist_ok=True)
        cpp.write_text(fixture)
        if args.emit_source:
            receipt["emitted_source"] = str(cpp)
            (out / "receipt.json").write_text(json.dumps(receipt, indent=2) + "\n")
            return 0
        binary = out / "actual-test"
        command = [args.compiler, "-std=c++20", "-Wall", "-Wextra", "-Werror",
                   "-fsanitize=address,undefined", "-fno-sanitize-recover=undefined",
                   "-fno-omit-frame-pointer", "-I" + str(include), str(cpp), "-o", str(binary)]
        compiled = subprocess.run(command, capture_output=True, text=True)
        (out / "compile.log").write_text(compiled.stdout + compiled.stderr)
        receipt["compile_command"] = command
        receipt["compile_exit"] = compiled.returncode
        if compiled.returncode:
            print(compiled.stdout + compiled.stderr, end="")
            code = compiled.returncode
        else:
            tested = subprocess.run([str(binary)], capture_output=True, text=True)
            (out / "test.log").write_text(tested.stdout + tested.stderr)
            receipt["test_exit"] = tested.returncode
            print(tested.stdout + tested.stderr, end="")
            code = tested.returncode
        (out / "receipt.json").write_text(json.dumps(receipt, indent=2) + "\n")
        return code

    if args.output_dir:
        return run(args.output_dir.resolve())
    with tempfile.TemporaryDirectory(prefix="alchemy-interpolation-admission-") as directory:
        return run(Path(directory))


if __name__ == "__main__":
    raise SystemExit(main())
