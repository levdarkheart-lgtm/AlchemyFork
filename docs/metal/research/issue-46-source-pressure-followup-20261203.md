# Issue46 — Source-cache admission and texture ownership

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

### Narrow accounting candidate — qualification pending

PPD771 distinguishes explicit producer-observed authoritative images from
unproved native leases. Default is full charge. Capacity metadata remains exact;
a resource with ANY full reference is fully charged. Only sources tied to the
observed LLImageGL producer/revision may declare image co-residency, and existing
publication invalidation must release their caches before replacement/withdrawal.
PPD770 fixes the explicit active-upload destruction edge required by that contract.

Corecca6f82ed3, shadow-proof608d162e8b and scene/group/membership propagation
ad370c439d are integrated locally. Both default and mixed-reference promotion/
demotion, full-wins owner deduplication, capacity/conflict/overflow checks and
reentrant callbacks remain bounded. Count8192, age2 and configured byte cap stay
unchanged. Referenced full capacity is a separate statistic from budget charge;
its reduction is not claimed. Generic native textures/buffers remain fully charged.
Covered recipes carry only exact-generation/producer proof; no additional viewer,
State, image or parent Payload owner is added. No generic world recipe is revived.

Independent review finds and corrects PPD772 in e4b98a32ea: both group unions now
reject invalid charge values before full-wins merging. Source-only review accepts
the correction and full propagation. The core author's actual helper tests pass
901assertions/25cases, retaining all original742/19default-full checks; native
shadow proof and production integration execution are still pending. Full native
build, a bounded actual-factory CPU/control comparison and a new signed viewer
are being qualified. Owner explicitly requests regional/shared environment testing
in addition to fullscreen/Midday/HUD/log watch. No selection, live admission or
FPS improvement is claimed before these checks.

### 69838 diagnostic session closure

Owner authorizes autonomous overnight continuation. Root requests normal Quit
after the selected census. Goodbye23:08:24UTC and kernel absence are observed.
Full watcher raw equals6,564,574final bytes, SHA256
3fad8767d284eefa0bd2b4c52ea750362428dae91e079a63d25def687dbf7420;
284WARNING/0ERROR-FATAL, no fatal/crash indication. Source/cache pressure is not
fixed by this69838control. Raw warnings remain visible for review; a new accounting
build must have its own identity/readiness/runtime checks. No viewer remains
running during offline native qualification.

## Private evidence

Root runtime artifacts `artifacts/metal/issue-46-source-pressure-followup-20261203/`
retain exact commands, outputs, executable identities and log/watch receipts.
The source-capacity-failure algorithm-review directory retains four actual-helper
policy cases. The source-admission-attribution author worktree retains host
qualification and exception/control receipts. The image-upload-withdraw worktree
retains test-first/fix commits and source review. No raw log, resource identity,
coordinates, camera or avatar counts are published.
