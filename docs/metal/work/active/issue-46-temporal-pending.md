# Issue46 — Temporal and Aurora remain pending

## Intake — PPD748

Owner reports both Aurora and Temporal stay at **Pending next world frame** in
the69794SSR review candidate. Actual runningPID27146 uses source476f464abf,
normal saved profile, capture/API/shader validation off and main-lighting merge1.
The private current-run log repeatedly records pipeline_temporal_reconstruction_
native.inl89: **Temporal world publication canceled; retaining the previous
display: Temporal motion inputs are incomplete or incompatible**. UI wording
alone was a symptom; actual world publication is being rejected.

Register before any proposed repair. The exact failed motion predicate is not yet
identified, and attribution to the SSR arithmetic change, main merge, settings or
another existing path is unproved. Preserve both the owner candidate and earlier
69791candidate. No relaunch, teleport, graphics change or capture has been made
by root for this report. Source and current runtime inspection proceed in parallel;
root owns canonical docs/runtime/integration and agents are read-only.

## Next action

Inspect the current UI/status and exact motion-input validator, producer resources,
formats/sizes and per-world ownership. Join a failing predicate to runtime/source
before editing; compare the source-pinned baseline and existing activation tests.
Keep733underwater flicker parked; this is mode activation failure at the current
owner scene, not automatic resumption of that separate issue. Findings are pushed;
any repair/source candidate remains local pending owner review.


## Regional environment discriminator and source ownership

Owner confirms **Midday works; regional environment fails for all temporal
choices with the same pending message**. Preserve regional lighting for repair
verification; do not hide the report by forcing Midday. Current log snapshot
contains1110temporal publication rejections beginning20:07:24UTC.

Two independent source audits find a concrete ownership defect: NativeView reset
clears the canonical sky scene, whose stars_texture defaults null. The merged
main-lighting staging path copies that scene into ready->sky and fills the stars
attachment only on that private copy. The serial path fills the original scene.
Later motion consumes the original capture.modern_sky.scene and its validation
requires stars_texture when STARS is enabled. Regional/night policy can enable
that bit while Midday does not. This predates the SSR candidate: scoped pipeline/
sky/motion files are identical between252/e05and476. An actual live layer-mask/
pointer join remains unobserved, so retain that limit rather than claim a sampled
CPU predicate value. The CPU-side missing-resource path is independently provable.

The minimal repair publishes the current GBuffer stars attachment into the
canonical scene before copying it into the merged staging scene. Preserve layer
policy, shaders, validation and regional lighting. Existing main-lighting tests
use HDRI-only sky; existing motion-sky tests manually provide stars, so both miss
the viewer handoff. Root owns pipeline.cpp. A separate test worktree owns a native
regression that executes the actual production staging block before merged
lighting and motion on the original stars-enabled scene, with serial/reactive
pixel checks. Integrate test first and record old-source red before repair green.
No code repair, new build, runtime setting change or retest has occurred yet.


## Exact-source native regression and local repair

Original-reference gate uses pre-removal1eb44bbd1bdc76d0100c75699bad1fb337e8cb45:
starsF.glsl199–211 publishes the current view attachment3(or0), and original
pipeline.cpp11443–11477 binds that same attachment for later sky lighting.
Temporal/Aurora are native-only; no original temporal contract is invented.
The native repair restores the same-current-view resource ownership invariant.

Test-only commit5e1c768067 was independently reviewed and integrated as6acd27a4f0.
Configure-time extraction compiles the actual production staging and serial binding
blocks, with source/generator dependencies. Each arm starts with a fresh null
canonical stars pointer; real stars, lighting and motion execute on Metal, with
private ready copy destroyed before motion consumes the original scene.

- Old source6acd27a4f0: native regression exits42,631assertions/2failures.
  Canonical stars is actually null and renderTemporalMotion returns exactly
  **Temporal motion inputs are incomplete or incompatible**, matching the owner log.
- Local repair47d55d9d7847c99d3469a15ba02963b20ff68611 changes only the binding owner
  and order: publish stars into capture.modern_sky.scene, then copy to ready->sky.
  No layer/shader/quality/validation/environment policy changes.
- Automatic regeneration and rebuilt regression exit0:2305assertions/1case.
  Dark/bright stars, opaque occlusion, reactive pixels, original depth/stencil and
  exact merged/serial output comparisons pass.
- Existing merged-lighting and directional/dynamic-sky motion tests exit0:
  6353assertions/10cases. All11cases run with Metal API+shader validation enabled,
  capture disabled. Test and canonical build commands/exit receipts are retained
  privately under issue-46-aurora-pending-20261202.

The reported viewer was normally quit before GPU tests/build; kernel exit is
verified. Both prior copied candidates are retained, and69794 is marked as failing
regional activation without discarding its earlier SSR qualification history.
Full app build and fullscreen regional Temporal/Aurora runtime checks are next.
This proves the native missing-resource path; the exact original live flag/pointer
join remains unobserved, and owner acceptance/source push remain pending.
