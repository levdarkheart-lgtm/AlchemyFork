# Issue 46, Task 5 — Main base-lighting GPU execution cost

Status: fresh live source attribution succeeds and identifies SSR tracing as the next source investigation; full-workload stall740 and saved-profile import crash744 remain separate. The loading-only selected capture is not settled-scene or live FPS proof. This is the next component after the owner-requested [lighting-pass checkpoint](../../research/issue-46-home-lighting-checkpoint-20261202.json). The owner keeps the current candidate and supplies a Club HUD observation while this preparation proceeds; preserve that live session.

## Specific question

The existing instrumented Home timeline identifies70complete main-lighting chains with a median **16.961104ms Fragment-active base interval**, the largest named GPU context in that reduction. The actual captured main draw uses `almetal_world_base_light_geometry_fragment`. Determine which source region and hardware limiter account for that work, before proposing a shader change. This is a Home-derived priority; the Club component ranking has not been measured by the supplied HUD snapshot.

Use Apple's supported M1 Shader editor/counters to separate memory, arithmetic and control-flow costs. Attribute probe sampling, reconstruction, SSR/history and other branches only where actual bindings/constants and completed profiler output support it. Preserve quality and regional/night environments; Midday is a repeatability condition. Existing context intervals overlap and are not additive frame budgets. CPU shadow/resource-preparation remains a separate branch; do not infer CPU time by subtracting GPU from frame interval.

## Prepared metadata-bearing diagnostic copy

PPD742 records why the earlier capture cannot open shader source. The existing source-recording build option is now enabled in the local diagnostic build cache, with **AL_BUILD_TESTS=ON preserved**. Tracked renderer/shader sources remain unchanged at main e05edc92b665ff324b98b33909491c35ae307173, indra tree d87cd79c3fd57c951e01a85609e3a82e40ba0e39.

Executed canonical commands:

- `tools/metal/doctor.sh`: exit0,1.537s.
- `tools/metal/build.sh configure -DAL_BUILD_TESTS=ON -DAL_METAL_RECORD_SHADER_SOURCES=ON`: exit0,6.373s, Release/native arm64/channelAlchemy GPU Audit.
- `tools/metal/build.sh build --target almetal_builtin_metallib`: exit0,3.121s.

The actual compiler-options stamp retains Metal3.1/fast-math/invariance/macOS26.0 and adds `-gline-tables-only -frecord-sources`; optimization was not disabled. The deployment target is not a claimed explanation or fix for the older Xcode stall.

A separate clone of exact69791 receives only the newly compiled same-source built-in metallib and an ad-hoc re-sign. The application executable was **not relinked**. Its pre-sign bytes match the checkpoint; re-signing changes its full-file hash. This is a diagnostic shader overlay, not a new fully linked viewer or a performance comparison.

| Artifact | SHA256 |
| --- | --- |
| Original retained built-in library | 175d552758a470db07a7a68e8d4bbdb435de428b16e91f4033cda0558d2a29f9 |
| Diagnostic source-recording library | 41f54d5bb64689cddd416a0e6e92eb950b165a809580462162b60f16c32a065a |
| Unchanged built-in shader source | 17bbed935d17142d88e54cc37a497befa55d1451a65ec2ead5d0ce3f4c5578ab |
| Diagnostic signed executable | 022cf16a44297c76404227e6b4f8683b1e49b94da3a885c24d9c2520fc39c5e0 |

Clone, library debug-map inspection, signing, deep/strict signature verification and `tools/metal/verify_app.sh <diagnostic-app>` exit0. Slice inspection finds346ARM64/0invalid; UUID remains8FCFF4A0-5A05-3A4E-80E1-6D7A8A763CF0. The debug-map command alone lists no object/source entries even for this source-recording library; it is **not** proof that Xcode source access or profiling works. Those checks remain open. No GPU correctness suite was rerun for this metadata-only preparation, and no new rendering/FPS result is claimed.

Private exact app/logs/commands are retained under `artifacts/metal/issue-46-main-base-shader-20261202/{preparation,diagnostic}` in the source worktree. The original owner app/launcher is untouched. No viewer launch, teleport, graphics/environment/camera change, new capture or profile occurred.

## Next executable boundary

Before a diagnostic launch, preserve the current device's owned PSO archive: the library hash changes the cache namespace and existing writable cache policy prunes older archives. This concerns pipeline cache, not texture pixel decoding or a new saved profile. Use the normal saved profile, sole OpenHTJ2K decoder, explicit main-lighting selector1, native fullscreen and actively applied Midday. Do not interrupt or teleport the owner's current Club view during preparation.

Owner reports occasional Club warning recurrence possibly associated with focus moving away/hidden viewer. Treat that as unconfirmed and record actual foreground/visibility state in future targeted evidence. Obtain only the representative metadata-bearing frame needed for this named draw, verify the packaged library actually loaded and Xcode can open its source, then close the viewer before offline profiling. Capture/API layers and HUD-report collection remain separate launches under the qualified crash workaround. No broad scene rerun is assigned.

Keep PPD742 investigating until source access and the supported M1 profile actually complete. Retain the deferred740stall rather than repeating an unbounded attempt. A useful result is a ranked source-region/limiter diagnosis, a specific small candidate if justified and a component measurement plan. Source inspection alone does not supply timing weights. Runtime shader compilation/cache Task3 remains separate from this GPU execution-cost question.

## Focus/insight interpretation update

Owner confirms sustained foreground Club use shows no warning; occasional recurrence accompanies switching to Codex/hidden fullscreen viewer and reduced render rate, which recovers on return. Source deliberately background-yields (BackgroundYieldTime default40ms), while hidden/minimized/inactive rendering has separate early returns. Actual live flags/setting were not queried. Apple evaluates insights over a default5-second/half-frames window and retains the overlay by default10seconds, so warning appearance can lag relevant frames. Retain the preceding window and focus/visibility transitions in any future targeted collection. Treat this as a separate background-state observation, preserving the candidate checkpoint; do not require another broad or paired Club run.

## Continued source-profile execution

Owner explicitly resumes. The prior review process exited normally at17:09; no existing viewer was killed. Source-enabled overlay PID66716 uses the normal profile, Home login from the saved form, native fullscreen (Exit Full Screen menu and3456×2168HUD), and Midday applied after world start. Runtime sole pixel decoder logsOpenHTJ2K0.27.0; live controls read main selectortrue and small-tile diagnostic0. Two existing PSO archives are preserved before launch and restored after Quit. No scene/camera/avatar-count gates or family-split diagnostics.

One complete-layer capture starts17:15:42.553 and finishes17:16:01.938UTC, collector19.384s/exit0, requested/completed1drawable,10,990,230,557bytes. This is diagnostic collection time, not GPU duration. HUD report/API/shader-validation are absent; capture wrapper is enabled for this separate launch. UI Quit and kernel absence66716 precede replay.

Xcode replay succeeds. Actual main-base draw API78501 uses Alchemy HDR world base-light geometry pipeline; MTLLibrary1/almetal_builtin.metal opens the exact fragment at14235. **The missing-source prerequisite is resolved for this new capture**; profiling completion remains separate. Overview25command buffers,57render/9compute/15blit encoders,12,553draws,9dispatches. These are capture statistics, not a live FPS comparison. Xcode shows late-object-creation and potential missing-binding insights that are not yet attributed as defects.

Medium/Overlapping profiling starts17:18:54.644UTC, progresses83→85% and remains collecting at the latest observation. Scoped replay service67921 is actively using CPU; a one-second sample is retained to distinguish useful processing from the prior streaming-wait failure. No profile weights or selected inner-stage bottleneck are claimed before completion. Preserve unrelated idle services1172/7228.

The side question is answered in [current tile usage](../../research/issue-46-current-tile-usage-20261202.md): actual memoryless probe/shadow paths are active; automatic hardware tiling is distinct from the off16×16diagnostic and optional explicit tile kernels.

## Selected-pass workaround succeeds

Owner prefers a smaller selected pass if it retains the required data. Existing main-base mode is launched with the same69791source-recording overlay. Native fullscreen is verified before releasing a saved-form login gate; Midday is applied. Benchmark provenance is disabled (no camera/avatar data), one sample serves only as an arming condition after20s, then the native60eligible-interval cooldown captures main base. Source-owned mode deliberately bypasses the selected frame's merged main-lighting batch; no ordinary frame-time result follows.

The one-shot selected capture completes at frame626 before the owner reports that the scene has only now settled. It is explicitly retained as loading/tool-validation evidence. On the owner's record-now cue, an additional full layer frame starts17:34:54.018UTC and finishes17:35:13.684,19.665s collector/exit0,10,708,891,512bytes; requested/completed1drawable. Do not substitute the earlier automatic result for this settled cue. No competing native capture controller is active. UI Quit/kernel absence69944 and PSO-archive restoration precede profiling.

Xcode is normally restarted after accessibility queries time out following full-profile teardown. In the fresh session the selected capture replays as **1command buffer,1render encoder,1draw**,2592×1626RGBA16Float. API30 uses Alchemy HDR world base-light geometry pipeline and almetal_world_base_light_geometry_fragment. All13textures and four fragment buffers plus carried depth/stencil are present; embedded source opens. The file remains11,456,803,263bytes because it retains resident resource state; the command workload, rather than total resource bytes, is small.

Medium/Overlapping profiling starts17:39:34.931UTC and **completes**, showing17.62ms in Performance, source-line percentages and category pie charts. The current proof establishes usable M1 profiling and correct target selection; it does not yet rank the inner helper costs or prove a settled-scene cost. NoOS/Xcode/renderer/default change or deployment-target27variant was needed. Xcode export with Embed performance data checked targets frame-capture/main-base-profiled-loading.gputrace and is still writing at the latest observation. Preserve that archive and profile results before further changes.

[Shareable profiler brief](../../research/issue-46-profiler-troubleshooting-20261202.md) retains exact failure/success procedures, primary research, cleanup and current limits. The prepared one-draw standalone control is compiled only, not executed; no additional control capture is needed now. Next read/export source/counter attribution, then validate any candidate against the actual settled workload.

## Profile preserved; legacy GUI is the supported analysis route

The embedded-profile export finishes3,886,603,885bytes. Stop GPU Workload returnsFinished, normal Xcode Quit succeeds and71507is absent. The source/profile result is preserved without another profile run. gpudebug142can list the one saved session but rejects loading it because the recording device is older thanM3/A17Pro; no CLI cost/counter result is inferred. This restriction is observed even though the installed manual only explicitly restricts profile run. Use Xcode's legacy saved-profile GUI.

Static inspection confirms no existing manual-ready/rearm hook for main-base mode. Future settled selected capture needs an explicit ready trigger; automatic/timed arming is not a substitute for the owner's cue. The one-shot loading capture is tool-workflow evidence, with actual shader inputs/profile retained; the fresh on-cue full-frame capture is the settled-scene evidence. No new trigger or renderer change has been implemented.

## Ready-cue capture correction — PPD743

The on-cue full-frame recording is preserved. To obtain a valid selected pass after readiness without a timed guess, implement one opt-in ready marker in the existing one-shot selected-capture controller. Normal capture/default behavior stays selected only as before. Root owns integration/build/runtime; a disjoint source worktree owns almetalframecapture.h/.mm and its native tests. Verify wait-before-marker/cooldown/path security and actual single-pass capture after signaling; do not claim the loading profile is a settled substitute. No source fix is published by the existing findings authority.

## Saved-data attribution caveat and diagnostic target

Earlier saved GUI observation shows17.11ms (distinct from live17.62), per-draw counters and99.98%fragment-entry attribution. It warns per-line data unavailable due to missing debug information or a lower deployment target. At that point no trustworthy inner-function ranking had been read. Replay plus cached-data inspection subsequently crashes Xcode (744); the later fresh live retry below establishes the actual ranking. Source/line metadata flags are present; shader deployment26.0versus runtime27.2.1 is an actual documented compatibility variable.

The scoped draw reports4,230,144FS invocations,33.07sampler calls/invocation,17.09billion ALU instructions,14.33%FS occupancy,49.50%texture-cache miss rate and2.78GiB device/8.51GiB last-level-cache reads. Do not infer a specific helper, register spill or cache bottleneck from those counters alone. Exact table/units remain in the private GUI receipt and shareable brief.

Canonical configure/build of only the optimized shader target27.2 succeeds; same source17bbed93produces library86cab585df4a7a4384c0fe17f517e2b50a88f7b6743a5292473b5bf336c38e64, preserved separately. Existing C++application configuration returns26.0before any viewer build. This library is not installed into the retained owner app. The later successful live26.0target retry means a target change is unnecessary for that route.

## Owner-requested fresh live retry — SSR identified

[Actual live attribution](../../research/issue-46-live-ssr-attribution-20261202.md)
records the successful18.09ms Medium/Overlapping retry in fresh Xcode75286.
Call Stack/source lines work with the unchanged26.0target/library: SSR91.07%,
ray tracer87.71%, linear-depth58.30%; base probes3.52%. Runtime instruction costs
show59.325%WaitMemory,18.688%Sample; registers214. This identifies the next
source investigation without claiming an additive budget, matrix-ALU cause,
settled result or whole-frame gain. Source review must preserve original SSR
history, hit/refinement, receiver rejection and quality contracts.

Replay-plus-load-saved-data previously crashes Xcode74805 in Apple shader-data
analysis (invalid/likely double-free), registered744. Fresh live profiling is
successful; avoid the saved-import path and retain separate failures. Export
main-base-profiled-live-retry.gputrace completes3,878,088,475bytes with performance embedded;
live session remains open for inspection. No private trace upload.

PPD743 local gate commitaca00c86022b6200bf5b9ab9884ab00ad1337409 is integrated
from independently reviewed7f226e45. Opt-in WAIT_READY permits only selected
main-base/hero-forward and validates an owned empty0600regular marker, retaining
cooldown/normal batching while waiting. Since live attribution succeeds with target26.0, that diagnostic target change
is unnecessary. Qualify the gate at the proven26.0target with source recording
and native tests in the existing build tree; preserve fresh27.2configure logs.
no new app launch, ready-gate runtime success or source push is claimed yet.

## Continued implementation — bounded SSR scheduling candidate

The owner explicitly requires continuing after the successful retry. Read-only
source/original mapping finds the sample→inverse-projection structure inherited
from original1eb44bbd1bdc76d0100c75699bad1fb337e8cb45, not a Metal-only redundant
fetch. Main already shares one SSR result across gloss/legacy lobes; water already
shares raw depth with receiver rejection. No ray-count reduction or scalar-matrix
assumption is selected.

The first **unmeasured enhancement hypothesis** delays independent albedo,
emissive, sun/ambient and probe-lobe work until after SSR in the existing shared
base helper, reducing values potentially held across the long march. Keep the
same position/normal/specular/PBR/glossiness/SSR inputs before it; afterward keep
probe→SSR mix→hero finish exactly. No new flag, variant, pass, sample count,
precision, sampler/LOD or new divergent sampling scope. Leave the entry's
light-map/MRT contract alone. Compiler scheduling/register allocation and measured
component cost decide whether this helps; current214register observation alone
does not prove a causal register limit. Nested profile shares remain loading-only.

Exclusive local candidate branchcodex/issue-46-ssr-live-ranges startsaca00c8602;
only almetal_builtin.metal is assigned to its author. Independent review,
optimized shader compile, existing actual-shader SSR/history/water/base parity
oracles and the same bounded replay workload precede selection. No performance
defect or gain is invented; no candidate source is published. Per-ray invariant
hoisting stays a separate later hypothesis. Preserve owner-accepted PPD497/623/
628/630 contracts, including the minimum-four rough rays.

PPD743 gate code and new native fixture compile in the ongoing26.0canonical
viewer/test build (aca00c8602); execution/app qualification remains pending.
The successful live Xcode session is retained while collection/export are idle.
The root continues source/test/replay work; no broad three-scene rerun is assigned.

## Reorder replay result — rejected, investigation continues

First candidate65276d610c compiles optimized and passes independent source
review, then same-input Xcode Reload A1/B/A2 completes18.81/18.84/19.30ms.
Registers214→230→214 reject its intended liveness benefit; timing lies inside
controls with2.605%drift. Original source restored by four Undo operations and
Reload; no shipping/default/candidate integration. [Full result](../../research/issue-46-live-ssr-attribution-20261202.md#first-bounded-candidate-rejected--same-input-shader-editor-test)
retains negative evidence and unexecuted pixel/occupancy checks. Do not run
extra parity tests for this rejected reorder or claim its source order saved work.

Ready-gate canonical69793/aca00c8602 build and static qualification pass: app346
ARM64/0invalid, strict signature0, metallib41f54d5b, sole compiled OpenHT decoder.
Runtime decoder is not yet observed for this new app. Native tests linked fresh;
root releases GPU only after restoredA2 completes. Focused capture/native-default
fixtures are now executing. No new viewer login/ready-marker runtime proof yet.
Read-only follow-up checks raw nearest-depth access across callers before any
separate sample→read idea; point filtering/edge equivalence must be demonstrated.

## Scene-ready capture exit — PPD745

Normal-profile69793/aca00c viewer5481 verifies soleOpenHTJ2K0.27.0, native
fullscreen3456×2168 and active Midday. Gate remains closed through loading with
zero attempts. Owner reports the similar-attachment warning again while viewing
Home; do not dismiss it as focus-related. The launch comparison establishes a
material diagnostic difference: owner's69791launcher removesMTL_CAPTURE_ENABLED,
while this capture launch enables it. Both explicitly set the same main-lighting
selector1 and keep validation/family-split off. The new warning is not a matched
normal-launch regression or proof capture caused it.

Ordinary full-layer CLI capture while the selected marker is absent completes0,
one drawable,10,835,517,044bytes,18:48:55.277–18:49:14.863UTC. It is preserved for
remaining-pass inspection, not full-workload shader profiling. Then root signals
readiness based on the loaded world and owner viewing it, not a timed warmup.
Marker18:50:15.096 is observed; native capture beginsframe4558/one attempt, but
never records a stop. Owner asks Viewer died; kernel confirms5481absent. No new
matching IPS at first check; selected file is partial/unqualified. PPD745 retains
unknown first fault and sequential-controller context. No relaunch or failed
capture repetition; independent log/first-fault and source/caller audits proceed.
Existing ordinary trace supports independent analysis while diagnosing this exit.

## Crash reporter timeout and first-fault plan

Kernel confirms corpse5481 at18:50:16.590102UTC and runningboard exit16.611455.
ReportCrashService6929 explicitly parses that target, then its120second watchdog
forces it out at18:52:24.660069. Its CPU report shows CoreSymbolication with
no action taken, not the viewer fault stack or proof of a viewerCPUkill. PPD746
records missing report generation separately. ExitStatus0 cannot establish clean
shutdown; no matching new IPS/minidump or image table exists at this check.

Private first-fault CLI LLDB plan is being prepared for one controlled rerun,
stopping fatal signals before handlers and retaining bounded thread stacks/image
UUIDs. No broad locals/core/credential collection. Normal profile/fullscreen/
Midday and exact69793app retained. No actual rerun yet. Existing ordinary trace
inspection has completed and owned CLI171 is terminated/list and targeted absence
verified; Xcode/viewer absent before any new controlled launch.

Ordinary frame confirms21command buffers/56encoders/8,363draws/5dispatches,
main combined CB16/re3 with38draws and zeroDIAGNOSTIC matches. Main same-HDR
continuations include stencil reset, depth snapshot, water-haze, HDR/depth
refraction snapshots and refresh before atmosphere; actual later bindings read
those snapshots. A probe256²group still has base/sky/point/opaque/water/haze
continuations. Exact attachment mip/slice are not exposed by thisCLI; do not
invent subresource equality. Detailed private attachment/source receipts remain
separate. Warning recurrence does not establish which boundaries can be removed
or an FPS saving; the merge is actually enabled. First-fault crash work is current.

## Controlled first fault — PPD745

The69793/aca00c8602 LLDB run9066 uses the same normal profile, actual OpenHTJ2K,
native fullscreen and actively applied Midday. Ordinary CLI layer capture finishes
0/one drawable/9,857,011,743bytes at19:06:53.601UTC with the native marker absent.
Home continues rendering. Explicit marker19:10:59.425 starts selected frame5877.
The debugger stops at **EXC_BAD_ACCESS, address0x8**, on the main thread:

```
GTTraceStream_deviceObject+36
name_array
WriteGTSMMTLResidencySet
DumpDeviceResources
GTTraceDump_writeUnusedDeviceResources
GTMTLCaptureManager_stopActiveCapture
-[CaptureMTLCaptureManager stopCapture]
ALMetalFrameCapture::Impl::stop (almetalframecapture.mm:262)
ALMetalFrameCapture::finishSelectedPass (almetalframecapture.mm:707)
```

AppUUID1283F82F-9CB6-3246-9411-79B1E6007F7B and Apple capture-moduleUUID
D8B3175E-4D9D-3D23-A82B-7034ADAA1EA9 are recorded. x0 is null; bounded
instruction inspection confirms the failed read at0x8. The failure is inside
Apple capture finalization while serializing residency-set resources. This does
not establish why its stream is null, a viewer ownership defect, or a required
renderer architecture change. It also explains why no stopped metadata appears:
stopCapture never returns. No selected trace is qualified from this run.

Private raw transcript, bounded stacks, relevant images, metadata and exact
identity are retained under selected-main-base-ready-lldb-01. The unrecoverable
faulted inferior is terminated throughLLDB; kernel absence of9066/debugserver9067
and restoration of only missing backed-up PSOarchives are verified. No normal
Quit claim. PPD746 reporting failure remains open; the debugger route obtains
first-fault evidence without depending on it.

Next audit actual residency-set ownership and perform one fresh selected-only
process without a preceding CLI capture. That discriminates the observed
sequential-controller condition; it is not another scene benchmark. Keep the
source and owner candidate unchanged pending evidence. No exact public Apple
acknowledgment or workaround is established at this point.

## Fresh selected-only capture and live profile

The first selected-only preparation is excluded: root pre-created the reserved
output child and initially omitted its referenced login helper. The controller
correctly refuses to arm. Manual saved-form login and normal Quit0/PID9616
absence are retained; this is PPD747, not a negative crash reproduction.
Corrected preparation checks the child is absent and helper present before launch.

Fresh69793/aca run9829 performs **only native selected capture**, with no preceding
CLI capture. Normal profile/OpenHTJ2K0.27.0, native fullscreen3456×2168 and
actively applied Midday are verified. Explicit ready marker19:18:41.919 follows
loaded Home observation with no loading overlay. Selected frame984 starts once
and stopCapture returns after8.226406seconds, saving12,028,302,648bytes. This
is finalization wall time, not GPU execution. Viewer remains alive, then normal
UI Quit exits0; inferior/debugserver absence and missing-only PSO restoration
precede replay. No renderer/source/settings change is needed for this success.

This gives a locally successful workflow: collect ordinary and selected captures
in separate fresh processes. Two ordinary→selected runs failed, one fresh
selected-only run succeeds. The association is useful operationally but does not
prove the earlier CLI capture corrupted tracking or identify the offending object.
PPD745 remains investigating. A source audit finds the sole explicit app residency
set constructor belongs to lazy experimental shadow visibility with defaults off
and production rejection; its involvement is unproved. The captured null value is
an internal trace-stream input, not proof of a dangling native allocation.

A bounded primary Apple search finds no exact acknowledged serializer crash or
published workaround. [Apple programmatic capture guidance](https://developer.apple.com/documentation/xcode/capturing-a-metal-workload-programmatically)
requires included command buffers created after start and committed before stop;
its example does not require waiting for GPU completion. Do not invent a required
wait or change renderer residency policy from this stack. No Feedback or raw
capture is uploaded.

Fresh Xcode replay verifies1command buffer/1render encoder/1draw, API30, actual
base geometry fragment,13textures/fourbuffers/depth,2592×1626RGBA16Float.
Medium/Overlapping profiling completes **31.40ms**; fragment root31.39ms and
live source/Call Stack work with the unchanged26.0library. Inclusive source shares:

| Helper | Sampled cost share |
| --- | ---: |
| Base geometry |99.61%|
| SSR |78.42%|
| SSR pattern |78.31%|
| SSR ray tracer |74.84%|
| SSR linear-depth helper |48.81%|
| Base probes |14.70%|
| Probe tap |9.85%|
| Probe SH irradiance |4.52%|

These are nested weights, not additive frame budgets. This is the explicitly
cued loaded Home pass, not frame626. Bound probe textures still carry warming
labels; do not claim every background producer finished warming. The different
replay time versus the earlier loading capture is not a matched before/after
comparison or FPS regression. Both recordings identify SSR as the largest named
base-shader region. The previous register-increasing reorder remains rejected.
Export with performance embedded is requested; completion is recorded separately.
Next investigate exact SSR depth-access/invariant work against this preserved
workload, preserving all history/receiver/quality contracts; no broad rerun.


## Next bounded replay hypothesis — SSR source-position transform

The ready Home profile independently confirms the named SSR region dominates.
One exact candidate hoists the original history source-position matrix expression
out of the rough-ray loop and passes that value to the tracer. Endpoint add →
transform → subtract, original types, all depth samples, refinement, ray count,
receiver rejection and history transforms remain identical. Compiler hoisting may
already remove this redundancy; carrying a value longer can also increase registers.
This is an unmeasured enhancement hypothesis, not a diagnosed arithmetic bottleneck.
Use a separate local source worktree and independent math/caller review, compile
optimized with the proven flags, then same-input Xcode Reload controls. Reject on
no benefit or failed intended metric. Do not mix in the rejected scheduling reorder
or the unqualified sample→read idea. No new viewer launch or broad recording.


## Origin-transform replay result — promising, correctness qualification next

Local one-shader candidate d209cfd22d31733459a8e5c349a94e8553d19c74 (+6/−3)
passes optimized source-recording compile and independent source/caller review.
It preserves the original1eb44bbd transform/endpoint arithmetic and accepted SSR
history, minimum-four-ray and water receiver contracts. Same-input Xcode Reload:

| Sequence | Replay GPU ms | Allocated/high registers |
| --- | ---: | ---: |
| A1 original with whitespace-only recompilation control |31.24|214/214|
| B exact source-position hoist |26.31|214/214|
| A2 four source edits undone and original reloaded |31.13|214/214|

Control drift is−0.352%; candidate is15.633%below the control mean, about4.875ms
for this isolated pass. This is a promising component result, **not live viewer
FPS, ordinary merged-frame cost or a demonstrated CPU saving**. Spilled Bytes is
blank/unavailable. No pixel-parity result is yet claimed. The original source is
restored and temporary whitespace discarded; Xcode stopsFinished and quits
normally, PID10862absence verified. Original live profile export completes
4,058,752,214bytes with profiler_raw; raw captures stay private.

The UI connection interrupted a multi-action temporary edit; two edits including
one incorrect replacement were observed and undone before applying the four
reviewed chunks directly to visible source selections. No malformed source was
reloaded/profiled. The private comparison receipt retains that failure. Independent
review's initially empty diff hash is corrected against the committed1983byte
+6/−3patch, b8609a1487ab7f9542cdcff98a0b773bd541716f26773c78365d2fd573da8171;
original receipt/history retained. Candidate source0c3968f2 remains the reviewed
and compiled source. Do not hide these workflow failures or attribute them to the
renderer. Next prepare the exact local app and run existing actual-shader SSR/
history/rough-ray/water/base correctness oracles before any runtime selection.
Preserve the owner's existing main-lighting review app unchanged; no source push.


## Native-qualified SSR review candidate

[Candidate report](../../research/issue-46-ssr-origin-hoist-candidate-20261202.md)
records positive31.24/26.31/31.13ms replay, exact source476f464abf,69794app and
librarybf14de5d identical in viewer/test bundles. Canonical doctor/configure/build,
346ARM64/strict signature and10native GPU cases pass2,359,941assertions/no skips
with API/shader validation. The wrapper's false fixture-publication skip match
is corrected without rerunning passed tests; original wrapper1 remains retained.
Normal-profile Home25912observes soleOpenHT, nativefullscreen3456/Midday, loaded
pool/foliage/water and normal Quit/kernelabsence. HUD22.84FPS/81.13GPUms/43.78
interval is an unpaired snapshot;2startupcompiles/309.50ms is retained separately.
No broad rerun, CPU/FPS gain, universal parity, owner acceptance or source push.

Separate69794review app/launcher is retained in Alchemy-candidates/issue-46-ssr-
origin-20261202; earlier69791owner candidate untouched. Proposed source and raw
captures remain local; push this sanitized report/findings and update issue46.
Next boundary is owner review plus affected broader scene/environment/live
performance qualification before production selection. Do not silently resume
paused Task3 or change renderer residency policy from the capture-tool stack.


## Owner Club GPU HUD recording —2026-12-02

[Recording/snapshot review](../../research/issue-46-club-hud-review-20261202.md)
retains40sampledHUDframes, fragment28–30ms/mainmerged12.4–12.5ms and the broad
opaque/optical-post22–23ms envelope with its limits. Source suffixes do not isolate
projectors/haze/blur. Reuse corrected prior Club positive execution: atmospheric
continuation3.8635ms Fragment per9encoder IDs is the next forward/alpha contents
question; retained scaling.1292ms in that older trace disproves treating a15ms CB
envelope as standalone scaling cost. No new capture, code or broad rerun.


Owner adds Home shared-regional75%Spatial photo/video. The same [HUD review](../../research/issue-46-club-hud-review-20261202.md#home-shared-regional-comparison-added-by-the-owner)
retains26samples: persistent Fragment47.47–49.11ms vsClub28.46–29.63; merged main
14.62–15.03vs12.41–12.48. Sky dome cube-bake and hero-probe-face transaction labels
enter the Home topCBlist, requiring actual execution attribution rather than
adding envelope times. Full opening Home frame visibly shows similar-attachments
warning; Task2 remains open. Use existing Home/Club captures for these distinct
work families, without another broad baseline or CPU inference by subtraction.

2026-12-03 owner requests inspection of their running69825/ae0276 Home viewer.
[Live HUD readings](../../research/issue-46-club-hud-review-20261202.md#live-home-hud-inspection--2026-12-03)
verify exact8d004962exe/OpenHT/nativefullscreen/active75%Spatial, preserving their
environment and scene. GameMode-on observations20.76–20.85FPS/47.95–48.16ms
interval show Fragment46.00–47.20ms and dominant truncated...ector encoder
26.37–26.39ms; optical/post44.09–44.20ms is a command-buffer envelope, not an
isolated effect. Similar-attachments warning reappears with GameModeon; do not
assign it solely to background throttling. All acquired views areComposited;
the user's mode transition is not observed. No current CPU-total/compilation
graph, active-Midday proof, new capture or FPS attribution. Reuse existing
main-lighting execution/dependency evidence; leave owner viewer running.
