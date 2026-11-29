#!/usr/bin/env python3
"""Generate a CPU fixture from the production viewer-window sizing and picking methods."""

import argparse
from pathlib import Path

HERE = Path(__file__).resolve().parent
METHODS = (
    "void LLViewerWindow::updateWorldViewRect(",
    "LLRect  LLViewerWindow::calcScaledRect(",
    "F32 LLViewerWindow::getWorldViewAspectRatio(",
    "LLRect LLViewerWindow::getWorldViewRectScaled(",
    "S32 LLViewerWindow::getWorldViewHeightRaw(",
    "S32 LLViewerWindow::getWorldViewWidthRaw(",
    "S32 LLViewerWindow::getWorldViewHeightScaled(",
    "LLVector3 LLViewerWindow::mouseDirectionGlobal(",
)


def method(source, signature):
    start = source.index(signature)
    return source[start:source.index("\n}", start) + 2]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--emit-source", type=Path, required=True)
    args = parser.parse_args()
    source = (HERE.parent / "llviewerwindow.cpp").read_text()
    fixture = (HERE / "world_view_scale_contract_fixture.cpp").read_text()
    marker = "// @ACTUAL_WORLD_VIEW_METHODS@"
    assert fixture.count(marker) == 1
    args.emit_source.write_text(fixture.replace(
        marker, "\n\n".join(method(source, signature) for signature in METHODS)))


if __name__ == "__main__":
    main()
