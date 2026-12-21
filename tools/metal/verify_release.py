#!/usr/bin/env python3
"""Verify a packaged native viewer and preserve honest static release evidence."""

import argparse
import datetime
import hashlib
import json
import mmap
import os
from pathlib import Path
import platform
import plistlib
import re
import subprocess
import sys

PNJ_REVISION = "79ea20a8f5e14b0086538a2f9615972b3724b388"
PNJ_NOTICES = Path(__file__).resolve().parents[2] / "indra/cmake/licenses/PNJ2K-NOTICES.txt"
TAG_PATTERN = re.compile(r"^([0-9]+\.[0-9]+\.[0-9]+)\.([0-9]+)-alpha([1-9][0-9]*)$")
FORBIDDEN_LIBRARY = re.compile(r"OpenGL|OpenGLES|Vulkan|MoltenVK|libGL\.|libvulkan\.", re.IGNORECASE)
FORBIDDEN_SYMBOL = re.compile(r"\b_(?:gl[A-Z]\w*|CGL\w*|agl[A-Z]\w*|SDL_GL\w*|vk[A-Z]\w*)\b")


class ValidationError(ValueError):
    pass


def require(condition, message):
    if not condition:
        raise ValidationError(message)


def sha256(path):
    digest = hashlib.sha256()
    with Path(path).open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def contains_bytes(path, value):
    with Path(path).open("rb") as stream:
        if not Path(path).stat().st_size:
            return False
        with mmap.mmap(stream.fileno(), 0, access=mmap.ACCESS_READ) as mapping:
            return mapping.find(value) >= 0


def command(argv, report, *, keep_output=False, optional=False):
    argv = [str(arg) for arg in argv]
    try:
        result = subprocess.run(argv, capture_output=True, text=True, encoding="utf-8", errors="replace")
    except OSError as error:
        report["commands"].append(dict(argv=argv, exit=None, stderr=str(error)))
        if optional:
            return ""
        raise ValidationError(f"Cannot run {argv[0]}: {error}") from error
    row = dict(argv=argv, exit=result.returncode, stderr=result.stderr[:4096],
               stdout_bytes=len(result.stdout.encode()),
               stdout_sha256=hashlib.sha256(result.stdout.encode()).hexdigest())
    if keep_output:
        row["stdout"] = result.stdout
    report["commands"].append(row)
    if result.returncode and not optional:
        raise ValidationError(f"Command failed ({result.returncode}): {' '.join(argv)}")
    return result.stdout


def bundle_executable(bundle, app):
    with (bundle / "Contents/Info.plist").open("rb") as stream:
        info = plistlib.load(stream)
    require(isinstance(info, dict), f"Invalid Info.plist: {bundle}")
    name = info.get("CFBundleExecutable")
    require(isinstance(name, str) and name not in ("", ".", "..") and
            Path(name).name == name and "\x00" not in name,
            f"Invalid CFBundleExecutable: {bundle}")
    executable = (bundle / "Contents/MacOS" / name).resolve()
    require(executable.is_relative_to(app), f"Bundle executable escapes application: {bundle}")
    require(executable.is_file(), f"Missing executable: {executable}")
    return executable, info


def validate_viewer_build_version(output):
    """Check the packaged viewer's SDK, not the verifier host's selected Xcode."""
    fields = re.findall(r"^\s*(platform|minos|sdk)\s+(\S+)\s*$", output, re.MULTILINE)
    values = {name: [value for key, value in fields if key == name]
              for name in ("platform", "minos", "sdk")}
    require(all(len(items) == 1 for items in values.values()),
            "Viewer must contain one unambiguous macOS build-version record")
    record = {name: items[0] for name, items in values.items()}
    require(record["platform"] == "MACOS", "Viewer build platform must be macOS")
    versions = {}
    for name in ("minos", "sdk"):
        match = re.fullmatch(r"(\d+)\.(\d+)(?:\.(\d+))?", record[name])
        require(match is not None, f"Invalid viewer build-version {name}")
        versions[name] = tuple(int(part or 0) for part in match.groups())
    require(versions["sdk"] >= (27, 0, 0),
            "Packaged viewer requires SDK 27 or later for exact-camera frame interpolation")
    require(versions["minos"] == (26, 0, 0),
            "Viewer deployment target must remain macOS 26.0")
    return record


def validate_pnj_receipt(path, report):
    receipt = json.loads(path.read_text())
    require(isinstance(receipt, dict), "PNJ2K receipt must be an object")
    expected = dict(source_revision=PNJ_REVISION, architecture="arm64", configuration="Release",
                    deployment_target="26.0", target="aarch64-apple-darwin", version="0.3.0",
                    crate_type="staticlib", cpu_tuning="generic-arm64-runtime-simd",
                    rustc_release="1.100.1", cargo_release="1.100.1")
    require(type(receipt.get("schema_version")) is int and receipt["schema_version"] == 1,
            "Unsupported PNJ2K receipt schema")
    require(type(receipt.get("abi_version")) is int and receipt["abi_version"] == 7,
            "PNJ2K receipt must describe C ABI7")
    for name, value in expected.items():
        require(receipt.get(name) == value, f"PNJ2K receipt {name} does not match {value}")
    require(receipt.get("source_clean") is True and receipt.get("success") is True,
            "PNJ2K receipt must describe a successful clean build")
    require(receipt.get("features") == [], "PNJ2K receipt must use the reviewed empty feature set")
    native = receipt.get("native_static_libs")
    require(isinstance(native, list) and len(native) == 3 and
            all(isinstance(item, str) for item in native) and set(native) == {"-lSystem", "-lc", "-lm"},
            "PNJ2K receipt must use the reviewed system-only native link dependencies")
    for name in ("source_dir", "library_path"):
        require(isinstance(receipt.get(name), str) and Path(receipt[name]).is_absolute(),
                f"PNJ2K receipt {name} must be absolute")
    for name in ("library_sha256", "header_sha256", "cargo_lock_sha256",
                 "license_mit_sha256", "license_apache_sha256"):
        require(isinstance(receipt.get(name), str) and re.fullmatch(r"[0-9a-f]{64}", receipt[name]),
                f"PNJ2K receipt has an invalid {name} digest")
    record = dict(receipt_path=str(path), receipt_sha256=sha256(path), receipt=receipt,
                  archive_present=False, archive_hash_verified=False,
                  linked_archive_identity="Not recoverable from final Mach-O; build-time CMake receipt gate supplies link provenance",
                  runtime_decoder_verified=False)
    report["pnj2k"] = record
    source = Path(receipt["source_dir"])
    record["source_files_verified"] = []
    for relative, field in (("crates/pnj2k-capi/include/pnj2k.h", "header_sha256"),
                            ("Cargo.lock", "cargo_lock_sha256"),
                            ("LICENSE-MIT", "license_mit_sha256"),
                            ("LICENSE-APACHE", "license_apache_sha256")):
        original = source / relative
        if original.is_file():
            require(sha256(original) == receipt[field], f"PNJ2K source {relative} digest differs from receipt")
            record["source_files_verified"].append(relative)
    library = Path(receipt["library_path"])
    if library.is_file():
        record["archive_present"] = True
        require(sha256(library) == receipt["library_sha256"], "PNJ2K archive digest does not match receipt")
        with library.open("rb") as stream:
            require(stream.read(8) == b"!<arch>\n", "PNJ2K library is not a static archive")
        architectures = command(["xcrun", "lipo", "-archs", library], report).strip()
        require(architectures == "arm64", "PNJ2K archive is not ARM64-only")
        record["archive_hash_verified"] = True
    else:
        record["archive_verification_limit"] = "Original build-time archive is unavailable on this machine"
    return receipt


def validate_license(app, receipt, report):
    notice = app / "Contents/Resources/licenses/PNJ2K.txt"
    require(not notice.is_symlink() and notice.is_file(), "Missing packaged PNJ2K license: Resources/licenses/PNJ2K.txt")
    require(PNJ_NOTICES.is_file(), "Missing reviewed PNJ2K and Rust runtime notices")
    actual = sha256(notice)
    require(actual == sha256(PNJ_NOTICES), "Packaged PNJ2K license differs from reviewed source/runtime notices")
    # The full reviewed notice includes PNJ2K, its dependencies and the pinned Rust
    # standard library. The dependency receipt separately attests upstream licenses.
    content = notice.read_bytes()
    for name in ("LICENSE-MIT", "LICENSE-APACHE"):
        original = Path(receipt["source_dir"]) / name
        if original.is_file():
            require(original.read_bytes() in content, f"Packaged PNJ2K notices omit upstream {name}")
    report["pnj2k"]["packaged_license"] = dict(path=str(notice), sha256=actual,
                                                source_match=True, rust_release=receipt["rustc_release"])


def verify_release(app, source_sha, tag, receipt_path, *, report=None):
    report = report if report is not None else {}
    report.update(schema_version=1, success=False, commands=[], source_sha=source_sha, tag=tag,
                  checked_utc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
                  host=dict(system=platform.system(), machine=platform.machine(), release=platform.release()),
                  validation_scope="Static packaged-app identity/import/compiled-feature and dependency-receipt evidence; no app launch or runtime parity claim")
    require(isinstance(source_sha, str) and re.fullmatch(r"[0-9a-f]{40}", source_sha), "Source SHA must be 40 lowercase hexadecimal characters")
    report["external_revisions"] = {}
    template_revision = os.environ.get("MASTER_MESSAGE_TEMPLATE_SHA")
    if template_revision is not None:
        require(re.fullmatch(r"[0-9a-f]{40}", template_revision), "MASTER_MESSAGE_TEMPLATE_SHA must be a full commit SHA")
        report["external_revisions"]["master_message_template"] = template_revision
    match = TAG_PATTERN.fullmatch(tag)
    require(match is not None, "Release tag must be VERSION.REVISION-alphaN (for example 26.4.0.68898-alpha5)")
    app, receipt_path = Path(app).resolve(), Path(receipt_path).resolve()
    require(app.is_dir(), f"Missing application bundle: {app}")
    main, info = bundle_executable(app, app)
    report.update(app=str(app), executable=str(main), executable_sha256=sha256(main), info=info)
    version = f"{match[1]}.{match[2]}"
    require(info.get("CFBundleShortVersionString") == version,
            f"Packaged version {info.get('CFBundleShortVersionString')!r} does not match tag version {version}")
    bundle_version = info.get("CFBundleVersion")
    require(isinstance(bundle_version, str) and re.fullmatch(re.escape(match[1]) + r"(?:[dabf]|\.)" + re.escape(match[2]), bundle_version),
            "CFBundleVersion does not match the requested base version and revision")
    require(contains_bytes(main, source_sha.encode("ascii")), "Main executable does not embed requested source SHA")
    report["embedded_source_sha_verified"] = True
    build_version = command(["xcrun", "vtool", "-show-build", main], report, keep_output=True)
    report["compiled_toolchain"] = validate_viewer_build_version(build_version)
    receipt = validate_pnj_receipt(receipt_path, report)
    bundles = [app]
    for name in ("media_plugin_cef.app", "media_plugin_libvlc.app"):
        matches = [path for path in app.rglob(name) if path.is_dir() and not path.is_symlink()]
        require(len(matches) == 1, f"Expected exactly one owned media host {name}; found {len(matches)}")
        bundles.extend(matches)
    report["owned_bundles"] = []
    for bundle in bundles:
        binary, bundle_info = bundle_executable(bundle, app)
        libraries = command(["otool", "-L", binary], report, keep_output=True)
        undefined = command(["nm", "-u", binary], report)
        architectures = command(["xcrun", "lipo", "-archs", binary], report).strip()
        require(architectures == "arm64", f"Owned executable is not ARM64-only: {binary}")
        require(not FORBIDDEN_LIBRARY.search(libraries), f"Forbidden direct graphics dependency: {binary}")
        require(not FORBIDDEN_SYMBOL.search(undefined), f"Forbidden owned graphics import: {binary}")
        if bundle == app:
            require("/Metal.framework/" in libraries, "Viewer must link native Metal")
        report["owned_bundles"].append(dict(bundle=str(bundle), executable=str(binary), sha256=sha256(binary),
                                            architectures=architectures, imports_verified=True,
                                            identifier=bundle_info.get("CFBundleIdentifier")))
    symbols = command(["nm", "-m", main], report)
    defined = "\n".join(line for line in symbols.splitlines() if "(undefined)" not in line)
    markers = {"native_music": "LLStreamingAudio_CoreAudio", "webrtc_voice": "LLWebRTCVoiceClient",
               "pnj_decoder": "_pnj2k_codestream_decode", "pnj_planes_decoder": "_pnj2k_codestream_decode_planes",
               "openjpeg_encoder": "_opj_encode"}
    report["compiled_features"] = {}
    for feature, marker in markers.items():
        lines = [line for line in defined.splitlines() if marker in line]
        if feature in ("openjpeg_encoder", "pnj_decoder", "pnj_planes_decoder"):
            lines = [line for line in lines if re.search(r"\b" + re.escape(marker) + r"\b", line)]
        report["compiled_features"][feature] = dict(defined_symbol_count=len(lines), examples=lines[:3])
        require(lines, f"Missing compiled {feature} symbol evidence")
    require("openhtj2k_decoder" not in defined, "Test-only OpenHTJ2K decoder must not be linked into the viewer")
    selected_marker = b"pnj2k 0.3.0 floating-point decode;"
    require(contains_bytes(main, selected_marker), "Missing selected PNJ2K decoder engine-info marker")
    report["compiled_features"]["pnj_engine_info_marker"] = selected_marker.decode()
    validate_license(app, receipt, report)
    report["tool_versions"] = {
        "xcode": command(["xcodebuild", "-version"], report, optional=True).strip(),
        "sdk": command(["xcrun", "--sdk", "macosx", "--show-sdk-version"], report, optional=True).strip(),
        "compiler": command(["xcrun", "clang", "--version"], report, optional=True).strip(),
        "cmake": command(["cmake", "--version"], report, optional=True).splitlines()[:1],
    }
    report["success"] = True
    return report


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("app", type=Path)
    parser.add_argument("--source-sha", required=True)
    parser.add_argument("--tag", required=True)
    parser.add_argument("--pnj-receipt", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args(argv)
    report = {}
    try:
        verify_release(args.app, args.source_sha, args.tag, args.pnj_receipt, report=report)
    except (ValidationError, OSError, ValueError, plistlib.InvalidFileException) as error:
        report.update(success=False, error=str(error))
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=2) + "\n")
    if report.get("success"):
        print(f"Verified native release {args.tag}: {report['executable_sha256']}")
        return 0
    print(f"ERROR: {report.get('error', 'release validation failed')}", file=sys.stderr)
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
