# Issue 46 — Apple GPU efficiency, Home first

## Scope and ownership

Owner starts [issue 46](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/46)
on 2026-12-01, from latest main, beginning at Home. Investigation only: qualify
current frame cost and limiters before proposing production renderer changes.
Root owns this worktree, canonical records, build and runtime. Parallel agents
perform read-only telemetry, historical evidence and installed-tool audits.
Club and underwater remain subsequent scenes; no automatic teleport follows Home.

## Source and execution identity

- `git fetch origin main` exits 0; baseline
  `2521868948c34ceeabc6aee32a29540ba9f5ecf0` includes underwater PR 44.
- Isolated branch `codex/issue-46-apple-gpu-efficiency`; the older dirty Home
  checkout and all other worktrees are preserved. No production source changes.
- M1 Max, 64 GiB, macOS 27.2.1/26B131, Xcode 27.2/27B52; doctor exits 0.
- Fresh canonical bootstrap exits 0 with pinned sole OpenHTJ2K archive and
  receipt. Runtime decoder identity remains to verify before collection.
- Public dependency inputs match accepted issue-26 source. A private APFS clone
  of that public install retains status SHA256
  `3988dbbfefcb3f2eb0247f61f2e6ef0e0be5eaac848d8585859605ff60782cdf`.
  No old application objects or CMake cache are reused.
- First configure unintentionally starts dependency reinstalls because
  `AL_VCPKG_INSTALL` overrides `VCPKG_MANIFEST_INSTALL`. Owned tree stopped 143;
  log and interruption receipt retained. A fresh private install clone and
  `-DAL_VCPKG_INSTALL=OFF` correct the invocation; configure-02 exits 0.
- Canonical Release `build.sh build --target alchemy-bin`, channel
  `Alchemy GPU Audit`: first four-job invocation is intentionally
  interrupted130 after900completed steps and resumed with8jobs in the same
  exclusively owned build tree; log/receipt retained. Build02 and app identity
  qualification complete below. Build/diagnostic work stops before measured windows.

Build02 now exits0. App26.4.0.69791 is source2521868948c3, executable SHA256
aa7ad6c053469f7e7a1465090f9a05176eb32e539794d8fe81ff5615396786e7;
metallib175d552758a470db07a7a68e8d4bbdb435de428b16e91f4033cda0558d2a29f9.
ARM64 verification passes346components; deep/strict ad-hoc signature, native Metal
import, embedded source and OpenHT archive/marker checks pass. The first custom
helper call omitted its required commands list and fails1; corrected receipt passes.
All1647Release translation units have effective-O3 in the generated command database.

Dry-run0 and exact launch0 produce PID39235 in an isolated profile. Startup
explicitly reports OpenHTJ2K0.27.0 as the pixel decoder, one caller per image.
HUD is enabled; Insights/encoder timing/logging and viewer diagnostic counters are
off. MTL_CAPTURE_ENABLED permits a later bounded capture but none is active.
The profile has41graphics plus2window live assertions. Computer Use preflight0
and actual app inspection show the correct69791 login screen and visible HUD.
Username/password fields are empty. No account credentials were copied.
Actual login/Home/camera, resolution-path/dimensions and measurements still await
owner authentication and runtime verification. The login-screen HUD's120FPS is
not a Home result. No performance trace has been collected.

Private receipts are under ignored `artifacts/metal/issue-46-home/`, including
doctor, bootstrap, both configure attempts, build and discovery logs.

## Current capability findings

See the [Home audit report](../../research/issue-46-home-gpu-efficiency-20261201.md).
Installed macOS 27 provides `metalperftrace`; qualify actual per-layer frame
timeline and units before using it. It may avoid new viewer hooks or heavy traces.
Installed `gpudebug profile run` requires M3/A17+, so it is unavailable on M1 Max.
Static capture inspection and older-GPU-compatible profiling remain separate.

Main's strict benchmark is one-shot/frame-counted; quiet FRAME telemetry can
report fixed-duration app-iteration windows but not actual display timestamps.
Three adjacent windows are within-session repetitions, not independent launches.
No current-main runtime/performance result has been collected in this task.

Owner specifically confirms HUD use, then rejects mandatory HUD-off/HUD-on paired
baselines. The final protocol uses one consistent HUD-visible Home baseline with
metalperftrace supplying measurements. No duplicate HUD-off run or tooling-overhead
study is an entry gate. Use Insights for targeted diagnosis; encoder timing stays
separate from active viewer counter sampling. Issue46 is updated to this scope.

## Home execution gate and next actions

1. Owner signs into the already-running Alchemy GPU Audit69791 at Home, then
   returns control. Do not copy credentials or launch another viewer. Check
   PID39235/start/executable/profile identity before resuming; if it changed,
   inspect the new identity rather than silently substituting an app.
2. Prepared isolated profile contains415current graphics controls,41graphics
   and2window assertions from the
   owner's preferences and retained private Home destination. Do not copy account
   credentials. Preserve production main-lighting/tile defaults and normal quality.
3. Existing exact app is launched. Verify live
   OpenHTJ2K, actual Home/camera, effective settings, reconstruction execution,
   drawable/display dimensions, environment and avatar workload before sampling.
4. Qualify compact system frame data first using overview --json-include-timeline
   and an exact PID/layer filter. Separate settling, three 90-second
   steady-state windows and later motion/stop work. Adjacent windows are
   within-session repetitions. Pause the owned LEAP observer during measured
   windows; record boundaries and resume/recheck afterward. Record coverage, exclusions,
   observer state, power and thermal conditions; at least 300 frames per window.
5. Escalate only an unanswered limiter question to a bounded Overview/System
   Trace or complete-display GPU capture; retain PPD-736's capture-freeze history.
6. Publish only reviewed sanitized findings; keep raw locations, profiles and
   captures private. PPD-319 and issue 43/PPD-733 remain unresolved.

No renderer change, performance improvement, owner acceptance or release
qualification is claimed by this setup. Exact remaining runtime work is above.

Documentation harness attempts 01/02 fail recovery-pointer line budgets; paragraph
reflow preserves existing wording. Attempt03 exits0/51required files; diff-check0.
Follow-up documentation receives final harness qualification at handoff.

Owner's internal-switch question is answered from source/history, including
PPD324's earlier lost launch overrides and explicit retained-diagnostic decisions.
No renderer settings were changed for this task; do not describe defaultOFF as
disabled features or assume all earlier owner-tested launches shared these defaults.

## Latest-main documentation integration

During build, origin/main advances toe05edc92b665ff324b98b33909491c35ae307173.
Its seven changed files are documentation/index only; application source, shaders,
build and dependency inputs equal2521868948c3. The running69791 executable remains
source2521868948c3; no new-source binary is claimed. Integrate the owner cleanup
record, preserving PPD733 as deferred/parked and PPD736 dismissed rather than
requesting new underwater work. One WORK paragraph conflict is resolved by retaining
latest-main wording plus this issue46 pointer. No viewer rebuild/relaunch is needed
for a documentation-only delta. Two scripted resolution drafts stopped before
writing (line-budget assertion, then changed upstream heading); failed harness
receipts remain retained.
