# Issue75 — WebRTC provisioning and shutdown

Status: combined native integration passed; owner voice acceptance pending.
Issue: https://github.com/levdarkheart-lgtm/ReziumViewer/issues/75. Register IDs:
PPD-783 and adjacent PPD-791 (registered by the batch integrator before repair).

Base: main `985b21e751137411656837959a3af9ec63f6c948`;
branch `codex/issue-75-webrtc-retry`, isolated worktree
`/Users/dekstroza/Programming/AI/Secondlife/Alchemy-issue-75-webrtc-retry`.
Host: arm64 MacBookPro18,2. Initial worktree clean. Shared canonical build,
register/CURRENT/WORK and viewer are owned by the batch integrator.

## Source and adaptation

Production behavior adapted in order from secondlife/viewer commits
`45aea65c0366f3f6390f1773ff4191bc9afa6ba2`,
`b4543c3b211308eea278366edcff827573fae49f`, and
`7d22b93e0352d2a854eca36f696f75c88e7c0cc4` (Roxie Linden,
LGPL-2.1-only source headers retained). Git objects were absent; fetched
these exact commits from the official repository. No wholesale branch import.

Rejected spatial/ad-hoc provisioning and malformed answers report through the
existing randomized growing retry path. Each attempt clears its previous viewer
session; logout requires a non-null session. Quit leaves retry and logout-wait
states without waiting for unnecessary HTTP work. Obsolete capability/logout
completions change only their still-current wait state and retire their request.
The failure callback and adjacent shutdown callback tolerate a cleared agent
region; shutdown still removes participants. Existing drainConnections, native
CoreAudio/device ownership, explicit native peer close and request accounting
remain intact. No decoder or renderer changes.

## Executed evidence

- `git diff --check`: exit0.
- `python3 indra/newview/tests/voice_provisioning_test.py --output-dir artifacts/metal/issue-75/fixed`:
  exit0, **90 state/request/logout checks plus 2 cleared-region callback checks**,
  native clang++ C++20 with AddressSanitizer and UndefinedBehaviorSanitizer.
  Actual production methods are extracted unchanged; HTTP, WebRTC and observer
  boundaries are deterministic CPU substitutes. No viewer/network/device action.
- Same command with `--revision 985b21e751137411656837959a3af9ec63f6c948`
  and `--output-dir artifacts/metal/issue-75/original`: expected exit1;
  **52 failures in 90 checks**, plus UBSan null-region dereference in the separate
  callback process. Original/fixed logs retained under that artifact directory.
  The initial fixture compile exposed a missing fake state-member name; the fake
  was corrected before the reported behavioral runs.

Coverage includes both provisioning owners, full/locked/unknown statuses, five
malformed-answer forms, successful answer forwarding, reconnect identity reset,
retry notification/backoff, initial-failure no-logout, quit/late logout behavior,
request retirement, retained peer-close path, and both region-cleared callbacks.
This fixture does not establish real HTTP timing, audio devices, live voice or
owner acceptance. The batch integrator will wire the fixture into CTest after
its exclusive CMake edits and run doctor/canonical build/app checks on the combined
candidate. Live spatial/group/ad-hoc, P2P and Quit smoke checks remain required;
any viewer run requires continuous actual session-log review. PPDs remain open.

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
