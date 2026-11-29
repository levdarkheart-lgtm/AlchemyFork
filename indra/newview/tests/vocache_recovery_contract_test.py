#!/usr/bin/env python3
"""Run the region cache recovery paths with controlled simulator and drawable inputs."""

import argparse
from pathlib import Path
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[3]
HERE = Path(__file__).resolve().parent
BODIES = {
    "llvocache.cpp": (
        "void LLVOCacheEntry::updateEntry(",
        "bool LLVOCacheEntry::isObject(",
        "bool LLVOCacheEntry::killLocalID(",
        "void LLVOCacheEntry::releaseAll(",
        "void LLVOCacheEntry::setParentID(",
        "void LLVOCacheEntry::addChild(",
        "LLVOCacheEntry* LLVOCacheEntry::getChild(",
    ),
    "llviewerregion.cpp": (
        "LLViewerObject* LLViewerRegion::addNewObject(",
        "LLViewerObject* LLViewerRegion::updateCacheEntry(",
        "LLViewerRegion::eCacheUpdateResult LLViewerRegion::cacheFullUpdate(LLDataPackerBinaryBuffer",
        "LLVOCacheEntry* LLViewerRegion::getCacheEntry(",
        "LLVOCacheEntry* LLViewerRegion::getCacheEntryForOctree(",
        "void LLViewerRegion::addVisibleChildCacheEntry(",
        "void LLViewerRegion::createVisibleObjects(",
        "bool LLViewerRegion::probeCache(",
        "void LLViewerRegion::killCacheEntry(LLVOCacheEntry*",
        "void LLViewerRegion::killCacheEntry(U32",
        "void LLViewerRegion::findOrphans(",
        "void LLViewerRegion::clearVOCacheFromMemory(",
        "void LLViewerRegion::decodeBoundingInfo(",
        "void LLViewerRegion::addActiveCacheEntry(",
    ),
    "llviewerobjectlist.cpp": (
        "void LLViewerObjectList::processUpdateCore(",
        "LLViewerObject* LLViewerObjectList::processObjectUpdateFromCache(",
        "LLViewerObject *LLViewerObjectList::createObjectFromCache(",
    ),
}
RECOVERY_BODIES = {
    "llvocache.cpp": (
        "void LLVOCacheEntry::refuseUpdate(",
        "void LLVOCacheEntry::removeAllChildren(",
        "void LLVOCacheEntry::removeChild(",
        "bool LLVOCacheEntry::removeChild(",
        "LLVOCacheEntry* LLVOCacheEntry::leaveParent(",
        "LLVOCacheEntry::EChildPlace LLVOCacheEntry::takeParent(",
    ),
    "llviewerregion.cpp": (
        "void LLViewerRegion::refuseCachedUpdate(",
        "void LLViewerRegion::releaseCacheEntry(",
        "void LLViewerRegion::detachCachedChild(",
        "void LLViewerRegion::killOrphanCacheChildren(",
        "const LLViewerObject* LLViewerRegion::findLiveCacheObject(",
        "void LLViewerRegion::retireCacheIdentity(",
        "void LLViewerRegion::attachCachedChild(",
    ),
}


def extract(source, signature):
    start = source.index(signature)
    body = source.index("{", start)
    depth = 0
    tokens = re.finditer(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|[{}]', source[body:], re.DOTALL)
    for token in tokens:
        if token.group() == "{":
            depth += 1
        elif token.group() == "}":
            depth -= 1
            if not depth:
                return source[start:body + token.end()]
    raise ValueError(f"Unterminated production body: {signature}")

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--revision", help="Execute retained source as a negative control")
    args = parser.parse_args()

    def read(name):
        path = f"indra/newview/{name}"
        if args.revision:
            return subprocess.check_output(["git", "show", f"{args.revision}:{path}"], cwd=ROOT, text=True)
        return (ROOT / path).read_text()

    parts = []
    for name, signatures in BODIES.items():
        source = read(name)
        parts.extend(extract(source, signature) for signature in signatures)
        parts.extend(extract(source, signature) for signature in RECOVERY_BODIES.get(name, ()) if signature in source)

    fields = ("bool hasRefusedBytes()", "bool needsFullUpdate()", "bool needsReplacement()",
              "void discardUpdate()", "bool isRefused(U32 crc)",
              "bool wasRefused()", "bool isKillable()", "void forgetRefusal()")
    header = read("llvocache.h")
    methods = [extract(header, signature) for signature in fields if signature in header]
    malformed = extract(read("llvovolume.cpp"), "if (cut != ALCompressedVolume::ECut::NONE)")
    fixture = (HERE / "vocache_recovery_contract_fixture.cpp").read_text()
    fixture = fixture.replace("// @PRODUCTION_BODIES@", "\n\n".join(parts))
    fixture = fixture.replace("// @VOLUME_REFUSAL@", malformed)
    fixture = fixture.replace("// @REFUSAL_QUERIES@", "\n    ".join(methods))
    has_uuid_handoff = "void LLViewerRegion::findOrphans(U32 parent_id," in read("llviewerregion.cpp")

    with tempfile.TemporaryDirectory(prefix="alchemy-vocache-recovery-") as temporary:
        directory = Path(temporary)
        source = directory / "recovery.cpp"
        binary = directory / "recovery"
        source.write_text(fixture)
        subprocess.run(["clang++", "-std=c++20", "-Wall", "-Wextra", "-Werror",
                        "-Wno-unused-parameter", "-Wno-sign-compare",
                        f"-DRECOVERY_HAS_UUID_HANDOFF={int(has_uuid_handoff)}",
                        "-fsanitize=address,undefined", "-fno-sanitize-recover=undefined",
                        "-fno-omit-frame-pointer", "-g", str(source), "-o", str(binary)], check=True)
        return subprocess.run([str(binary)]).returncode


if __name__ == "__main__":
    raise SystemExit(main())
