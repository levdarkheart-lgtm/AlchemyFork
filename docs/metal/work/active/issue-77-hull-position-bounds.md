# Issue 77 — Convex-hull position bounds

Status: local/focused and combined native checks pass; owner review pending. PPD-785 stays open.

## Source and adaptation

Base: `985b21e751137411656837959a3af9ec63f6c948`, the current main used for parent issue74. Isolated branch `codex/issue-77-hull-position-bounds`. Adapt [Second Life commit4a381131e4effeced7c08d389f807de92b788fbf](https://github.com/secondlife/viewer/commit/4a381131e4effeced7c08d389f807de92b788fbf), by Andrey Kleshchev, in the existing LGPL-2.1-only source.

Validate the complete hull count before resizing or decoding. Divide available bytes into whole points, then bound each count by the remaining capacity before adding it. This avoids overflow in either aggregate addition or a count-to-bytes multiplication. Zero still means256points. Existing unaligned-safe memcpy decoding, model semantics, empty-HullList/independent-BoundingVerts handling and trailing-byte policy are retained. Unlike the upstream unconditional empty-Positions return, an empty hull list may still process its independent bounding hull; a nonempty hull list with empty positions is rejected. Rejection leaves previously published valid geometry unchanged and never publishes partial malformed hulls.

## Focused evidence

Private evidence directory: `artifacts/metal/issue-77-bounds-20261206/` in this worktree. Pinned upstream patch is retained there. Candidate-only runner: `run-candidate-only.py`; commands and exit codes: `candidate-only-model/commands.json`.

- Compile actual modified `llmodel.cpp` and actual `llmodel_test.cpp` with AppleClang ARM64 Release flags plus ASan/UBSan, using read-only qualified dependencies from the existing issue47 build: exit0 for both.
- Private native link: exit0. Duplicate-library linker warnings only.
- `candidate-only-model/llmodel-fixed '[llmodel]~[.]'`: exit0, **281 assertions in10cases**. Covers empty/truncated positions across multiple hulls, exact/trailing data, zero-as256, valid recovery, no partial bounding-hull publication, preserving prior geometry on rejection, empty hull lists with independent bounding data and existing model checks.
- Initial prepared link used missing RelWithDebInfo donor artifacts and failed before execution. Corrected Release link first encountered absent unrelated primitive-test objects; the focused link now includes the model-test object only. Preserve those failed logs in the original and `candidate-only/` directories.
- No malformed-buffer old-source executable was run. Automatic approval review rejected the earlier agent's old-code invalid-read control work as a possible cybersecurity risk; fixed-code defensive validation proceeded. Missing old-source bounds are established by pinned source inspection. This is an explicit coverage omission, not a passing failing-control claim.

The donor build was queried read-only and no build was invoked there. New objects, executables, dependency command receipts and sanitizer output reside only in this issue worktree. Combined canonical build, app verification and inherited model checks are owned by the issues75–82 integrator. No viewer launch, decoder change, GPU behavior change, FPS claim, issue closure, push, merge or release.

## Remaining acceptance

Integrate this exact source and tests; run the fresh canonical native app/affected CPU build and checks. Owner review remains required. Do not equate this narrow hull validation with nonfinite skinning issue41. Keep source identity and all failed attempts in the parent ledger.

## Combined review candidate

Integrated code `e698ffe8b40b56204cd4220816bfe5a133afdaab`, candidate69811,
passes the fresh canonical Release build,24affected CTests, ARM64/import/sole
OpenHTJ2K/signature gates and bounded normal-profile Home/fullscreen/normal-Quit
smoke. [Batch evidence](issues-75-82-review.md) records exact receipts, the helper
CMake correction, remaining live acceptance and environment/symbol limitations.
This supersedes earlier pending integration checks in this focused worktree
history; it does not invent a live voice/crossing/focus case or owner acceptance.
Fixes remain local; no issue closure, push, default merge or release.

## Owner acceptance — 2026-12-06

Owner expressly approves delivered candidate69811/review02d329 and directs merge
to the default branch. This supersedes this ledger's earlier publication/owner
hold; it does not invent a personally performed live call/crossing/focus test.
[Batch publication record](issues-75-82-review.md#owner-acceptance-and-publication--2026-12-06)
and the linked issue/PR retain the guarded head and resulting main SHA. Approved
scope may be pushed and merged; no release or unrelated repair is authorized.
