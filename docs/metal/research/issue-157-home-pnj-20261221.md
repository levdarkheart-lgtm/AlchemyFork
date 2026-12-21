# Home PNJ decoder comparison — 21 December 2026

**pnj2k reduces mean admitted decode-call wall time by about46% in this Home
workload. It does not show a resolved improvement in the final loading tail.**
Displayed FPS/fullscreen performance and visible completion remain unmeasured:
the Mac was locked. No renderer or upload-budget change was made.

## Executable and method

Owner explicitly authorizes autonomous remembered login at Home and measurement.
Build70235/sourceca6b166e379efdedf763974dc73737a16265176d is the same executable in
all arms, SHA256aef0d44e636c8a353676aec532a3ff6528d7b444edf18b2d660f841d2c859e09.
PNJ source79ea20a8f5e14b0086538a2f9615972b3724b388, floating-point, one caller per
image; OpenHT is the installed0.27.0 reference. Host is M1Max/64GB/macOS27.3.

The existing login-screen session was closed normally after exact PID/start/path
verification. A PNJ Home warm-up precedes OpenHT A→PNJ B→OpenHT C. Before each
measured run, with the viewer closed, both active raw-preview files are moved to
private backups. Compressed cache data is retained and warmed. This avoids a
warm PNJ preview file versus a cold legacy file, since PNJ startup otherwise
archives the latter. Nothing is deleted. Runs restart the same app with the
normal profile, temporary decoder/interpolation controls, remembered credentials
inside the viewer and the private authorized Home URL. No credentials enter
scripts/argv, no chat messages are sent, and no camera pose/avatars are recorded.

Supported LEAP startup/login APIs handle the remembered-login panel and report
STATE_STARTED; Home is confirmed privately using the region handle already
matched to the authorized Home destination. This uses no OS mouse/keyboard
automation or lock bypass. Native fullscreen has no supported app-native API
here, and FullScreen at macOS creation is explicitly ignored in source. The UI
root is maximized1728x958logical pixels in all measured arms. These are not
asserted physical drawable dimensions or a fullscreen measurement.

All arms report selected resolution4(75%MetalFX Spatial), automatic EDR1,
High shadow2, far clip160 and interpolationOFF. Effective reconstruction/HDR and
visible output are not independently proved while locked. The same supported
Midday callback is requested after STATE_STARTED; active environment readback is
not available, so it remains requested rather than verified. No builds, tests,
GPU captures, validation layers or CPU profilers run during the comparison.
The existing INFO counters and a low-frequency controller/watch are used; no
new frame-loop instrumentation is added.

## Fixed arrival-window observations

Use the first90seconds near the arrival marker with exact counter sample
endpoints/line numbers retained privately. The cumulative-counter cohorts can
straddle arrival by one sample interval; they are not scene-owned assets or
exact90-second service populations. Decode rows occur about5seconds apart,
publication rows about10seconds apart. All parsed conservation/monotonicity
checks pass. Actual processes remain longer than the chosen window, including
idle collection/cleanup; whole process lifetimes are not substituted for it.

| Metric | OpenHT A | PNJ B | OpenHT C |
| --- | ---: | ---: | ---: |
| Completed decode calls in arrival cohort | 11,303 | 11,533 | 11,382 |
| Mean decode-call wall | 8.68ms | **4.90ms** | 9.36ms |
| Mean admission wait | 1,339ms | **271ms** | 1,808ms |
| Raw publication work | 4,174.9MiB | 4,336.9MiB | 4,684.9MiB |
| Peak sampled decode waiting | 1,637 | 1,083 | 1,949 |
| Peak sampled ready/create pending | 3,486 | 3,770 | 3,335 |
| First sampled quiet tail starts after arrival | 34s | 33s | 35s |

Against the midpoint of the two reference per-call means, PNJ uses45.68% less
wall time and has82.81% less admission waiting. Reference per-call drift is7.9%.
The result is approximate: workloads are not identical, and raw publication work
in C is12.2% higher than A. PNJ raw work is2.1% below the reference midpoint.
Raw publication bytes are not compressed input bytes or an exact pixel-normalizer
for each decode call. These are elapsed call times, including allocation/copying
and scheduling effects, not sampled thread CPU time or a direct CPU-usage saving.

Including startup through arrival+90 gives8.10/4.57/8.71ms per call and
12,317/12,374/12,486calls; the resulting45.62% reduction agrees with the arrival
cohort and the earlier identical-input standalone44–47% result. Do not interpret
the sum of worker wall times as whole-scene elapsed time.

## What did not improve, and what remains unknown

The first sampled interval with decode waiting0/active0 and create/downscale
pending0 begins at34/33/35seconds. A20-second quiet span is confirmed at
55/56/59seconds. A1–2second spread is below the publication sampling resolution;
there is no resolved loading-tail win here. Quiet queues do not establish that
all HTTP requests or visible textures are complete. All arms log10texture403
outcomes and no observed decode-failure/ERROR/FATAL markers. No sampled
decoded-ahead, general memory or thermal clamp is observed; adaptive worker
limits and workload differences remain in the private data.

Downstream pacing is plausible. For example, PNJ has996create-pending images at
+23seconds even though the latest decode sample five seconds earlier is idle.
Source budgets default to16uploads/32MiB per frame and32uploads/64MiB inflight;
FIFO denial, the main update budget and GPU completion can all hold publication.
Normal INFO logs do not expose the particular upload denial/quota counter, and
no optional NativeFramePlan rows were emitted. The data therefore does not prove
that the16-image cap is the cause. No quota was raised and no follow-on renderer
experiment was started.

The grounded conclusion is a real reduction in decoder-call cost and queueing
under an actual Home workload, with no established faster final scene completion
or settled/displayed FPS gain. The owner still needs to judge partial-preview
appearance; incomplete-input reconstruction differs between decoders as recorded
in the standalone report. A fullscreen/unlocked display comparison is a separate
remaining boundary, not a result inferred from these locked-window observations.

## Retained evidence and handoff

Private root: ~/.codex/private/alchemy/issue-157-home-20261221. It retains
controller/source and offline control, launch/PID/source receipts, continuous
per-arm watches/raw logs through safeQuit, observations, raw-preview backups,
analyze_live.py, numeric live-analysis.json/live-table.md and upload-limit-audit.json.
Each arm's actual decoder is positively logged. Exact sample endpoints, guard
checks, counter populations and unavailable evidence are preserved; raw owner
locations/account/asset data are not published.

After C, the measured PNJ UUID-tagged preview cache is restored for owner use;
legacy/raw backups remain retained. The review app is returned to its normal
profile login screen with PNJ selected, automatic login temporarily disabled and
continuous watch. No visual login claim while locked, no owner renderer settings
are replaced, and no source push/PR/main merge/release is authorized by this test.
Main remains unchanged by this work. PPD864 cache accounting is still unfixed.
