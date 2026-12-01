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
