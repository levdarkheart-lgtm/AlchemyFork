# Issue 46 — Current Club CPU drill-down

The selected local buffer-owner candidate, **69812 / source
4a4bbe7161a53f4a796777c6d11cd4b5c6868594**, now has a completed CPU-only
Time Profiler recording. This answers where the current main thread is active;
it does not measure blocked time, isolate an FPS gain or replace GPU profiling.
The retained [HUD review](issue-46-club-hud-review-20261202.md) remains the
separate source of displayed CPU/GPU/frame-interval observations.

## Recording validity

- Exact executable SHA256:
  `5b5e9aea267dfacbef814d38af2d2bed99e909218fb929c950f95c7c0f409963`.
- Executable and exported frame UUID:
  `EAB4F77B-2C5D-380B-8E9B-543B0953AA36`; PID98323/main TID1939160.
  Kernel executable path, start and hash match before and after recording.
- Installed xctrace27.2 (27B52), Time Profiler, requested5seconds. Recorder,
  TOC export and time-profile export all exit0. No Metal capture is requested.
- Applied waiting/context-switch/kernel/high-frequency options are all off;
  exported raw sample interval is1000microseconds and all-thread-states isNO.
- TOC interval is5.972457seconds. Positive target samples span
  **.300739375–5.971740375seconds, or5.671001seconds**. Maximum consecutive
  main-sample gap is11.000708ms. Recorder setup/finalization takes66.324seconds;
  that lifecycle duration is not sample coverage.
- There are8075target observations:5614main and2461workers, all labelled
  Running and each assigned1ms statistical weight. Global XML id/ref resolution
  covers process, thread, frame, binary and source references.
- The normal saved-profile viewer uses OpenHTJ2K0.27.0, native fullscreen and
  the owner's regional Club context at75%Spatial2592×1626→3456×2168. HUD and
  encoder timing stay on. This is a focused current-source diagnostic, not a
  Midday performance comparison or a new general scene baseline.
- Required data is saved before normal UI Quit. Kernel absence and the
 23:46:57Z Goodbye are verified before export/analysis. Two missing backed-up
  PSO archives are restored; existing archives are not overwritten.

Raw trace, exports, launch receipts, reproducible independent reducer, hashes
and source/callsite joins remain private under
`artifacts/metal/issue-46-normal-club-cpu-20261202`. No raw capture is published.

## Main-thread findings

These are **inclusive stack observations**. They overlap and cannot be added
as a frame-time budget or read as exact function durations.

| Current stack context | Observations among5614main |
| --- | ---: |
| generateSunShadow |3059|
| stateSort |1072|
| captureMetalShadowScene |1013|
| renderSpotShadow |977|
| sortShadow |964|
| postSort |709|
| Resource-planning namespace |615|
| Ordinary probe update |500|
| Source working-set namespace |428|
| Main G-buffer renderer |320|
| observeMetalSourceDependencies |306|
| Opaque post-deferred renderer |293|

Shadow preparation, sorting, publication and native drawing are concrete
current CPU work. The method named renderSpotShadow is also called under
sun-shadow generation; its name must not turn these observations into a claim
about local spotlights alone. Probe/cube work is included in ordinary rendering.

A separate nearest-named-viewer-owner classification gives343observations to
Command::useLocked,249to drawIndexed,221to Signal::prune,211to setVertexBuffer,
172to setFragmentTexture,170to working-set retain and156to buffer creation.
Those bins include library/driver callees below the owner; they are not self time.

Source inspection prevents several tempting but incorrect changes:

- Buffer slot and offset caches already exist.209of211nearest vertex-binding
  observations map to the native offset update. Rejected PPD753 remains rejected.
- Resource uses are keyed by allocation and generation. try_emplace already
  constructs the shared owner only for a new key, and the index-read cache already
  avoids qualified repeated lookups.197leaf observations in map emplace are
  evidence of work, not an allocation/miss count. Do not remove use registration.
- Publication has same-owner deduplication and revision guards. Signal::prune
  still occurs, but the earlier failed subscription candidate stays reverted.
- Working-set ownership, budget, serial and reentrancy rules remain necessary.
-166inclusive buffer-creation observations split into105native vertex-buffer
  allocation and61material-publication calls. The material cache already exists;
  allocation samples alone do not prove a missing cache.

A command-local map allocator is an unselected research lead. Its map and arena
would need to transfer together at retirement, release native owners after the
registry unlock, and preserve allocation-exception transactions. A simple PMR
substitution into the existing map swap is unsafe. This is broader than the
next selected source experiment.

## PPD755 — A small, directly sampled next candidate

Exactly **99raw main-thread leaf observations** are IOGPUMetalResource.device.
Global stack joins attribute all of them to the two fragment texture binding
checks:

| Calling context | Normal texture | Linear view |
| --- | ---: | ---: |
| renderSpotShadow |40|0|
| G-buffer renderInternal |32|9|
| Forward continuation |11|2|
| HUD/UI |0|5|

All40shadow observations have generateSunShadow ancestry. Fourteen of the99are
within cube snapshots (85ordinary/14cube); the original supplemental9count
omitted5cube-sun observations and is corrected here. This is1.76%of sampled main observations, not a prediction
of1.76%CPU or FPS savings.

Static disassembly of the **exact retained executable** proves each sampled
caller return PC immediately follows the application's explicit
`objc_msgSend$device`. These are not inferred internal driver setter queries.
The two source comparisons are almetalpipeline.mm1406/1440 before the candidate.

ALMetalTexture already retains its immutable native creation device. Ordinary
allocation and IOSurface import set it; retained aliases copy it; shader,
swizzled and linear views derive from that same base backing. Upload, copy,
mipmap generation and readback already rely on that cached owner.

The narrow candidate adds a nativeDevice accessor and substitutes it in **only
those two sampled fragment comparisons**. Keep selected view handles, lazy-view
failure, null clears, same-handle cache, generation/foreign-registry checks,
resource registration and pending-draw flushes. Raw drawable/pass admission,
vertex textures and compute checks stay outside this experiment.

Register755precedes source edits. Accessor supportc7e3daad70is local; an independent
native fixture is being prepared before freezing the original-comparison control
and changing the two production expressions. Qualification must cover actual
sampling, sRGB/linear/swizzle, IOSurface, retained backing/facade lifetime and
foreign-registry rejection. A bounded actual binding/draw CPU comparison must
retain cached-handle control and normal/linear switching, all observations and
commit/wait adverse results. Actual savings and owner acceptance remain unknown.

## Workers, observer cost and limits

Five generic dispatch threads account for2198worker observations;933worker
observations have empty user stacks and remain unresolved. Main stacks have no
empty rows, but448main/33worker rows contain unsymbolicated address frames;
these are the leaf in178/27rows. Preserve those unknowns. Worker resource planning appears in135observations, texture decode
in55, audio in81, mesh repository42and HTTP36. Asset work is still present;
elapsed time in Club does not establish a fully idle asset pipeline.

No CaptureMTL/GTTrace/GPUToolsCapture frame is observed. That is a statement
about sampled stacks, not an image-load census or zero-overhead proof. HUD occurs
in46observations, two on main; its total isolated overhead is unknown.128main
observations have wait-like raw leaf names, but active-only sampling cannot
measure blocked-wall duration. Statistical weight is not exact CPU duration.

The previous detailed traces have different source, instrumentation, intervals
and waiting options. Do not compare their raw counts directly to this recording.
No CPU=frame-interval−GPU subtraction, nested-time sum, causal scene FPS claim,
source publication or general scene rerun follows from this diagnostic.

## Owner's separate viewer experiment

At the owner's request the unchanged69812/source4a4bviewer is restarted normally
in Club and fullscreen, with live RenderMetalMainLightingRenderPass=true. This
setting was alreadytrue for the preceding69812recording and23:37/23:39screenshots;
those are not an offcontrol. The owner then closes it; kernel absence and23:54:36ZGoodbye are verified.
The final activation census is3720requested/prepared/encoded,0declined/failures.
That proves accepted-path activation, not GPU completion or an FPS gain.
Prepared755source is separate and is not the running executable. No concurrent
GPU test or new recording is part of that owner request.


## PPD755 qualification completed — 2026-12-03

The source-pinned controlceb1e3and candidatebbe28d5have identical native fixture,
resource implementation and b918shader library. Both pass318native assertions;
selected integration passes12497assertions/12cases. FixedA1/B1/B2/A2 actual2048bind+
draw samples preserve exact pixels and all48rows/run. Normal switching CPU medians
are.310667/.264105/.262730/.280438ms; linear.339021/.284979/.284542/.308146ms.
Mean-of-run-medians reductions10.87%/12.00%retain9.73%/9.11%control drift; relative
to fasterA2control,6.07%/7.59%lower. Cached control has no attributable benefit.
One linear candidate observation overlaps the lowcontroltail; all normal candidate
observations are below controls. Commit CPU/wall medians worsen13.5–28.5%, waits
vary; no whole-pass/GPU/FPS benefit is established. Independent review accepts
this boundedCPU selection without more repetitions.

Canonical69815/bbe28d5passes build,346ARM64 and strict signature checks. A separate
review app is retained. Normal saved-profile Home15137login/OpenHTJ2K/fullscreen/
render and cleanQuit/absence/0ERROR-FATAL are observed. Midday is explicitly
requested, but menu identity queries returnnull; no matchedenvironment comparison
is accepted. [Full receipts and limits](../work/active/issue-46-shadow-cpu.md#selected755app69815)
include unpaired changing HUD values and the still-visible attachment warning.
Source remains local pending owner review and explicit push approval.
