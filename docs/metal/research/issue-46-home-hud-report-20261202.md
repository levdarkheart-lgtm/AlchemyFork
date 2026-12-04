# Issue46 — Home-only HUD-guided restart, 2026-12-02

Owner explicitly restarts at Home only, normal saved profile, native fullscreen
and actively applied Midday. Exact camera/spot/avatar counts are not gates.
Midday provides repeatability; regional and other environments remain supported.
One HUD-report retry and separate old/new crash-log review are authorized.

## Qualified baseline and launch

Preserved69791 embeds source2521868948c34ceeabc6aee32a29540ba9f5ecf0; complete
indra tree d87cd79c3fd57c951e01a85609e3a82e40ba0e39 is byte-identical to latest main
e05edc92b665ff324b98b33909491c35ae307173. Reverted CPUcandidate/diagnostic are absent.
Executable aa7ad6c053469f7e7a1465090f9a05176eb32e539794d8fe81ff5615396786e7,
UUID8FCFF4A0-5A05-3A4E-80E1-6D7A8A763CF0; metallib175d552758a470db07a7a68e8d4bbdb435de428b16e91f4033cda0558d2a29f9.
Doctor and346ARM64 verify_app checks exit0; deep/strict signature and decoder
archive/source provenance pass. Runtime log verifies sole OpenHTJ2K0.27.0.

PID34235 launches11:55:20UTC with the normal profile and Home URL last. The existing
login-screen API fallback uses the remembered form; no credential reads/copies.
Inherited ALCHEMY_METAL_* variables are removed, explicitly preventing the
POST_FAMILY_ENCODERS diagnostic. HUD/Insights and encoder GPU timing are enabled;
viewer stage timing remains unarmed. No graphics preset/session override.

Native fullscreen is observed as Exit Full Screen and3456×2168 HUD drawable;
Spatial input2592×1626. CommandShiftY applies Midday, visibly daylight. The actual
Home region is verified in private live logs. Similar-attachment warning and
working Encoder GPU timing are visible. No exact camera or avatar counts collected.

## Separate crash review and authorized report retry

Original PPD738:69791/PID41621, EXC_BAD_ACCESS/SIGSEGV invalid-address0x20 on
Metal completion queue. Apple AGX encoder creation →metrics interposition →
HUDUIDownloadTexture/HUDUIDrawFrames/presentation;29Apple-only frames and zero
viewer frames on the crashing thread. This does not identify an offending texture
or distinguish viewer resource state from an Apple HUD/driver defect.

New Home retry selects Metal HUD →Generate Performance Report →30Seconds; the
native menu offers5or30seconds rather than10. The next kernel check finds34235
absent. Matching IPS captures11:59:30.6594UTC; its signature is different and is
registered as PPD741. EXC_CRASH/SIGSEGV raw codes0/0, main thread in AGX virtual
mapping/pipeline binding →GPUToolsCapture →viewer setPipeline/renderSpotShadow →
generateSunShadow. Do not equate this with the old HUD-download signature or
interpret raw zero codes as a null fault address. Report causality is unproved.

No successful HUD report is claimed. Preserve both IPS files/session logs and
locate any partial/saved report before choosing the equivalent capture route.
The viewer remains closed after the failure; no renderer change is selected.

Private evidence: artifacts/metal/issue-46-home-restart-20261202/. No raw report,
scene destinations, account data or credentials are published.

## Successful fallback: actual Home encoder/attachment evidence

Fresh baseline69791/PID35131 uses the same normal profile and Home login; HUD and
Insights remain on, optional HUD encoder timing is off, and no viewer stage counter
is armed. Native fullscreen3456×2168/Spatial2592×1626/Midday and the same warning
are visible again. This is diagnostic collection, not an A/B performance test.

- Game Performance requested10s: exit0/34.779s including finalization. Seven XML
  exports and TOC exit0. Actual common target CPU/GPU coverage is **3.997627500s**,
  trace5.999596916–9.997224416s; instrumentation startup consumes about6s.
- Direct Apple Layer capture: exit0/18.325s; collector completes1/1CAMetalDrawable,
 104369/104369resources and14179MiB downloaded GPU data. No arbitrary byte cap.
- Normal UI Quit/kernel absence is verified12:08:49UTC before offline analysis.
- gpudebug101 reaches Ready without profiling. All24command buffers/65unique
  encoders reconcile:50render,5compute,10blit;7298draws/5dispatches/10blit operations.
 102attachment bindings and123selected shader-binding stages are retained.
  Explicit full-page enumeration includes the post chain hidden by the default
 20-row page. Offline index rebuild exits0 and reproduces all counts.
- The scoped CLI session is terminated successfully after inspection. No Xcode
  profile retry, live viewer, recorder or owned replay session remains active.

The [complete published encoder/attachment table](issue-46-home-frame-encoding-20261202.md)
retains all65encoders and their actual texture IDs/actions/dimensions. Resource IDs
are local to this capture. Raw captures, images, resource contents and crash files
remain private.

### Concrete main-lighting pattern and source boundaries

These four consecutive encoders write **the exact same @tex2150**, allocation
10285139,2592×1626RGBA16Float,Private. The main G-buffer depth/stencil is @tex2144,
combined allocation10285127, shared between both aspects rather than two allocations.

| Actual pass | Draws | HDR action | Median fragment-active interval |
| --- | ---: | --- | ---: |
| CB19/re3 depth-classified base light |1|Clear/Store|16.961104ms|
| CB19/re4 sky |1|Load/Store|0.144063ms|
| CB19/re5 point light |14|Load/Store|1.603604ms|
| CB19/re6 projector light |54|Load/Store|6.081708ms|

There is no intervening encoder or copy. All70draws' fragment bindings were
inspected: none binds HDR2150 as a sampled texture. Point/projector sample the
original G-buffer depth; base/sky borrow that same depth as an attachment.
These are draw counts, not light or avatar counts. The table identifies a concrete
pattern consistent with Apple's warning; the unavailable HUD report prevents
claiming which exact subset its encoding table would flag, or that this is its sole cause.

The boundaries are explicit in native source:

- [Base pass](../../../indra/almetal/almetalworld.cpp#L26977) clears/stores HDR;
  its ordinary route ends at27158.
- [Separate sky](../../../indra/almetal/almetalworld.cpp#L28120) reuses the target,
  loads/stores it and ends its own encoder at28137.
- [Point accumulation](../../../indra/almetal/almetalworld.cpp#L12837) and
  [projector accumulation](../../../indra/almetal/almetalworld.cpp#L13181) each
  open/end another Load/Store encoder. The division is between these renderer APIs.
- The existing [renderMainLightingChain](../../../indra/almetal/almetalworld.cpp#L26634)
  has an eligible one-encoder route, compatible additive PSOs and depth-state resets.
  Its [caller](../../../indra/newview/pipeline.cpp#L18410) is gated by
  RenderMetalMainLightingRenderPass, default false/nonpersistent; this Home session
  reads false. Source availability is not evidence that the combined path ran.

CLI metadata establishes2D/arrayLength1 for the HDR texture. Selected attachment
mip/slice and explicit mip/sample counts are not exposed by the queried properties.
Source descriptors default to one mip/sample and unchanged level0; that is source
proof, not a substitute for missing capture metadata. Recheck compatibility before
any activation. Other shadow/probe subresources are not assumed equal from labels.

### Boundaries with actual producer/consumer work

| Observed boundary | Actual dependency | Implication |
| --- | --- | --- |
| Light-map / SSAO horizontal / vertical | distinct RG8 textures2147→2148→2149, each sampled by the next stage | Different intermediate results; outside the four-pass candidate. |
| Opaque →depth snapshot →water haze | depth2144→2151; haze reads2151 | Snapshot preserves the depth version required by the effect. |
| Water haze →refraction snapshots →water surface | HDR2150→2152 and depth2144→2153; all3surface draws read them | Removing the boundary alone changes the input/output contract. |
| Water →refreshed depth snapshot →atmospheric haze | depth2144→2151; haze reads that refreshed snapshot | Same HDR target does not eliminate the copy dependency. |
| Probe publication | a distinct256²view; compute filtering/downsample then cube2139 face1/mip0 copy | Different view/output from the main HDR chain. |
| Shadow arrays / bloom / bump generation | different views, array destinations or dependent pyramid/mipmap textures | Repeated dimensions/labels alone do not justify merging. |

Main shadow array2146 is genuinely bound by the later light-map pass. Actual
constants enable directional shadows with4cascades, none unbuilt, reverse Z and
High filtering. Sampling remains conditional per pixel/cascade. Shadow depth-test
attachments are already memoryless Clear/DontCare; their contents are not persistent
stores to remove. Later exposure/SSR and the SMAA stencil chain retain their reads.
No Alchemy DIAGNOSTIC initial family-split encoders appear, and the enabling
POST_FAMILY_ENCODERS variable was explicitly absent in the launch environment.

### Timing evidence and its limits

The independent reducer joins exact encoder/command-buffer IDs across all7raw
exports. It retains **70matched main-lighting chains**, with zero ID/frame/CB
mismatches and zero partial selected GPU chains inside the3.9976s common window.
These are not70complete presented frames. Other-view/probe base work is not pooled
with the main chain. Final reduction exits0/3.126s and preserves its first failed
unknown-frame-sentinel parsing attempt and correction.

The four-pass CPU encoder-open envelope median is **218.4165µs**, with three gaps
summing73.3335µs. Fragment-gap medians are0/18.250/14.458µs; maxima are below68µs.
Across210CPU gaps,5.378919ms partitions5.353003msRunning,0Blocked and remaining
interrupted/preempted time. No millisecond inter-pass idle bubble is demonstrated.
Load/store work may occur within active GPU intervals, so this does not establish
zero bandwidth benefit from merging. Fragment-active intervals are not isolated
shader execution time and cannot be added into CPU or whole-frame cost.

Main-thread scheduling is3.846551sRunning and0.118722sBlocked within the common
window. CPU inclusive samples point to sun/spot-shadow work, but GPUToolsCapture
also appears in1500of3871Running main stacks. Those are overlapping instrumented
observations, not a claim that38.75%is removable overhead, an uncaptured CPU baseline,
or proof of a shadow optimization. Frame interval minus GPU time is not CPU time.

### First bounded proposal

Evaluate the eligible ordinary main-view **existing four-to-one lighting route**
with its correct depth-compatible PSOs, state resets, retained input owners and
before-prefix decline/after-prefix cancellation contracts. Preserve base→sky→point→
projector order and arithmetic. This first candidate does not require color
attachment mapping because the four passes already share the same color attachment.

The question is whether eliminating those three save/reload boundaries improves
real frame time/pacing at unchanged output. The measured CPU envelope is small;
no large CPU saving or FPS gain is promised. One bounded current-source candidate
comparison at Home should verify actual encoder reduction, output/depth/stencil/
blending, downstream readers and native failure semantics before judging benefit.
Later cross-scene and regional/non-Midday checks belong to broader validation;
current authorization remains Home only. Do not select an architectural rewrite
or alter shaders solely from this warning. No renderer change or selector activation
was made during this diagnostic.

The Home diagnosis, complete table and separate crash comparison are the deliverables.
Report generation remains failed/unresolved; the successful fallback does not repair
PPD738/741. PPD740's earlier offline profiling stall remains deferred and unselected.
