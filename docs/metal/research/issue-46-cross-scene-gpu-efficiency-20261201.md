# Issue 46 — cross-scene Apple GPU findings, 2026-12-01

## Outcome

Fresh measurements across **Home, a crowded club and underwater** identify different
pressure points in the same renderer. Home has much higher observed BASE-lighting
fragment time. The club combines worse presentation pacing with substantially more
CPU work in shadow sorting and source dependencies, alongside heavier geometry.
Underwater has lower measured costs in this matrix, while HUD Insights still flags
CPU encoding overhead. These findings support further investigation of submission,
source updates and required GPU work. They do not establish an accepted optimization
or a percentage of hardware utilization.

The full stationary and motion/stop matrix is collected and coverage-checked:
**18,132 stationary intervals**, **29,162 intervals across 23 disjoint phases**.
Both actual scene transitions also have arrival/loading recordings. No fresh Home
arrival/loading phase was retained; old pre-crash Home data is excluded. No new
cold-start or all-possible-workload claim follows. This is the current evidence
checkpoint for [issue #46](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/46),
which remains open for the focused investigations below.

## Matched configuration and actual coverage

- Fresh normal-profile process **50813**, application **26.4.0.69791**, source
  `2521868948c34ceeabc6aee32a29540ba9f5ecf0`, including underwater PR #44.
  Main advanced to documentation-only `e05edc92b665ff324b98b33909491c35ae307173`;
  renderer/shader/build/dependency inputs are identical and those records are merged
  into the isolated issue branch. No production source changed during this audit.
- M1 Max with 64 GiB, macOS 27.2.1 (26B131), Xcode 27.2 (27B52). Doctor and
  build checks pass. App qualification verifies 346 ARM64 components, signatures,
  native Metal and source identity. All 1,647 Release translation units use effective
  `-O3` optimization. Actual runtime verifies sole **OpenHTJ2K 0.27.0 pixel decoding**,
  with one caller thread per image. OpenJPEG header and encoding support is separate.
  No dSYM match or release-superiority claim is made.
- Main executable SHA-256 `aa7ad6c053469f7e7a1465090f9a05176eb32e539794d8fe81ff5615396786e7`;
  UUID `8FCFF4A0-5A05-3A4E-80E1-6D7A8A763CF0`;
  metallib `175d552758a470db07a7a68e8d4bbdb435de428b16e91f4033cda0558d2a29f9`.
- Existing AlchemyNext profile, remembered login and normal cache. **Native
  fullscreen, Midday, 75% Spatial: 2592 × 1626 → 3456 × 2168**, with HUD and Insights
  visible. All 43 observed graphics/window controls match across scene starts.
  Endpoint checks of PID, login, settings and position pass. The owner supplies the
  Home camera and teleports. Retained lighting/tile diagnostics remain 0; no feature
  was disabled for the audit.
- HUD encoder timing and logging are off; per-frame metrics and the existing LEAP
  observer running every 3 s are active. No GPU frame capture or HUD performance
  report is taken in this rerun.
  Short CPU/GPU attribution clips are separate from stationary pacing windows;
  loading intervals explicitly retain their diagnostic overlap. Observer overhead
  is unquantified; a duplicate HUD-off baseline is not required.
- Every selected phase brackets both endpoints, with no invalid durations,
  duplicates, overlaps or gaps >1 ms. All stationary/loading drawable metadata retain
  expected Spatial dimensions. Eight underwater motion rows report disabled/zero
  scaler metadata and remain included; actual reconstruction change is unproved.
- Owner logs out after all live collection is finished. Kernel census confirms
  process 50813 is absent; that is not an application exit-code observation. No further
  viewer operation or relaunch is needed for this analysis.

Private raw evidence: `artifacts/metal/issue-46-rerun/session-01/`. The
[task ledger](../work/active/issue-46-apple-gpu-efficiency.md) and
[earlier qualification report](issue-46-home-gpu-efficiency-20261201.md) retain
build/setup history and all failed recordings. No locations, accounts or captures
are published.

## Presentation: preserve each workload and repetition

Metric is raw OS-reported **drawable persistence on glass**, not necessarily a
new world image or an application-iteration period. R7 percentiles use complete
intervals within each exact window, with a conservative 1 ms containment margin for
exported UTC precision. Each stationary window is 90 s, with 89.887–89.991 s of complete
interval coverage. These are sequential within-session repetitions, not independent
launches or before/after variants. Do not average percentiles or hide a regression
in a pooled cross-scene average.

| Scene/window | Intervals | p50 ms | p95 ms | p99 ms |
| --- | ---: | ---: | ---: | ---: |
| Home 1 | 1,478 | 58.33 | 83.33 | 91.67 |
| Home 2 | 1,493 | 58.33 | 83.33 | 91.67 |
| Home 3 | 1,497 | 58.33 | 83.33 | 91.67 |
| Club 1 | 997 | 91.67 | 108.33 | 125.00 |
| Club 2 | 978 | 91.67 | 108.33 | 125.00 |
| Club 3 | 921 | 100.00 | 116.67 | 133.33 |
| Underwater 1 | 3,584 | 25.00 | 33.33 | 41.67 |
| Underwater 2 | 3,587 | 25.00 | 33.33 | 41.67 |
| Underwater 3 | 3,597 | 25.00 | 33.33 | 41.67 |

Observed presentation throughput from these complete intervals is approximately
16.4–16.6 drawables/s at Home, 10.2–11.1 at Club and 39.8–40.0 underwater. The club's
third window is worse than its first two; changing population/streaming and other
uncontrolled live-world evolution prevent assigning that drift to a renderer change.

Motion, arrival and stop phases remain distinct:

| Scene/phase | Intervals | p50 ms | p95 ms | p99 ms |
| --- | ---: | ---: | ---: | ---: |
| Home left motion | 83 | 62.50 | 95.83 | 100.00 |
| Home right motion | 83 | 58.33 | 95.42 | 100.75 |
| Home stop settling | 975 | 62.50 | 87.50 | 95.83 |
| Club loading | 963 | 91.67 | 116.67 | 133.33 |
| Club left motion | 48 | 110.42 | 145.83 | 171.58 |
| Club right motion | 53 | 100.00 | 133.33 | 153.83 |
| Club stop settling | 629 | 91.67 | 125.00 | 150.00 |
| Underwater loading | 3,608 | 25.00 | 33.33 | 41.67 |
| Underwater left motion | 267 | 16.67 | 33.33 | 33.33 |
| Underwater right motion | 263 | 16.67 | 33.33 | 33.33 |
| Underwater stop settling | 2,461 | 25.00 | 33.33 | 41.67 |

Motion uses source-verified Alt+Left/Alt+Right held for 5 s each, with actual action
times recorded. AX/screenshot pauses between sweeps are separate phases, not continuous
motion. Return to the original camera is approximate. Motion populations are small,
especially the Club's 48/53 intervals. Tail estimates are descriptive, not performance
qualification of a proposed change. Stop settling lasts 60 s in each scene.

The largest retained interval is **358.33 ms during Club loading**; it is the only
selected interval ≥250 ms. None reach 500 ms. No long hold is discarded to improve a
percentile. Recorded transition preludes include owner preparation time and are
not asserted as exact teleport latency. The fresh Home loading cell remains missing.
Actual club/rendered-avatar counts are unknown; screenshots establish a dense
crowd, not 90 fully rendered avatars. The post-motion Club CPU clip still samples
OpenHTJ2K work, so the label settled does not prove streaming finished.

## CPU evidence across all three workloads

Three separate 3 s Time Profiler recordings retain source-resolved stacks, verified
5 ms sampling with all thread states enabled, and exact PID/UUID joins. Target rows
number Home 4059, Club 3722 and underwater 4871. Main-thread rows number 671/652/666
over spans of 3.355/3.259/3.340 s, respectively.
All exported state labels say Running even for wait primitives, so no exact
scheduler running/blocked wall-time partition is claimed.

| Main inclusive observations | Home | Club | Underwater |
| --- | ---: | ---: | ---: |
| Sun-shadow stack | 384 | 417 | 372 |
| Spot-shadow renderer | 209 | 128 | 266 |
| Cube/probe snapshots | 192 | 24 | 47 |
| Priority rebuilding | 3 | 152 | 5 |
| Draw dependency refresh | 2 | 141 | 3 |
| Signal observe / prune | 2 / 2 | 139 / 93 | 3 / 2 |
| Resource planning | 73 | 56 | 106 |
| CaptureMTL interposition | 258 | 159 | 284 |

These categories overlap and are not additive costs, call counts or per-frame
measurements. The fresh Club hierarchy runs through shadow sorting, priority
rebuilding, source publication and dependency registration/pruning. Source owners include
`pipeline.cpp:21447/26965`, `llspatialpartition.cpp:137/3895`, and
`llcommon/alnativepublication.cpp:61/92`. Existing guards skip matching source
revisions, reuse matching dependency topology and deduplicate subscriptions from
the same owner. The finding is **not missing deduplication**. Join producer revision
and topology changes with refresh/reuse/subscription counters, shadow rebuilds and
frames to distinguish required updates from avoidable repeated work.

No required-main completion/admission wait is sampled in these three clips; small
mutex/Mach-message observations remain. Absence of a sample does not prove zero
waiting. Club workers include 43 OpenHTJ2K decode-stack observations, versus none
sampled in the Home/underwater clips. Capture/HUD interposition is visible, but its
inclusive stack presence does not quantify extra observer cost.

## GPU attribution and the CPU/GPU distinction

Successful short Metal System Traces retain positive target-owned GPU execution,
corroborated with exact command/encoder ownership. Home uses the successful GPU
qualification clip from this same fresh process; failed later Home traces are
excluded. Club and underwater have both loading and post-motion clips. These short
clips have unequal workloads and cadence, so they locate costs rather than replace
presentation measurements or establish a matched improvement.

| Representative encoder/channel | Home | Club post-motion | Underwater post-motion |
| --- | ---: | ---: | ---: |
| BASE lighting, Fragment median | 20.134ms(n33) | 4.882ms(n9) | 4.515ms(n82) |
| Club G-buffer, Vertex median | — | 6.530ms(n9) | — |
| Club spot-shadow, Vertex median | — | 2.676ms(n57) | — |

Values are per-encoder unions of that channel's exported active intervals. They
are not whole-frame execution, shader instruction counters, bandwidth or occupancy.
Main BASE is expensive at Home; Club also has material point/projector lighting
and geometry/shadow work. A haze-labelled encoder can contain later alpha draws;
its full duration is not pure fog cost. Do not sum overlapping stages or multiply
these medians by a different frame population.

All five short clips have a roughly 174–296 ms gap in target execution rows around
trace-relative 0.86–0.98 s. The cause is unqualified; do not promote that repeated
instrumented pattern into a production stall or hardware idle-time claim. Boundary
commands and unproved cross-process ID matches are excluded or explicitly unknown.
Per-process command/GPU submission IDs alone are not globally unique.

The continuous stationary data independently show these **OS-reported wall-span
medians**, which can overlap and begin before the displayed drawable's phase:

| Attached metric, range across3windows | Home | Club | Underwater |
| --- | ---: | ---: | ---: |
| CPU-side wall span | 66.27–67.70ms | 88.75–93.87ms | 28.61–28.66ms |
| Reported on-GPU duration | 80.55–80.88ms | 51.31–52.43ms | 27.17–27.19ms |
| Next-drawable wait | 0.0107–0.0108ms | 0.0107–0.0108ms | 0.0086–0.0087ms |

The club presents more slowly while reporting less on-GPU duration than Home.
Together with the CPU stack differences, this rules out choosing a universal
Home-GPU-only explanation from these observations. It does not by itself prove a
sole CPU bottleneck or a critical-path budget. Drawable acquisition is short in
these observations; other admission/completion/presentation dependencies remain
separate questions.

## HUD messages, shader compilation and existing source

- Owner photographs confirm the similar-attachment warning and high CPU encoding
  warning. Underwater motion observations report 62.46%, then 59.01%; the owner's photo
  reports 62.92%. This is the HUD's encoding metric, not hardware utilization or a
  sampled-thread CPU percentage. The suggestion names `MTL4CommandBuffer`.
- Apple's HUD documentation describes heuristic patterns over a default 5 s window;
  it discusses pass/attachment mapping, resource-copy encoder switching, blocking
  compilation and CPU encoding. These are investigation leads, not automatic
  fixes. [Apple HUD Insights](https://developer.apple.com/documentation/xcode/gaining-performance-insights-with-metal-performance-hud).
- The original pre-crash session displayed 11 shader compilations and 47.47 ms. Its exact
  extra recommendation text and count's accumulation scope were not retained.
  Apple's documented response to serial blocking compilation discusses Metal 4's
  compilation API; do not invent the forgotten HUD wording. All five fresh short
  compiler-activity exports contain 0 rows, proving only no observed compiler events
  in those clips, not absence throughout the session.
- Native pipeline caching already exists: `configureNativePipelineCache` reads
  `RenderShaderCacheEnabled`; its source default is true. The 43 live assertions did
  not sample that key. The fresh startup log records shader-cache clearing at
  21:17:56 UTC. Audit actual hit/miss/invalidation/PSO timestamps before recommending
  a new cache or asserting it was disabled.
- Metal 4 supports M1 and later according to
  [Apple's introduction](https://developer.apple.com/videos/play/wwdc2025/205/).
  Source already contains an optional capability-gated Metal 4 shadow-visibility
  compute helper; main presentation still uses `MTLCommandBuffer`. This
  does not prove the optional helper was selected in these scenes or that broad
  migration improves this viewer.
- The missing `LSSupportsGameMode` warning concerns future eligibility. HUD says
  Game Mode On during these scenes; no current Game Mode failure/FPS cause.

Source inspection already finds conditional probe fusion/memoryless visibility,
and real later consumers across main light/sky/point/projector/forward/haze/water
boundaries. BASE→composed is an ownership move, not an extra composition copy.
The [retained source map](issue-46-home-gpu-efficiency-20261201.md) explains why
similar attachments alone do not authorize a merge. Existing diagnostic switches
are not blindly enabled as an alleged fix.

## Memory observations

End stationary snapshots, in MiB:

| Scene | Physical footprint | Metal device allocation |
| --- | ---: | ---: |
| Home | 16,134.99 | 13,080.45 |
| Club | 37,199.75 | 24,387.81 |
| Underwater | 13,220.45 | 9,778.30 |

These are timestamped snapshots, not phase means or residency. Do not add columns
on unified memory. Footprint/allocation fall after leaving Club, but this neither
proves complete reclamation nor a leak. The peak retained in the underwater export
is a process-lifetime peak from earlier, not an underwater peak. Real pressure,
residency and resource-lifetime evidence are needed before cache-budget changes.

## Ranked cross-scene follow-up program

1. **Explain dynamic CPU source/revision work before changing scheduling.** Join
   existing publication/dependency counters and source revisions to shadow sorts,
   frames and actual geometry changes. Distinguish required animated/streaming
   updates from repeated work. Preserve revision/ownership guards and validate any
   candidate in all 3 scenes and motion/loading phases. Complexity is moderate; the primary
   correctness risk is stale or prematurely retired geometry/material/resource
   state. No FPS impact range is established.
2. **Map costly GPU work and encoder boundaries together.** Establish the actual
   complete-display attachment/resource consumer graph, including ordinary probes,
   geometry, point/projector lighting and forward/alpha continuation. Investigate
   Home BASE fragment cost alongside Club geometry/shadow costs, not as a global
   replacement for them. Pass fusion/attachment mapping and Metal4 encoding are
   candidates only after ownership, blending, depth/stencil and later reads are
   proved. Complexity and output/lifetime risk are high. No safe merge or gain is established.
3. **Attribute CPU encoding/resource-use overhead on M1 Max.** Separate draw
   preparation, resource planning, per-draw binds, driver/interposition and Metal
   API work. Compare a bounded candidate at unchanged quality across the whole
   matrix; a faster Home result cannot compensate for a Club/underwater regression.
   Metal 4 support is available, but migration alone is not an optimization proof.
4. **Correlate compilation and memory with transitions.** Preserve normal cache,
   log actual pipeline/cache events and pressure/lifetime over loading and motion.
   The old 47.47 ms HUD total and scene footprint differences alone do not justify a
   PSO-cache rewrite, reduced texture quality or smaller feature budgets.

Acceptance for any later implementation: identical source-pinned quality/path,
all three workloads, repeated presentation distributions plus loading/motion/stop
behavior, actual source/CPU/GPU evidence, visual correctness and explicit regressions.
No accepted implementation, owner-tested gain, upstream superiority or release
qualification is claimed by this report. PPD-319 remains unresolved. PPD-738 retains the
original HUD-report crash; normal monitoring completing does not repair that action.
Issue #43 / PPD-733 remains parked at the owner's direction; no underwater rendering
repair is resumed.

## Evidence and retained failures

Primary private summaries: `presentation-analysis/full-matrix-presentation-summary.json`,
`full-matrix-presentation.csv`, `full-matrix-secondary-metrics.csv`,
`end-resource-snapshots.json`; `cpu-crossscene-analysis/`; and
`analysis-gpu-cross-scene/`. Each export has a receipt and raw hashes; scripts and
failed attempts remain private/ignored. No raw image/trace upload.

Initial empty Overview exports, unavailable old scheduler instrument and sparse
CPU sampler remain failures. The generic 512 MiB cap prematurely aborted later
Home GPU recordings during temporary-file finalization despite 5.4 TiB free. The owner
rejects arbitrary size aborts; after removing that cap, Club/underwater short GPU
recordings complete normally at 83–104 MB. All aborted/unfinalized files are retained,
not silently counted as successful. The original process 41621 crashed during HUD
report generation; this rerun never repeated that action. No production fix or push.
