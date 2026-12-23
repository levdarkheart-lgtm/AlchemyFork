# Forensic export and analysis guide

## Recreate the tables

Work in a copy of the archive. From its `analysis` directory use Python 3.14
with the supplied pins. Run `python -m pip install -r requirements.txt`
and `python analyse.py`. Use `--no-plots` for tables only. A fresh import uses
`python analyse.py --input PATH/diagnostic.jsonl --output EXPORT` and also
accepts gzip input. Use a new directory per run. Existing analysis tables
are replaced. Unrelated prior figures would remain. When supplied, put
`control1.csv` and `control2.csv` in the export's raw directory before
running. An optional `native/gpu-states.csv.gz` with integer host `start_ns`,
`end_ns` and `state` enables system-state comparison. Retrospective and
native exports have separate producers.

The importer preserves the original JSONL bytes in raw/diagnostic.jsonl.gz.
It uses a temporary disk database under the export with a 12 GB DuckDB
buffer target and four threads. Allow free space for scratch files several
times the compressed input size and additional RAM for data frames, plots
and database operations. Temporary tables are removed on exit. All analysis
scripts run independently of the viewer and Xcode.

## Conventions and coverage

* Read analysis/data-quality.json first. It contains the recorder header,
  footer, loss counts, command and presentation pairing, quality observations,
  scope validity and the per-run positional column map in `metric_fields`.
  Code and bit arrays count from zero. The recorder lines are authoritative
  when any derived association is incomplete. Inspect drop counts, stop
  reason, missing joins, unknown camera state, reset, focus, display,
  resource sampling, incomplete phases and cutoff before comparing results.
  No drift or loss flag silently removes the affected record.
* `session_id` identifies this recording. `sequence` is the event key within
  it. Enqueue order, file order, callback delivery, command order and physical
  time may differ. `metrics.csv.gz` contains all eight unsigned event lanes,
  zero indexed as v0–v7. Unused trailing lanes are zero. Named subsets such
  as events, streaming, system-samples, frame-budget, queue-samples,
  command-groups, synchronization and probe-updates preserve that layout.
  `cpu-counters` renames v0 to scope_id. The instrumentation map and source
  CPU and lifecycle notes give event-specific measurement boundaries.
  base_telemetry.py supplies the common lane dictionary only.
* Use integer-aware readers. Machine identifiers and hashes can exceed
  floating point integer precision. The suffixes ns, ms, s, bytes, KB and
  Hz describe units. Wall stamps including mach_ns, *_begin_ns, *_start_ns,
  *_end_ns, *_received_ns, commit and retirement times use absolute host
  nanoseconds. Host points are observation boundaries. GPU, kernel and
  presentation properties originate in seconds. Their bits hold raw IEEE
  binary64. The importer converts finite positive reported times to integer
  nanoseconds. The GPU envelope also requires the producer validity flag.
  Thread CPU points use that thread's CPU clock. Compare only within pairs
  on the same thread. Durations and differences preserve sign. Negative or
  inverted readings require review. Do not treat a kernel interval as
  attributable driver cost without validated semantics and alignment.
* Blank, null, NaN and absent rows mean unavailable or inapplicable.
  Timing pairs with a zero endpoint produce blank elapsed times. Zero
  durations can occur for very short spans. Raw flags, ordinals, counts,
  generations, indices, bytes and dimensions in pixels retain the native
  meanings. A count of zero among observed events cannot exclude missed
  events, opaque APIs or a disabled recorder. Boolean fields use true/false
  or one/zero. Missing timing never defaults to a physically idle interval.
* experiment-phases.csv lists measured half-open intervals on the host
  clock. L1/L2 are lightweight, D1/D2 detailed, B suspended after drain.
  Metal and Profiler are controller phases including tool startup and
  teardown. Use aligned native boundaries for any trace-specific estimates.
  The final range ends at the last observation when no next transition is
  known. Origin phase is the viewer loop's start phase, commit phase uses
  recorder commit entry, display phase uses positive presentedTime.

## Raw joins and measurements

* iterations includes all observed viewer-loop records. Begin/end display
  counters, startup and teleport enums, quality, state flags, dimensions,
  outcome (0 completed, 1 incomplete, 2 exception) and native_exact come
  from the viewer. Begin/end flag bits indicate observed, focused, teleport,
  disconnected, logout, exiting, noninteractive, window present, visible,
  minimized and active. phase_frame is the recorder's final display counter.
  Frames includes advanced display counters under their final frame_id.
  View tags give frame_id or tag_frame (zero unavailable), view_kind and
  optional view_index. The frame tag is distinct from a budget, resource,
  scheduler or reconstruction serial. A missing tag is never assigned by
  proximity for cost analysis.
* Presentations joins registrations to callbacks only for unique layer and
  drawable pairs. Drawable zero is valid. An ambiguous pair leaves separate
  records. actual_ns comes from presentedTime. Zero indicates unpresented,
  invalid indicates an unusable reading and an absent callback remains
  unresolved. All positive deliveries count including unmatched entries.
  interval_ns uses previous positive time with callback sequence breaking
  ties. Duplicates remain flagged. Callback delay is handler entry minus
  actual_ns. Frame linkage requires a unique positive delivery for the frame.
  next_interval_ns requires consecutive logical IDs and adjacent actual
  deliveries inside the same phase. Main and probe work share the logical
  iteration. The ordinary manager follows UI submission. A leading association
  with the next interval alone cannot prove cause.
* In frames, `started` and `succeeded` are face bits. No-start also includes
  a nonstart scheduling decision without a face. Probe fields refer to
  the first observed face attempt. Multiple attempts are ambiguous and
  excluded from direct command-to-probe labels. probe_kind separates
  scene, default, none and missing evidence. Cohorts I0–I5 and R0–R5
  designate irradiance and radiance scene faces. Exposures are recorder
  modes. manager_cpu_ns and face_cpu_ns are paired thread durations.
  Geometry and lighting CPU and wall durations use the principal ordinary
  encoding spans. *_visible_list and light counts are workload proxies.
  scheduler_peak is sampled in-flight work. packs_bound counts successful
  packs reporting both SH and radiance with a positive sample count.
  Ordinary fields with prefix max_ summarize per-command maxima by frame.
  Different maxima may represent different commands. The first and last
  commit and GPU points are extrema. gbuffer_* refer to labelled bootstrap
  commands. ui_* measures presentation commands, next_* the next logical
  frame. main_first_delay_ns subtracts first main commit from first main
  GPU start. These can belong to different commands.
* Probe-transactions groups by anonymous probe and transaction. Success
  coverage is counted over distinct face and pass codes. `tx_age_frames`
  is distance from the earliest observed matching frame. First/last IDs,
  start_seen, finish_seen, matching phase count and raw attempts expose
  cutoffs. The twelve-face chart requires complete coverage, observed
  start and finish, one steady phase and a following interval observation.
* Raw command-events keeps the wrapper events by command_id. Command-lifecycle
  combines them with local identifiers from the numeric observations.
  Refer to source/lifecycle.md for native enum and pass-bit semantics.
  Command-buffers adds measured associations and interval coverage. Zero
  command IDs denote unavailable owners. Submission serials are scheduler
  specific. A queue ID and tracked resource serial identify queue order.
  Untracked observed indices can race. A group and ticket require their
  batch owner. Direct commits need no scheduler ticket. The label is the
  allowlisted stage. creation, encoding, native_creation, admission,
  queue_lock, scheduler_lock, outer_commit, native_commit, native_cpu,
  submit_cpu, resource_prepare, resource_publish, kernel, gpu_execution
  and retirement_span are end minus begin for their named endpoints.
  The encoding envelope covers observed encoders. `encoder_to_outer` and
  `encoder_to_native` use the last observed encoder end as a readiness proxy.
  Explicit enqueue is absent in this submission architecture. Retirement
  spans run from earliest observed retirement start to last finish, possibly
  including gaps. Raw owner-specific spans remain in resource-retirement.
* `entry_to_gpu_ns` and `return_to_gpu_ns` use Phase 1 commit_begin_ns and
  commit_end_ns. `native_entry_to_gpu_ns` and `native_return_to_gpu_ns` use
  the direct native message bracket. All subtract from GPU start. Other
  *_to_* fields subtract the named earlier observation from the later one.
  return_to_scheduled and return_to_kernel start at native return. Callback
  arrival may precede return. first_handler_ns is the earliest observed
  retirement or completed callback entry. The scheduled callback cannot
  timestamp hardware scheduling. Status 4 is completed, 5 error.
* Command lifecycle, principal CPU scopes, actual native waits, scheduler
  locks, shared signals, attachment metadata, allocation and pipeline events,
  writer samples and signposts preserve their event-specific fields.
  Wait lengths include runnable work. Wrapper waits pair an end with the
  immediately preceding begin under caller and command key. Review raw
  records for concurrent callers. Synchronous owner waits can enclose
  command and scheduler waits. Never sum nested waits.
* Resource-uses links to a command. Resource-dependencies takes the last
  sampled use and writer by queue, backing identity and generation ordered
  by queue submission index. prior_in_flight and writer_in_flight compare
  their GPU ends with current native commit entry. `pending_writers` counts
  sampled uses with a pending writer. These are possible order relationships.
  Sampling favours writes, excludes many uses and cannot prove a hazard,
  alias, wait, residency fault or opportunity for safe reuse. Resource
  objects carry queue metadata. Repeated texture identities without a
  unique queue association remain ambiguous. Allocation and pipeline counts
  include observed starts in the command's [create, GPU start) time range.
  Unrelated threads can contribute. Counts overlap across commands.
* Queue snapshots cover every command over 20 ms by any commit definition
  and every internal envelope gap. The boundary key identifies command or
  gap. Each state includes a count and space-separated IDs. The half-open
  state pairs in queue_state.py require two observed endpoints. Created
  uncommitted ends at commit entry or abandonment. Encoder envelope uses
  first and last encoder. Inside native brackets the message. Pending GPU
  begins at commit entry, returned pending begins at native return. Scheduled
  handler pending ends at receipt. Executing means inside a recorded GPU
  envelope. Completion and retirement pending span GPU end to their respective
  observations. Outstanding spans wrapper commit entry to GPU end. ended
  counts all recorded GPU ends through the boundary. queue_depth gives
  queue ID equals outstanding count. Oldest uses commit time. Slot and
  pending main counts carry their latest observation times and can be stale.
  Incomplete pairs are excluded from these definite counts.
* Cpu-scopes uses local IDs and direct same-thread parent IDs. Scope start
  captures the view. command_scope_id identifies the nearest enclosing
  linked scope. Multiple links remain in cpu-command-links. Source labels
  use locations.json with exact emitted lines taken from the scope.
  Exclusive costs subtract direct child times when child containment and
  clock validity permit. Overlap invalidates subtraction. Lost children
  inflate the parent's apparent residual. on_manager_thread compares to the
  modal manager thread ID. Other CPU is kept separate. View-measurements
  sums counter lanes by frame and view. Named columns drop cnt2_ and
  prepend the event family to the lane name. Repeated capacities or struct
  sizes describe sampled calls, never simultaneous memory or allocated bytes.
  Ratios divide scoped time by observed operations, excluding zero denominators.

## Derived reports and cases

* Phase-summary uses positive deliveries in each measured interval, FPS
  from count over elapsed seconds, jitter from the mean absolute change
  in adjacent intervals and strict thresholds. The two optional controls
  use the same definition. These are descriptive statistics. All quantiles
  use linear interpolation. Short tails warrant caution.
* Case-index and pathological-events enumerate every observed delivery,
  iteration duration and maximum command delay over 60 ms. Case IDs use P
  with callback sequence, F with logical frame, or C with command ID.
  For each case select rows in raw/event-index by the inclusive frame range
  **or** the inclusive from_ns through through_ns time range. Join sequence
  to metrics and command-events, iteration_id to iterations, and command_id
  to command-buffers. Include spans intersecting the window even if their
  recorder event falls outside. The union gives at least five frames and
  250 ms each side where recorded. Context for untagged events uses the
  preceding frame start only to choose a review window. Separate command
  and delivery cases can describe the same episode.
* Latency-thresholds repeats strict limits under four commit definitions.
  Latency-breakdown adds entry snapshots for delayed commands. Gpu-gaps
  lists only internal gaps between merged valid command envelopes. Covered
  and uncovered lengths partition nonnegative entry-to-start and native
  return-to-start windows exactly. Gap-classification uses observed work
  at gap start. Remaining uncovered time is unexplained by those envelopes.
  Physical idle time, other clients, hidden work and causal synchronization
  require aligned independent evidence. The partition cannot identify a
  causal critical predecessor. Never add native commit, kernel, scheduled,
  resource and callback intervals as independent times.
* Command-comparisons groups by phase, label, view, probe kind and pass,
  then one of face with latency, identity with latency, latency alone,
  delivery alone or transaction start. grouping_mask bits from zero mark
  omitted latency, delivery, start, probe and face dimensions. Fields n_,
  median_, p95_ and max_ use the named measure's native unit. Matched
  comparisons pairs a delayed command with a ≤20 ms entry delay of matching
  view, stage, class, face, pass and tier. Prefer same probe, phase, camera,
  near avatar count, in-flight count and frame distance, then lower ID.
  Controls can recur. Matched-faces pairs successful opposite passes within
  phase, probe, transaction and direction. Input-matches compares selected
  ordered fingerprints at matching operation ordinal and line. Geometry
  and texture matches require nonempty matching sampled rows. A matching
  fingerprint does not establish identical complete inputs.
* CPU hotspots rank exclusive CPU within each named population and owner.
  Per-view statistics condition on observed scopes. Inclusive totals overlap.
  Geometry and lighting breakdowns use measured enclosing parents. A stage's
  own exclusive row is its unassigned remainder. Child coverage measures
  decomposition into smaller regions, which can still mix preparation,
  native calls and bookkeeping. CPU comparisons show raw-unit distributions.
  CPU cost drivers give descriptive Pearson correlations for varying
  observations within a phase and face/pass or all captured scene faces.
  Missing outcomes reduce valid pairs. Strongly correlated counters and
  repeated visits prevent independent attribution from these associations.
