# Issue81 — Preserve conference invitation rejection

Status: combined native integration passed; owner acceptance pending.
Issue: https://github.com/levdarkheart-lgtm/ReziumViewer/issues/81. Register:
PPD-789, maintained by the batch integrator; automated results do not close it.

Base: main `985b21e751137411656837959a3af9ec63f6c948`;
branch `codex/issue-81-conference-rejection`, isolated worktree
`/Users/dekstroza/Programming/AI/Secondlife/Alchemy-issue-81-conference-rejection`.
Finalization/review host: Darwin arm64, 2026-12-06. Prepared source/tests were
already present when exclusive worktree ownership was assigned. Their hashes
match the independently reviewed and tested candidate; finalization changes only
this ledger. Canonical register/state, CMake and the shared native build remain
owned by the batch integrator.

## Source and adaptation

Adapted AlchemyViewer/Alchemy commit
`a2d4a9eb028e831c89da1ee96021d12342dd1f04`, authored by Rye
(`rye@alchemyviewer.org`, 2026-11-27; original commit also credits Claude Opus 5.5).
The exact upstream object and attribution were inspected locally. Existing LGPL
version 2.1-only source headers are retained.

The production edit is confined to `indra/newview/llimview.cpp`:
`LLViewerChatterBoxInvitation::post` checks `hasSession(session_id)` after
`addMessage` and the existing muted-sender check, before launching acceptance.
Conference policy can therefore leave/reject a session without the invitation
handler subsequently accepting it. Failed session creation also sends no accept.
Existing message policy, RLVa handling and separate voice/immediate invitation
branches are preserved. No renderer, decoder or native voice-drain change.

## Executed candidate evidence

- `python3 indra/newview/tests/conference_invitation_test.py`: exit 0;
  **27 checks, zero failures**. Independently rerun 2026-12-06 with default current
  repaired source, clang++ C++20, ASan and UBSan. No revision override was used.
  The actual invitation handler is extracted unchanged; external IM policy,
  coroutine launch and voice boundaries are deterministic CPU substitutes.
- `git diff --check` and `git diff --cached --check`: exit 0.
- `python3 tools/metal/validate_harness.py`: exit 0; harness structure and metadata
  validated (51 required files) after adding this ledger.

The candidate test covers missing-session policy outcomes (rejected conference,
friends-only rejection, muted group, failed creation), allowed friend/ordinary/group
acceptance once, muted sender, DND/self, missing capability, offline formatting,
RLVa and unchanged voice/immediate invitation branches. It injects the existing
`addMessage` policy's outcomes rather than executing that complete owner. No
old-code failure demonstration was run in this review/finalization. Independent
review found no integration blockers; its private source-pinned receipt is in
the batch artifacts at `artifacts/metal/intake-75-82-20261206/voice-review.md`
in the integrator worktree.

Reviewed production `llimview.cpp` SHA256:
`228c13027cdb4cb0e584ccd6899e2e6e70ca8584be53db0d5fca4a52ce6dcdae`.

## Integration and remaining owner boundary

Root must serialize this `llimview.cpp` patch with issue76, wire focused CTest
coverage under its exclusive CMake ownership, and qualify the combined candidate
with doctor, canonical native build, relevant tests and app verification. Those
commands were not run in this subtask. Live conference policy and voice invitation
checks remain for a logged owner session; CPU results do not prove server-side
membership or owner acceptance. PPD-789 remains open. This local commit does not
authorize a push, PR, merge or release; none was performed.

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
