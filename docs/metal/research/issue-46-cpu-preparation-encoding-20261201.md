# Issue 46, Task 1 — CPU preparation and encoding findings

## Disposition

Task 1 is active across **Home, Club and underwater**. This checkpoint reuses the
completed fresh PID 50813 recordings; no viewer is relaunched and no production
source is changed. The [task ledger](../work/active/issue-46-task-1-cpu-encoding.md)
owns progress and acceptance. Findings are pushed on the issue branch by owner direction.

Reviewed head `f9d2588e84fa13d148970b71a39fcb726d5a8f60` has the same `indra` tree
`d87cd79c3fd57c951e01a85609e3a82e40ba0e39` as measured source
`2521868948c34ceeabc6aee32a29540ba9f5ecf0` and current main. Build, sole OpenHTJ2K,
normal profile, fullscreen/Midday/HUD and graphics identities remain those of the
[cross-scene baseline](issue-46-cross-scene-gpu-efficiency-20261201.md).

## Exclusive CPU observations

The earlier inclusive categories overlap. This reduction assigns every main-thread
sample once, using the nearest specific source owner from leaf toward caller,
with explicit wait/kernel boundaries first. Actual vendor encoding requires an
encoder/draw context; ambiguous dispatch, wrapper work and interposition are not
automatically attributed to a Metal API. Five typed-template/direct-owner disagreements
remain ambiguous in other (Home 2, Club 2, underwater 1).

| Exclusive main-thread category | Home | Club | Underwater |
| --- | ---: | ---: | ---: |
| Scene/shadow preparation and rebuilding | 130 | 157 | 172 |
| Native dependencies and publication | 159 | 225 | 35 |
| Resource planning | 67 | 54 | 85 |
| Actual Metal API / driver encoding | 65 | 44 | 100 |
| Waits and other/unknown work | 250 | 172 | 274 |
| Total observations | 671 | 652 | 666 |

Every row and reported integer sample weight is conserved. These are **sample
observations**, not call counts, measured CPU milliseconds, scheduler partitions or
per-frame budgets. All exported thread states say Running, including wait primitives.
Short clips locate work; they cannot establish an all-session critical path.

Within dependency/publication, exclusive Signal/topology observations are 11/148/7.
Other publication/material/working-set/lease operations remain present outside
that subtype. Nearest-owner Capture/HUD interposition is 139/77/143, retained within
other; inclusive interposition ancestry does not isolate its added overhead.
Preparation, resource planning and actual vendor encoding remain common to all
three workloads. Club subscription maintenance is a distinct amplification.

## Actual dependency counters during stationary interiors

Existing normal-session logs already contain cumulative topology counters. Interior
differences below are actual counter deltas, not extrapolated sample counts. The
intervals are comparable stationary interiors, not identical durations or per-frame
normalization; failures remain zero. UTC bounds are from the observed log rows.

| Scene / interior | Seconds | Refreshes | Topology reuses | New relays | Actual subscriptions |
| --- | ---: | ---: | ---: | ---: | ---: |
| Home 21:30:35–21:34:55 | 260 | 9,322 | 1,633 | 7,689 | 42,979 |
| Club 21:47:17–21:51:34 | 257 | 162,837 | 37,132 | 125,705 | 657,169 |
| Underwater 21:58:25–22:02:53 | 268 | 11,617 | 120 | 11,497 | 58,724 |

Subscriptions occur in all scenes: approximately 165.3/s, 2,557.1/s and 219.1/s.
These are requests to actual subscription routines, not necessarily duplicate
registrations. Existing counters do not distinguish new LLDrawInfo identities,
changed dependency topology, source-content invalidation or observer fanout.
Do not remove invalidation merely because these counts are large.

## CPU-side encoder intervals already retained

All five existing short GPU traces contain positive target-owned CPU Encoding
intervals. Direct PID/command/encoder joins retain 2,274 Home, 1,329 Club loading,
766 Club post-motion, 5,000 underwater loading and 4,350 underwater post-motion
encoder rows. Every encoder matches its application-interval row and target command
label; no cross-process numeric-ID inference is needed. Main thread is independently
identified as TID 403286. HUD draw/blit commands are separated by their explicit labels.

Representative **per-encoder CPU-open wall-span medians**, not GPU execution:

| Main-thread encoder | Home | Club post-motion | Underwater post-motion |
| --- | ---: | ---: | ---: |
| Streamed direct spot-shadow | 0.7090 ms (244) | 4.0750 ms (57) | 0.2479 ms (422) |
| Main G-buffer | 4.3901 ms (33) | 6.1497 ms (9) | 1.7129 ms (82) |
| Production UI | 1.4082 ms (33) | 5.7252 ms (9) | 1.4376 ms (76) |

Parent command Encoding intervals contain child encoder intervals; they must not
be added. MetalFx Encode rows are a separate family (33/9/82 in these clips), not
discarded invalid intervals. Encoder-open spans include scene preparation, driver
work, interposition and possible waits. They do not measure API-only CPU time or
reconstruct the HUD's 62.92% window. Long spans and uneven clip cadence remain in
the reductions; they are not performance qualification or a before/after result.

## Source-proved mechanisms and missing attribution

- `LLDrawInfo::observeMetalSourceDependencies` skips matching state revisions.
  Refresh reuses matching ordered topology; relays deduplicate repeated Signal
  identities. This is not a missing-dedup repair. Distinguish content revision,
  topology and draw lifetime before avoiding walks.
- `Signal::observe` first prunes the original observer list and then searches
  surviving owners. An unsuccessful lookup traverses the surviving entries again.
  A fused walk was a bounded
  **private component experiment**, preserving eager cleanup even on duplicate
  subscriptions and no compaction during notification. Actual fanout and live FPS
  benefit are unknown; synthetic fanout must be labelled and adverse cases retained.
- `setFragmentTextureLinear` resolves `nativeLinearHandle()` before checking its
  binding cache. Formats needing a linear view take the view mutex even after the
  view exists. The operation is source-proved; frequency, contention and material
  cost in these scenes are unknown.
- Resource-plan `Command::use()` locks the registry and attempts insertion even
  for already-recorded generations on changed bindings. Existing statistics count
  distinct resources, not total use requests or lock time. Preserve generation,
  read/write and retirement contracts; this is required ownership work until a
  safe narrower path is demonstrated.

Several apparent targets already have optimizations: per-encoder native binding
caches and offset-only buffer updates, sealed-pointer material matching, adjacent
G-buffer constant reuse and forward probe data published once per invocation.
`setMaterialSampling` runs at encoder initialization/restart, not per draw. Do not
add duplicates or revive previous rejected experiments.

Source owners at the reviewed revision: `llcommon/alnativepublication.cpp:61–98`,
`newview/llspatialpartition.cpp:3895–3923`,
`newview/llspatialpartition_native_dependencies.inl:137–156`,
`almetal/almetalpipeline.mm:1396–1451`, `almetal/almetalresource.mm:1471–1504`,
`almetal/almetalresourceplan.cpp:162–198`, and `almetal/almetalworld.cpp:10807–10816,
11862–11895,21412–21423`. These are repository-relative under `indra/`, not raw trace
symbols promoted to an unproved per-frame cause.

## Additional AI proposal: considered as a view

Owner supplies another AI strategy and explicitly asks that it be treated only as
that model's view. Its useful suggestions fit the existing work: distinguish
content and topology changes, avoid unnecessary work before a broad API migration,
compare absolute common costs across workloads, and retain known production caches
and historical negative experiments. They do not replace the three tracked tasks.

Underwater is lighter in the observed matrix, not an isolated fixed-overhead
measurement; subtracting its costs from Home/Club is invalid. The actual Club avatar
count remains unknown. The roughly fourfold BASE median difference is unequal-clip
attribution, not a controlled shader regression or promised optimization. Existing
tile diagnostics require selection/consumer proof, not automatic activation.
No new six-part rewrite or production change is authorized by the proposal itself.

## Bounded observer-list experiment: rejected

Both the shipping baseline and private manual single-pass variant pass 147
assertions in 14 cases: the existing 11 native-publication cases plus expired
prefix/suffix eager cleanup, same-owner/different-address aliases, and nested
notification mutation/order. Sources use the exact existing Release translation-unit
arguments with separate private objects; build outputs and production files are untouched.
Independent review finds no semantic blocker. Allocation-failure behavior is source
reviewed, without a new explicit fault-injection test.

A short synthetic component test uses 8/64/512 live observers, duplicate-first,
duplicate-last, expired-duplicate and new-observer-churn cases. It retains two
counterbalanced ABBA/BAAB blocks, warmups, all observations and adverse pairs.
These are synthetic observer fanouts, not inferred from live subscription rates.

The manual variant is **rejected**: paired block ratios for duplicate-first at
64/512 observers are 1.351/1.344 (slower in both blocks), despite improvements for
some late-match/churn cases. A single standard-library `remove_if` alternate also
passes the semantic tests but supplies no stable general improvement. Its wall
timings are additionally confounded by an independently running preview viewer;
thread CPU results remain mixed. No repeat run or production promotion follows.

This establishes that fewer source-level loops alone do not justify a renderer
change. It does not show that the live observer system is efficient or explain
the measured frame cost. Keep both rejected variants and raw component receipts
in private evidence; production `Signal::observe` remains unchanged.

## Evidence and executable next step

Private root: `artifacts/metal/issue-46-rerun/session-01/`.
`task-1-cpu-attribution/` retains the reproducible classifier, per-row decisions,
integer weights and sensitivity results. `task-1-encoding-intervals/` retains the
CPU-open interval reducer, exact XML hashes, all-thread summaries and CSV.
`task-1-signal-experiment/` owns any private candidate experiment and adverse results.
Original traces and every failed recording remain retained and unuploaded.

The next source investigation is separating dependency-topology refresh from
content publication, using existing revision/layout guards and the actual Club
subscription path. Preserve backing replacement and new-producer notifications;
state revision alone cannot be replaced with a layout-only guard without proving
every topology-changing producer path. Existing telemetry covers command
create/commit/wait boundaries, not the full inner preparation/API split. If that
specific distinction remains unresolved, add narrow aggregate cause/request counters
and perform a targeted diagnostic interval, rather than another general scene run.
No production source change, live paired rerun, owner acceptance, FPS gain or
completed Task 1 is claimed at this checkpoint.

## Source drill-down: concrete guard counterexample and next question

`LLFetchedGLTFMaterial::setRenderTextures()` (`llfetchedgltfmaterial.cpp:283–295`)
can replace fetched/baked image pointers while retaining the same LLDrawInfo layout
revision and material pointer. It emits the generic material notification. The
current refresh discovers the replacement images' Signals; skipping that walk by
draw layout alone would miss subsequent replacement-image publication. Bake-change
callers, local texture replacement and terrain/import material writers supply real
producer paths for this case. Existing typed-facade replacement coverage is retained.
This is a source contract counterexample, not a proved cause of the Club's cost.

A separate group-metadata refresh-reuse idea is not a measured priority: all 524
retained producer-preparation log rows report cumulative `refreshed=0`. Optimizing
that explicit stale-row refresh path would not address the observed run.

The remaining specific question is **why existing draw dependency refresh runs**:
first initialization, explicit draw invalidation (the existing zero dependency
latch), or a changed publication revision with a valid latch; and whether that
check reuses topology or constructs a relay for a different State/ordered topology.
Prepare temporary owner counters appended to the existing five-second log, with
tests for classification and unchanged exception/reentrant semantics. This is a
local diagnostic candidate, not an installed optimization. A short targeted interval
can resolve this question without repeating the general performance matrix.

## Targeted cause diagnostic and local candidate

Temporary diagnostic source `e6a1dc85279fcaf44abaf9fc5ce2f268e220382d`
produces GPU Audit 26.4.0.69799. Doctor, canonical configure/build,
`llrender_tests/alpipeline_buffer_publication_metal_test`, the direct topology
subset (494 assertions / 11 cases), ARM64/source/OpenHTJ2K/signature checks pass.
A private simplified counter fixture failed two expectations because it used
different white/image Signal identities from the canonical fixture. That failed
mock is retained and excluded; the real canonical fixture supplies the passing proof.

The diagnostic app logs sole OpenHTJ2K 0.27.0 decoding in the normal profile.
The owner moves inside Club during the session. Both short observations use
native fullscreen, actively applied Midday and visible HUD/Insights; encoder
timing remains off. No camera position or avatar count is recorded. No new trace,
HUD performance-report request or general scene baseline is collected.

| Counter delta | Club entrance, 29 log seconds | Club interior, 30 log seconds |
| --- | ---: | ---: |
| Refresh entries | 36,298 | 25,585 |
| Initial owner entries / no previous relay | 23,236 | 18,612 |
| Existing-owner revision entries / topology reuses | 13,062 | 6,973 |
| Explicit zero-latch entries | 0 | 0 |
| Different State / changed ordered topology / failures | 0 / 0 / 0 | 0 / 0 / 0 |
| Actual subscription calls | 128,881 | 95,683 |

All classification sums conserve their totals and all deltas are nonnegative.
Entrance snapshots are 23:26:26–23:26:55 UTC; interior snapshots are
23:29:00–23:29:30 UTC on 2026-12-01. The interior collector was armed at 23:29:10;
its starting periodic snapshot can include the movement boundary. These are
aggregate log observations, not exact per-frame timing or a controlled before/after.

Observed subscription calls install initial relays. Publication-revision checks
reuse the exact existing topology. This rules out changed topology as the observed
source of new subscriptions in these windows. It does not explain why each draw
record is newly encountered or prove that creating those records is unnecessary.
Keep the existing source-revision and exact-topology guards.

Local candidate `88446285da` on `codex/issue-46-task-1-fresh-subscriptions` adds
`Signal::observeFresh()` at the production builder's fresh-relay call site. The
relay has just been allocated, has not escaped, and `remember()` already admits
only the first occurrence of each Signal. Searching that Signal for the same
shared owner cannot find a match. Release omits that search; debug assertions
check the precondition. Ordinary `observe()` remains unchanged for reused owners.
Expired weak-owner cleanup, notification order/depth, weak ownership, failure
cleanup and reentrant publication handling are preserved.

Both Release and assertions-enabled focused CPU suites pass 160 assertions in
16 cases, including eager weak-control-block cleanup and registration during a
notification. Canonical candidate qualification below passes; runtime comparison
is pending. The candidate is local and unaccepted; no viewer FPS gain,
warning disappearance or Task 1 completion is claimed. Temporary cause counters
are diagnostic evidence and need removal before final production publication.

This candidate concerns CPU dependency preparation. **It does not change render
passes or address the HUD similar-attachment warning**; that remains
[Task 2](../work/active/issue-46-task-2-render-passes.md). Runtime shader/cache
work remains Task 3. Shared warning visibility is not proof of a shared cause.

### Canonical candidate qualification

Exact source `88446285da2bf7a3ec0dcb87d7b020c40aaf06b4` produces the separate
**Alchemy CPU Candidate 26.4.0.69800** app. The existing Club69799 executable
remains byte-identical and running; no candidate app is launched at this checkpoint.

- `tools/metal/doctor.sh`: exit0.
- Canonical configure with channel `Alchemy CPU Candidate`, qualified dependency
  directory, `AL_VCPKG_INSTALL=OFF` and `AL_BUILD_TESTS=ON`: exit0.
- `AL_METAL_JOBS=8 tools/metal/build.sh build --target alchemy-bin llcommon_tests llrender_tests`:
  exit0,839.679s. The channel change rebuilds1225steps; it is not a new measurement run.
- `tools/metal/build.sh test -R '^(llcommon_tests/alnativepublication_test|llrender_tests/alpipeline_buffer_publication_metal_test)$'`
  with `MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=0`: exit0,2/2tests,21.72CTest seconds.
- Direct `[pipeline-dependency-topology]` subset: exit0,494assertions/11cases.
- `tools/metal/verify_app.sh <candidate>`: exit0,346ARM64 components/0invalid.
  Static embedded-source, owned native imports, OpenHTJ2K archive/license and strict
  deep ad-hoc signature checks pass. Candidate runtime decoder/frames remain untested.

Executable SHA256 `4018162effcc0bdaa97145798cb2e012234fda0ce6e088e06dbad3310683537c`;
ARM64 UUID `4986540C-E48D-3AD0-BB2E-C7F93674D80A`. Built-in metallib remains
`175d552758a470db07a7a68e8d4bbdb435de428b16e91f4033cda0558d2a29f9`.
Private `task-1-fresh-subscriptions/` retains exact commands, logs, source hashes,
semantic tests, static checks and the bounded component observations.

One short component experiment compares generic registration and fresh registration
with one expired owner between calls, in ABBA and BAAB orders. Compilation finishes
before it runs; the ordinary Club viewer and other host processes remain active.
All120rows (24warmups/96measured) are retained. The observer fanouts are synthetic,
not inferred from avatar counts or live Signal sizes.

| Synthetic live observer fanout | Fresh/generic median thread CPU, ABBA | BAAB |
| --- | ---: | ---: |
| 8 | 0.889 | 0.885 |
| 64 | 0.723 | 0.738 |
| 512 | 0.599 | 0.592 |

Both orders favor the fresh path for this operation. This supports the bounded
candidate; it does not measure total dependency preparation, frame CPU cost,
GPU occupancy, viewer FPS or the benefit in any scene. Do not extrapolate these
ratios to the renderer. Next qualify the candidate's live behavior and cost across
the three workloads at unchanged quality, with no general baseline restart.

## Saved-profile login qualification

`--autologin` and `--url` are real command-line options. With the saved profile,
two startup attempts remain at `STATE_LOGIN_WAIT` despite parsed AutoLogin=true;
an earlier manual connection also uses the last location instead of the requested
one. PPD-739 records the reproduced setup symptom, with cause unqualified.

The successful diagnostic launch uses existing LEAP APIs at the login screen:
set the supplied destination through `LLAgent.requestTeleport`, whose pre-login
branch calls `LLPanelLogin::setLocation`, then invoke `LLPanelLogin.onClickConnect`.
This enters Club directly from login using the existing remembered credentials;
it is not a post-login teleport or a fix to native automatic startup. No credentials
are read or copied. Private receipts retain failed attempts and the successful
PID 81486/source/executable/decoder join. No login production change is proposed.

## Live Club candidate checkpoint — 2026-12-02

CPU Candidate69800/source884 runs as PID2982 in the normal profile. Kernel path,
executable hash and actual startup OpenHTJ2K0.27.0 pixel-decoder markers match.
Native fullscreen3456×2168, Spatial2592×1626, HUD/Insights and actively applied
Midday are observed. Club loading, avatar/material updates and motion/stop execute
without recorded dependency-refresh failures. This is a functional observation,
not owner visual acceptance or a performance comparison. The render-pass warning
remains visible, as expected from this CPU-only change.

At the owner's request, the same actual subscription counter is read over
00:02:52–00:03:22UTC:98180calls/30s = **3272.7calls/s**,18582relay completions,
5739topology reuses and0failures. The recent pre-change interior window was
95683/30 =3189.4calls/s; the original longer Club capture was≈2557.1calls/s.
**No call-rate reduction is demonstrated.** The selected change removes a scan
inside registration; it does not eliminate registrations. These live windows have
different workload populations and cannot establish a regression or gain.

A targeted five-second Time Profiler capture completes/export exits0; actual
main-sample span is5.650000875s,6859target/1130main observations. The same exclusive
classifier assigns335scene/shadow preparation,200native publication,119resource
planning,102actual driver encoding and374waits/other. Dependency/topology accounts
for36/1130observations(3.2%), versus148/652(22.7%) in the historical Club clip.
Fresh-registration/prune context appears in19observations; those inclusive contexts
overlap and must not be added. Different live windows and sample weights do not
prove lower total CPU, exact function CPU time or a per-frame improvement.

A direct CPU/frame comparison is now being prepared in Club. The first candidate
window uses a read-only debugger observation of the source-verified U32gFrameCount
and cumulative whole-process CPU time:509application display frames/45.117s,
63.62CPU seconds,124.99CPU ms/application frame. This sums viewer worker threads,
excludes media child processes and is not GPU time or guaranteed fresh-world FPS.
Debugger detaches successfully, without writing target memory. The pre-change
control and return candidate window remain pending; this first value is not a win.

Owner directs **stay in Club; do not teleport**. The navigation helper is stopped,
no teleport is completed, and Home/underwater candidate checks remain unperformed.
Comparison reconnects use Last Location and a connection-only helper; no navigation
operation is sent. No camera position or avatar count is recorded. Private runtime
receipts, current counter window, CPU trace/exports and row assignments are retained
under `task-1-fresh-subscriptions/runtime-01/` and are not uploaded.

### Completed Club control comparison: candidate not promoted

| Window | Application display frames | Window seconds | Whole-process CPU ms/display frame | Application display frames/s |
| --- | ---: | ---: | ---: | ---: |
| Fresh B1, long-running session | 509 | 45.117 | 124.99 | 11.28 |
| Pre-change A, reconnect | 526 | 45.117 | 118.54 | 11.66 |
| Fresh B2, reconnect | 512 | 45.119 | 131.17 | 11.35 |

All three frame-counter reads and debugger detach operations succeed. The control
retains object-file/debug-map warnings caused by later build objects; global symbol
reads succeed.44selected graphics controls match A/B2, including active shader
cache=true; fullscreen/Midday/HUD and runtime OpenHT are verified. No destination
change or teleport is performed; reconnects use Last Location. B1 has a longer
loaded-session history, and live scene work changes between windows. These values
do not establish an exact causal regression, but **do not demonstrate a live CPU
or frame-rate benefit**. Favorable component timings are insufficient for promotion.

Source884 remains private rejected investigation history; no production fix is
pushed and no further variants are planned. Owner redirects work to the documented
Apple render-pass warning method in [Task2findings](issue-46-render-pass-attachments-20261202.md).
The later captures are saved and the viewer is closed for offline Xcode analysis.
