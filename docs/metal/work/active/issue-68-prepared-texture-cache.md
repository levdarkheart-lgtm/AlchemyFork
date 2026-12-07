# Issue68 — prepared texture-cache and Metal I/O opportunity

Status: doing. Owner selects issue68 and explicitly requests a branch from main.
Branchcodex/issue-68-prepared-texture-cache is isolated at
/Users/dekstroza/.codex/worktrees/issue-68-prepared-texture-cache/Alchemy,
baseff3aae2cdc0c6f7733338cefa661bed401197e0b, freshly fetched main. No other
worktree is changed. Issue68 and parent57's corrected gates are read before work.
No push/publication approval for this new scope. Preserve closed92/Alpha14's
unmonitored dispatch; this task does not resume release monitoring.

## Complete intended result and decision boundary

Deliver current-source loading-stage attribution, realistic repeated prepared-byte
reuse, bounded storage/invalidation estimates and a source-pinned go/no-go result.
If a credible opportunity exists, compare A: existing encoded cache/OpenHT decode/
native upload, B: identical prepared pixels with ordinary asynchronous read/upload,
and C: the same prepared bytes via Metal I/O. Benefit in B is not proof of C.
A supported negative/no-opportunity finding completes investigation without a new
cache. Do not select architecture before the missing workload evidence.

A promoted implementation must keep ordinary eligible immutable fetched2D texels,
discard/mips/component semantics, sRGB/linear views, alpha/picking and metadata
correct. Original encoded cache and soleOpenHTJ2K decode remain authoritative for
cold/ineligible/raw/aux/sculpt/mutable cases. Late demand, superseded generations,
IO failure/cancellation, eviction and shutdown retain old visible pixels and settle
every request/resource/frame-budget credit exactly once. Bound writes/disk/memory;
validate content identity/layout/checksums and atomically publish complete entries.
No partial GPU result, unsignaled wait, render-thread blocking, fake CPU callback,
quality loss, unsupported-feature removal or speculative backend is acceptable.
Verified platform limits, missing integration and unqualified cases stay distinct.

## Source contracts and retained evidence

Current encoded cache is not GPU-ready; FastCache is a1024byte raw preview.
Ordinary native preparation converts the CPU base and creates GPU mipmaps. Those
mips are not an existing reusable CPU product. UUID/discard alone is not a content
key: progressive bytes can alter pixels at identical dimensions. Preserve original
components even if RGB expands toRGBA and bind-time linear views reinterpret sRGB
storage. CPU raw/aux/sculpt callbacks and alpha/pick facts remain independent.
PPD467/488/489/770 retain publication/worker/withdrawal contracts; asset774 and
Spatial800 remain separate. This enhancement does not invent a defect record.

Historical warm-cache source6404f9/Nov12 shows substantial decoder CPU bursts but
no current hit/reuse census. Dec1 issue46 proves streaming without repeated-key
joins. World/shadow source-cache charges are not decoded-pixel-cache opportunity.
A192image size-balanced old corpus suggests~9.48×raw/~10.84×RGBA base bytes over
compressed; these are dimension-derived estimates, not natural workload storage.
Apple's WWDC22/10104 demonstrates MetalIO onM1Pro; capability must still be checked
by actual queue/file creation and final completion/error on thisM1Max. Optional
Metal compression does not decodeJ2C. Current256byte staging rows do not establish
an identical MetalIO restriction. No nativeIO path is selected/executed yet.

## Missing measurement and bounded protocol

1. Existing5s decode admission and10s native publication counters establish
   aggregate pressure; LLTrace cache hits mix preview/encoded data. Existing
   Texture DEBUG events can join successful decode episodes but normal Release
   compiles them out. Use existing AL_ENABLE_RELEASE_DEBUG_LOGGING in a separately
   identified diagnostic build, not new shipping instrumentation. No timings from
   verbose logging are an unbiased performance baseline.
2. Join each Decoding to successful DecodeFinished, never count worker Decoded or
   RequestFinished as extra decodes. Keep UUID/content digests private. Require
   AllData plus complete matching encoded bytes/hash before complete-source reuse;
   count partial/progressive and target-discard repeats separately, with upper-
   bound eligibility when raw/aux consumers are unknown. Cache LRU timestamps do
   not measure reads below75%occupancy and are not a substitute.
3. Read only observed cache entries; validate declared/header/body sizes, EOC,
   dimensions, legal reduction and stable file/index observations. Copy private
   component inputs only when needed. Do not clear, purge or rewrite owner caches.
4. Snapshot stored/effective normal-profile graphics before measurement, use exact
   binary/actualOpenHT0.27/nativefullscreen/activeMidday and continuous byte0watch.
   Compare initial load and repeated Home/Club visits, then a normal relaunch with
   the same existing cache. Keep all destinations/asset identities/private traces
   local. No camera coordinates/avatar counts are collected. Retain normal quality,
   acceptedHDR, and restore/read back any necessary temporary control changes.
5. Serialize builds, CPU/GPU benchmarks and live capture. Use aggregate counters
   plus bounded qualified CPU evidence for stage attribution. DEBUG second-scale
   timestamps cannot supply precise per-asset latency. Distinguish warm OS cache,
   actual encoded-cache reads and unknown storage-cold state; no fabricated cold run.
6. If reuse justifies a prototype, quantify creation/write/invalidation/eviction,
   hit/miss/disk/native memory, CPU raw consumers, mip work and readiness/failures.
   B must improve complete loading cost over A with equal output and bounded costs;
   C must independently beat B. Stop/remove exclusive prototype wiring if warm
   cache, low reuse or total cost removes the advantage. Standalone cost estimates
   and native fixtures do not establish viewer performance or feature completion.

## Initial observations and next action

Doctor exits0 on actual DarwinARM64/M1Max64GiB; Apple7/UMA and~55.66GBrecommended
working set are observed, not a prepared-cache budget. No viewer is running at
intake. Application code atff3aae matches qualified69835/application02f2a except
an already qualified preferences test fixture; no stale HDR baseline is chosen.
Root exclusively owns tracked sources/docs, build and runtime. Three agents own
private parser/cache-observer/OpenHT-only CPU adapter preparation. No source
instrumentation/cache architecture, new viewer run or performance result exists.

Next: configure/build the existing DEBUG-enabled diagnostic candidate from this
pinned branch with canonical tools and verified OpenHT receipt; prepare private
read-only episode/content joins, qualify the exact app, then collect the missing
normal-profile repeated-visit evidence. Scope remains local until owner acceptance.
