# Issue76 — Voice channel lifetime, dispatch and P2P calls

Status: combined native integration passed; owner voice acceptance pending.
Issue: https://github.com/levdarkheart-lgtm/ReziumViewer/issues/76. Register:
PPD-784, maintained by the batch integrator; automated results do not close it.

Base: main `985b21e751137411656837959a3af9ec63f6c948`;
branch `codex/issue-76-voice-channel-lifetime`, isolated worktree
`/Users/dekstroza/Programming/AI/Secondlife/Alchemy-issue-76-voice-channel-lifetime`.
Finalization/review host: Darwin arm64, 2026-12-06. Prepared source/tests were
already present when exclusive worktree ownership was assigned. Their hashes
match the independently reviewed and tested candidate; finalization changes only
this ledger. Canonical register/state, CMake and the shared native build remain
owned by the batch integrator.

## Source and adaptation

Adapted production behavior in the issue's recorded order from secondlife/viewer
(Roxie Linden; original commits also credit Claude Opus 5.5):

1. `0f858b1d6585289579de58ca844bffd783bcdd8b` — owner-aware map removal and null suspend.
2. `badb68c5561c0804d133d12281f9a9f1b0787be4` — copied request identity and channel LLHandle.
3. `7a095fd9a3e25f05ad97c203b835de624a29934e` — shared first/retry join semantics and dead proximal branch removal.
4. `ea2010a1640a2d93139388689447771cc1ed9821` — mainloop reply dispatch.
5. `edead3865c1dd3acf4d9112ed67bf4f3d6fec964` — preserve a started call with absent channel info.

Exact upstream objects and authors were inspected locally. Existing LGPL version
2.1-only source headers are retained. The bounded production edit set is
`indra/newview/llvoicechannel.cpp`, `llvoicechannel.h`, and `llimview.cpp`.

The channel owning a map entry alone removes it. An HTTP coroutine carries the
original session ID for its request and a handle for later channel access; a
surviving changed-ID channel receives the reply through its own handle. All reply
effects run on mainloop after lifetime validation. Missing/closed queues drop
replies. First and retry joins pass participant-first notification only for
outgoing P2P, and last-leave hangup only for P2P. Missing info preserves an active
call; valid changed info still follows the existing replacement path. The removed
proximal branch does not remove the former channel's base-driven deactivation.
Native connection drain, audio/device ownership, renderer and decoder are unchanged.

## Executed candidate evidence

- `python3 indra/newview/tests/voice_channel_lifetime_test.py`: exit 0;
  **57 normal + 4 null-suspend + 1 unregistered-update + 1 delete-during-HTTP
  checks**, all zero failures. Independently rerun 2026-12-06 with the default
  current repaired source, clang++ C++20, ASan and UBSan. No revision override was
  used. Actual selected production bodies are extracted unchanged; HTTP, voice,
  UI and mainloop boundaries are deterministic CPU substitutes.
- `git diff --check` and `git diff --cached --check`: exit 0.
- `python3 tools/metal/validate_harness.py`: exit 0; harness structure and metadata
  validated (51 required files) after adding this ledger.

Coverage includes duplicate ownership, absent-map updates, suspend/nearby fallback,
destruction during HTTP and before dispatch, successful/error replies deferred to
mainloop, changed session identity, missing/closed queues, all group/P2P direction
flags on first/retry joins, and active-call preservation with absent information.
No invalid-memory execution or old-code failure demonstration was run in this
review/finalization. Independent review found no integration blockers; its private
source-pinned receipt is in the batch artifacts at
`artifacts/metal/intake-75-82-20261206/voice-review.md` in the integrator worktree.

Reviewed production SHA256:

- `llvoicechannel.cpp`: `a5bb3f9f0dda0f4f7642022f8110d93ccaa2f0dd9da6c4b6145cf0144aff11ca`.
- `llvoicechannel.h`: `5cc3e74aa0bd6d858405c126b4c005dda1df419995b0bd987ca9c0bf4e1cfc3b`.
- `llimview.cpp`: `d4895b34c6be2af086a0324c252c808fef5d78753de9cd175929aa71d85eb69c`.

## Integration and remaining owner boundary

Root must serialize this `llimview.cpp` patch with issue81, wire focused CTest
coverage under its exclusive CMake ownership, and qualify the combined candidate
with doctor, canonical native build, relevant tests and app verification. Those
commands were not run in this subtask. CPU fixtures do not prove actual HTTP
scheduling, native audio or drain timing. Live group/ad-hoc/P2P answer, decline,
near-simultaneous hangup, rejoin and nearby recovery remain for a logged owner
session. Owner acceptance is pending; PPD-784 remains open. This local commit
does not authorize a push, PR, merge or release; none was performed.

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
