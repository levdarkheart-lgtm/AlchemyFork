# Issue46 — Running Home viewer log, 2026-12-03

Owner requests live HUD inspection and asks whether the current log contains
anything worth investigating. The running app is the retained69825/sourceae0276,
executable8d004962…9668f, PID98096. No launch, environment/graphics change, build,
GPU capture or debugger attachment is performed. Leave the owner's viewer running.
[Live HUD readings](issue-46-club-hud-review-20261202.md#live-home-hud-inspection--2026-12-03)
are a separate observation, not a controlled comparison.

## Snapshot and errors

Private snapshot covers15:33:41–15:47:48UTC,9,714lines/3,531,082bytes;
SHA256304fc68e0213147391b133215e095cea50932e254c41164c362d246957bea34e.
It has199WARNING lines, zeroERROR and zeroFATAL lines. Counts below describe this
saved interval, not subsequent appended log output. Raw log and extracted
analysis remain private under ignored artifacts/metal/issue-46-live-home-log-20261203.

- 100 generic HTTP timeout warnings continue through15:47:38. Independent
  endpoint/caller review maps the ongoing stream to simulator event long-polls.
  The selected `lleventpoll.cpp` explicitly treats a timeout after at least ten
  seconds as normal no-event completion and issues the next poll; zero automatic
  HTTP retries is intentional. No event-poll early-response or exhausted-retry
  warning appears. This stream is not demonstrated network or renderer failure.
  A separate startup hover-height POST timeout has a later same-endpoint success.
- 28 material-load failure messages cover ten anonymous asset identities,
  including retries, and finish by15:36:28. Six assets each fail four times and
  exhaust retrieval; silence afterward is not proof of recovery.
- Six texture HTTP403 responses are followed by missing-image handling,
  through15:37:18. These are failed content fetches, not evidence that the GPU
  shader/compiler rejected a material. No asset IDs or service URLs are published.
- Missing graphics-preference callbacks and helper-command parse warnings also
  occur during startup; current helper receipts still advance. They do not prove
  a live renderer or UI malfunction without checking the affected behavior.
- Native mirror warm-up is logged twice, the second as the10th occurrence.
  Absence of later warnings alone does not establish visible mirror correctness.

A later fixed cutoff at15:51:42UTC has243WARNING/zeroERROR-FATAL lines,
34material-load failure rows and seven texture403 responses. New material
failures occur at15:51:09–16 and another texture403 at15:51:31, so unsuccessful
fetches continue after the initial loading period. This does not identify their
network/service/content cause. The earlier totals remain correctly scoped to
their saved interval. Private follow-up snapshot SHA256 is
83c9a6cde8644b4e1bccf69141d851975fbf490ba968a5cce1ee06c9644838b4.
Independent review also finds a positive six-complete-face mirror radiance
publication at15:33:55 between the warm-up warnings; neither a permanent mirror
failure nor final visible correctness follows from those warnings.

## Useful renderer counters

Compare existing periodic rows at15:36:05 and15:46:16,611seconds apart. No new
recording or general measurement round is needed to extract these observations.

| Counter | Beginning | End | Difference |
| --- | ---: | ---: | ---: |
| Main-lighting requested/prepared/encoded |2,880 each|12,240 each|9,360 each|
| Main-lighting structural/prefix/serial/input failures |0 each|0 each|0|
| Main logical submitted/completed commands |8,776/8,773|36,856/36,853|28,080/28,080|
| Main logical failed/canceled commands |0/0|0/0|0/0|
| Target-pool acquires |57,605|244,805|187,200|
| Target-pool accepted reuses |20,147|85,667|65,520|
| Target-pool evictions |37,351|159,031|121,680|
| Source-ledger byte-pressure events |3,687,460|29,643,808|25,956,348|
| Source-ledger capacity removals |1,649,634|10,258,715|8,609,081|
| Source-ledger byte-rejected admissions |2,037,826|19,385,093|17,347,267|
| Texture wrappers created/destroyed |76,565/67,252|312,236/302,532|235,671/235,280|

The main merged-lighting route is active and records no declines or failures;
the HUD warning does not establish that its four-to-one merge stopped working.
These are successful CPU-encoding/scheduler counters, not image parity or FPS.

Independent source review confirms two separate byte-budget mechanisms:

1. The source ledger limits cached source publishers. Pressure iterates over
   older-frame victims; current-frame entries are protected. At the final row,
   pressure29,643,808 equals removals10,258,715 plus rejections19,385,093. Entry,
   oversize, invalid/conflict, exception and budget-shrink contributions are zero.
   The configured budget is3,478,924,288bytes; retained estimate2,941,716,490bytes.
   Packet/command readers retain immutable payloads independently, so removal
   does not establish missing geometry or premature GPU destruction.
2. The main render-target pool caches idle attachment storage. Its evictions
   specifically remove old reusable targets to fit returns under its byte cap.
   Both endpoints show98cached targets/1,611.64MiB. Those gauges differ from
   cumulative acquire/reuse/removal counts and from total GPU memory.

Thus actual cache turnover is worth tracing. Calls, removed ledger entries and
wrapper creation are not unique assets, physical driver allocations, CPU time
or a memory leak. Existing PPD274 records comparable source-ledger pressure;
PPD106/275 document protected admission and independent reader lifetimes.
Do not raise budgets or remove ownership rules from these totals alone.

## Next specific gap

Identify which source withdrawals/resealing and target descriptor misses consume
meaningful CPU or GPU time in this run, using existing source/profile evidence
first. Current HUD fragment/main-lighting cost is another distinct lead. The log
does not identify the resource/pass responsible for that cost or the repeated
attachment warning. No code change or performance improvement is claimed.

## Owner travel session — 2026-12-04

The owner reports Home, outside Home, near and under water, Club, then a final
place while it loads. Review preserves the live scene/settings and follows the
existing startup watcher; no restart, teleport, graphics change, debugger,
GPU capture or camera/avatar collection is performed. Running accepted69844
is source177aafd7b4/executable9f6a459f…3014d, with sole OpenHTJ2K0.27.0 pixel
decoding, active75%Spatial2592x1626 to3456x2168 and main lighting enabled.
The accepted implementation is already merged by PR48; this is a later owner
runtime review, not a new code candidate or controlled FPS comparison.

### Complete coverage and renderer observations

The complete09:41:00–09:59:17UTC log has5,495,961bytes, SHA256
`d1aee0fdfc5f9da6b2e05f138dea1caba3a6d345808f56dfefaf3f755b00cefd`.
Its watcher raw copy is byte-for-byte identical from startup through the final
Goodbye. It contains14,101INFO/451WARNING/0ERROR-FATAL records. The watcher ends
conservatively with process_identity_unavailable; independent kernel inspection
confirms PID32137 absent, and the final Goodbye is09:59:17. Do not relabel the
watcher outcome or claim a measured process exit code. No missing log bytes or
fatal/crash indication is observed.

Independent source-based checks cover main/probe publication, lighting, resource
preparation, shadow views and CPU stages. Checked execution-failure operands are
zero. The latest lighting census09:59:13 records21,360requested/prepared/encoded,
zero structural declines, post-prefix/serial failures or missing inputs. Nonzero
shadow group admission/deferral counters remain distinct from execution failures.
Three earlier mirror-radiance warming warnings and one successful publication
are retained; the success logger is one-shot, so later mirror state and visible
correctness are not established by silence.

The final-place loading interval09:54:40–09:56:30 is reviewed separately:
664,363bytes, SHA256
`07c2d583590a885d2ece1bf196dc724c2766c0476af2c452d940bbc4cab953c5`.
It has1,727INFO/110WARNING/0ERROR-FATAL records and zero checked execution failures,
retained-world notices or new renderer-readiness warnings. Logs establish region
owner changes, but contain no explicit waterline transition marker; no warning
is attributed to underwater rendering merely from the owner's reported route.

Two retained-pre-UI-world INFO records appear at09:59:14 during logout, after
the last periodic renderer census. These preserve the existing PPD002/003
observation and prevent an every-frame-current claim. No freeze is reported;
Quit/patch causality and a new renderer defect are unproved.

### Cache repairs across the owner route

Final09:59:13 cumulative source-retain requests are7,685,252/all successful,
with zero false returns, exceptions, entry/byte pressure, capacity rejections,
capacity/budget-shrink removals, invalid-resource or conflicting-capacity counts.
Limits remain8192entries/3,478,924,288charged bytes/age2. The final cache has
6,194entries/20,045unique owners,599,067,484charged bytes and14,395,119,244full
referenced bytes. These logical wrapper estimates are not marginal or physical RAM.

The target pool records425,795reuses/431,411requests (98.70%), zero evictions,
and16cached targets/284.105MiB. These observations support the repairs under
natural movement/loading diversity; they are not paired FPS or per-scene timing
measurements. Age-based source removals continue at6,298,094. Their CPU cost and
necessity remain unmeasured; removal counts alone justify no new tuning change.

### Remaining content-delivery warnings

Across the complete session,61failed material callbacks cover15distinct assets;
all join privately to HTTP403 responses, and11assets exhaust the existing bounded
retry policy. Texture completions include49HTTP403 and2HTTP404 responses. These
are content-retrieval failures, not GPU shader/compiler failures. Failure counters
at overlapping fetch/coroutine/policy layers must not be added as distinct requests.
No asset identities or service URLs are published.

There are64terminal CoreHTTP Easy_28 timeout warnings; the coroutine layer logs
65timeout INFO events, an overlapping observation. Their causes are unproved;
they are not all declared expected event-poll completions. A403 response alone
does not distinguish asset permission/server policy from client capability or
request correctness. Similar delivery families predate this session; no new
renderer regression or FPS cause is established. PPD122 delivery history and
PPD637 material retry contracts are relevant existing records.

The final arrival adds20HTTP403 texture completion warnings and3material403
callbacks, with no retry-exhaustion notice in that interval. Capability timing
and invalid-animation-joint notices also occur; source defaults allow invalid
joints, so those warnings alone do not prove whole-animation rejection. A legacy
teleport-request notice is emitted while sending, not as a failed response.
Notification-removal and shutdown control-avatar/inventory/statistics notices
remain in the private review. No decoder or mesh failure family is observed.

The useful open leads are repeated content delivery failures and the separately
unmeasured CPU cost of record expiry/admission work. Preserve complete raw logs
privately and avoid a new renderer change based solely on these counts. No code,
settings or paused worktrees are changed by this review.
