# Issue 46 — Apple-guided render-pass investigation

**Stopped and reverted — owner direction, 2026-12-02.** The resumed investigation's changes are reverted. Earlier findings below are retained as history; the pending Xcode profile was cancelled after stalling, and no new Club viewer/selector trial was launched. Source checkout is clean at latest main. Raw evidence and reverted findings remain in private artifacts/Git history. Do not resume until the owner's clean restart.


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
  exit0,37.733s including startup/finalization. Actual stream coverage is under review;
  requested10s alone is not coverage proof. Exports exit0 for CPU samples, thread
  states, Metal application/GPU intervals, encoder lists, frame assignments and display swaps.
- `gpucapture start --pid 9860 --boundary 3 --count 1 --output <frame.gputrace>`:
  exit0,27.099s. Actual collector reports1/1CAMetalDrawable,168304/168304resources
  and25278MiBdownloaded GPU data. No arbitrary file-size cap is imposed.
- Apple gpudebug static inspection reports13command buffers,45encoders,
 14336draw calls and2dispatches. Deduplicated encoder enumeration totals45.
  The helper's `go` command also lists children; duplicate listings are not extra passes.
- Xcode opens this exact frame with **Profile after replay** checked. Replay starts
  and GPU profiling runs in the background. Summary confirms38render,2compute and
 5blit encoders. Completed Performance/Insights results are still pending; no replay
  timing or performance improvement is claimed yet.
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

Next use the completed Xcode profile/Insights to rank relevant costs, then compare
the sequential lighting passes' actual attachment identities/actions and resource
dependencies, followed by their source ownership. Check whether a boundary is
required for a read/copy/history/visibility effect before considering fusion or
attachment mapping. No merge is declared safe from matching labels or counts.

The owner's standing method is saved in [diagnostics](../../DIAGNOSTICS.md#owner-diagnostic-method--2026-12-02)
and the canonical/installed capture and viewer skills. Reuse these captures; any
new recording must fill a named gap found by the diagnostic chain.
