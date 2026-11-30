#!/usr/bin/env python3
"""PPD-684 actual CEF plugin cleanup bodies with a controlled browser boundary.

No browser process, profile, account or network is used. Real bundled-helper
protocol tests remain a separate runtime qualification.
"""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile


def function(source, signature):
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    for position in range(brace, len(source)):
        if source[position] == "{":
            depth += 1
        elif source[position] == "}":
            depth -= 1
            if depth == 0:
                return source[start:position + 1]
    raise ValueError(f"Unterminated function: {signature}")


def generate(root, revision=None):
    path = "indra/media_plugins/cef/media_plugin_cef.cpp"
    source = (subprocess.check_output(["git", "-C", str(root), "show", f"{revision}:{path}"], text=True)
              if revision else (root / path).read_text())
    signature = "void MediaPluginCEF::requestExit()"
    if signature in source:
        cleanup = function(source, signature)
        dispatch = function(source, 'else if (message_name == "cleanup")')
        if dispatch[dispatch.index("{") + 1:dispatch.rindex("}")].strip() != "requestExit();":
            raise ValueError("CEF cleanup dispatcher must call the tested production owner")
    else:
        # Red control exercises the exact pre-repair dispatcher body, not a
        # copied reconstruction or failure caused by a missing new symbol.
        dispatch = function(source, 'else if (message_name == "cleanup")')
        cleanup = signature + "\n" + dispatch[dispatch.index("{"):]
    blocks = {
        "request_exit": cleanup,
        "exit_callback": function(source, "void MediaPluginCEF::onRequestExitCallback()"),
        "destructor": function(source, "MediaPluginCEF::~MediaPluginCEF()"),
    }
    template = (root / "indra/media_plugins/cef/tests/cef_shutdown_lifecycle_fixture.cpp").read_text()
    for name, block in blocks.items():
        template = template.replace("@" + name + "@", block)
    if "@" in template:
        raise ValueError("Unreplaced fixture token")
    return template, {name: hashlib.sha256(block.encode()).hexdigest() for name, block in blocks.items()}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-root", type=Path, default=Path(__file__).resolve().parents[4])
    parser.add_argument("--revision")
    parser.add_argument("--emit-source", type=Path)
    parser.add_argument("--output-dir", type=Path)
    parser.add_argument("--compiler", default="clang++")
    args = parser.parse_args()
    rendered, hashes = generate(args.source_root, args.revision)
    if args.emit_source:
        args.emit_source.parent.mkdir(parents=True, exist_ok=True)
        args.emit_source.write_text(rendered)
        return 0
    out = args.output_dir or Path(tempfile.mkdtemp(prefix="alchemy-ppd684-"))
    out.mkdir(parents=True, exist_ok=True)
    cpp = out / "actual.cpp"
    cpp.write_text(rendered)
    binary = out / "actual-test"
    command = [args.compiler, "-std=c++20", "-Wall", "-Wextra", "-Werror", "-fsanitize=address,undefined",
               "-fno-sanitize-recover=undefined", "-fno-omit-frame-pointer", str(cpp), "-o", str(binary)]
    compiled = subprocess.run(command, capture_output=True, text=True)
    (out / "compile.log").write_text(compiled.stdout + compiled.stderr)
    tested = subprocess.run([str(binary)], capture_output=True, text=True) if compiled.returncode == 0 else None
    if tested:
        (out / "test.log").write_text(tested.stdout + tested.stderr)
    receipt = {"source_root": str(args.source_root), "revision": args.revision or "working tree",
               "body_sha256": hashes, "compile_command": command, "compile_exit": compiled.returncode,
               "test_exit": tested.returncode if tested else None,
               "boundaries": "Controlled Dullahan close, shared-runtime release and message delivery; actual production cleanup, callback and destructor"}
    (out / "receipt.json").write_text(json.dumps(receipt, indent=2) + "\n")
    print((tested.stdout + tested.stderr) if tested else compiled.stderr, end="")
    return tested.returncode if tested else compiled.returncode


if __name__ == "__main__":
    raise SystemExit(main())
