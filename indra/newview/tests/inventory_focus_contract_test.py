#!/usr/bin/env python3
"""PPD-788: execute actual inventory query/caller bodies under ASan/UBSan."""

import argparse
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[3]
HERE = Path(__file__).resolve().parent


def read(path, revision):
    if revision:
        return subprocess.check_output(
            ["git", "show", f"{revision}:{path}"], cwd=ROOT, text=True
        )
    return (ROOT / path).read_text()


def function(source, signature):
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 1
    for pos in range(opening + 1, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[start : pos + 1]
    raise ValueError(f"Unclosed production body: {signature}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--revision", help="Run unchanged production bodies from a Git revision")
    parser.add_argument("--output-dir", type=Path)
    parser.add_argument("--emit-source", type=Path)
    args = parser.parse_args()

    panel = read("indra/newview/llinventorypanel.cpp", args.revision)
    header = read("indra/newview/llinventorypanel.h", args.revision)
    bridge = read("indra/newview/llinventorybridge.cpp", args.revision)
    avatar = read("indra/newview/llavataractions.cpp", args.revision)
    declaration = next(
        line.strip()
        for line in header.splitlines()
        if "static LLInventoryPanel *getActiveInventoryPanel(" in line
    )
    replacements = {
        "// @ACTUAL_DECLARATION@": declaration,
        "// @ACTUAL_QUERY@": function(panel, "LLInventoryPanel* LLInventoryPanel::getActiveInventoryPanel("),
        "// @ACTUAL_PREDICATE@": function(bridge, "bool isPanelActive("),
        "// @ACTUAL_OUTFIT@": function(avatar, "static LLInventoryPanel* get_outfit_editor_inventory_panel("),
        "// @ACTUAL_GIVE@": function(avatar, "static LLInventoryPanel* get_active_inventory_panel("),
    }
    source = (HERE / "inventory_focus_contract_fixture.cpp").read_text()
    for marker, actual in replacements.items():
        if source.count(marker) != 1:
            raise ValueError(f"Expected one fixture marker: {marker}")
        source = source.replace(marker, actual)
    if args.emit_source:
        args.emit_source.parent.mkdir(parents=True, exist_ok=True)
        args.emit_source.write_text(source)
        return 0

    def run(output):
        output.mkdir(parents=True, exist_ok=True)
        cpp = output / "inventory_focus_actual.cpp"
        binary = output / "inventory_focus_actual"
        cpp.write_text(source)
        subprocess.run(
            ["clang++", "-std=c++20", "-Wall", "-Wextra", "-Werror",
             "-fsanitize=address,undefined", "-fno-sanitize-recover=undefined",
             "-fno-omit-frame-pointer", "-g", str(cpp), "-o", str(binary)],
            check=True,
        )
        return subprocess.run([str(binary)]).returncode

    if args.output_dir:
        return run(args.output_dir.resolve())
    with tempfile.TemporaryDirectory(prefix="alchemy-inventory-focus-") as temporary:
        return run(Path(temporary))


if __name__ == "__main__":
    raise SystemExit(main())
