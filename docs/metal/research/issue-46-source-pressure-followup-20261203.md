# Issue 46 — Source-cache admission and texture ownership

Current local candidate `177aafd7b4a596bf64099b9368f2a7de65c36769`
separates the source-cache byte charge from full referenced capacity for images
whose current LLImageGL producer is explicitly observed. Native ownership tests
and the bounded factory comparison below support this change. The first broad
pipeline run retains its PPD773 fixture failure; the corrected case passes
separately. The signed ARM64 app, matching symbols and fresh Home Midday/shared
regional checks pass. The run restores 75% Spatial and fixed Midday, quits normally and
has complete byte-exact log coverage. The candidate is ready for owner review;
source approval and push remain pending.

## What the pressure means

The observed rejection is the viewer's source-cache byte policy, not an Apple
allocation failure. `beginMetalWorldGBufferCapture` configures a logical unique
resource cap from clamp(recommended working set /16,256MiB,4GiB). The actual
M1Max recommendation55,662,788,608B yields3,478,924,288B (about3.24GiB).
The entry limit is8192 and age limit2viewer frames. The retained owner69833 log
again reports byte-only rejection, with invalid/conflict/oversize/exception0.
Do not infer physical RAM exhaustion or an optimal cap from this number.

[The prior exact rejection census](issue-46-source-cache-pressure-20261203.md)
found all entries current and clean at three rejection stops, stale0. Its final
987texture owners charge3,271,262,756B (94.48%), versus6196buffer owners charging
191,165,246B (5.52%). Shared ownership already deduplicates10146per-entry resource
slots into7183unique owners. This is not a double-counted sum of every draw's
textures. No per-owner size/fan-out or current LLImageGL-owner intersection was
retained; the aggregate receipts cannot recover those missing observations.

## Why it causes repeated CPU work

A source Payload retains native geometry/image/material generations and CPU
world/shadow descriptions. State is its sole publisher-cache owner. Native
in-flight tuples/packets have independent resource owners. Cache withdrawal
releases the publisher and dependent group caches without changing the producer
revision; the weak transient can serve another caller only while a real reader
still owns that CPU Payload. After that reader expires, a same-revision lookup
can reconstruct descriptions, resource unions and native material publications.
Covered-shadow CPU recipes already mitigate a selected part of this rebuilding.
The earlier rejected generic-world-recipe and PPD762 experiments remain unselected.

The retained Club profile establishes real accounting/removal and source-factory
work:320retain-context main-thread samples and613additional disjoint factory-route
samples among5614main samples. They are sampled running-thread observations,
not per-frame costs or a timing attribution to this later Home/owner run.
[PPD767/768](issue-46-source-rebuild-cost-20261203.md) reduce two repeated CPU
operations; they leave this admission policy unchanged.

## PPD274 — Relate capacity removals to the final request outcome

Actual2e507 helper tests reproduce an admission that removes an old20B entry,
then cannot fit its40B request beside a protected70B entry under a100B cap.
It returns false after discarding the old entry, retaining only70B. A shared-owner
variant also removes an old entry before final rejection. This establishes the
code behavior; old aggregate eviction/rejection totals cannot establish its live
frequency or cost.

Two controls reject simplistic fixes. Shared resources allow a90B union that a
naive source+protected addition would estimate as150B. A withdrawal callback can
remove a protected blocker, rescuing an initially infeasible40B request. The
current reentrant callback contract must remain valid; there is no unconditional
pre-eviction rejection shortcut selected.

Locala6f022b428 plus0fcd7095af add four numeric fields, with no new resource walk,
allocation, timer or policy change: own capacity removals ending in success,
false return or exception, and false-return calls that removed entries. Nested
invocations attribute only their own removals. At quiescence the three removal
totals equal existing capacity evictions. A false return can also follow callback
replacement/invalidation; these counters do not label every removal wasted.
Existing periodic logging reports them; no per-object logs or new recording tool.

Author actual-helper Catch2 tests pass742assertions/19cases; the frozen old helper
body with the new header/tests produces13expected counter failures among141
assertions, preserving128semantic checks. A private one-shot allocator witness
also qualifies positive exception attribution without a shipping fault hook.
Root canonical Release build and the complete working-set scope independently
pass742/19. Independent source/logger review accepts unchanged policy/lifetimes.

## PPD770 — A separate confirmed image-withdrawal defect

The lifetime audit finds an explicit API edge: owner-thread beginUpload followed
by destroyGLTexture/cleanup removes the authoritative image, while the upload flag
suppresses both willWrite and withdrawn notifications. endUpload does not revoke
its cached source. Ordinary staged worker creation keeps the old visible image
until sync and is a different path. No live occurrence of the destruction edge
has been shown in the owner log, so it is not the established cause of pressure.

Local553b78bbaf removes only the two upload-flag conditions in destroyGLTexture's
main-thread notification guards. It keeps main-thread suppression, backing resets,
upload/cancellation/publication state and actual reader leases unchanged.

Test-firstb90fc6353c exercises the actual native source/group publication bodies
and real LLImageGL resources across eight combinations: active/inactive upload,
destroy/cleanup, retained actual group packet/no reader. The old implementation
fails52of332assertions (exit42); the other280checks, including packet pixels and
ordinary destruction controls, pass. After the repair the focused source/group,
typed pending success/cancel and native-generation scope passes923assertions in
15cases under Metal API+GPU validation. Separate existing worker/pending lifetime
cases pass79assertions/4cases. These scopes overlap: do not sum them as unique
coverage. Both independent source reviews accept the patch; owner acceptance is
pending. No cache-budget, texture exemption, quality, shading or FPS claim.

## PPD769 — Game Mode declaration

[Apple documents LSSupportsGameMode](https://developer.apple.com/documentation/bundleresources/information-property-list/lssupportsgamemode)
as a Boolean. Local8550bed375 adds true in the canonical Info-AlchemySDL.plist.
CMake selects that sole main-app template, tracks it for regeneration/relink,
then stages/signs the same bundle for packaging. No deprecated GC key is added.
This addresses the missing-declaration warning, not a measured FPS gain or forced
Game Mode activation.

A separate metadata-only69833repack preserves the running original. All7857files
are compared: only Info.plist and the re-signed executable differ; its UUID and
pre-signature code bytes match exactly. Strict/deep ad-hoc signature and346ARM64/
0invalid checks pass. No C++ rebuild is claimed for this repack. Its retained
launcher is `Launch Game Mode Candidate.command` under the issue46game-mode
candidate folder. New full-source qualification is recorded below separately.

## Owner run preserved and closed normally

Exact69833/2e507/PID49955 runs21:59:53–22:26:16UTC, then logs Goodbye and exits.
The mandatory watcher retains7,795,339bytes, byte-identical to the final log,
SHA256cbff7f031536c0bd395a6b1eebcfe5a6572015d91b2754c37e5a875f8490bb18.
There are497WARNING/0ERROR-FATAL records and no fatal/crash indication. Kernel
absence is independently confirmed before builds/tests. Root issues no control,
focus, settings or travel actions to this owner session; no scene/fullscreen/
Midday attestation is claimed for it. Earlier asset-fetch/mirror observations
remain in the [owner log review](issue-46-source-rebuild-cost-20261203.md#owner-running-log-check--22052209-dublin2026-12-03).

## Exact69838 qualification and live outcome census

Integrated source0fcd7095af0ef908c97292c6672938a4c52358e1 is clean and local.
Canonical native test build passes31.090s; the old-image control build passes
49.231s before its expected red test. Canonical full Release build passes34.656s.
Retained69838executable SHA256 is
26b68c1f1f3b6a7c679d67896b6c97f5104f87a1daf3308b0ba31e549a6322c9,
UUID3028D6DD-0373-3D50-9DAF-BA3F62D41783. Builtin metallib is unchanged
b918e697a6ca4c288278973840e2a6e63002e64ce715ea7c34804f3e718719c0.
verify_app31.735s checks346ARM64/0invalid; strict/deep signature passes. Matching
adjacent dSYM generation passes152.591s, without the prior ignored thread option.

Normal saved-profile/autologin/Home launch22:40:29UTC createsPID77034 and watcher.
The real log confirms sole OpenHTJ2K0.27.0 pixel decoder. Native Window menu
shows Exit Full Screen; HUD menu shows Hide HUD, confirming enabled. Actual
75%Spatial status is2592x1626→3456x2168. Midday is actively requested again after
fullscreen, and exact-UUID static read22:45:50 confirms current/local fixed-Midday
identity. It reads no target code and explicitly detaches/resumes. Mirror ready/
epoch scalars are observed, not mirror pixels or cache hits. New reader488418836…
frozen metadata-only repin passes actualDWARF/global,10hostbool/no-process/
wrongUUID gates and independent review. Screenshot capture is unavailable and
one native menu close times out; no visual HUD-warning absence or image-parity
claim is made. The final signed Info.plist contains Boolean Game Mode true.

Important scene correction: the log records a move to the Club22:43:08, before
this outcome interval. Root issues no teleport and preserves the current scene.
A Home-region string earlier in a log is not current-scene proof. These are Club
observations after active Midday verification, not a Home measurement.

| Actual log interval | Capacity removals | Success /false /exception removals | False calls that removed entries |
|---|---:|---:|---:|
|22:46:01–22:46:51UTC|387491|370394 /17097 /0|803|

There are3285863retain calls in this interval:563516success,2722347false,0throws.
Every retained census row conserves the three-way removal partition. False-return
removals are4.41%of capacity removals in this interval, so removal-before-failure
is real but not the dominant removal outcome here. This does not quantify CPU
cost or rule out a different population in another scene/phase. No FPS gain is
claimed. Main lighting/shadow execution-failure fields inspected remain0.

The viewer remained active for the selected ownership census recorded below,
comparing the ledger's texture shared-control identities with current
authoritative LLImageGL owners using a qualified static reader. Matched owners establish co-residency at
that stopped instant; unmatched owners are not automatically cache-exclusive
because actual packets/commands may own them. Do not blanket-exempt images or
raise the cache cap. Preserve source/native generation lifetimes and all prior
unselected experiments. Its subsequent normal Quit and byte-exact full watch are recorded below.

## Actual current-image ownership at a rejection — PPD771

One qualified static census stops the exact69838 process at the real capacity
rejection in ALNativeSourceWorkingSet::retain, source line209. It resumes and
explicitly detaches after reading. All1574entries match clean current-frame
publishers, with stale0; list/lookup/resource unions and image-registry invariants
all pass. The ledger contains5247unique owners/3,478,922,158estimated bytes.

| Kind | Unique ledger owners | Estimated bytes | Matching current LLImageGL owners |
|---|---:|---:|---:|
|Texture|1252|2676927136|1252 /2676927136B|
|Buffer|3995|801995022|Not classified as image-owned|
|Unknown|0|0|0|

Every charged texture owner in this snapshot also has a current authoritative
LLImageGL owner, accounting for76.95%of the ledger. This proves co-residency at
this stopped instant. It does not prove a physical RAM saving, all-denial
distribution, cache-exclusive buffer population or FPS cost. No stale cleanup,
GPU texture deallocation or larger cap is inferred.

The reader's complete Boost1.92 registry scan finds9060image instances,8737with
current backing and323without; no duplicate current image owners. It reads905852
bytes of metadata, invokes no target methods/refcounts/JIT and emits aggregates
only. Exact69838DWARF/global/vtable qualification,34host byte fixtures, both
dynamic-value preferences, wrongUUID/no-process gates and independent source
review pass. Frozen reader57a1f602…169f8; snapshot SHA256
17bd138793660c0b4da1e4e9a3f519b0801d93c47447271c0d76191167bf6ef0.

### 69838 diagnostic session closure

Owner authorizes autonomous overnight continuation. Root requests normal Quit
after the selected census. Goodbye23:08:24UTC and kernel absence are observed.
Full watcher raw equals6,564,574final bytes, SHA256
3fad8767d284eefa0bd2b4c52ea750362428dae91e079a63d25def687dbf7420;
284WARNING/0ERROR-FATAL, no fatal/crash indication. Source/cache pressure is not
fixed by this69838control. Raw warnings remain visible for review; a new accounting
build must have its own identity/readiness/runtime checks. No viewer remains
running during offline native qualification.

### Current local accounting candidate — PPD771/772

The candidate is `177aafd7b4a596bf64099b9368f2a7de65c36769`. Core
`cca6f82ed3`, shadow proof `608d162e8b`, scene/group/membership propagation
`ad370c439d`, group validation repair `e4b98a32ea`, producer tests `46c275c43b`
and fixture correction `177aafd7b4` remain local. Independent source reviews
accept the accounting, propagation and fixture contracts; owner acceptance and
source push are pending.

PPD771 adds an explicit `Resource::Charge` declaration. Its default is full
charge. A source may mark an image as authoritative only when it observes the
actual current LLImageGL producer and revision, with invalidation before that
image withdraws or replaces its backing. PPD770 repairs the active-upload
destruction edge needed by this contract. A native texture type, clean State,
shared-pointer count or the earlier census alone does not grant this declaration.

Two separate byte quantities remain available. `estimated_bytes` is the union
charged against the source-cache budget. `referenced_estimated_bytes` preserves
the full unique resource capacity, including authoritative images. An owner with
any full reference is fully charged; promotion and removal of the last full
reference update that charge while preserving the referenced union. Unproved
resources and buffers retain full charge. This avoids reserving independently
owned current-image capacity as if every source lease induced that storage; it
does not free texture storage, reduce the referenced capacity or establish a
marginal RAM saving. Uniqueness follows shared control-owner identity, and
byte values remain logical wrapper-capacity estimates rather than physical
allocation or residency measurements. Full capacity conflicts and overflow
remain invalid.

The configured byte cap, 8192-entry limit, two-frame age policy and current-frame
protection remain unchanged. Actual queued/GPU packets keep independent native
generation leases. Cache-only source/group owners invalidate before image COW;
a retained actual packet still forces COW and preserves the old pixels. Covered
shadow records/recipes carry only a copied identity/revision pair, and restore it
only after the existing exact weak-generation locks succeed. No additional
viewer, State, image or parent Payload owner is added. Generic world recipes,
blanket texture exemptions and prior unselected experiments remain unselected.

PPD772 addresses a separate validation boundary in this proposal. Both group
unions now reject an unknown charge before duplicate-owner merging can hide it
behind a later full declaration. Valid full-wins merges and capacity-conflict
rejection remain intact. No production caller is known to emit the invalid enum;
this is not an attribution of current pressure to corrupt resource metadata.

### Native qualification and retained PPD773 failure

All native scopes below enable Metal API and GPU validation. The scopes overlap
and must not be summed as unique coverage.

| Scope and source | Observed result |
|---|---|
| Working-set helper, `e4b98a32ea` | 901 assertions / 25 cases pass, retaining the original 742 / 19 default-full checks |
| Shadow native scope, `e4b98a32ea` | 975,419 assertions / 44 cases pass |
| New actual producer integration, `46c275c43b` | 443 assertions / 4 cases pass |
| Broad pipeline scope, `46c275c43b` | Exit 42 after 140.012 s: 101 / 102 cases pass; 445,393 / 445,401 assertions pass |
| Corrected affected group case, `177aafd7b4` | Exit 0: 104 assertions / 1 case pass |

The producer cases exercise actual SIMPLE/PBR source and group resource unions,
exact native buffer budgets, copied/weak layout classification, image mutation
before COW, preserved old packet pixels, covered-shadow recipe restoration and
membership proof. Generic records or proof from another producer keep full
charge. Invalid-then-full duplicate rows must fail at the intended group union
and recover after valid metadata is restored.

The broad run's eight failures all belong to an existing active-group age/reader
fixture: it expected 154 charged bytes but observed 150. PPD773 was registered
before correction. The four-byte image is still referenced; the fixture had
mistakenly equated that capacity with budget charge. The test-only correction
checks 150 buffer-charge bytes and 154 full referenced bytes separately while
preserving age, rediscovery, independent reader and final-release assertions.
The focused corrected case passes at `177aafd7b4`. The initial broad failure is
retained; no full 102-case rerun after this correction is claimed, and those
assertions do not establish a production lifetime failure.

### Bounded actual-factory CPU and admission result

The fixed comparison uses the actual `ALScenePublicationNative::world` producer
body, LLImageGL/LLVertexBuffer resources and native material cache in a private
extension of the existing producer test TU. Both arms use the same integrated
`177aafd7b4` producers, headers, libraries and offline shader asset. Control A
compiles the exact `0fcd7095af` working-set body against the current public header,
so it retains the old full-charge policy with a compatible Resource/Stats layout.
Candidate B uses the new helper. This is an explicit policy control, not an old
viewer executable. Both raw link maps confirm all 15 helper/Impl definitions
come from the selected private object, with no archive-helper fallback. The
separate header Resource destructor is linker-synthesized as expected. Earlier
map-decoding review assertions are tooling failures, preserved separately from
measurement and source correctness.

Four processes run once in fixed A1/B1/B2/A2 order, all exiting 0. There are 256
raw rows: 64 warmup rows excluded and 192 measured rows, with 12 measured rows
per run/cell. Each row makes 192 requests: 64 stable sources across three views
of one advancing frame, without changing producer revisions or semantic flavor.
Sixteen current LLImageGL-owned 256 by 256 RGBA8 images supply 4 MiB of image
capacity. The same 1 MiB pressure cap or 8 MiB roomy control applies to both
arms; each source fits 1 MiB, and the 8192-entry bound is never approached.

Only actual native tuples/numeric buffers survive untimed preflight; no CPU
Payload reader keeps denied descriptions alive. Image/geometry creation,
initial material publication, assertions, logs, byte readback and population
walks are outside the clock. The timed scope includes the factory loop, lease
destruction and identical compact scalar consumption. CPU uses
`CLOCK_THREAD_CPUTIME_ID`; wall time uses `steady_clock`. Capture, validation and
HUD injection variables are cleared for this cost run, and actual resource
planning is checked enabled. This does not impose a separate live HUD-off baseline.

Median microseconds per 192 requested factory calls:

| CPU cell | A1 old policy | B1 candidate | B2 candidate | A2 old policy |
|---|---:|---:|---:|---:|
| Legacy, 1 MiB pressure | 350.4785 | 8.5630 | 8.5420 | 361.7920 |
| Legacy, 8 MiB roomy | 9.0420 | 8.5000 | 8.5205 | 8.6875 |
| PBR, 1 MiB pressure | 959.8540 | 11.0410 | 11.7290 | 933.4165 |
| PBR, 8 MiB roomy | 11.5000 | 11.0410 | 11.0830 | 11.2500 |

| Wall-time cell | A1 old policy | B1 candidate | B2 candidate | A2 old policy |
|---|---:|---:|---:|---:|
| Legacy, 1 MiB pressure | 350.6455 | 8.7295 | 8.7090 | 361.9795 |
| Legacy, 8 MiB roomy | 9.1875 | 8.6660 | 8.6670 | 8.8750 |
| PBR, 1 MiB pressure | 960.0205 | 11.2080 | 11.9165 | 933.6665 |
| PBR, 8 MiB roomy | 11.6670 | 11.1875 | 11.2500 | 11.4160 |

Every old-policy pressure row records 165 CPU source builds and 27 hits, 156 false
retains and nine capacity evictions. Candidate pressure rows record zero builds,
192 hits, 64 retained entries and no admission churn. Roomy controls retain all
sources in both arms. Every row creates zero native buffers, publishes zero
native material-buffer bytes and passes the immutable numeric-byte checks.
Actual material-cache hits are one per legacy rebuild and two per PBR rebuild;
source-description publication must not be confused with new native-buffer
publication. Producer revision/flavor/image checks pass; the retained row
checksum is 384, without per-object identities in the public evidence.

Across each B median against both A medians, pressure CPU reductions are
97.5568–97.6390% for legacy and 98.7434–98.8497% for PBR; corresponding wall-time
reductions are 97.5104–97.5941% and 98.7237–98.8325%. A2/A1 CPU drift is +3.2280%
for legacy pressure and -2.7543% for PBR pressure. Both B replicates remain below
both A controls in every pressure ordinal block. Ordinal blocks compare separate
processes, not simultaneous randomized pairs.

The roomy controls have sub-microsecond median differences, alongside A2/A1 CPU
drift of -3.9206% for legacy and -2.1739% for PBR. No ordinal CPU comparison is
adverse; one PBR-roomy wall comparison has B1 above A2. These small control
results do not establish a general speed gain. All rows, both B replicates,
control drift and the adverse comparison remain retained.

All durations are positive, with wall time at least CPU time. They are compatible
with approximately 41.667 ns timer quantization; no independent `clock_getres`
or calibration was recorded. Hit-only rows contain roughly 200–280 ticks.
Per-call values would be averages over 192 requests, not individual nanosecond
precision. PBR base-color differences do not enter `WorldPBRConstants`, so these
sources share the same two HDR numeric buffer owners. The actual unique
full-charge capacity is 27,008 bytes for legacy and 15,264 for PBR, not 64 PBR
pairs; full referenced capacities remain 4,221,312 and 4,209,572 bytes.

This qualifies a substantial reduction in repeated source reconstruction under
the constructed pressure. It does not measure live scene admission frequency,
viewer/frame/FPS gain, GPU time or marginal memory retention. The old helper's
new referenced-byte field is unavailable and emitted as `NA`; zero is never
used as its full capacity. Existing native correctness evidence and the fresh
app check remain separate gates.

### Signed 69844 Home, Midday and regional observations

The canonical Release app build for `177aafd7b4` exits 0 in 36.600 s at
23:57:11 UTC on 2026-12-03. Retained version 26.4.0.69844 has executable SHA256
`9f6a459f86e45aa4db3b755bede0ad94a12472aa178ea04f78cb7ef90d23014d`
and UUID `4F5C13E1-7F20-33B3-800E-EED69A535235`. Its offline metallib remains
`b918e697a6ca4c288278973840e2a6e63002e64ce715ea7c34804f3e718719c0`.
`verify_app` passes in 31.996 s with 346 ARM64 / 0 invalid images; strict signature
verification and doctor exit 0. Matching dSYM generation exits 0 in 153.408 s
and its UUID matches this exact executable.

The metadata-only environment-reader repin `b017c074…` reverses byte-for-byte
to the qualified mode template. Exact new-binary layouts under both dynamic-value
preferences, 24 typed host fixtures, both no-process modes and wrong-UUID
rejection pass without creating a process. A qualifier filename typo failed
before LLDB and is preserved separately. The strict regional gate checks local
selection with no local override and current-instance identity matching the
first parcel/region instance. Push/default fallback or a transition remains
unproved by that gate, not a renderer failure. Fixed sky, day cycle, a regional
Midday asset or an absent sky are allowed; instance routing is not rendered
sky/water proof. The regional read inspects no active sky asset ID.

The fresh normal-profile 69844 run has PID 1600. Home is confirmed from current
simulator features without publishing its private region identity. The native
Window menu shows Exit Full Screen and the HUD menu shows Hide HUD, confirming
fullscreen and enabled HUD. The actual active status is 75% Spatial,
2592 by 1626 to 3456 by 2168; the log identifies sole OpenHTJ2K 0.27.0 pixel
decoding. The exact-app static Midday read reports verified current/local fixed
Midday identity. After requesting the Shared UI option, the separate regional
read reports verified local-cleared routing to the current ENV_REGION instance,
with a day cycle. Both reads explicitly detach/resume and execute no target code.
At those two reads, mirror scalars show initialized, radiance ready/capture
complete and published epoch two; these are not mirror-pixel or pipeline-cache-hit proof.

Private native BMP and reduced PNG outputs are visually reviewed: scene geometry,
avatar, foliage, water and UI are present, with the regional scene visibly darker.
These native snapshots re-render the scene and exclude the OS Metal HUD. They
are not whole-image parity evidence or proof that the HUD has no warning.
The QA receipt collects no camera position, coordinates or avatar count, and
the public report omits private environment identities.

The following are cumulative source-admission snapshots on 2026-12-04, not
interval rates or unique producer counts:

| Observed mode / UTC | Retain calls / successes | False / exceptions | Entries / unique owners | Charged bytes | Full referenced bytes | Age removals |
|---|---:|---:|---:|---:|---:|---:|
| Fixed Midday, 00:11:49 | 1,453,036 / 1,453,036 | 0 / 0 | 4470 / 12,432 | 253,631,916 | 6,273,852,192 | 1,116,562 |
| Shared regional, 00:13:05 | 1,979,315 / 1,979,315 | 0 / 0 | 4705 / 13,099 | 251,310,246 | 6,485,444,238 | 1,519,907 |
| Final restored mode, 00:15:00 | 2,787,212 / 2,787,212 | 0 / 0 | 3082 / 9850 | 210,182,678 | 6,018,320,386 | 2,146,458 |

All three snapshots report zero entry/byte pressure events, capacity rejections
and capacity removals. Regional and final snapshots also report zero
invalid-resource and capacity-conflict counts. The production bounds remain 8192 entries,
3,478,924,288 charged bytes and age two. Full referenced capacity is still
present even though charged bytes are lower; this is logical accounting, not
measured texture deallocation or process-memory reduction. Age removals continue
substantially. No FPS result, paired old/new live speed comparison or general
elimination of source turnover follows from these Home observations.

Additional regional readiness checks observe active 75% MetalFX Temporal at
2592 by 1626 to 3456 by 2168, then active 67% Aurora Temporal at 2304 by 1446
to 3456 by 2168, with frame progress. These qualify activation/readiness smoke,
not temporal quality or pixel parity across modes. The final state is restored
to active 75% Spatial and fixed Midday, verified again by the exact-app static
reader with explicit detach/resume. Final main-lighting counters show 7920
requested, 7918 encoded and two owner exclusions, with zero failed-after-prefix,
serial or input failures. The two exclusions are reported as counters without
per-event causal attribution.

The log records Goodbye at 00:15:06 UTC on 2026-12-04; kernel absence is confirmed
afterward. The mandatory watcher scans from byte zero through process absence,
with safe Quit true and fatal/crash indication false. Raw watcher input equals
the entire 2,054,085-byte final log, SHA256
`7e952d4bade45dc99fe648369165d707d7e4e9b75725235e429db04422b47021`.
It retains 5441 INFO and 128 WARNING records, with zero ERROR/FATAL. Warning
records remain available; these totals do not establish content-warning recovery.
The signed 69844 Info.plist contains the true Game Mode key, while HUD warning
absence and actual Game Mode activation remain unobserved.

The final independent renderer-log review retains two INFO records at
00:15:04 UTC, marked first and tenth occurrence, reporting fresh UI over the
retained pre-UI world because current scene resources are incomplete. These
records are adjacent to shutdown; neither Quit nor this accounting change is
proved causal. They prevent a claim that every presented frame has complete
current scene resources. Shadow group admission also records 15,953 main and
102,287 probe declines, distinct from failed stages. Other inspected execution
failure fields remain zero. These observations and limits remain in the private
`independent-render-log-review-02.json`, SHA256
`be29e1a27cee4304fc0c53a16d22432828db89e5706ac0ddc895d37067926a68`.

These retained-background observations are recorded under existing PPD-002/003;
there is no reported freeze in this run and the marker alone does not reproduce
that symptom. The source guard logs when the retained background source frame
differs from the current frame. The Quit request is logged at 00:15:03, but its
causal role remains unproved. Material/texture-fetch, unattributed HTTP failure,
startup/profile/UI, initial mirror-warming and shutdown inventory warnings also
remain in the private review. Later mirror-ready scalar observations do not
prove every warning harmless. No warning suppression or new GPU fix is selected.

The exact retained candidate is ready for owner review. Source and tool fixes
remain local until owner acceptance and explicit push approval; sanitized
findings publication is separate. Native tests, component timings and the bounded
live observations do not grant owner acceptance or source-push approval.

## Private evidence

Root runtime artifacts `artifacts/metal/issue-46-source-pressure-followup-20261203/`
retain exact commands, outputs, executable identities and log/watch receipts.
The `issue-46-authoritative-image-integration-20261203` group retains native and
app-build receipts, including the initial PPD773 failure. The separate
`issue-46-authoritative-image-factory-cost-20261203` group retains the frozen
control, source/link identities, all four raw runs, independent reducer and
complete control/adverse summaries. Its independent JSON SHA256 is
`26ccd52893b79c93889a29e0d88d7e42a2d75aa2ea319d84a88fb1bb8bfa92f6`.
The source-capacity-failure algorithm-review directory retains four actual-helper
policy cases. The source-admission-attribution author worktree retains host
qualification and exception/control receipts. The image-upload-withdraw worktree
retains test-first/fix commits and source review. No raw log, resource identity,
coordinates, camera or avatar counts are published.
