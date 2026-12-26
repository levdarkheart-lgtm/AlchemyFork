# Issue 46, Task 3 — Runtime shader compilation and cache behavior

**Current — 2026-12-03:** PPD760 is ready for owner review. The narrow local
69825 candidate removes the proven automatic mirror-startup archive purge.
Native/app checks and exact same-build warm retention pass; actual mirror
publication is ready in both normal Home starts. Owner visible-mirror review,
broader environments and source publication remain pending. No live FPS or compilation-time saving is established. A separate private
shutdown probe also verifies2,135counted warm archive probes hit with0misses;
this is bounded helper reuse, not a universal shader-cache rate.

[Complete focused findings](../../research/issue-46-startup-shader-cache-20261203.md).
Historical stop and later restart are retained below.

## Scope and checkpoints

Inspect actual effective pipeline-cache configuration, hit/miss/invalidation,
pipeline creation and blocking behavior during loading and movement. Reuse the
existing native cache. The old 11 compilations / 47.47 ms and five short fresh clips
with zero compiler rows do not establish session-wide cost or per-frame stutters.

- [x] Explain startup cache clearing and verify effective cache configuration: actual760mirror caller and both live controls qualified.
- [ ] Correlate compilation/pipeline creation with actual presentation stalls.
- [x] Identify the bounded760automatic-purge remedy from source/runtime evidence; native and same-build warm retention pass without a blocking-time claim.
- [ ] Validate loading/motion/steady-state behavior across all three workloads.

The historical full-scene run did not include `RenderShaderCacheEnabled` among
its43live assertions, so it did not establish the active cache was disabled.
The later760control and both candidate starts explicitly observe it enabled. Memory allocation snapshots
are context for transition/lifetime work, not proof of a leak or a cache-budget defect.
Keep GPU shader execution/specialization work separate from compilation scheduling.

Candidate69800 startup HUD observation recovers the owner's missing suggestion:
144shaders/2218.62ms, with advice to adopt `MTL4Compiler` for finer compilation
control. The HUD's aggregation extent is unqualified; do not treat this as total
session cost or blocking wall time. This is a new channel/app identity and startup,
so inspect cache scope/invalidation before attributing recurring scene stutters or
choosing a compiler API migration. No cache/compiler change is selected.

## Publication and acceptance

Record findings, failed candidates, next action and acceptance here and in issue 46;
push sanitized findings as work proceeds. No cache or pipeline change is active.
Do not rewrite caching or reduce quality without measured evidence. Any candidate
must pass Home/Club/underwater, including loading, motion and stop settling.


## Focused overnight restart — PPD760

The owner subsequently returned, restarted the investigation and authorized
continued overnight work. Resume the specific cache-removal gap only. Normal
69823 and69824 logs explicitly show shader-cache clearing at01:21:48Z and
01:27:13Z. Their private backups retain6/8archive files missing after exit;
restore only missing files without overwriting current files.

Source distinguishes two mechanisms: expected version/library/device/validation
compatibility pruning in ALMetalPipelineCache::configure, and whole-directory
purge in LLShaderMgr::clearShaderCache. The inherited default-true
AlchemyRenderMirrorShaderReload path invokes the latter on its first eligible
post-PRECACHE mirror update, then requests program rebuilding. Native mirrors
now have separate resource reconciliation/readiness/publication, but whether
all or part of this legacy workaround remains necessary must be traced rather
than assumed. The precise running caller has not yet been stack-captured.

PPD760 is registered before repair. Original/native history and dependency
review are in progress. No source change, cache/compiler improvement or FPS
claim is selected. Preserve explicit user purge behavior and mirror correctness;
use focused native and startup/cache proof for any justified candidate.


Apple's [binary archive workflow](https://developer.apple.com/documentation/metal/creating-binary-archives-from-device-built-pipeline-state-objects)
describes serialization and descriptor attachment for reuse. Its
[failOnBinaryArchiveMiss option](https://developer.apple.com/documentation/metal/mtlpipelineoption/failonbinaryarchivemiss)
returns an error instead of compiling a missing function, allowing actual hits
to be verified. Existing native pipeline-cache tests already exercise archive
hits and persistence. Use those capabilities before proposing a compiler API
migration; retained files alone do not prove reuse or a startup-time saving.


Independent audits accept the narrow proposed local patch `8f70cf5a96`: remove
only the automatic purge, preserving reset, deferred Programs rebuild, latch and
the existing default-true setting. Descriptions are corrected; explicit user
purges and native cache APIs are unchanged. Whole-workaround removal is not
justified: original `ae7658de24`, deferred rebuild `841f722be8`, default-on gate
`e564ebf8e9` and native readiness/publication commits retain an unresolved mirror
startup dependency. No candidate build/runtime claim yet.

The6/8missing older files can also result from expected application-build-version
pruning. A constant metallib alone is insufficient to infer their compatibility
or wasted compilation. The separately logged whole-directory purge is definite;
its initiating caller needs the focused stack check. Qualify cache reuse using
same-build starts and actual native archive-hit tests, not cross-build filenames.


### Exact startup caller now observed

Qualified control736eb169 has the same viewer source tree as selected755. Its
canonical app build passes in632.902s, with strict signature/346ARM64 checks.
Version69824 is also used by the distinct diagnostic branch, so pin exact exe
b2b1e357…4350fd and full UUID5489082F-D59E-35AF-BBD0-D6A6828FCCE0. Private app identities retain the exact hash.

Normal HomePID60506 reaches OpenHTJ2K0.27.0/STATE_STARTED, nativefullscreen and
actual75%Spatial2592×1626→3456×2168. Live controls show both cache and mirror
workaround enabled. LLDBbreakpoint at clearShaderCache catches actual caller
LLHeroProbeManager::update98→display→doFrame; explicitdetach/resume isverified.
Private static reader separately verifies actualfixedMiddayidentity. Files before
launch10, afterstartup0, afterQuit2; no timing/FPS/cached-hit inference. Normal
Goodbye01:51:55Z/kernelabsence/0ERROR-FATAL beforeofflinework, then restoreonly8
missingbacked-uparchives withoutoverwritingcurrentfiles.

Only after that control exits, root integrates8f70 asae0276a964. Two-file diff
removesonlyautomaticpurge andupdatesdescriptions, keepingreset/programdirty/latch,
manualpurge, archivecompatibility andnativeownership unchanged. Canonical app plus
cache/render/newview testtargets arebuilding. Candidate runtime/mirror/cache-hit
qualification hasnotrunyet. Rawbreakpoint/receipts/cachesnapshots remainprivate
underartifacts/metal/issue-46-mirror-cache-20261203.


## Earlier stop record

**Historical owner stop — 2026-12-02:** paused at that time. Temporary source changes reverted; source checkout is clean at latest main e05edc92. Do not resume until the owner returns and restarts. Raw evidence and prior history are preserved. No new Club trial was launched.

Historical status: **queued**. Parent: [issue 46](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/46).
This task is independently updateable; Task 2 is the current investigation priority.

## Qualified local candidate69825

Canonicalbuild0/124.102s,346ARM64/0invalid/strictsignaturepass. Sixnativegroups
330680assertions/84casespass: cache5905/6(APIonly),instrumented882/1,shaders+hero
319369/10,publication/readiness632/11,capturereadiness116/5,renderinputs3776/51.
Actualnativecachehitreceipt render1/compute1/misses0 isseparatefromlivefileproof.

Twoexactae0276candidateHome normalprofile/fullscreen/activeMidday/75%Spatialstarts
advanceandQuitwithoutERROR-FATAL. Firstnewversionstarts0files/Quitwrites2; exact
warmstart2archivesremainidenticalthroughSTATE_STARTED/mirrorpublication. Both
qualifiedstaticreadsshowresetfalse/startup+resourcesinitialized/radiancecomplete
ready/heroCount1/ownerpresent/epoch2=published2; no pixelparityproof. Explicitdetach
andkernelresumeverified, normalGoodbyes02:01:09Z/02:04:24Z; noactiveviewerafter.
Restoreonly10missingolderfilesafterwarmcheck/nooverwrite; allapps/rawretained.

Readyforowner760doesnotclosebroaderTask3compile/stallquestions. Proposedcodeand
rawcapturesremainlocal; pushsanitizedfindingsonly. No furthermeasurementassigned
tothisboundedcache-retentioncandidateuntilownerreviewornewrelevant evidence.


## Qualified actual viewer archive-probe follow-up

Privatec459/69826addsone19line shutdown-onlystatsread/log, no renderingchanges.
Build40.822s/346ARM64/signaturepasses. NormalHomefullMidday/75%Spatial/OpenHTstarts
83240/83377 bothverifycache/workaround1 andregisteredmirrorready/epoch2, then
normalQuit/absence/0ERROR-FATAL. Cold statsrender1742+compute30hits/misses363/
archivesLoaded0; warmrender2090+compute45hits/misses0/archivesLoaded2. Both2135
countedprobes, generation1/errors0/bypasses0/preflushserializations0. Loggedkeys
joinexactsame2files retainedfromcoldQuitthroughwarmstartup+Quit. Nativefail-on-miss
successsupportsactualreuse; nouniquePSO/frame/compiler-event/MetalFX/system-cache
rate/timing/FPSclaim. Equalcountdoesnotproveidenticalprobe sets. Independentraw
reductionacceptsdata. Allrawlocal. Restoresourceae exactly; canonicalnodiagnostic
appbuild0/39.554s, markergone/69825reviewapp8dunchanged. Noactiveviewer. Seecomplete
[cachefindings](../../research/issue-46-startup-shader-cache-20261203.md#actual-viewer-archive-probes--separate-private-diagnostic).
