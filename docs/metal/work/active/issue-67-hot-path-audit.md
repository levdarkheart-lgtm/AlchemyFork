# Main-loop, submission and presentation overhead audit —16 December 2026

Owner request: check whether work added over time, including the rejected FPS
counter attempt, has accumulated on time-sensitive CPU paths. This is a source
and retained-evidence review, not a repair or new performance measurement.

## Scope and identity

- Main: `936b9a7715bd4599f0fb52e76552f95ec82240d9`.
- Reviewed issue branch: `codex/issue-67-ui-interpolation`,
  `3014b9f44a869e8b7c266ce441b5fd7d062385dc` before this documentation change.
- Running owner candidate:70098, product source `7284e5b517`, based on accepted
  70088/`72b73da9ab`. Subsequent branch changes before this review are documentation.
- Rejected70099 counter/metrics candidate: product source `c3d656e206`, preserved
  separately on the presentation-lock branch; excluded from70098.
- Apple M1Max, ARM64, macOS27.2.1. Main and issue worktrees were clean at entry.

Three independent read-only slices covered CPU idle/statistics, native binding
and UI replay, and presentation/counter callbacks. The integrator checked source
and history for the prioritized findings below. Line numbers refer to3014 unless
the70099 candidate is explicitly named. No app, settings, camera or source code
was changed. No new profiler, test host, GPU capture or build was run.

## Findings worth acting on

| Candidate | Active path and evidence | Recommendation and limit |
| --- | --- | --- |
| Diagnostic status text rebuilt every UI frame | `indra/llrender/llrender.cpp:1611–1676` obtains interpolation status under its counters mutex, appends several formatted strings and obtains deferred presentation statistics. The long blocks run whenever interpolation is requested, even with telemetry disabled. `pipeline.cpp:11548–11557` limits only subsequent logging to five seconds/state changes. Introduced by `83295e0b649`; expanded by `28c8ed743b1`, `a042ae12002`, `29951945374`, `9307700796` and the70088 lineage. Main has the earlier form;70098 has the expanded form. | First cleanup candidate: keep correctness state numeric and build diagnostic text only when consumed, at a bounded sampling interval or on state change. Current per-frame text can allocate and takes shared status locks. Its CPU duration is not measured. |
| Large synchronous normal-run logging burst | `pipeline.cpp:3055–3783` contains40 INFO call sites and nine explicit string-stream declarations, with some detailed timing sub-blocks separately gated. The main block runs every120 display frames in normal OFF and ON operation. It began in `ab98aae4a9d` and accumulated additional censuses. Shipped `app_settings/logcontrol.xml:6` defaults to always-flush. `llerror.cpp:160–172,1261–1273,1429–1470` formats and writes on the caller, with recorder locking and a stream flush for each file record under that default. | Move detailed routine censuses behind explicit diagnostics, aggregate and sample them less often, or send fixed records to the existing deferred sink. Preserve warnings/failures and lifecycle reporting. The block has conditional sites, so40 is a static site count, not an asserted number of emitted rows per burst. `gFrameCount` advances in display; this is not a120-idle-tick throttle. No disk-latency measurement was made. |
| Completion census polls a mutex on normal iterations for logging only | `alnativeframeplan.cpp:32–61`, called at `llappviewer.cpp:1559` and before ordinary probes at1723. It reads scheduler counters and calls `isSubmissionComplete`, which takes `completion_mutex` at `almetalframe.mm:349–364`. Production consumer search finds only the periodic logging block at `pipeline.cpp:3486`. Added by `2038c60c365` in November; present in main and70098. | Gate this observation with its diagnostic consumer or sample it at the logging cadence. Preserve actual completion retirement and admission policy. This is a CPU mutex acquisition, not an added GPU-completion wait; contention/duration is unknown. |
| Full idle updates repeated on interpolation service retries | `llappviewer.cpp:1688` calls `idle()` before the `!display_coalesced` graphics gate at1748. Consequently retries still run statistics5977, UI6016, object updates6062 and apparent-angle/texture-priority updates6180. `llviewerobjectlist.cpp:1014,1070,1081` copies the active list and makes traversal passes. The traversals are inherited, but their new retry frequency comes from `72b73da9ab`, after current main. | Larger scheduling candidate: separate lightweight input/network/reply/presentation servicing from expensive scene/object/LOD/layout updates, preserving elapsed-time simulation, damping, history and completion semantics. Never skip `idle()` wholesale. One retained ON window confirms repeated execution opportunities, but does not measure CPU time. |
| Resource ownership bookkeeping in ordinary encoding | Automatic device creation enables the resource plan at `almetaldevice.mm:676`. Changed bindings call `Command::use` at `almetalresourceplan.cpp:162–175`: registry mutex plus command-use map lookup/insertion; new entries can allocate. Render-pass setup copies attachment Views into a fresh vector at `almetalresource.mm:3333`; View copy/release locks alias accounting. Added in `a75ce98630d`, with use-map changes in `5d7dc120782`; same in main,70088 and70098. | Profile contention and allocation frequency, then remove redundant registrations or reuse storage within the existing owners. These contracts protect generations, writes and completion lifetime; blanket removal is unsafe. Buffer/texture `resourceView()` already returns a const reference, unchanged bindings return early, and repeated indexed reads have a cache hit before the mutex (`resourceplan.cpp:202–207`). This is not a claim of a View copy or lock on every draw. |
| UI replay captured before all no-generation decisions | `pipeline.cpp:11408` requests the journal from interpolation selection/startup readiness. Batches acquire exact leases at `llrender.cpp:2971` and copy descriptors; Bridge later rejects known pressure-skip/retained-redraw/no-motion cases at `almetalframeinterpolationbridge.cpp:206–232`. Added by `fd12d21370`/`de019be483`; replay by `f422b43403`. Only the accepted70098 UI repair adds this journal. | Avoid journal work for dispositions already known to be unable to generate, while keeping legitimate history ingestion. Do not remove leases from draws that can replay. Three journals each reserve4096 operations; recording within capacity does not allocate operation storage. Actual generated output repeats UI/HUD/depth draws and strong leases can require later backing rotation/full uploads (`llvertexbuffer.cpp:709–729`). Those are correctness costs of the accepted flicker repair, not removable diagnostic code. OFF does not acquire batch leases or replay UI. |

## Retained execution count, not a new CPU profile

The existing70098 owner log at10:33:21–10:33:31UTC, selected=1/ordinary=1,
reports admission totals21028→21182 and coalesced totals34906→35705. That is
154 graphics-admitted iterations and799 coalesced retries:953 total iterations,
6.19 per admission and83.8%coalesced. The source places full idle processing on
both populations. Admission is not a successful render or presentation, and this
count cannot establish milliseconds spent in object, UI or statistics work.

The raw lines remain private under the current owner-run receipt. Existing native
presentation failures and UI acceptance remain separate; this audit makes no new
whole-session or pacing pass claim.

## Additional, lower-priority review candidates

- `alnativeframeplan.cpp:71–139`: normal OFF/ON graphics-admitted iterations
  collect thread CPU clocks, a native allocation query and locked budget/resource
  counter snapshots. The usual scope path reads the CPU clock three times and
  takes the frame-budget mutex four times; enabled resource accounting adds a
  counter-snapshot lock. Added by `a69d6df872`/`4b178eb333`. Memory-budget fields
  are cached and resource statistics are O(1), not resource traversals. These
  values control admission and cannot simply be gated as diagnostics.
- `pipeline.cpp:13845–13888`: source-shadow census/timing is unconditional once
  an actual shadow view is captured. It reads the clock twice and updates
  diagnostic fields during preparation. Added by `4918fd7ce39`, already main.
  Separate optional timing/census collection from failure propagation and leases.
- `almetalsurface.mm:1304–1313`: after interpolation has created paired state,
  ordinary real-only presentation still queries Cocoa visibility and pumps
  retirement on every frame, even after the scheduling tail expires. The paired
  state persists. Added by `260dcfead02`/`273b6b9424d`, already main. Consider a
  fast path only after proving all owners, callbacks and timers are drained;
  this does not explain an observed persistent FPS loss by itself.
- `almetalframeinterpolationbridge.cpp:450–455`: an ON real-only packet without
  Consumers allocates an Observation; its callback takes the counters mutex also
  used by status/history. Added by `91eaf2a307`. These records separate late
  callback observation from heavyweight lease lifetime. Consider reuse only with
  the same late-callback/epoch contract.
- `almetalpipeline.mm:77,1147,1944`: nonempty encoder labels create native strings.
  Added by `d4bf657a13b`; per encoder, not per draw. Fixed native-label caching is
  reviewable, but there is no evidence this dominates.
- `pipeline.cpp:2932–2941,13891`: repeated source-cache budget application and
  trimming precede some eligibility checks. Added by `38732f4b25c`/`d5ae05f2ffe`.
  Steady-state checks are cheap; real eviction can release maps/resources and
  invoke publication callbacks. There is no unconditional full-cache traversal.
- `pipeline.cpp:1529–1553`: the optional SMAA sample-image route can stat its
  configured file at capture boundaries. It requires SMAA sample mode and a
  nonempty SamplePath. It is not evidence of ordinary Spatial75 filesystem work.

## What the rejected70099 counter attempt actually added

`bb67c17a15` added Surface presentation-metrics callbacks, including ordinary real
frames with interpolation OFF. They share a metrics mutex with main-thread
sampling; observation shifts/scans fixed sample storage. `62278ba9f6` added
rendered-frame accounting/UI, while `e38673908a` added snapshot/recording work:
snapshots can scan1024 entries, and the recording-disabled setter still takes the
mutex before returning. Enabled recording additionally drains bounded records.
The70099 references are `almetalsurface.mm:116–125,1453–1461`,
`almetalpresentationmetrics.h:127–143,177–193`, and `llrender.cpp:1898–1970`.

That is a real additional shared-lock/callback workload. The owner's heavier
controls are retained evidence, but no experiment isolated these changes as the
cause. All these expanded metrics changes are excluded from70098. They must not
be blamed for current70098 CPU work or silently restored by this audit.

## Important negative findings

- Quiet telemetry requires `ALCHEMY_METAL_DIAGNOSTIC_DIRECTORY`; normal disabled
  calls reduce to initialization/heartbeat checks and an atomic enabled check.
  Enabled producers use a bounded, lossy ring, not synchronous file writes;
  the writer owns file I/O. See `alquietdiagnostics.cpp:66–72`,
  `almetaldiagnostictelemetry.mm:127–163,548`.
- Detailed post-scene hashing is gated by command timing and sampled1/127 calls
  (`almetalworld.cpp:24779`), not an ordinary unconditional scene walk.
- Stage counters require an explicit timing window; command GPU timing defaults
  disabled. Render-info counting follows DebugShowRenderInfo. Current build-cache
  `AL_USE_TRACY` is OFF; profiler-zone macros are not evidence of active Tracy.
- The five-second frame-time vector sorting is inherited upstream
  (`1557443135`), although retries increase its input population. Capacity is
  retained after clear; it is not a new native renderer sort.
- No newly added CPU wait was found in the accepted UI replay change. Ordinary
  correctness waits, leases, transaction boundaries and GPU retirement are not
  classified as disposable diagnostics.

## Recommended sequence and validation boundary

First isolate optional work: defer interpolation text formatting, gate routine
resource/shadow censuses and completion polling, while retaining failures and
startup/Quit coverage. Then inspect retry scheduling and resource registration
with an external CPU profile/allocation observation of the same view. Keep input,
networking, main-thread completion dispatch and presentation servicing live.
Measure whether the saved CPU work improves frame cadence and controls; a GPU-bound
scene may show little FPS benefit even when CPU overhead falls.

No deletion or rewrite was performed, and this review predicts no FPS/ms gain.
A follow-up repair should retain the source/evidence distinctions above and the
existing build/render/lifetime gates. No code change, build or runtime test was
necessary for this source audit. Validation of the documentation uses harness and
diff check; main, PR132, release state and the owner's running settings stay unchanged.
