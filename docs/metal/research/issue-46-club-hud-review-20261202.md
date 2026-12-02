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
