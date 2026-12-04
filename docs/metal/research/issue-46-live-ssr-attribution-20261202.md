# Issue 46 — Fresh live profile identifies SSR work

## Result

The owner's requested Xcode retry succeeds. A fresh Xcode27.2 session replays the
original selected main-base trace, starts a **new Medium/Overlapping session**,
and completes at **18.09ms**. The live shader editor supplies actual call-stack
weights and source-line activity pies, without the saved-view missing-line banner.
No renderer, deployment-target, OS or Xcode change was needed for this retry.

The capture is the earlier loading/tool-validation frame626. Its workload is
exactly1command buffer,1render encoder and1draw at2592×1626RGBA16Float. It is not
the later owner-cue settled frame, a live FPS result, or ordinary merged-frame
timing. The existing main-pass candidate and original captures remain intact.

## Observed live attribution

The actual pipeline is `Alchemy HDR world base-light geometry pipeline`, API30,
fragment `almetal_world_base_light_geometry_fragment`. The same source-recording
library41f54d5b and shader source17bbed93 are retained from [Task5](../work/active/issue-46-task-5-main-base-cost.md).

| Live Call Stack item | Xcode displayed inclusive cost |
| --- | ---: |
| Fragment root | 18.08ms |
| almetal_world_base_light_geometry | 99.62% |
| almetal_sample_ssr | 91.07% |
| almetal_sample_ssr_pattern | 90.97% |
| almetal_ssr_trace | 87.71% |
| almetal_ssr_linear_depth | 58.30% |
| almetal_sample_base_probes | 3.52% |

These are nested/inclusive shader-profile costs. Do not add them, treat them as
independent frame-budget fractions, or multiply them into predicted live savings.
The draw's Shaders table separately reports99.93%fragment cost and214allocated/
high registers. The earlier saved profile's missing register values remain a
different observation; no spill diagnosis is established.

| Runtime Shader Instruction Costs | Displayed value |
| --- | ---: |
| Wait / Wait Memory | 59.325% |
| Memory | 18.768% |
| Sample (within Memory) | 18.688% |
| Load / Store | 0.077% / 0.004% |
| ALU | 15.500% |
| Float / Other / Complex | 10.741% / 1.685% / 1.403% |
| Integer / Boolean / Input Interpolation | 0.909% / 0.759% / 0.003% |
| Control Flow | 6.406% |
| Direct Branch (within Control Flow) | 2.917% |

Source gutter observations in embedded `almetal_builtin.metal`:

- Function6991 `almetal_ssr_linear_depth`:58.30%; line6997, the input to inverse
  projection,56.44%, predominantly the wait category. This is **not proof that
  matrix arithmetic costs56%**: a consumer can expose the preceding depth read's
  latency, and optimized source attribution is approximate.
- Coarse march line7097, `scene_depth.sample`:9.87%; line7099, linear-depth
  consumer call:31.35%. These are further nested observations, not additive to
  the call-stack totals.
- The trace is an iterative history-depth march with an intersection/refinement
  policy. Preserve sample ordering, accepted-hit behavior, receiver rejection,
  coordinate conventions and quality when examining any implementation change.

The evidence makes **SSR history-depth tracing the next source investigation**
within this draw. Probe work is present but is not the dominant cost in this
particular profile. It does not establish that SSR dominates every scene or the
whole frame. Confirm the named hotspot in a scene-ready selected capture rather
than restart broad three-scene measurement.

## Exact successful retry procedure

1. Open original `selected-main-base-01/frame-capture/display-interval.gputrace`
   in fresh XcodePID75286. Profile after replay is unchecked; replay succeeds.
2. Profile GPU trace: Start new session1, Load saved data0, Medium/Overlapping.
   Collection completes, Performance18.09ms. No saved-session import is used.
3. Expand base-light encoder, select draw30 and double-click its fragment.
   Allow finishing/post-processing, then reopen the fragment if source weights
   have not populated immediately.
4. In the shader navigator select **Call Stack** instead of Source Files. Select
   `almetal_ssr_trace` and `almetal_ssr_linear_depth`; live weights/pies and the
   exact source lines above are visible. Performance→Shaders and its Shader
   sidebar expose register and instruction-cost tables.
5. Export to `main-base-profiled-live-retry.gputrace` with Embed performance data
   checked. Export completes3,878,088,475bytes, verified after the sheet dismisses; keep the live session open
   for inspection and avoid replay-plus-load-saved-data while that route is
   unresolved. Raw captures/source screenshots remain private.

## Separate saved-data crash — PPD744

The previous replay succeeds with Profile after replay off, then **Load saved
data1 / Start new session0** crashes XcodePID74805. IPS capture time
2026-12-02T17:59:54.7815Z records EXC_BREAKPOINT/SIGTRAP; libmalloc reports an
invalid/empty free, likely double-free. Faulting queue is
`gputools.MTLShaderProfiler.parallelQueue`, through
`GTAGX2ShaderProfiler evaluateStreamingSamples`,
`GTAGX2StreamDataShaderProfilerProcessor` USC sample preprocessing and analysis
container destruction. This is an Xcode process failure, separate from the
full-frame85%streaming wait PPD740 and viewer HUD crashes PPD738/741.

No exact public Apple match, acknowledged Feedback ID or advertised fix was
found in the bounded current release-note/forum search. Apple explicitly
[supports exported performance-data viewing without replay](https://developer.apple.com/documentation/xcode/optimizing-gpu-performance),
so the offline route is legitimate even though this saved view lacks line data.
The fresh live retry is a locally successful handling route, not a published
Apple fix or proof that the saved-data crash cannot recur.

Private evidence root: `artifacts/metal/issue-46-main-base-shader-20261202/selected-main-base-01/`.
The live retry receipt, original saved GUI counters, sanitized Xcode crash and
public-source search are retained separately. No Feedback or raw trace upload.

## First bounded candidate rejected — same-input Shader Editor test

Following Apple's [Shader Editor reload workflow](https://developer.apple.com/documentation/xcode/inspecting-shaders),
root tests a local ordering-only candidate against the captured inputs, without
another viewer login/recording. Original1eb44bbd1b SSR sample/unprojection and
shared gloss/legacy semantics are traced before editing. The local one-file
candidate65276d610c delays independent albedo/emissive/sun/ambient/probe work
until after SSR, preserving the original probe→SSR mix→hero composition, all
ray/sample counts, math, samplers/LOD, input/binding and quality contracts.
Optimized Metal26.0/source-recording compile+metallib pass0; independent review
finds no blockers. Four fragment entries share this helper.

The hypothesis is fewer values held across the ray march. It is not a confirmed
register bottleneck: Apple says low occupancy alone is insufficient, and
[the M1Pro/Max register guidance](https://developer.apple.com/videos/play/tech-talks/10580/?time=1150)
notes allocation in blocks. An actual generated-register/timing change is needed.

| Same captured workload, Medium/Overlapping | Replay ms | Allocated / high registers |
| --- | ---: | ---: |
| A1 original, whitespace-only Reload control | 18.81 | 214 / 214 |
| B reviewed SSR-before-lighting reorder | 18.84 | 230 / 230 |
| A2 original restored with four Undo operations, Reload | 19.30 | 214 / 214 |

**Reject this reorder.** It increases register allocation by16 rather than
reducing it; its scoped time lies inside the controls, whose drift is2.605%.
No timing, occupancy, CPU or FPS benefit is demonstrated. Do not select the
candidate by comparing onlyB to the slowerA2. No live viewer/default/shipping
shader changes; runtime source remainsaca00c8602. The rejected source stays
local in its research branch; the owner main-pass candidate remains intact.

Xcode's Spilled Bytes cells show no numeric value; this is not reported as zero.
No matched occupancy/wait-category reduction or pixel-parity result is claimed.
An attachment OpenEXR export attempt is cancelled because Save/New Folder stay
disabled, even at an owned0700 destination; no exported image is invented.
The performance rejection makes further parity tests of this reorder unnecessary.
All three Reload operations complete without the saved-import crash. Root
retains private exact UI/code/receipt evidence and restores the original control
before releasing GPU ownership to the ready-gate native fixtures. Xcode75286
then quits through the UI; kernel absence is verified. Temporary replay-only
shader edits are discarded at Quit; the original captures, embedded export,
local candidate source and comparison receipt remain intact.

Next examine the actual history-depth access and the now-qualified scene-ready
capture workflow. Do not lower accepted SSR quality or restart broad profiling.
