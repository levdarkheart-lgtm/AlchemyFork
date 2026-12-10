#!/usr/bin/env python3
"""Generate the mesh input regression fixture from the production validators."""
import argparse
from pathlib import Path


def extract(source, signature, ending):
    start = source.index(signature)
    return source[start:source.index(ending, start) + len(ending)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--emit-source", type=Path, required=True)
    args = parser.parse_args()
    tests = Path(__file__).resolve().parent
    header = (tests.parent / "llmeshrepository.h").read_text()
    source = (tests.parent / "llmeshrepository.cpp").read_text()
    fixture = (tests / "mesh_input_validation_fixture.cpp").read_text()
    predicates = (
        extract(source, "constexpr S32 CACHE_PREAMBLE_SIZE =", ";"),
        extract(header, "class LLMeshHeader\n", "\n};"),
        extract(source, "static bool mesh_range_fits(", "\n}"),
        extract(source, "bool LLMeshHeader::fromLLSD(", "\n}"),
        extract(source, "static bool read_mesh_cache_section(", "\n}"),
    )
    args.emit_source.write_text(
        fixture.replace("// @MESH_VALIDATION@", "\n\n".join(predicates))
        .replace("// @REQUEST_VALIDATION@",
                 extract(header, "bool isValid(bool vertex_based", "\n        }"))
    )


if __name__ == "__main__":
    main()
