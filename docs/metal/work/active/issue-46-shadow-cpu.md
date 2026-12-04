# Issue46 — Spotlight-shadow CPU work

Owner explicitly continues after the report checkpoint. Root owns canonical docs,
resource/pipeline integration and all build/GPU/runtime work. Independent test
and direct-shadow source worktrees have exclusive files. Keep69804 and prior
review apps intact; no source push approval is implied. Findings continue to push.

## PPD752 — Cached native buffer ownership

Current462171 has immutable native device/buffer ownership, already trusted by
buffer transfers, but binding/draw methods repeat the native device property call.
Add an accessor and meaningful same-device-facade/foreign-registry/pixel checks.
Freeze a fixture-only baseline before switching actual production checks; record
CPU thread time and encoding wall time around real encoder binds/indexed draws.
Setup/readback/commit/wait stay distinct. Benchmark cached rebinds and alternating
handles, retain all fixed observations/control drift/adverse results. No getter-
only loop or FPS extrapolation. Source review confirms same-handle cache exists.

## PPD753 — Adjacent direct opaque constants

Independent source experiment at462171 reuses immediately previous equal80-byte
constants only within direct static opaque runs, retaining every draw and current
merge conditions. Exercise equal and unique transforms plus run/visibility and
indirect boundaries. Preserve exact output and memory/completion ownership. Do
not integrate before separate native correctness/cost qualification. An added
comparison can lose on unique inputs; retain that result.

Both experiments derive from retained source/correlated profile evidence, not
current69804critical-path proof. Normal current-source CPU attribution remains
unknown; no broad three-scene baseline is assigned. Proposed fixes stay local.

Source proof accepts PPD752 accessor80ef33a823 and four-site comparison patch.
Factory ownership is closed/immutable; no extra per-allocation native query is
introduced. A fixture-only baseline keeps the original query paths. Owner69804
run78604 has a clean22:46:22Goodbye/0ERROR-FATAL rows; no viewer process is present
when native qualification preparation begins. No quit/relaunch by this phase.


## First native checks

Source0809fbbb01 (supportaccessor80ef, fixture28532/0809; production checks/world
unchanged) passes752baseline9cases/9017assertions with API/shader validation.
753baseline exits42 after1.181s,591/592assertions pass: repeated/reverse scalar
reference is empty at far-clear0. Register754before correcting test clip/depth
inputs; preserve positive/exact oracles and original renderer. No753source applied
and no753cost conclusion. Continue752independently with identical frozen test code.


## PPD752 actual qualification — source53331459eb

Fixture-only control0809fbbb01 and candidate53331459eb both pass9native cases/
9017assertions with API/shader validation. The four comparison expressions are
the entire pipeline delta; resource/registry/range/state/queued-draw behavior stays
unchanged. Frozen A/B test binaries have identical fixture source and metallibb918.
A e64f67e1…bb0b804 and B f17b424b…21a5305 hashes/compiled-source receipts are retained.

Four fixed outer runs A1/B1/B2/A2 each pass614assertions and save32raw cost rows
(4warm+12measured/cell). Cost validation/capture/HUD are off; actual pipeline
shader-validation enum2 is Disabled, not Enabled1. Cells alternate order each block.
Both issue2048real indexed draws; joining is disabled. Getter/property equality,
exact pixels and readback are outside the timed loop; per-sample final pixels
prove vertex/fragment switching. All four raw precheck images match byte-for-byte.

| Calling-thread encoding CPU ms | A1 | B1 | B2 | A2 |
| --- | ---: | ---: | ---: | ---: |
| Cached same handles | .169313 | .108730 | .106687 | .155792 |
| Alternating two handles | .634646 | .504437 | .502146 | .580584 |

Control drift is−7.99%/−8.52%; retain it rather than claiming exact viewer savings.
Candidate medians remain below both controls. Mean-of-medians component reductions
are33.74%/17.17%; versus the fasterA2control, candidate mean medians are30.86%/13.31%
lower. This is measured calling-thread CPU for this specific actual encoder loop,
not all renderer CPU or FPS. Source-level property queries are removed; the draw
count stays2048, and no application calls-per-second reduction is measured.

Commit/wait measurements remain separate and unselected adverse data are kept.
For example cached-cell wait-wall mediansA1/B1/B2/A2 are.9553/.9599/.7018/.5216ms;
alternating1.1191/1.1222/.8166/.6015ms. CPU encoding improves while wait changes;
no whole-call/frame-pacing improvement is established. No extra repetitions are
assigned. Independent result review accepts the bounded selection; source-pinned app delivery follows below.

## PPD754 input repair

Source MSL's reverse path consumes native[0,w]clip depth; the initial new test
provided negative GL-space depth directly, which explains the empty baseline.
Test-only86ae→fbc converts the full caster and visibility-query z row to.5*w−.5*z
for reverse, leaves forward inputs unchanged, and requires positive scalar query
counts. Source review accepts valid clip ranges and keeps every prior image/query
oracle. Test-only102633→7c7 asserts actual enabled resource planning. Native rerun then passes906assertions on each arm before cost qualification. Original failure retained.


## PPD753 disposition — reject this candidate

Corrected baselinefbc46d9580 and candidate672cac6c37 each pass906assertions/1case
with API/shader validation. Source752 is included identically on both sides;
fixture, pipeline and metallib hashes match. Four fixed runs retain32rawrows each,
4warm+12measured/workload, with1024source/encoded/directdraws,1command/execution
and0indirect/coalescing. No source count reduction or quality trade is hidden.

| Actual renderSpotShadow prep+encode CPU ms | A1 | B1 | B2 | A2 |
| --- | ---: | ---: | ---: | ---: |
| Repeated transform | .123292 | .119042 | .119459 | .123667 |
| Unique transform | .123230 | .126792 | .126521 | .123562 |

Repeated payloads save4.22925µs/3.425%; unique payloads cost3.26025µs/2.642% more.
Control drift is.304%/.270%. Real duplicate frequency is unknown, so a beneficial
net scene mix is not established. Independent review agrees: reject the current
universally enabled change rather than tuning to the positive synthetic case.
No further measurement or revision of this candidate is assigned. Findings/raw
runs/author commits remain retained privately and in Git research history.

Cleanup4a4bbe7161 restores world.cpp exactly to qualified53331459 and removes the
exclusive753fixture, mode assertion and754correction from the selected candidate.
A production-file diff against533 is empty for pipeline/resource/world; the only
remaining indra difference is removal of the308line baseline-exclusive fixture.
Qualified752/APIowner+four-site change and its meaningful regressions remain.
Neither an abandoned shipping branch nor a new saved diagnostic preference is
left. PPD753remains a recorded source lead with rejected remedy, not owner-deferred
or verified. The native754failure/fix proofs remain historical after fixture removal.

## App qualification and next normal CPU scope

Canonical full build of selected4a4bbe7161 exits0 in171.418s, version26.4.0.69812,
executable5b5e9aea267dfacbef814d38af2d2bed99e909218fb929c950f95c7c0f409963.
Strict signature and346ARM64/0invalid app scan pass. Two existing high-level
UI/world/temporal native cases pass3376assertions with API/shader validation.
Preserve69804 and all prior review apps.
After app qualification use a separately retained source-pinned copy for a normal
Club session. A5second CPU-only TimeProfiler diagnostic answers the remaining
named gap: current active CPU source stacks without Metal capture wrappers.
Keep the owner's HUD choice; no HUD-off baseline, GPU frame capture or three-scene
rerun is assigned. Waiting/context-switch sampling is off; this cannot attribute
blocked wall time or establish FPS benefit. Record exact PID/UUID/coverage and
normal launch flags, then normally quit before offline export/analysis.


## Normal Club run and CPU recording

69812copied app is hash-pinned5b5e…409963 with UUIDEAB4F77B-2C5D-380B-8E9B-
543B0953AA36/metallibb918. Actual PID98323starts23:35:02Z with remembered normal
profile/OpenHTJ2K0.27.0, HUD/insights/encoder timing on, capture/validation and
family splitting off. Native fullscreen is observed via Exit Full Screen; CUA
scene screenshot works after cancelling the open Window menu. Club is visually
confirmed and its current region handle matches the owner-confirmed prior Club
log; no camera/position/avatar count is recorded. Current owner regional context
is requested after startup; mode75%Spatial/input2592×1626/output3456×2168 is live.
No matched image comparison or environment baseline is claimed.

Owner's23:37/23:39shots show19.19–20.40FPS/26.28–28.07msCPU encoding, directionally
better than earlier dynamic31msClub snapshots; not causal752FPS evidence. Root's
single observed preflight is19.11FPS/44.78msGPU/52.33msinterval/28.76msCPUencoding.
The viewer then records CPU only; no Metal frame capture or ThreadActivity.
Recorder exits0; TOC and time-profile exports each exit0. Receipt matches exact
PID/start/path/hash before/after. Requested5s is separate from66.324s recorder
startup/finalization. Actual positive coverage and stack reduction are checked
before accepting source attribution. The template's waiting/context/kernel/high-
frequency options are all false; this cannot attribute waits or frame costs.
Normally Quit via CUA, kernelabsence and23:46:57Goodbye verified before exports;
only two missing backed-up PSOarchives restored, no existing archive overwritten.
Private raw traces/receipts remain under artifacts/metal/issue-46-normal-club-cpu-
20261202. Findings push independently; selected source remains local for review.


## PPD755 — Next current-profile source candidate

The complete fresh trace has8075positive targetCPU observations/5614main/2461worker,
all Running at1msreportedweight, with.300739375–5.971740375s positive timestamps:
5.671001s span/max11.000708ms consecutive main gap. TOC records5.972457s total,
not the66.324s recorder lifecycle. Globalid/ref resolution identifies mainTID1939160
and matching UUID; applied waiting/context/kernel/high-frequency controls are off.
No capture-layer binary is present among sampled frames; libMTLHud is present.
Do not infer loaded-image absence or exact function durations from sampling.

Main inclusive observations include generateSunShadow3059, spotlight renderer977,
shadowcapture1013, stateSort1072, drawIndexed390, setVertexBuffer388 and resource-
plan useLocked356; these overlap. Scene publication and resource-map insertion
are real current CPU leads, not proof of removable work. Existing state/index
caches and first-insertion-only shared ownership are retained. An allocator
redesign is not selected without command-retirement/exception proof.

The narrow next candidate is99native-device leaf samples (1.76%mainobservations):
83normalfragmenttexture calls (renderSpotShadow40/GBuffer32/opaque11),16linearfragmentcalls
(GBuffer9/UI5/opaque2). Static exact-exe caller disassembly confirms both call PCs
return immediately after explicit objc_msgSend$device. Immutable texture backing
already retains the native creation device across create/IOSurface/alias/derived
views. Add an accessor and replace only those two sampled fragment checks; no
rawdrawable/pass/compute/vertex check or graphUse change. Native correctness and
cached-versus-switching CPU cost are required before selecting the new candidate.

Owner separately requests the existing main-lighting-render-pass experiment.
69812/source4a4b PID328 starts23:50:40Z normally, savedprofile/OpenHT/live75%Spatial,
fullscreenExitmenu observed, actual RenderMetalMainLightingRenderPass=true. This
was alreadytrue in the preceding69812launch and owner23:37/23:39screenshots, so
those are not an offcontrol. Leave the viewer running for owner use; do not alter
its settings or attach another profiler for this request. Proposed source stays
separate/local and is not the currently running69812binary.

Detailed [current CPU findings](../../research/issue-46-current-club-cpu-20261202.md) retain the valid trace, overlapping owners, observer/worker unknowns and next755scope.


Owner closes the requested main-lighting viewer. Actual PID328kernel absence and
23:54:36ZGoodbye verified; finalcensus3720requested/prepared/encoded with0declines/
failures proves selected-path activation, notGPUcompletion/FPS. Restore onlymissing
PSOarchives. Resume755native qualification after independent fixture is ready.
Supplemental texture-query ancestry is corrected to85ordinary/14cube; primary
99/83normal/16linear attribution is unchanged (the prior9cube count omitted5sun).


## PPD755 native and fixed component results

Accessorc7e3 and identicalfixtureceb1e3 establish controlA with original two
fragment ownership queries; candidatebbe28d5changes exactly those2comparisons.
Frozen A6666c9eb…788f87/B15034d8b…fe4392 binaries retain identical fixture010ab9,
resource6d7b18 and metallibb918. Actual baseline/candidate each pass318assertions
with API/shader validation; selected12existing integration cases pass12497more.
Independent fixture/source reviews find no material blocker. Physical foreign
GPU remains unexercised; same-native/different-registry rejection is actual.

Fixed A1/B1/B2/A2 each retain48rows/841assertions:3cells,4warm+12measured/cell,
2048actualbinds+draws,6permutation schedule, no assertions inside timed loop.
Linear views/setup/end/commit/wait/readback are excluded from encode interval;
CPU is CLOCK_THREAD_CPUTIME_ID. Exact final pixels pass every sample and all
precheck images are byte-identical. Cost validation/capture/HUD are off; actual
PSOshader-validation enum2is Disabled, while parity observesEnabled1.

| Actual bind+draw encoding CPU ms |A1|B1|B2|A2|
| --- | ---: | ---: | ---: | ---: |
| Cached normal |.0697085|.063896|.064313|.0637085|
| Alternating normal |.310667|.2641045|.2627295|.2804375|
| Alternating linear |.3390205|.284979|.284542|.308146|

Controls drift−8.61%/−9.73%/−9.11%; cached control has no attributable benefit.
Mean-of-run-medians switching CPU reductions are10.87%normal/12.00%linear;
versus fasterA2control,6.07%/7.59%lower. Every normal B observation is below every
normal A; linear observations overlap at the tails. Retain all rows and avoid an
exact viewerCPU/FPS claim. This tests the real native binding/draw loop, not a
getter-only loop and not current whole-engine shadow time.

Adverse commit CPU remains: cachedA1/B1/B2/A2=.004271/.005688/.003333/.003583ms;
normal.004084/.004896/.003855/.003625ms; linear.003980/.005875/.003729/.003584ms.
Wait-wall medians cached.714604/.599229/.574709/.577500ms, normal.575292/.519062/
.485313/.496188ms, linear.567104/.510333/.490626/.499188ms. Controls also change;
no isolated completion or GPU benefit follows. Independent outcome review and
canonical app qualification now continue, without adding repetitions.


Independent755outcome review accepts the narrowCPU-only candidate: all normal B
samples below controls; linear1/24candidate observations overlap lowcontroltail.
CachedBmean is.62%slower than fasterA2amidcontrolwarming, so no cached benefit is
claimed. CommitCPU/wall medians worsen13.5–28.5%; B1waitwall exceedsA2 too. No extra
runs are needed. Sourcebbe28d5 stays local; canonical full app is building. Owner
explicitly authorizes continued autonomous work overnight, findings still push.


## Selected755app69815

Canonical tools/metal/build.sh build exits0 in161.397s; verify_app exits0 in25.284s
(346ARM64/0invalid), strict deep signature exits0. Sourcebbe28d5e38a2ee64bd6f31573eb071cb121a9e9d,
version26.4.0.69815, executableb3232c4c6947ecf80461e7f6417ec261703ae1f3620916cd0360832c32bef46c,
UUID153BB278-5995-36B9-87E9-662D33AAD861, metallibb918 unchanged. Separate retained
Alchemy-candidates/issue-46-texture-owner-20261203 app/launcher/DELIVERY.json keeps
69812/69804and all older reviewapps untouched. Source remains unpushed.

Actual PID15137normal saved-profile Home login reachesSTATE_STARTED/OpenHTJ2K0.27.0;
mainlighting1,75%Spatial2592×1626→3456×2168 live. Native fullscreenExitmenu observed;
CUAscreenshots show Home/textures/UI and existingownerwornHUDs with no apparent
new visual failure. Similar-attachments warning is visible initially, so no
universal warning fix is claimed. One unpaired preflight22.73FPS/85.88msGPU/
43.99msinterval/42.18msfragment; later18.75/102.71/53.33/51.61. These are changing
observations, not matchedFPS regressions/gains or a CPU-subtraction budget.

The helper explicitly requests verified World.EnvSettings noon at startup and
again live; activeNoon/shared menu queries resolve null, so Midday identity is
not claimed verified and no matched environment comparison is accepted. Native
API/image/cost qualification remains valid independently. NormallyQuit viaCUA;
kernelabsence/00:15:35ZGoodbye and0ERROR-FATAL rows verified before offline work.
Only missing backed-up PSOarchives restored. Private runreceipts retain this
limitation; future performance comparison needs actual environment verification.

Owner's overnight autonomy does not authorize source publication. Findings push;
keep selected755local for owner review. All scientific proof limits and rejected
753history remain. The nextsourcechoice follows fresh stacks, not another broad
three-scene capture or automatic allocator rewrite.


## PPD756 — Next source-proved UI boundary

Read-only follow-up rejects invented missing caches. Actual resourceplan heap
frames occur57/356useLocked samples (50rawheap leaves), allocator-context60,
nodeconstruction73/rehash21 overlap. Of197genericemplaceleaves,94arechainloads,
88miss-pathbranchbeforeallocation. Only24of63constrain-hash leaves jointhismap;
PCs are comparisons, not directly division. Arena leaves lookupwork intact and
needs transfer/exception/memory proof. Simplepower2bucket initialization collides
badly for validstride256identities (maxchain64vsprime4 at256keys). Neither remedy
is selected. Vertexbuffer generationreuse/materialweakcache/avatarpalette tuple
guards alreadyexist; no cache removal, cross-frame palette reuse or blanketpool.

A smaller distinct boundary is independently source-proved: original1eb44 image
bind326/sampler105 andfont749 expect unchanged atlas reassertion to be a no-op;
currentauthoritativeLLRender1018–1020flushes anyway. Nativefontflush758–760calls
it, and nonemptyflush createsfreshnativevertexbuffers. This is separate756,
not a fix claim for inherited position-regeneration007. The32fontallocation
observations do not measure redundant frequency or expectedFPS.

Prepare only a scalar stamp of Signal identity/mutation/published revisions and
current native view, plus existing image/slot/sampler/readiness conditions. No
new leases, subscriptions or resource cache. Never dereference a saved oldimage
pointer; identity handles addressABA. Any uncertainty follows originalflushpath.
Pending vertices currently resolve the image backing atflush, so preserve that
baseline replacement behavior. Actual native UI fixture owns gGL; testpixels,
trueencodeddraws, resourcecounts and realbind+geometryCPU beforeselection. Root
owns integration/build/runtime/docs; isolated source and test ownership follow.


756ownership is exclusive: home_evidence_review edits onlyllrender.h/.cpp in
codex/issue-46-ui-bind-owner; profile_failure_readonly edits onlyexistingnativeUI
fixture in codex/issue-46-ui-bind-test; bothbasebbe28d5. Rootalone integrates,
builds/tests/launches andmaintainscanonicaldocs. ActualfontgenBuffers records
image-owned lists; guard mustremaineligiblewithinonependinglist, while existing
beginList/endListflushes preventcross-owner merges. No earlypinnedbacking added.
For linear sRGBview readiness that wouldrequirelazycreation, keeporiginalpath;
fontnon-sRGBatlases remaineligible. Fullsampler choosesnormal/linear explicitly.

Counterqualification is explicit: encodedDrawCallCount is unarmedwithouttiming,
so zero is not drawproof. Use a separate RenderInfocountednativecheck ifneeded;
normalcost leavescollectors/commandtimingoff andreadsactual cumulativebacking_
creations outsideclocks. Endcaptureincludesencoderend/state/cache/submission;
reportit aswholeendCPU/wall, thenframes.waitUntilIdle separately—notpurecommit
orGPUtime. Nativebenchmarkfixtures preservepositivepixels and alladversecells.


Source audit additionally finds forceBind=true in real avatarcomposite callers.
Originalunconditionalflush preserved thatboundary despite the authoritativebridge
ignoring thebool.756mustforwardforce throughALTextureSlot rawimage andLLTexture
helper todefaultfalse LLRenderargument, andgatefastpath !force_bind. Sourceagent
owns thirdfilealtextureslot.cpp exclusively inadditiontoh/cpp. Nativefixtureadds
baselinevalid forcedsameimage list case; no syntheticpositive canerase explicit
force, fallbackrevival/defaultsampler, unsupportedslot or rawbind behavior.


## PPD756 original-fixture control

Test-only8f435→0756653passes canonical llrender_tests build0/7.997s with original
LLRender/ALTextureSlot code. Root freezesA in a minimal nativeapp wrapper with
exactshippingb918offlineasset; actualbuiltinCacheIdentity printsb918 in every
fixture, so no silent compile-source library substitution. FrozenAexe b648b9a2…
4b338b/fixture95251c98. API/GPU validation logs on;5cases/2269assertions pass.
Originalsame-image list has128records/768vertices; countedRenderInfo includes
setupseed1→129draws/774elements,128registeredbackingcreations/128typedbuffers.
Switchedcase isidentical129draws/774elements/128records+backings; emptylistseedonly
1draw/6elements and0records/backings. This is actualcountedwork, not unarmedzero.

Sourcecandidate dbc5→0bbf414257 integrates3files only afterfrozenbaselineparity.
Scalarstamp/readiness/sample-view/fullsampler andexplicitforce contract reviewed;
no resource lease or fontposition change. Candidate llrender_tests and independent
fontUI target nowbuild beforenative/cost selection. Anyfailure isretained and
registered beforecorrection; no oldexecutable may supply newsource evidence.


## PPD757 capacity-oracle strengthening

Independent fixture review finds400identical fullscreen opaque quads cannot prove
intermediatecapacity geometry survives: lateroverdraw hidesdrop. ExistingCountedFrame
mustadd known nativeinput_elements==2400 while retainingpositivepixels. Testauthor
commits5a4cae before a separate757entry; rootrecords this ordering honestly before
integration/retest, not claiming retroactivepre-editregistration. No nativefailure
has occurred. OriginalfrozenA/2269result stays retained, superseded onlyforcapacity
coverage. Candidatebuild0bbf/oldfixturemaycomplete butwillnotqualifythe tightened
fixture. Freeze fresh original-codeA and guardedB with identical strengthened
fixture; CPUcost staysRenderInfooff. No newrendererchange or broad rerun.


## PPD758 actual activation gap — no CPU runs yet

StrengthenedA-v2/source2099 passes2272assertions/5cases (2b373d2a…6d7978c), with
fixture6bdaf4 andb918asset. Guardreapplied04b3cfbb; B-v2exe779494d3…29fd38also
passes2272, existingselectedintegration35cases/141331assertions andfontcache11cases/
91assertions pass. However Bsame-image countedworkremains129draws/128records/
128backings, exactlyA: no optimization activation. AllnewRGBA4componentimages
resolveGL_SRGB8_ALPHA8 viaLLImageGL3135; samplerPointClamp skipsSRGBdecode, which
conservative756guard deliberatelydoesnotoptimize. This proves testcoveragegap,
not rendererfailure. No componentcostsrun and no756benefit/selection claimed.

Register758beforecorrectingfixtures. Use actualfont-styleeligiblecomponentinput
with explicitformat/publication/readiness checks forrepeat/list/force/capacity;
retainordinarysRGBpixels. Add noneligible-sRGBcostcontrol ratherthan weakenguard:
4cells,4warm+12measured/cell with balanced4Williamsorders/64fixedrows. Oldfrozen
assets/results stay retained butsupersededforfastpathcoverage. Source756stays
unchanged untilrelevantnative/cost evidence; source755appremainsreviewcandidate.


## PPD756 actual qualified branch and fixed cost

CorrectedfrozenA-v3sourcefcc8e7exe877adf…848fb6 andB-v3bb9cefexe2de817…41fbf0
haveidenticalfixture146a7e andofflineb918asset. Actualmetadata RG8/RRRG fontinputs
Signalidentity/mutation/published/nontrivialalpha validateeligibility; SRGB4component
control remainsintentionallyineligible. NativeA3636/B3128assertions/5cases pass;
assertcountdifference comesfromfewerper-recordownerchecks, notweakerpixeloracles.
Eligible same-image128records/backings/typedbuffers→1; counted129draws→2including
setupseed,774inputsunchanged. Changed/SRGB stay128records/129draws; empty0records/
1seed. All768fontlistvertices and2400automaticcapacity inputs survive; force/list/
publication/failure exactpixels pass. Prior141331/35integration+91/11fontresults
usebyte-identical productionguardfiles; correctedfixturedoesnotalterthosepaths.

FixedA1/B1/B2/A2 each retain64benchmarkrows,4warm+12measured/cell/128binds; four
Williamsordersbalancemeasuredposition3each. CostRenderInfo/commandtiming/validation/
capture/HUDoff; separatecountedproofusesRenderInfo. Initialcorrectnessconditioning
precedesbenchmarkrows anddoesnotcontributeestimates. Exactpositivepixelreadback
passes everyrow. No additional component repetitions assigned.

| Actual UIbind/queue/listflush CPU ms |A1|B1|B2|A2|
| --- | ---: | ---: | ---: | ---: |
| Same eligible font |1.254708|.031104|.029396|1.147458|
| Changed font image |1.225459|.967417|1.010229|1.121229|
| Empty eligible queue |.001542|.002333|.002334|.001625|
| Same ineligible SRGB |1.219208|.976917|1.010042|1.073855|

Same-case mean-of-run-medians1.201083→.030250ms (97.48%lower),−8.55%controldrift;
allcandidateobservationsbelowallcontrols. Actualstructuralcount reduction supports
thatconditionalmechanism. Emptycasegrows.000750ms per128binds (~47%relative);
retain thisrealoverhead. Changed/SRGB timingsdecreasewhilecountsunchanged; no
causal reductionisclaimedforthosecontrols. Theircontroldrifts−8.51%/−11.92% matter.

End/submit iswholeendcapture(includingstate/cache/native-submit), notbarecommit;
waitandlistreleaseareseparate. SameendCPUmedians.007312/.006604/.007688/.007021ms;
SRGB.008105/.009229/.007917/.006625ms isadverse(+16.4%meanCPU/+16.6%wall).
Samewaitwall.312396/.274458/.266625/.288896ms; emptyB waits exceedA2. Same-record
releaseCPU1.087667/.005438/.006500/.859854ms alsochangeswithbuffer count, while
otherreleasecontrolsdriftsignificantly; allrawrows retained. No isolatedGPUtime,
whole-engineCPU or FPS claim. Independentreviewacceptsboundedlivecensus/app
qualification. Actualnonempty savedflushfrequency remainsunknown.

Canonicalproductionbb9/69823 fullbuild exits0 in758.577s, strictdeepsignature0,
verify_app0 (346ARM64/0invalid). Exactexe2125cfb4…34322, UUID4056071B-C75B-3607-91D8-445B980AAF49
andb918shader are retained in separate issue-46-ui-bind-20261203 app with hashguarded
normalprofilelauncher; diagnosticcountersabsent. HomePID34463 reachesSTATE_STARTED
andactualOpenHTJ2K0.27.0, nativefullscreenExitmenuobserved, active75%Spatial2592×1626
to3456×2168/mainlightingtrue. Read-only staticLLDBcheck01:23:38Z verifies selected
local/currentfixedMiddayasset; explicitdetachandkernelresumeverified. Text/UI/worn
HUDs/world visible; no pixelparity orliveFPSclaim. NormalQuit/Goodbye01:24:03Z,
kernelabsence and0ERROR/FATALverified. Restoreonly6missing backed-upPSOarchives.

Sourceapp755/69815andallprior reviewapps remainretained. Independentlyreviewed
private diagnostic-onlycpppatch isnowapplied aftercleanappretention to separate
localbranche6b03e16fd; canonicaldiagnosticbuildrunning. It countsactualguardfast/slow
andempty/nonempty calls andaggregatesonce60authoritativeendcalls. Endcalls are notGPUcompletion; repeatedpendingvertex
observations are notuniquegeometry orsavedwork. Noextraencoders/resourceleases/
settings; diagnosticcounts willnotbeFPS/CPUtime evidence andwillnotshipinselected
production. Restoreproductionbranch/sourcebeforehandoff.

## Active-environment tool preparation (PPD759)

No existingread-onlyLEAPenvironmentgetterfound; UIcallfire-and-forget andNoonroot
querynull cannotproveactiveMidday, includingRLVearly-returnpossibility. Offline
LLDB exact69815type/symbol route uses LLSimpletondata, selected/local/currentfixed
sky pointers andassetbytes, no expressions/getters/JIT. Static-layoutqualification
passes butactualstate remainsunobserved. Review catchesinheriteddynamic preference;
corrected828scriptusesstatic/raw/eNoDynamicValues andoutersetting, passeshost-zero
schema evenunder run-target preference, andrejectsno-process. Independentreview
accepts sourcecorrection before anyattach. Separate759recordseditordering; exact
UUID/type gates mustberequalifiedfornewappbeforelivediagnostic. No shippingAPI.


### PPD759 first exact runtime observation

Newseparate69823reader cf079812…ebcb10 isqualifiedoffline againstexactUUID/type
layout/symbols (3.41s/exit0; wrongUUID/no-process reject). PrivateLLDB attach/read/
explicitdetach01:23:38Z exits0/4.116s; actualJSONstatusverified andfixed-localMidday
flagtrue. SelectionENV_LOCAL, local/currentidentityequal, noDayCycle, bothskyasset
IDs equal loadedKNOWN_SKY_MIDDAY c46226b4-0e43-5a56-9708-d27ca1df3292. Static/raw
reader executesno targetcode; processresumesafterdetach. Thisprovescurrentselected
skyidentity, notfullparameter-equivalence, renderingcorrectness orperformance.
Old69815unverifiedstate remainsan honesthistoricallimit. No shippingAPIadded.


## PPD756 live selection and cleanup

[Cleanly formatted live report](../../research/issue-46-ui-bind-census-20261203.md)
retains69823cleanapp/69824diagnostic identities, exactcounts andsource-call joins.
Home10windows600ends1456valid binds andClub16windows960ends269410valid binds
have0nonemptyfastreturns; all97rawwindows834900valid bindshave0. Emptyfastreturns
are737/176965 inselectedscenes; Club20707slownonemptybinds areunchanged. Allrows
conservepartitions; excludeexplicitdebugger/setup/transition/shutdownwindowsfrom
selectedsceneaggregates, preserveallrawrowsseparately. Countsare notFPS/CPUtime.
Independentrawlogreduction/source review acceptsrejectingproductionselection.
32actualfontallocationobservations include4bind/18endList/10matrixpop; replay
bypassesguard. Do notclaim thoseallocationsremoved oruniversallyunusedpath.

NormaldiagnosticQuit/Goodbye01:32:30Z/absence/0ERROR-FATALverified; restoreonly8
missingbacked-upPSOarchives, nooverwrite. Register756updatedbeforecleanup. Local
736eb169d6 removesguard3files+exclusivefixture, no retaineddiagnosticcode inselected
source. Entireindra treebfcb9b7be103e8be1d732645111eb14c773f6dec exactlymatches
qualifiedbbe28d5/755, preserving752/755andallpreviousselectedchanges. Canonical
cleanupappbuildrunning; retained69815remainsselectedreviewapp,69823markedresearch.

Read-onlyshadow/materialauditsjustify nofurtheredit: unioncull/depth-onlyalpha
skips andexactweakmaterialcachealreadyexist. MaterialgetOrPublish79inclusive
observations include61Buffer::create (24cube/36ordinaryworld/1ordinarysun), not
call/misscounts; livebytes/expiry/evictionunknown. No retentionpolicychange. Next
finiteTask3audit explainsactualnormal-launcholdPSOarchivepruningbeforeanyremedy.


## Selected local cache candidate after CPU work

Cleanup736appbuild0/632.902s,346ARM64/signature andnormalHomefullMiddayQuit pass,
withindratreeexactlyqualified755. Subsequent760actualstartupLLDBstackprovesmirror
clearsnativearchives. Minimumae0276/69825removesonlyautomaticdiskpurge, retaining
reset/programdirty/latch/nativeownership. [Cachefindings](../../research/issue-46-startup-shader-cache-20261203.md)
retain330680/84nativeassertions, fullbuild124.102s/appchecks andsame-buildwarm
2archiveidentityretentionthroughregisteredreadymirror (matchingepochs). Bothstarts
Home/fullscreen/activeMidday/75%Spatial/normalQuitpass. No viewerleftactive; source
local. Owner visiblemirror/broaderenvironmentreviewpending; noFPS/compiletimeclaim.
