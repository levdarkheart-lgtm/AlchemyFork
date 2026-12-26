# Long-session scene loading — 21 December 2026

Source1cbad870fd33588c139da10cbcb08aab41db7549; [Issue157](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/157).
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
The independent local build/correctness/performance results follow. No
application integration, whole-viewer speedup or decoder replacement is claimed.

### Completed independent comparison

**pnj2k is worth a local viewer trial.** On this M1Max, its equivalent standalone
decode-to-U8 batches take44–47% less time than the installed OpenHTJ2K baseline,
approximately1.8–1.9times the throughput. This does not establish a scene-loading
or FPS gain, and it does not yet qualify a production decoder replacement.

The upstream clone remains clean. `cargo build --locked --release --target
aarch64-apple-darwin -p pnj2k-capi -p pnj2k-cli` succeeds with private build/cache
paths; Rust1.100.1, upstream release codegen-units1/thinLTO/runtime NEON dispatch,
no Rayon/mimalloc or oracle decoder. C++ adapters link the CAPI static library and
the existing pinned ARM64 OpenHTJ2K archive. OpenHT source72ea0450d2b522a88e7dbb9c1a9c164fb029c1f2,
archive SHA2566eb4385d291e3eebf666dd76a44bfaa418562a2d84336eba9fb6a6393e29360a,
is the installed Release/NEON/apple-m1-tuned baseline. PNJ uses its upstream
generic ARM64 release configuration, not target-cpu=native. Exact commands,
compiler/linker output, hashes and architecture receipts remain private. The
only adapter linker warnings are duplicate-lSystem notices; build exits are0.

A bounded read-only current-cache extraction supplies96complete textures
(43RGB/53RGBA,26reversible/70irreversible,4–2048pixels) and24naturally partial
textures (13RGB/11RGBA). It reads32,779,947source bytes in0.50s, checks selected
entry/prefix/body stability and makes no cache writes. Copies are anonymous,
local and never uploaded. The balanced size/component sample is not weighted
by this scene's texture frequency. Eighteen tracked public raw streams add
separate compatibility coverage. All138copied streams match their hashes/sizes;
all manifests and legal-present-header reduction bounds validate. The historical
November192/48corpus was not found and is not claimed as reused. First-version
extractor/parser guards were corrected and peer-reviewed before cache access.

Every request gets a fresh decoder with one codec caller; outer concurrency is
1or4. Both adapters produce top-down unsigned8interleaved pixels. The OpenHT
adapter uses the same safe input-copy/invoke_line_based interface as current
production. PNJ gets caller-owned output and no extra colour-conversion flags.
File reads, hashes and pixel dumps are outside measured rounds; output allocation,
normalization and worker creation/join are included. No production hot path or
diagnostic instrumentation is added.

Serial order per workload is OpenHT→PNJdefault→PNJforced-float→OpenHT, each
1warmup plus3measured rounds. Each command is bounded120s. The existing viewer
continues running, so CPU load is not isolated; no simultaneous codec builds or
other comparison runs compete. pmset reports no recorded thermal/performance
warning at either boundary, which is not continuous clock/frequency proof.

| Workload | Outer workers | OpenHT before/after median batch | PNJ default | PNJ forced float |
| --- | ---: | ---: | ---: | ---: |
| 96full-resolution requests | 1 | 3,672.8/3,664.4ms | 2,053.6ms | 2,015.4ms |
| 96full-resolution requests | 4 | 1,094.2/1,022.6ms | 559.9ms | 557.2ms |
| 384mixed-resolution requests | 1 | 6,046.6/6,046.5ms | 3,259.4ms | 3,252.2ms |
| 384mixed-resolution requests | 4 | 1,570.9/1,569.9ms | 845.6ms | 848.7ms |

Mixed means independent requests for full and reduced resolutions of the same
96complete inputs, not reuse of one decoder across refinement. Time reductions
use the midpoint of the two OpenHT medians. Control drift is0.23%,6.55%,0.002%
and0.06% respectively; even the faster full/four-worker control remains far
slower than PNJ. All16timing commands exit0 with zero decode failures. No timing
claim is made for partial inputs while reconstruction equivalence remains open.

### Output compatibility and remaining boundary

Separate9command correctness runs cover384complete+96partial+72public requests
per codec. All552requests per codec decode successfully with matching layouts.
Both PNJ modes exactly match104complete reversible requests and4partial
reversible requests. Complete lossy output differs in8,014of402,289,360bytes,
always by1. Public lossy maximum is also1; default changes5,049bytes versus43
for forced float. These are differences from OpenHT, not an external truth oracle.

Partial lossy output differs more: maximum51, with30of96partial requests/12of24
images exceeding1;16requests/6images exceed8;2requests/1image exceed32. Maxima
at reductions0/1/2/3 are51/40/26/24. Forced float reduces changed bytes from
3,568,124to2,542,620of108,288,640 but does not remove those larger differences.
PNJ documents rollback of incomplete coding contributions; OpenHT exhausted
arithmetic bytes are filled differently. That is a plausible reconstruction-policy
explanation, not proof either output is wrong. Partial textures are ordinary
viewer input, so this needs explicit review before adoption.

Before a local viewer trial, qualify5component bake/auxiliary channel ranges,
row orientation, progressive byte limits and status semantics; maintain existing
cancellation/exact-generation ownership and completion retirement. Decide fast
raw-cache compatibility explicitly so old previews cannot mask a new decoder.
Malformed/truncated/resource-limit checks, Rust/toolchain/static-library/license
packaging and other supported Apple Silicon SIMD paths remain. No additional
decoder fallback is proposed. Only the installed OpenHTJ2K pixel route remains
in the product. A faster codec will not repair HTTP403 responses or remove the
native downstream publication budget; measure useful visible loading only after
an independently qualified viewer integration.
