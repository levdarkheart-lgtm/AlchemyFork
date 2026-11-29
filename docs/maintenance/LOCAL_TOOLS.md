# Operational tools and local evidence inventory

Inspected 2026-11-29 while transitioning accepted source
`7f5668579b31c97e573bf9f12f522954b1da53f5`. This maps implementation and provenance,
not remembered commands from previous chats. Raw captures, account configuration,
recordings and machine-specific paths remain private. No old worktree/helper or
capture was removed. [Repository inventory](INVENTORY.md) and
[history index](ARCHIVE.md) own broader documentation classification.

## Retained and generalized workflows

| Asset actually inspected | Intended home and disposition |
| --- | --- |
| Machine-local `alchemy-viewer-visual-qa` skill, `alchemy_qa.py`, `leap_probe.py`, tests and setup/verification references | Consolidated as repository `viewer-session` and `visual-regression` skills; `tools/metal/viewer_session.py` + `leap_probe.py`. Exact path/hash, typed profile merge, live position/settings and freshness gates preserved. Added isolated profiles, kernel process-start identity, owned bounded close and login-only mode. The personal legacy installation is left intact for old worktrees; the versioned repository skills/helpers are canonical for maintained viewer work. |
| `tools/metal/cua_preflight.py` | Shared exact app/hash/version/PID/profile/open-log gate. PPD-659 removes a stale Development/Diagnostic name restriction so review/release apps use the same checks. It still requires an isolated profile and does not attest world readiness. |
| `quiet_capture.py`, `capture.sh`, `trace_submissions.py`, `quiet_diagnostic_summary.py`, `perf_compare.py` | Reusable bounded recorder/offline scripts, routed by `metal-capture`, `gpu-validation` and DIAGNOSTICS. `capture.sh` only lists tools. Existing coverage/loss/interpretation limits retained. |
| `graphics_settings.py` and personal typed Graphics/Looks parser | Shared manifests plus live scene gate; manifest merge establishes intended effective configuration, while fresh runtime observations are separately required. |
| Private Home phase/window controllers, fixed-camera LEAP code, detailed record-arm scripts | Historical evidence under ignored `artifacts/metal/`; reference their report/checkpoint. Do not promote fixed PIDs, personal coordinates, source-pinned shader interventions or repeated failing recorder policies into generic skills. |
| Private CPU/GPU XML reducers, exact source/bundle verification one-offs | Historical evidence; prefer existing bounded shared reducers. Review-only `home_admission_analysis.py`, `memory_sample_analysis.py`, `performance_analysis.py` and new-study tools are retained at source `a6089d691c113b9e6bc66a09f6b65b020e70960f`, not assumed installed on accepted native source. |
| Private `ppd654-streamed-material-overrides/package-review.sh`, `issue-13-cache-visibility/verify-review-app.sh`, `test-bundled-native.sh` | Provenance/examples for `viewer-build` and maintained release tooling: source/log check, mounted DMG, executable/metallib/helper hash comparison, architecture, codesign, checksums. Per-review channel/source identifiers stay historical; publication and iCloud transfer are explicit owner operations. |
| Private `cloud_status.swift`/`verify-iCloud.swift` | Historical delivery evidence only. Account-specific sync state is not a build/release dependency or shared publication step. |
| macOS window/session setup through live accessibility/GUI control | `viewer-session`: exact PID binding, request-driven window/fullscreen operation, actual dimension verification, attended login where required. No remembered GUI coordinates or display assumptions were copied. |
| `screencapture`, `sips`, `ffmpeg` | macOS/displayed-output capture and optional offline image/video inspection. Verify actual tool capabilities and window identity. `ffmpeg` is optional; ImageMagick was absent on this Mac during inventory. No image score implies owner acceptance. |
| Xcode Instruments Game Performance Overview template | Discovered from selected Xcode, validated by recorder against instrument IDs and nonrolling retention; do not copy a personal Xcode path into repository configuration. Detailed Metal captures use Xcode or explicit instrumented capture boundaries. |
| `doctor.sh`, `build.sh`, `build_openhtj2k.sh`, `verify_app.sh`, `verify_release.py`, CTest and package tools | Canonical BUILD/RELEASING and `viewer-build`; preserve actual OpenHTJ2K archive provenance, ARM64/signature/source identity and truthful signing status. |

The personal launcher source inspected before consolidation has SHA256
`c7b7897d698189c1840221d1f9f5ab58ccde2d52d06957f76f7f2a363beccf78`;
the original LEAP probe is
`0cff50575fd03ac25c3d99ab6e9eb5494b6b5f9ed4eabc4b4ea04deb9bb743e5`.
Repository history retains the adapted implementations. No password or saved
account configuration was copied. Fresh isolated profiles require manual login;
reuse an already authorized saved session separately rather than copying secrets.

A local helper inventory enumerated 6,353 `.py/.sh/.swift/.tracetemplate` files
under ignored Metal evidence after pruning `.trace/.gputrace/.app/.dSYM` trees,
including duplicate dependency/build copies (2,622 distinct content hashes).
There were 355 helpers directly one level inside evidence directories. That file
inventory is private; these counts do not claim individual semantic review of
all generated/dependency copies. The table records selected implementation and
report inspection, with generic workflows retained and source-specific experiments
kept as history. Bulk deletion/reorganization of those assets was not attempted.

## Exercised boundaries

On this ARM64 Mac, safe `quiet_capture.py preflight` passed on Xcode26.6 build
17F113, macOS27.2.1 build26B131. It found Game Performance Overview with SHA256
`acb55044577f59565776ae995a12b6b7007f202587b5467e02914b78ae989938`,
`windowLimit=0`, and Overview/CPU/thermal instrument IDs. `recording_performed`
was false. `screencapture`, `sips`, `ffmpeg`, `swift`, `codesign`, `hdiutil`, `ditto`
and `xcrun` were found; `magick` was unavailable. Discovery is not capture proof.

`test_viewer_session.py` exercises the promoted exact-build/settings/location
fail-closed gates with offline fixtures and an owned `/bin/sleep` process.
`test_session_lifecycle.py` exercises isolated launch construction, process-start
mismatch refusal, bundled/raw-executable sibling census, actual owned `/bin/sleep` closure, isolated launch construction and Review app metadata.
`test_viewer_logs.py` exercises bounded tails, disclosure of truncation/encoding
loss and privacy-safe default summaries. Skill frontmatter/metadata was validated
with the installed skill-creator workflow and a disposable venv containing the
repository's pinned PyYAML; the first system-Python generator attempt lacked yaml
and failed before writing metadata. The successful run did not change machine
Python or personal skill files.

Actual login/world/window layout, LEAP compatibility with an attended current
session, displayed reference/candidate comparison, live Metal recording and
package publication are **not established by these offline tests**. No viewer was
launched or closed by this skills work, no owner session was disturbed, and no
new performance conclusion or acceptance was inferred. Independent task onboarding
and integrated checks are recorded in [transition evidence](TRANSITION.md).

## Specific remaining decisions

- If the owner wants automatic login, choose an authorized existing session or
  explicitly initialize a private test profile; do not share account secrets.
- A standalone deterministic window arranger should be added only if the current
  GUI workflow is shown unreliable and its API/permissions can be validated.
  The shared helper currently reports dimensions as unobserved and requires GUI proof.
- Review-only Home analysis tools remain at their explicit checkpoint. Bring a
  specific tool across only when selected by an active issue with focused tests;
  historical measurement success does not imply accepted product installation.

Retained-data exercise during integration: the optional real native serializer
fixture passes with the existing133,353-byte utility stream (96completions and
paired waits;19summary tests pass). The reader preserves raw bytes and reports
partial coverage/frame telemetry unavailable. This is format/reduction proof,
not a new viewer recording or current runtime performance result; exact hash and
private receipt location are in TRANSITION.
