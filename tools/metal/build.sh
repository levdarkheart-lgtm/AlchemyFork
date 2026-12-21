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
     AL_METAL_INCLUDE_MANUAL=0|1 (0; test only)
Configure extras go to CMake; build extras go after --config; test extras to CTest.
Ordinary tests exclude manual and combined_pending labels. Set
AL_METAL_INCLUDE_MANUAL=1 to opt into those suites with the usual CTest filters.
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
    [[ -f "$DEPS/pnj2k/build-receipt.json" && -f "$DEPS/master-message-template/message_template.msg" ]] || {
      echo 'Missing public dependency bootstrap. Run tools/metal/build.sh bootstrap first.' >&2; exit 2;
    }
    DEPS="$(cd "$DEPS" && pwd -P)"
    tests=OFF
    package=OFF
    dependency_arguments=(
      "-DAL_PNJ2K_SOURCE_DIR=$DEPS/pnj2k/source"
      "-DAL_PNJ2K_LIBRARY=$DEPS/pnj2k/build/target/aarch64-apple-darwin/release/libpnj2k_capi.a"
      "-DAL_PNJ2K_BUILD_RECEIPT=$DEPS/pnj2k/build-receipt.json"
    )
    if [[ "$MODE" == tests ]]; then
      tests=ON
      [[ -f "$DEPS/openhtj2k/build-receipt.json" ]] || {
        echo 'Missing OpenHTJ2K CPU-test reference. Run AL_METAL_MODE=tests tools/metal/build.sh bootstrap first.' >&2; exit 2;
      }
      dependency_arguments+=(
        "-DAL_OPENHTJ2K_SOURCE_DIR=$DEPS/openhtj2k/source"
        "-DAL_OPENHTJ2K_LIBRARY=$DEPS/openhtj2k/build/libopenhtj2k.a"
        "-DAL_OPENHTJ2K_BUILD_RECEIPT=$DEPS/openhtj2k/build-receipt.json"
      )
    fi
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
      "${dependency_arguments[@]}" "$@"
    ;;
  build|test|package)
    [[ -f "$BUILD_DIR/CMakeCache.txt" ]] || { echo "Missing configured build: $BUILD_DIR" >&2; exit 2; }
    if [[ "$ACTION" == build ]]; then
      cmake --build "$BUILD_DIR" --config "$CONFIG" --parallel "${AL_METAL_JOBS:-3}" "$@"
    elif [[ "$ACTION" == test ]]; then
      case "${AL_METAL_INCLUDE_MANUAL:-0}" in
        1)
          echo 'Manual/unqualified suites explicitly enabled; their labels and qualification are unchanged.'
          ctest --test-dir "$BUILD_DIR" -C "$CONFIG" --output-on-failure --no-tests=error "$@"
          ;;
        0)
          for argument in "$@"; do
            case "$argument" in
              --test-dir|--test-dir=*)
                echo 'Ordinary tests use AL_METAL_BUILD_DIR for discovery and execution; set it instead of passing --test-dir.' >&2
                exit 2
                ;;
              -C*|--build-config|--build-config=*)
                echo 'Ordinary tests use AL_METAL_CONFIG for discovery and execution; set it instead of passing -C/--build-config.' >&2
                exit 2
                ;;
              -S*|--script|--script=*|--script-new-process|--script-new-process=*|--build-and-test)
                echo 'Script/build-and-test modes select their own test graph; use direct CTest or explicitly opt in with AL_METAL_INCLUDE_MANUAL=1.' >&2
                exit 2
                ;;
              --rerun-failed|--rerun-failed=*)
                echo 'CTest --rerun-failed bypasses exclusions; use an ordinary -R selection or explicitly opt in with AL_METAL_INCLUDE_MANUAL=1.' >&2
                exit 2
                ;;
            esac
          done
          # Repeated CTest -LE options are conjunctive. Keep this default
          # exclusion independent so caller -R/-L/-LE filters cannot weaken it.
          [[ "$(ctest --help)" == *--exclude-from-file* ]] || {
            echo 'Ordinary tests require CTest --exclude-from-file support; install the pinned build requirements.' >&2
            exit 2
          }
          selection_dir="$(mktemp -d "${TMPDIR:-/tmp}/alchemy-ctest.XXXXXX")"
          trap 'rm -f "$selection_dir/tests.json" "$selection_dir/excluded.txt"; rmdir "$selection_dir"' EXIT
          ctest --test-dir "$BUILD_DIR" -C "$CONFIG" --show-only=json-v1 > "$selection_dir/tests.json"
          python3 - "$selection_dir/tests.json" "$selection_dir/excluded.txt" "$@" <<'PY'
import json
from pathlib import Path
import sys

try:
    excluded = []
    for test in json.loads(Path(sys.argv[1]).read_text())["tests"]:
        labels = next((item["value"] for item in test.get("properties", [])
                       if item["name"] == "LABELS"), [])
        if {"manual", "combined_pending"}.intersection(labels):
            name = test["name"]
            if "\n" in name or "\r" in name:
                raise ValueError("An excluded test name cannot contain a newline")
            excluded.append(name)
    # Preserve caller exclusion files too; the wrapper's final option must not
    # replace a requested exclusion when CTest accepts one file at a time.
    arguments = iter(sys.argv[3:])
    for argument in arguments:
        if argument == "--exclude-from-file":
            path = next(arguments, None)
            if path is None:
                raise ValueError("--exclude-from-file requires a file")
            excluded.extend(Path(path).read_text().splitlines())
        elif argument.startswith("--exclude-from-file="):
            excluded.extend(Path(argument.split("=", 1)[1]).read_text().splitlines())
    Path(sys.argv[2]).write_text("\n".join(dict.fromkeys(excluded)) + "\n")
except (OSError, ValueError, KeyError, TypeError) as error:
    print(f"Cannot select ordinary CTests: {error}", file=sys.stderr)
    sys.exit(2)
PY
          echo 'Ordinary tests exclude manual and combined_pending; opt in with AL_METAL_INCLUDE_MANUAL=1.'
          ctest --test-dir "$BUILD_DIR" -C "$CONFIG" --output-on-failure --no-tests=error "$@" \
            --exclude-from-file "$selection_dir/excluded.txt"
          ;;
        *) echo 'AL_METAL_INCLUDE_MANUAL must be 0 or 1' >&2; exit 2 ;;
      esac
    else
      [[ "$MODE" == release ]] || { echo 'Packaging requires AL_METAL_MODE=release' >&2; exit 2; }
      cpack --config "$BUILD_DIR/CPackConfig.cmake" -C "$CONFIG" -G TXZ \
        -B "${AL_METAL_PACKAGE_DIR:-$BUILD_DIR/package}" "$@"
    fi
    ;;
  *) echo "Unknown action: $ACTION" >&2; exit 2 ;;
esac
