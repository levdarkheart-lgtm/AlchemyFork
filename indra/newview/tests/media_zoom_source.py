#!/usr/bin/env python3
"""Compile the media owner's production zoom and creation methods in a CPU fixture."""

import argparse
from pathlib import Path


def extract_method(source: str, signature: str) -> str:
    start = source.index(signature)
    return source[start:source.index("\n}", start) + 2]


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--emit-source", type=Path, required=True)
    parser.add_argument("--source-file", type=Path)
    args = parser.parse_args()
    tests = Path(__file__).resolve().parent
    source = (args.source_file or tests.parent / "llviewermedia.cpp").read_text()
    fixture = (tests / "media_zoom_fixture.cpp").read_text()
    methods = "\n\n".join(extract_method(source, signature) for signature in (
        "bool LLViewerMediaImpl::initializePlugin(const std::string& media_type)",
        "void LLViewerMediaImpl::setPageZoomFactor( double factor )",
    ))
    args.emit_source.write_text(fixture.replace("// @MEDIA_ZOOM_METHODS@", methods))


if __name__ == "__main__":
    main()
