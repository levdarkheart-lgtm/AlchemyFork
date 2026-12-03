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
