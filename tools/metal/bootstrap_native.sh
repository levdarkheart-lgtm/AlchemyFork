#!/usr/bin/env bash
# Public, source-pinned dependencies shared by local builds and Actions.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd -P)"
cd "$ROOT"
[[ "$(uname -s)" == Darwin && "$(uname -m)" == arm64 ]] || { echo 'Native Apple Silicon macOS is required' >&2; exit 2; }
DEPS="${AL_METAL_DEPS_DIR:-$ROOT/.cache/alchemy-deps}"
mkdir -p "$DEPS"
DEPS="$(cd "$DEPS" && pwd -P)"
# Submodule revisions are pinned by the parent source tree. Never substitute a
# globally installed vcpkg or a private dependency archive.
git submodule update --init --recursive
if [[ ! -x vcpkg/vcpkg ]]; then ./vcpkg/bootstrap-vcpkg.sh -disableMetrics; fi
tools/metal/build_pnj2k.sh --source-dir "$DEPS/pnj2k/source" \
  --build-dir "$DEPS/pnj2k/build" --receipt "$DEPS/pnj2k/build-receipt.json" \
  --jobs "${AL_METAL_JOBS:-3}"
# OpenHTJ2K is a CPU-test oracle only and is never linked into the viewer.
if [[ "${AL_METAL_MODE:-development}" == tests ]]; then
  tools/metal/build_openhtj2k.sh --source-dir "$DEPS/openhtj2k/source" \
    --build-dir "$DEPS/openhtj2k/build" --receipt "$DEPS/openhtj2k/build-receipt.json" \
    --jobs "${AL_METAL_JOBS:-3}"
fi
TEMPLATE_REVISION=9e1954e67f9ff99e0a6335457cda92a9f84a02a1
TEMPLATE_SOURCE="$DEPS/master-message-template"
if [[ ! -d "$TEMPLATE_SOURCE" ]]; then
  git init "$TEMPLATE_SOURCE"
  git -C "$TEMPLATE_SOURCE" remote add origin https://github.com/secondlife/master-message-template.git
  git -C "$TEMPLATE_SOURCE" fetch --depth 1 origin "$TEMPLATE_REVISION"
  git -C "$TEMPLATE_SOURCE" checkout --detach FETCH_HEAD
fi
[[ "$(git -C "$TEMPLATE_SOURCE" rev-parse HEAD)" == "$TEMPLATE_REVISION" ]] || { echo 'Unexpected master-message-template revision' >&2; exit 2; }
[[ -z "$(git -C "$TEMPLATE_SOURCE" status --porcelain --untracked-files=all)" ]] || { echo 'Dirty master-message-template source' >&2; exit 2; }
test -r "$TEMPLATE_SOURCE/message_template.msg"
printf 'Public dependencies ready: %s\n' "$DEPS"
