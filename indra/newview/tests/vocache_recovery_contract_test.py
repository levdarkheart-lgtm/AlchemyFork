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
        "void LLVOCacheEntry::setBoundingInfo(",
        "void LLVOCacheEntry::updateParentBoundingInfo()",
        "void LLVOCacheEntry::updateParentBoundingInfo(const LLVOCacheEntry* child)",
        "void LLVOCacheEntry::saveBoundingSphere()",
    ),
    "llvieweroctree.cpp": (
        "void LLViewerOctreeEntryData::shift(",
        "const LLVector4a* LLViewerOctreeEntryData::getSpatialExtents() const",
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
        "void LLViewerRegion::killCacheEntry(U32",
        "void LLViewerRegion::findOrphans(",
        "void LLViewerRegion::clearVOCacheFromMemory(",
        "void LLViewerRegion::decodeBoundingInfo(",
        "void LLViewerRegion::addActiveCacheEntry(",
        "void LLViewerRegion::removeActiveCacheEntry(",
        "void LLViewerRegion::addToVOCacheTree(",
        "void LLViewerRegion::removeFromVOCacheTree(",
    ),
    "llviewerobjectlist.cpp": (
        "void LLViewerObjectList::processUpdateCore(",
        "void LLViewerObjectList::processObjectUpdate(",
        "LLViewerObject* LLViewerObjectList::processObjectUpdateFromCache(",
        "LLViewerObject *LLViewerObjectList::createObjectFromCache(",
        "LLViewerObject *LLViewerObjectList::createObject(",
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
        "LLUUID LLVOCacheEntry::getObjectID(",
        "bool LLVOCacheEntry::dropOverridesOfAnother(",
        "void LLGLTFOverrideCacheEntry::materialize(",
        "LLGLTFMaterial* LLGLTFOverrideCacheEntry::overrideFor(",
        "bool LLGLTFOverrideCacheEntry::sameOverride(",
        "void LLGLTFOverrideCacheEntry::hold(",
        "bool LLGLTFOverrideCacheEntry::isHeld(",
    ),
    "llviewerregion.cpp": (
        "void LLViewerRegion::refuseCachedUpdate(",
        "void LLViewerRegion::releaseCacheEntry(",
        "void LLViewerRegion::detachCachedChild(",
        "void LLViewerRegion::killOrphanCacheChildren(",
        "void LLViewerRegion::killCacheEntry(LLVOCacheEntry*",
        "void LLViewerRegion::deactivateCacheEntry(",
        "void LLViewerRegion::invalidateCacheEntry(",
        "void LLViewerRegion::invalidateOrphanCacheChildren(",
        "void LLViewerRegion::dropGLTFOverridesOfAnother(",
        "LLVOCacheEntry* LLViewerRegion::getCacheEntryForLinkset(",
        "void LLViewerRegion::cacheFullUpdateGLTFOverride(",
        "void LLViewerRegion::applyCacheMiscExtras(",
        "void LLViewerRegion::holdGLTFOverride(",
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
    parser.add_argument("--bounds-only", action="store_true", help="Run only the dormant-child bounds regressions")
    args = parser.parse_args()

    def read(path):
        if args.revision:
            return subprocess.check_output(["git", "show", f"{args.revision}:{path}"], cwd=ROOT, text=True)
        return (ROOT / path).read_text()

    parts = []
    for name, signatures in BODIES.items():
        source = read(f"indra/newview/{name}")
        parts.extend(extract(source, signature) for signature in signatures)
        parts.extend(extract(source, signature) for signature in RECOVERY_BODIES.get(name, ()) if signature in source)

    object_update = read("indra/llprimitive/alobjectupdate.cpp")
    parts.append(extract(object_update, "bool ALObjectUpdate::makesObject("))

    packer = read("indra/llmessage/lldatapacker.cpp")
    for method in ("unpackUUID", "unpackU32", "unpackU8"):
        parts.append(extract(packer, f"bool LLDataPackerBinaryBuffer::{method}("))
    packer_header = read("indra/llmessage/lldatapacker.h")
    parts.append(extract(packer_header, "inline bool LLDataPackerBinaryBuffer::verifyLength("))

    fields = ("bool hasRefusedBytes()", "bool needsFullUpdate()", "bool needsReplacement()",
              "void discardUpdate()", "bool isRefused(U32 crc)",
              "bool wasRefused()", "bool isKillable()", "void forgetRefusal()")
    header = read("indra/newview/llvocache.h")
    methods = [extract(header, signature) for signature in fields if signature in header]
    malformed = extract(read("indra/newview/llvovolume.cpp"), "if (cut != ALCompressedVolume::ECut::NONE)")
    fixture = (HERE / "vocache_recovery_contract_fixture.cpp").read_text()
    fixture = fixture.replace("// @PRODUCTION_BODIES@", "\n\n".join(parts))
    fixture = fixture.replace("// @VOLUME_REFUSAL@", malformed)
    fixture = fixture.replace("// @REFUSAL_QUERIES@", "\n    ".join(methods))
    has_uuid_handoff = "void LLViewerRegion::findOrphans(U32 parent_id," in read("indra/newview/llviewerregion.cpp")

    has_unified_cache = "void LLViewerRegion::invalidateCacheEntry(" in read("indra/newview/llviewerregion.cpp")

    with tempfile.TemporaryDirectory(prefix="alchemy-vocache-recovery-") as temporary:
        directory = Path(temporary)
        source = directory / "recovery.cpp"
        binary = directory / "recovery"
        source.write_text(fixture)
        subprocess.run(["clang++", "-std=c++20", "-Wall", "-Wextra", "-Werror",
                        "-Wno-unused-parameter", "-Wno-sign-compare",
                        f"-DRECOVERY_HAS_UUID_HANDOFF={int(has_uuid_handoff)}",
                        f"-DRECOVERY_HAS_UNIFIED_CACHE={int(has_unified_cache)}",
                        f"-DRECOVERY_BOUNDS_ONLY={int(args.bounds_only)}",
                        "-fsanitize=address,undefined", "-fno-sanitize-recover=undefined",
                        "-fno-omit-frame-pointer", "-g", str(source), "-o", str(binary)], check=True)
        return subprocess.run([str(binary)]).returncode


if __name__ == "__main__":
    raise SystemExit(main())
