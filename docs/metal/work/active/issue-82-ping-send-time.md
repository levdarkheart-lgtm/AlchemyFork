# Issue #82 — simulator ping send timestamp

[Issue #82](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/82), parent
[intake #74](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/74), PPD-790.
Status: focused CPU and combined canonical native build/app checks passed;
owner acceptance remains pending.
This corrects RTT measurement. No reduced network latency or FPS claim is made.

## Source and ownership

- Base: `985b21e751137411656837959a3af9ec63f6c948`, the reviewed current main.
- Branch: `codex/issue-82-ping-send-time`; isolated worktree
  `/Users/dekstroza/Programming/AI/Secondlife/Alchemy-issue-82-ping-send-time`.
- Upstream: Alchemy
  [`60aa3e2f7c47b0985996e27741836a1b2983a2e1`](https://github.com/AlchemyViewer/Alchemy/commit/60aa3e2f7c47b0985996e27741836a1b2983a2e1),
  Rye, 2026-11-23, “Time a circuit's ping from when it goes out.” This is the
  older applicable omission recorded in the intake, not part of its new delta.
- Local implementation: `6ff7b4226cc8c708a9ff13360bfd694dd4e911a5`, an exact
  `cherry-pick -x` retaining upstream author, message and attribution. Both
  changed files match that upstream commit byte for byte.
- Exclusive paths: `indra/llmessage/llcircuit.cpp`,
  `indra/llmessage/tests/llcircuit_test.cpp`, and this ledger. The integrator owns
  the canonical PPD register, current-state pointers, combined build and shared
  ledgers. PPD-790 was registered there before implementation.

`pingTimerStart()` now requests `getMessageTimeSeconds(true)` immediately before
the existing ping-message construction/send path. `message.cpp` confirms that
`true` refreshes the cached message time using `totalTime()`. Receive-side
`pingTimerStop()` and its existing same-frame handling are unchanged. The test
clock models both cached frame-start time and real time, preserving the existing
averaging, resend-timeout, acknowledgement and reliable-packet cases.

## Focused verification

Executed 2026-12-06 on Apple M1 Max, ARM64 macOS 27.2.1 / 26B131, Apple clang
21.0.0 (`clang-2100.4.1.1`). No viewer or actual network transport was used. The
existing test executable compiles the real circuit implementation with its
existing stub message system, whose constructor creates no sockets/templates.

To avoid mutating either the integrator's new canonical build or another task's
qualified build, this verification compiled only the updated test and circuit
sources into private `artifacts/metal/issue-82/`. A control compiled the exact
base circuit source with the same updated tests. Compilation kept the qualified
Release flags, ARM64 target, macOS 26.0 deployment target and `-Werror`, redirected
all object outputs to the private directory, removed dependency-output flags
`-MD/-MT/-MF`, and used candidate source headers. Linking used existing unchanged
Release test-support objects, `llcommon`, `llmath`, `llcorehttp` and qualified
third-party libraries. It wrote only private executables.

The donor is
`/Users/dekstroza/Programming/AI/Secondlife/Alchemy-issue-47-completion`, build
`build-Darwin-ninja-os-arm64-development`. Its current Git HEAD is
`fa822135d5d3753e162f5619082962e959d879fc`; its CMake cache pins source
`8817e3b21454121d752daa47e4761351c60908b9`. The candidate's `indra/llcommon`,
`indra/llmath`, `indra/llcorehttp`, `indra/test` and `indra/llfilesystem` are
byte-equivalent to that cache-pinned source (`git diff --exit-code` returned 0).
All 103 reused explicit object/library/TBD inputs have SHA-256 manifests and were
identical before and after the private verification. This is focused qualification
using retained dependencies, not a freshly rebuilt whole application.

| Check | Command / evidence | Observed result |
| --- | --- | --- |
| Read-only donor command extraction | In the donor build: `/opt/homebrew/bin/ninja -f build-Release.ninja -t commands llcircuit_test` | Exit 0; saved as `donor-release-build-commands.txt` |
| Private compile/link and controlled verification | In this worktree: `python3 artifacts/metal/issue-82/verify-private.py` | Exit 0; all three compiles and both links exit 0 |
| Existing circuit suite | `artifacts/metal/issue-82/llcircuit_test-candidate '[llcircuit]~[.]' --durations yes` | Exit 0; 12 cases / 51 assertions pass, no skips |
| Exact send-time regression | Candidate executable with exact case name `llcircuit: a ping is timed from when it goes out and not from when message handling began`, plus `--success` | Exit 0; 1 case / 2 assertions pass; measured 125 ms |
| Old timestamp failing control | `artifacts/metal/issue-82/llcircuit_test-old-timestamp '[llcircuit]~[.]' --durations yes` | Expected exit 42; 11 cases pass, only new regression fails; 50 assertions pass / 1 fails, reporting `140ms == 125ms` |
| Binary architecture | `/usr/bin/file` on both private executables | Exit 0; both Mach-O 64-bit ARM64 |

The fixture starts message handling at 1024 s, sends 0.015625 s later and handles
the answer at 1024.140625 s. The repaired measurement is exactly 125 ms. The old
timestamp includes 15.625 ms of local processing, producing a 140.625 ms interval;
the existing integer `U32Milliseconds` result truncates that to the observed 140 ms.
Catch2 3.16.1 declares `TestFailureExitCode = 42`, explaining the control's exit.

Private evidence is under `artifacts/metal/issue-82/`: full exact compile/link/test
argv, cwd, exit status and duration in `commands-results.json`; runner output in
`private-verification.log`; per-command logs including `candidate-suite.log`,
`candidate-regression.log` and `old-timestamp-control-suite.log`; input manifests
`donor-inputs-before.json` / `donor-inputs-after.json`; output/source hashes in
`private-outputs.json`. Raw artifacts and the private runner remain untracked.

| Final artifact / source | SHA-256 |
| --- | --- |
| Candidate test executable | `6873e6ed26df9b30ec3eb6f2523e313be0260cb23592bed170a1288c8d9ef45b` |
| Old timestamp control executable | `a91901c58a2d6247459081be733a5e2531b99f481c463bc54d7284b4a65a19dc` |
| Candidate circuit source | `f261920ebfdbb083490ae3143998fdb1e96b10d99ee7870f9addcc2fb5105176` |
| Updated circuit tests | `8df8f55280e188bf596508070eee561d8e94f43b6cd3b45d4d1a48aa131c3528` |
| Base circuit control source | `8325afffc41a7f8279e587219f7afa9544fc09ebafeea9b63662e89033d9426d` |

## Failed attempts retained

1. The supplied default Ninja command snapshot selected RelWithDebInfo, whose
   donor `llcommon/RelWithDebInfo/libllcommon.a` did not exist. The initial private
   runner exited 1 while hashing inputs, before compiling/linking. The existing
   Release graph was then extracted read-only; no donor build was started.
   `attempt-relwithdebinfo.log`, its JSON receipt and the initial runner are kept.
2. The first Release invocation passed the candidate and produced the intended
   one-assertion old-source failure, but the private runner initially expected
   exit 1 rather than Catch2's 42. The runner therefore exited 1. Its complete
   output/commands are retained as `attempt-release-expected-exit1.log/.json`.
   After correcting that expectation, the final invocation completed with exit 0
   and preserved the same candidate-pass/control-fail behavior.

## Documentation verification

`python3 tools/metal/validate_harness.py` exited 0 after adding this ledger;
private output is `artifacts/metal/issue-82/validate-harness.log`. No repository
tool was changed, so the Python tooling unit suite is outside this change.

## Remaining boundaries

The integrator owns the new canonical `tools/metal/doctor.sh`,
`tools/metal/build.sh`, focused CTest and `tools/metal/verify_app.sh <app>` receipts;
none is claimed by this private check. No viewer/login, simulator network test,
GPU validation, sustained stability, owner acceptance or publication is claimed.
PPD-790 stays open pending that qualification and owner review. Keep the candidate
local; no push, merge or release was performed. No renderer/codec/CMake/tooling or
unrelated source was changed.

Next: integrate the exact upstream-attributed implementation plus this ledger,
run the affected circuit CTest from the new canonical build, complete the assigned
native app checks and record the source-pinned owner review boundary in the batch
ledger and PPD-790.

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
