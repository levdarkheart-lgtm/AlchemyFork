# Issue 46 — Apple-guided render-pass investigation

Status: **active; no renderer change selected**. The owner redirects work from the
unsuccessful CPU registration candidate to the actual HUD warning, following
Apple's guidance through relevant tool findings to specific causes and source.

## Method and evidence

[Apple's HUD-insight guide](https://developer.apple.com/documentation/xcode/gaining-performance-insights-with-metal-performance-hud)
explains that this warning examines sequential render encoders with similar color
attachments and points to their encoding table and attachment mapping. Its
[performance-analysis guide](https://developer.apple.com/documentation/xcode/analyzing-the-performance-of-your-metal-app)
uses Game Performance for correlated CPU thread states/stacks, GPU work and display
events, then the Dependencies viewer to investigate excessive render passes.
Follow that chain to an actual cost and dependency before selecting an optimization.

The saved Club session is exact69800/source88446285da2bf7a3ec0dcb87d7b020c40aaf06b4,
executable SHA4018162effcc0bdaa97145798cb2e012234fda0ce6e088e06dbad3310683537c,
PID9860. The rejected CPU-only subscription change does not change render-pass,
pipeline or shader implementation; built-in metallib remains175d552758a470db07a7a68e8d4bbdb435de428b16e91f4033cda0558d2a29f9.
Normal profile, actual OpenHTJ2K0.27.0, native fullscreen3456×2168, Spatial2592×1626,
actively applied Midday and HUD/Insights are verified. No camera position or avatar
count is recorded. Owner says stay Club/no TP; no teleport is completed.

- `xcrun xctrace record --template 'Game Performance' --attach 9860 --time-limit 10s --output <cpu-gpu.trace> --no-prompt`:
  exit0,37.733s including startup/finalization. Actual common CPU/GPU coverage is
  **5.51045425s**, from4.482775708s to9.993229958s after recorder start.
  Requested10s includes instrument startup. Exports exit0 for CPU samples, thread
  states, Metal application/GPU intervals, encoder lists, frame assignments and display swaps.
  The main thread is Running5255.810ms and Blocked213.711ms in that common window;
  the five scheduling states partition5510.454ms. This is measured scheduling,
  not subtraction of HUD GPU time from frame interval. Seventy-one CPU encoder
  groups lie inside the window; they are not71verified complete display frames.
- `gpucapture start --pid 9860 --boundary 3 --count 1 --output <frame.gputrace>`:
  exit0,27.099s. Actual collector reports1/1CAMetalDrawable,168304/168304resources
  and25278MiBdownloaded GPU data. No arbitrary file-size cap is imposed.
- Apple gpudebug static inspection reports13command buffers,45encoders,
 14336draw calls and2dispatches. Deduplicated encoder enumeration totals45.
  The helper's `go` command also lists children; duplicate listings are not extra passes.
- Xcode opens this exact frame with **Profile after replay** checked. Replay starts
  and GPU profiling starts in the background. Summary confirms38render,2compute and
 5blit encoders. The profile stalls at85% for over7hours (PPD740), so no completed
  replay timing or performance improvement is claimed. Static Bandwidth Insights
  and Dependencies remain inspectable.
- After both captures are saved, normal UI Quit closes9860; kernel PID absence is
  verified at00:33:31UTC. The owned CLI replayer is terminated before Xcode replay;
  the viewer remains closed for offline analysis.

Raw data stays private under
`artifacts/metal/issue-46-rerun/session-01/task-2-render-passes/club-warning-01/`.
No raw capture, account data or private scene destination is uploaded.

## Current drill-down

The actual frame contains six shadow encoders, G-buffer, a clear, light-map/SSAO,
base-light/sky/local/projector lighting, opaque/alpha/water, exposure, bloom/SMAA,
SSR history, scaling and UI/presentation work. Counts alone do not identify a fix.

Xcode's Dependencies view links the actual base-light pass to its chain. At the
base-light encoder creation API92171, Bound Resources shows HDR color0
`Alchemy world base-light accumulation (2)` with Clear/Store(32.92MiB), and
`main.gbuffer.depth` as depth and stencil with Load/Store(21.42MiB allocation).
The depth/stencil rows alias the same allocation; do not add them as separate memory.
The CLI identifies the same2592×1626RGBA16Float color andDepth32Float_Stencil8 target.

### Following Bandwidth Insights to actual resources

Xcode reports530.38MiB potential Bandwidth savings. These estimates are leads,
not measured traffic or independently additive allocations. Expanded findings:

| Apple finding | Actual capture drill-down | Consequence |
| --- | --- | --- |
| Spot-shadow(3):118.88MiB, two unused textures | Color0 is @tex2234, four-slice R32Float directional array,3472×2176, Private, Clear/Store. Depth is @tex11730, Memoryless Depth32Float, Clear/DontCare,0allocated bytes. | Two attachments do not mean two persistent stores. |
| Same directional array called unused | Later CB8/re0/draw0 fragment texture2 is the exact same @tex2234. Actual208/320-byte constants are light-map config[1,1,1,1] and shadow config[4,0,1,2]: enabled, four cascades, zero unbuilt mask. | A real binding and enabled consumer exist; per-pixel/cascade execution still determines actual sampling. Do not discard the output based only on the hint. |
| SMAA edge:42.84MiB, two unused resources | Depth/stencil alias @tex11742 / allocation9269213,2592×1626 D32FloatS8. Depth DontCare/DontCare; stencil Clear/Store. Weight pass binds that exact texture with stencil Load/Store and Equal/ref1 state. | The two21.42MiB rows alias one allocation. Stencil is a required downstream hardware-mask input. |

These are retained in private static-resource-check JSON/inline-constant exports,
using Apple gpudebug session86 after the failed Xcode profile. Static browsing
and captured attachment information work without completed performance profiling.
The ordinary SMAA test explicitly distinguishes edge RGB from the stencil mask;
removing the edge stencil store would break its supported contract.

### Concrete similar-attachment chain

CB8/re3 base light, re4 sky, re5 point lights and re6 projectors all write the
**same @tex2239 / allocation8980594**,2592×1626 RGBA16Float. Base is Clear/Store;
the next three are Load/Store. Base/sky bind G-buffer @tex2232 depth/stencil;
point/projector unbind it as an attachment and sample it instead. Neither additive
family samples accumulated HDR color. This establishes a concrete four-pass chain
relevant to the HUD warning; physical bandwidth and improvement remain unmeasured.

Source88446285 already contains renderMainLightingChain, with compatible point/
projector pipelines and state resets. Current control is
RenderMetalMainLightingRenderPass, default false/nonpersistent; main-view and
preflight guards also apply. It is the retained PPD308 implementation, not the
rejected PPD307 CPU-overlap experiment. Prior fixture parity/cost evidence does
not establish present whole-viewer benefit or authorize blind activation.

Next examine the actual chain's recorded CPU/GPU intervals and qualify the retained
implementation/contracts on current source before choosing any change. Keep shadow,
SMAA, light-map/SSAO production and later haze/history dependencies intact.

### Exact-ID timeline and current native qualification

A separate reproducible reducer reads four raw XML exports directly, joins exact
command-buffer/encoder IDs and retains all59complete main-lighting chains in the
5.510s common window. Verification exits0/2.086s. All3446CPU encoder IDs are unique;
matched GPU rows have zero frame/command-buffer mismatches. Other-view/probe base
passes are not pooled with the main chain. Seventy-one contained CPU frame-number
groups are not proof of complete presented frames.

| Pass | Median CPU encoder-open wall interval | Median fragment-active union |
| --- | ---: | ---: |
| Base light |41.041µs|4.873708ms|
| Sky |29.042µs|0.115333ms|
| Point lights |36.208µs|2.151542ms|
| Projectors |37.916µs|6.273667ms|

CPU chain envelope median215.458µs; three gap medians15.291/25.417/27.750µs.
Across177gaps,4.145248ms partitions4.141373msRunning and0.003875msInterrupted,
with0Blocked. Median fragment gap is0at each boundary; positive maxima are under
0.1ms. This does not show millisecond idle bubbles or CPU stalls between passes.
Load/store work may occur within active GPU intervals. The13.651001ms whole-chain
GPU-active union and20.099209ms envelope are not removable boundary cost, CPU time
or a display critical path.

Current-source canonical `build.sh build --target almetal_tests` exits0/96.914s.
Canonical two-suite CTest exits0/9.168s with Metal API and GPU Shader Validation
both1: main render-pass6126assertions/8cases and SMAA stencil2552/4. Main tests
retain exact serial color/depth/stencil/query equality, positive sky/point/projector
contribution, native-prefix cancellation/retry, cookies/shadows and physical census:
serial2/3/3/4→one encoder with unchanged actual draw and command counts.
Test executable SHAace897764fa443c09e489c5ba239e6b3ba823d2eba5024ce73f86e49b4538b10;
metallib remains175d. The tested renderer, pipeline and settings sources are
byte-identical between source88446285 and latest main e05edc92.

The existing opt-in native cost case exits0/2.001s,989assertions/1case, with
capture/HUD/API/GPU validation off. All176raw rows remain private:16cold,32warmup,
128measured rows /64paired measurements across8cells. This is a bounded component
check; it excludes scene gather/culling, publication, G-buffer/light-map production
and does not establish viewer FPS.

| Resolution | Point/projector lists | Owner CPU change | Exact command GPU change | Settled wall change |
| --- | --- | ---: | ---: | ---: |
|1920×1080|none|-17.20%|-14.37%|-5.85%|
|1920×1080|point|-30.28%|-5.40%|-24.91%|
|1920×1080|projector|-29.28%|-5.02%|+49.79%|
|1920×1080|both|-19.72%|-4.81%|+10.18%|
|2560×1440|none|-18.17%|-12.35%|-6.89%|
|2560×1440|point|-16.53%|-2.60%|+6.64%|
|2560×1440|projector|-18.66%|-4.62%|-20.19%|
|2560×1440|both|-37.30%|-1.64%|-25.56%|

GPU command medians and owner CPU medians improve in all8cells, but settled wall
medians worsen in3cells, including+49.79%. Preserve these adverse results. Native
parity plus component timing justifies one focused live Club comparison of the
existing selector; it does not select production behavior or establish overall gain.
No new broad scene matrix is assigned. Keep the same app, normal profile, fullscreen,
Midday and existing scene; vary only RenderMetalMainLightingRenderPass and restore
its original value afterward. Stay Club/no TP. The rejected fresh-subscription
candidate is excluded from that live comparison.

### Failed offline profile and recovery

Two3s samples of owned replay service13128, at00:48:56 and07:38:02UTC, show the
profiling coordinator and shader-sample streaming workers waiting in mapped-buffer
allocation/deallocation and condition variables. This supports a stalled profiler,
not viewer CPU cost, shader compilation or a proved renderer GPU fault. Apple
provides performance-state and concurrent/serial controls, but no verified remedy
for this stall was identified. A blind profile retry is not selected.

Xcode Stop GPU Workload times out; its main-thread sample is inside profiler
teardown. SIGTERM does not stop13128; targeted SIGKILL removes only that owned
service and kernel absence is verified. Xcode itself remains unresponsive to AX;
it is not force-quit because other workspaces may contain owner state. The saved
capture is preserved and a new scoped CLI session reaches Ready for static resource
analysis. PPD740 retains the incomplete attempt, receipts and recovery limits.

The owner's standing method is saved in [diagnostics](../../DIAGNOSTICS.md#owner-diagnostic-method--2026-12-02)
and the canonical/installed capture and viewer skills. Reuse these captures; any
new recording must fill a named gap found by the diagnostic chain.
