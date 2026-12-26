# Focused external-review corrections — 2026-11-29

> Historical pre-main qualification record: the owner subsequently authorized
> [main promotion](MAIN_PROMOTION.md). Sources, outcomes, failures and remaining
> promotion statements below retain their original checkpoint meaning.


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


## Final hosted qualification and accepted integration

The owner accepted the substantive corrections at code-review level, conditional
on final required checks. All final hosted jobs concluded **success**. The accepted
PR21 head remains `abaf8996997f04b0fcb3de0d34d9323888fde61b` (**D**); its actual PR
checkout was `84d726ce6bad12b3c6a3fba6dae6dca8875932ea`, with identical whole tree
`2305074cc6ad86795caf45e2a2555a0f4eed773d`. The accepted native `indra` tree remains
`f2a6e493bdff89fe3d337a53dee0278e386578f5`; native sources were clean during analysis.

[PR21](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/21) was normally merged
into the maintenance transition at `8b5ac17329b9eff65f4efa324da83b9dacecbe28`.
Its entire tracked tree equals D. The following requested issue-status/evidence
follow-up changes documentation only; it preserves qualified viewer, tools,
workflow and dependency contents. The actual final follow-up commit is linked
from PR21. No published review commit was rewritten and no force push is used.

| Actual hosted check | Conclusion and source |
| --- | --- |
| [Documentation/tooling 46308165692](https://github.com/levdarkheart-lgtm/ReziumViewer/actions/runs/46308165692) | success; PR checkout 84d above; 267 Python tests / five Linux platform/private-input skips, 51-file harness, strict 3659-file owned-source scan with 0 blockers/scan errors |
| [Workflow lint 46308165724](https://github.com/levdarkheart-lgtm/ReziumViewer/actions/runs/46308165724) | success; actionlint on the same final PR |
| [Native 46308165659](https://github.com/levdarkheart-lgtm/ReziumViewer/actions/runs/46308165659) | success; viewer/Metal library/CPU targets compile; 78/78 CTest entries (67 llcommon, 11 llcorehttp), 0 failures / 420.46s; actual checkout 84d |
| Native analysis in that run | 149/149 selected initial .cpp TUs; 9 inherited findings, 0 new, 0 failures/unit errors; exact full Homebrew LLVM 23.1.6 banner, source clean, unchanged baseline |
| [Artifact-only package 46308174280](https://github.com/levdarkheart-lgtm/ReziumViewer/actions/runs/46308174280) | success; exact D checkout; Xcode 26.6 / SDK 26.5 / macOS 26 ARM64 runner; package 26.4.0.69666-alpha10; review-artifact retention succeeds and publication step is skipped (`publish=false`) |

Passing CTest entries do not establish the execution of source-internal skipped
cases; nonverbose current output does not expose that count. No historical count
is relabeled as new CI evidence. Manual benchmarks and combined_pending suites
remain preserved, excluded from ordinary selection and unqualified by opt-in alone.

Native analysis artifact **15333374377**, name `native-static-analysis`, has ZIP
SHA256 `1734f01f618102ab9891997aeeab51b835a1dd95a8bd0ae8993dc5d7aba69a81` and
report SHA256 `049cb3fe3af02ed3dc1bbe767ba1ce9544fd538a9f50042bde5b78ce333410b7`.
The 149 selected units contain 0 almetal, 0 llrender and 0 Objective-C++ TUs. This remains
an initial scope, not whole-project or native-renderer static coverage. Sonar
Cloud was skipped; no dashboard result is claimed.

## Package artifact identity and independent readback

[Artifact 15333078506](https://github.com/levdarkheart-lgtm/ReziumViewer/actions/runs/46308174280/artifacts/15333078506)
is named `native-review-abaf8996997f04b0fcb3de0d34d9323888fde61b`, 319,617,726 bytes,
retained until 2026-12-06. It contains the ZIP, checksum and hosted provenance.

- Package ZIP: `Alchemy-Metal-26.4.0.69666-alpha10-macos-arm64.zip` (319,580,819 bytes).
- ZIP SHA256: `2364e1182d1bf99b089b1969e699310a3fada1d79b4e5f216a9e915a7677c403`.
- GitHub-reported artifact-container digest: `a332d56a5e201aecf556b4bff0919ea13138967e5042bfc910a4cd7bebf846cd`; not independently recomputed locally.
- Executable SHA256: `2cfe8e6b0c0aebcab6dab23516b1aa216460b3c92f6917e3976fee25e6bde2aa`.
- Builtin metallib SHA256: `e8dbb23be140015875b36164f7c5e6ede8f2c7b0d39e80d6920c6bdc8196ef0b`.
- Hosted provenance SHA256: `c29581b2ca906d9ab82b38c109aad14623f0deaab5f7ac8968f13c772ef5fe3c`.
- Provenance verifies embedded source D, OpenHTJ2K 0.27.0 sole pixel decoder (source 72ea0450d2b522a88e7dbb9c1a9c164fb029c1f2), ARM64/imports and compiled features. OpenJPEG encoding remains separate.

Local download/checksum/extraction/executable/Info identity, 346/346 ARM64 slices,
three owned-bundle imports and strict deep signature checks pass. Actual packaged
license SHA256 `42d0a6780d64697987c5dfc4b1b0b42633c1bc1dbc2256be297107b33d000a57`
matches the hosted source-match evidence. No app was launched.

An **optional local** repeat of the builder-only verify_release helper exits 1:
its original hosted source_dir/LICENSE is unavailable locally. This is a failed
precondition for that optional repeat, not a failed hosted package check. The
byte-identical original receipt and failed local command/report are retained; no
altered/derived receipt was made to force success. Hosted verification passed
with its source available, and the independent local checks above pass.

Local package proof/commands are under
`Alchemy-candidates/maintenance-review-abaf899699-20261129/hosted-package/verification.json`.
Native proof is `artifacts/metal/review-corrections-20261129/hosted/native-proof/qualification-proof.json`.
These remain exact source-pinned evidence, not runtime, GUI, GPU or performance proof.

## Probe closure and remaining promotion boundaries

[PR22](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/22) is closed unmerged.
Final head `2d41fe4677d889cffa77d4d1a0a5bf7dde864dd5` / merge
`025b47726f1d1e5fb85557ae22e47eb5c2d61e1a` changes only root `vcpkg`.
Run 46308184693 actually selected native validation and passed the exact LLVM
preflight before deliberate cancellation after trigger evidence was retained.
It is selection proof only, not a successful probe compile/test/analysis claim.
The accepted pin remains da2be01c400dd3ed102c1198752ef44c76aabe37. Superseded ac53
native/package/probe cancellations are also excluded from qualification.

PPD-678–682 now have corrective proof plus owner code-review acceptance. PPD-683
corrects the active guide to already verified/pushed PPD-652/653/654, retaining
69619/69654/69660 historical evidence. No viewer repair is reimplemented.

Main promotion needs separate owner approval of its exact prepared checkpoint;
apply the already prepared normal-main onboarding/default-source wording during
that promotion. Tags and release publication remain explicit separate actions.
Subsequent native-renderer analysis expansion and current-package attended-skill
qualification remain the actionable follow-ups above, without a new broad
performance or visual investigation for this correction.
