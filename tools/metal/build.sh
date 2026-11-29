#!/usr/bin/env bash
# Canonical native build configuration; local development and CI share it.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd -P)"
cd "$ROOT"
ACTION="${1:-build}"
if [[ $# -gt 0 ]]; then shift; fi
if [[ "$ACTION" == help || "$ACTION" == --help || "$ACTION" == -h ]]; then
  cat <<'HELP'
Usage: tools/metal/build.sh {bootstrap|configure|build|test|package} [extra arguments]
Env: AL_METAL_MODE=development|tests|release (development)
     AL_METAL_PRESET=ninja-os-arm64|xcode-os-arm64 (ninja-os-arm64)
     AL_METAL_BUILD_DIR (build-Darwin-$preset-$mode), AL_METAL_CONFIG (Release)
     AL_METAL_DEPS_DIR (.cache/alchemy-deps), AL_METAL_JOBS (3)
     AL_METAL_CHANNEL (Alchemy Native Development), AL_METAL_PACKAGE_DIR
Configure extras go to CMake; build extras go after --config; test extras to CTest.
Bootstrap downloads pinned public inputs. Package creates a local CPack TXZ only.
HELP
  exit 0
fi
[[ "$(uname -s)" == Darwin && "$(uname -m)" == arm64 ]] || { echo 'This fork builds natively on Apple Silicon macOS' >&2; exit 2; }
MODE="${AL_METAL_MODE:-development}"
PRESET="${AL_METAL_PRESET:-ninja-os-arm64}"
case "$MODE" in development|tests|release) ;; *) echo "Unknown AL_METAL_MODE: $MODE" >&2; exit 2 ;; esac
case "$PRESET" in ninja-os-arm64|xcode-os-arm64) ;; *) echo "Unsupported native preset: $PRESET" >&2; exit 2 ;; esac
BUILD_DIR="${AL_METAL_BUILD_DIR:-build-Darwin-$PRESET-$MODE}"
[[ "$BUILD_DIR" == /* ]] || BUILD_DIR="$ROOT/$BUILD_DIR"
CONFIG="${AL_METAL_CONFIG:-Release}"
DEPS="${AL_METAL_DEPS_DIR:-$ROOT/.cache/alchemy-deps}"
CHANNEL="${AL_METAL_CHANNEL:-Alchemy Native Development}"
case "$ACTION" in
  bootstrap) exec tools/metal/bootstrap_native.sh "$@" ;;
  configure)
    [[ -f "$DEPS/openhtj2k/build-receipt.json" && -f "$DEPS/master-message-template/message_template.msg" ]] || {
      echo 'Missing public dependency bootstrap. Run tools/metal/build.sh bootstrap first.' >&2; exit 2;
    }
    DEPS="$(cd "$DEPS" && pwd -P)"
    tests=OFF
    package=OFF
    [[ "$MODE" != tests ]] || tests=ON
    [[ "$MODE" != release ]] || package=ON
    # Release-only dependency triplet is intentional: all supported modes use
    # optimized ports. AL_METAL_CONFIG=Debug needs a separate custom build.
    [[ "$CONFIG" != Debug ]] || { echo 'Debug needs a separate non-release dependency triplet; use OptDebug for the supported developer profile' >&2; exit 2; }
    cmake -S indra --preset "$PRESET" -B "$BUILD_DIR" \
      -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DVCPKG_TARGET_TRIPLET=arm64-osx-alchemy-release \
      -DVCPKG_INSTALL_OPTIONS=--clean-after-build \
      -DAL_BUILD_VIEWER=ON -DAL_BUILD_APPEARANCE_UTILITY=OFF \
      -DAL_BUILD_TESTS="$tests" -DAL_BUILD_PACKAGE="$package" -DAL_USE_VELOPACK=OFF \
      -DAL_ENABLE_PROPRIETARY=OFF -DAL_USE_LTO=OFF -DAL_USE_TRACY=OFF \
      -DAL_ENABLE_RELEASE_DEBUG_LOGGING=OFF -DAL_USE_SENTRY=OFF \
      -DAL_CHANNEL:STRING="$CHANNEL" -DAL_GRID=agni \
      -DAL_TEMPLATE_VERIFIER_MASTER_URL="file://$DEPS/master-message-template/message_template.msg" \
      -DAL_OPENHTJ2K_SOURCE_DIR="$DEPS/openhtj2k/source" \
      -DAL_OPENHTJ2K_LIBRARY="$DEPS/openhtj2k/build/libopenhtj2k.a" \
      -DAL_OPENHTJ2K_BUILD_RECEIPT="$DEPS/openhtj2k/build-receipt.json" "$@"
    ;;
  build|test|package)
    [[ -f "$BUILD_DIR/CMakeCache.txt" ]] || { echo "Missing configured build: $BUILD_DIR" >&2; exit 2; }
    if [[ "$ACTION" == build ]]; then
      cmake --build "$BUILD_DIR" --config "$CONFIG" --parallel "${AL_METAL_JOBS:-3}" "$@"
    elif [[ "$ACTION" == test ]]; then
      ctest --test-dir "$BUILD_DIR" -C "$CONFIG" --output-on-failure --no-tests=error "$@"
    else
      [[ "$MODE" == release ]] || { echo 'Packaging requires AL_METAL_MODE=release' >&2; exit 2; }
      cpack --config "$BUILD_DIR/CPackConfig.cmake" -C "$CONFIG" -G TXZ \
        -B "${AL_METAL_PACKAGE_DIR:-$BUILD_DIR/package}" "$@"
    fi
    ;;
  *) echo "Unknown action: $ACTION" >&2; exit 2 ;;
esac
