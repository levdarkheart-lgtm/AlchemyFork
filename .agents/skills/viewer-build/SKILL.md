---
name: viewer-build
description: Build, verify and prepare an identifiable local ARM64 review package for Rezium Viewer using the canonical CMake/vcpkg workflow. Use for build, clean-checkout proof or packaging; publication is an explicit separate operation.
---

# Source-pinned build and package

Inputs: source ref/worktree, development/test/release configuration, output root,
channel/version and intended review package. Prerequisites and canonical commands
are in [BUILD](../../../doc/BUILD.md); publication policy and package validation
are in [RELEASING](../../../docs/RELEASING.md). Use those commands rather than an
old private CMake cache or copied dependency archive.

- Check clean/dirty source and worktree ownership; record the exact source revision
  and any dirty build inputs. Run `tools/metal/doctor.sh`, then canonical build mode.
  PNJ2K is the sole production pixel decoder; bootstrap its pinned public source
  with Rust 1.100.1 and retain the required `DEPS/pnj2k/build-receipt.json` using
  the supported helper. OpenJPEG parsing/encoding is separate; OpenHTJ2K is a
  test/benchmark reference only. Do not add a runtime decoder selector or fallback.
- Run applicable Python/harness/CPU tests and Metal compiler/device tests by their
  actual execution capability. A compilation-only or login-only result does not
  establish rendered parity, broad C++ regressions or GPU performance.
- `tools/metal/verify_app.sh "$APP"` checks Mach-O ARM64 slices only.
  Use `verify_release.py --help` for separate owned-import/source/tag checks and
  the required `--pnj-receipt DEPS/pnj2k/build-receipt.json`. Run explicit
  `codesign --verify --deep --strict` and `codesign -dvv` checks as described in
  RELEASING for actual signing status. Record executable, built-in metallib and relevant dSYM
  UUID/hash, actual package contents, signing and notarization status. Never infer
  Developer ID/notarization from successful ad-hoc codesign verification.
- Confirm app identity from `CFBundleExecutable`, `CFBundleIdentifier`, the
  configured channel and the source revision. The default preview is
  `Rezium Viewer.app`. Older builds can share a display name across channels.
- Prepare a new named review app/package without overwriting the accepted app.
  Verify the mounted package/extracted archive, identities and checksums according
  to RELEASING. Retain logs and exact output identities. Use `viewer-session` for
  requested isolated login smoke; login-dependent checks stay explicit.

Success: exact source/build/decoder identities, commands and exit codes, tests by
class, package/checksum/signature receipt and clearly stated missing checks. On
failure preserve logs, stop using prior artifacts as new-source evidence, fix
in-scope build/tooling defects and rerun the affected boundary.

Cleanup: terminate only workflow-owned build/packaging processes, detach its own
mounts and restore temporary environment/profile changes. Preserve prior apps and
failed receipts. Local package preparation does not authorize push, tag upload,
remote promotion or release publication; follow the owner's explicit approval.
