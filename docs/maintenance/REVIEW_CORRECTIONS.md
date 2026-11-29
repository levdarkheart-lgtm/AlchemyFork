# Focused external-review corrections — 2026-11-29

Starting source `5365982e9e`, following pushed `5c769640f8` and authoritative native
`fa12e198ba992ebfbbf43f8577f51e214c0a61f6`. Owner confirms the fresh clean viewer
works, including tiles. Viewer tree `f2a6e493bdff89fe3d337a53dee0278e386578f5` must
remain unchanged.

PPD-678 scopes reference semantics; PPD-679 aligns ordinary test selection;
PPD-680 covers the root vcpkg gitlink; PPD-681 pins/preflights LLVM; PPD-682
updates public onboarding. Independent agents have exclusive files/worktrees.
Root owns workflow YAML, register/current state and integration.

Local focused proof, actual hosted review/CI and artifact-only packaging are
required. Preserve manual benchmarks/combined_pending and truthful coverage.
The 149-file analysis baseline excludes `almetal`, `llrender` and Objective-C++;
expanding native-renderer coverage is subsequent maintenance work, not a pass
claimed by this correction. Existing package GUI/attended checks stay explicit;
no new broad profiling or visual-quality investigation is required.

Authorization covers the review branch/CI qualification and package artifacts.
Main promotion, milestone tag publication and release publication are excluded.


## Current package and attended workflow boundaries

The owner confirms the clean 69659 viewer (pushed 5c source, identical fa12 viewer
tree) works and tiles are correct. Its actual automated startup proof is isolated
STATE_LOGIN_WAIT, native M1 Max Metal and actual OpenHTJ2K 0.27.0, followed by
owned bounded SIGTERM. It is not an automated normal-UI-Quit or visual scene test.
Prior 69660 owner tile/glass/exit acceptance remains retained with its own identity.

Remaining current-package attended-skill qualification includes requested window/
fullscreen arrangement with measured dimensions, live LEAP/login/teleport/profile
and reconstruction-path gates, and a matched displayed reference/candidate flow
when a selected task needs it. These were not established by CLI startup or
synthetic fixtures. No broad new profiling or visual-quality study is required
for the present instruction/test/CI corrections. Hosted package artifacts remain
headless build/package proof until their own applicable owner review.

## Subsequent native-renderer analysis work

The committed baseline is 149 selected C++ translation units, not project-wide
coverage. It excludes `almetal`, `llrender` and Objective-C++ production translation
units. Subsequent maintenance should inventory their shipping commands, pilot
Apple SDK/Objective-C++ parsing, report failures/coverage, triage findings and
review an intentional scope/baseline expansion. Do not present that future work
as part of the current 149-file gate or as a substitute for Metal compiler/API/GPU and
rendered verification. Sonar external setup remains separate.

## Qualification process

Use a review PR targeting the public transition branch (native/harness filters
include codex/maintenance-* before main promotion), enable only maintained
harness/lint/native checks as needed, and record actual job URLs/results. A
separate unmerged dependency-only probe changes only a root vcpkg gitlink in
its review branch to verify the native path trigger. The accepted correction
candidate retains its original gitlink and complete fa12 viewer tree.

The manual package workflow is dispatched on the corrected review definition
with explicit source SHA and publish=false. Verify ZIP/checksum/provenance
artifact presence and confirm no tag/release is created. Main promotion and
milestone/public release publication require separate owner authorization.

## Integrated local checks

Commands run in the correction worktree on ARM64 macOS 27.2.1; all exit 0:

- `/tmp/alchemy-transition-venv/bin/python -m unittest discover -s tools/metal/tests -v`: 267 tests, one optional private-input skip.
- `python3 tools/metal/validate_harness.py`: 51-file harness.
- `tools/metal/doctor.sh --toolchain-only`: M1 Max, ARM64, Xcode 26.6, CMake 4.4.4 and Metal compiler found; no GPU/runtime qualification implied.
- `actionlint`, `git diff --check`, and `bash -n` for all six Metal shell scripts.
- `git diff --exit-code fa12e198ba -- indra .gitmodules vcpkg`: accepted viewer/dependency source unchanged.
- Analyzer baseline diff is empty; its blob remains `0209ffea0b6933c090ee9b868f2e974fcdb9b4f5`.
- `provision_llvm.py --install` and `analyze.py --check-toolchain` with its isolated executable: exact Homebrew LLVM 23.1.6 accepted. Existing checksum-verified local package cache reused; no Homebrew keg/opt changes.

Receipts are under `artifacts/metal/review-corrections-20261129/` (ignored local evidence).
Agent receipts retain 13 real CTest fixture policy tests, four expected old-wrapper
control failures, actual 80-to-78 native graph selection census (not execution),
14 quality tests, both isolated bottle variants on macOS27, private-library loader
trace and native SDK compile-command control. Hosted macOS26 remains separate.

## Hosted qualification status before candidate commit

Maintained harness (`404476487`) and workflow-lint (`404472394`) definitions are
now active under the owner's explicit review/CI authorization. Former upstream
workflows remain disabled. No main, tag or release mutation occurred. Candidate
PR/native checks and manual artifact-only packaging are not yet claimed passed.
Their final run URLs, tested source/merge SHA, job conclusions and artifacts will
be retained in the review PR and local qualification receipts.

## Superseded initial qualification

Initial candidate `ac53deae383a15a4203846656cda25fed339f21c` passed hosted
workflow lint and Linux harness (265 tests/five platform/private-input skips).
Its native and probe runs passed exact LLVM preflight on hosted macOS26, but
were canceled together with package run46307607549 after independent review
reproduced script/build-and-test exclusion bypasses. These are partial results,
not final native/package qualification. The follow-up rejects independent
execution modes in ordinary runs, retains explicit opt-in, and adds two real
manual-population control tests (13 total selection fixtures). Replacement
source/run identities and final outcomes are recorded in the review PR/receipts.
