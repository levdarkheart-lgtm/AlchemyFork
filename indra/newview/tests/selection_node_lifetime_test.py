#!/usr/bin/env python3
"""Compile the selection owner's real removal and cleanup paths with controlled objects."""
import argparse
from pathlib import Path

HERE = Path(__file__).resolve().parent


def extract(source: str, signature: str) -> str:
    start = source.index(signature)
    return source[start:source.index("\n}", start) + 2]


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--emit-source", required=True, type=Path)
    args = parser.parse_args()

    source = (HERE.parent / "llselectmgr.cpp").read_text()
    methods = [
        "LLViewerObject* LLSelectNode::getObject() const",
        "void LLSelectNode::setObject(",
        "LLObjectSelection::LLObjectSelection()",
        "LLObjectSelection::~LLObjectSelection()",
        "void LLObjectSelection::deleteRemovedNodes()",
        "void LLObjectSelection::cleanupNodes()",
        "void LLObjectSelection::addNode(",
        "void LLObjectSelection::addNodeAtEnd(",
        "void LLObjectSelection::removeNode(",
        "void LLObjectSelection::deleteAllNodes()",
        "LLSelectNode* LLObjectSelection::findNode(",
        "S32 LLObjectSelection::getObjectCount()",
        "void LLSelectMgr::update()",
        "void LLSelectMgr::remove(std::vector<LLViewerObject*>&",
        "void LLSelectMgr::remove(LLViewerObject *",
        "void LLSelectMgr::unhighlightAll()",
        "void LLSelectMgr::updateHighlightedObjects()",
    ]
    fixture = (HERE / "selection_node_lifetime_fixture.cpp").read_text()
    args.emit_source.write_text(
        fixture.replace("// @PRODUCTION_METHODS@", "\n\n".join(extract(source, method) for method in methods))
    )


if __name__ == "__main__":
    main()
