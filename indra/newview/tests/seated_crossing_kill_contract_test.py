#!/usr/bin/env python3
"""PPD-787: execute the actual kill handler and retained object/cache policies."""

import argparse
from pathlib import Path
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[3]
HERE = Path(__file__).resolve().parent
BODIES = {
    "indra/llmath/xform.cpp": ("LLXform* LLXform::getRoot() const",),
    "indra/newview/llviewerobject.cpp": ("LLViewerObject* LLViewerObject::getRootEdit() const",),
    "indra/newview/llvoavatarself.cpp": ("bool isAgentAvatarValid()",),
    "indra/newview/llviewerobjectlist.cpp": ("bool LLViewerObjectList::killHeldForTeleport(",),
    "indra/llprimitive/alobjectupdate.cpp": ("bool ALObjectUpdate::killReachesCache(",),
    "indra/newview/llviewermessage.cpp": ("void process_kill_object(",),
}


def extract(source, signature):
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    tokens = re.finditer(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|[{}]', source[opening:], re.DOTALL)
    for token in tokens:
        if token.group() == "{":
            depth += 1
        elif token.group() == "}":
            depth -= 1
            if not depth:
                return source[start : opening + token.end()]
    raise ValueError(f"Unterminated production body: {signature}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--revision", help="Run unchanged production bodies from a Git revision")
    parser.add_argument("--output-dir", type=Path)
    parser.add_argument("--emit-source", type=Path)
    args = parser.parse_args()

    def read(path):
        if args.revision:
            return subprocess.check_output(["git", "show", f"{args.revision}:{path}"], cwd=ROOT, text=True)
        return (ROOT / path).read_text()

    methods = []
    for path, signatures in BODIES.items():
        production = read(path)
        methods.extend(extract(production, signature) for signature in signatures)
    cache_header = read("indra/newview/llvocache.h")
    cache_queries = "\n".join(extract(cache_header, signature) for signature in
                              ("bool hasRefusedBytes() const", "bool wasRefused() const"))
    source = (HERE / "seated_crossing_kill_contract_fixture.cpp").read_text()
    source = source.replace("// @CACHE_QUERIES@", cache_queries)
    source = source.replace("// @PRODUCTION_BODIES@", "\n\n".join(methods))
    if args.emit_source:
        args.emit_source.parent.mkdir(parents=True, exist_ok=True)
        args.emit_source.write_text(source)
        return 0

    def run(output):
        output.mkdir(parents=True, exist_ok=True)
        cpp = output / "seated_crossing_kill_actual.cpp"
        binary = output / "seated_crossing_kill_actual"
        cpp.write_text(source)
        subprocess.run(
            ["clang++", "-std=c++20", "-Wall", "-Wextra", "-Werror", "-Wno-unused-parameter",
             "-fsanitize=address,undefined", "-fno-sanitize-recover=undefined",
             "-fno-omit-frame-pointer", "-g", str(cpp), "-o", str(binary)],
            check=True,
        )
        return subprocess.run([str(binary)]).returncode

    if args.output_dir:
        return run(args.output_dir.resolve())
    with tempfile.TemporaryDirectory(prefix="alchemy-seated-crossing-") as temporary:
        return run(Path(temporary))


if __name__ == "__main__":
    raise SystemExit(main())
