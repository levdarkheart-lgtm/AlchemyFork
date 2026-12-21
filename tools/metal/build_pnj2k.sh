#!/usr/bin/env bash
# Required production decoder dependency. Never alters the pinned upstream checkout.
set -euo pipefail
exec python3 - "$@" <<'PY'
import argparse
import datetime
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import shutil
import subprocess
import sys

REVISION = "79ea20a8f5e14b0086538a2f9615972b3724b388"
REPOSITORY = "https://github.com/AlchemyViewer/pnj2k.git"
TARGET = "aarch64-apple-darwin"
VERSION, ABI = "0.3.0", 7
RUST_RELEASE = "1.100.1"
parser = argparse.ArgumentParser(description="Build the pinned ARM64 PNJ2K production static library.")
parser.add_argument("--source-dir", type=Path, required=True)
parser.add_argument("--build-dir", type=Path, required=True)
parser.add_argument("--receipt", type=Path, required=True)
parser.add_argument("--cargo-home", type=Path)
parser.add_argument("--jobs", type=int, default=4)
args = parser.parse_args()
if platform.system() != "Darwin" or platform.machine() != "arm64":
    parser.error("this dependency must be built natively on Apple Silicon macOS")
if not 1 <= args.jobs <= 4:
    parser.error("--jobs must be between 1 and 4")
source, build, receipt_path = (p.expanduser().resolve() for p in
                               (args.source_dir, args.build_dir, args.receipt))
if (build == source or build.is_relative_to(source) or source.is_relative_to(build)
        or receipt_path.is_relative_to(source)):
    parser.error("build directory and receipt must be outside the clean source checkout")
cargo_home = (args.cargo_home.expanduser().resolve() if args.cargo_home else build / "cargo-home")
if cargo_home == source or cargo_home.is_relative_to(source):
    parser.error("cargo home must be outside the clean source checkout")
for path in (build, cargo_home, build / "tmp", receipt_path.parent):
    path.mkdir(parents=True, exist_ok=True)
attempt = receipt_path.with_name(receipt_path.name + ".attempt.json")
environment = dict(os.environ, CARGO_HOME=str(cargo_home), CARGO_TARGET_DIR=str(build / "target"),
                   TMPDIR=str(build / "tmp"), MACOSX_DEPLOYMENT_TARGET="26.0", CARGO_INCREMENTAL="0",
                   RUSTFLAGS="", CARGO_ENCODED_RUSTFLAGS="")
record = dict(schema_version=1, source_revision=REVISION, repository=REPOSITORY,
              source_dir=str(source), architecture="arm64", target=TARGET, configuration="Release",
              deployment_target="26.0", version=VERSION, abi_version=ABI, source_clean=False,
              features=[], crate_type="staticlib", cpu_tuning="generic-arm64-runtime-simd",
              environment={k: environment[k] for k in ("CARGO_HOME", "CARGO_TARGET_DIR", "TMPDIR",
                           "MACOSX_DEPLOYMENT_TARGET", "CARGO_INCREMENTAL", "RUSTFLAGS", "CARGO_ENCODED_RUSTFLAGS")},
              started_utc=datetime.datetime.now(datetime.timezone.utc).isoformat(), commands=[], success=False)

def save():
    attempt.write_text(json.dumps(record, indent=2) + "\n")

def run(argv, *, quiet=False):
    argv = [str(x) for x in argv]
    result = subprocess.run(argv, env=environment, capture_output=True, text=True, cwd=build)
    record["commands"].append(dict(argv=argv, exit=result.returncode, stdout=result.stdout, stderr=result.stderr))
    save()
    if not quiet:
        if result.stdout: print(result.stdout, end="", flush=True)
        if result.stderr: print(result.stderr, end="", file=sys.stderr, flush=True)
    if result.returncode:
        raise RuntimeError(f"Command exited {result.returncode}: {argv}")
    return result

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def check_source():
    if run(["git", "-C", source, "rev-parse", "HEAD"], quiet=True).stdout.strip() != REVISION:
        raise RuntimeError("PNJ2K source is not the pinned revision")
    if run(["git", "-C", source, "status", "--porcelain", "--untracked-files=all"], quiet=True).stdout.strip():
        raise RuntimeError("PNJ2K source must be entirely clean")

try:
    # A previous success must not attest a failed rebuild.
    if receipt_path.exists(): receipt_path.unlink()
    if not source.exists():
        source.parent.mkdir(parents=True, exist_ok=True)
        run(["git", "init", source])
        run(["git", "-C", source, "remote", "add", "origin", REPOSITORY])
        run(["git", "-C", source, "fetch", "--depth", "1", "origin", REVISION])
        run(["git", "-C", source, "checkout", "--detach", "FETCH_HEAD"])
    check_source()
    header = source / "crates/pnj2k-capi/include/pnj2k.h"
    if not re.search(r"^#define PNJ2K_ABI_VERSION 7$", header.read_text(), re.M):
        raise RuntimeError("PNJ2K C header ABI differs from the reviewed ABI7")
    record["source_tree"] = run(["git", "-C", source, "rev-parse", "HEAD^{tree}"], quiet=True).stdout.strip()
    record["header_path"], record["header_sha256"] = str(header), sha(header)
    record["cargo_lock_sha256"] = sha(source / "Cargo.lock")
    record["rustc"] = shutil.which("rustc") or "rustc"
    environment["RUSTC"] = record["rustc"]
    record["rustc_version"] = run([record["rustc"], "--version", "--verbose"], quiet=True).stdout.strip()
    record["cargo_version"] = run(["cargo", "--version"], quiet=True).stdout.strip()
    rust_release = re.search(r"^release: (\S+)$", record["rustc_version"], re.M)
    cargo_release = re.fullmatch(r"cargo (\S+) \(.*\)", record["cargo_version"])
    if (not rust_release or rust_release[1] != RUST_RELEASE or
            not cargo_release or cargo_release[1] != RUST_RELEASE):
        raise RuntimeError(f"PNJ2K requires Rust/Cargo {RUST_RELEASE} to match the packaged runtime notices; "
                           "provision that exact toolchain and place its bin directory first in PATH")
    record.update(rustc_release=rust_release[1], cargo_release=cargo_release[1],
                  license_mit_sha256=sha(source / "LICENSE-MIT"),
                  license_apache_sha256=sha(source / "LICENSE-APACHE"))
    record["sdk_version"] = run(["xcrun", "--sdk", "macosx", "--show-sdk-version"], quiet=True).stdout.strip()
    record["xcode_version"] = run(["xcodebuild", "-version"], quiet=True).stdout.strip()
    command = ["cargo", "rustc", "--manifest-path", source / "Cargo.toml", "--locked", "--release",
               "--target", TARGET, "--jobs", args.jobs, "--package", "pnj2k-capi", "--no-default-features",
               "--lib", "--crate-type", "staticlib", "--", "--print=native-static-libs"]
    result = run(command)
    native = re.findall(r"native-static-libs:\s*([^\n]+)", result.stdout + result.stderr)
    # This reviewed native target needs only macOS's system C/math library.
    if not native or set(native[-1].split()) != {"-lSystem", "-lc", "-lm"}:
        raise RuntimeError("PNJ2K Rust native link dependencies differ from the reviewed macOS set")
    record["native_static_libs"] = native[-1].split()
    library = build / "target" / TARGET / "release/libpnj2k_capi.a"
    if not library.is_file() or library.read_bytes()[:8] != b"!<arch>\n":
        raise RuntimeError("PNJ2K did not produce the expected static archive")
    if run(["xcrun", "lipo", "-archs", library], quiet=True).stdout.strip() != "arm64":
        raise RuntimeError("PNJ2K static archive must contain ARM64 only")
    check_source()
    record.update(library_path=str(library), library_sha256=sha(library), source_clean=True, success=True,
                  finished_utc=datetime.datetime.now(datetime.timezone.utc).isoformat())
    save()
    receipt_path.write_text(json.dumps(record, indent=2) + "\n")
    print(json.dumps({"source_dir": str(source), "library": str(library), "receipt": str(receipt_path),
                      "sha256": record["library_sha256"]}), flush=True)
except (OSError, RuntimeError, ValueError) as error:
    record.update(error=str(error), finished_utc=datetime.datetime.now(datetime.timezone.utc).isoformat())
    save()
    print(f"ERROR: {error}", file=sys.stderr)
    raise SystemExit(1)
PY
