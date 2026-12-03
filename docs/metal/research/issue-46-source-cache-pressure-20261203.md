# Issue46 — Source-cache pressure: inspect actual rejected admission

## Finding

Source-cache byte pressure is real, but the inspected rejections are not caused
by stale ledger reservations. At three actual byte-capacity rejection branches,
every cached publication still matched its ledger entry. Reclaiming withdrawn
entries would have released no ledger charge at these stops. The final breakdown
attributes94.5% of the charge to texture owners and5.5% to buffers. Keep the existing
current-frame protection, resource budget and independent reader lifetimes.

This continues PPD106/274/275 separately from the qualified PPD763 render-target
reuse repair. No source-cache production change is selected by this inspection.

## Exact run and inspection route

Retained candidate69827 uses native source
`55422359c555cdc3d3a6bffe2b12fc591f75b802`, executable SHA256
`e30edd46bcc664c0968e53484da88d55021b0a5de37e9af16ef1da0ea47497bf`,
UUID `32DFC248-2CDF-316B-B26E-7353974AE734`. Root launches the same physical app
at16:59:46UTC with the normal saved profile, Home, main-lighting render pass on,
HUD/encoder timing on and capture, validation, stage counters and diagnostic
family splits off. Native fullscreen is entered and confirmed through the
Window menu. Advanced graphics shows active75%Spatial,
2592x1626 to3456x2168. Midday is actively reapplied after setup; static inspection
confirms the fixed local Midday identity. Sole OpenHTJ2K0.27.0 is observed in the
actual log. No camera position or avatar count is collected.

The mandatory watcher attaches immediately after launch, reads from byte0 and
continues during all debugger stops. The native source cache is unchanged by
PPD763 and the later log-watch tool commits through localcc02a104.

A private static-only LLDB reader is qualified against this executable's actual
DWARF/global identities, with12 known host-byte fixtures, no-process rejection,
wrong-UUID rejection and independent source review. It reads only cache metadata,
State publication metadata and initialized weak-resource vectors. It executes no
target methods, getters, expressions, constructors, refcounts or JIT, and uses no
dynamic/synthetic values. The reader emits aggregates without source/resource
identities, addresses or raw bytes.

Success requires valid linked-list traversal, matching list/lookup counts,
deduplicated per-entry owners, consistent per-owner byte estimates, matching
resource-map owner count and equality of derived unique bytes with Impl.bytes.
Unqualified snapshots are not viewer-defect evidence. Shared ownership control
blocks define the unions; adding per-entry resource sums would double-count.

## Observed population

| UTC stop | Stable location | Entries / unique owners | Charged bytes | Stale entries / stale-only bytes |
|---|---|---:|---:|---:|
|17:02:46|One-shot doFrame entry|363 /1763|2,459,495,320|6 /161,656|
|17:03:50|Actual capacity rejection, working-set line199|2701 /7108|3,472,482,034|0 /0|
|17:05:29|Actual capacity rejection, working-set line199|2794 /7109|3,466,214,470|0 /0|
|17:13:26|Actual rejection, with resource-kind classification|2719 /7183|3,462,428,002|0 /0|

The configured cap is3,478,924,288bytes,8192entries, age2viewer-frame units.
All four censuses pass the consistency checks. Each debugger session explicitly
detaches and resumes the same viewer; these stopped observations are outside
performance measurement.

At the between-frame stop,357 entries have matching clean publishers. Six
withdrawn entries share710,240bytes with matching publishers and exclusively
reference161,656bytes (about158KiB). They are all from a different relative frame.
That between-frame stop is below the cap, with1,019,428,968bytes headroom; it
establishes only this small stale population. The actual rejection stops below
test saturation separately. The cache is dynamic; stale entries can still exist.

At all three rejection stops, all entries have matching clean publishers and are
relative-current-frame entries. There are6,442,254/12,709,818/16,496,286bytes of
remaining budget respectively, but the requested additional amount exceeds the
available headroom on this branch. These headroom figures are cap minus observed
ledger charge, not requested sizes measured from optimized-out
locals. The configured entry limit is not exhausted. Thus these are real byte
admission failures with no stale charge to reclaim at these points.

The second rejection's function-only stack identifies:

`ALNativeSourceWorkingSet::retain -> ALScenePublicationNative::publish -> world ->`
`captureMetalPublishedWorldBatch -> captureMetalWorldPublishedPass ->`
`capture_metal_pbr_batches -> LLDrawPoolGLTFPBR::renderDeferred`.

The optimized binary does not expose valid local values for `additional`,
`source_bytes`, `mask` or argument `frame` at this instruction. They remain
unknown; no register is guessed to represent them. Offline DWARF/disassembly
independently confirms the missing locations. Function names locate this one
request in PBR world capture, not the distribution of all denials.

## What fills the byte budget

The final rejection extends the same census with static reads of each unique
weak owner's control-block vtable. Exact executable symbols and constructor
instructions qualify the buffer and texture address points; loaded pointers
resolve against the pinned executable UUID/file addresses. Unknown types remain
unknown. The ledger's weak reference keeps the control block available; no
resource object, descriptor, native Metal object or strong count is inspected.

| Shared-owner kind | Unique owners | Charged bytes | Share of charged bytes |
|---|---:|---:|---:|
|Texture|987|3,271,262,756|94.48%|
|Buffer|6196|191,165,246|5.52%|
|Unknown|0|0|0%|

Every per-kind partition sums exactly to its global union. No entry is stale in
this census. This directly locates the logical reservation in texture estimates;
it does not establish texture over-allocation, duplicate native backings or which
texture usages are expensive to shade. Type identity is the shared control owner,
not an independently verified physical GPU allocation. The rejected request's
resource-kind mix is not collected; this table describes the already charged set.

The separate kinds reader passes the original12 byte fixtures plus6 kind/unknown
cases, actual executable symbol gates, no-process/wrong-UUID rejection and
independent review. Its frozen SHA256 is
`b11c31daeaf2c5d20cb586347bb76494e60560c0b66415acfcbb9e46959e0292`.
An initial root pre-attach hash guard rejects the changed file because its hash
differs from the reviewed revision; no attachment occurs until the final file is
qualified and independently accepted. Original reader and receipts are retained.

## Meaning and limits

The ledger estimates entire native buffer and image-wrapper capacities and
deduplicates resources shared by publications. Current images and in-flight
commands have independent owners. Charged bytes are not incremental cache RAM,
physical GPU allocations or bytes necessarily freed by withdrawal. The viewer's
cap is its own clamp(recommended working set/16,256MiB,4GiB) policy, not a measured
optimum.

Retained normal Club CPU samples independently locate real accounting-tree
lookup and eviction/destruction work:320 retain-context observations split into
194 other retain work,93 removal and33 additionalBytes. These samples are from
an earlier unchanged source-cache implementation, not a timing attribution for
this later Home run. No FPS or CPU/GPU improvement is claimed here.

Next, determine how texture-heavy reservation affects reuse of CPU source
descriptions, distinguishing already independently owned images from generations
kept alive by the cache. Use the existing CPU evidence to identify a specific
reconstruction/allocation cost before selecting a narrow policy experiment.
Preserve the rejected generic world-recipe history and unselected PPD762 lookup
experiment. A budget increase, stronger retention or blanket denial cache is
not justified by the current evidence.

## Run closure and log watch

Home rendering resumes after each explicit detach. The owner-visible scene,
water/foliage/avatar and worn HUDs remain visible before normal Quit17:14:11UTC;
this is not a broad image-parity claim. Kernel PID absence is independently
confirmed. The watcher retains exactly3,980,984bytes from startup through Quit,
byte-equal to the final log, SHA256
`088a15772963dc0aea26e913ad8f81b3946339661f0de439fcf3af59b8e302f3`.
There are189WARNING and0ERROR/FATAL records, no critical watcher family. Ongoing
HTTP/material/texture-fetch warnings remain visible, with no recovery inferred
from silence. Final optional CPU cohort compilation records290 failures:
289source_record and1native_retain; preserve these distinct from zero main-lighting
execution failures, zero failed shadow views/stages, zero shared-scene source
failures and zero native material-buffer/preparation-allocation failures.
Lighting requested/prepared/encoded are16,320each. Readiness/admission fallbacks
do not alone establish dropped rendering. No source-cache fix or FPS gain is claimed.

## Private evidence

Runtime worktree artifacts:
`artifacts/metal/issue-46-source-ledger-census-reader-20261203/` retains the exact
reader, actual schema/global gates, host fixtures, preparation failures,
successful offline qualification, peer review, live-census01/denial02/03,
denial-kinds04 and final run/watch
command/output/JSON receipts. Original reader SHA256:
`72a45a011535b0fc951d3dc0ba691994f4f8547cae19984c23cc1a8a0d205e29`.
The retained candidate's private run directory is `runs/20261203T165946Z`.
Raw logs, process traces and captures stay private; only sanitized findings are
published.
