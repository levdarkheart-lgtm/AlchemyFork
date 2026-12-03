# Issue46 — Small CPU reconstruction changes after source-cache attribution

## Selected local candidates

The [source-cache census](issue-46-source-cache-pressure-20261203.md) found live,
texture-heavy byte reservation at actual rejections. This follow-up removes two
small repeated CPU operations without changing cache admission, budgets, image
quality, rendering commands or shader code. Source-cache pressure itself remains
open; these are not claimed fixes for all rebuilding or viewer FPS.

- **PPD767, local52b0027572:** retain the immutable texture allocation estimate
  when its wrapper is created. Source accounting reads that estimate instead of
  recalculating it through mip/dimension/format helpers on every reconstruction.
- **PPD768, local2e507f395e:** pack one PBR constant table and set its normal-HDR
  selector before each of the same two immutable material-cache requests.
  Both normal-format buffers and their failure ordering remain intact.

Combined source is `2e507f395e793ecc88bd6d77b488a9f681c3e4ab`, based on localcc02
with the qualified target-reuse/watch work retained. Changes remain local until
owner testing, agreement and explicit source-push approval. The previous69827
review candidate is preserved.

## Why these operations were worth checking

The retained normal Club CPU trace4a4b has5614 main-thread1ms-weight samples.
Excluding the previously inspected320 retain-context observations leaves a
disjoint613 factory-route union: world234, ordinary shadow225, covered-shadow
restoration154. These routes include checks and cleanup; they are not all builds.

Within world234, the disjoint classification is material-source91, texture-size
estimate41, owner-account18, native-tuple7, payload-extend23, publication6,
recipe-remember2 and remaining description/factory work46. Material-source91
includes61 native-buffer-creation,18 other cache and12 other source observations.
These are sampled stacks, not calls, unique resources, additive timings or a
later Home cost attribution.

All41 texture-estimate observations contain world/buildWorld/resolve. Leaves
include the estimate, width/height, block width/height, byte size and saturated
arithmetic. Existing native material fast paths, weak byte-cache reuse, tuple
reuse and covered-shadow byte recipes were already present. No bypassed valid
publication, texture-view double charge or missing general recipe was proved.
The prior broad world-recipe proposal remains rejected: retained full-path cost
rows include flat/adverse PBR preparation and adverse consumed legacy wall time.
PPD762's duplicate-accounting-walk experiment also remains unselected.

## PPD767 — Immutable texture estimate

`ALMetalTexture` already exposes `estimatedAllocationBytes()`. It now stores the
same native descriptor estimate once at construction and returns that scalar.
`ALScenePublicationNative::textureBytes()` delegates to it. Successful creation,
IOSurface import and shared-backing construction all initialize the value.
Uploads, mip generation, generation publication and debug labels do not change
the descriptor's dimensions, format, mip count, slices or sample count.

The native estimation arithmetic is unchanged. The old source helper's saturation
and the native helper agree for accepted texture objects; invalid/out-of-limit
descriptors cannot produce an object through these creation paths. No accepted
object mismatch was found. The wrapper gains one8-byte scalar and computes its
estimate at creation; comparative texture-creation cost is not established by
the method timings below.

Original reference1eb44bbd1b already caches LLImageGL's published texture-memory
accounting after allocation. This native change preserves the current wrapper's
capacity accounting and resource generations, rather than copying GL mechanics.

Real-device checks with Metal API and GPU validation pass **118 assertions in
2 cases**. Independent expected totals cover NPOT mip chains, BC block tails,
float/depth formats, arrays, cubes, cube arrays and MSAA. Checks also cover caller
descriptor mutation, labels, alias survival, padded IOSurface tight estimates,
upload/mipmap stability and exact readback pixels.

The private cost fixture executes the exact frozen cc02 production helper against
the actual cached API on the same retained resources. Linked-code inspection
confirms the legacy helper's native getter calls and the candidate API's scalar
load/return. Runtime-selected resources, all timed calls and checksums remain in
the optimized executable; this is not a cached-literal model.

| Actual resource cell | CPU ms, old → cached | Wall ms, old → cached |
|---|---:|---:|
|Single mip|0.449834 →0.081459|0.449667 →0.081292|
|Mip chains|2.778167 →0.081751|2.794062 →0.081625|
|Arrays/cubes|2.249063 →0.081458|2.248897 →0.081292|
|Mixed|2.267667 →0.083917|2.270167 →0.083750|

Each value is the median per65,536-call batch. All14 real resource shapes,
including BC/MSAA, are supported and pass parity. The fixed run retains15setup,
32warm and96measured rows; setup/warm rows are excluded from cost summaries.
Each cell has12 measured rows per arm and6 balanced ABBA/BAAB quartets. CPU and
wall improve in all6 quartets per cell, with no adverse/equal quartets and no
rerun. CPU reduction is81.89–97.06% **for this helper component**. These data do
not establish scene frequency, total CPU or FPS benefit.

## PPD768 — Pack both PBR formats from one table

The actual source and optimized69827 executable perform two1296-byte clears and
slot-pack loops. The tables differ only in config[2], the normal-HDR selector.
The candidate initializes one stack table, sets that selector to0/1 and retains
the original two hash/cache requests, labels, buffers and early failure checks.
The linked qualification binaries confirm two inlined packing sequences in the
control versus one call to the actual outlined builder in the candidate. Both
still have the legacy cache call and two PBR cache call sites.

Original1eb44bbd1b uses scalar/per-slot material uniforms; this two-format immutable
native table is new. Authored transforms, emissive/roughness/metallic/alpha math
and both normal-HDR variants remain required. The repair changes CPU packing.

The same native case passes **465 assertions before and after** the edit, with
API/GPU validation. It exercises1/8 slots, masked/unmasked materials, normal-HDR
false/true and direct/owned rendering against the manual material path, including
positive pixels/depth, exact pair ABI, invalid late-slot transaction preservation
and recovery with the same two live cache buffers. Native allocator failure is
not injected; the original request/failure order is preserved in source and
linked calls.

The cost fixture calls the actual public material-source publication API with a
real device, cache, source and buffer owners. Root runs exactly A1→B1→B2→A2,
256 calls per row. Each process retains96 rows:24warm and72measured; each of six
cells has12measured rows and balanced positions. All384 rows pass exact counters.
Each PBR-hit row has512hits/0publications; a real distinct-byte miss has
0hits/512publications/512native buffers/663,552bytes. Sealed rows perform no
cache work, while legacy-hit rows have256hits. Input creation, seed acquisition,
checks and later source/buffer destruction are outside the timed interval.

| Cell | CPU µs/call A1 | B1 | B2 | A2 |
|---|---:|---:|---:|---:|
|PBR1 hit|3.529541|3.450357|3.455648|3.489664|
|PBR8 hit|3.644533|3.539063|3.547203|3.595215|
|PBR1 miss|8.717121|8.414145|8.239828|8.268311|
|PBR8 miss|8.856039|8.425049|8.321615|8.360107|
|Sealed PBR8|0.011639|0.011230|0.011393|0.011313|
|Legacy8 hit|0.479168|0.476482|0.475994|0.475262|

Both PBR-hit B medians beat both controls in CPU and wall, about1–3% across
comparisons. Individual blocks still include adverse results: versus A2,
PBR1 B1/B2 have1/12 and3/12 adverse CPU blocks; PBR8 has2/12 for each.

Miss benefit remains unproved. Miss controls drift5.15/5.60% in CPU; B1 is
adverse versus A2 by1.764/0.777% CPU and1.799/0.985% wall. B2 is modestly below
A2 in miss CPU. Legacy B medians are0.257/0.154% adverse versus A2 in CPU;
sealed results are mixed, with very short timed batches. All comparisons are retained.
The candidate is selected for owner review as a small hit-path improvement;
there is no general miss, whole-factory, scene, GPU or FPS improvement claim.
The fixture does not exercise expired-cache/pruning pressure or the scene's
admission/denial mix.

## Integrated validation and delivery status

Combined native checks pass **32,487 assertions in20 cases**, including the
new cases, material-source paths, source-cache epoch admission, retained
backgrounds and offscreen resource scheduling. This overlaps the focused counts;
do not sum them as independent coverage.

Doctor exits0 on M1Max/64GiB/macOS27.2.1/Xcode27.2. An initial root build selected
the wrong RelWithDebInfo configuration and is explicitly interrupted130; it is
not passing evidence. Canonical Release native builds pass106.996s (texture),
8.495s (PBR control) and17.095s (PBR candidate). A cache-preserving CMake refresh
leaves the selected channel/tests/source-recording/LTO/decoder settings unchanged;
the canonical viewer build passes296.609s. Retained review app **69833**, source
2e507, executable SHA256
`9ed796fea74bdbee0bf81461b0cdadf518447a9e4ed60a402a1a56f9ace7521d`,
UUID `3D388C11-1D79-341F-941F-3E8C1214C569`, retains metallibb918e697…719c0.
Package verification passes346ARM64/0invalid slices and strict/deep signature.
Adjacent1.6GiB dSYM matches the executable UUID, SHA256
`bf3761e21e8b2bf08c1356b5b12116a1858efa82ac0094539bd32cd900cbd794`.
The symbol tool exits0/145.839s; its unknown --num-threads option warning is
retained and no requested concurrency claim is made.

Root launches the exact staged app at18:38:57UTC with the normal saved profile,
Home, HUD/encoder tracking on and capture/debug/family-split flags off. Sole
OpenHTJ2K0.27.0 is observed at runtime. Native fullscreen is entered and confirmed
by Exit Full Screen; advanced preferences and live status show75%Spatial,
2592x1626 to3456x2168. Midday is actively reapplied after setup; a separately
qualified static-only reader verifies the fixed local Midday identity at a
one-shot frame boundary and explicitly detaches/resumes. No target code executes.
The mirror scalars are ready/complete with epoch2 matching published2; these
are scalar observations, not mirror-pixel or archive-hit proof.

Home foliage, water, avatar, shadows and worn HUDs remain visible after setup and
inspection. This is a functional smoke check, not broad image parity or an FPS
comparison. Normal Quit18:42:42 and independent kernel absence are verified.
The mandatory watcher retains exactly1,181,373bytes from startup through Quit,
byte-equal to the final log, SHA256
`2b147c19ab4129ad3d3ab7e45941d8099d71732733a02f4c5b3e86381d0dcd2f`.
There are107WARNING/0ERROR-FATAL records and no critical watcher family.

Final inspected lighting requested/prepared/encoded are4200each, with failure,
missing-input and decline fields0. Inspected shadow/shared-source/UI/material-
buffer/producer-allocation/recipe execution-failure fields are0. Two optional
CPUcohort failures are both source_record; preserve these separately from
rendering failures. Source invalid/conflict/oversize/exception fields are0.
Logical byte pressure persists:2,147,350events =1,190,786capacity removals +
956,564rejections. Current budget/guard and all ownership semantics are unchanged.
Known HTTP, material/texture-fetch and callback warnings remain visible, with no
recovery inferred from silence. Earlier source-cache and separate render-pass
leads stay open.

Candidate69833 and its profile/HUD launcher are retained under
`/Users/dekstroza/Alchemy-candidates/issue-46-source-rebuild-20261203/`;
DELIVERY.json records ready_for_owner, owner verification pending and source
push approval not granted. The viewer is closed before offline reduction.
No owner acceptance or source push is inferred from these checks.

Private evidence stays under the runtime worktree's
`artifacts/metal/issue-46-texture-estimate-20261203/`,
`issue-46-source-ledger-census-reader-20261203/source-rebuild-cpu-review.json`,
`issue-46-source-rebuild-20261203/`, and the separate PBR author's
`issue-46-pbr-constant-pack-20261203/native-publication/` folder. Exact raw rows,
source/archive/executable hashes, commands, actual call-path proofs, corrected
host-reducer/proof failures, independent reviews and adverse results are retained.
No additional timing run is required to improve these reported results.

## Owner-running log check — 22:05–22:09 Dublin,2026-12-03

Owner independently starts the retained69833 at21:59:53UTC. Kernel PID49955
and executable SHA9ed796fea…7521d match the staged candidate; watcher49956 has
startup readiness and remains active. This is read-only inspection of an owner
session: no focus, settings, travel, camera, capture, debugger attachment or
viewer lifecycle action. Fullscreen/Midday are not re-attested for this run.

The22:05fixed prefix has0ERROR/FATAL and no critical watcher family. Main
lighting accepts/prepares/encodes6600 with failure/input/decline fields0; main
and probe shadow failed-view/stage/end-incomplete and shared-source failures
are0. Optional cohort18failures split5source_record/13native_retention; these
remain distinct from renderer execution failures. Source invalid/conflict/
oversize/exception and native material-buffer/upload failure counters are0.

Byte pressure persists:3,478,924,214estimated bytes against3,478,924,288budget,
4,077,331rejected admission attempts and2,510,424capacity removals at22:05:09.
These are cumulative calls/ledger removals, not unique objects, physical RAM or
FPS costs. A separate22:09:20sample shows target-pool reuse233210/237336 and
0evictions; the source-pressure lead stays separate from qualified target reuse.

Content loading warnings include HTTP403 texture failures, GLTF material fetch
failures/exhaustion and generic HTTP timeouts. Twenty600-byte/full-response
messages are distinct from the403texture keys; do not call them403fallbacks or
assert successful decode from this handling. Duplicate equal-version appearance
messages are rejected by the existing protective stale-update guard.

Mirror radiance first publishes from six complete faces at22:00:11. A later
22:02:27warming warning reports faces_complete=1/owner_ready=1 and temporarily
unadvertised mirror data. The success message is process-once, so this log cannot
prove current readiness or persistence/recovery after the later warning. This
is an observation to retain, not attribution to the CPU changes or a proved new
rendering defect. No native radiance-publication error line is present.

Private fixed-prefix numeric/warning receipts are retained under
artifacts/metal/issue-46-owner-log-20261203-2204. The owner viewer and continuous
watcher remain running; no code or candidate change is made.


## Follow-up — source admission and image ownership

The owner explicitly continues pressure diagnosis. [The admission/ownership
report](issue-46-source-pressure-followup-20261203.md) distinguishes our logical
byte cap from physical GPU memory, reproduces removal-before-rejection, adds
per-invocation outcome attribution and qualifies a separate image-withdrawal
repair. It also tracks the requested Game Mode declaration. Budgets and actual
rendered-reader lifetimes remain unchanged; follow its exact candidate/runtime
qualification rather than inferring a pressure or FPS cure from these changes.
