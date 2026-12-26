# Issue61 — complete HDR feature compatibility

Status: implementation in progress; restricted candidate69818 is not accepted.

## Owner direction, source and ownership

The owner tried the initial candidate and requires complete HDR support without
sacrificing existing quality or features. Keep the existing renderer if a real
technical impossibility prevents that result. There is no authorization to
declare format assumptions or unimplemented wiring an inherent HDR limitation.
This overrides the bounded first-slice scope in the [initial ledger](issue-61-display-edr.md).

Continue `codex/issue-61-display-edr` at `cdd0e08a3a5175bb520855a1ed8df62f09ac2648`.
Fetched current main is still `7101b076afacf38242df26d15cb73d31b70e45ab`; preserve
the initial application/source66d47f1c2f and candidate69818 for comparison.
PPD799 records the rejected compatibility limits; PPD794–798 remain retained.
Root owns world renderer/header, MSL, pipeline, CMake and canonical documents.
Platform agent exclusively owns spatial scaler h/mm and its new HDR test.
UI/color agents exclusively own new quality/grading test files. Root serializes
all compilation/GPU/viewer work; no header edits during a complete viewer build.

## Required complete behavior

- Native/linear scaling, every supported Spatial resolution, Temporal and Aurora
  retain their selection, AA, sharpening, exposure and history/resource contracts.
- FXAA/SMAA/CAS, all tone-map choices and strengths, linear/basic/split grading,
  LUTs/curves, bloom/flare/dirt/DoF/chroma and presentation effects remain active.
- RLVa, reference comparison, scopes, loading monitor and color inspection are
  integrated rather than making the entire live viewer select SDR.
- Normal snapshots/cutouts/exports retain their existing SDR/coverage semantics;
  that offscreen representation must not redefine live HDR color or histories.
- Display white/UI white stay at reference1, real highlights survive, headroom
  changes remain finite/continuous, and format/resize/failure retirement is safe.
- Default SDR retains its exact accepted branch; supported features/settings are
  never silently turned off. Display capability and actual failures remain real
  constraints, with truthful diagnostics. No FPS benefit is assumed.

## Color and feature contract before shader changes

EDR owners exchange linear-sRGB RGBA16Float. Spatial uses fixed64 normalization
into Apple's documented Linear0–1 mode, followed by explicit rescaling before
presentation effects. RawvendorHDR mode was tested and rejected for larger
highlight errors; the smaller Linear precision failure remains openPPD800.
Temporal/Aurora remain before display/exposure, with their original histories.
Meaningful coverage is not packed with highlights; final ordinary window alpha
is opaque, and cutout alpha still comes from its original coverage plane.

SDR-authored LUTs/curves have no uniquely defined behavior outside their domain.
Define the extension rather than discarding them: compute U using the exact
existing SDR creative chain. Compute V from that tone-map base plus the real
unclipped positive RGB scene excess above1, then run an explicitly extended
creative chain. LUTs use boundary-cell trilinear extrapolation outside0–1 while
retaining old hardware sampling inside; curves extend their endpoint cell.
HDR vibrance uses normalized chroma to avoid saturation-sign inversion. Both
signals use current scene, exposure, grade and effect controls, never stale data.

Decode U and V to linear, form `Y=U+(V-U)*(H-1)/H`, then use a per-channel
reference-white shoulder: identity below1, otherwise
`1+(H-1)*(1-exp(-(Y-1)/(H-1)))`. At H1 return U. This preserves exact H1 SDR
semantics, continuity near1, full RGB highlight information and artist controls.
It is a defined HDR rendition, not an Apple-prescribed artistic curve or an
inference of arbitrary LUT intent. Sanitize/limit before nonlinear transfer to
avoid overflow. Quantify the extra HDR-only creative evaluation and storage.

FXAA/SMAA derive perceptual edge guides while filtering linear HDR color; keep
their real quality/stencil/predication controls. CAS uses explicit HDR range for
its normalized amplitude and final limit. Preserve SDR variants independently.
Presentation retains lens/vignette/CVD/grain/preview/reference behavior with
explicit authored-color conversion and range, then produces linear float output.
Inspect/reference consumers need declared color interpretation; do not merely
UNorm-clamp linear HDR bytes. Exact SDR analysis/export may use an explicit SDR
rendition; internal HDR references preserve float highlights and interpretation.

## Validation and next action

Doctor/full build/app/decoder/signature/strict owned-import gates are required.
First preserve meaningful failing controls for the current exclusions and
skipped grade/tone-map behavior. Then qualify actual HDR Spatial vendor calls,
all tone maps and grading, black/identity/colored LUTs, curves, saturated RGB,
H1/near1/headroom ramps, AA/CAS positive work, full post effects, reconstruction
prepared resources/history, references/inspection and capture/format failures.

Use the established normal-profile Python launcher, native fullscreen, ordinary
Midday and regional controls with continuous actual log watch through Quit.
Preserve original quality settings and restore only temporary test changes.
Do not record camera/coordinates/avatar counts or restart broad scene measuring.
After code and targeted tests, build an exact replacement candidate for owner
review. Keep all work local until acceptance; no merge/release is inferred.


## Implementation receipts — 2026-12-07

Host is arm64/macOS27.2.1(26B131), M1 Max; initial69818 ran27.2, not this patch.
`full-hdr-doctor.log` exits0. Canonical Release native build with all changed
world/MSL and new grading/quality fixtures exits0 (`full-hdr-integration-build.log`);
second full native build also exits0 (`full-hdr-integration-build-2.log`). These
are not complete viewer builds. Actual source decoder configuration remains
OpenHTJ2K0.27.0/72ea0450; live decoder proof awaits a replacement viewer.

Initial red fixtures reproduce skipped tone strength/grading and native Spatial
flat-color loss. Private direct-vendor428-case and142-case investigations run
with API/Shader Validation and retain raw half planes, command results, code/
binary hashes and receipts under `spatial-hdr-precision/`. RawHDR white64 error
18.46875; legal fixed64 Linear lowers that to.375 but still fails the original
.004absolute/.4%relative flat-color target. Fixed64 exactsRGB→Perceptual→decode
also fails. No arbitrary gain or relaxed threshold is selected; native vendor
precision remains PPD800, not a proven inherent impossibility of complete HDR.
Apple guidance/SDK sources and bounded unsuccessful known-issue search are
retained in `apple-guidance.md` privately. MTL4 migration has no demonstrated
quality advantage and is not selected.

Full feature run2 covers7native suites with API/Shader Validation: six pass,
including11grading cases,8quality cases, actual monitor projection, retained
Spatial/Temporal presentation and Aurora inputs. The output suite initially
fails37stale bit-exact RGB assertions in2/11cases; all numeric/color-contract,
range, H1SDR, exposure/bloom/UI/cancellation checks pass. Preserve the failed
receipt `full-hdr-feature-validation-2.log`; use its existing half-store tolerance
for the authored transfer pair rather than requiring exact float identity.
The earlier quality run7/8 exposes grain guide suppression on extended colors;
normalized SDR-authored guide correction makes8/8pass in run2. No live result
or owner acceptance follows from these fixtures.

PPD801 advances display epoch on any sanitized headroom transform change; the
logging threshold stays.01. Scene reconstruction histories remain unchanged.
PPD802 depth reuse protection now looks up the complete format/linear/epoch
lease context. Monitor comparison explicitly projects linear float to SDRRGB8,
with clipping above1 only in inspection; live HDR color is not changed. Snapshot
exports retain encodedBGRA8/latecoverage and do not reconfigure the live EDR
surface. Independent source audits cover those contracts; joined native tests
and full runtime verification remain required.

The first documentation harness attempt fails on invalid owner enum and is
corrected without changing acceptance; a later attempt catches stale index and
recovery-note length. The register keeps owner verification failed for799,
pending for800–802 and no push permission. Regenerate index/compact the recovery
note before the next harness run. Failed source-edit transactions wrote no
partial world file; corrected follow-ups and build receipts define actual code.


Complete viewer+native target build exits0 (`full-hdr-viewer-and-native-build.log`)
after correcting a test-only nonexistent UI public beginFrame call; actual draw
owns that private lifecycle. Build4's failed compile receipt is retained.
Fourteen-suite validation3 passes12, including actual Spatial/Temporal/Aurora
positive joined rendering, snapshots beside an actual EDR surface, grading11,
quality12 and output11. Two suites expose stale expectations: reconstruction
must attempt commit of its poisoned batch before abandonment observers settle;
normalized-reference tests must now accept float storage. Fix those expectations
without changing actual transaction or invalid-input guarantees. Preserve
`full-hdr-feature-validation-3.log` and the strict Spatial numerical failure.

Read-only review registers PPD803 before repairing exact-color diagnostics'
retained tuple/actual live surface identity, and PPD804 before adapting SDR
reference interpolation to linear light inside EDR comparison. Snapshot contexts
remain independent and SDR. These repairs require new evidence; no replacement
app is launched yet. Fullview source is now frozen only during each canonical
build; proposed HDR changes remain local and unaccepted.


## Feature checkpoint before live qualification

The complete viewer/native build with PPD803/804 corrections exits0
(`full-hdr-review-fixes-build.log`). Validation4 passes all14selected native
suites under API/Shader Validation (48.70s), including13quality cases,11grading,
11output,3joined reconstruction families, retained monitor/reference/SMAA and
unchanged SDR post parity. Four additional safety suites (surface/resource,
selection, shader reload and utility reload) pass; the same safety invocation
fails only the still-active strict Spatial quality case:3/4Spatial cases pass,
2,640/273,269assertions fail its unchanged physical-RGB target. Retain the full
`full-hdr-safety-and-spatial-quality.log`; there is no all-tests-pass claim.
Actual-source snapshot/retention CPU targets build0 and all5CTest checks pass.
Strict owned-GL lexical gate exits0, with informational compatibility names
retained in its log. Harness/index pass after recovery-note correction.

PPD804 has actual red control: onecase fails4/69assertions, including an edge
storage difference.276123. Decoding the four normalized SDR reference texels
before mirrored bilinear gathering makes the complete quality suite pass.
Float and SDR stills now compare in linear units in EDR; ordinary SDR retains
its original encoded interpolation. PPD803 exact live-color contexts now use
actual surface identity/generation/extent and payload format/epoch, while SDR
snapshots retain independent offscreen identity. Owner visual acceptance and
actual fullscreen normal-profile runtime remain next. The existing viewer is
not replaced or downgraded; HDR remains optional/defaultSDR and every proposed
feature/quality fix stays local. This checkpoint is functional integration,
not closure of PPD800 numerical qualification or full product release criteria.


## Source-pinned Home qualification and handoff

Code checkpoint `49810d07fd34c35152374feac76fad7a25fc840f` builds69821 cleanly;
[full review](../../research/issue-61-full-hdr-review.md) records exact executable,
shader/package receipt and matching dSYM. All346Mach-O slices, embedded source,
owned imports, OpenHT receipt and strict ad-hoc signature pass. New private
`Start Viewer.command` uses the usual Python wrapper/normal profile; the earlier
restricted candidate is preserved. No graphics restrictions are imposed at launch.

Actual Home run20261207T091716Z uses that binary and OpenHTJ2K0.27.0, native AX
fullscreen/HUD3456×2168, actively requested ordinary Midday and regional control.
The profile still contained the rejected trial settings; per owner request it
is restored to75%Spatial/FXAAUltra/CAS.4/grading/tone strength.7. Live renderer/UI
observe HDR with those features, Temporal75, Aurora67regional andNative/SMAA/CAS.
A real ordinary24-bit3456×2168BMP and functioning pixel-color overlay coexist
with live HDR. Snapshot codec/dimensions verify, but export preview tooling fails;
no extra aesthetic/pixel comparison is claimed. Native canvas menu clicks and
menu-value readback remain unavailable, so no checkbox claim. Callback source
selects the distinct ordinary-noon asset; no camera/pose/population study.

After restoring75%Spatial/FXAA and ordinary Midday, normal Quit succeeds. Byte-zero
watch is identical throughGoodbye; PID is absent and watcher end reason remains
process_identity_unavailable (numeric exit unavailable).0ERROR/FATAL/crash and
zero sampled main/scheduler failure/cancel fields,0/40505UI rejected batches.
169warnings retain asset/poll/material/mirror/bridge caller context without new
HDR attribution. Archive warning absent does not prove a cache disk save. Saved
quality is independently resolved from normal profile plus exact source defaults.

PPD800 remains open: physical criterion fails2,640components. A separate bounded
CPU context check finds all50constant cases/407,775RGBcomponents pass the same
numerical formula after extended-sRGB encoding; white error.0025801 versus
ordinary Perceptual.0029297. This does not substitute for the physical target,
prove JND/visual invisibility or authorize changing/skipping the test. No further
compensation experiment is selected. Owner physical display/quality review,
external SDR-display/sleep-wake checks and explicit publication approval remain
next; do not restart broad three-scene measurement or change accepted main.


## Owner transition/environment log follow-up

2026-12-07 owner69821 run20261207T094415Z is active and unchanged. Exact binary/
source and continuous existing watcher are verified. [Cutoff audit](../../research/issue-61-owner-transition-log-20261207.md)
through09:56:42Z has0ERROR/FATAL/main/scheduler failures and successful output
format toggles, but3CPU probe shadow captures reject a null terrain face buffer;
source/original boundary is recorded undernewPPD805 before repair. Existing774
content failures and malformed event-poll responses persist. No fix, new capture,
setting change, closure or publication is authorized by this read-only audit.
Next renderer action is focused missing-geometry shadow handling, independent
of the still-open Spatial precision target800. Viewer remains owner-controlled.

## PPD805 follow-up review lineage

Owner selects the independently attributed null-buffer terrain-shadow lead under
[issue86](issue-86-terrain-shadow-readiness.md). Main-based patchbd9c4e1431 is
integrated locally with this complete217fb HDR lineage as70e75746ce; candidate
69825 retains the same builtin metallib and all69821 quality/features. Focused
build/native/app checks pass; no new viewer session or HDR precision claim.
Original owner69821 exits normally with safeQuit/no fatal by10:11:10Z. PPD805
owner verification and issue61 HDR acceptance/publication remain pending.

## Owner acceptance and integration authorization — 2026-12-07

Owner explicitly accepts the tested69825 HDR+terrain work, requests merging it to
main and updating the issues. Candidate70e application/tools source is unchanged
through the subsequent evidence commits. Publish the scoped branch/PR and perform
a guarded main merge after final cleanup and base/head/required-gate checks.
Preserve open800/806/807 and all failed/unrun evidence; no release is authorized.

## Observed publication receipt — 2026-12-07

[PR87](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/87) merges expected head
`6aedd96117f02af323a7602ba0fe0e03cc2769af` into exact base7101b076af as
main`12be5c9111b97f2a4782e7b99059ebdd7f613335`. Fetched main has the reviewed tree and
application/test/tools match accepted69825/source70e. Cleanup review passes;
no temporary shipping path/private artifact. No rulesets/protected-branch
required checks exist. Hosted documentation/native jobs were in progress at
merge and are not represented as passed. Issues61/86 are closed/completed with
full results; roadmap57 is updated. Open88/89/90 retain800/806/807 respectively.
The owner also requests stale75–82 bodies be corrected: all8 now show actual
accepted implementation, PR84/main7101b0, source-pinned checks, historical plans
and explicitly unrun cells. Independent readback verifies all bodies/state.
No release, tag, private capture upload or new viewer run performed.
