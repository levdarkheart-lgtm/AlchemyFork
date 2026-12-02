# Issue46 — SSR source-position candidate

## Result and limits

A small local shader candidate reuses the same source-position transform across
rough reflection rays. On one preserved Home main-base capture, Xcode Reload
A/B/A measures31.24/26.31/31.13ms, with214allocated/high registers throughout.
The candidate is15.633%below the control mean, about4.875ms for this isolated
pass. **This is not a measured live viewer FPS or CPU improvement.** The controls
drift−0.352%. No universal pixel identity or three-scene/environment acceptance
is claimed.

The local69794viewer passes ten existing native GPU cases,2,359,941assertions,
zero skipped tests, with Metal API and shader validation. A normal-profile Home
spotcheck reaches world start, verifies actual soleOpenHTJ2K0.27.0, native
fullscreen3456×2168 and actively applied Midday, renders the scene, then quits
normally. The owner's earlier69791main-lighting candidate is retained unchanged.
Proposed source remains local; findings are published under issue46.

## Why this candidate

The new explicit-cue Home profile completes31.40ms Medium/Overlapping. The actual
API30base fragment accounts for31.39ms; inclusive source shares are SSR78.42%,
pattern78.31%, tracer74.84%, linear-depth48.81%, base probes14.70%. Bound probe
textures still carry warming labels. These nested costs are not additive frame
budgets or proof matrix arithmetic is the limiter. They establish SSR as the
largest named source region, independently of the earlier loading-only profile.

The exact matrix expression for the original source point is invariant across
the rough-ray loop. Candidate d209cfd22d31733459a8e5c349a94e8553d19c74 moves it
outside that loop and passes the same float3 to the sole static tracer caller.
Runtime integration is476f464abf1f1b108e276af71e725cc221e4bcf4, one shader+6/−3
on the locally qualified ready-gate baseaca00c8602. The shader source hash is
0c3968f2196f352d7d593f98aaffa577b80719de2d5a633044fb9c68dfdd54e3.

Original1eb44bbd1bdc76d0100c75699bad1fb337e8cb45,
class3/deferred/screenSpaceReflUtil.glsl76–84/397–409, transforms source and ray
endpoint with homogeneous w=1 and then subtracts the source. That expression,
float/vector types and endpoint add→transform→subtract order remain unchanged.
History pairing623, accepted minimum-four rough rays628 and water receiver
contract630 remain. No sample count, sampler, LOD, threshold, branch, quality,
pass, attachment, host layout or default changes. The rejected scheduling reorder
65276d610c and unqualified sample→read idea are absent.

Independent source review accepts the exact+6/−3patch; optimized26.0Metal3.1
fast-math/preserve-invariance/source-recording compile passes. Source inspection
alone did not establish work reduction: compiler CSE and longer register liveness
were explicit adverse possibilities before replay. Direct candidate compile and
canonical build are separate artifacts; actual canonical test and viewer bundles
both contain librarybf14de5dfaf1f99084ed576f523303681fbbf52bb3dc2214ef7bd3f3c0ba0388.

## Same-input replay

| Sequence | GPU replay ms | Allocated/high registers |
| --- | ---: | ---: |
| Original A1, whitespace-only Reload control |31.24|214/214|
| Candidate B, four reviewed source edits |26.31|214/214|
| Original A2, four edits undone then Reload |31.13|214/214|

Xcode27.2/macOS27.2.1, M1Max, fresh Medium/Overlapping profiling, same recorded
inputs/PSO/state. Spilled Bytes is blank/unavailable. The original source is
restored and replay-only whitespace discarded on stop. Xcode showsFinished,
quits normally and PID10862absence is verified before app/native qualification.
Original embedded profile export completes4,058,752,214logical bytes and retains
profiler_raw. No private capture is uploaded.

The UI connection interrupted a multi-action edit. Two edits including one
incorrect replacement were observed and undone; the four reviewed chunks were
then applied directly to visible source selections and verified before Reload.
No malformed source was profiled. A review receipt initially hashed an empty
working diff after commit; its original receipt is retained and corrected against
the committed1983byte patch,b8609a1487ab7f9542cdcff98a0b773bd541716f26773c78365d2fd573da8171.
These workflow failures remain private receipts, not renderer defects.

## Candidate build and GPU correctness

Canonical doctor/configure/build pass0; build290.671s, Release/ARM64/26.0,
source recording/testsON. verify_app checks346ARM64slices/0invalid; deep/strict
codesign verification passes0.69794executable SHA256:
35d89180584eb894baf5050fc9b500055f444f9f2be50d8f8777c640c39030ec;
UUIDF384A807-6AD5-3542-8FAD-7F801002EEFC.

| Native selection | Cases | Assertions | Result |
| --- | ---: | ---: | --- |
| SSR coordinates, default-only SSR/hero order, base fast paths |6|7,922|pass0|
| Rough water, moving history, grazing receiver, no self-feedback |4|2,352,019|pass0|

Both use the exact candidate library in the test bundle, API/shader validationON,
captureOFF and fresh test processes. Zero test skips. Base includes18jitter
phases with actual/oracle RGB equality and nonempty SSR; history noncommuting
matrix oracle is CPU numerical, while moving-water fixtures consume history on
GPU. Rough-water4/128budget check has positive SSR controls,180measured worlds
after72warm, mean raw MAE0.00517173 and residualRMS0.00902113. High-budget output
uses the same shader, not an independent physical reference. Moving history
covers342worlds/one skipped publication. Water-only feedback108worlds has exactly
zero measured raw RGB/alpha feedback. No new tests or loosened thresholds.

The initial wrapper exits1 after mistaking the fixture's skipped-publication
metric for a skipped test. Native processes both exit0 with all6/4cases passed;
receipt classification is corrected without rerunning tests. The wrapper failure
and correction remain recorded. A bounded first-case sample shows actual
validation pipeline compilation, not a capture/profile stall.

## Normal Home check and delivery

The separate local review app is69794under Alchemy-candidates/issue-46-ssr-origin-
20261202, with a named launch command, exact executable guard, normal saved
profile/cache, Home destination, main merge1 and HUD/InsightsON. Capture, API/
shader validation, stage/family diagnostic environment are absent. macOS startup
hardcodes fullscreenfalse; FullScreen/WindowMaximized settings cannot be claimed
to enforce native fullscreen. Root uses Window→Enter Full Screen and verifies
Exit Full Screen, then actively applies Midday after world start. No camera or
avatar-count gate/recording and no other scene travel.

Run25912logs soleOpenHTJ2K0.27.0 and source-pinned69794world start. The remembered
login form required Return despite--autologin; the future helper includes the
previously qualified saved-form connect fallback. Home pool/foliage/water render
without an obvious new artifact in this spotcheck. HUD snapshot22.84FPS /
81.13msGPU /43.78msFrameInterval, Spatial2592×1626→3456×2168. This single snapshot
is not an A/B performance result and cannot supply CPU time by subtraction.
HUD also reports2shader compilations/309.50ms during startup/new-library use;
no cache cause or Task3resumption is inferred. Normal UI Quit/kernel absence and
missing-only PSOarchive restoration are verified. No crash occurs in this run.

Owner testing and broader scene, regional/night environment and uncaptured FPS/
pacing validation remain pending before production selection. The supported
arithmetic improvement is a candidate; keep source local pending the owner's
review/approval. The earlier main-lighting review app remains available separately.

## Capture crash remains separate

[Controlled first fault and recovery](../work/active/issue-46-task-5-main-base-cost.md#controlled-first-fault-ppd745)
retain745/746. AppleGPUToolsCapture faults at stopCapture while serializing
residency resources after ordinary→selected capture; the nil private stream's
origin remains unproved. Fresh selected-only9829success permits this profile.
Use separate fresh processes operationally; no renderer residency repair or
public Apple workaround is claimed. The shader candidate does not fix that crash.
