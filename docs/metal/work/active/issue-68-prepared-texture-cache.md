# Issue68 — prepared texture-cache and Metal I/O opportunity

Status: owner-approved rejection published; issue68 closed as not_planned with wontfix, branch pushed and draftPR93 open. Independent retained repairs still await owner verification; no merge or release. Owner selects issue68 and explicitly requests a branch from main.
Branchcodex/issue-68-prepared-texture-cache is isolated at
/Users/dekstroza/.codex/worktrees/issue-68-prepared-texture-cache/Alchemy,
baseff3aae2cdc0c6f7733338cefa661bed401197e0b, freshly fetched main. No other
worktree is changed. Issue68 and parent57's corrected gates are read before work.
At intake no push/publication approval existed; the owner now explicitly authorizes
this issue branch and findings. Preserve closed92/Alpha14's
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
   Retained B must improve complete loading cost over A with equal output/bounded costs;
   retained C must beat A and independently beat B. Stop/remove exclusive prototype wiring if warm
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

## Owner unlock and qualified repeated-visit evidence — 2026-12-08

Owner unlocks and authorizes autonomous continuation. Native sources/tools at
local documentation HEAD `91de9ce979677fc0c94958d6377e85a010691620` are byte-identical
to the measured build's `5d11a069b154178206ced781ef66a44227cc901f`; no rebuild is
substituted. A bounded idle assertion keeps screen/system awake during this task,
without changing authentication preferences or bypassing manual lock. Its private
PID receipt requires cleanup before handoff; per-viewer assertions end with PID exit.

Run `054528`/PID41632 qualifies actual fullscreen/3456×2168, active Midday by
matching-dSYM data-only read, HDR14.79×, actual OpenHT0.27 and all415 live/stored
visual controls. First private-driver attempt stops90s waiting for a normal
TeleportViaSLAPP confirmation: `LLAgent.requestTeleport(skip_confirmation=true)`
still selects that command route. Retain incomplete phases; root accepts the
authorized prompt once and recovers Home. The corrected driver uses the existing
local `LLTeleportHandler.teleport` API and passes19 synthetic checks. This is a
private test-driver correction, not a renderer repair or notification preference.

The successful five-phase sequence is05:55:10–06:00:23Z, including transits. It
completes Home/Club/Home/Club/Home and normal Quit; byte0watch ends absent/Goodbye,
604WARNING/0ERROR/FATAL. Native worker/immediate upload failure totals remain0.
All415 stored visual controls remain unchanged. The earlier failed attempt,
manual recovery, initial GUI/debugger setup and prior inputs are excluded from
this controlled sequence. Verbose observer timings are not performance baselines.

Parser observes15357 paired successes in that sequence, including11143 partial
inputs.2871 full-source ordinary candidate observations cover2049 IDs. Read-only
post-Quit mapping qualifies all2049 as complete/stable (726,728,903 encoded bytes).
Independent combiner admits2571 conditional current-snapshot associations:1750
discard0 and821 reduced target-quality observations. Their unique tight RGBA
base keys occupy5,876,269,056+665,442,328 bytes, excluding mips/padding/metadata.
One shared-budget observed-sequence LRU models0/0/27/300 hits at256/1024/2048/4096
MiB; at4096MiB it models885,772,288 read and6,952,491,032 write bytes. These are
conditional models, neither actual cache performance nor population bounds.
No historical input hash, CPU-consumer eligibility or measured invalidation rate
is inferred; a small uncompressed cache may churn and needs the actual cost check.

Retain two further private-helper setup failures: `060623` misses STATE_STARTED
in its best-effort log and exits1 despite in-world UI; `061031` initially addresses
the LEAP command at the outer envelope instead of `intro.data.command`. Both quit
normally with continuous watch. Corrected helper subscribes to supported
`LLStartUp.postStartupState`/`StartupState` events and observes actual STATE_STARTED,
so readiness no longer depends on a log row. No viewer code/logging behavior changes.

Normal relaunch `061154`/PID48124 uses the same9a7ee executable, existing profile/
cache and actual runtime OpenHT engine string; prior same-binary pixel-call marker
and linked receipt remain pinned (this run's one-time marker is absent). Fresh
fullscreen/Midday/HDR/all415-control proof precedes the three-phase60/60/15s
Home/Club/Home sequence. It completes and quits normally; byte0watch ends absent/
Goodbye,258WARNING/0ERROR/FATAL and all415 stored visual controls unchanged.
Cross-run content/reuse analysis is next. Neither run is storage-cold.

Private B/C shared-buffer transport source is prepared/static-reviewed but remains
uncompiled/unexecuted. Both paths use identical preparedRGBA bytes and common
private texture upload/GPU mip generation; C must finish IO successfully before
consumer submission. This is a bounded component experiment, not a shipping cache
or proof of viewer integration/CPU callbacks. Next: qualify INFO-only same-flags
profile app, capture loading CPU evidence, close it, then compile/run component
costs with exact natural input/pixel pins and decide whether to retain a prototype.

## Cross-run opportunity and INFO loading capture — 2026-12-08

Two qualified normal-profile runs share892 complete current encoded snapshots;
all892 observed snapshot hashes agree. This is not historical decode-input proof
or an invalidation-rate denominator. Combined conditional cohorts contain2670
D0 and1254 reduced target-quality episodes. One shared observed-sequence LRU
models0/16/50/662 hits at256/1024/2048/4096MiB. At4GiB it charges3262 misses,
1,861,558,272 read and9,796,829,464 write bytes. At1GiB it charges3908 misses and
11,610,939,672 write bytes. Missing log events can alter recency and associations;
these are conditional prospective models, not measured cache hit rates or bounds.
Raw/aux eligibility, historical content hashes, checksums/layout and write/read
costs remain outside that model. Small uncompressed capacities may churn.

INFO-only same-flags69841 app uses source5d11/exe8b944bc4ee2a4796a8396d03bce4598
893d1df43f89e7ef56d12cbf4bee3a057, the same accepted shader/source/dSYM/OpenHT0.27
as the diagnostic executable, shipped INFO control and a fresh strict signature.
Run062354/PID58594 qualifies actual pixel decoder, native fullscreen/Midday/HDR
and415 effective controls before capture. Settled first60s recording is retained
as a control: navigation was not coupled before its time limit, so it cannot
attribute loading. Both collectors exit1 because their fixed GPU-family coverage
check rejects the exported table; neither is reported as a successful GPU capture.

Replacement capture is programmatically coupled to owner_cue_ready at06:33:02Z.
Actual CPU rows cover06:33:00.823–06:34:01.454Z: Home03–18, authorized transit18–35,
then Club.258455 target CPU rows span60.350s, maximum sample-start gap0.034003s;
Running/blocked weighting and raw stack/schema qualification remain separate.
Controlled Home15/Club75/Home15 sequence completes/normalQuits, kernelPID absent;
byte0watch seesGoodbye,275WARNING/0ERROR/FATAL. All415 stored visual controls
compare unchanged. Do not infer frame tails, storage-cold behavior or GPU activity
from CPU row counts, recording duration or requested profiling settings.

After normal Quit, private native B/C fixture first compile fails on SDKMacTypes
Point naming collision; rename its time-point aliasClockPoint and recompile exits0.
Exact revised source22ffa3ad0579b252c67610684ce4d643d8429d10f3cd7511ccbd0f8aef5bc831,
ARM64 binary18217ed5a425c06e29dfe963f38c3bba0b608369e776547ea146503dedd8d696;
Foundation/Metal/system imports only. Private wrapper missing-parity fail-closed
gap is repaired and syntax-checked at12780efc8e93dd9220e8f3e75c3be70136504f3ca77ab60f69f2fdce6b793c5c.
Native queue/file/completion/parity/timed execution remains unrun at this checkpoint.

A deliberately favorable component selection contains17 qualified conditional-hit
keys:13x2048RGB,3x1024RGBA,1x1024RGB,224MiB paddedRGBA base. All17 fresh read-only
encoded copies remain complete/stable/hash-identical. They represent38 modeled
hits/436,207,616 read bytes of662/1,861,558,272 total, not a random or representative
workload sample. Current-snapshot association limits still apply. Next: finish
CPU attribution, serialize OpenHT replay and exact prepared-pixel B/C native costs,
charge original-component raw rehydration/creation/writes and choose next scope.

## Measured component result and bounded B-only prototype admission

Qualified CPU analysis resolves every process/thread/stack reference forPID58594.
Loading has258.455s aggregate Running sample weight over60.350s target span;
OpenHT inclusive164.195s/63.53%, decode context169.184s/65.46%. Settled control
has44.484s Running weight and0OpenHT. Transit17s contributes25.605s OpenHT;
captured first26.454s Club contributes138.590s. These statistical thread weights
are not wall-stage latency, full-dwell loading time or proof of a bottleneck.
Inclusive groups overlap; scoped raw/upload/cache/network labels omit helpers.
Eight synthetic analyzer controls pass; raw XML hashes match retained receipts.

PPD811 confirms the collector compares numbered raw GPU enum names with an
unnumbered whitelist. Normalize only ASCII numeric prefixes; never trust fmt or
relax PID/span/malformed/positive-frame/gap gates. All47 focused and289full tools
checks pass (one optional skip) using qualified projectPython/PyYAML. Initial
full-run failure for missingPyYAML/stale index remains retained. Both original
recordings pass separate offline requalification after repair, without new
xctrace calls or rewriting original failed collection receipts. Owner verification
and publication stay pending for this tooling repair.

Real AppleM1Max queue/file creation and final successful MetalIO completion pass.
Separate Metal-validation17-case/one-round gate verifies exact CPUShared/GPUbase
and B/C every-mip parity before/after, missing-file and ordinary-short-read controls.
Validation-off5rounds complete170expected timed cells/85pairs, no errors or dropped
adverse pairs. Ordinary B corpus owner medians51.561ms versus C55.842ms; total
B257.236ms/C275.439ms, Cslower70/85pairs. Both include common private sRGB texture
blit/mips and completed GPU consumer. This warm-file fixture establishes no C
benefit under current repeat-visit conditions; it does not prove cold-storage or
all-file-size behavior. No production MetalIO owner/event bridge is selected.

Exact same17 inputs through sole pinned OpenHT0.27 have0case errors, five samples
per case and median decoder-envelope corpus2952.078ms. All dimensions/components/
reductions/encoded hashes/raw lengths pass. CPUadapter interleaves top-down;
independent normalization produces bottom-up straightRGBA with RGBalpha255 and
256-byte padded rows, then exactly recovers original3/4 components. Original raw
179,306,496B/encoded21,246,680B/prepared234,881,024B. This favorable corpus is
not a whole-workload sample, and Adecode-only versus Bcomplete is not measured
viewer A/B latency. GPU mips and actual callback/publication behavior remain to prove.

Raw cost nativeARM64/O3 binary4577da7ba66990a0cb145d7764bf4fd48e3a2522896fe766c2f8861f976287ee,
source55883ef0, completes85timed cells/five rounds under independent external
wall guard. All real original-component roundtrips pass and C++ prepared hashes
match independent Python reference pins. Corpus median creation/allocation/flip/
expand/checksum/write/file+directoryPOSIXfsync/rename197.263ms; read/validate/
CPUraw reconstruction154.782ms. Component medians include96.431ms write checksum,
28.966ms filefsync,32.012ms raw compaction and96.713ms read checksum. B already
charges read, so adding whole raw-read owner would double-charge. POSIXfsync is
not F_FULLFSYNC, physical durability or storage-cold throughput qualification.

Decision: current on-CPU decode work, conditional repeated keys and charged
component gap support one bounded ordinary-read prototype. They do not establish
net viewer gain. Target4GiB persistent preparedRGBA cache, at most64MiB queued
writes and bounded per-entry/read memory. Only explicit asynchronous ordinary
FTT_DEFAULT/full-input primary3/4-component requests may access it; synchronous
snapshot/editor/direct calls and aux decode remain on soleOpenHT. Keep COM data,
actual effective discard, signedness/precision and bottom-up original raw output.
Key actual locked consumed encoded bytes plus effective decode geometry/parameters,
pinned decoder identity and transform version. Validate all header/layout/hash
fields before hydration; any failure goes through normal OpenHT without changing
its errors or callbacks. Writes are bounded/asynchronous/atomic, readers pin an
opened immutable generation, and eviction/shutdown settle each owner once.

Preserve upstream408fd6c014e6e3b2b90dfe61265f34df0628f450 llimageworker.cpp primary/
aux locks, genuine raw completion/responder ownership and llimagej2c.cpp wrapper
error/decodeFailed semantics. Prepared storage is new; nearest original producer/
consumer remain that primary raw decode and ordinary native staging/mips. Current
codec also serves synchronous snapshots, so it must have explicit scoped worker
eligibility rather than a global filesystem hook. No GPU wait/publication bypass,
encoded-cache replacement, quality change or decoder fallback is introduced.
Next: implement storage owner plus scoped worker/codec/config integration, prove
real hits/callbacks/relaunch/miss/storage/failure behavior and paired loading cost.


PPD812 records a source-confirmed control/mutex coupling in the first uncompiled
storage prototype. Main snapshot/purge calls can inherit owner filesystem latency.
Initial source/hash and independent finding are retained; correction changes
per-frame reads to trySnapshot and purge requests to atomic notification. Keep
joins at startup/reconfiguration/shutdown distinct from per-frame control work.
No runtime stall or cache performance is attributed to this unbuilt source.

PPD813 records the first-source queue metadata bound gap: raw64MiB alone permits
millions of tiny jobs, while disk-entry capacity is only checked at publication.
Add256pending writes across copying/queue/active owner before allocating metadata;
keep byte, deduplication, eviction/purge and shutdown credits independently bounded.
No runtime exhaustion is attributed to the uncompiled prototype.


Storage owner1584c7c567 is integrated as6f97483b78; three-file source/test handoff
has15 declared Catch2 cases, not yet compiled/run. Root wires scoped ordinary
fetch permission, codec COM/header/clamp/geometry validation and real raw hit,
startup/restart controls, final settled telemetry, immediate/startup purge and
old-location purge via the existingGeneral worker. Candidate is default-off while
qualification is pending; all original paths remain functional. Bounds are4GiB
managed disk,64MiB payload/entry plus256byteheader,64MiB queued copies,
256pending writes and256MiB transient owner/read bytes. Main status uses trySnapshot;
purge notification is atomic. Persisted mtime recency is updated on workers.
Header+actual encoded bytes+effective geometry/decoder archive/revision identify
entries; actual native upload/mips remain on their existing owner and credits.
Root adds actual codec hit/COM/discard/exclusion/corruption fallback and worker
scope/aux/thread-local/throw-restoration tests. Temp paths canonicalize their own
newly created dirs before no-follow traversal; no owner cache is purged for QA.
Read telemetry counts indexed full spans, write telemetry published entries;
neither is physical I/O or exact partial/temp traffic. Wall/CPU experiment costs
must include failed/canceled work separately; do not infer them from these counters.
First native syntax-only ARM64/C++23 snapshot passes; complete canonical build,
real tests, runtime positive-hit/quality/callback/relaunch/miss/storage and paired
performance gates remain unrun. Source IDs/tests will be pinned before collection.

PPD814 records post-integration first-source review: shrinking an existing cache
budget can retain older files by readdir order despite persisted recency. First
full build waits for bounded metadata ranking and a real reopen/shrink regression;
no owner runtime incident or build failure is attributed to the initial source.

PPD814 corrective7f43d4a5c7 is integrated before the first full native build.
Candidate metadata is capped by65,536 scanned names/8MiB, sorted newest-first
with deterministic key ties; no earlier newer file is evicted for an older
incoming candidate. New actual-enumeration reopen/shrink regression is declared,
not yet run. Doctor and initial canonical configure pass with qualifiedPython,
Release/C++23/solepinnedOpenHT/Test channel, tests enabled. Final source pin,
configure/build and affected real native tests follow this commit.

First canonical Release viewer/image build at38266c79a2 fails withWerror on unused
get64 in the newly added owner. The strict-header validator compares reconstructed
canonical bytes and has no get64 consumer; remove that unused local helper only.
Preserve configure/build exit/logs. No runtime/cache/quality result is claimed.


## Native candidate qualification — sourcecbbf51c6908a5e91797768867dfdaed1c2812133

After the retained unused-helper warning failure, final canonical configure/build
for completeAlchemy viewer plus llimage_tests/llimageworker_test exits0. Qualified
Release/C++23/DEBUG-capable Test channel retains shippedINFO filters, no LTO/Tracy/
Sentry and sole pinnedOpenHT archive. Version26.4.0.69848 is staged byte-preserving
as Alchemy Prepared Cache.app; executable7281681f1f67af17fd6de3965885588826e9885120c7e26f5013420df50e9b2b.
Canonical affected test selection passes8CTest entries, six nonempty suites:
81real cases/4613assertions. These include real cache hit/COM/discard/3/4 output,
limited/aux/direct exclusions, corruption fallback, worker scope/throw/thread
isolation and16filesystem cases. No case count is inferred from empty stray groups.
Standalone same production owner+16filesystem cases pass2814assertions each under
ASan+UBSan and TSan. ASan leak detection is disabled for this Darwin run; credits/
ownership assertions and TSan are separate evidence, not physical leak proof.

verify_app passes346ARM64 objects; static source/OpenHT/embedded features/signature
verification passes. The verifier's required version-shaped alpha1 label is local
validation metadata only: no tag, release, upload or publication was created.
First arbitrary local label is rejected by CLI and retained. DefaultINFO staged
resources remain unedited. Classic dsymutil times out120s with a zero-byte partial
DWARF file, no live helper afterwards; that failure is preserved. Matching-symbol
parallel linking is in progress before data-only Midday/runtime setup proof.

No candidate viewer has run yet. Next use identical69848 binary with temporary
startup --set TexturePreparedCacheEnabled on/off (source tempSetControl sets
savevalue=false), normal saved profile/cache and capture-free bounded native
frameJSON. Read back both policy knobs separately and retain all415visual controls.
Do not arm native benchmark provenance or collect camera/avatar counts. Existing
frame stream supplies app-iteration tails; publication counters alone do not
prove time-to-visible-detail. NativeJSON/CPU captures must end with normalQuit/
footer/PID absence and full source/PID/drop/clock/range qualification before analysis.


## Failed first live seed — PPD815

Parallel symbols finish0 in49.4s, matching UUIDCBD39784-16E9-3DD3-9BF7-736D50462F39.
B1run075255/PID82255 uses exact7281681f/cbbf/69848, temporary cacheon/4096, normal
profile/cache, source-pinnedOpenHT, source-visible nativefullscreen3456x2168/
Spatial2592x1626/HDR14.79, all415stored/effective controls identical. Data-only
matching-symbol LLDB setup confirms selectedLOCAL/current+local Midday asset;
debugger detaches before controlled phases. Startup/setup/cache population is
not a performance baseline. App initially writes5.6GB cumulatively into the4GiB
bounded directory; all committed bytes/evictions stay accounted and cache errors0.

Controller completes Home07:58:19–34 and Club07:58:43–07:59:58. During commanded
return it loses kernel identity at08:00:05, exits2/incomplete, never queuesQuit.
Watch sees absent withoutGoodbye,246WARNING/0ERROR/FATAL. Native184.8MBstream has
nofooter; all performance qualification fails closed. Last observed cache counters
are68hits/2693misses/2667publishedwrites/981evictions/0errors, about8.11GB cumulative
published bytes and4GiB resident bound. These partial counters are not settled
rates, successful shutdown or a viewer-gain claim.

Matching macOS report confirms main-thread SIGSEGV/EXC_BAD_ACCESS0x30 in
LLVOCacheEntry::updateParentBoundingInfo(child), called via its child-set walk,
setBoundingInfo, LLViewerRegion::decodeBoundingInfo/probeCache and cached network
object update. This scene cache code was not modified by the texture prototype;
interaction/timing cause is unknown. PPD815 is registered and blocks further
performance claims. Next symbolize/trace original and current cached-child
ownership, build an actual-source reproducer and repair/retest, retaining B1,
its private report/diagnostic data and all original cache contents.


PPD815 exact instruction/layout audit pins linkPC0x1017302e4/runtime0x1065282e4
against matchingCBD39784 symbols: getSpatialExtents loads child.mEntry at+0x10;
mEntry0 forms mExtents0x30 and faulting ldp loads that address. The child object
itself is reachable. Retain/refusal intentionally preserve logical child links
while removeOctreeEntry deactivates spatial ownership; parent-first probe then
walks a nonspatial child. Preserve those identity-retirement associations and
skip unavailable child geometry, initializing own parent radius before merges.
Original c49da51275/9d48f770a9 producer history and upstream/current consumer are
traced; do not claim a sole introduction or prepared-cache causal dependency.

Independent fix worktreecodex/issue-68-dormant-scene-bounds starts at exactcbbf,
root remains exclusive runtime/build integrator. Onlyllvocache.cpp and existing
vocache_recovery_contract_fixture.cpp/generator are assigned; real three-method
bounds extraction replaces empty fixture stubs. Required regression is parent-
first after retained children lose spatial entries, with fresh own bbox/radius,
healthy sibling, later child recovery and preserved UUID retirement controls.
Build/run of baseline/fix and new candidate live sequence remain next actions.

Failure-only nativeJSON audit finds stable184,814,861bytes, matchingPID/source,
lastpersisted frame8554 ending08:00:04.720373000–375375UTC and sequence941677 about
427.780s after sinkstart. Nofooter makes drop/IOcountsUNKNOWN, not0. File is below
256MiB/600s limits. New private phase_anchor helper correctly exits2 on incomplete
phases before openingdiagnostic;16synthetics/hardening pass. It creates no performance
output and does not infer a precise crash time from the final persisted event.

PPD815 correcteded529a4c0e integrates asa70bab3f23. Production change is limited
to fresh own radius before optional merges and a protected child.mEntry.isNull
check. Real bbox bodies replace fixture stubs. Root actually runs oldcbbf bounds-
only underASan/UBSan: exit250/UBSan null LLViewerOctreeEntry access, matching the
observed mechanism. Fixed focused19checks and full recovery both exit0; exact
commands/status/logs reside in privateppd815. Independent review passes. Next
canonical rebuild/static identity/affected tests and actualnormalQuit repeat run.


## Bounds-fixed candidate and completed off control

Source5f7599213fb47f6bc765b7763e7269ae445994ec stages69851/executableff9a2612
with matching UUID9E006E3E-F2A7-3453-99EA-AAC44C239777. Canonical configure/build
exit0; verify_app346ARM64 and static source/OpenHT/signature verification pass.
Parallel symbols finish0 in52.1s. Privatecandidate-build/bounds receipts retain
exact commands/hashes; alpha1 remains local verifier metadata, not publication.

A1run082857/PID95545 uses this same candidate with temporary cacheoff/4096. Normal
profile/cache, soleOpenHT, actualnativefullscreen/Midday/HDR14.79/415controls pass.
Explicit plan Home15/Club90/Home45/Club90/Home15 completes with both returns,
normal requestQuit/Goodbye and absent PID; stored415controls remain unchanged.
This validates the repaired return route with cacheoff, not yet cacheon or owner
acceptance. Watch retains451WARNING/0ERROR/FATAL; classifications remain scoped
to actual caller/context and are not blanket dismissed.

The requested120sOverview recording exceeds90s finalization deadline;
collector fails, recorder exits1 and final trace is40960bytes. Retain the failed
capture; no CPU sample/coverage result exists for A1. Native stream finalizes
with949595attempted/949253written,342contention drops,0full/budget/IOfailures.
Global loss gate rejects performance promotion. Independently audit actual frame
ID continuity in bounded windows before selecting any valid frame-only analysis;
otherwise repair collection, retaining the failure. No performance gain claimed.


## Completed cache-on route and narrow frame-only qualification

B2run084128/PID98815 uses unchanged69851/5f7599/ff9a2612 candidate with cacheon/4096.
ActualMidday/nativefullscreen/HDR14.79/415controls pass; identical explicitroute
completes both returns, normalQuit/Goodbye and absentPID. All415stored controls
remain unchanged. Watch retains412WARNING/0ERROR/FATAL; no blanket warning waiver.
Finalowner counters:1066hits/3565misses/3562publishedwrites/0errors/3rejected/
3883evictions/0purges;3,362,974,208indexed-read and10,841,064,448published-writeB.
Resident4,292,584,448B remains within4GiB; reserved/queued/transient/active/pending
are0aftershutdown. These are logicalindexed/publishedentrybytes, not measured
physicalI/O. Existing owner encoded/prepared caches are preserved; no purge.

NativeB2 final181,296,160B/footer has378contentiondrops,0full/budget/IOerrors.
Existing global helper/gate remainsFAILED. Source framehook incrementsiteration_id
once perenabled appframe entry and records once atscopeexit. Separateprivate
frame-only qualifier audits everyrawframe beforeeligibilityfilter, stablefile,
source/PID/session/clock/bracketingneighbors/consecutiveIDs andphasecontainment.
It cannot certify commands/GPU/waits/presentation/texturequality-readiness.
16synthetics pass; frozenhelper348b8982d8593e54361b3c69e71bf7ce473b715af50ae118455a41272d0257ab.
B2Club1/Club2 complete60s windows retain839/818eligibleperiods, zeroexclusions,
3456x2168/quality6; median/p95/p99ms68.150/95.204/125.721 and70.358/98.273/120.996.
One missingglobalappiteration411 liesoutsidethesewindows; globalfailureisretained.
A1Club1 missingiteration3785 makeswhole/first30FAIL; later30qualifies390periods.
A1Club2 qualifies829periods median/p95/p99ms69.511/92.627/116.010. Profiler
overlap makesA1afunctionalcontrol, not preferredcapture-freeperformancebaseline.
NextA2off/B3on samebinary/native-only route andexisting-cache normalrelaunch;
postarrivalcadence alone cannot decide startup/detail-readiness benefits.

PPD816sourcefix18ca218f87 integratesas053c962423: suppress automatic/cleanup
duplicateSIGINT whennaturalstopping/savingisobserved; recordoperatorrequest
idempotently andshortencoverageonlyafteractualstopsignal. Originalfinite
deadlinesremain. Baseline21-test subset fails4targetedassertions; fixed53focused
and295fulltooltests/1optionalskip pass. Integratedrootfull295alsoexit0;
validate_harness0. Staticreviewpasses. No newrecorder run or Apple-save repair
claim; A1failure remains. Evidenceprivateppd816andppd816-integrated-tools.log.


## Native-only off/on repeats and remaining loading question

A2run085122/PID6131 andB3run090040/PID8170 retainidentical69851/5f7599/ff9a2612
app; noCPUprofiler/capture/validation recording, sourceOpenHT/Midday/fullscreen/
HDR14.79/415controls pass. Both completenormalQuit/Goodbye/PIDabsence, with
unchanged415storedcontrols. A2watch364WARNING/0ERROR/FATAL; B3watch331WARNING/
0ERROR/FATAL. Originalcachespreserved, no purge or alleged physical-cold state.
A2native192,506,717B has367contentiondrops, B3native212,659,424B has478; both
global gates remainFAILED. Separate rigorousframe-only qualifier showsall
predeclaredClub60s/30shalves complete, no exclusions/fixed3456x2168/quality6.
A2hasno missingglobal appiteration; B3fourmissingiterations lieoutside measured
brackets. Source/nativequality6 isgraphicspreset, not texture quality.

A2Club1 median/p95/p99ms70.629/105.817/128.393(803periods), Club2
68.638/95.862/120.385(848). B3Club1 69.181/98.621/121.847(821), Club2
72.817/98.271/130.167(796). B2/B3first-visitp95 improves10.03%/6.80% versusA2,
but second-visitp95 worsens2.52%/2.51%; B3repeatp99 worsens8.13%. Allhalves and
adverse comparisons retained privately, not pooled as independent repeats.
Orderedwarm-state comparisons andbetween-onvariation establish no consistent
app-cadencegain. They neither prove nor reject quicker same-detail loading.

B3settledcache1169hits/3580misses/3580writes/0errors/0rejected/3587evictions,
3,821,273,344indexed-read/10,795,980,032published-writeB. Resident4,294,427,904B,
allpending/active/queued/reserved/transient0. Logicalentrytraffic is charged;
no physical-storage-I/O, CPU-work or texture-ready timing inferred from it.

Existing INFO/publication/fetch/console stats do not provide same-cohort
publishedquality timing. Sourcepublished-discard remainsoldvisiblegeneration
duringupload; isFullyLoaded onlychecks dimensions/fetch ownership, andrecent
bind/virtualsize isnot exactmain-view membership. A separate boundedtemporary
research observer isbeingimplemented in isolatedcodex/issue-68-texture-quality-research
from7994a363dc: puremain-thread existing getters, stablehashedtexturecohort,
fixed-reference-quality analysis, explicitunknown/missing/removal/censoring and
actualNoon/world/teleport flags, bounded asyncI/O and joinedshutdown. No camera
oractual-avatar counts, changedrequests or retainedtexture references. Itwill
be removed before publication, retaining researchsource/evidence inGit/private
artifacts. Root owns integration/build/runtime; agent ownsnewobserver/CMake/
minimaltexture-list hook. PPD817incidentalAPItextureMB conversion isregistered
anddeferred; no API-derivedmemory measurement isused here.


## Temporary quality observer built and live functional qualification

Research31ce+followupsthrough982339 integrateas67a65fed/2ac5d3/c990316/6bb910/
5e83e93c9568f4c42a806d58938bcf7704cd8131. PPD818initialdestructorhook and819
failure-footeradmissionrace arecorrectedbeforelive: explicitjoinedshutdown,
SCactive/reasonhandshake, counter-freerejectedadmission, CVboundedidlecutoff.
Observerrunsattexture-updateENTRY, leavesflows/requests/publicationunchanged.
Recent-usepredicate includescreate/uploadtouches, neverprovesmainviewvisibility.
Exactcurrentregionname ishashedwithdomainNUL+UTF8; norawname/coordinates.

Both first/finalcanonicalconfigure/build exit0. Final69863/source5e83/executable
f4b057ce42fc49a27290176ea04a13df7eecd0933588ae0bdf4fde910bf4b5b7 stages
separately, verifies346ARM64/source/OpenHT/signature with matching symbols.
Privatecandidate-build/quality receipts containexactcommands/UUIDs. Staticreview
andfinal-sourceactualhelperCPUtests pass: independentdelta+everycensusdigest,
UUID/list/UTF8regionkey/null, missing/desiredrelaxation preservation, FIFO/footer/
idledeadline/32MiBcap/0700/exclusive-output rejection. Helper extraction alone
doesnotprovethefullsessionowner; canonicalappbuildandactualrunareseparate.

Functionalrun092441/PID24222 cacheoff normalQuits/Goodbye/PIDabsent. All415
controls/sourceOpenHT/actualNoon/data-onlysymbols/fullscreenmode pass; nofunctional
graphicsoverrides. Observer155ticks allattempted/enqueued/written155, drop/IO0,
rawpeak5060/observed781496,2,273,273bytesbeforefooter; explicitshutdownfooter
uncensored. Scancostsum378,080,132ns/max3,353,667ns (~2.44msper sample).
No initialloadperformancepromotion: LLDBsetup interruptedmainstartup andmaximum
observationgap is2.535s. Thisrunqualifiesliveoutput/joinedshutdownonly; native
footerandactualcensusdigestvalidationarestillrequired. Debugger-freecomparisons
willusecompiledobservercurrentSkyassetpredicate asactiveNoonproof instead of
attachingLLDB. All415storedcontrols remainunchanged; watch95WARNING/0ERROR/FATAL.

Nextsame69863/source5e83 initial/relaunchqualitypair off/on withnormalcache,
qualityplanHome30/Club90/Home45/Club60/Home15 and180sobserver. Fastsetupand
actualhashedregion/Noon/world/nonteleportticks coverinitialHome+firstClubwindows.
Keepunknown/missing/absent/incompatiblecohortmembersandfixedreferencetargets;
pointobservationsarenot exacttime-to-visible-detail. NativeJSONsuppliesmatched
physicaldimensions/eligibility; globaldropfailures cannotcertifyotherproducers.
Removealltemporaryobserver/CMake/hooks beforepublication, retainingresearchhistory.


## Censored first debugger-free quality attempt and revised bound

Functional092441 validatesall155contiguouscensuses/fullSHA/counts/footer with
privatequalityvalidator14synthetics/actual0.73s pass. Aq1run093009/PID24732
hasnodebugger/profilerandactualcompiledNoonproof, fullscreen/HDR14.79/415controls.
Observercorrectlycensorsat8614rawtextures>8192:145attempted/144written,1drop,
0IOerrors. Entirequalityrecordisrejected; no completequalitycomparison or valid
negativeopportunityclaim ismadefromitsinitialprefix. RootrequestsnormalQuit
aftercensoring; watcherGoodbye/PIDabsence,290WARNING/0ERROR/FATAL. Controller
subsequentlyends2/kernelidentitychanged; thisintentionalstoppingisnota crash
repairfailure. Originalcachespreserved. The controllerwasnotactuallysignaled;
privaterolecorrectsthatfieldandrecordsexplicitrootQuitinstead.

Actualsetup~105s alsoleavesinsufficient180scoverageforfullfirstClub60. Bounded
researchfollowupe79c6f raisesrawrows32768/duration300s/record8MiB/queue16MiB/
file128MiB(max4queuedrecords), updatesexactheaderandreservesonlyestimated
actualdeltabytes. Thismeasurementcapacityrevisiondoesnotchangeviewerloading
policy. SamepredeclaredinitialHome60/firstClub60 actualNoon/world/nonteleport
windowswillapplyoff/on; overflow/cutoff/gapsremainexplicitfailures. Source/
helpertests/verifiermustmatchrevisedboundsbeforelivecollection. Researchcode
isstilltemporaryandwillberemovedbeforepublication.


## Revised-bound reference Aq2 completed

E79bounds-only integratesas1133d8644a094ba394ff02422e26b3e8dab62176. Canonical
configure/build0; separate69865/7d5e2e69a614a59ac49138d35c939f2009e53ba3a757cf6a67813491a80649bb
Roomappverifies346ARM64/source/OpenHT/signature/matchingsymbols. Actualhelper
CPUcompile/native0 checks8614rows/everydigest, unchanged519Bdelta/reserve2055B,
new128MiBfilecap/FIFO/footer/idledeadline/0700/exclusive-output; staticreviewpass.
Privatequalityparserexactold/newprofilesand17synthetics pass; oldfunctional155
retainsallcensusproofandcensoredAq1exits2withoutreportorprefixpromotion.

Aq2run094129/PID37116 cacheoff, nodebugger/profiler/capture/validation overhead.
ActualNoonproofcomesfromcompiledcurrentSkygetter; all415controls/nativefullscreen/
HDR14.79/sourceOpenHTpass. Qualityplan30/90/45/60/15completesnormalQuit/Goodbye/
PIDabsence; watcher276WARNING/0ERROR/FATAL, stored415unchanged. Qualityfooter
duration-limit/uncensored:292attempted=enqueued=written, drop/IO0, rawpeak13411,
2,590,842rawobservations,14,013,225bytesbeforefooter. Scan1,350,753,120ns sum/
8,282,084ns max (~4.63ms/sample); maxpointgap1.2494s, notassumedexact1Hz.

Fullactualqualitycensusvalidationexit0verifiesall292rawtables/digests/counts/
footer. Native176,950,123B/footer has461contentiondrops,0budget/full/IO; global
producercompletenessremainsFAILED. Exactframe-containment/native-modeaudit is
pendingbeforewindowcomparisons. Bqonusingidentical69865binary/normalcache/route
isnext. FixedHome60/Club60windowsandreferenceend-ticktargetpolicyaredeclared
beforecomparativeanalysis; unknown/missing/absent/incompatible remainvisible,
fullreferenceandcommon-compatiblepopulationsreportedseparately. Thisis
sampledpublishedqualityofdeclaredcohort, notexactmainviewvisibilityorFPS.


## Native point-mode correction and startup scaffold control

Aq2nativejoininitialHomeanchor tick2 is3456x1916, notrequired2168; PPD820
recordsprivatehelperfilteromission. Originalreportpreserved. Correctedexpected-
sizefilterselectstick8/59Homepoints andtick118/58Clubpoints: everyselected
intervalfitsaneligible3456x2168/preset6retainedframe, correctregion/Noon/world/
focus/visibility/nonteleport. All292intervals havecontainingframes. Continuous
cadencefailure/missingiteration1239 staysseparate; nosampledpointproofclaims
continuousframes/presentation/visibility.

Bqrun095310/PID38647 cacheonrecordsinitialHomeonly; controlledroutewasnot
startedbefore300scollectorcutoff. RootnormalQuit/Goodbye/PIDabsence,119WARNING/
0ERROR/FATAL. All290contiguouscensuses/fullSHA/counts/footer validate; duration/
uncensored/dropIO0, rawpeak5169. Cache450hits/981misses/981writes/0errors,
1,620,054,528indexed-read/3,833,992,448published-writeB, allpending/active/
reserved/queued/transient0. Thisprovidespositiveinitialreuse/accountingbutno
causalstartup-performanceclaim: fullscreencompletiondiffersfromreference.

PrivateQAlauncherwillnowdeferremembered-formloginuntilCua-nativefullscreen
setupisfinished, thenautomaticallyperformexisting415controls/actualNoon/source/
region/cachemodepreflightandstartHome-only90swithoutmodelturndelay. Bothnew
reference/candidateusesame69865/1133binary/normalcache/profile; norenderer
changeorrebuild. Stablepre-worldfullscreenremovestheinitialresizetiming
confound; keepbothpreviousqualityattempts/historyandfixedtarget/censoringrules.


## Matched pre-login fullscreen trial and bounded capacity follow-up

Both runs use 69865/source1133d8644a/executable7d5e2e69, normal profile/cache,
415 unchanged stored/effective controls, sole OpenHT0.27, actual Midday and HDR.
Native fullscreen is established before remembered login; no world resize,
debugger, profiler or validation occurs. Off101020/PID39699 and On101647/PID40815
complete Home90, normal Quit/Goodbye and verified PID absence. Strict census
validation accepts all131/130 contiguous samples/digests, with zero dropped or
I/O records and uncensored shutdown. Every quality interval has a retained native
containing frame. Both Home60 windows contain59 points at3456x2168/preset6,
with all window/world/Noon/Home/nonteleport predicates satisfied. Separate native
windows also have consecutive frame IDs; no GPU/presentation claim follows.

The reference was frozen before On analysis: all4339 standard/default keys in
Off tick60, with per-key desired discard/dimensions/components. Unknown, absent
and incompatible entries remain in the denominator; demand changes are separate.
Target attainment Off→On: first sample413→471, final4208(96.98%)→3811(87.83%),
unweighted sampled mean3545.14(81.704%)→3229.34(74.426%). All component, desired
and full-area strata are retained. The pair does not demonstrate a loading-quality
gain; it does not isolate a causal cache regression. Six controls and independent
static review pass. Private comparison report3a5bfa461788100a3ab578d1ccf504a6a97e38c949a014d6925a98f95ef07eb1
and quality_comparison-receipt.json retain complete source/input/command evidence.

On settles109hits/1338misses/1338writes/1366evictions, zero errors/rejections,
347,524,352 indexed-read and5,171,907,072 published-write bytes. Resident is
4,291,270,400 bytes; all pending/active/reserved/queued/transient credits settle0.
These are logical complete-entry spans, not physical storage traffic. The4GiB
trial writes far more than it reuses and supplies no retained-production benefit.

The exact prior conditional model reproduces all4GiB inputs/results. Its observed
2659-key working set is8,049,721,624 bytes (~7.50GiB). At8GiB the model predicts
1265hits/2659misses/zero evictions or rewrites, versus662hits/3262misses/1793evictions/
603rewrites at4GiB;16GiB adds nothing. This remains a lossy conditional estimate,
not an actual hit rate or runtime gain. A single bounded8GiB policy trial is
selected to resolve this capacity uncertainty before adoption/removal. Keep default
4GiB/disabled; separate maximum8GiB from default in both app and storage owner.
Preserve all other disk-entry/queue/transient/count limits and owner caches.
Use one same-binary Off control, On population, then On warm relaunch, with explicit
8192MiB temporary policy and actual budget proof. Charge population writes; keep
fixed quality targets, complete native mode and normal Quit gates. Do not retain
cache or MetalIO wiring without demonstrated benefit. Remove temporary observer
and exclusive abandoned experiments before publication.


## Explicit8GiB candidate built; first setup refusal retained

Budget-onlyfa253cdddc189d25b817fb063c2e4a97d33003fc canonical configure/build0;
69868 executable1a249bb6405c2a624b7750f25c7062e216e9e958f294d4f81599b4256944d7a3
passes346ARM64/source/OpenHT/signature and matching symbols. Six affected suites
pass82cases/4622assertions, including default4GiB/explicit8GiB/finite extreme-input
budget behavior. A reused broad CTest inventory also ran the combined duplicate
and an obsolete optional corpus selector; combined passes, corpus returns2/no
tests and is excluded from all six-suite counts. Preserve its failed invocation.
All exact commands/receipts are in private candidate-build/quality-eight/.

Private budget helpers require explicit8192MiB in launch/runtime preferences,
actual startup budget log and readiness/phase metadata;25 offline controls and
review pass before first use. Actual Off103449/PID53537 reveals PPD823: the API
serializes CLI-overridden U32 as textual8192. Its direct integer comparison refuses
before ready or controlled interval. Root stops only its automator and requests
normal viewer Quit, confirms Goodbye/PID absence and unchanged415stored controls.
No performance prefix is promoted. The private consumers will be corrected and
reviewed offline before repeating the Off control. Native candidate stays unchanged.


## Final bounded experiment result and production decision

The 8 GiB trial uses candidate 69868 / source
fa253cdddc189d25b817fb063c2e4a97d33003fc throughout. Clean Off run104340/PID54935,
population104918/PID55983 and warm105801/PID57138 all complete normal Quit,
Goodbye and verified PID absence, with all415 stored/effective visual controls
unchanged. Strict census checks validate all131/131/135 records, exact digests and
uncensored shutdown footers with zero drops or I/O errors. Every quality interval
has a retained native containing frame. Each initial Home60 window is exactly
59 samples, ticks2–60, at3456x2168/preset6, actual Midday/Home/started world,
nonteleport, focused and visible. No later or faster interval is selected.

Population starts from retained4,291,270,400 bytes, not an empty or storage-cold
cache. It settles1004 hits/487 misses and writes, zero errors/rejections/evictions/
purges and5,886,590,464 resident bytes. Indexed reads are4,222,254,080 bytes;
published writes are1,595,320,064 bytes. Warm settles1364 hits/59 misses and
writes, zero errors/rejections/evictions/purges and6,074,366,208 resident bytes.
Its indexed reads are5,276,738,560 bytes and published writes187,775,744 bytes.
All queued/reserved/transient/read/write/pending credits settle to zero. Population
and warm charges remain separate; these are logical complete-entry counters,
not physical disk traffic, measured energy, amortized cost or cold-load proof.

The full reference is frozen before candidate analysis: all4349 standard/default
keys from Off tick60, retaining unknown/absent/incompatible requirements and
separate demand changes. A presence-only supplement is frozen before warm launch:
original reference keys present in both final complete candidate censuses, with
no quality, demand, GPU, dimension or component selection. Its4127-key cohort
omits222 keys (42 population-only absences,49 warm-only,131 both); unknown,
early-absent, missing-GPU, incompatible and relaxed-demand entries remain counted.
Both original full reports are retained unchanged. Results below are sampled
published-discard metadata, not exact first-visible time or main-view membership.

| Fixed-target result | Off | Population | Warm relaunch |
| --- | ---: | ---: | ---: |
| Full4349, final count | 4218 | 3983 | 3930 |
| Full4349, sample mean target% | 81.390 | 76.729 | 76.778 |
| Common4127, final count | 4014 | 3934 | 3892 |
| Common4127, final target% | 97.262 | 95.323 | 94.306 |
| Common4127, sample mean target% | 81.834 | 80.013 | 80.092 |

Every component, desired-discard and full-area stratum is reported, including
small supplementary strata with slight positive means; no uniform regression
or cache-causal attribution is asserted. Full-reference endpoint selection favors
the reference's own key presence, so it is not used as causal proof. The separate
common-presence result also supplies no overall quality improvement. Four focused
supplement controls and independent source review pass; primary comparison and
strict-census controls were already qualified.

The exact same initial Home60 app-frame windows also retain every raw frame ID,
both boundary neighbors and zero eligibility exclusions or ID gaps. Off has1383
frames/1382 periods, population1364/1363, warm1282/1281. Interval p50/p95/p99 in ms:
Off43.204/56.820/63.471; population43.708/56.396/63.989;
warm46.216/59.567/66.658. Warm is about6.97%/4.84%/5.02% slower in this sequence.
This is app cadence, not GPU duration or physical presentation; no causal or
statistical population-wide regression is claimed. Combined with earlier mixed
4 GiB full-route results, no loading-tail gain justifies adoption.

The standalone component comparison is also an envelope, not fully avoided
production work. Source audit pins OpenHT72ea0450: a production hit still pays
fresh decoder construction, compressed-input copy, main-header parse and possible
safe-discard reparse, eligibility/key hashing, validated read/rehydration and normal
upload/mips. It skips invoke_line_based and its tile/packet/codeblock/IDWT/plane/
pixel work. Standalone B excludes the retained prefix and production bookkeeping;
its magnitude is not measured or asserted to explain these runtime results.

Decision: do not ship this prepared-file implementation or add a Metal I/O owner.
Real reuse is demonstrated, including a favorable ~96% warm hit rate without
eviction, but the tested policy still demonstrates neither earlier target detail
nor better loading frame tails. This is a no-go for this measured prototype on
the required M1 Max workload, not proof that every future cache is impossible.
Metal I/O adds no demonstrated advantage over ordinary transport in the retained
native component tests. Do not retain disabled experimental code to imply progress.

Root restores the13 experiment-only existing files to intakeff3aae and removes
five added cache/observer files, their exclusive tests, preferences and CMake hooks.
Only independent PPD815 bounds recovery and PPD811/816 capture qualification/stop
repairs remain in application/tools code. Research source remains in Git atfa253;
raw traces, all failures and aggregate receipts remain private. PPD812–814/818–819
become deferred unshipped research findings with explicit re-entry actions, not
production fix claims. PPD823's strict U32 private repair passes30 offline controls,
review and all three clean runs; original failed103449 is retained.

Private final receipts: prelogin-8g-home60-final-summary.json (all strata),
prelogin-8g-home60-warm-and-common-receipt.json92b084a374607a755ab2de265fcc177233ddf69c87dd468363035bf1d8e07ab5,
common reportf89e7e2d0135c8050fd771df9afbdd36a744ed27f40d513180dfdf86152217e2,
and cadence9d7394d01ff49c5ddb8a0955f37ddae27cc0ba689a592e399005981ea6fb4475.
Actual commands, input/source hashes, complete controls and failed attempts remain
in their adjacent receipts. Cleaned native build/app/affected tests and final
runtime qualification are next. No owner acceptance, issue closure, push, merge,
release, physical cold-storage, energy or whole-product completion is claimed.


## Cleaned candidate qualification

Cleanup33821609a17585dbff211ee6380f083790e7e502 configures/builds successfully.
Separate review app69870/executable312d456c9f88b0400e9b4d9e34dd43f24590da55245bbc698c430eb2acd1a3e8
passes346ARM64/source/OpenHT/signature and matching80E455B8-E5E4-3AF0-9E03-1947D67C665D
symbols. Native symbol search finds no cache/observer symbols. Five remaining
image/worker suites pass59 cases/1518 assertions. Actual-source recovery fixture
passes121 checks under ASan+UBSan (Darwin leak sanitizer disabled); full tooling
passes295 tests with one optional skip. Final diff/source review verifies the13
restored files byte-for-byte against intakeff3aae and all five additions absent.
Only the five independent bounds/recovery/capture source/test files remain changed.

All1577 experimental prepared entries,6,074,366,208 bytes including lock, are
atomically renamed from the experiment-only normal-cache subdirectory into private
evidence after all viewers exit and the owner lock is acquired. No deletion or
encoded/other owner-cache purge occurs. Final profile has neither experimental
preference persisted. The retired directory is outside the normal cache namespace.

Cleaned run112848/PID72692 launches normal profile with no cache overrides or
observer activation, establishes native fullscreen before saved login, and proves
415 equal controls, actual OpenHT0.27 and active HDR/Spatial scene output. First
data-only typed LLDB environment proof crashes the debugger in DWARF completion;
viewer stays running and no debugger/server remains. PPD824 preserves that failure.
A source/UUID/PID-pinned raw method reads only76 environment bytes at exact matching
DWARF offsets, calls no inferior functions and records no pointer or unknown asset
IDs. Independent review passes; actual probe exits0 and verifies current Midday.
It detaches before the functional route. This is not timing evidence. An initial
relative-path phase-controller invocation correctly refuses before starting; its
receipt is retained. The absolute-path route then starts Home15/Club60/Home30/
Club60/Home15 with normal Quit requested only after both returns complete.
Exact commands/exits/identities and private original/alternate proof receipts remain
in candidate-build/cleaned/ and runtime/runs/20261208T112848Z/. Functional completion
and final stored-control/process cleanup checks remain pending at this entry.


## Final observed handoff — 2026-12-08

Cleaned69870/source33821609a17585dbff211ee6380f083790e7e502 completes all five
functional phases and both Club-to-Home returns with controller exit0, normal Quit,
Goodbye and verified PID72692 absence. Byte-zero watcher ends process_absent /
normal_quit_observed with11651 INFO,348 WARNING and no ERROR/FATAL. Existing asset/
material warning families remain separate; this is not a whole-product stability
claim. Final stored415-control capture exactly matches before; neither retired
cache preference is serialized and the normal-cache experimental directory stays
absent. Both run-owned watcher/idle helper PIDs are absent. Root's bounded idle
assertion25987 has already expired; final-cleanup.json records no owned process
left running. No CUA app lookup is performed after Quit.

The raw-data environment workaround and functional route do not supply timing or
continuous-Noon proof, and final native diagnostics are not promoted as a new
performance result. All performance conclusions remain tied to the earlier
qualified69851/69865/69868 experiments. PPD824's debugger failure remains deferred;
its first failure and successful alternate proof are both retained. PPD815's
bounds/recovery source is unchanged from the earlier actual failing/passing and
successful on/off route evidence; final cleaned qualification adds another exact
candidate with both returns successful. Owner confirmation remains pending.

The independent final cleanup review passes against intakeff3aae: exactly five
application/tool files differ, with no prepared cache, observer, settings, CMake,
identity wiring or permission-argument remnants. Source/tool trees at the final
documentation commit remain identical to qualified338216. Tests/build/app proof
are scoped as recorded above; no additional release or global stability gates are
claimed. All research commits, failed/censored attempts and private evidence remain.

Deliverable: local branchcodex/issue-68-prepared-texture-cache and staged
artifacts/metal/issue-68/staged/Alchemy Issue68 Review.app (69870), executable
SHA312d456c9f88b0400e9b4d9e34dd43f24590da55245bbc698c430eb2acd1a3e8.
The issue68 research decision is no-go for this tested cache/MetalIO path; the
reviewable product changes are the independent bounds recovery and capture-harness
fixes. Owner review/verification and publication decision are the next boundary.
No push, PR, issue closure, merge or release was performed for this scope.


## Owner accepts rejection and authorizes publication — 2026-12-08

The owner responds: “Ok rejected mark issue and push the branch and all findings
to GitHub”. This accepts the no-go decision and explicitly authorizes publishing
this branch, its research history and aggregate findings, and marking issue68
rejected. It does not mark the independent PPD815/811/816 repairs owner-verified
or authorize merging to main or publishing a release.

[Public results](../../reports/issue-68/RESULTS.md) and
[complete aggregate strata/charges](../../reports/issue-68/aggregate-results.json)
make the findings reviewable without private artifacts. Full primary/supplementary
strata, endpoint statuses, demand changes, separate storage charges and same-window
frame checks are included. The full investigation history above remains intact.
Two independent publication audits inspect all31 existing research commits and111
newly reachable blobs, including deleted prototype versions: only intended source,
synthetic tests, aggregate findings and build provenance are present, with no
credentials, private asset/location traces, raw captures or binary payloads.
Additional public report files are reviewed before push. Application/tools trees
remain identical to qualified338216; only documentation changes after validation.

Publication targets levdarkheart-lgtm/AlchemyFork through the verified owner account.
Issue68 will be marked rejected with the existing wontfix label and closed as
not_planned, linking the pushed branch, report and complete ledger. A draft review
PR may carry the retained repairs and findings; no merge or release is authorized.
Actual remote head, issue state and PR outcome are recorded after successful writes.


## Publication observed — 2026-12-08

The owner-authorized push succeeds to
https://github.com/levdarkheart-lgtm/AlchemyFork/tree/codex/issue-68-prepared-texture-cache.
First published head816f1b3632ec226ad66e9abafd18feb5d321a1a2 is verified through
ls-remote. Connector actor, CLI actor and SSH authentication all identify the
repository owner, levdarkheart-lgtm; repository permission is admin. Intake/current
remote main remainsff3aae2cdc and is not changed.

GitHub issue68 is observed closed with state_reason=not_planned, the existing
wontfix/enhancement labels and a [Rejected] title. Its new decision section links
immutable public report, full aggregate data, complete ledger and branch; the
original proposal/checklists remain as historical planning. No unrun cache gate
is marked passed. [DraftPR93](https://github.com/levdarkheart-lgtm/AlchemyFork/pull/93)
records the final scope, measurements, validation and pending owner verification of
the retained repairs. No merge or release is performed.

The public report and89,385-byte aggregate JSON pass a separate independent
privacy/accuracy review: all source aggregate quality/strata/status/demand/charge
values match exactly; cadence is a value-preserving projection with raw boundary
metadata omitted. No private paths, asset/location identifiers, camera/avatar data,
raw trace rows or secret patterns appear in these new public files. The earlier
full-history audits also cover all31 research commits and111 new blobs.

This publication bookkeeping changes documentation only; qualified application/
tools trees remain identical to338216. Owner accepts the rejected research decision
and approves this branch publication; PPD815/811/816 still require their own owner
verification before any separate main-integration decision. Hosted CI status is
reported separately from local checks; no pending check is treated as passed.
