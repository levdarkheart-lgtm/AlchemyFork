# Issue46 — Club and Home HUD recordings and snapshots

## Evidence and scope

Owner supplies a40.031667-second recording and two snapshots from the Club using
shared regional lighting and75%MetalFX Spatial. Review40HUD samples extracted at1Hz,
plus representative/extrema images and all40top warning strips. These are displayed
rolling HUD metrics, not raw frame-time samples or a performance comparison.
The recorded HUD confirms2592×1626input→3456×2168output throughout inspected samples.
Source label mapping uses local69796/source47d55d9d7847c99d3469a15ba02963b20ff68611;
that app was observed live earlier, while the video itself does not show buildnumber.
No viewer capture, replay, build, teleport, environment or quality change is made
for this review. Media, OCR, sampled values and hashes stay private under
artifacts/metal/issue-46-club-hud-video-20261202. No camera/avatar counts recorded.

## Observed values

|Displayed metric|Video sampled range|20:36:37 snapshot|Later supplied photo|
|---|---:|---:|---:|
|FPS|15.95–18.16|15.86|16.54|
|Frame Interval ms|55.07–62.71|63.06|60.45|
|GPU ms, command-buffer based|46.98–48.85|46.43|46.22|
|Encoder GPU ms|38.70–40.17|38.20|37.76|
|Vertex GPU ms|11.78–12.92|11.74|11.62|
|Fragment GPU ms|28.46–29.63|28.47|28.26|
|Compute GPU ms|2.49–2.83|2.46|2.44|
|Blit GPU ms|1.31–2.05|1.14|1.16|

Fragment/pixel shading is the largest reported GPU stage. This identifies substantial
GPU work but does not establish a purely GPU-limited viewer or explain every delay.
Metal allocation rises21.26→21.75GB over the clip; app memory30.18→31.16GB.
These are separate memory accounting measures, not values to add or proof of a leak.
Only the existing Game Mode metadata warning appears in the sampled top strips;
absence of the attachment/CPU warning here does not establish a universal repair.

## Named work and source mapping

|Group|Video GPU ms|Video CPU encoding|Meaning and source|
|---|---:|---:|---|
|Opaque/optical-post command buffer|22.68–22.85|4.80–4.83ms|Broad batch, pipeline.cpp8838|
|Light-map/deferred-light chain command buffer|18.81–19.02|301.94–303.28µs|Broad batch, pipeline.cpp26667|
|Retained world scale command buffer|15.38–15.60 where label matches|about27µs|Color/depth retention resample, almetalretainedbackground.mm210; not MetalFX scaling itself|
|Merged main base/sky/point/projector encoder|12.41–12.48|about49–50µs|almetalworld.cpp27014; suffix…ector does not isolate projector lighting|
|Truncated…-haze encoder|3.57–3.62|1.69–1.74ms|Water vs atmospheric suffix ambiguous;21702/21820|
|Third ranked encoder|Varies; blur commonly about1.9|Label/unit dependent|Blur suffix ambiguous between legacy glow/SSAO; GBuffer appears instead in some samples|

The20:36snapshot shows optical/post23.36ms and merged lighting12.54ms;
the later photo shows22.95/12.49ms. Top-label averaging/retention details are not
specified by Apple, so do not equate their stable values to a current-frame oracle.
Ranked slots can change: frame024shows accumulation7.63ms instead of retained
scale. Exclude mismatched labels and mixed CPU units from grouped ranges.

Correction to the initial commentary:…-haze cannot be identified as water solely
from this truncated display. More importantly, source atmospheric branch21820
starts an encoder then continues the ordered batch loop at21907. Later alpha draws
can remain inside it. The label therefore does not isolate haze shader cost.

## Reuse the qualified Club data for the next drill-down

The existing corrected Club export from the earlier cross-scene run already has
nine post command/encoder IDs with positive target-owned execution. Read its
execution-summary.json and execution-intervals.jsonl under
issue-46-rerun/session-01/analysis-gpu-cross-scene/club_settled; no new recording.
Root re-extracts the matching per-encoder/channel union statistics privately.
These older trace values orient the next investigation; they are not current-clip
measurements, a candidate comparison or additive whole-frame budgets.

|Prior actual execution group|Channel union median per encoder ms|Count|
|---|---:|---:|
|Atmospheric-haze continuation|Fragment3.863500 /Vertex0.627542|9|
|Exposure meter/history combined label|Compute1.556375|9|
|Initial opaque-post|Fragment0.177791|9|
|Water-haze|Fragment0.081417|9|
|MetalFX Scale /Sharpen|Fragment0.567625 /0.200375|9each|
|Retained World color/depth scale|Fragment0.129167 /Vertex0.022750|9|

**Next specific investigation:** inspect forward/transparent draw and pipeline
contents within the atmospheric-haze continuation of opaque/optical-post. Start
from the existing nine command/encoder IDs, join same-trace encoders.xml CPU records,
and map actual contained pipelines/draws and sampling dependencies to the ordered
source loop. Reduced interval rows do not contain per-pipeline shader costs;
identify that actual evidence gap before requesting a new selected capture.
Keep merged main-lighting/SSR as a separate already-profiled cost family.
Do not choose a scaler rewrite from the15ms buffer figure, a projector-only change
from…ector, or a haze shader edit from the continuation label.

## Apple metric interpretation

[Apple metric definitions](https://developer.apple.com/documentation/xcode/understanding-metal-performance-hud-metrics)
define FPS, frame interval and GPU time as120-frame averages. CPU encoding/count
metrics refer to the last frame; encoder CPU spans allocation through endEncoding.
They are elapsed encoding intervals, not a complete OS thread-CPU profile.
Do not subtract GPU from frame interval to infer CPU time, or add nested CPU spans.

[Apple tracking guidance](https://developer.apple.com/documentation/xcode/monitoring-your-metal-apps-graphics-performance)
distinguishes stage counter timestamps from command-buffer envelopes, which can
include idle gaps. Stages/buffers may overlap; times are not an additive pie chart.
Encoder tracking adds HUD processing overhead. Top labels omit unlabeled objects;
the exact multi-buffer aggregation and top-label window are not specified.
Thus this recording gives concrete GPU groups to inspect and leaves CPU/scheduling/
presentation attribution open. No FPS gain, architectural rewrite or new defect
is inferred from these HUD figures alone.


## Home shared-regional comparison added by the owner

Owner also supplies a Home photo and25.906667-second screen recording, same75%
Spatial input2592×1626/output3456×2168. Review26HUDsamples at1Hz plus the full
opening frame and independent first/middle/last visual checks. Media/provenance/
OCR stay private under issue-46-home-hud-video-20261202; no live viewer changes,
new captures or additional profile process. This is observational scene evidence,
not an identical-view comparison, candidate speedup or raw frame distribution.

|Displayed metric|Home photo|Home video sampled range|Club video sampled range|
|---|---:|---:|---:|
|FPS|17.16|14.25–19.92|15.95–18.16|
|Frame Interval ms|58.26|50.21–70.20|55.07–62.71|
|GPU ms, buffer-based|78.02|78.48–95.70|46.98–48.85|
|Encoder GPU ms|54.92|55.40–63.21|38.70–40.17|
|Vertex GPU ms|10.30|6.70–14.64|11.78–12.92|
|Fragment GPU ms|45.34|47.47–49.11|28.46–29.63|
|Merged main encoder GPU ms|13.30|14.62–15.03|12.41–12.48|

The full opening frame precedes the first1Hz sample:13.79FPS/72.52msinterval/
76.47msGPU. Preserve it; it is not included in the26sample range above.
Home's larger fragment-stage figure persists throughout the sampled recording,
while main merged lighting is only about2–3ms higher. The extra total fragment
work is therefore not explained by assigning every millisecond to that named
encoder. No single crowd/geometry-only explanation or purely CPU/GPU bottleneck
claim is justified. Home GPU time also exceeds its displayed frame interval;
this reinforces why GPU subtraction cannot establish CPU time.

Home opaque/optical-post shows26.14→26.91msGPU and4.12→4.04msCPU in the inspected
first/middle/last crops. Haze-start continuation stays about3.28–3.29ms there,
below its Club figure, so do not explain all the Home increase with haze alone.
The Home top-buffer list changes to show:

- **…dome cube bake44.64msGPU/201.18µsCPU** in the middle crop.
  Source's unique name is Alchemy ray dome cube bake, almetalworld.cpp28175–28176.
- **…e transaction29.78msGPU/8.05msCPU** in the last crop.
  Source label is Alchemy native hero-probe face transaction, pipeline.cpp4005.
- Presentation UI frame and retained scaling also appear at other updates.

These supply a separate sky/reflection-update work-family lead. Their GPU values
are still buffer envelopes, not proof either consumes that much isolated GPU
execution or causes all extra Home fragment time. Inspect existing Home positive
execution/timestamps and actual contained draw/pipeline work before selecting a
change. Top labels are incomplete and their averaging/window remains unspecified.

**Similar-attachment warning is visibly present in the full opening Home frame.**
The Club clip's sampled absence is not a global fix, and focus-associated recurrence
remains an observation rather than an established explanation. Task2 stays open.
Keep verified748mode activation separate: this clip remains actively Spatial and
does not retest or refute that repaired missing-resource defect.

Updated next scope: use existing Club data for forward/transparent continuation
and existing Home data for sky/reflection-update attribution, preserving the
already-isolated main-lighting/SSR family. Compare candidate correctness and
cost across affected environments/scenes when warranted; no broad rerun or
single-scene architectural rewrite is selected from these recordings.


## Later owner working-session photos

Three further Home photos show20.43/20.70/20.95FPS,48.96/48.30/47.74msFrameInterval,
90.74–94.17msbuffer-basedGPU and47.27–48.06msFragment. CPU encoding figures are
20.25–21.16msfor20commandbuffers and12.06–12.46msfor46–47renderencoders; those
nested/elapsed figures do not sum to total threadCPU. The HUD shows0compiledshaders/
0.00ms in allthree,1866PSOs/3319cachedshaders. No shader-compilation activity is
shown in these samples. Mainmergedlabel reads23.83–24.04msGPU, hero-face transaction
41.86–42.86msbuffer span. Sourcebuild/precisecapturetime is not shown in the photos,
so do not assign an A/Bspeedup/regression or exact recurringworkfrequency. Retain
these as additional evidence for pixel-shading/lighting and probe-update work;
continue actual source/native qualification rather than another HUD summary stop.


## Owner Club recording at22:27 and screenshot at22:31

The owner reports Home feels “much much better FPS” and supplies a
30.733333-second Club clip, then a later Club HUD screenshot. Preserve this as
positive practical Home feedback on the combined candidate; no per-change speedup
percentage or uniform scene benefit follows. Build69804 includes the earlier SSR
origin hoist/stars repair,749sky initialization and328material SSR sharing. Neither
new optimization's individual share of the Home improvement is isolated.

The current owner-started process78604 begins22:19:01 using the retained69804 app,
source462171f1ab3b286e62bce084de4be1515285335c and exact executable19151af6…1968a40.
Its launch receipt, process start and recording time correlate this review with
that candidate; the cropped video does not itself print the build number. The
normal profile is active, capture/validation and family-encoder split are off,
main merge is on. The owner viewer is left untouched and running. No new viewer
recording, build, teleport, graphics/environment override or camera/population
recording is performed. Active shared regional context follows the owner's run;
this review makes no independently verified environment/fullscreen gate claim.

Extract31 real source frames from0.000 to30.550seconds with source PTS, about1Hz.
Inspect first/middle/last HUD, all31upper numeric crops and top warning strips.
Vision OCR supplies candidate values; manually read all31frame intervals and CPU
render/blit intervals where graph crossings or separators corrupt OCR. Retain raw
OCR and unreviewed output alongside explicit manual corrections. Private source
video SHA256 is6ca2a48c0bed8c3fde72f1b3535fc24fd003c895cd01ae6c71eed745aaf0ac0e;
media, source times, OCR, crops and typed snapshot stay under ignored
artifacts/metal/issue-46-owner-club-review-20261202-2227. None are uploaded.

| Displayed metric | Earlier Club clip | New31-sample clip | Later22:31 screenshot |
| --- | ---: | ---: | ---: |
| FPS | 15.95–18.16 | 17.50–17.94 (median17.74) | 16.17 |
| Frame interval ms | 55.07–62.71 | 55.73–57.15 | 61.84 |
| Buffer-based GPU ms | 46.98–48.85 | 43.15–45.32 | 45.10 |
| Encoder GPU ms | 38.70–40.17 | 35.70–36.81 | 37.39 |
| Vertex GPU ms | 11.78–12.92 | 11.19–11.66 | 13.07 |
| Fragment GPU ms | 28.46–29.63 | 26.22–27.16 | 26.44 |
| Compute GPU ms | 2.49–2.83 | 2.43–2.52 | 2.44 |
| Blit GPU ms | 1.31–2.05 | 1.09–1.33 | .92 |
| Command-buffer CPU encoding ms | Not selected in old clip | 31.00–31.51 | 34.54 |
| Render-encoder CPU elapsed ms | Not selected in old clip | 15.18–15.60 | 18.05 |
| Main merged lighting encoder GPU ms | 12.41–12.48 | 15.10–15.34 | 14.16 |

All inspected new HUD samples retain75%Spatial2592×1626→3456×2168 and Thermal
Nominal. Counts vary21–22command buffers and47–48render encoders; no calls/second
claim. Shader counter/time stays32/1.81s across all31samples and the later shot,
with a flat0.00mscompile graph: no new compilation increment is shown. Do not treat
1.81s as per-frame steady-state cost. Only the existing Game Mode metadata warning
is visible in the31top strips; no sampled similar-attachment/encoding warning is
seen, which does not establish a universal repair or exclude a brief unsampled one.

### Top labeled command buffers and contained work

The owner specifically asks whether these are being inspected. Yes: keep names,
CPU encoding, GPU envelopes, ranked-slot changes and contained encoders distinct.

| Repeated command-buffer label | New clip CPU encoding | New clip GPU span | Later screenshot GPU span |
| --- | ---: | ---: | ---: |
| Opaque/optical post | 3.86–3.87ms | 31.83–32.47ms | 29.50ms |
| Deferred-light chain | about.31ms | 23.62–24.07ms | 21.86ms |
| Retained world scale | about.026ms | 17.85–18.19ms in30matching samples | 17.17ms |

Sample23's third buffer instead shows history publication20.57ms; exclude it from
the world-scale range. The third encoder also switches among blur, light-map and
GBuffer labels. Main merged base/sky/point/projector is15.10–15.34msGPU; the truncated
haze encoder is2.84–2.85ms. Preserve the existing source/dependency mapping above:
projector suffix does not isolate projector cost, haze can contain later material
draws, retained scale is not the MetalFX scaler, and CB envelopes are not isolated
shader execution. Never add nested/overlapping spans into a frame budget.

The later snapshot confirms substantial CPU encoding alongside fragment work.
The top-by-GPU buffers are not a complete list of CPU-cost owners. Next inspect
retained same-trace CPU/encoder intervals and their source owners, distinguishing
actual CPU work, waits and gaps before choosing a change or requesting one narrowly
needed recording. Do not select a fix from counts or derive CPU time asGPU−interval.

The22:31:27screenshot overlaps local Vision OCR processing (22:30:59–22:31:29,
retained file timestamps). Its CPU/GPU effect is unmeasured, but this is a concrete
possible host-load confounder; do not treat that FPS dip as a clean candidate
regression. The22:27clip predates extraction/OCR. No replacement measurement is
requested merely to remove this supplied-snapshot limitation.

GPU/fragment readings are directionally lower than the earlier Club clip, but FPS
ranges overlap and the later screenshot is16.17FPS. The main merged encoder and
some buffer spans are higher, so retain those adverse observations. These dynamic
unpaired clips do not quantify a causal combined-candidate gain or prove a purely
CPU/GPU bottleneck. Owner Home feel is positive; Club still needs specific drill-down.
No broad baseline or source publication approval is implied by this feedback.


### Retained same-trace CPU drill-down completed

Reuse existing exports only, pinning source88446285da2bf7a3ec0dcb87d7b020c40aaf06b4,
PID9860/mainTID712019 and the common4.482775708–9.993229958s window (5.51045425s).
Join exact command/encoder IDs, scheduler intervals and resolved TimeProfiler
sample timestamps on that one timeline. Do not join the separate cross-scene
PID50813GPU-only run or the new69804HUD to these historical CPU durations.

| Retained encoder owner | Records | Median open elapsed ms | Scheduler Running overlap across window |
| --- | ---: | ---: | ---: |
| Direct spotlight shadows | 378 | 4.606 | 1432.521ms |
| Main GBuffer | 59 | 6.607 | 395.192ms |
| UI | 60 | 3.245 | 195.112ms |
| Main atmospheric-haze/alpha continuation | 60 | 2.860 | 172.757ms |
| Initial opaque post | 60 | .797 | 47.442ms |

Each open union has exact scheduler coverage in the retained exports. These
intervals contain recorded on-CPU work, not just waits; the table is not pure
Metal-driver self time, a per-frame sum or a current69804cost estimate. Spot-shadow
Running samples have392ms app-binary leaf/307ms driver leaf/147ms instrumentation
leaf/551ms shared-runtime leaf/31ms unknown. Instrumentation occurs somewhere in
879of1428shadow stacks; those inclusive stack counts overlap the leaf categories.
Leaf figures are1ms sample-weight estimates, not exact function durations. They
cannot quantify removable capture overhead. MainGBuffer and UI also contain
application, driver, runtime and capture/tool frames. Keep unknowns explicit.

The optical/post owner is concretely mapped to initial opaque plus the main
atmospheric-haze continuation, which continues later alpha draws. Historical
medians.797/2.860ms are not an exact sum explaining the current3.87ms HUD CPU
value. GPU-ranked top buffers are not a complete list of CPU-cost owners, consistent
with [Apple's definitions](https://developer.apple.com/documentation/xcode/understanding-metal-performance-hud-metrics).

The next specific source-reading lead is
ALMetalWorldGBufferRenderer::renderSpotShadow (world.cpp10004encoder begin,
10077onward direct/bulk draw emission) into ALMetalRenderEncoder::setVertexBuffer
(pipeline.mm1271) and drawIndexed/resource-use ownership. Current pipeline,
resource-plan and UI files match the retained source; world differs only in the
8-line sky-allocation change outside these owners. This locates current source
boundaries without transferring historical timings to normal69804.

Source inspection confirms the per-slot same-buffer cache already returns before
graphUse at pipeline.mm1281–1290. Do not propose adding that cache again, removing
required lifetime/usage registration or reviving Task1's failed subscription
candidate. Determine real handle/offset/state changes and direct versus bulk draws
before a distinct remedy. No new source fix, capture, export, baseline or old
candidate reactivation is selected from this read-only audit. The unresolved gap
is normal current-source CPU cost versus the capture-instrumented historical path.

Private reproducible reduction, input SHA256s, exact owner intervals, resolved
sample classes and scope-correction note are retained under
artifacts/metal/issue-46-club-encoding-audit-20261202/source-audit. The root inspected
the actual cache source and independent review checked the owner-video metrics;
no private raw trace is published. Findings remain separate from production edits.


### Owner Club screenshots23:37–23:39, selected69812

Owner supplies two actual screenshots while the separately retained69812/source
4a4bbe7161 build is running normally in Club. Resolution stays2592×1626→3456×2168,
75%Spatial. Private copied originals, hashes and typed readings are retained in
artifacts/metal/issue-46-owner-club-review-20261202-2337.

| HUD snapshot |23:37:44|23:39:02|
| --- | ---: | ---: |
| FPS |20.40|19.19|
| Frame interval ms |49.03|52.12|
| GPU ms |47.32|46.13|
| Command buffers / CPU ms |20 /26.28|21 /28.07|
| Render encoders / CPU ms |46 /12.76|46 /13.81|
| Fragment GPU ms |27.77|27.44|
| Optical/post buffer GPU ms |23.20|23.37|
| Light-chain buffer GPU ms |16.71|17.04|
| World-scale buffer GPU ms |15.43|15.43|
| Main merged encoder GPU ms |10.65|10.91|
| Atmospheric continuation encoder GPU ms |3.92|3.63|
| Light-map encoder GPU ms |1.93|1.90|

CPU encoding and FPS are directionally better than the earlier22:27clip's
31.00–31.51ms/17.50–17.94FPS; fragment work stays substantial around27ms. These
unpaired dynamic observations do not isolate752 or establish a causal FPS gain.
Both shots show2compiledshaders/8.05ms and a flat current compilation graph;
that cumulative total is not an8.05ms recurring frame charge. Top command buffers
are GPU-ranked spans, not independent additive budgets or a complete CPU ranking.
A separate5second CPU-only TimeProfiler recording now locates actual current
active CPU stacks; it does not subtract GPU time from frame interval.

### Live Home HUD inspection — 2026-12-03

At the owner's request, inspect their already-running69825/sourceae0276 viewer
without changing camera, location, environment or graphics. Exact retained
executable SHA256 is8d00496235442caee974b52ecd20e79685389047295e9d234118c2d386e9668f;
PID98096 and the physical file match. Runtime log confirms OpenHTJ2K0.27.0 pixel
decoding. Native Window menu says Exit Full Screen. Fresh live receipt reports
active75%Spatial2592×1626→3456×2168 and main-lighting enabled. Active environment
is not independently established in this inspection; it is not a controlled
Midday comparison. Preserve the owner's existing state.

The first observations show Game Mode off; after foreground activation through
the native menu and menu dismissal, two later observations show Game Mode on:

| HUD metric | Foreground observation1 | Foreground observation2 |
| --- | ---: | ---: |
| FPS |20.76|20.85|
| Frame interval ms |48.16|47.95|
| GPU ms |92.32|91.81|
| Encoder GPU ms |54.45|53.19|
| Vertex GPU ms |6.82|6.91|
| Fragment GPU ms |47.20|46.00|
| Compute GPU ms |2.47|2.37|
| Blit GPU ms |1.32|1.30|
| Optical/post command buffer GPU ms |44.09|44.20|
| Optical/post command buffer CPU ms |1.46|1.46|
| Truncated ...ector encoder GPU ms |26.37|26.39|
| Truncated ...ector encoder CPU µs |4.23|4.33|

The similar-attachments warning disappears in one observation, then appears
again while Game Mode remains on. Therefore this occurrence cannot be assigned
solely to background throttling. Composited appears in every acquired view;
Direct and the reported Direct→Composited transition are not witnessed. Menu
interaction and screenshot observation are potential presentation confounders,
so these views do not establish why macOS selected composition.

Fragment work remains the prominent stage-level lead. The dominant encoder's
truncated suffix is consistent with the selected source's main
base/sky/point/projector label, but other projector-labelled encoders exist.
A full-label current report is needed before treating that suffix as independent
capture-level identity. The older Home capture identifies the merged label
at /commands/cb19/re3 with70draws:1base,1sky,14point and54projector. That is
historical captured identity/composition, not current per-family cost. Neither
this single combined encoder nor
the broad optical/post command-buffer span identifies an individual light,
shader operation or removable pass boundary. Top command buffers are GPU-ranked;
their spans and stage timings are not independent additive budgets. GPU time
above frame interval is not a CPU duration or a reason to invert/subtract them.
See [Apple's metric definitions](https://developer.apple.com/documentation/xcode/understanding-metal-performance-hud-metrics).

These are manually read live HUD observations, not a persisted screen recording,
GPU trace, benchmark or before/after result. No CPU-total encoding metric or
current shader-compilation graph is enabled in the observed HUD. No source fix,
settings change, profiler launch or new capture follows from these numbers.
Reuse the existing main-lighting execution/dependency evidence for the next
specific shader/pass question. Leave the owner's viewer running for their use.

The separately requested [current log audit](issue-46-live-home-log-20261203.md)
confirms merged-lighting acceptance without failures and identifies resource-cache
turnover as a distinct CPU/resource lead. Expected simulator long-poll timeouts
are distinguished from unsuccessful material/texture fetches.
