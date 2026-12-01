# Issue 46 — current-main Home Apple GPU audit

## Observation boundary

Baseline `2521868948c34ceeabc6aee32a29540ba9f5ecf0`, fetched 2026-12-01.
Home is the first requested scene. This report currently records source and
installed-tool capability; **no new Home runtime measurements yet**. The
[task ledger](../work/active/issue-46-apple-gpu-efficiency.md) owns execution.

## Qualified environment and available tools

Doctor exits 0 on M1 Max/64 GiB, macOS 27.2.1, Xcode 27.2. Metal Apple family 7
is supported, family 8/9 are not; unified memory and recommended working-set
55,662,788,608 bytes are device observations, not available-memory measurements.
Doctor retains SDK deprecation warnings for isLowPower/isRemovable.

| Tool/interface | Observed capability | Limit / next qualification |
| --- | --- | --- |
| `metalperftrace` | Installed collect/overview/listen/setup interfaces; local manual describes always-on per-layer system metrics | Export actual target layer and qualify full frame timeline, timestamps, units and missing data before percentiles. |
| Metal HUD | Installed manual recommends metalperftrace over deprecated MTL_HUD_LOG_* console logging | Record a consistent diagnostic configuration; keep encoder timing separate from active viewer counter sampling. |
| `gpudebug` 1.0 | Installed navigation/resource/pipeline interfaces | `profile run` requires M3/A17+; no new CLI profiling claim on M1 Max. Replay/static inspection is not live FPS. |
| `gpucapture` 2027.1.3 | Installed capture command | Actual capture support/history/coverage remains to qualify; PPD-736 retains post-capture freezes. |
| Instruments 27.2 | Game Performance Overview, Metal System Trace, Time Profiler and memory templates available | Template availability is not a successful recording. Detailed traces normally 2–5 seconds. |
| Current Overview helper | preflight exits 0; template SHA256 acb55044577f59565776ae995a12b6b7007f202587b5467e02914b78ae989938 | Actual retained CPU/GPU coverage must be checked on each recording. |

Apple's [Metal tools](https://developer.apple.com/metal/tools/) and
[WWDC26 performance workflow](https://developer.apple.com/videos/play/wwdc2026/388/)
also describe metalperftrace. Installed command help/manual is authoritative for
the command recipe used here. No newer-GPU capability is inferred for M1 Max.

## Metrics and current source contracts

- `almetalbenchmark.cpp` uses consecutive end-display steady-clock timestamps;
  process-static configuration is one-shot and frame-counted. Both frame and
  elapsed warmup gates must pass. It cannot rearm three duration windows.
- Quiet `FRAME` wraps the outer application iteration in `llappviewer.cpp`;
  it can qualify consecutive wall periods, state and dimensions. Its sink is
  bounded to 600 seconds from initialization and 64–256 MiB, with explicit loss.
- `native_exact` identifies the native drawable transaction, not actual on-glass
  timing or a uniquely new world image. Current main has no presentedTime hook.
- Completion-window `metal_gpu_ms`, command envelopes and submission durations
  are not interchangeable with whole-frame execution, hardware occupancy or
  presentation intervals. Overlapping stages cannot be added.
- Current stage timing uses counter sample buffers. HUD encoder timing must not
  be combined blindly with active viewer counter sampling.

## Existing implementation and historical controls

Current source implements and conditionally selects an Apple-family-7-capable probe-lighting fusion
path (`almetalworld.cpp`, supportsProbeLightingFusion/renderProbeLighting).
Probe views 2/3 with matching input contracts and no SSAO can use an RG8
memoryless visibility attachment with store-dont-care. Main and later consumers
have different lifetimes; a generic claim that all rendering is untiled is false.
Actual selection in this Home session remains unobserved.

### Existing switches and historical launch configuration

No renderer control was disabled for issue46. The single-lighting-encoder switch
entered default0/nonpersistent in4da1017af8, integrated b86c91ac4f on2026-11-16;
the16x16-raster switch entered default0/nonpersistent in0ad5b408a8 on2026-11-18.
OFF preserves complete lighting through separate encoders and automatic hardware
tile selection respectively; it does not disable lighting features or Apple TBDR.

Earlier owner-tested sessions did exercise these alternatives. PPD324 records
the manual69200 launch losing19earlier command-line overrides, including the
single lighting encoder. The69264 Home/Club checkpoint used main16x16 tiles.
Do not claim all previous accepted/tested launches used current defaults.
Component parity/cost evidence did not establish matched complete-viewer benefit.
The accepted2026-11-21 convergence ledger explicitly retains these diagnostics
based on live consumers/selection evidence; OFF alone does not mean abandoned.
The later reconstruction baseline explicitly keeps the combined encoder OFF.
Verify actual current settings/path before any recommendation or comparison;
do not resurrect the old override list, which also included since-retired controls.

References: PPD308/324, [original architecture qualification](../work/active/apple-first-architecture-status.md),
[raster-tile evidence](native-lighting-raster-tiles-20261118.md),
[69264 runtime](home-club-replay-checkpoint-69264-20261118.md),
[accepted cleanup disposition](../work/active/production-convergence-20261121.md).

Base lighting and forward/post/haze/water continuation boundaries contain
attachment loads/stores worth mapping to actual consumers. Their existence
does not establish waste, bandwidth limitation or safe pass merging.
Preserve normal `RenderMetalMainLightingRenderPass=0` and
`RenderMetalSmallLightingTiles=0` baseline controls; experiments are not selected
merely because their source exists.

PPD-319 retains historical Home decline/GPU-completion pressure and rejected
three-main-group/early-adoption experiments. Do not repeat them without new
evidence. Historical forward-alpha activity, shader spill results, captures and
review-branch diagnostics are not current-main cost measurements. A blank
compiler spill field remains unknown, not zero. Latest-main cleanup parks PPD733 and dismisses PPD736 without claiming repairs; no underwater follow-up is assigned.

## Questions for this Home run

1. What are settled wall/presentation cadence and their variability under the
   owner's current quality, and do they change as the scene finishes loading?
2. Does current Home cost concentrate in required main lighting/forward-alpha,
   other full-screen work, CPU preparation, or presentation/admission waits?
3. Which measured pass/resource relationships justify an Apple-specific follow-up,
   accounting for the probe tile path already selected in production?

Require runtime decoder/path/camera/settings/dimension gates and bounded actual
coverage before answering. Preserve warm-up, failures, exclusions and unknowns.
Use three 90-second settled windows with at least300valid frames each, explicitly
labelled within-session repetitions when adjacent. The planned415-control profile
has41live assertions; pause the owned three-second LEAP polling during measurement
and recheck afterward. Request `overview --json-include-timeline` with the exact
viewer PID/layer; aggregated `--json` alone cannot supply frame percentiles.

The owner requests HUD use and rejects mandatory HUD-off/HUD-on dual baselines.
Use one consistent HUD-visible Home baseline with metalperftrace as the routine
measurement source. Repeated steady-state windows use that same configuration;
no duplicate HUD-off baseline or tool-overhead study is required. Use Insights
for targeted diagnosis. Keep encoder timing and viewer counter sampling separate.
Initial capability discovery does not establish that Insights, full frame export
or any counter actually succeeded.
