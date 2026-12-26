# Issue51 — shutdown pipeline archive-save failure

## Accepted integration to main — 2026-12-04

The owner explicitly accepts this repair and authorizes its merge to main.
Integration starts from exact latest main
`bf9890945b89de3e91004ac4cd9feec8e5e1a9c6` on
`codex/issue-51-archive-recovery`. Only almetalpipelinecache.h/.mm,
its pipeline-cache test and llviewerwindow.cpp are selected from qualified
`eb70c2866a56480b9e18cbab334d3954e068c921`; each is byte-identical.
Their pre-repair versions are also identical between main and the prior
issue47-derived baseline. No issue47 renderer retirement source is included.
PPD777/778/780 histories are imported solely to preserve the stable contiguous
defect IDs; their candidate source and pending acceptance remain separate.

[Issue52](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/52) now owns
the separately observed PPD781 directional-shadow failure. The saved probe census
identifies output admission, not a main-shadow producer failure. Shared selection
preceded onset by about80s; the first warning followed the read-only debugger
detach, which does not establish causality. Warnings stop near Midday restoration.
Do not treat successful archive saves as a clean regional-rendering result.

Main integration commands/results and guarded merge identity are recorded below
when executed. Earlier pending-owner/no-push statements remain historical.

Issue: https://github.com/levdarkheart-lgtm/ReziumViewer/issues/51
Register: PPD779. Owner requests a separate parallel investigation on2026-12-04.
Assigned branch: codex/ppd-779-archive-save, from local56489d2f53e86e84e1a185e5d2f50eed9df23260.
Observed viewer:26.4.0.69803/source81f45e90e95ebee002f85f494b8f9240183f51d9.
Accepted main baseline:bf9890945b89de3e91004ac4cd9feec8e5e1a9c6 (PR48/50).
Historical pre-acceptance status: ready_for_owner; superseded by the accepted integration section above.

## Observed failure and boundaries

The completed normal-profile Home mode-check run reports one shutdown error at
2026-12-04 12:31:00UTC: Metal binary-archive serialization cannot generate machO,
expecting a fragment stage in internal pipeline345. Ordinary rendering continues
to normal Goodbye12:31:01. The complete private log is2,474,550B/7456lines,
SHA2569ef7c0e9613958ba3f20caeec6057665e4f44b0959ca180a323d1278c52edd8c;
its0ERROR/FATAL severity does not negate the actual ShaderCache warning.

Accepted69844/69797 sessions and the first69803 attempt have no matching warning.
Cache source/header/test are byte-identical to mainbf9890. This does not establish
an inherited defect, issue47 regression, invalid depth-only pipeline or Apple
driver bug. Exact failed incremental descriptors were not recorded before exit.
Temporary Metal compiler/archiver files named by the error are no longer present.

This task owns pipeline-cache code/tests only. Root owns canonical register/state
and issue47 shadow retirement. No cache reset/deletion, renderer flag change,
validation weakening, speculative archive partition, viewer launch, frame capture
or profile is performed by this investigation. Source fixes remain local pending
owner review. Existing ordinary/selective cache tests passing in issue47 are
component evidence, not proof this runtime archive saves successfully.

## Source ownership trace

`LLViewerShaderMgr::configureNativePipelineCache` uses the ordinary shader-cache
preference, normal cache directory and viewer version; secondary instances are
read-only. `ALMetalPipelineCache` namespaces by source/OS/device/validation inputs,
retains separate render/compute archives and serializes each dirty archive to a
temporary path before rename. Each successfully added native descriptor is copied
into `Archive::pending`, retaining its functions until durable save. A failed save
reports the original error and reconstructs the dirty archive from the durable
file plus pending descriptors. Rendering PSOs already compiled remain usable.

The existing render/compute separation addresses a previously observed packing
failure; this incident occurs in a render-only archive. No current source proof
shows that another partition would cure it. Fragment-less PSOs are intentional
for visibility/depth work, and the renderer rejects missing named shader entries.

## Completed bounded controls

Raw source, tools, command argv, exit status, timings and hashes are private under
`artifacts/metal/ppd-779-archive-save-20261204/`. Controls use SDK-only Objective-C++
programs, M1 Max/macOS27.2.1/Xcode27.2, Metal API validation1 and shader validation0.
No viewer/application objects or stale fork libraries are linked. Programs compile
with `xcrun clang++ -std=c++20 -fobjc-arc -framework Foundation -framework Metal`.

| Control | Actual result | Meaning/limit |
| --- | --- | --- |
| Fresh and loaded small archives: color, nil-fragment depth-only, color-write-disabled and raster-discard pipelines | Ten saves pass,0.427s, exit0 | Simple stage-shape mixing does not reproduce this failure. |
| Copy actual durable render/compute files | Original/copy hashes match; originals remain unchanged | Preserves prior successful archive without modifying owner cache. |
| Apple metal-source extraction | Render/compute extraction exit0; render configuration has265records and one nil-fragment visibility record | Saved archive already supports fragment-less rendering. Internal error345 is not mapped to an application/configuration index. |
| SDK load and reserialize copied actual render archive | Pass | Existing durable file is readable/serializable in this control. |
| Extend that loaded copy with96 additional valid mixed-shape PSOs, then save | Pass; combined load/extend run1.055s, exit0 | Loaded-archive extension by itself does not reproduce the real descriptor sequence. |

Original durable render archive:10,772,544B,
SHA2566f8936600d737d490a25ba36fcbb7d960570ba6dc840d369dc34ef6c200bd942.
Compute archive:298,112B,
SHA256c035eb6382d6ff5a8e9789039f75b285700735189aea4de8159b4cf5ff6ea024.
Both timestamps are12:21:41UTC, the first69803 attempt's successful shutdown.
They are not a complete archive of the later failed run. Bundled library SHA256:
26c5f7732e335bed9a70249869169c789fef92840c641198d0523aba860d6e82.

Private probe setup failures are retained: first compile used incorrect uppercase
URL instead of native url; initial raster-discard vertex returned a value despite
disabled rasterization and was correctly rejected by Metal. Corrected probe uses
a void vertex function. First native-archive receipt tried hashing its private
input after serialization; Metal had moved that input to the save output. The
receipt now hashes beforehand, records this observed native behavior, verifies
outputs and independently rechecks original owner archives. These are probe
errors/behavior, not additional viewer defects or successful reproductions.

## Apple guidance and public-issue search

Apple documents [runtime archive creation and extraction](https://developer.apple.com/documentation/metal/creating-binary-archives-from-device-built-pipeline-state-objects):
collect actual descriptors, serialize, then use metal-source to inspect the
pipeline configuration. Specialized-function serialization is supported on this
host's OS. Apple also explicitly permits a
[nil fragment function](https://developer.apple.com/documentation/metal/mtlrenderpipelinedescriptor/fragmentfunction)
for depth/stencil and visibility operations. No exact matching public Apple forum
report, acknowledged fix or documented workaround is found in the bounded search.
Generic archive documentation does not establish that this warning is an Apple
defect. No external error prose is treated as permission to alter viewer settings.

## Next concrete evidence

Root will first review ordinary issue47 candidate shutdown logs; the new cleanup
candidate must not be relabeled as an archive repair. If the warning recurs, retain
the exact source/library/mode history and durable archive before another run can
prune its version namespace. A focused reproduction may require partial warm/save,
then a fresh process loading that archive and activating the additional resolution
modes. This is a hypothesis suggested by the observed two attempts, not a proven
trigger or a request for another broad performance campaign.

Proposed private diagnostic, for review before implementation: at the existing
serialization-failure branch, inspect already-retained pending descriptors and
the NSError domain/code/userInfo. Record descriptor labels, stage names/identities,
color formats/write masks, depth/stencil formats, sample count, indirect/tessellation
properties and archive kind/generation. Do not mutate successful rendering or
replace shader functions. Native fragment specialization values may not be
recoverable from a specialized MTLFunction alone; correlate the actual factory
call if necessary instead of inventing values. Numeric pipeline345 alone cannot
select a label. Reproduce the identified descriptor set in a task-private SDK
tool, then test one bounded corrective hypothesis against its failing control.

At the initial investigation handoff, no diagnostic implementation or speculative
product fix was committed. GPU slot was released after the short controls; root
serializes further native workloads.

## Private failure-only diagnostic proposal

2026-12-04: Root requests a concrete isolated patch for review if ordinary69807
shutdown reproduces the warning. Its cache implementation and bundled library
remain unchanged; no archive repair is inferred from shadow cleanup.

The proposed almetalpipelinecache.mm-only diagnostic is explicitly private and
gated by an absolute ALCHEMY_METAL_CACHE_FAILURE_DIRECTORY environment path. The
sole call is inside the existing failed-serialization branch, after preserving
the original error and before file removal/restore can discard pending evidence.
It copies already-retained descriptor metadata into one JSON report: pending
ordinal (not Metal's internal ordinal), labels, vertex/fragment/compute names,
native function identities and declarations, color formats/write/blend state,
depth/stencil/sample/indirect/tessellation fields, native descriptor description,
archive generation/compatibility/version and detailed NSError domain/code/userInfo.
Actual specialization values remain explicitly unavailable through this public
MTLFunction view; source-factory correlation may still be necessary.

Each failure gets a unique0700 private directory. Existing durable and failed
temporary files are copied when still available; neither original is moved,
serialized or modified. JSON/copy failures are contained and do not replace the
original cache failure or recovery behavior. No report is attempted on success,
and no archive partition/disablement, shader/validation behavior or render path
changes. The probe must stay out of any shipping candidate or final repair.

Patch status: prepared for root review only; not integrated, built, run or pushed.
Diff checks pass; no compile/runtime success is claimed. A real failure report's
existence, valid JSON, complete pending count and original/copy hashes must be
independently checked before treating it as evidence. Ordinary unchanged-cache
69807 shutdown remains the first control; use this private patch only if needed.

## Completed69807 cold namespace control

2026-12-04: Root completes ordinary Home QA of26.4.0.69807/source6eda24660b
after the additional shadow retirement. The bundled library remains26c5f7732e...
and cache implementation is unchanged. The private probe above is not applied;
this child performs only log/source/file review, not viewer/process control.

The completed run has2,144,741B/6473lines,
SHA25612749df01029f1e7b84f405d5c432d89a25bbaab3e453e783aceeff68ef94510,
5725INFO/131WARN/0ERROR-FATAL. Normal Goodbye13:19:53UTC and watcher process
absence13:19:55.379017 agree with root's independent kernel absence. No archive
save/machO/fragment-stage warning occurs. Render/compute archive files are newly
durable at13:19:53; task-private copies match their originals:

| Archive | Bytes | SHA256 |
| --- | --- | --- |
| Render |11361056|bdd873c4a0bea8b55766d60be8d70a6753a6e316ad6b1c5a54aa17fd4bcdf69f|
| Compute |298112|159aed23b6b07c50c746dc1de0fd660fbae937ca743d4b16075d3ef9d0c8cfd9|

This is a distinct cold-cache control. `LLViewerShaderMgr` puts the viewer version
in application_version; `ALMetalPipelineCache::configure` includes it in the
compatibility digest, so69807 does not use69803's namespace despite identical
shader/cache code. Before this run only the two69803 files were observed; during
the run the normal shader_cache contained no owned archive files. The source
startup chain is LLViewerWindow init → configureNativePipelineCache → configure,
whose directory iteration removes obsolete same-device/default-namespace regular
files. Empty files observed at runtime are consistent with that code, but no
unlink trace or live cache-load counters were collected. No manual cache restore,
reset, override or deletion is used. **This successful cold save does not repair
or reproduce the prior loaded-archive/incremental failure. PPD779 remains open.**

Related closed-log observations:70main-lighting census samples end at8280
requested/prepared/encoded, with all owner-exclusion/decline/failure/input fields0.
All140shadow failed-view/source-failure observations and70allocation-failure
observations are0. No decode failure or missing preference callback lookup is
found; constructing parent Preferences first avoids the prior helper-context
warnings. Runtime region features match the expected Home independently of the
startup URL; no coordinates, camera or avatar population are recorded.

Known delivery warnings remain:28material callbacks across10assets privately
join403,53HTTPtimeouts and3texture403 completions. A single whole-texture response
completion warning is now separately registered by root as PPD780; it is not the
cache-index mismatch PPD340 or a joined403 asset. The guard/recovery branch is
byte-identical in original1eb, mainbf9890 and6eda; no new native regression or
cause is established. Quit-time inventory/HTTP summary notices add no new archive
or renderer failure. No performance or owner acceptance claim follows.

## Warm owner run reproduces PPD779

On 2026-12-04 the owner starts the same 69807/source
`6eda24660bad4001c42da1c02cef1cdf253e09fe` through the usual consistent launcher
and drives the viewer. This child performs read-only log/source/file review;
no viewer, UI, debugger, settings, cache or process-control action is taken.

The two durable 69807 archive files are present at startup with the exact cold
control hashes and 13:19:53 timestamps. They are warm-compatible inputs; actual
archive load/hit statistics are not exposed in this log. All 155 live control
samples remain in mode 4 (75% MetalFX Spatial), ShadowDetail 2 and MainLighting 1.
**Reconstruction-mode switching is therefore not required for this recurrence.**
The earlier nine-mode hypothesis was only an intake hypothesis, not a cause.

Normal owner Quit reproduces the cache-save warning at 13:43:45 UTC: the same
machO packing error expects a fragment stage, now at internal pipeline 353 rather
than 345. No internal index is mapped to an application descriptor. Goodbye follows
at 13:43:46. Final log: 3,048,496 bytes / 9,853 lines, SHA256
`224d99402b418d91fb498b83cf87e629ed6157472950f754d7d09eb816183210`;
8,240 INFO / 422 WARNING / zero ERROR-FATAL. The warning remains a real failure
despite its severity. The watcher ends `process_identity_unavailable` at 13:43:47;
its retained raw bytes and SHA exactly match the entire final viewer log. Root
independently confirms viewer/watcher kernel absence. No byte gap is observed;
the watcher reason is not relabeled `process_absent`.

At 13:45:51, both exact compiler/archiver error targets are already gone. The
archiver subdirectory is absent and the named compiler parent is empty. Durable
render/compute archives still have the prior cold-run bytes, hashes and timestamps.
They are copied again into task-private warm-run evidence, with original/copy
hashes verified and originals unchanged. No unrelated compiler directory, owner
cache restoration or new application run is used. Failed pending descriptors
still require evidence from the failure branch before recovery/exit discards them.

### Closed-log findings and limits

| Family | Actual observation and disposition |
| --- | --- |
| Main lighting | 94 census samples end at 11,160 requested/prepared/encoded; owner exclusion, structural decline, prefix failure, serial failure and missing-input fields are zero. CPU acceptance is not GPU completion or FPS proof. |
| Shadow/source | 188 failed-view and source-failure observations are zero; 94 allocation-failure observations are zero. |
| PPD125 mirror transition | One paired face-5 terrain transaction rejection at 13:39:12 maps to the exact terrain fail-lambda at pipeline.cpp 16726, not an observed individual preflight predicate. Actual six-face publication at 13:36:28 precedes that rejection. Later successes are hidden by the one-time success logger, so subsequent recovery and persistent failure are both unproved from this log. |
| PPD311 / issue41 | 16 bounded coefficient diagnostics and 12 throttled fallback rows. All world XYZ/W fields are finite; five inverse XYZ and seven inverse W observations are nonfinite, with overlap; five have finite reported inverse/world fields but nonfinite XYZ products. Preserve the existing finite GPU-input fallback. These are diagnostic events, not unique avatar counts or exact new operand-bit attribution. |
| PPD294 | Seven old-region map cleanup warnings; the existing source marks remaining objects dead after logging. No leak or new Metal regression follows from counts. |
| PPD774 | 60 material callbacks across 15 assets privately join HTTP403; 43 ordinary texture403 completions and 38 HTTP timeouts. Layers overlap; no recovery claim. |
| PPD780 | 17 whole-response completeness warnings; retain the separately registered source context and unproved cause. |
| Other legacy/content/UI rows | Forty invalid animation-joint warnings use the existing tolerant downloaded-content path; two callbacks find no remaining motion, and one animation asset load fails. A pre-capability GetObjectCost lookup, deprecated teleport-message notices, avatar-complexity notification, finer-than-desired texture publication, already-absent notification removal and dead HUD effects use unchanged guards/reporting. A shutdown control avatar has no root volume and returns. These observations do not establish new native defects or justify changing unrelated features. |

No missing preference callback lookup or texture decoder failure is found. The
skinning, animation, control-avatar, HUD, notification, texture-list and region
source files are byte-identical to main `bf9890`; the new records are not attributed
to issue47. No additional unregistered critical renderer family is identified.

### One SDK control with actual production descriptors

Root authorizes one bounded SDK-only control after owner exit. Apple `metal-source`
extracts 271 render configurations from a copy of the actual durable 69807 archive.
The SDK program loads another disposable copy, reconstructs all explicitly stored
descriptor fields and resolves the functions from the same hash-pinned bundled
`26c5f7732e...` metallib. Numeric/script enum values are mapped explicitly; unknown
values or unresolved capabilities fail rather than choosing a default. Functions
with unavailable specialization values would be skipped and reported. All 271
resolved functions have zero public constant declarations here, so no function
is skipped and no specialization value is invented.

The program creates and re-adds all **271 actual stored production descriptors**,
including one nil-fragment descriptor, to the loaded archive and saves successfully:
exit 0 in 1.211 seconds with Metal API validation on and shader validation off.
The task-private evidence input remains unchanged; only the disposable SDK input
may be consumed by Metal serialization. Compile warnings are the SDK's macOS27
deprecation of the Mac2 capability token already present in the extracted script;
that token is not substituted with a different condition. No viewer or product
build is run. Exact source/tool/library/configuration/input/output hashes and argv
are retained in `69807-warm-owner-133612Z/production-readd.json` and its log.

This negative control does **not** contain the failed run's new pending descriptor
set or creation order. It therefore neither reproduces nor repairs the warm
failure. The next specific capture is the existing private failure-only proposal:
retain actual pending descriptors and detailed NSError before restore/exit, then
replay that exact incremental set. Keep probe f819 separate, uncompiled and out
of shipping source until needed and qualified. No archive-policy, shader,
architecture or validation change is selected. PPD779 is now reproduced in ordinary
Spatial75 owner travel and remains open.


## Active resolution after owner direction

Owner explicitly requests resolving51. Root branch codex/issue-51-resolution starts
atdfe8450ffa in the same exclusively owned checkout/build tree; the47branch and
immutable69807 delivery remain preserved. Temporary diagnostics collect a durable
archive copy before native serialization, actual pending descriptors and NSError
at failure, then replay retained specialized function objects against fresh private
copies. Paired add-only and production miss-probe/factory/add controls distinguish
an untested sequence difference. Only an actually failing serialize flow is
prefix-minimized; a boundary is not called a single faulty PSO or internal353.
The original factory bool-specialization values are attached only under the same
private diagnostic guard, because specialized function reflection may be empty.

This mechanism is native-only; original1eb cache shutdown semantics have no Metal
binary archive counterpart. Accepted native mainbf9890/cache ownership is the
reference: ordinary rendering and valid nil-fragment/depth pipelines must remain,
and owner durable archives cannot be reset as a workaround. Existing source mutex,
strong descriptor/function retention and explicit render/compute routing are
confirmed by independent audit; no causal application defect is yet established.
A separate primary-project report matches the stage error but its partition is
containment, not proof of our cause. No workaround is selected from that report.

Diagnostic build explicitly pins numeric revision69807 to preserve the failed
warm-cache compatibility namespace. Actual Git source, code hash, executable hash
and diagnostic status remain independent and explicit; it is not the unchanged
owner candidate. Temporary probes must be removed before a shipping repair.


## Exact failed incremental entry captured

Diagnostic source8b08bf0f3e4408f396c98d9c9802ff68b2858347, executableSHA
047397744e7ae94a18e9f9d1133600415dcf3b3d68cc1cb1a59d26c2799bda18,
uses explicitly pinned numeric69807 and unchanged26c5builtin library. Canonical
doctor0/.469s, configure0/5.245s, build0/36.893s; cache/function-constant CTests
2/2pass0/.934s with API validation on/shader validation off. App gate346ARM64,
deep/strict signature and decoder provenance pass. This is diagnostic source,
not the unchanged owner candidate. Final review corrections preserve precise ARC
state lifetime through add and require durable metadata before replay; no fix yet.

Home143544 exits normally14:39:15UTC; watcher process_absent14:39:16.792985.
Raw copy equals1,150,856B/3920lines, SHA
cb17237006ac771933ee909d44c1224e1250be0ff66d2fbf9d9bfa13ba0cabf9;
3279INFO/112WARN/0ERROR-FATAL. There are no before-save snapshots, so it did not
exercise a dirty-cache serialization and is not a successful serialization test.

Club143955/PID40600 uses the same normal-profile Python launch route and native
fullscreen3456x2168/GameModeOn;75%Spatial/shadows2/MainLighting1 remain active.
Midday is reapplied through the actual menu callback; no exact environment-reader
attestation is claimed. Normal Quit captures the failure, then normal Goodbye and
kernel exit. Complete watcher raw equals662,751B/2624lines, SHA
7a5a9fd7d69b616669be6b5a0b1c294a4dfd42146519cd3a5de35ae25193f7dd.
Both explicit shutdown and destructor retries preserve separate reports. Each
has exactly ONE pending render descriptor:

- Label: Alchemy world avatar-alpha shadow pipeline (prepared probes).
- Vertex: almetal_world_avatar_alpha_skinned_vertex.
- Fragment: almetal_world_pre_water_simple_shadow_candidates_fragment.
- Fragment factory specialization is performed with an empty bool-value set;
  the public specialized function dictionary alone would not reveal this.
- RGBA16Float, RGB writes, source-alpha/one-minus-source-alpha blend;
  Depth32Float_Stencil8 for depth/stencil; sample1, rasterization enabled,
  indirect commands false. Actual native descriptor text is retained privately.

For BOTH reports, loaded-copy add-only and production miss-probe/factory/add
replay reproduce MTLBinaryArchiveDomain/code3/expecting-fragment/internal353.
The exact same retained descriptor/functions against a fresh archive serialize
successfully, producing175968B archiveSHA
f120f8c018d5ac661a63e1b16e769cf5343ae8c16850186071c814f6bbb75fe2.
The before-save durable copy remainsbdd873c4...render/11,361,056B; all input/output
hashes and full NSError are private. This proves an interaction with the loaded
archive for this actual single incremental entry; it does not identify a corrupt
shader or a nil-fragment cause. No bisection is needed for a one-entry pending set.

Child archive779 now owns the serialized GPU slot for a portable exact SDK
reproduction and existing-content interaction controls. Root retains cache/source
ownership; no viewer, profiler or competing GPU test runs during this analysis.
No speculative partition or cache reset is selected. Temporary diagnostics remain
local and must be removed before delivery of an actual repair.

Sanitized exact-entry reproduction is published to issue51 at14:43:59UTC. Actual
runtime logs of both diagnostic runs identify sole OpenHTJ2K0.27.0 pixel decoding;
the OpenJPEG runtime string is parsing/encoding support, not a decoder fallback.
The focused native suite is2CTest entries (cache and function constants), with
its correct ordinary archive profile and explicit existing conditional skips.
Source review proposes testing explicit false values for the failed shader's
optional bools0/3/4: its only MSL uses map undefined tofalse, retaining runtime
shadow-quality/flags and32texture behavior. This is a semantic-equivalent
hypothesis until the actual loaded+1 SDK control proves or rejects its effect;
it does not justify globally filling arbitrary shader constants or weakening
checks. Childarchive779 tests this before an archive architecture change.


## Selected application-side recovery

The exact SDK controls reject the false0/3/4 recipe change: original-loaded+one
still fails353. Rebuilt271(with legal nil-fragment) and270(without) both accept
the entry, but the extracted descriptors do not reconstruct all original binary packing content/history. Separate
metal-source extraction of the valid175968B one-entry specialized archive yields
zero script files. No invalid shader/nil-fragment class or equivalent full
original-population reconstruction is established. Child docs163158e9df retains
all commands/hashes and controls; raw files remain private.

The confirmed application recovery problem is that restoring the same durable
archive plus delta repeats the identical failure. The selected repair keeps the
ordinary cache route, journals all eligible successful factory descriptors,
including loaded hits and prior successful flushes, and retries an actual native
compilationFailure once in a separate fresh working-set archive. It assigns that
archive only after native serialize, regular/bounded file validation and atomic
rename succeed. On double failure original durable bytes/error and native PSOs
remain usable; normal dirty retry is retained. Read-only and instrumented PSOs
are excluded from the journal. Copies clear binaryArchives and retain exact
specialized functions; invalidation/configure/purge release them. A65536per-kind
entry cap safely disables optional caching on exhaustion rather than retaining
retired reload objects indefinitely or pretending partial coverage is complete.

Successful recovery may discard unvisited historical entries; those can recompile
on a future visit. It retains all eligible pipelines observed in the process,
without changing rendering, shader constants, quality, environments or archive
compatibility. Successful recovery increments rebuild_recoveries and logs INFO
at normal shutdown, so it is observable rather than hidden. Native packer cause
remains unproved; this is a measured-condition recovery fix, not an Apple repair.

All temporary metadata/associated-object/replay/environment probes are removed
from product source before qualification. The immutable8b08 diagnostic candidate
and Git history retain the evidence. Root peer review and test peer review pass;
new native fault-injection cases test the public serialization error boundary,
real fresh save, reload hits+GPU pixels/compute output, old library lifetime,
prior successful flush, double failure and filesystem-write distinction. They do
not emulate Metal consuming pending data; actual originalarchive runtime red/green
remains required. Canonical combined build and native/live retests are next.


## Clean repair qualification and real cache recovery

Frozen sourceeb70c2866a56480b9e18cbab334d3954e068c921 includes tests9d576628c2,
cache repair047e8f027b and the INFO-expression correctioneb70. Initial047e build
fails4.885s on the new test Catch ternary; failed JSON/log preserved. Final doctor
0/.432s, configure0/5.198s, canonical build0/36.215s. App346ARM64 passes27.336s,
deep/strict signature and sole runtime OpenHTJ2K0.27.0 identity confirmed. Strict
3656files/925informational/0blocking/0scan errors passes. No tool source changed.

Affected native CTests3/3pass0/14.266s, API1/shader0: actual prepared-transparent
world1829148assertions/13cases; cache13419assertions/8passedcases with2explicit
instrumented/selective skips; bool specialization431/1. Separate correct API/GPU
profiles pass882/1instrumented and98/1selective. New recovery cases are7214 of
those cache assertions, not an additional summed population. A private executable
links originaldfe cache object against the exact final test objects:14failures/
7214assertions/2cases, exit42; repaired executable7214pass/2cases, exit0/.84s.
Link-map proves the original object is selected; canonical binary hash is unchanged.
Tests force the public native error boundary without a product hook, then use real
save/reload/GPU pixels; actual pending-consumption behavior remains separately
covered by the real captured driver failure and below live validation.

Retained clean app/normal-profile Python launcher:
`/Users/dekstroza/Alchemy-candidates/issue-51-recovery-eb70c2866a-20261204/`.
Version26.4.0.69807 is explicitly pinned only to reuse the actual failing warm
namespace. ExecutableSHA50da08e0bd1b6c1d30624eaf53968d7e4f431e03ab8ccafbf1bb41c092699636;
UUID24498BED-547B-393F-A5C9-0B58094E44A7; unchanged builtin26c5f7732e... .
There are no private probe or functional rendering environment overrides. The
usual remembered-profile/autologin/HUD/byte0watch route is preserved. Matching
dSYM exits0/151.522s, same UUID, exeSHA unchanged; DWARF1757758696B/SHA
0e13f487aa66c9ef68d25e04de221327676823cb325c53aaffff8a0ad19a7a32.

### First actual repaired shutdown

Run150417/PID53096 starts against independently verified unchanged original
bdd873render/159aedcompute cache files. Fullscreen3456x2168/GameModeOn, mode4,
shadows2/MainLighting1, actual OpenHT decoder; Midday menu callback applied.
Normal Quit logs exactly one INFO recovery at15:05:56, then Goodbye; no save or
unavailable-cache/machO warning. Kernel absent and watcher process_absent at
15:05:58.611617; raw copy equals634608B/2561lines,2193INFO/114WARN/0ERROR-FATAL,
SHA271f43cbce5faa613b1ef7269c04095f92b07854af9be8c4ed7071c66ce19629.
The real original loaded-extension failure is now repaired by fresh working-set
save: render10889920B/SHA1fe393c95b8908d29918a23b83a9d28e4f75a02b208fe8ab437144aee6ed31b9;
compute298112B/SHA159aed23b6b07c50c746dc1de0fd660fbae937ca743d4b16075d3ef9d0c8cfd9 unchanged.
The original failed archive remains preserved privately. No cache reset or
manual installation of diagnostic output occurs.

A separate new SDK process loads a private copy of that saved file, resolves the
exact captured VS/FS with empty specialization and creates the PSO using
FailOnBinaryArchiveMiss: HIT/exit0/.081s. No addition or serialization is called,
so the system cache cannot mask an app-archive miss. Evidence copy hash unchanged.
This verifies actual culprit persistence beyond file existence.

### Warm restart and separate regional finding

Run150807/PID53408 keeps the same clean app/profile/75%Spatial/fullscreen. Strict
UUID/layout reader and24host/no-process/wrongUUID controls pass; six dependencies
match6eda. Actual Shared selection resolves ENV_PARCEL with local cleared/current
matching selected source; explicit detach and resumedPID confirmed. The regional
scene is visually inspected, then fixed Midday is independently restored/verified
and reader detached again. These are selection/basic rendering observations,
not full regional correctness, mirror success or FPS evidence.

Normal Quit has0cache-save warnings/0fresh recoveries; the saved render/compute
files remain byte-identical to the first repaired shutdown. Complete byte0raw
matches4926810B/22435lines/SHA020399604e1f02372a687967cde21c7ab961b4df1d359e9b5149792e65b786a2;
3166INFO/18957WARN/0ERROR-FATAL, watcherprocess_absent and kernel absence confirmed.
The large warning count is NOT ignored: PPD781 now separately records18230
impostor-alpha invalid-shadow warnings,587base-light nonfinite-shadow failures and
16deferred impostor publications. They begin15:10:44, just after the read-only
regional inspection detached15:10:42.872, and stop15:11:27 near the Midday restore
callback; first completed restore sample15:11:28.435/fixed proof15:11:33.273.
Specific invalid field, producer and debugger-pause/Shared interaction are unknown.
Emitting/rejecting renderer and MSL sources are unchanged from prior69807/dfe;
this does not prove a cause or exclude timing interactions. No automatic shadow
repair is added to51. The existing HUD similar-pass advisory also remains separate.

Final cache repair is ready for owner review, not accepted/pushed/merged. Preserve
old failure and all rejected controls, numeric-pin provenance and clean candidate.
Unvisited historical cache entries may recompile after recovery. No shader,
quality, pass-topology, general performance or Apple-internal repair claim follows.


Sanitized final repair/controls/limits and separate PPD781 finding are published
to issue51 at15:19:28UTC. Final independent source/evidence review passes; wording
is corrected so smaller rebuilt files alone do not identify their omitted content.
The independently observed one-entry specialized export has zero scripts; this is
separate evidence of extraction limits, not a reconstruction of original history.
The owner-review handoff uses the retained launch.py, not a direct-app substitute.
No code push, merge, acceptance or further viewer work occurs during handoff.

## Main integration qualification

Source `96246187432df282b5b1e019ae7df3a1ad67a63a` on current main baseline
bf9890 passes canonical doctor0/0.604s, configure0/5.584s and Release
build0/231.752s using six workers and the qualified public/OpenHT dependencies.
No diagnostic numeric-version pin is used: natural version26.4.0.69795.
Affected native cache/transparency/function-constant CTests pass3/3 in7.179s
with Metal API validation1/shader validation0; the cache suite retains its two
explicit profile-conditional skips, already separately qualified on eb70.
verify_app exits0/29.809s with346ARM64 Mach-O files; codesign deep/strict exits0.
Strict graphics source audit exits0/22.316s. Executable SHA256
8848ee53a80573741e8aacdea2aa618bad9940d8c5b39e7d37b4d855e294efa6,
UUID11B9024C-6352-3628-BC66-CC2FD8BFF187. This is compile/component/integration
evidence; actual failing-cache repair and owner acceptance remain those of the
byte-identical four-file eb70 implementation recorded above. No new scene/FPS
claim is made for this rebuild.

Independent four-file review confirms exact eb70 identity, bounded strong-function
retention, cache-hit/prior-flush journaling, atomic persistence and failure retry,
with no temporary probe or issue47 retirement leakage. Prospective source diff
contains only the four accepted files plus retained/sanitized evidence documents.
Initial documentation integration caught recovery-file line limits and then a
missing required Next actions/invariant paragraph; corrected before publication.
Final harness and whitespace checks pass. No tool implementation changed.

Private command/log/hash receipts: artifacts/metal/issue-51-main-integration-20261204/.
