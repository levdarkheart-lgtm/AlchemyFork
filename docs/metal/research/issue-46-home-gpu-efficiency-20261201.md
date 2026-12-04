# Issue 46 — Apple GPU efficiency investigation, 2026-12-01

## Current disposition: qualification history retained

The fresh Home → Club → underwater exercise is collected and analyzed in the
[cross-scene findings](issue-46-cross-scene-gpu-efficiency-20261201.md). That report
owns the current measurements, CPU/GPU attribution and ranked follow-up program.
Its nine stationary windows and all motion/stop phases pass coverage; arrival/
loading is retained for Club and underwater, while fresh Home arrival is missing.

This file retains the earlier PID41621 Home qualification, source map, failed
recordings and PPD-738 crash. Those old timings are excluded from the fresh matrix.
The owner requires cross-scene evaluation before selecting optimizations; any
later gain needs unchanged quality and validation across all three workloads,
including motion and transitions. No production change or accepted gain is claimed.

Standing defaults: normal existing profile/login/cache, native fullscreen, Midday,
owner-prepared camera, and one HUD-visible configuration. No duplicate HUD-off
baseline or arbitrary trace file-size abort. Raw locations/accounts/captures remain
private; [the task ledger](../work/active/issue-46-apple-gpu-efficiency.md) records
all exact identities, failures and continuation. Issue46 remains open.

## Historical Home qualification: exact source, application and scene

- Built source `2521868948c34ceeabc6aee32a29540ba9f5ecf0` includes underwater PR 44.
  During the build, main advanced to `e05edc92b665ff324b98b33909491c35ae307173`.
  Its seven changed documentation/index files leave renderer, shader, build and
  dependency inputs equal to `2521868948c3`. Those main records were merged locally.
- Host: M1 Max, 64 GiB, MacBookPro18,2; macOS 27.2.1 (26B131), Xcode 27.2
  (27B52), AC power. Apple family 7 is supported; families 8/9 are not. No `pmset`
  thermal warning was observed; actual GPU frequency and thermal equivalence are
  unknown. The recommended working set of 55,662,788,608 bytes is a device limit,
  not free memory or utilization.
- Application: **26.4.0.69791**, `Alchemy GPU Audit.app`, in this worktree's
  `build-Darwin-ninja-os-arm64-development/newview/Release` directory.
  Executable SHA256: `aa7ad6c053469f7e7a1465090f9a05176eb32e539794d8fe81ff5615396786e7`.
  ARM64 UUID: `8FCFF4A0-5A05-3A4E-80E1-6D7A8A763CF0`.
  Metallib SHA256: `175d552758a470db07a7a68e8d4bbdb435de428b16e91f4033cda0558d2a29f9`.
  Doctor, build and application verification passed: 346 ARM64 components, no
  invalid slices, strict deep ad-hoc signature, native Metal and source checks.
  All 1,647 Release translation units used effective `-O3`. No matching dSYM exists.
- Measured PID **41621**, launched at **20:40:59.7962 UTC**, explicitly logged
  **OpenHTJ2K 0.27.0 as the sole pixel decoder**, with one caller per image.
  OpenJPEG 2.5.4 header parsing and encoding support is separate; no decode fallback.
- The measured session used the normal AlchemyNext profile, remembered login,
  preferences and cache, with no session/graphics overrides or credentials copied.
  Earlier isolated PID 39235 stayed at login and was closed; it supplies no Home
  evidence. Direct executable, open-profile and log evidence identify the normal
  session; isolated-only preflight was not claimed.
- The owner confirmed Home ready. Native fullscreen was observed. Midday was
  recorded as owner-prepared, not as an independently observed menu selection.
  The furnished scene includes a pool, vegetation and PBR surroundings. Exact
  rendered avatar/object counts remain unqualified. An older global-position
  mismatch is retained; no automatic location-check pass is fabricated.
- Mode 4 was **75% MetalFX Spatial: 2592 × 1626 → 3456 × 2168**. Far clip was
  112, shadow detail 2 and reflection-probe level 3. Main-lighting and small-tile
  diagnostic controls were 0: ordinary separate lighting encoders and automatic
  hardware tile sizing remained selected; this did not disable a visual feature.

## Historical observer configuration and collection

The owner rejected mandatory HUD-off/HUD-on dual baselines. All reported Home
windows used one HUD-visible configuration with `metalperftrace` supplying data.
Insights was enabled afterward; encoder GPU timing and HUD logging stayed off.
Capture was permitted by the environment, but **no GPU frame capture was taken**.
Apple HUD, metrics and capture interposition were loaded. Their overhead is unknown.

`metalperftrace setup --enable per-frame-metrics --pid 41621` exited 0 before
measurement. LEAP polling of 41 graphics controls plus 2 window assertions every
3 seconds remained active: a guarded pause attempt failed before signalling.
Do not claim the observer was paused. No builds ran during these windows.

The baseline requested **20:46:32.335555–20:51:02.335555 UTC**, three 90-second
phases. Collection exited 0 and saved a 22,459,774-byte `.atrc`. Direct overview
exported the raw `On-Glass Drawable Timeline`. A predeclared same-configuration P4
replaced the unqualified first phase without erasing it: **20:56:48.413383–
20:58:18.414767 UTC**, collection exit 0, 9,783,861 bytes. Raw timeline export
superseded the initial aggregate-only conclusion that percentiles were unavailable;
that earlier qualification remains part of the history.

For later runs, resolve the current process and new private output paths first.
The supported command syntax is:

```sh
/usr/bin/metalperftrace setup --enable per-frame-metrics --pid "$VIEWER_PID"
/usr/bin/metalperftrace collect \
  --start "@$WINDOW_START_UNIX" --end "@$WINDOW_END_UNIX" \
  --json "$PRIVATE_COLLECT_DIR"
/usr/bin/metalperftrace overview --json-include-timeline \
  --predicate "pid == $VIEWER_PID" "$TRACE_FILE" > "$PRIVATE_TIMELINE_JSON"
```

Ordinary `overview --json` contains aggregates. Use actual per-frame timeline
fields, qualified units, target layer, timestamps and coverage for percentiles.
These commands describe the interface; they do not attest a new collection.

## Historical presentation distributions and exclusions

These numbers qualify extraction from one Home session; they are not results for
the restarted matrix. The metric is
`On-Glass Drawable Timeline[].Duration MCT Seconds × 1000`: the OS-reported time
each drawable persists on glass. It is not new-world rendering frequency or
hardware occupancy. Select complete intervals wholly inside the requested UTC
window, with a conservative 1 ms endpoint margin for millisecond UTC precision.
R7 linear percentiles were independently checked against inclusive quantiles.

| Window, UTC | Intervals | p50 ms | p95 ms | p99 ms | Summed interval coverage |
| --- | ---: | ---: | ---: | ---: | ---: |
| P2, 20:48:02.335555–20:49:32.335555 | 1,630 | 54.1662 | 79.1661 | 83.3329 | 89.9161 s |
| P3, 20:49:32.335555–20:51:02.335555 | 1,650 | 54.1664 | 58.3331 | 70.8329 | 89.9120 s |
| P4, 20:56:48.413383–20:58:18.414767 | 1,628 | 54.1662 | 79.1662 | 87.4994 | 89.8994 s |

All 4,908 selected intervals are unique and disjoint. They are within-session
windows, not independent launches or a before/after comparison. Do not average
percentiles or infer improvement from P3's shorter tail. P3 retains one
MetalFX-disabled/zero-dimension metadata row at 20:50:51.706–20:50:51.765; it does
not prove the actual path changed. One further P3 endpoint interval was excluded
by the 1 ms guard. P4 has no invalid durations, overlaps, detaches, holds above
1 second or scaler anomalies; selected entries identify the expected Spatial
dimensions. Its final interval ends 43.767 ms before cutoff.

**P1 is unqualified as a steady-state replicate.** A 208.920-second held drawable
from 20:44:10.936 to 20:47:39.856 spans 67.520 seconds of P1. Another 9.492-second
hold occurs at 20:47:41.398–20:47:50.890. Only 220 complete ordinary intervals
remain, below 300. Preserve the holds and Apple's aggregate `Skipped`
classification. Their visibility, focus, instrument-startup or renderer cause is
unknown; do not call this a 209-second application freeze or a dropped-frame count.
It is not silently discarded as warmup.

Raw data and reductions under `home-normal-session-01/` include `baseline-trace/`,
`repeat-04-trace/`, `schema-analysis/overview.stdout`,
`schema-analysis/repeat-04-overview.json`,
`schema-analysis/home-planned-phases-2-3-on-glass-summary.json` and
`schema-analysis/home-repeat-04-on-glass-summary.json`.

## Historical coarse timing and memory limits

Whole one-second bins inside P2/P3 cover 88.892/88.989 seconds, with 1,614/1,633
presented entries and zero `Skipped` entries. These boundaries differ from raw
interval selection; use raw intervals for percentiles. Count-weighted aggregates:

| Metric | P2 | P3 | Meaning |
| --- | ---: | ---: | --- |
| Next-drawable wait | 0.00910 ms | 0.00793 ms | Acquisition only; not all admission or presentation waits. |
| On-GPU walltime | 80.58 ms | 100.28 ms | In-flight, overlapping envelope; not isolated execution or utilization. |
| CPU end-to-end walltime | 63.80 ms | 72.65 ms | Wall latency, not thread CPU work. |
| GPU done-to-completion | 7.16 ms | 10.24 ms | Completion-tail metric; not uniquely a viewer-wait cause. |

Do not add overlapping spans or infer a sole GPU bottleneck from these values.
Sampled physical footprint of about 14.7 GiB and Metal allocation of about 11.5 GiB
are not residency, pressure or leak proof. No optimization ranking follows from
these Home-only qualification values.

## Historical HUD observations and unranked source map

The following are retained leads, not optimization conclusions. Reassess them
against all workloads before prioritizing follow-up changes.

- HUD Insights reported **high numbers of render passes with similar attachments**.
  Exact texture identities/subresources, load/store actions and intervening reads,
  blits or compute must be mapped in a complete-display frame, including ordinary
  probes. Similar attachment descriptions do not establish waste or a safe merge.
- The HUD displayed **11 shader compilations totalling 47.47 ms**. Its accumulation
  scope is unknown. Join actual compilation/PSO/cache events to loading and frame
  timestamps before attributing steady-state stutter or median cost.
- CPU/GPU attribution remains unavailable: obtain positive target thread-state
  and command timeline coverage before ranking preparation, admission, shader
  execution or completion. Reuse bounded tools. Do not repeat rejected PPD-319
  cap3/early-adoption trials without new evidence.
- The HUD warned that absent `LSSupportsGameMode` will be required for future Game
  Mode eligibility; the plist confirms absence. It also displayed **Game Mode On**.
  This is a future compatibility lead, not a proved current eligibility failure
  or FPS cause.

Verified source locations refer to renderer source `2521868948`. Source eligibility
is not proof that a path executed in this session:

| Boundary | Ownership and attachment contract | Source |
| --- | --- | --- |
| Shadow/SSAO light map | RG8 clear/store; samples G-buffer, depth and shadows; SSAO adds two dependent passes. | `almetalworld.cpp:25058,25093,25173` |
| Main BASE | RGBA16F clear/store; borrowed G-buffer D32F/S8 load/store; samples probes/history. | `almetalworld.cpp:26831,26973,27098` |
| Sky | Reopens the same HDR and depth/stencil with load/store; conditional modern sky. | `pipeline.cpp:18494`; `almetalworld.cpp:28110` |
| Point/projector | Same HDR load/store, **no depth/stencil attachment**; samples G-buffer inputs; zero lights creates no encoder. | `almetalworld.cpp:12803,13146` |
| Forward opaque/alpha | Ownership transfer of composed target; HDR/depth load/store, stencil clear once; ordinary alpha shares the active encoder. | `pipeline.cpp:8975`; `almetalworld.cpp:20974,21378,22477` |
| Haze/water | Intervening depth snapshots; refraction may snapshot color; wave occlusion may compute before reopening. | `almetalworld.cpp:21681,21797,21909,22033` |
| Temporal water continuation | Copies water depth and renders separate depth/mask inputs before reopening; historical Home used Spatial. | `almetalworld.cpp:22404–22465` |

BASE-to-composed at `pipeline.cpp:18052–18055` is ownership transfer, **not an extra
composition copy/draw**. Probe views 2/3 conditionally fuse light-map and BASE on
Apple family ≥7 with matching inputs and no SSAO: RG8 memoryless clear/dont-care,
with final HDR stored (`almetalworld.cpp:26519,26868,26980`). Final color/depth have
later refraction, temporal, exposure and SSR consumers. Matching formats or labels
across probe faces do not identify the same texture. Haze labels may contain later
alpha draws. This map neither declares the renderer universally untiled nor proves
that its boundaries are unnecessary.

The main-lighting single-encoder diagnostic, default 0/nonpersistent, entered
`4da1017af8` and was integrated in `b86c91ac4f`. Small 16 × 16 hardware tiles,
also default 0/nonpersistent, entered `0ad5b408a8`. PPD-324 records an earlier manual
launch losing 19 overrides, so previous owner-tested sessions were not uniformly
OFF. Build 69264 used 16 × 16 tiles at Home/Club; component results did not establish
a matched whole-viewer benefit. Accepted convergence explicitly retained both
diagnostics. Do not blindly enable them in response to a HUD message. See the
[tile report](native-lighting-raster-tiles-20261118.md),
[69264 report](home-club-replay-checkpoint-69264-20261118.md) and
[convergence ledger](../work/active/production-convergence-20261121.md).

## Retained failed and unavailable attribution

- Qualification `metalperftrace collect --last 20s` saved a readable trace but hung
  and was stopped. Mixed login/loading at 20:43:03–20:43:23 is excluded. The listener
  stop guard first rejected a relative-path mismatch before mutation; safe owned
  stop completed at 20:52:35. Its closed JSON has 362 rows; the extra tail is excluded
  from the planned 20:51:02 cutoff.
- `sample 41621 3` exited 0 but yielded only five main-thread observations:
  G-buffer/capture interposition, haze copy and fragment-texture resource lookup.
  This is too sparse for percentages or hotspot attribution. No sampled wait does
  not mean no waits occurred.
- An Overview thread-state request failed before recording because the instrument
  was unavailable. A separate Overview recorder exited 0, saving 19,785,646 bytes
  over 3.778822 seconds, but Time Profiler and four GPU-schema exports contained
  **zero target rows**. Coverage **failed**; this does not establish zero work.
- Implicit `xctrace` `.atrc` import exceeded 20 seconds with debug-map errors. The
  import was terminated and stderr retained. Direct raw overview succeeded; no
  repeated large import is justified by this failure.
- Installed `gpudebug profile run` requires M3/A17+ and is unsupported on M1 Max.
  Static/replay inspection is separate from live profiling. Viewer `metal_gpu_ms`
  is an asynchronous completion-window sum, not GPU frame cost. HUD encoder timing
  conflicts with active sample buffers and stayed off. Main has no `presentedTime`
  hook.

## PPD-738: confirmed HUD-report-associated crash

After the timing windows, Insights was enabled/inspected and the HUD's **Generate
Performance Report → 5 Seconds** action was selected. Original PID 41621 crashed.
The copied IPS matches the executable UUID and launch time 20:40:59.7962 UTC;
crash capture is 21:01:05.1437 UTC and the report timestamp is 21:01:07 UTC.

The exception is **EXC_BAD_ACCESS / SIGSEGV / KERN_INVALID_ADDRESS at 0x20** on
`com.Metal.CompletionQueueDispatch`. The stack passes through Metal presentation,
`libMTLHud` (`HUDUIDrawFrames` / `HUDUIDownloadTexture`), metrics interposition and
`AGXFramebufferDriverConfig`.

This is a CPU-address crash in report-associated HUD/driver work. It does not
establish a GPU execution fault/hang, a sole Apple bug or an invalid viewer
descriptor. No viewer-owned function appears on the fault stack. Surface ARC
ownership, generation/device/presentation checks and `framebufferOnly=true` do
not validate the unknown HUD download texture. No speculative change to
framebuffer-only policy, ownership or synchronization is justified.
**Do not repeat this report-generation action during the rerun.** This does not
establish that ordinary HUD monitoring is unsafe.

`session-end-investigation/` retains the IPS, crash summary, original log and last
live controls. A bounded temporary-file search found no completed report candidate;
it does not prove that none exists elsewhere. Further crash attribution needs the
exact HUD download texture and render-pass attachments, including format, size,
device and lifetime; these are unavailable. Later PID 47003 at login is distinct;
its launch mechanism and ownership were not proved. UI work stopped at that point
to avoid an accidental relaunch or rebinding. No successful repair/retest occurred.

PPD-319 remains unresolved. Issue 43 / PPD-733 remains owner-parked; the earlier
PPD-736 follow-up was dismissed without a fix. Neither this qualification history
nor the full-matrix rerun resumes or closes those repairs.
