# Issue52 — nonfinite directional-shadow constants

Issue: https://github.com/levdarkheart-lgtm/AlchemyFork/issues/52
Register: PPD781. Owner requests investigation and repair on2026-12-04.
Exact latest-main starting point: `7ab17fe8c02b4c118243cd568221f09384a5e74c`,
including the owner-accepted issue51 cache recovery merged via PR53.
Branch: codex/issue-52-directional-shadow-constants. Root exclusively owns
pipeline.cpp, integration, canonical register/state and the build/GPU slot.
Parallel readers own source/timeline audits and an artifact-only diagnostic patch.
No issue47 retirement source is merged into this baseline.

## Observed failure and scope

The completed eb70/69807 warm Club run150807 reports18230impostor-alpha
rejections,587base-light failures naming nonfinite directional constants, and
16deferred impostor publications. Probe census records587output-admission
failures (stage5/PASS_SIMPLE21/directional map1), while main-shadow failures
remain0. Shared selection completed by15:09:24; warnings start15:10:44, after a
read-only debugger inspection detached15:10:42.872. Warnings stop15:11:27 near
Midday restoration, with fixed Midday independently verified15:11:33.273.
The first invalid scalar and producer, debugger interaction and any regression
origin remain unproved. Original warnings are actual pre-encoding rejections,
so no bad GPU draw/attachment exists to capture until its CPU input is admitted.
Do not weaken the guards or select a graphics-quality workaround.

The full private closed log is4926810B/22435lines/SHA256
020399604e1f02372a687967cde21c7ab961b4df1d359e9b5149792e65b786a2.
The byte-zero watcher retains every byte through normal Quit. Source pipeline.cpp,
almetalworld.cpp and builtin shaders at eb70 match the previous qualified6eda
renderer; cache recovery causation is not established. Separate archive recovery
passes and is not clean-regional rendering evidence.

## Original/native ownership contract before repair

Original revision `1eb44bbd1bdc76d0100c75699bad1fb337e8cb45` pipeline.cpp
generateSunShadow produces mSunShadowMatrix/mSunClipPlanes and packDeferredUBO
copies those values for shading. Native current main retains the same split and
perspective-fit calculations, plus prior accepted finite orthographic padding.
packDeferredConstants copies into mNativeShadowData; impostor bridges add no
shadow floating-point math. Native validation rejects nonfinite matrices, clip,
resolution and parameters before encoding. It also examines unused/unbuilt
directional matrices; that is a consumer-coverage distinction, not a proved cause.

Possible singular perspective inputs include fovx0 (1/tan becomes infinite) or
ynear==yfar after a large virtual-origin subtraction. These are source hypotheses.
The split-power hypothesis is weak with default exponents(3,3,2); do not clamp
without actual evidence. Follow the first bad producer rather than sanitizing the
consumer, changing cascade/probe selection, dropping shadows or changing daylight.

## Bounded diagnosis and acceptance

Add temporary failure-only producer/pack diagnostics, capped by site, naming
first nonfinite group/index and actual fit branch/scalars with frame/pack/cube
context. Add bounded actual environment-routing proof using public C++ accessors,
so the first Shared reproduction needs no debugger pause. Preserve every render
calculation/guard. Run the established Python launcher with normal saved profile,
byte-zero log watch, fullscreen, actively applied Midday; then focus on Shared
environment in the affected Club. No camera/avatar-count capture or broad
performance recording is requested. Close viewer before offline heavy work.

Once the first producer is established, make a small ownership/math repair, add
meaningful actual-code failing/passing coverage, and run canonical build/app and
affected native checks. Remove temporary diagnostics before the final clean
candidate; verify Midday plus Shared at runtime and retain complete log-close
evidence. Deliver a source-pinned candidate with matching symbols and the same
Python normal-profile/autologin launcher. Owner acceptance/publication remains
pending for this new repair. Native AA, GTAO and general performance work remain
separate.
