# Long-session scene loading — 21 December 2026

Source1cbad870fd33588c139da10cbcb08aab41db7549; [Issue157](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/157).
This is a check of the owner's existing session, not a matched before/after
performance experiment. No cache or viewer setting was changed.

## What the actual session establishes

Group Translation Review70220/source62dbd6af1c started07:52:48UTC. Its product
source matches1cbad870fd. The intake log spans07:52:48–11:49:49UTC,59,417lines,
15,380,139bytes, SHA25604a993751f7ab5d6d0480406f0f3b9f362140974bf54e42d9fc901cac5cfd831.
All2793decode samples,1415pressure samples and1416publication samples were
parsed. Region handles identify repeat visits without exposing location details.
Initial Home arrival is07:53:09; returns are08:19:11 and11:40:42.

| Home visit | Mean decode-admission wait | Mean decode wall | Sampled peak waiting for decode | Sampled peak ready/create queue |
| --- | ---: | ---: | ---: | ---: |
| Initial | 1.65s | 21.4ms | 694 | 4,248 |
| Return1 | 1.51s | 21.8ms | 765 | 5,076 |
| Return2 | 1.26s | 23.4ms | 556 | 4,350 |

These are global cumulative-counter differences near arrival, not scene-owned
jobs, individual visible textures or time until the scene looks complete.
Counter endpoints are07:53:06–07:54:06,08:19:07–08:20:10 and
11:40:40–11:41:41UTC respectively. Queue peaks use sampled rows in the nominal
first minute; publication samples can miss intervening peaks. Same-second log
ordering is retained for counter baselines. Workload/camera/demand differ;
the last return starts fewer decode jobs. Short visits elsewhere can include
the following teleport's work and are not used for scene-specific comparisons.

The Home data does not show progressively longer decode-admission waits as the
session ages. It also cannot disprove the reported visible loading difference.
Across the whole intake, decode waiting reaches4,623jobs and sampled oldest wait
15.54s; ready/create pending reaches11,204images. Final cumulative completed
decode jobs124,132 average2.20s admission wait versus16.7ms decode wall.
Wall time includes metadata, allocation, codec, copying and locking, not just
codec CPU. Jobs include refinements/repeats, not unique textures.

All sampled general low-memory/over-budget flags, thermal and Low Power Mode
flags are clear; discard bias remains1. Minimum sampled OS available memory is
13.9GiB and process headroom36.6GiB. This does not certify every intervening
instant. The separate decoded-ahead budget limits concurrency to2 in26logged
samples. Those are state samples, not a duration or percentage. No timer or
visit-count policy reduces decoder workers merely because the session is old.

## Cache reads, decode and upload are distinct

Ordinary UUID textures first enter LOAD_FROM_TEXTURE_CACHE, reuse available
codestream prefixes and request missing byte ranges over HTTP; successful new
bytes are written back. Existing write epoch/retirement safeguards remain.
The actual runtime announces OpenHTJ2K0.27.0, one caller thread per image.
OpenJPEG is retained for header parsing/encoding/cache compatibility, not pixel
decode. There is no source finding of a general cache-bypass route on teleport.

Disk-cached does not mean GPU-resident or raw-decoded. Ordinary decoded pixels
are released after creation; unreferenced/saved images have bounded lifetimes.
Revisiting can legitimately require disk IO, decode, staging and GPU publication.
Startup also has a100ms texture-fetch allowance/prefetch opportunity whereas
normal display budgets approximately2–5ms/frame. This is a real login/revisit
asymmetry, not a quantified explanation of this user's scene.

The native ready/create queue is FIFO with explicit per-frame/inflight limits
(defaults16uploads/32MiB per frame and32uploads/64MiB inflight). An inadmissible
head keeps its pixels for retry. Busy-main alone does not trigger the true
low-memory1upload/frame clamp. Credits retire on GPU completion; source
publication follows command ordering. Reducing codec time alone may simply move
more work into this downstream queue. The decode queue is also FIFO; changing
fetch priority does not reprioritize an already queued decode. Obsolete queued
captures retire as cancellation permits; a running codec invocation is not
preemptible. No unbounded old-place HTTP queue was established: teleport clears
existing fetch workers.

Publication finalized/native_create_retries do not count asynchronous worker
completion in this source. In the intake, dequeued220,885 equals worker
posts218,232 plus redundant skips2,653; finalized2,653 equals skips. The lower
finalized number is not evidence that218,232uploads were lost. Similarly, the
legacy Texture Console cache-hit counter includes completed misses and cannot
establish a byte hit ratio. Default INFO logs omit per-texture cached bytes and
clean disk-only latency; this report cannot supply those numbers.

## Two concrete cache findings

1. **Confirmed bookkeeping defect, PPD864.** Lazy purge keeps an old entry
   snapshot between collection and later removal. A normal progressive write can
   grow the same UUID at the same index in that interval. Removal validates only
   UUID/index and subtracts the old body size although it deletes the current
   body/map entry. Actual-source positive control passes15checks; the rewrite
   control has23passes/1failure: after100→200byte growth and removal, total400B
   while map/index/files all contain300B. ASan/UBSan are clean. This is an
   accounting failure, not a memory-safety report. The next collection rebuilds
   totals, so unlimited accumulation is not established. Inflated pressure can
   request an early collection; collection first repairs accounting but can still
   evict toward80% if true usage lies between80% and100%. No live drift or specific
   unnecessary eviction is proved by the available log.
2. **Inherited approximate read-recency policy.** updateEntryTimeStamp returns
   without recording a read while allocated header slots are below75% capacity,
   regardless of independently high body-byte usage. The policy predates this
   native port and is explicitly intentional in source. At12:05:05UTC, a read-only
   metadata sample has262,235allocated slots (25.01% of1,048,576),129,337active
   records and17,497.6MiB body bytes (90.44% of the logged rounded19,347MiB limit).
   All positive records have valid size relationships; before/after fstat/header
   agree. This unlocked persisted sample can trail live memory and does not prove
   all body files exist or the live counter is correct. It does establish the
   relevant low-header/high-body configuration. Reads can fail to make a recently
   revisited texture look recent to body eviction. That is a retention limitation,
   not proof Home assets were evicted or an instruction to rewrite the cache.

Key owners: lltexturecache.cpp updateEntryTimeStamp1299, openAndReadEntries1377,
purgeTexturesLazy1697, writeToCache2056 and removeEntry2401;
lltexturefetch.cpp cache load1316/1399, missing-range1613, cache write2079;
llviewertexturelist.cpp teleport clear821/918, create scheduling1323–1400;
llimageworker.cpp/llthreadsafequeue.h decode admission. Source is authoritative
if line numbers move.

## Delivery failures and log coverage

The intake includes144actual texture HTTP403 Forbidden outcomes, followed by
fail-harder/missing-result handling; these are neither decoder errors nor normal
successful cache hits. A later watched prefix through12:07:32 adds7such outcomes.
The log alone does not identify their underlying server authorization cause or
prove which demanded visible textures are affected. Failed-first-load versus
failed-refinement flags can persist on surviving image objects across teleport;
that is a separate, previously tracked PPD774-related lead, not general cache
corruption. There is no observed DECODE FAILED marker in the inspected prefix.

The isolated higher-resolution-than-requested callback warning is in the decode
success branch. The image-create warning is a downscale path. Periodic main
admission counters have failed/canceled/width_denials0; auxiliary display-post
exactness guards report main_display_owner=false. These do not establish failed
GPU allocation or command execution. Animation/missing-joint/content warnings,
material failures, malformed event-poll success payloads, retry exhaustion and
unresolved mirror publication predicates remain separately classified privately;
they are not all declared expected. No ERROR/FATAL/crash indication is observed
through that cutoff. This is not a clean-log or whole-product correctness claim.

The log was retrospectively scanned from startup and continuously followed only
from11:48:57UTC onward. The existing viewer is still running; Quit/crash review is
pending. Exact private receipts and outstanding coverage are in the task ledger.

## pnj2k comparison

Owner additionally requests testing [pnj2k](https://github.com/AlchemyViewer/pnj2k).
Pinned source main79ea20a8f5e14b0086538a2f9615972b3724b388 is a separate native
ARM64-capable Rust codec, version0.3.0/CABI7, MIT OR Apache-2.0. Its published
claims are not a measured comparison with our pinned OpenHTJ2K on M1Max.
Independent local build/correctness/performance results will be appended; no
application integration, performance claim or decoder replacement is made here.
