# Reading the pacing experiment

Run `python -m pip install -r requirements.txt` in a fresh virtual environment
and `python analyse.py` from the exported analysis directory to regenerate
the tables and figures in place. Use a copy when checking archive integrity.
The tested environment uses Python 3.14. A new import uses
`python analyse.py --input diagnostic.jsonl --output PATH` with an empty
experiment directory. Supply `--refresh-hz HZ` once per measured reference
frequency if available. The archive retains these options in options.json.
Use `--no-plots` for tables only.

## Clock, keys and coverage

* The authoritative source is raw/diagnostic.jsonl.gz, a lossless compressed
  copy. Every numeric metric is in raw/metrics.csv.gz. Each row has an
  observation name, owner tag, observation time, sequence number and eight
  unsigned values v0 through v7. **data-quality.json** contains the per-run
  positional column dictionary in `metric_fields`, code and bit lists indexed
  from zero, unknown names, event counts, pairing issues, recorder header and
  footer including drop and error counters. Trailing reserved lanes are zero.
  See the source instrumentation map for the sampling sites and payload semantics.
  Unknown payloads stay in the export without invented units.
* Mach absolute time in integer nanoseconds is the common clock for wall
  timestamps. The header includes UTC calibration and timebase. Start, end,
  entry, begin, return, commit, completion, retirement and callback timestamps
  are absolute. Elapsed times, durations, intervals, pressure, age with an ns
  suffix, deltas and delays are relative. Thread CPU timestamps only support
  differences within one pair. Suffixes ns, us, ms and s denote time units,
  FPS and Hz are per second, milli means thousandths, widths and heights are
  pixels, sizes carry byte or KB units, distances are metres. Unsuffixed
  quantities denote counts, indices, flags or producer codes as applicable.
  IEEE bits preserve the original unsigned binary32 or binary64 encoding.
  Keep IDs and raw integer times as integers when loading CSV.
* A blank, NaN, null or missing column means unavailable or inapplicable.
  UI sample UINT64_MAX denotes unavailable. CPU thread time zero without a
  validity indicator is unavailable. A missing event cannot establish absence
  of work. Review pending commands at cutoff, unjoined data, scope and
  command coverage, recorder loss, focus, camera, settings, display, readiness
  and reset flags before interpreting any contrast. No flagged samples are
  silently dropped from phase summaries.
* session_id identifies a single recording. sequence is the recorder's
  sequence number. mach_ns is the timestamp at observation. Producers can
  interleave, so file or sequence order need not match physical order.
  iteration_id counts loop iterations. frame_id is the logical gFrameCount
  from the owner, zero for unknown. view_kind distinguishes unknown, main,
  hero, ordinary, shadow and upload. view_index is owner-specific, often
  face index or −1. Camera hashes, probe, layer, queue, group, transaction,
  scheduler, command and resource IDs are local to their respective observed
  owners. A drawable requires both layer_id and drawable_id. Drawable zero
  is valid. Command zero is outside this recording. Group tickets require
  their batch owner. Submission serials require their scheduler ID.
* experiment-phases.csv uses actual start times. Each range includes its
  start and excludes the next start. A last range without an observed next
  transition ends at the footer or last phase sample. Treat it as censored.
  Phase summaries include transitions, warm-up, tail and aborted periods.
  Comparative analysis uses the measured A and B arms only. Verify each
  arm completed before drawing conclusions.

## Raw tables

* iterations includes all observed loop iterations. begin/end_display_frame
  are incoming and outgoing display counters. Startup and teleport states are
  native enums. begin/end_flags bits 0–10 indicate observed, focused, teleport,
  disconnected, logout, exiting, noninteractive, window present, visible,
  minimized and active. outcome codes 0–2 are completed, incomplete and exception.
  quality is the configured preset. native_exact is the owner's current world
  presentation check. viewer_frame_duration_ns covers the iteration. The
  loop interval is the start difference from the preceding consecutive
  iteration. Phase code and flags, display ID, elapsed time, ordinary commands
  outstanding and readiness streak come from the iteration's aba_phase.
* frames retains one row per advanced display counter using its final ID.
  It adds the matching measurements listed in telemetry.py workload(), the
  last observed value for repeated scalar fields, sums of view-specific cull
  counters and stages, CPU scopes, waits, GPU spans and uniquely joined
  deliveries. Refer to metric-level rows for repeats. Phase comes from the
  iteration tag or its start if missing. A delivery interval enters a frame
  analysis only when both delivery endpoints share this frame's phase.
* presentations associates only unique one-to-one registrations and callbacks.
  duplicate_id marks an ambiguous key. All unmatched rows remain. frame_join
  uses the registration or command frame, falling back only to a completely
  enclosing synchronous iteration. origin_phase, submit_phase and phase refer
  to logical origin, call to presentDrawable and actual positive presentedTime.
  submit_ns and submit_end_ns bracket that call. commit_ns marks entry to
  command commit. callback_ns records handler entry. actual_ns is presentedTime
  converted from seconds. Only finite positive timestamps enter delivery counts.
  Zero means unpresented, invalid indicates malformed time, missing_callback
  remains indeterminate. These three categories are charged to submission phase.
  Duplicate timestamps remain flagged with zero intervals. present_order is
  chronological from zero with callback sequence tie-breaker. Interval,
  interval change, commit interval and GPU end interval use that order.
  within_phase requires both delivery endpoints inside one phase. Callback
  delay and present_minus_gpu_end subtract delivery and presenting command
  GPU end from callback and delivery, respectively. Rolling FPS counts the
  preceding second through the current delivery. Rolling jitter uses absolute
  successive differences of intervals ending in that window.
* command-buffers joins wrapper create, commit, abandon, complete, slot,
  submission, retirement, group, UI and resource observations by command.
  complete_ns is observation time and callback_received_ns is handler entry.
  Native status 4 is completed, 5 error. Only valid GPU intervals enter
  aggregates. Per-frame *_gpu_ns is the observed union length for that
  category, *_timed_commands its count. Main covers all main tags, main_batch
  and shadow_batch use separate admission groups, ui covers presentation
  commands, sh, filter and publication use labelled ordinary command spans.
  Nested categories overlap. Missing timing makes the associated view and
  all-command total unavailable. Subgroups describe only valid intervals.
  Ordinary GPU zero is recorded for an observed no-start with no ordinary
  span or known missing timing. These measurements describe command envelopes.
  They cannot establish GPU utilization or encoder costs. Transaction fields
  on ordinary commands use the same logical frame's ordinary face.
* waits aggregates command, mutex, scheduler, prior main group, shadow join,
  reuse, slot, fence, admission and drawable spans. Command starts must pair
  uniquely within a command and caller tag. caller_display_id uses explicit
  frame or full iteration containment for synchronous waits. Frame wait
  columns sum calls per type. Sampled scheduler_peak and scheduler_full use
  queue boundary observations. committed_not_gpu_ended counts timed wrappers
  with commit begun but GPU end still ahead at iteration start. Wait times
  can include active work, and enclosing waits can contain other waits.
* cpu-scopes includes parent_sequence derived by containment, wall time,
  thread CPU and exclusive wall time excluding the union of observed
  children. cpu_*_ns in frames sums same-named inclusive wall scopes.
  cpu_scoped_wall_ns is their union, cpu_unattributed_wall_ns the remainder
  of the loop. shadow-cpu holds individual shadow records. Frame shadow
  columns sum noncancelled owner wall, valid owner CPU and enabled native
  view batch counts. These may overlap enclosing scopes.
* probe-updates retains the ordinary and hero metrics. before_* and after_*
  decode manager flags. Face fields decode face_flags. manager_ns and face_ns
  measure inclusive wall durations. Their cpu counterparts subtract paired
  thread times. probe_kind separates default and scene attempts. hero_faces
  counts hero starts. probe-transactions groups attempts and successes by
  transaction_id, recording first and last observed face, new, finished,
  abandonment indicators and latest associated command observations.
  Transactions can cross phases and be censored on either side.
* frame-budget, streaming, system-samples, events, ui-world and
  scene-complexity are named metric subsets. Fields use the positional
  dictionary above. Markers in events retain native reason codes.
  Counts, memory snapshots, output state and stream samples retain the
  producer cadence. No interpolation is performed.

## Derived tables

* phase-summary reports counts and fractions over observed rows. presented_fps
  divides positive deliveries by actual phase duration. Interval statistics
  require two endpoints in the phase. Percentiles use linear interpolation
  with P99.9 only from 1,000 intervals. Standard deviation is population SD,
  MAD is unscaled median absolute deviation, CV is SD divided by mean.
  Jitter and RMS delta measure absolute mean and root mean square of
  successive differences respectively. One percent low FPS equals 1,000
  divided by mean milliseconds of the slowest ceiling of 1% of intervals.
  Threshold counts are strict exceedances. GPU envelope fraction uses the
  union clipped to phase time. Command counts use commit phase, overlap
  counts use actual GPU time. pack_bound requires a positive sample count
  and both radiance and SH bindings. cold_probe_frames counts recorded
  fades, incompleteness or unpublished pairs. Quiescence requires manager
  quiescence plus zero commands outstanding. *_frames counts set flags.
* phase-comparisons uses arm minus baseline and percentage relative to
  baseline. time-blocks partitions by interval endpoint into 10 s windows.
  Exploratory 95% percentile limits for differences use 1,000 independent
  resamples of complete blocks within each arm with replacement, seeded
  by 140 plus phase code. Require eight complete blocks with three intervals
  each. Jitter preserves within-block adjacency only. Correlation beyond ten
  seconds, drift and order effects remain. These limits cannot demonstrate
  causality or between-session repeatability.
* conditional-costs groups overlapping cohorts at work frame i, including
  face attempts and uploads at or above the phase's positive-byte P90.
  Subsystem costs describe i. Delivery is joined to i + lag. matched-costs
  compares groups within visible-avatar and main visible-list quantile
  strata, falling back to main shadow batch count. Tied cuts may collapse.
  lag-correlations uses Pearson r of source at i with target at i + lag.
  A positive lag puts the target later. Missing logical IDs retain their
  gaps. pairs counts finite pairs. Constant series and fewer than three
  pairs yield no correlation. Concurrent work and earlier queue pressure
  can confound every relationship.
* autocorrelation uses the same correlation by delivery order for intervals,
  by logical ID for other metrics. spectra and periodicity use mean-centred
  data with at least eight varying observations, searching at least three
  cycles through half the mean sampling frequency. Contiguous frame indices
  use a rectangular-window FFT padded to twice the length. Irregular indices
  and wall times use normalized Lomb–Scargle. Frequency is cycles per frame
  or Hz and period its reciprocal. Compare relative peak power within each
  spectrum. Rank gives up to five local maxima, frequency_ratio references
  the strongest. Candidate rows report the nearest searched bin.
  phase-relationships fits one sinusoid at the strongest wall-clock delivery
  frequency on shared absolute time. Positive angles indicate later peaks
  modulo a cycle. Amplitude uses the source unit and explained_fraction is
  in-sample variance explained. Low-power phases can be unstable.
* budget-analysis reports observed rates and median inputs. reconstructed_busy
  compares pressure strictly above interval minus integer quarter for
  positive budgets. busy_mismatch counts disagreement. new_credit indicates
  fresh admission, aged its age exception, held_credit a continuation and
  deferred decisions 5–9. Pending bins restrict to fresh requests.
* refresh-analysis compares intervals to nearest positive multiples of
  supplied periods and reports fractions inside each tolerance and median
  absolute residual. GPU end intervals proxy readiness. Tick alignment
  alone does not determine refresh mode or compositor delay.
* recorder-samples shows begin and end instrumentation spans, observed
  maximum writer backlog and cumulative drop range. This covers only parts
  of recorder overhead. statistics-validation reconstructs one-second UI
  windows using a preceding clock sample within 10 ms when available,
  otherwise the post-query sample. Observed windows use callback entry
  by sample time, retrospective windows include later callbacks. Both use
  preceding adjacency. Error is observed minus reported after one second
  enabled. Handler entry can precede insertion into the UI sample buffer.
