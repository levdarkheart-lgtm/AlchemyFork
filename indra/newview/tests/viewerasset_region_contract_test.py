#!/usr/bin/env python3
"""Extract the production ViewerAsset queue, coroutine and fan-out for a deterministic test."""
import argparse
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
TESTS = Path(__file__).resolve().parent
VIEWER = "indra/newview/llviewerassetstorage.cpp"
STORAGE = "indra/llmessage/llassetstorage.cpp"


def extract(source, signature):
    begin = source.index(signature)
    end = source.index("\n}", begin) + 2
    return source[begin:end] + (";" if signature.startswith(("class ", "struct ")) else "")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--emit-source", type=Path, required=True)
    args = parser.parse_args()

    viewer = (ROOT / VIEWER).read_text()
    storage = (ROOT / STORAGE).read_text()
    parts = [
        extract(viewer, "struct LLViewerAssetFlight\n"),
        extract(viewer, "class LLViewerAssetRequest :"),
        extract(viewer, "struct LLViewerAssetStorage::RequestLifetime"),
    ]
    parts.extend(extract(viewer, signature) for signature in [
        "LLViewerAssetStorage::LLViewerAssetStorage(LLMessageSystem *msg, LLXferManager *xfer)\n",
        "LLViewerAssetStorage::~LLViewerAssetStorage()", "void LLViewerAssetStorage::queueRequestHttp(",
        "struct LLScopedIncrement", "void LLViewerAssetStorage::assetRequestCoro(",
        "std::string LLViewerAssetStorage::getAssetURL(",
    ])
    parts.extend(extract(storage, signature) for signature in [
        "void LLAssetStorage::_cleanupRequests(", "LLAssetRequest* LLAssetStorage::findRequest(LLAssetStorage::request_list_t*",
        "bool LLAssetStorage::deletePendingRequestImpl(",
        "void LLAssetStorage::removeAndCallbackPendingDownloads(",
    ])
    fixture = (TESTS / "viewerasset_region_contract_fixture.cpp").read_text()
    args.emit_source.write_text(fixture.replace("// @PRODUCTION_BODIES@", "\n\n".join(parts)))


if __name__ == "__main__":
    main()
