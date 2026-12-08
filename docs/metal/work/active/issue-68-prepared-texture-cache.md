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

## Measurement preparation and retained setup failure — 2026-12-08

Source is `5d11a069b154178206ced781ef66a44227cc901f`; application sources remain
unchanged. Doctor and canonical first configure/build exit 0. First staged 69841
passes 346 ARM64 slices, embedded source/OpenHT receipt/import checks, strict
ad-hoc signature verification and matching dSYM UUID. Built-in metallib is
`f58f3653ca0115070f90495c04c34b42e3fe742d90fa9fe2db21ec605aefeb4a`.
Private analysis tools pass 37 synthetic checks at the initial combined run;
later additions have their own receipts. These are preparation, not cache results.

The first normal-profile Home launch (`runtime/runs/20261208T000157Z`, PID 24381)
reaches the world, proves actual OpenHT 0.27.0, native fullscreen/drawable
3456×2168, selected/effective Spatial 75%, retained ACES/HDR and 14.79× effective
headroom. Continuous watch starts at byte 0 and ends process_absent after normal
Quit: 3248 lines, 80 WARNING, no ERROR/FATAL. Asset/material delivery warnings
remain separate from cache research; no new renderer repair is attributed.

That run is a **failed measurement setup**: no Texture DEBUG rows appear.
`AL_ENABLE_RELEASE_DEBUG_LOGGING=ON` alone is ineffective outside an `Alchemy Test`
channel (`indra/CMakeLists.txt`: dependent option). The cached INTERNAL value is
not its effective value. Actual Release compile commands still contain
`LL_DISABLE_DEBUG_LOGGING=1`. This is an operator setup error, not a confirmed
product defect. No reuse conclusion or qualified performance result uses it.
Canonical reconfigure with channel `Alchemy Test Cache Research` exits 0 and the
actual Release texture-fetch compile command now excludes the disable macro;
the corrected build is underway. No normal cache/profile logging override was
written. Bundled diagnostic logcontrol changes affect only a private staged app.

Initial arrival can log `LLAgent::setRegion` before its name/UUID is assigned.
Neighbor SimulatorFeatures callbacks cannot prove current arrival. Private
read-only proof will instead join the movement handle to a fresh supported
LLFloaterAbout.getInfo current-region reply, retaining only an anonymous alias
and handle hash. No camera information or raw About/position reply is persisted.

## Corrected build and external live-test blocker

Corrected canonical configure/build both exit 0. Staged `Alchemy Test Cache
Research.app` is 69841/source `5d11a069b154178206ced781ef66a44227cc901f`, executable
SHA256 `9a7ee7890890cf71bd7860e0dfc51fdc4e3dc932d99a1b73fc3316f274c428b3`.
346 ARM64 slices, embedded source/OpenHT receipt/imports, strict ad-hoc signature
and matching dSYM UUID `8536B2B2-BF69-3880-BC72-904368B614C8` pass. Shader hash
remains the accepted value above. Exact build/signature/decoder receipts remain
private under `artifacts/metal/issue-68/`; this is a diagnostic app, not a release.

Second normal-profile run `runtime/runs/20261208T002334Z`/PID 39832 proves real
Texture DEBUG events, actual OpenHT 0.27.0, current Home alias/handle through the
read-only API, and all 415 live visual controls equal to the initial stored map.
The Mac then presents a real external blocker: CUA reports the Mac is locked and
automatic unlock failed. Owner unlock is requested. No fullscreen proof or
`ready.json` is created and the controlled visit plan is **not started**.
Data-only LLDB setup attach times out at 60 seconds before reading Midday; no
Midday proof is invented. Its orphan debugserver is identified by invocation and
start time against the attach log, terminated with SIGTERM and verified absent.
Normal viewer Quit succeeds; final byte-0 watch is process_absent/Goodbye,
30,448 lines, 97 WARNING, no ERROR/FATAL. Known asset/material delivery symptoms
remain separate; no warning family is silently discarded.

The normal profile's complete 415-control stored map is read again after both
Quits and is unchanged. No profile logging override, cache purge or experimental
graphics setting is written. Both owned viewers/watchers and the failed debugger
helper are closed. No trace, GPU benchmark or repeat-visit performance run exists.

## Independent preparation completed while screen access is blocked

- Latest private analysis checks: 64 pass; controller/region proof: 17 pass.
  Real log parsing adds zero malformed envelopes: 3853 observed accepted-success
  rows, 3657 paired starts, 196 unmatched successes. These are **locked setup-only**
  observations; there is no numerical logger-loss rate or qualified reuse census.
- Read-only current-cache observation selects 3572 observed IDs within a 1 GiB
  encoded-byte cap, stable before/after: 1682 complete, 1266 partial, 305 absent,
  310 byte-bound exclusions and 9 parser/EOC rejections. Rejections are eligibility
  failures, not an attributed new viewer defect. Exact IDs/content remain private.
  1258 paired episodes are compatible with complete current cache content; none
  has a recorded historical decoder-input SHA. Default-fetch type alone cannot
  prove absence of CPU raw/sculpt/aux consumers.
- An independent CPU-only replay uses 46 complete current-source inputs sampled
  deterministically across observed size/component bins, not a random workload.
  All source hashes, output geometry/components, dump lengths and five measured
  samples per case validate; no per-case errors/failures. Sole OpenHT 0.27.0,
  one worker/one codec thread, one warmup, five rounds: median complete-corpus
  envelope 2306.226 ms. No viewer/build/GPU benchmark runs concurrently.
  This envelope includes decode setup/copy/allocations/interleave; it is not pure
  codec CPU time, loading latency, cache benefit or a native I/O result.
- That selected corpus contains 16,905,510 encoded bytes and 155,395,072 actual
  original-component raw bytes (9.192×). Tight RGBA base size would be 177,751,040
  bytes (10.514×), excluding mips/padding/metadata/raw-aux needs. Actual prepared
  write/read, cache growth/eviction and B/C costs are still unmeasured.

Decision remains **unresolved**, not no-go: missing/lossy observations and a locked
setup cannot establish realistic eligible reuse or reject an optimization. No
shipping cache, Metal I/O owner, new preference or dormant prototype is added.

Next after owner unlock: relaunch the exact corrected app with byte-0 watch;
verify native fullscreen/3456×2168, active Midday and stored/effective controls;
create the guarded readiness receipt; execute the prepared Home/Club repeats,
normal Quit and second normal relaunch with the existing cache. Collect a bounded
INFO-only CPU loading control, then decide whether actual reuse supports A/B/C.
All private helpers, destinations and pixels remain ignored/local. No push,
issue closure or publication is authorized for this new scope.
