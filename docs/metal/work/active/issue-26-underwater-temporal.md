# Issue26 — underwater temporal reconstruction

Issue: https://github.com/levdarkheart-lgtm/ReziumViewer/issues/26
Base: current origin/main `1c9976b6773ffc5609ef8bb95ac23197d68806a2`.
Branch: `codex/issue-26-underwater-temporal`, isolated sibling worktree.

## Final session disposition — 2026-12-01

**SESSION COMPLETE. No active assignment remains from this session.**

The owner closes this session's unfinished work. Issue 26 improvements and their
publication receipts are already merged through PRs 44/45 into main
2521868948c34ceeabc6aee32a29540ba9f5ecf0; no remerge is needed. The remote
`codex/issue-43-underwater-temporal-flicker` branch was created from that main
baseline with no unmerged implementation.

[Issue 43](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/43) stays open
as parked backlog only. The owner will explicitly return if further work is
wanted. PPD-733 is deferred; its evidence and possible proof criteria are reference
material, not an automatic next task. PPD-731/732/734/735/736 are owner-dismissed
with no fix claim. Existing corrected PPD-731 M1 fixture proof is retained without
inventing owner verification passed; no owner test is pending. PPD-737's narrow numerical-fog acceptance is unchanged.

The owner discards Xcode Insights and earlier tooling follow-ups. Private
`insights-triage-20261201/receipt.json` records no proved invalid binding; API 105
has a useful stencil clear. These suspicions create no new PPD, issue, fix or
future task. Hosted CI is automatic; agents have no monitoring assignment.
No research, capture, GPU/build, source repair or owner action remains here.
This direction supersedes earlier next actions in this chronological ledger;
all observations, failures and limits remain historical facts. Other repository
issues are preserved and are not closed by this session cleanup.

## Current publication outcome — 2026-12-01

The owner accepts the implemented underwater feature and non-Temporal 69783 scene
rendering, and explicitly authorizes pushing this existing branch, merging its
implemented source and closing [issue 26](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/26)
as implemented. [PR 44](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/44) is merged: approved
head f3a13e4b1c352cee482c40386505b5b89648e550 passed the expected-head guard,
and the actual main merge is 857d8541a28981b6954991fa6da2e1a0bad8b75f.
The API verifies issue 26 closed/completed at 19:27:30 UTC and issue 43 open.
The pushed origin/codex/issue-26-underwater-temporal branch is retained.
Hosted CI was queued/in progress at merge, with no branch protection rules or
required gates; no hosted CI pass is claimed. Local tests keep their recorded scope.

[Issue 43](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/43) remains open
for the residual waterline and underwater Temporal/Aurora flicker under PPD-733.
Its [short ledger](issue-43-underwater-temporal-flicker.md) is parked reference material;
there is no active next action unless the owner explicitly returns.
This separates implementation acceptance from unresolved flicker acceptance.
Source 3867 / indra d87 / shader 175d is unchanged. Earlier no-push decisions,
failed candidates, reverts and evidence limits below remain historical facts.

## Authorization and scope

On 2026-12-01 the owner requests latest default-branch source, a matching issue
branch and overnight implementation for morning owner verification. The default
branch is main, not master. Main was clean and fast-forwarded from94b3 to1c9976;
no matching local/remote underwater branch existed. Preserve the older dirty Home
investigation and all other worktrees. Keep the candidate local pending owner
testing; publication follows the existing owner-confirmation rule.

Implement underwater MetalFX Temporal and evaluate the existing Aurora input
contract. Preserve Native/Linear/Spatial, above-water rendering, native UI/shadow
sizing, latest accepted Aurora sharpening and signal-handler fixes. No unrelated
foliage tuning, performance claim, credential/login automation or release upload.
Issue26 is an enhancement; no defect ID is invented for the existing exclusion.
Register separately any confirmed defect discovered during implementation.

## Ownership and acceptance

Root owns viewer capture/reconstruction integration, shared shaders/resources,
CMake, canonical build, register/state/ledger and candidate staging. Independent
history agent owns the history header/implementation and its CPU tests in a
separate worktree. Separate agents own admission fixtures and rendered GPU tests;
their scoped commits are reviewed and integrated. Root alone builds and stages.

- complete: Native underwater producer/consumer and pass-order audit.
- complete: Submission-owned medium identity and crossing/abandonment tests.
- complete: Underwater admission and both-side actual water inputs/rejection.
- complete: Actual-body red/green and physical-GPU fixtures for all MetalFX
  scales/Aurora, motion/stop, waves, haze, alpha, crossings and sharpening.
- complete: Canonical Release,15affected suites, native control, strict audit,
  ARM64/OpenHTJ2K/signature/symbol checks, harness and independent cleanup review.
- investigating: Owner69745 confirms support but reports PPD733 water-level
  object breakup/flicker. Failed69757/69767 remain withdrawn; actual water-depth
  attribution remains scoped;69777 is incomplete/not full-fix accepted. Original
  comparisons support shared symptoms; extra Temporal flicker remains unresolved.

## Initial observed facts

Live issue26 is open with no comments. Main excludes both Temporal methods when
sUnderWaterRender is true. Current Temporal water depth/coverage allocation and
the retained GPU water fixture cover above-water surfaces only; admitting an
underwater view alone would not demonstrate complete input/history correctness.
Temporal color already applies matched copied water-field MVP/depth-inverse
jitter. Native underwater haze uses a fullscreen triangle; water surface uses
the actual procedural field and its existing exclusion stencil.

Doctor exits0 on AppleM1Max/64GiB/macOS27.2.1/Xcode26.6. Canonical bootstrap is
complete in the new worktree; initial submodules were uninitialized. Private
commands/evidence live under `artifacts/metal/issue-26-underwater/`.

## Native contract and first integration

The accepted native renderer already extracts actual water depth/coverage after
either side of a surface through the color pass's stencil/depth contract. Keep
that producer; remove only the viewer's above-water allocation/binding exclusions.
An undistorted excluded surface has stencil1 rather than2 and intentionally keeps
underlying motion; animated/refraction surface coverage is reactive. Nearer opaque
geometry must retain its own depth and motion. Existing water jitter updates the
copied MVP and inverse together; atmospheric haze uses the raster projection.
Sky remains its own captured producer; do not introduce a blanket sky rejection.

Integrated history c1c920bf26 adds submitted FrameInput.underwater with transactional
crossing resets. Viewer supplies camera.cameraUnderWater(), matching native
surface selection; the separately reported PPD696 global/view attribution remains
unresolved. Root enables underwater admission and both-side actual water inputs/
motion rejection, retaining independent views and all other eligibility guards.
Remove the now-unreachable underwater-unavailable UI cause/message. No shader
formula, quality threshold, backend or extra runtime setting is introduced.

Actual-source admission/water-binding fixture: original1c9976 compiles0 and fails
38/967checks; integrated root compiles0 and passes7cases/967checks under ASan/UBSan.
Independent red/green receipts are retained for integration below. Native GPU and
full-viewer validation remain unexecuted at this checkpoint.

## Build preparation and review

Canonical bootstrap completed with a freshly built receipt-verified sole OpenHTJ2K
archive. Initial configure restored only10/170ports; the owned configure was
deliberately stopped143 before reusing a private APFS clone of accepted69730's
public third-party install. The manifests, registry, all overlay/triplet/preset
inputs and vcpkg pin match1c9976 byte-for-byte; installed status SHA256 is
3988dbbfefcb3f2eb0247f61f2e6ef0e0be5eaac848d8585859605ff60782cdf.
No old CMake cache or viewer objects were reused. Configure with private
VCPKG_INSTALLED_DIR/VCPKG_MANIFEST_INSTALL=OFF exits0. A new pinned Python venv
then restores llsd/yaml prerequisites; canonical configure exits0 and fresh
Release viewer/almetal/selected CPU target compilation is running with4jobs.

Standalone preferences initially lacked the dependency include path (compile1);
corrected invocation passes622checks. Preset generator was initially called with
unsupported execution arguments (usage2); use its registered canonical target.
Initial documentation harness exceeded concise-state line limits; corrected
state/work pointers pass. These preparation attempts are retained in private logs.
Tool tests pass267/oneoptionalskip. Strict owned-source scan passes3659files,
0blocking/0scan errors. Actual new water-test AppleClang syntax exits0.

Independent production review finds no source-proved ownership/admission defect.
PPD731 retains and corrects a new fixture's postcommit motion-oracle read before
GPU execution. Existing flat-underwater cases cover all MetalFX scales/Aurora;
additional waves/full-order rendered coverage is under implementation. CPU history
crossings are tested separately; a forced GPU reset is not a real surface crossing.

## First physical-GPU qualification

Source7ff8fe5e81 actual native test build exits0. MTL_DEBUG_LAYER=1 and
MTL_SHADER_VALIDATION=1 are logged enabled. Direct `[underwater-temporal]`
passes6cases/35,118,333assertions with no failures. Coverage includes50/67/75
MetalFX Temporal and Aurora67, actual both-side depth/coverage/reactivity,
stationary/camera-motion/stop, glow, finite outputs, tessellated displacement,
full water-haze/pre-alpha/atmosphere/surface/post-alpha order, real stepped
above/below/above stream transitions and Aurora80% sharpening. PPD731's retained
precommit matrix supports positive nonzero-motion checks. Fixed base sky,
constant displacement texture and stepped±2m crossings are fixture limits;
continuous surface proximity, animated sky and owner-scene quality remain review.
The new reconstruction fixtures use120×80output with rationally scaled inputs;
they do not establish full-resolution scene performance or prolonged stability.

The initial combined viewer/test build was deliberately interrupted130 after
1416/1810steps to finish the GPU test target first; existing fresh objects were
retained. Test-target rebuild/link passes, viewer build resumes independently.
Twelve affected existing native renderer suites and the accepted native G-buffer
control pass below; no timing collected here is a performance claim.

## Qualified local candidate and exact evidence

Application source `d2363c26ae93fd606696d559d7fd82d3a5654661`, version
26.4.0.69745. Later documentation commits preserve the same indra tree
77f633695177534c068891f3455b665a2b3ed2a3. Final canonical configure/build exit0;
actual pipeline/history/test commands use-O3/-DNDEBUG/ARM64 with no-O0.

- `MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1 AL_METAL_MODE=tests tools/metal/build.sh test`
  with exact affected renderer regex:12/12pass, no skips. Water includes both
  original above-water and6newunderwater cases. Glass, visibility, presentation,
  orchestration, scaler, motion, history, Aurora, SSR coordinates, Spatial
  presentation and haze projection all pass. `ctest-renderer.log` retains names.
- Same validation variables, actual native four-attachment G-buffer control:
  36,426assertions/1case pass; `native-world-control.log`.
- Canonical3registered CPU suites pass: reconstruction eligibility, native
  graphics preferences and graphics-preset roundtrip; `ctest-cpu.log`.
- Tool tests267/oneoptionalskip, strict source3659files/0blocking/0scan errors,
  harness and diff whitespace pass. Independent production cleanup review passes:
  no runtime diagnostic/capture helper, hidden option or shader change added.

Local delivery directory:
`/Users/dekstroza/Alchemy-candidates/issue-26-underwater-temporal-26.4.0.69745-d2363c26ae/`.
The app is `Alchemy Underwater Temporal Review.app`; DELIVERY.json retains all
commands/exits, source/decoder receipts, identities and known limits.

- Executable SHA256 ef71ce344219739610c4cabf1bfb724a4400d09e3c5f9efad62ac4635a3b1074.
- Executable/dSYM UUID F667C73D-E58A-339C-9050-401225E462A9 matches.
- Builtin metallib SHA256 b849a3cb9003d4f325155f7d770899050d4bce4d96b452fbb6027630225d1047
  remains identical to the accepted baseline. No shader formula changes.
- All346Mach-O slices are ARM64; owned import/source/compiled-feature/OpenHT
  receipt/license checks and deep strict codesign verification pass. Ad-hoc signed;
  no notarization or public release is claimed. The verifier's alpha11-format tag
  argument only validates the local version; no tag/ref/release was created.

Isolated candidate PID2776 reaches STATE_LOGIN_WAIT and the exact69745login UI
is visually observed. Runtime logs independently verify sole OpenHTJ2K0.27.0 pixel
decoding and AppleM1Max Metal; no STATE_STARTED/account login. Startup/shutdown
retained log has0ERROR/FATAL. Initial preflight while dsymutil ran exposed PPD732;
unchanged preflight passes after symbols finish. A UI quit shortcut did not produce
exit, with delivery unproved; owned bounded SIGTERM closes the smoke. CLI confirms
zero candidate/helper processes afterward. No post-Quit AX call or normal-profile
change. This is startup validation, not live underwater or normal-world Quit proof.

PPD731's fixture oracle is corrected/ready_for_owner; PPD732 remains open as a
separate helper follow-up with serialized workaround. PPD610 foliage quality,
PPD696 historical view attribution and other existing issues remain separate.
Feature matrix intentionally stays unverified pending owner acceptance.

## Morning owner regression — PPD733

Owner reports basic underwater support works. A Linden water-level rezz-zone
object viewed from below is correct in Standard,Linear50 andSpatial50; Spatial67/
75have static breakup; everyTemporal mode/Aurora has breakup and flicker. Register
PPD733 before repair. Two supplied stills/hashes remain private under
`artifacts/metal/issue-26-underwater/owner-rezz-zone-20261201/`; different camera/
time means they are not a matched pixel comparison. Material/precise height unknown.

Reused owner69745PID4846 is verified by kernel executable ef71ce344219, runtime
OpenHTJ2K0.27.0/M1Max and normal-profile log. Owner restores the view on request;
three UI observations show rectangle present then effectively absent without
agent camera/settings input. Last logged08:03:35selection Aurora8/effective4,
2304x1446→3456x2168, blank fallback. Session remains running and untouched.
This establishes changing visibility, not cause or the whole mode matrix.

Independent source audits find scene-sized viewport/scissor/refraction bindings
consistent and inherited stencil/equal-depth semantics preserved. Separate water/
geometry transforms, exclusion and strict reconstructed-plane side tests are
hypotheses. Existing fixtures put opaque/panes at least0.4m from water and miss
coplanar/nearby geometry. A separate agent owns only the water-test source on
`codex/issue-26-waterline-test`; root owns all production/docs and canonical build.

## Next action

Keep rejected69757/69767 withdrawn, committed9ae rollback base77f6336951 retained
and verified ownerPID60072 alive/untouched. Root prepares combined-attempt source
in the working copy after plan registration; keep that separate from the base. Qualified original69745 Standard same-pixel water
proof explains the captured depth-competition holes. Evaluate the registered
combined analytic contact-plane depth plan below; it is not implemented. Exact
source-space contact alpha and actual matching-height flat water would share
native-pixel depth coefficients/extent/jitter for the same D32 tie, preserving
GEQUAL, pre-write/post-read-only with no epsilon or blanket depth bypass. Other
heights/waves keep own raster depth. Stable f747 source-plane classification may
be reused only in this combined attempt. Private actual-capture GPU proof and
early-Z/performance measurement remain pending; no selected production repair or
successful candidate is claimed. Zero-ownership is rejected by planning
counterexamples, not a new measured test. Preserve raw-export/inferred-stencil,
single-capture and original-appearance/GL-D24 theory limits. A future candidate
still requires actual final-colour/owner retest. Retain every failed test/candidate/
revert and independent pre-water finding; issue26/PPD733/735/736 remain open.
Root owns production/probes/runtime; this docs update performs none of them.

## Water-exclusion counterexample and local repair

The following synthetic investigation and attempted repair are historical.
Owner69757 rejects the repair, its delta is reverted, and unchanged69745 later
also fails Standard. These fixtures did not establish the reported object's cause.

Actual0138 GPU fixture isolates a textureless invisible rectangle (stencil only)
over a farther wall, with cameraZ18/waterZ20 and translatedXY. Minus1mm excludes
all13,690interior pixels; exactplane excluded zero pixels, failing the synthetic
oracle (0/13,684), with independent undistorted-RGB error0.671344. API/GPU validation enabled; original static and
jitter-cycle red logs retained. This avoids opaque/water coplanar depth contention.
This establishes that fixture's producer behavior; its exact-plane interpretation
and actual owner underside material were not qualified against the real frame.

Productiondb3374d526 captures the exact params.mModelMatrix/identity into immutable
optional exclusion-only storage, validates/binds it directly and removes obsolete
inverse-camera surface data. Raster MVP, depth/stencil, water heights and strict
camera-side comparison stay unchanged. Independent source/lifetime/176byte CPU/
MSL-ABI review passes. First native repaired run passes1,199,961assertions/2cases;
coplanar exclusion stays valid through everyphase, RGB error<0.000489. Actual-body
capture suite passes98cases/444,667assertions, including nonidentity camera/model,
source mutation isolation and copied-reader lifetime. No performance claim.

New alpha investigation initially used unsupported double-sided legacy state
(PPD734); correction reaches drawing, but a1μm/fourD32-ULP mask oracle fails.
That oracle does not bound transform/raster interpolation error, so no alpha
production attribution or tuning follows. Original logs and Git history retained;
80a963 removes abandoned opaque/alpha investigation arms; its3focused exclusion
cases pass1,386,545assertions including nonidentity model controls. e522 removes
export-only stages/readbacks; independent cleanup review passes. Cleaned native
rerun, final application qualification and owner-scene acceptance remain pending.

First build target spelling llrender_metal_tests fails1 before compilation;
corrected canonical almetal_tests/llrender_tests build exits0. A bounded1s sample
shows initial capture-suite wait in actual Metal pipeline compilation; it later
passes, not a deadlock or FPS observation. UI object-inspection clicks fail with
noWindowsAvailable; no selection/material identification is claimed. Owner session
is preserved. Documentation line/citation gate failures are corrected before handoff.

## Candidate 69757 — failed owner retest, retained for diagnosis

Source038c46ba1d5db00c78230c41d6758721bd5ce1fe; indra tree
2714aadcdb75885f3530fa532ea7e52634fe2323. Canonical Release viewer/tests build
exits0 after final cleanup.11related renderer CTests pass/no skips; final water
CTest passes20cases/59,088,596assertions including3focused exclusion regressions,
underwater modes, waves, alpha and crossings. Native G-buffer control passes
36,426assertions/1case. Metal API/GPU validation enabled throughout. Earlier
98case/444,667capture result remains valid: no production/capture-test delta since.
Doctor, strict owned-source gate, harness and independent cleanup review pass.

Local delivery is `/Users/dekstroza/Alchemy-candidates/issue-26-water-exclusion-26.4.0.69757-038c46ba1d/`;
app is `Alchemy Underwater Temporal Review.app`. DELIVERY.json records exact
commands/exits, source/decoder receipt, identities, symbols and pending owner check.
All346Mach-O slices are ARM64; source/owned-import/sole-OpenHT/signature gates pass.
Executable SHA256 a7816e668af1767d9ff8e9a7c18bca6ec0481a7ef849d581079c7c939e7a84d7;
matching executable/dSYM UUID FBA09360-DCDF-330B-807F-92C24E2DDCFF. Builtin metallib
SHA256759aede24ef6fc7270e3eba509975c722b33f7852f2cff88255438c3fd59d179.
Ad-hoc signed; no notarization/release/tag is claimed. Static-verifier alpha11
argument is format-only. Prelink identity snapshot is explicitly unqualified;
final postbuild/staged identities above are independently verified.

New application login/world smoke not_run: preserve the owner's active69745
session, rather than launch a sibling.69757actual scene/decoder runtime remains
owner review; prior69745OpenHT/live observation is not new69757runtime proof.
No push, release, quality downgrade, additional setting or performance claim.

## Owner rejection and rollback — PPD735

Owner reports69757 does not fix the artifact and now breaks Standard. Five
08:42/08:43 screenshots are retained/hashed privately in
`artifacts/metal/issue-26-underwater/owner-rezz-zone-69757-failed-20261201/`.
Actual kernel PID22936/executable SHAa7816e668af1 and startup version69757/sole
OpenHTJ2K0.27.0 match; log records Native3456×2168 with blank fallback. This
invalidates the proposed repair despite automated passes. DELIVERY.json and
WITHDRAWN.txt mark the failed candidate; no binary/evidence is deleted.

Completed revert43ae3ce2b7 restores all8production/dependent-test paths to8100,
including the initial6underwater cases. The entire indra tree is
77f633695177534c068891f3455b665a2b3ed2a3, equal to both8100 and original69745
source d2363c26ae. Failed attempt/fixtures remain in Git. No new build/test pass
is inferred from restoration. DirectM is algebraically valid, but float-baked vertices and
perspective interpolation do not make exact-zero fragments exact. More critically,
the synthetic red failed Native while owner's original Native worked: it never
established this incident's cause. No further epsilon/bias/math repair from that
unmatched proxy. Owner explicitly requests actual Metal-frame inspection.

Existing frame capture requires MTL_CAPTURE_ENABLED=1 at process launch. Current
normal launch was not capture-enabled. Xcode GUI binding fails with macOS
kLSIncompatibleApplicationVersionErr; owner is updating it. CLI templates are
available, but a System Trace cannot replace draw/attachment evidence. Prepare
capture launch without closing the existing session; do not build against changing
Xcode during update. No GPU frame has been captured for this incident yet.

Owner also requests persistent guidance in existing skills and explicitly leaves
AGENTS.md unchanged. Skill-creator workflow updates visual-regression's central
attribution gate, metal-capture's actual-frame procedure and brief renderer/issue
routing; independent decision checks cover Native mismatch, existing actual frame
proof and unrelated lifecycle work. Root integrates/installs only reviewed scope.

## Pre-capture control observation and installed diagnosis workflow

At documentation checkpoint bceab1a3cb, the43ae rollback is intact and skill-only
commits8a85c0c141/bceab1a3cb leave indra77f633695177534c068891f3455b665a2b3ed2a3
unchanged. Xcode is now27.2/27B52; the earlier incompatible-Xcode failure above
is historical. Original unchanged69745 under Xcode/PID26534 visibly shows the
same underwater rectangular striping in Standard. The owner says50%Linear is
clear and has selected fixed Midday on request. Midday is an owner-set control,
not a runtime-API-verified environment value. At that checkpoint the Standard view
was held ready; no new GPU frame or matched captured pair existed. Actual loaded
library, object material/pass, per-draw inputs and earliest incorrect attachment
were unknown. The planned pair was Standard FAILING versus50%Linear WORKING with camera/
environment held; do not retain the earlier Standard-working assumption as the
current control or attribute its failure solely to the direct-model change.

The installed host alchemy-issue-workflow skill matches repository canonical
SHA2563f9b3cf68aa55b3d1e95285b674d264bea312dd82e8010d0d140f830cb42624c. It routes
from the repository root to the updated
[visual-regression attribution gate](../../../../.agents/skills/visual-regression/SKILL.md)
and [metal-capture actual-frame procedure](../../../../.agents/skills/metal-capture/SKILL.md).
These require actual failing draw/attachment evidence consistent with available
controls before another behavioral repair, permit reuse of established applicable
evidence and preserve failed candidates/owner reports. Source analysis and
synthetic counterexamples do not identify the real incident by themselves.
AGENTS.md is unchanged. No renderer/tool edit, build, UI action or new capture was
performed for this documentation refresh. `python3 tools/metal/issue_index.py`
exits0 with590unresolved records/statuses unchanged; regenerated open-defects.json
tracks the revised titles/actions. `python3 tools/metal/validate_harness.py`
exits0 with51required files; `git diff --check` exits0. Changes remain uncommitted
for root integration; no defect is closed.


## Saved Standard frame and diagnostic-session unresponsiveness

The unchanged69745/source d2363c26ae/PID26534 failing Standard GPU frame is saved
locally as private `actual-frames-69745/standard-failing-midday.gputrace`,
1,568,555,058total bytes. Its canonical private base is
`artifacts/metal/issue-26-underwater/owner-rezz-zone-69757-failed-20261201/actual-frames-69745/`.
The gputrace is a saved bundle, not a flat file. Xcode27.2 onM1Max confirms one3456x2168BGRA8frame. Structural
inspection of all239pipelinebindings/58states finds **no bound water-exclusion
pipeline** in this frame. Captured coverage includes the main-world optical,
haze/underwater-surface and UI presentation work. The captured2,527,001-byte
metallib SHA256`b849a3cb9003d4f325155f7d770899050d4bce4d96b452fbb6027630225d1047`
is byte-identical to69745. These are actual-frame identity/coverage findings;
offline ROI inspection identifies a draw using `pre_water_simple_shadow_candidates`,
with captured alpha20/255 and projected rectangle x905..2840/y476..963 matching
the visible rectangle. Object identity and the earliest incorrect attachment
remain unproved; this is a draw/ROI association, not completed causal attribution.
The inspected frame does not establish an exclusion-draw cause, validate the
withdrawn direct-model repair, or close PPD733/735. Linear50is owner-reported
clear but its matched GPU control is **not captured**. Midday is owner-set; the
actual environment uniform is unverified.

At this initial capture checkpoint, PPD736 registers the owner-reported freeze
before recovery. The owner could not interact; displayed SL time stayed1:18 while
the viewer log continued through09:25. Private
`actual-frames-69745/viewer-input-unresponsive.sample.txt` identifies PID26534 and
samples its main thread in `LLAppViewer::doFrame` idle/background-yield work,
not a Metal wait in that sample. During an Xcode debugger pause,
`gFocusMgr.mAppHasFocus=false` with Xcode foreground, while
`gViewerWindow.mActive=true`. These focus/state observations do not prove why the
viewer appeared frozen. Process detach executed and Xcode reportedDetached; the
owner display remained stale. No recovery or restart was observed at that point;
the later owner-closed session is recorded below.

At that checkpoint root retained responsibility for this owned session, with
any authorized same-candidate relaunch and its actual result to be recorded
separately. Do not call debugger detach, continued logs or an idle sample a
successful UI/frame recovery. Capture the missing control only after a responsive
qualified session exists. No new renderer behavior, defect closure or push is
claimed; private captures/sample and all failed candidate/history remain retained.

Documentation-only refresh: `python3 tools/metal/issue_index.py` exits0 with591
unresolved records, adding PPD736 without changing prior statuses. Initial harness
rejects expanded recovery headers at163/182lines; compacted Issue26 pointers
restore160/180limits. Final `python3 tools/metal/validate_harness.py` and
`git diff --check` exit0. No source, build, UI or capture action is performed by
this documentation refresh; the five documentation/index files remain uncommitted.


## Actual rectangle draw and preserved depth holes

Offline inspection now identifies actual Standard draw19783 (raw capture
record25233) as the rectangle geometry:36 indices/24 vertices, PASS_ALPHA shiny
vertex path and `pre_water_simple_shadow_candidates` fragment function36. The
bottom-face vertices carry texture index1; its captured texture is white RGBA255,
and vertex alpha20/255 exceeds minimum alpha.004. The pre-water/post-water shader
constant sets are otherwise exact matches, with side+1 versus−1. These actual
inputs replace the earlier guessed invisible/exclusion material: no exclusion
pipeline is bound in the captured frame. World object UUID/face selection remains
unjoined; the geometric draw/ROI association is established.

Private native KTX depth exports immediately before the sign (call19769) and
after its draw19783 are29,970,528 bytes each. Retained
`analysis-standard/actual-before-after-sign-depth.json` records671,611 underside
interior pixels. Of these,632,499 change toward the independently projected D32
plane, maximum absolute error8.527258042040353e-9. Another39,112 pixels retain the
prior background bits exactly, including22,589 far-depth zeros. All retained
background depths lie strictly below the predicted reverse-Z plane, minimum
predicted-minus-background margin.0021835931750215287; captured GEQUAL with depth
writes enabled would accept those fragments by ordinary depth comparison.
No nonfinite depth is found. Ordinary GEQUAL occlusion does not explain these missing interior writes; this
is not merely a final reconstruction difference.

`analysis-standard/debug-pixel-adjacent-pair.json` isolates neighboring pixels on
the same bottom triangle (primitive10, vertex indices20/21/23), away from triangle edges:
display1759,696/storage1759,1471 retains zero before/after, while its adjacent
pixel1760,696/storage1760,1471 writes the predicted plane. Native storage Y is
2167 minus displayY; preserve that convention when using Xcode. This narrows the
problem to the actual pre-water draw, but does not expose a fragment register
or prove the discard instruction. Clip-side/interpolation is the focused remaining
hypothesis. The original1eb44bbd1b reference also uses strict manual `waterClip`
and matching pre-water depth writes; no lost OpenGL clip-distance mechanism is
established. Do not repair by changing depth policy, alpha cutoff or adding an
arbitrary plane tolerance from this evidence alone.

Actual DebugPixel at storage1759,1471 under draw19783 is enabled but fails
`Unable to create shader debug session: No source found`. ImportSources lists all
9 libraries InvalidUUID and unsupportedExternalSource. The retained
`fragment-debug-attempt.json` records the failure, requested compiler source/line
options and stopped offline replay; no shader behavior or renderer source was
changed. The exact captured library identity remains b849. Resolve this real
capture/source constraint or obtain equivalent actual draw input/output evidence;
first preserve the control that the owner says works. Linear50 has not been
captured, and no fragment water-side/interpolation value has been observed.

## Owner-closed diagnostic session and pending control relaunch

The owner closes frozen PID26534. Root's subsequent process census finds it
absent and returns1; that command status is **not** an application exit code or
normal-Quit proof. `control-69745-xcode.log` is retained as archived attempt02.
This ends the stale diagnostic session but does not explain or repair PPD736.
No restart has yet been observed. Root is preparing the exact69745 application
through the same Xcode scheme for the50%Linear working control under existing
authorization, not a changed renderer. Verify the actual new process, responsiveness,
settings and matched camera/environment after launch before collecting the pair.
No renderer repair, closure, publication or performance result is claimed.

## Documentation handoff

The docs-only update retains all failed candidates and historical checkpoints,
registers PPD736 and advances the allocator to PPD737. `python3
tools/metal/issue_index.py` exits0 with591 unresolved records; prior statuses are
unchanged. The renamed session heading initially fails the evidence-anchor gate;
restoring its retained heading fixes that documentation error. Final
`python3 tools/metal/validate_harness.py` validates51 required files and
`git diff --check` exits0. CURRENT/WORK retain their160/180-line limits. Only the
register, CURRENT, this task, maintenance WORK and generated defect index are
included in the local documentation commit. No source, build, UI, capture or
publication action is performed by this documentation update.

## Linear50 capture and repeated freeze

Exact original69745 restarts through the same Xcode27.2/27B52 scheme at09:50:07
as PID31566. The kernel executable is the retained69745 candidate; SHA256
`ef71ce344219739610c4cabf1bfb724a4400d09e3c5f9efad62ac4635a3b1074` matches the
prior session, source d2363c26ae93fd606696d559d7fd82d3a5654661. Startup verifies
sole OpenHTJ2K0.27.0. Private `session-identity-attempt03.json` records that identity
and MTL_CAPTURE_ENABLED=1; this is a restart of the same application, not a renderer
repair. Captured Linear50 runtime metallib identity remains pending inspection.

The owner logs in, restores the view and selects fixed Midday/50%Linear. The owner
reports clear rendering and CUA sees the clear rectangle.09:51:07 log records
request1/effective1, scene1728x1084/output3456x2168 and blank fallback. Actual
full-frame1 archive `actual-frames-69745/linear50-working-midday.gputrace` is saved
locally and verified at1,547,591,056 bytes. The earlier saved Standard archive is
retained too. Camera was restored by the owner after restart: actual matrices,
scene join and environment-uniform equivalence remain unverified. Do not label
these captures a matched-camera pair; qualify those inputs in offline comparison.

After Xcode resumes GPU debugging, with **no offline Replay in this session**,
the owner immediately reports another freeze and cannot switch to Standard.
Xcode reports Running and its CaptureGPU button is restored; neither proves
responsive viewer input or displayed-frame progress. Private
`capture-freeze-attempt03.json` preserves the report/sequence and `capture-plan.json`
records the comparison limit. PPD736 now recurs after captures in two sessions;
offline Replay is not required for reproduction. Tool/callback/presentation cause
remains unproved. Requested same-session Standard recapture is blocked; no third
frame exists. Root says the owner can close again, but PID31566 closure is not yet
observed. Preserve both captures/receipts and analyze them offline while root owns
live-session follow-up; no renderer behavior is changed.

This follow-up updates the same five documentation/index files. The index again
contains591 unresolved records with prior statuses unchanged; harness validation
passes51 required files, CURRENT/WORK remain160/180 lines, and whitespace checks
pass. No source, build, UI or capture action is performed by this docs update.

## Linear50 draw join and owner-run baseline

The actual Linear50 per-draw D32 exports immediately before call36501 and after
sign draw36515 are1728x1084 R32F,7,492,704 bytes each, retained in the private
actual-frame base. Geometry-joined bottom ROI has167,887 interior pixels:8,455
write new depth (5.04%) and159,432 preserve background bits (94.96%), including
119,790 far-zero pixels. Every preserved background would pass ordinary GEQUAL;
minimum predicted-plane margin is.00207789. Standard's corresponding new-depth
fraction is94.18%. Owner/CUA report clear **final Linear50 rendering**; that does
not establish uniformly correct pre-water depth coverage.

Actual consumed sign vertex, normal, UV, color and index bytes are identical
between the frames. Actual Linear library B63 is byte-identical to Standard's
captured b849 SHA256. The actual MV/MVP and eye plane differ slightly after the
owner restores the camera on restart; projected corner displacement is below
.3px horizontally/.2px vertically. Despite that small displacement, the matrices
are not equal: these frames do not isolate resolution as the cause. Clip
classification is a focused remaining hypothesis, not an observed fragment
register/discard proof. Root's planned minimal private probe retains the original
captured vertex function with new diagnostic fragments; it must reproduce the
exact captured mask before its outputs can qualify the incident. It is unrun.

The owner closes second frozen PID31566; root's kernel census finds it absent
and returns1. That is a census command status, not the viewer's exit code or
normal-Quit proof. Both diagnostic sessions/archives remain retained and PPD736
is unresolved. All GPU builds/probes/Replay are held while the owner independently
starts their old baseline; no third capture or successful freeze repair is claimed.

Read-only receipt `actual-frames-69745/owner-baseline-69718.json` pins owner-started
PID33062 to `/Applications/Alchemy Native Preview.app`, version26.4.0.69718,
executable SHA256`35eea1232db9a8b48c15761fe94325f967df45a9786ca8694743e12ea0230869`.
Bundle build metadata does not establish its source SHA. Its **packaged** metallib
is byte-identical to69745/b849; no baseline runtime capture or loaded-library
identity is claimed. Owner test result remains pending. Agents do not launch or
control that baseline. Actual source diff1c9976..d236 has no overnight shader
change and leaves Standard/Linear production branches unchanged; this does not
establish69718 source equality or determine the visual cause.

This docs-only follow-up regenerates591 unresolved records with statuses unchanged.
Harness validation passes51 required files; CURRENT/WORK remain160/180 lines and
whitespace checks pass. Only the same five documentation/index files are changed;
no private geometry/assets, renderer source or probe code are committed.

## Owner69718 baseline result and private witness

The owner delivers nine Desktop stills from their69718 baseline test. Copies and
SHA256 receipts are retained privately in
`artifacts/metal/issue-26-underwater/owner-baseline-69718-20261201/intake.json`.
The visible selected/Active labels distinguish actual fallback from the requested
Temporal/Aurora option:

| Selected mode | Visible Active mode | Owner still |
| --- | --- | --- |
| Standard | Standard | Artifact |
|50% Linear |50% Linear | Artifact |
|50% MetalFX Spatial |50% MetalFX Spatial | Artifact |
|67% MetalFX Spatial |67% MetalFX Spatial | Artifact |
|75% MetalFX Spatial |75% MetalFX Spatial | Clear |
|50% MetalFX Temporal |50% Linear, Temporal unavailable underwater | Artifact |
|67% MetalFX Temporal |67% Linear, Temporal unavailable underwater | Artifact |
|75% MetalFX Temporal |75% Linear, Temporal unavailable underwater | Clear |
|67% Aurora Temporal Experimental |67% Linear, Temporal unavailable underwater | Artifact |

This owner-run baseline shows the artifact predates overnight underwater Temporal
support, including Standard. Preserve the initial owner69745 Standard-working
report and rejected69757 retest, while correcting the attribution of artifact
origin to the overnight/direct-model work. This does not validate the withdrawn
repair or close PPD733/735. Source SHA is not established from the baseline bundle;
its equal packaged b849 is not baseline runtime-shader proof. The stills are not
a paired-camera comparison or a new baseline GPU capture. They do not prove
Temporal/Aurora rendering where Active explicitly reports Linear fallback.

The owner baseline result is now delivered, lifting the GPU-work hold. Root-
authorized private Standard/Linear witness execution is running. It retains the
captured original vertex function and uses diagnostic fragments, first requiring
exact actual-mask qualification. Its results remain pending; no behavioral repair,
new viewer or new GPU capture is claimed. Both capture freezes remain unresolved;
the visual baseline does not diagnose PPD736. Root continues to own probe/capture
receipts; this update changes only the five documentation/index files.

Index regeneration retains591 unresolved records/statuses unchanged. Harness
validation passes51 required files, CURRENT/WORK remain160/180 lines, and
`git diff --check` passes. No renderer/probe source, build, UI or capture action
is performed by this documentation update.

## Private Standard witness failure and next attempt

Private Standard witness build finishes all7 commands with exit0. Retained
run-standard-01 exits3: across the full671,611-pixel underside-interior ROI,
write/marker mismatch count is0, reconstructed after-D32 bit differences are0,
and classifier mismatches are0. However raw missing count1 sets **raw_witness
FALSE**. Preserve this failed run and its full domain; exact rendered replay is
not a passing raw-value witness. CPU-only geometry places the missing sample
.000722633 native pixel from the outer silhouette. An adjacent actual interior
hole/neighbor pair has raw side−9.536743e-7 versus0, with alpha.078431375 above
cutoff.004. This supports a clip-classification hypothesis without qualifying a
global causal claim from the failed raw witness.

Independent readiness review approves a new geometric qualification domain:
exclude one native pixel from the **outer quad** silhouette, using the same rule
for Standard and Linear. It is computed from retained raw geometry, without
per-triangle/shared-edge insets or mask/raw-value filtering. Full-ROI exact
write/marker/after-depth gates and the original failure remain required. The
new interior Standard result and Linear result/rationale are pending; neither
a successful witness nor incident cause is claimed yet.

Register the new repair attempt before production: ordinary nonrigged forward
alpha would use a source-plane scalar from authoritative water height H and raw
model matrix M, retaining exact strict side comparisons. Rigged/avatar keep their
existing rule. The scope changes no exclusion path, comparison epsilon or depth
policy. Root is preparing production only after interior qualification; no such
production edit or new viewer/capture is claimed at this checkpoint.

The owner describes the Linden rezz-zone object as a transparent-textured prim
sign that looks normal above water. Captured thin-box sign faces and low-alpha
bottom support this description; world UUID/face identity is still unjoined.
This adds actual incident context without reviving the earlier guessed invisible
exclusion attribution. All baseline limits and failed-repair histories remain.

This documentation-only checkpoint regenerates591 unresolved records with statuses
unchanged. Harness validation passes51 required files; CURRENT/WORK remain160/180
lines and whitespace checks pass. No renderer/probe source, build, UI or capture
action is performed by this update.

## Qualified interior witnesses and production repair in progress

The additive geometric-interior qualification now passes both captured cases:

| Actual case | Full ROI exact write/marker/after-D32 differences | Qualified interior | Interior raw/prediction errors |
| --- | --- | --- | --- |
| Standard |0 across671,611 pixels |667,324 pixels |0 missing/nonfinite/classifier/prediction mismatches |
| Linear50 |0 across167,887 pixels |165,748 pixels;8,239 depth writes |0 missing/nonfinite/classifier/prediction mismatches |

Both retain the original captured b849 vertex function and diagnostic fragments
with library hash prefix da6226. Each old full-raw run still has one missing raw
sample, raw_witness FALSE and exit3; no failure is overwritten. The new receipt
qualifies only the uniform one-native-pixel outer-quad inset, with no per-triangle/
shared-edge inset or data filtering. The unchanged full-ROI replay gates continue
to cover every original pixel. This separates exact replay from the scope where
raw interpolation is observed and finite.

Within those qualified interiors, fragment water-side cancellation fully predicts
the actual captured depth-write failure. This is evidence for the actual ordinary
alpha producer, not the earlier unmatched exclusion proxy. It does not qualify
the excluded outer border or a global raw witness. Root begins production after
the registered attempt and Standard pass; the Linear interior report now passes
too. The repair scope remains ordinary nonrigged forward-alpha source-plane scalar
from authoritative water height H/raw model M with strict side comparisons;
rigged/avatar, exclusion and depth-policy contracts stay unchanged; no epsilon
is introduced.

Production edits are in progress. No repair test/build result, owner acceptance,
new viewer/capture or defect closure is claimed. All baseline/source/camera limits
and failed-repair histories remain retained.

Final docs checks retain591 unresolved records/statuses unchanged, validate51
required harness files, keep CURRENT/WORK at160/180 lines and pass whitespace
checks. The local documentation commit includes only the five owned docs/index
paths; root's concurrent renderer edits remain outside this commit.

## Local f747 repair validation checkpoint

At the initial validation checkpoint, local commit
`f7471b28323f25ff98ebc12440b22204d8fc52af` implements the registered
ordinary nonrigged forward-alpha source-plane scalar using the authoritative
agent plane and raw model, retaining strict sides, rigged/avatar behavior,
exclusion and depth policy without an epsilon. Seventeen files include CPU and
rendered regression fixtures. Independent read-only capture/publication review
finds no concrete ownership bug: the two planes use the same height selection,
pre/post share the frozen environment, all three caller families use the same
model as matrix capture, and the batch owns its plane value. This is source
review evidence, not actual viewer-plane execution.

Private `cpu-water-clip-helper-01/receipt.json` records5cases/168assertions passing
separately at-O2 and production-O3/math flags, both compile/run exits0. Canonical
test-build logs01/02 exit0. The newly added permanent
`almetal_water_clip_render_test.mm` fixture is in f747/CMake but has **not yet been
built or executed**; its next canonical build follows the current viewer build.

Private candidate GPU evaluation passes26 checks:13 variants against each of the
two captured geometry cases. It uses production vertex/metallib SHA256
`e83b7fd1cde5d120743e569623744f85ae6e2c0306af67afb5e62b94a09e3011` plus diagnostic
helper hash prefix0d1 with **synthetic batch-space H20 input**. It does not exercise
the viewer's CPU-plane publication or full composition. Originally accepted
qualified-interior D32 remains bit-exact for628,487 Standard pixels and8,239 Linear
pixels. These scoped results do not establish an accepted full-viewer repair.

`source-water-clip-ctest-01.log` retains exit8:6selected suites pass and the full
Temporal-water suite times out at300.13s under `MTL_DEBUG_LAYER=1` and
`MTL_SHADER_VALIDATION=1`. No assertion failure is observed before termination;
the suite is **not passed**. The timeout remains300s and all oracles stay unchanged.
API-only rerun `source-water-clip-ctest-water-api-02.log` is running with API
validation1/GPU validation0; record its result separately without converting it
into the missing validation-enabled pass. The viewer build is also running;
no completed viewer build, staged source-pinned candidate or owner repair acceptance
is claimed. No new viewer/capture or freeze diagnosis follows from these tests.

Docs/index edits are prepared but remain uncommitted until root reports the
candidate staged. Both full-raw exit3 failures,
additive qualifications, original owner69745 report, failed69757 and owner69718
baseline matrix remain history. PPD733/735/736 remain open.

## Validation follow-up before staging

### API-only full-water run

`source-water-clip-ctest-water-api-02.log` records full Temporal-water suite
exit0/pass117.87s (117.96s CTest total) with API validation1/GPU validation0.
The deadline remains300s and every oracle is unchanged. The earlier API1/GPU1
300.13s timeout/exit8 remains retained; the API-only pass does not supply the
missing full-suite GPU-validation coverage. The other six selected CTests passed
in the original chain.

### Standalone permanent GPU fixture

The permanent `almetal_water_clip_render_test.mm` fixture now passes standalone:
2cases/110,440assertions, exit0,0.513s with `MTL_DEBUG_LAYER=1` and
`MTL_SHADER_VALIDATION=1`, `MTL_CAPTURE_ENABLED=0`. Private receipt
`water-clip-render-standalone-01/run-api1-shader1-01/receipt.json` pins f747/source
file hashes, executable and unchanged production metallib e83 before/after.
This is the permanent test source executed outside the canonical CMake target;
canonical fixture build/run remains pending until the current viewer build ends.
No viewer/capture or build-tree mutation is claimed by this standalone run.

### Legacy interpolation compiler control

Private `candidate-clip-v1/compiler-control-eye-side-v1.json` records that the new
e83 vertex's legacy eye-side and alpha float bits match the old b849 probe at
all833,072 qualified frozen interior pixels across Standard/Linear. Classification
difference against actual capture is0. This preserves the old legacy interpolation
control within those domains; do not extend it to excluded borders, arbitrary
compiler behavior, viewer CPU-plane publication or full composition. Private26
candidate checks retain their separate synthetic batch-space H20 limitation.

### Pending candidate qualification

Source remains f7471b28323f25ff98ebc12440b22204d8fc52af; its production indra tree
is `a7f008e25c2a1ce9f8e0e8604f85c00358306d98`. Viewer build is still in progress,
without a completed/staged candidate or owner actual-sign repair acceptance.
Keep the five docs/index files uncommitted until root reports staging complete.
PPD733/735/736 stay open; no freeze diagnosis follows from renderer tests.

Docs/index checks retain591 unresolved records/statuses unchanged, validate51
required harness files, preserve CURRENT/WORK at160/180 lines and pass whitespace
checks. Only the five owned docs/index files are edited; they remain unstaged and
uncommitted during candidate qualification.

## Static baseline source identity established

Private `owner-baseline-69718-20261201/embedded-source-identity.json` observes the
same exact69718 executable SHA256
`35eea1232db9a8b48c15761fe94325f967df45a9786ca8694743e12ea0230869`. Static read-only
inspection finds full source commit `94b3b07c893d53ef5521d7ed748ccd6bed6782c0` as
a standalone NUL-terminated string, matching the expected local source pin and
the executable-source check used by verify_release. Baseline **static embedded
source identity is now established**; the earlier bundle-metadata/source-unknown
checkpoints remain dated history.

Packaged baseline metallib b849 is still known byte-identical to69745. This does
not establish its runtime-loaded library or a baseline GPU capture; none is newly
claimed. The receipt performs no new launch, UI or PID/runtime observation. Local
Alpha11tag is unavailable and no remote-tag lookup is performed, so no additional
public-tag provenance is inferred. This correction changes neither the camera
comparison limits nor the pending repair/owner/freeze qualification. The five docs
remain uncommitted until root reports candidate staging.

## Candidate69767 validation and failed owner retest

Final source `f7471b28323f25ff98ebc12440b22204d8fc52af`, indra tree
`a7f008e25c2a1ce9f8e0e8604f85c00358306d98`, builds/stages version26.4.0.69767 at
`/Users/dekstroza/Alchemy-candidates/issue-26-source-water-clip-26.4.0.69767-f7471b2832/Alchemy Underwater Temporal Review.app`.
Executable SHA256 is
`59e444740c8d8ccdc00617bfef2390b6e298ba37a1671dae6568bc78e8bc5568`; production
metallib e83 remains byte-identical to the privately validated candidate library.
Final configure/build, initial test builds01/02 and doctor exit0 (doctor retains
SDK deprecation warnings). Static verify_app checks346 ARM64 slices/0invalid;
verify_release embedded-source/OpenHT archive/import checks exit0; deep-strict
ad-hoc signature verification exits0. This is not a DeveloperID signature. The
alpha1 string is a validator label only; no Git tag/public release is created.

Final canonical CTest pass3/3 with API1/GPU1, total149.29s:

| Test | Result |
| --- | --- |
| almetal_water_clip_render_test | Pass0.21s |
| almetal_rigged_depth_invariance | Pass2.26s |
| alpipeline_buffer_publication_metal_test | Pass146.76s |

Retain the original6passes/1full-water GPU1 timeout, later API1/GPU0 water pass
117.87s and the different coverage; timeout/oracles remain unchanged. CPU, private
26-check syntheticH20 and compiler-control scopes remain explicit above.
`dsymutil` exits0; main executable and staged
`Alchemy Underwater Temporal Review.app.dSYM` match UUID
`987A78BF-A232-34F1-B7BF-B06446A2F09B`. All are static/selected-test evidence, not
owner final-image acceptance or a new runtime decoder observation.

Root asks the owner to close the baseline and open this exact app normally, using
fixed Midday and checking below-water Standard first, all modes and above water.
The owner then rejects69767: "Artifact still visible", followed by "visible in all
modes!"; prior clear75% controls are now reported affected too. Do not retain the
probe's pre-water depth diagnosis as a successful final rectangle cause/repair.
Its real depth instability is independently established, while actual final color,
water-depth/composition attribution remains pending. Candidate DELIVERY.json now
records owner_verification failed/withdrawn, owner report and rollback9ae1ebdad7;
WITHDRAWN.txt preserves the failed delivery. Its old static-validation key does not
override the failed owner result. No defect closure or publication follows.

## Revert9ae1ebdad7 and composition investigation

The failure is registered before local revert
`9ae1ebdad7c6339ed7d0f19968b4dac32a3e19c4`. The entire indra tree is verified as
`77f633695177534c068891f3455b665a2b3ed2a3`, restoring the original69745/8100
source and initial underwater support. F747's17 production/dependent-test changes,
including exclusive helpers/rendered fixture, are reverted; their source remains
in Git and all private evidence remains retained. No fresh build/test success is
inferred from reverting.

The owner's normal failed69767/PID60072 remains alive; agents make no UI action.
Read-only candidate-parent `failed-owner-runtime.json` now verifies kernel path,
exact executable59e/source f747/version69767 and lsof ownership of the normal
`Alchemy.log`. Startup10:56:26/27 verifies sole OpenHTJ2K0.27.0 pixel decoding.
This ties the failed owner retest to the exact candidate. It is not a new GPU
capture or runtime-loaded metallib hash. The live failed binary and current
reverted source are distinct; neither is silently used as the other's proof.
Root next inspects actual pre/post-water color attachments, water depth and
composition in the retained69745 captures before another production attempt.
PPD733/735/736 stay unresolved. The docs-only local handoff preserves every failed
attempt, successful scoped test, timeout, rollback and identity receipt.

Final docs-only checks regenerate591 unresolved records with statuses unchanged,
validate51 required harness files, preserve CURRENT/WORK at160/180 lines and pass
whitespace checks. Only the five owned docs/index files enter this local commit;
production indra remains the reverted77f633695177534c068891f3455b665a2b3ed2a3.
No source, build, GPU, viewer/UI, capture or publication action is performed by
this documentation update.

## Actual Standard colour stages and stencil export bound

Root exports actual per-draw attachments from the retained original69745 Standard
capture. This is offline replay of the saved frame, not a new capture or live
viewer change; Replay is stopped after export. CUA verifies actual UI call IDs
19809/19841/19890. Private `standard-color-export-receipt.json` pins six native
3456x2168 RGBA16F KTX files,59,940,960 bytes each:

| Actual call | Exported stage |
| --- | --- |
|19719 | After underwater haze |
|19769 | Before sign, byte-identical to19719 |
|19783 | After pre-water sign |
|19809 | After atmosphere, before water |
|19841 | After last water draw |
|19890 | After post-water sign |

After-water D32 is exported too,29,970,528 bytes. CPU-only
`analysis-standard/actual-water-color-stages.json` and contact sheet show a faint
low-opacity sign colour imprint before water and strong rectangular contrast
arising across water19809→19841. Across667,324 qualified interior pixels, water
changes274,249 RGB values and258,779 stored depths.15,470 RGB changes occur with
bit-identical stored D32, demonstrating why depth equality does not prove a
surface fragment did not execute/write the same value. Recorded ROI alpha is
unchanged across these transitions; "low-opacity imprint" describes blended RGB,
not a changed alpha attachment.

A retained adjacent pair shows the pre-water hole darkening during water and
receiving depth.00564679224 while the prior pre-water survivor neighbor keeps
its RGB/D32 across water. The same rejected pixel's actual water raster-candidate
depth is still unobserved. A neighboring two-ULP difference does not establish
that pixel's GEQUAL result or make a depth-tolerance repair valid. Water-stage
colour localization does not yet isolate the individual draw/branch or prove
complete intended final-display causal sufficiency. No repair is claimed.

Original1eb source establishes macOS GL4.1 forward-Z main D24+S8, with Screen
sharing GBuffer depth; native capture uses D32/reverse-Z. The original source
policy is not a matched original-viewer runtime comparison and is not by itself
the artifact cause. Source provenance is original commit
`1eb44bbd1bdc76d0100c75699bad1fb337e8cb45`:
`indra/alrender/alrenderresourceplan.cpp:89,132–142` selects D24+stencil and shared
Screen depth for forward-Z; `indra/alrender/alshaderinputs.cpp:92` gates reverse-Z
on clip control, which `indra/llrender/llgl.cpp:2598` identifies as absent on
macOS4.1; `indra/llrender/llrendertarget.cpp:143–157` maps the selected stencil
format to GL_DEPTH24_STENCIL8.
Keep its distinction from the existing real pre-water cancellation finding and
from the failed source-plane attempt.

### Stencil export capability bound

Root selects Xcode Editor Stencil→Export Stencil→KTX before19809/after19841, but
both files are29,970,528 bytes with `GL_DEPTH_COMPONENT32F`, `GL_FLOAT` and
`glTypeSize=4` headers. They duplicate D32 payloads rather than providing S8.
Private `standard-stencil-export-receipt.json` retains filenames/header evidence;
its S8 scope label is not a substitute for verified data. Treat this workflow as
an unsupported/unqualified diagnostic export, not actual stencil evidence or a
viewer-stencil defect. This capability bound is recorded under existing PPD733.

Root next tries PNG and numeric UI validation of the selected plane/actual values.
PNG is not automatically qualified either: validate its mapping before treating
pixels as S8. Actual S8 and same-pixel water candidate depth remain pending.
Rationale's CPU-only probe design is prepared, not compiled/run; await qualified
S8 before execution/interpretation or another production repair. OwnerPID60072
remains untouched and both original69745 saved archives remain retained.

### Persistent attribution guidance

Repo-only skill commit5eed818c709c4f2703e02f4b9db003f9199bc87e strengthens two
existing skills with final-colour linkage and the same-pixel evidence rule.
Root records harness51 and both uv quick_validate checks passing. Initial bare
Python quick_validate fails for missing yaml; the retained tool transcript then
uses the existing cached dependency through uv and exits0. No new skill or
AGENTS.md change, host installation or runtime fix is inferred from this update.

Final docs-only checks retain591 unresolved records/statuses unchanged, validate51
required harness files, preserve CURRENT/WORK at160/180 lines and pass whitespace
checks. Only the five owned docs/index files enter this local update; source
indra remains77f633695177534c068891f3455b665a2b3ed2a3. No renderer edit, repeated
build, GPU/probe execution, viewer/UI action, new capture or defect closure is
performed by this documentation update.

## Qualified stencil-view mask and same-pixel water-depth witness

Private `analysis-standard/gpu-water-depth-probe/stencil-mask-qualification.json`
qualifies the actual Stencil-view PNG as an independently exported **binary
coverage visualization**, not raw S8 bytes. Captured pass descriptors clear the
same attachment to0, then all nine pre-water draws use AllKeep. Water's captured
equal/read-mask1/reference2/pass-replace/write-mask2 state can leave0 or set bit2;
0/2 interpretation is inferred from that state, not measured by a native byte
export. Earlier purported S8 KTX files remain D32 and are never used as S8.

The full671,611-pixel original ROI has276,333 white PNG pixels and276,333 actual
water-stage RGB-changed pixels,0 mask mismatches. The frozen667,324-pixel interior
has274,249/274,249 with0 mismatches. This resolves the binary-coverage evidence gate
without pretending PNG RGB values are raw stencil numbers. Preparation/inspection
receipts retain their earlier unqualified status; this is additive qualification.

### New private depth witness result

Read `analysis-standard/gpu-water-depth-probe/run-01/gpu/result.json` and
`run-01/same-pixel-depth-summary.json` together with its runner receipt. The run
exits0 in1.899s on M1Max with API validation1/shader validation0/capture0; it is a
correctness fixture, not a timing/performance measurement or new viewer capture.
Captured original vertex library SHA256 is
`b849a3cb9003d4f325155f7d770899050d4bce4d96b452fbb6027630225d1047`; new diagnostic
fragment library is
`d75b90ece3c5636dd2f48be74f551183c3e8ceccd4b66affbc7b8cf80620063c`, input manifest
`bd9604ee14acc2371ad19014025147a1c4aad781f9ab8c4e6ddd8a314bf7b43c`.
Their identities remain separate. The frozen preparation manifest is not rewritten
to erase its earlier unrun status; result/runner receipts establish later execution.

Baseline reproduces actual stored D32 and actual PNG/RGB marker coverage across
all671,611 original ROI pixels with **zero mismatches**,276,333 markers. Probe S8
matches inferred bit2 classes with0 mismatches, not raw actual S8 bytes. Nearest-
candidate GEQUAL versus predepth predicts the full actual PNG coverage with0
mismatches; resolved D32 is bit-exact too. Every qualified interior candidate is
present/finite and diagnostic raster Z equals stored D32. Across667,324 interiors:

| Water candidate versus actual pre-water D32 | Pixels | Reverse-Z GEQUAL result |
| --- | ---: | --- |
| Farther/lower |393,075 | Reject |
| Equal |15,470 | Pass |
| Nearer/greater |258,779 | Pass |

The retained SAME-pixel comparison has sign-depth bits1001982140 versus water-
candidate bits1001982138: two binary32 steps lower, which rejects against the sign.
At the adjacent old pre-water hole, predepth is0 and water passes. This replaces
the earlier unqualified neighbor-only inference with measured same-pixel raster
candidate depth. All38,837 old interior pre-water holes admit water;393,075 old
sign writers reject it,15,470 tie/pass and219,942 pass as nearer water.

Always reports last writer, while nearest/GEQUAL against clear0 reports greatest
potential water candidate. Their depth bits agree here (0 differences), but their
roles remain distinct and do not establish unique candidates in arbitrary cases.
The diagnostic baseline/nearest/Always controls all qualify within the recorded
scope. Full-ROI actual D32/coverage gates remain exact, not relaxed thresholds.

This proves captured Standard water-stage holes through water/sign depth
competition. It does **not** choose a production repair, establish intended
original-viewer appearance, qualify original GL-D24/invariance theories, validate
either rejected candidate or close PPD733/735/736. Committed rollback base remains77f6336951; root's uncommitted source preparation
is separate from this docs commit. The live owner app stays untouched; all capture archives and
failed-attempt histories remain retained.

## Registered analytic contact-plane depth plan

Before a new production attempt, register this plan as **not implemented**:
evaluate shared analytic plane depth at the native pixel for exact source-space
contact alpha and actual matching-height flat water. Both use identical plane
coefficients, native extent and jitter, receiving the same D32 tie independent of
their triangulation. Preserve GEQUAL and existing pre-water depth writes/post-water
read-only semantics; introduce neither an epsilon nor blanket depth bypass.

Eligibility is exact source-plane contact and the actual flat-water H. A different
water height or waves retain their own raster depth. The stable f747 source-plane
classification is reused **only within the combined attempt**, not revived as the
rejected standalone repair. Private actual-capture GPU proof is pending; no plan
compile/run or production implementation is claimed. Early-Z/performance cost is
unmeasured and must not be inferred from nominal work or the earlier correctness
probe's elapsed time.

The zero-ownership alternative is rejected during planning because it leaves
post-depth striping and has wave/unequal-region-height counterexamples. These
are planning counterexamples, not a new executed control suite. Production repair
remains unchosen until the combined proposal is qualified; original appearance,
GL-D24/invariance theories and owner acceptance remain separate open questions.
At registration the analytic depth-tie is unimplemented; root now prepares source
for the combined attempt in the working copy. No qualified combined GPU result
is claimed. The withdrawn live owner candidate remains untouched.

Final docs-only checks regenerate591 unresolved records with statuses unchanged,
validate51 required harness files, preserve CURRENT/WORK at160/180 lines and pass
whitespace checks. Only the five owned docs/index files enter this local commit;
committed HEAD:indra remains77f633695177534c068891f3455b665a2b3ed2a3; root's
concurrent source edits remain outside this docs commit. This update runs no source
build, GPU probe or UI/capture action and closes no defect.

## Combined contact implementation and qualified integration

The registered proposal is now implemented locally as
`75c006b67b0eb6be58472a02cb1ea3ba7f0ef63a`, with indra tree
`c491c4a152d20f53343eb727d0ff9cd079192c70`. The earlier unimplemented/rollback
checkpoints above remain dated history. Shared native-pixel analytic depth gives
exact source-space contact alpha and matching-height flat water the same D32 tie;
GEQUAL, pre-water depth writes and post-water read-only policy stay in place.
Source-plane classification returns only within this combined attempt. Other
heights/waves retain raster depth; no epsilon or blanket depth bypass is added.
Separate contact PSOs preserve the selected blend/format/function constants.
C++/MSL trailing layouts agree: alpha352B, water528B, motion656B. Color jitters
its copied field; motion consumes the original scene and adds the same jitter once.
Early-Z/performance cost remains unmeasured, including noncontact ordinary alpha
which can select a contact-capable shader before falling back to raster depth.

Independent source review caught two preacceptance integration defects before
integrated execution or owner delivery: the cloned stored descriptor had a null
library, and used lazy contact PSOs were missing from atomic reload staging.
Root restores the current library before creation and stages every used contact
variant against the replacement library, rejecting failure before publication.
Replacement cache entries have no old base pointer; exact fieldwise descriptor
matching rebinds them on first use. Audit covers all nine fields in each colour
slot, six tessellation fields, indirect support, counts/formats/samples/functions/
labels and ordered boolean constants; only generation-owned library is excluded.
No observed shipping/runtime failure is assigned to these source findings.
Private `analysis-standard/combined-contact-source-audit.json` retains the proof.

Private `analysis-standard/gpu-water-contact-probe/run-01/` retains result,
qualified summary and runner receipts. API1/shader0/capture0 run exits0, using
original captured b849 vertex functions and newly compiled diagnostic fragments.
The unchanged full671,611-pixel baseline gate has0 actual D32/PNG/RGB-marker
mismatches and qualifies inferred0/2 stencil coverage, not raw actual S8 bytes.
Contact, above/below offset and nearer-opaque controls each pass pre/water/post:
12×667,324 frozen-interior colour-half-bit/D32/stencil gates, all differences and
nonfinite counts0. The independent CPU plane oracle forces two float multiplies
and two adds without contraction. Readback-preserved opaque controls retain real
seed depth. The runner uses13submissions/24draws and230,625,280estimated explicit
GPU bytes under its unchanged320MiB/30s-per-submit/90s-process bounds. This is
procedural blue-water/white-alpha/green-occluder correctness, not owner final
refraction output, production mixed-height/wave admission, original appearance or
performance qualification. Original baseline/failure receipts remain unchanged.

Permanent production contact CTest passes4cases in1.81s with API1/GPU1
(`contact-depth-repair/contact-render-01.log`). Initial combined integration
`contact-composition-01` exits42:3cases,697,306assertions,1,121 failures only in
motion depth; colour/D32/coverage pass. Independent source tracing confirms a
fixture ownership defect: it aliases the already-jittered water field and then
motion adds jitter again, unlike the production original-scene contract. Root
snapshots logical water/haze before jitter and retains the original failed run;
no oracle/threshold change is made. Corrected `contact-composition-02` on75c
passes3cases/697,308assertions in2.367s, API1/GPU1 under the unchanged300s bound,
including3jitter phases and positive reload of an actually used contact PSO.
Its receipt pins executable SHA256
`becaf09b0d9a34154ef4845d8d6b3c7a495a4d445591551f887c2fc2d12f59a2`.

Next: canonical viewer configure/build, full affected regressions, immutable
source-pinned candidate/static/symbol checks and owner final-colour verification.
No75c viewer build/staging or owner result is observed at this checkpoint.
Withdrawn69757/69767,9ae rollback and their failed retests remain retained;
normal owner69767/PID60072 stays untouched. PPD733/735/736 remain open. No final
image repair, original-viewer appearance, prolonged stability or speedup is claimed.
This documentation update performs no build, GPU probe, UI or capture action.

## Source48e canonical build and statically staged69777

Final source is `48e4ad9eee63622ed76a4c4df58ec292b58e7168`, indra tree
`3ff8cb569b5b5593c18ea3bb4201c02e50c6742a`. The focused rendered fixture now
exercises the actual captured sign's lit_simple family and fullbright as well as
shared contact colour/depth/motion, three jitter phases and reload of an already
used contact PSO. `contact-composition-03.log` passes697,308assertions/3cases with
API1/GPU1. This same-source-body execution and the earlier8-suite run are retained
separately from final post-build executable validation; no unexplained binary
identity equivalence is inferred. Initial fixture failure01 and source bugs/fixes
remain history, not erased by the successful reruns.

Canonical `tools/metal/build.sh configure` exits0/6.47s on clean48e. The initial
unqualified all-target build is intentionally interrupted after256/1031objects:
exit130/168.79s, retained in `viewer-build-final.log`/`viewer-build-receipt.json`.
This changes the target selection; it is not a code compilation failure. Canonical
`tools/metal/build.sh build --target alchemy-bin almetal_tests
almetal_rigged_depth_invariance_tests llrender_tests` then exits0/630.09s,
retained in `viewer-build-selected-final.log`/`viewer-build-selected-receipt.json`.
The selected build retains exact48e/indra3ff8 source provenance; no further source
build is performed by this documentation update.

Executed physical M1Max validation is retained under private
`contact-depth-repair/`:

- `regression-gpu-01.log`:8/8 pass111.02s with API1/GPU1 (source-body coverage
  before final relink): water clip CPU/rendered, temporal glass/visibility/motion,
  water normal filter/haze projection and G-buffer constants.
- `full-water-api-01-detail.log`:18cases/57,766,626assertions pass110.68s with
  API1/GPU0, unchanged300s bound/oracles. This does not claim full-water GPU1
  validation; the prior300s GPU1 timeout remains retained as different coverage.
- `final-native-gpu-01-detail.log`:3/3 final post-build CTests pass156.46s with
  API1/GPU1. Production water clip passes4cases/744,953assertions/.47s;
  standalone rigged invariance passes9families/162ordered coplanar pairs/
  765checks/0failures/.82s; actual native publication passes52cases/
  9,229assertions/155.12s. The rigged runner is not a Catch52-case suite.

Statically staged candidate is
`/Users/dekstroza/Alchemy-candidates/issue-26-water-contact-depth-26.4.0.69777-48e4ad9eee/Alchemy Underwater Temporal Review.app`.
Version is26.4.0.69777; exact executable SHA256 is
`fa57a868f573071449b8c084e4850a7e280adad59d431d56820a5ccb354fe6d7`,
metallib `71d08dc797a042c8be78a5eb43fd8014eed3899c8bed033188d33a8cb0598a49`.
The staged/built/selected-test metallib hash join is independently verified.
`verify_app` passes346ARM64/0invalid; release verification pins exact embedded
48e/version/OpenHTJ2K receipt/imports. Deep-strict ad-hoc integrity verifies;
local policy assessment exits3 and is retained, not DeveloperID/notarization.
Main and generated dSYM share ARM64 UUID
`73B41247-E73D-3E17-8E0B-0951A921772D`. Symbols are under candidate parent
`symbols/Alchemy Underwater Temporal Review.dSYM`; finalized staging receipt
retains1,759,452,404-byte DWARF SHA and command/manifest identities. The alpha1
validator label creates no Git tag or public release.

Final exact built integration also passes: `contact-composition-final.log` and
receipt show697,308assertions/3cases/2.642s with API1/GPU1, source48e/indra3ff8,
executable `fc09175a426886458a304d234ccd0a2cee396d39a5df4dae312269e4545e5dd8`
and selected/staged metallib71d joined exactly. This closes the final tag execution
identity gap; tag03/earlier8-suite coverage remains separately recorded above.

Static staging/symbols and candidate-parent DELIVERY are complete with
ready_for_owner/owner_verification pending/withdrawn false. Root sends the owner
QA request to close69767 and normally open exact69777, fixed Midday and Standard
below water first, then all modes and above-water controls. Owner reply is pending.
No69777 launch/runtime decoder observation, new GPU capture or owner result is
claimed. Failed69757/69767 remain withdrawn and prior retests are retained;
ownerPID60072 stays untouched by agents. Preserve prior75% clear controls and
verify final colour, not procedural probe colour alone. Latest PPD733 is
ready_for_owner/pending;735/736 remain open with their histories intact. Early-Z/
performance and intended original appearance are not established by these checks.
This five-doc-only update runs no source build, GPU probe, UI/capture or runtime
action; source48e/indra3ff8 remains unchanged and publication is not authorized.

## Failed full69777 owner verification and original comparison boundary

The owner rejects the combined69777 repair. Eleven supplied images comprise ten
Desktop stills timestamped12:51:37–12:53:12 and an additional12:55:58 image from a
temporary path. Residual pale straight rectangle-edge structure remains. Owner
reports all Temporal choices flicker; Linear is best but worsens with left/right
camera movement. New active Temporal/Aurora labels concern actual execution,
unlike selected-to-Linear fallbacks in the older baseline matrix. Stills alone do
not independently establish dynamic flicker, temporal causation or a producer.
Root is retaining the raw files and attempting read-only runtime identity while
available; intake/runtime receipts are pending at this checkpoint.

Record this failed full attempt before any new renderer change. Withdraw69777
from recommendation. Preserve the exact source48e/indra3ff8 executable/metallib/
symbol identities, qualified actual69745 depth competition, private procedural
contact chains and passing production tests. They establish the recorded local
contracts and captured mechanism, not complete owner final-image repair. Neither
new residual cause nor intended original appearance is established by these stills;
failed69757/69767 and all reverts/test failures stay retained too.

The owner first offers observation, then supersedes that with a plan to close
69777 and open the standard original viewer at the same spot for comparison.
Agents must not launch, observe, capture or close any app during this transition.
No original reference executable/source/backend/settings or result is assumed
before actual identity/comparison evidence. Root source48e/indra3ff8 is retained
as the diagnostic baseline; no new repair or rollback is selected. This is not
acceptance or authorization to push. Next: retain owner comparison with identity
and controls, then acquire actual residual producer/final-colour evidence before
choosing another behavioral change. Latest PPD733 returns to investigating with
owner verification failed;735/736 remain open. No incident closure or performance
claim follows, and this five-doc update performs no build/GPU/UI/source action.

## Owner cross-viewer comparisons and revised attribution

Owner provides original Alchemy macOS screenshot13:01:32 and Firestorm macOS
screenshot13:05:45, visibly showing the same severe underwater rectangle/stripe
symptom. The app identifications are the owner's, not independently pinned exact
executables, source, profiles, graphics settings or matched camera matrices.
Owner additionally confirms the symptom in Firestorm Windows. That Windows result
is an owner report only, with no supplied screenshot or runtime identity pin.
Together these strongly support a shared cross-viewer/cross-platform baseline
symptom and correct a Metal-port-exclusive regression interpretation. They do not
prove identical underlying shader/depth/material mechanisms or that every Temporal
issue is inherited. Extra owner-reported Temporal flicker remains a separate,
unresolved observation; still images do not independently measure dynamic flicker.

Revisit the blanket failure framing without erasing owner feedback:69777 is an
incomplete visual fix against a persistent baseline symptom, not accepted as a
full fix. Earlier12:51–12:55 residual-edge/camera-dependent Linear reports and
all prior failed attempts remain history. Qualified actual69745 water-depth
competition, private procedural-colour contact chains and production48e tests
retain their scope; they do not establish complete incident repair. Source48e/
indra3ff8 is kept as the diagnostic baseline with no new speculative fix, rollback
or push. No new defect ID is allocated for this same reported symptom;733/735/736
remain open, and latest full-fix owner verification remains failed.

Private evidence is under
`artifacts/metal/issue-26-underwater/owner-69777-and-original-comparisons-20261201/intake.json`.
The receipt copies/hashes three raw files: candidate12:55:58, original Alchemy
macOS13:01:32 and Firestorm macOS13:05:45. This update independently joins each
saved file's byte count/SHA256 to the receipt. The ten original Desktop12:51:37–
12:53:12 paths are marked unavailable at intake; the earlier eleven supplied
images remain conversation history, not eleven successful raw copies. Windows
confirmation is separately owner-reported without an image/runtime pin. No raw
screenshots/private assets are committed or uploaded.

Next isolate the shared baseline attribution and any port-specific differences,
especially the extra Temporal flicker, using actual identities/settings and useful
matched controls before another renderer behavior change. Do not equate similar
appearance with identical cause or declare all Temporal behavior inherited. Current
owner-led comparison and prior app-action limits remain respected; this five-doc
update performs no source/build/GPU/UI/app action. Neither full visual acceptance,
performance qualification, closure nor publication is claimed.

## Related upstream precedents and bounded residual-colour investigation

Primary sources checked2026-12-01 provide related alpha/water precedents, not a
verified match for this water-level sign rectangle:

- [January2024 alpha/water report](https://feedback.secondlife.com/bug-reports/p/pbr-bug-alpha-transparancy-on-water-issue): particles and surface overlays caused water punch-through. Reported January8; Dan Linden described haze/alpha changes January26, the reporter confirmed resolution January28 and the report closed January30. This is a fixed related case, not evidence that our rectangle is the same bug.
- [Viewer issue3650](https://github.com/secondlife/viewer/issues/3650): transparent particles darkened water, reported March4,2025. [PR3665](https://github.com/secondlife/viewer/pull/3665) merged59495b8 on March6 to disable shoreline fading; QA passed Windows10/macOS March13. A recurrence was reported March26; [PR3811](https://github.com/secondlife/viewer/pull/3811), merged74254c9 that day, disabled accidentally re-enabled fading and corrected exclusion interaction. Final QA passed March27; issue closed April15. Those particles/fading controls are not proved equivalent to this contact-plane incident.
- [Viewer issue3385](https://github.com/secondlife/viewer/issues/3385) concerns broader pre-PBR versus new-pipeline water appearance. A February7,2025 developer note limits complete restoration of the earlier visuals under the changed pipeline. It does not declare this specific rectangle or extra Temporal flicker unfixable.

These are precedents for targeted repairs and changing water contracts. Do not
blindly port the historical patches, claim an exact public issue match or infer
that every reported Temporal problem is inherited. Shared baseline improvement
and port-specific Temporal qualification remain separate work. There is credible
reason to continue a focused investigation; no evidence here justifies a whole
transparency rewrite or an untested production change.

A source-confirmed remaining boundary gives a **hypothesis**, not a proved cause:
`48e:indra/almetal/shaders/almetal_builtin.metal:4715–4722` still selects atmospheric
versus water fog from an eye-space plane dot product. The haze path reconstructs
position from depth and selects above/below at4753–4768. Corresponding inherited
`1eb44bbd1bdc76d0100c75699bad1fb337e8cb45:indra/newview/app_settings/shaders/class1/environment/waterFogF.glsl:115–118`
also classifies eye/object sides. The canonical contact-depth/source-clip repair
does not replace these fog selectors. Whether their actual classifications or
RGB contributions explain the residual edge has not been measured.

The direct exact-contact rendered fixture explicitly uses zero-density neutral
water fog (`almetal_water_clip_render_test.mm`), while the dedicated colour/motion
contact integration explicitly sets `atmospheric_layer=false`
(`almetal_temporal_water_test.mm`, water-contact-composition). Existing other
water tests do exercise haze; the gap is actual nonzero contact-fog/full-composition
RGB proof, not an assertion that all fog or atmosphere is untested. Passing
canonical depth/coverage or procedural colours cannot establish that contract.

Next bounded proof should use actual nonzero fog/environment inputs, relevant
contact material/geometry and full pre-alpha→atmosphere→water→post-alpha RGB,
with depth/stencil alongside colour and meaningful neutral/good controls. Isolate
current-frame pre-reconstruction jitter from warmed Temporal history before
assigning the reported flicker to accumulation. Reuse already qualified actual
inputs and compare the earliest differing producer/final-colour consequence;
retain exact source/library/control identities. This remains a proposed evidence
step: no new test execution, GPU/app action or production repair is performed by
this update. Source48e stays diagnostic;69777 is incomplete/not fully accepted,
all failed owner histories remain, and PPD733/735/736 stay open. Performance cost,
original appearance and exact residual cause remain unqualified.

## PPD737 — confirmed raw coplanar-alpha fog instability

New stable ID737 is registered before any production repair; allocator advances738.
This is an independent current-production numerical defect on48e/indra3ff8 and
exact69777 metallib71d, not a completed attribution of PPD733's residual rectangle
or owner-reported extra Temporal flicker. No MetalFX/reconstruction/history appears
in the controlled experiment, so it proves raw input instability alone.

Private `fog-contact-investigation-20261201/source-audit/fog-fixture/run-03/`
contains the completed GPU result, runner receipt and CPU phase comparison.
The fixture retains captured camera/quad and actual nonzero fog/atmosphere, uses
synthetic unit ambient/no directional/local lighting and a reduced512x320 viewport.
Run03 exits0/API1+GPU1:24cases/24submissions/56draws,0errors/nonfinite. Production
fullbright versus legacy-eye oracle RGB is exact0; simple maximum5.96046448e-8
is within the predeclared2e-5 numerical bound. D32,stencil/source/coverage/depth,
neutral known-blend and±1mm/opaque controls all qualify with0 mismatches.

At exact source H20/side0, each fullbright/simple pre/post case has6,167/13,434
phase0 pixels and5,462/13,436 phase1 pixels differing from the stable-source fog
oracle by>1e-3, maximum.04464367. On13,313 common geometric pixels across jitter
phases,4,990 old-predicate flips match the production RGB-change>1e-3 mask exactly
(0mask differences). Stable-source oracle has0 such large changes, maximum
phase difference.000108391 versus production.04449038. Corresponding native
pixels sample slightly different positions, so the oracle is smoothly varying,
not asserted bit-identical across phases. These controls demonstrate the remaining
fog selector's raw numerical instability independently of Temporal accumulation.

Preserved fixture history: run01 aborts-6 during PSO validation because the plain
simple-contact function lookup needs specialization; corrected fixture specializes
its declared pair bool4 and leaves quality0/3 unset. Run02 exits3 with102 opaque
depth-oracle mismatches: its opaque raster result was compared against a custom-
depth oracle. Execution was held for review, then only the fixture's opaque
raster-to-raster control was corrected. Run03 retains the predeclared RGB bound
and other oracles; no weakened threshold or shipping defect is assigned to these
fixture mistakes. Baseline/failure/source/library receipts are retained unchanged.

## Qualified old-capture colour baseline and private archive correction

The original private decoder zipped filenames and file rows positionally, but
native GPUTools metadata/disassembly proves the xdic hash bucket maps name index
to file index. Correct lookup changes8buffer and152texture mappings; the packet
name-index5299 resolves file5289/store261200202, recovering its real padded950,272
bytes and logical940,032-byte mask. Private `probe/resource-format-audit/` retains
exact payloads/hashes, native static disassembly, corrected reader and golden rows.
All earlier qualified sign vertex/index/depth inputs, capture streams and b849
library are individually unchanged. Both failed extract attempts and old parsers
remain preserved; no repository production tool is changed and no payload is
invented or filled as a fallback.

Private `probe/run-01/` executes original captured b849 functions with actual
material/lighting/resources and nonzero fog at native3456x2168. API1/GPU1 exits3
at PRE: five single-half-component mismatches among7,492,608 pixels, max absolute
1.5258789e-5; D32/mask/nonfinite errors0. Later stages stop under the unchanged
strict gate. This is not a qualified full-colour GPU1 baseline.

Authorized validation control `probe/run-02/` changes validation coverage to
API1/GPU0 while retaining the same input manifest/original library and strict
zero-bit gates. It exits0/4.583s with4submissions/6draws, peak explicit GPU
resources588,644,824bytes under896MiB. PRE,atmosphere,water full7,492,608-pixel
RGBA16F and D32 gates are exact0; POST colour is exact on frozen667,324 ROI,
with full read-only depth0. Inferred mask/domain and nonfinite errors are0.
PBR25328 is omitted only under the prior disjoint-ROI proof, so this is not
whole-frame POST equality. Stencil0/2 is inferred from capture, not native actual
S8 byte export. Full native depth snapshot after PRE and colour snapshot after
atmosphere preserve actual refraction sampling. This output qualification bounds
the previously provisional initial resource/shadow snapshots for these gates,
not universal resource-generation provenance or a GPU1 exact-colour claim.

The API1/GPU1 failure is retained, no tolerance is introduced and no later-stage
GPU1 result is invented. This old69745 baseline does not establish current69777
full residual cause, successful owner repair, dynamic flicker attribution or
performance. Next evaluate a narrow production737 correction and actual full-
colour implications while preserving source eligibility, noncontact/opaque/depth/
stencil and all prior failures. Root owns production changes; this checkpoint
performs only the five canonical docs/index updates, with final commit held until
root's final-result handoff. PPD733/735/736/737 stay open; no app action or push.

## Current-logic old-input RGB contribution and737 implementation attempt

Private `probe/current-fog-control/run-01/` result/runner receipt independently
verify two sequential full-native chains from the same before-sign colour/depth
and stencil0: production current48e/71d versus source-fog-selector175d. The old
69745 geometry/material/textures/real nonzero fog environment are retained with
11fresh typed current payloads (Shiny400B,environment352B,water528B). This is a
counterfactual current-logic render of old inputs, not an actual69777 live frame.
API1/GPU0 exits0/4.142s,8commands/12draws,588,650,664peak explicit GPU bytes.

| Stage | Full-native RGB pixels changed | Frozen667,324-ROI changed | Maximum RGB difference |
| --- | ---: | ---: | ---: |
| Pre-alpha |318,481/7,492,608 |316,288 |.0078125 |
| Atmosphere |318,481/7,492,608 |316,288 |.0078125 |
| Water |423,267/7,492,608 |398,277 |.0048828125 |
| Post-alpha |Not qualified outside ROI |491,617 |.0107421875 |

Every stage has exact0D32/S8 differences across all7,492,608 native pixels,
0nonfinite and0read-only-stage errors. Alpha differences are0 within each reported
colour domain: full-native PRE/atmosphere/water and frozenROI-only POST. POST
colour remains ROI only because omittedPBR25328 is spatially disjoint there. Each chain derives
its own post-pre depth snapshot and post-atmosphere refraction colour copy. RGB
differences are measured output, not a correctness/improvement/zero-edge oracle.
This proves the fog selector contributes to final colour on retained inputs,
without claiming the entire current69777 residual/owner Temporal flicker is fixed.

Compiler/source controls are preserved: initial private compile build01 changed
20/307AIR modules even with unmodified source and was held CPU-only. Build02
retains original `almetal_builtin.metal` basename/production flags and compiles
unmodified48e byte-for-byte to production71d. The selector library is
`175d552758a470db07a7a68e8d4bbdb435de428b16e91f4033cda0558d2a29f9`.
Required replay shiny/flat-water/atmosphere/underwater modules are byte-identical
between production/control; changed alpha entry and full source diff are retained
in module/variant identity receipts. No compiler mismatch is silently accepted as
a baseline. Preparation failures and prior b849 baseline validation scopes stay.

After737 registration, root applies the narrow shared helper/four-caller change
in production working source, SHA256
`17bbed935d17142d88e54cc37a497befa55d1451a65ec2ead5d0ce3f4c5578ab`.
Fullbright, simple, legacy material and PBR alpha fog consume the already-retained
authored water side when its source flag is enabled; disabled flag retains the
legacy eye-plane path. There is no ABI, atmosphere, depth/stencil or clip-policy
change. New permanent fixture and CMake selection are added by their owners.
Independent CPU-ray/fog fixture against old71d is root-observed red: contact RGB
.025513 exceeds predeclared5e-5, with depth/stencil0; separate49,920positive
controls pass API1/GPU1. Final test receipt paths, repaired green, source commit,
canonical build/static checks and owner result are forthcoming; no success for
those pending steps is inferred. This documentation update runs no source build,
GPU or app action and holds its final commit for root's qualified source/results.
PPD733/735/736/737 remain open;69777 is incomplete/not full-fix accepted and all
failed/reverted history remains. No push, closure, appearance or performance claim.

## Source60f build, retained regression failure and3867 fixture correction

Production repair commit is `60f35f93b79e26207179cf51998d7adf611c737c`, indra
`1bd40ac48134e3c69a0aab322f1fece005582e8e`, unchanged selector library175d.
Private production-build-01 exits2 before compilation: default profile has no
configured directory. Retained production-build-02 explicitly sets AL_METAL_MODE=
tests and builds alchemy-bin/almetal_tests via canonical build.sh, exit0/45.917s.
Production-verify01 exits0/29.913s on69782, executable
`24ee38d6d68a337855fe30e81eeedf5c757acbafc4c95a00a40a55782d4a22ea`,
metallib175d. This historical app identity is not silently assigned to later builds.

New production-tests-01 permanent regression is **failed**, exit42/1.266s:
first below/post/camera0/phase0/fullbright/source-enabled case has223D32 bit
reference mismatches. RGB maximum1.546e-7 passes unchanged5e-5; stencil/nonfinite0.
Selected follow-on gates stop. The original standalone old71d red reached contact
RGB.025512985>5e-5 with depth/stencil0, and separate49,920neutral/opaque/unselected-
source controls pass API1/GPU1; direct logs are under
`permanent-regression-red-01/run-continuity-api1-gpu1` and
`permanent-regression-red-01/run-controls-api1-gpu1`. Do not reinterpret this new depth
failure as a proved production737 depth regression or silently skip it.

Independent `source-audit/canonical-depth-cpu-01/diagnosis-receipt.json` reproduces
exactly223 interior failures using rounded-versus-FMA CPU arithmetic. Under
production-O3/ffp-contractfast the scalar checker contracts an addition into FMA,
while vector seed arithmetic stays separate despite the local pragma. Root's
**test-only** follow-up `3867e6feea647eed0003bdf77f5b436e3392b0d3`, indra
`d87cd79c3fd57c951e01a85609e3a82e40ba0e39`, materializes three volatile float
roundings in that test helper. RGB/ray oracle, exact D32 gate, geometry and renderer
remain unchanged. Canonical-flag CPU compile and all3cameras×2jitter seed/check
comparisons pass0; the original failed GPU run remains retained. Production
shader source17bbed/library175d is unchanged by3867.

Canonical production-build-03 on3867 exits0/40.826s. Separate existing GPU checks
production-tests-independent-01 on60f/175d pass API1/GPU1: contact composition
697,308assertions/3cases/55.797s and world alpha families36,426/1/17.146s.
These are useful independent coverage, not a substitute for the rebuilt new
regression or pending full-water result. Final new regression/full-water/static
candidate qualification is pending; packaging remains HOLD.

Private staging-script read-only review finds no concrete blocker after pins move
to3867/d87: source/MSL/library/version/buildcache/clean-indra checks, explicit
successful build+tests and hashed logs, a never-existing parent copy,346ARM64/
OpenHT archive hash/ad-hoc-no-TeamID and matching symbol UUID/immutable main+lib
checks are present. Review executes no helper and reads no app bundle. Staging
success is not claimed before root releases it after completed test gates.

All observations retain PPD733/735/736/737 open and the independent distinction
between raw737 stability, old-input final-RGB contribution and unproved actual
owner residual/extra Temporal attribution.69777 remains incomplete/not accepted
as full visual fix. No app action, new GPU/build by docs agent, push, closure or
performance claim. Final docs commit remains held for root's results/package.

## Final3867 qualification and narrow737 candidate69783

Final source is `3867e6feea647eed0003bdf77f5b436e3392b0d3`, indra
`d87cd79c3fd57c951e01a85609e3a82e40ba0e39`, shader175d unchanged after the
fixture-only rounding correction. Initial doctor exits0 on M1Max/macOS27.2.1/
Xcode27.2 with the same known warnings. Canonical build03 exit0/40.826s and
all retained failures remain as above; no new renderer/oracle threshold change.

Final `production-tests-02/` receipts/logs pin executable
`407c20a0b31ada3024e2f62b55c7a136d1f2d4792d9d9c88912c0a804ef3cb1f`:

- New permanent alpha-contact-fog regression passes234,341assertions/2cases,
  API1/GPU1, exit0/.29513s.
- Underwater regression passes57,766,626assertions/18cases, API1/GPU0,
  exit0/61.627s. This does not claim full-water GPU1 validation.
- Prior60f/175d contact697,308/3/API1+GPU1/55.797s and world36,426/1/API1+GPU1/
  17.146s remain separately source/executable-pinned; they are not described as
  reruns on final407c. Original GPU1 baseline five-half-component failure, first
  permanent223-D32 fixture failure and exact FMA diagnosis/correction remain.

Narrow numerical737 candidate is
`/Users/dekstroza/Alchemy-candidates/issue-26-water-contact-fog-26.4.0.69783-3867e6feea/Alchemy Underwater Temporal Review.app`.
Version26.4.0.69783, main executable SHA256
`d57ac1d1c7d799d14e21119de71a56bbd3087845760a8482cbcacfa1191e2a77`,
metallib `175d552758a470db07a7a68e8d4bbdb435de428b16e91f4033cda0558d2a29f9`.
Static staging verifies346ARM64 slices/0invalid, exact embedded3867/version,
sole OpenHTJ2K archive hash/import receipt and strict ad-hoc/no-TeamID integrity.
spctl local policy assessment exits3/rejected, retained without override; no
DeveloperID/notarization or invented runtime decoder proof. Main/dSYM ARM64 UUID
`4BF7744C-C8B0-37F1-9FE0-7A6D6FD96616` matches. Candidate-parent symbols contain
1,759,452,404-byte DWARF SHA256
`42e78665412e00cd818249645c5b966e8cd9a93dc03c5811728271cef05f8b09`;
finalized staging receipt retains commands, manifests and immutable copy identities.
No old candidate/source app bundle is mutated by staging.

At this checkpoint symbols/static staging and source-ready candidate delivery are
complete; owner review/result remain pending. The app has not been launched; actual runtime decoder,
new current69783 frame and full residual rectangle/Temporal acceptance are not
observed. Describe this delivery as a confirmed numerical737 improvement with
bounded old-input colour contribution, not a claim that the whole shared artifact
or extra owner Temporal flicker is repaired. Keep733/735/736/737 open, all failed
owner attempts and cross-viewer comparison limits retained. No push, closure,
performance claim or app action follows from these checks. Final owner-ready
disposition and commit are recorded below.

Final candidate-parent DELIVERY SHA256
`8cb65c1db6b1cc3f95cff58862779d0930eb33b819cd34781f9f6bb704f102fa`
records ready_for_owner/owner_verification pending/withdrawn false. PPD737 is
ready_for_owner with numerical repair implemented/qualified, not closed.733/735/
736 remain open with all failed owner histories. Root's independent finalized
staging/symbol review agrees with the exact source/app/library identities above.

Next owner review uses exact69783 at a fixed environment in Standard, Linear,
Spatial, Temporal and Aurora, while stationary, turning, stopping and above water.
A faint real20/255-alpha material outline may remain; compare abrupt stripes,
holes and unstable colour against the actual controls, without inventing a zero-
edge correctness oracle or promising whole-artifact/Temporal acceptance. No app
launch/runtime decoder/result is observed and no push is authorized.

Final five-doc checks regenerate592 unresolved records, validate51 required
harness files and pass whitespace checks with CURRENT160/WORK180. Commit only
the register, CURRENT, issue26 task, maintenance WORK and generated index; app
source stays3867/indrad87 rather than the later documentation-only HEAD. This
update performs no source/GPU/build/app action and closes no defect.

## Owner69783 partial acceptance and remaining Temporal flicker

Before any further repair, retain the new owner feedback: non-Temporal rendering
in this scene is accepted as imperfect but substantially improved; Temporal-family
choices still flicker and the owner is unsure whether that can be solved. The
comparison with other viewers is the owner's subjective visual judgment, not a
quantified comparative quality/FPS or performance measurement. This is not
all-mode or whole-issue acceptance and does not erase the earlier failed candidates.

Owner supplies a Desktop screen recording timestamped15:18:08, says the viewer
remains open and explicitly invites observation. Private intake is being prepared
under `artifacts/metal/issue-26-underwater/owner-69783-temporal-flicker-20261201/`.
Root owns runtime/source/library join and authorized live read-only observation;
a separate agent owns recording analysis. At this checkpoint the new PID/loaded
library, raw video/hash/metadata and independent observations are not yet joined.
Do not treat the recording's existence or stills as independent dynamic-flicker
measurement before that analysis, or ask the owner to reconfirm the invitation.

Scoped interim status:733 stays investigating, with latest whole-scope owner
verification pending because non-Temporal controls are accepted but Temporal
flicker remains.737 numerical corrective tests/delivery remain qualified; owner
non-Temporal acceptance is recorded while ready_for_owner/pending awaits runtime
join and scoped disposition.735retains failed-repair/control/rollback/causal
history, not retroactive success or automatic erasure;736capture freeze stays
open, since an open current viewer is not a capture/resume retest. No new defect
ID is allocated for the same remaining733symptom. No push or all-mode closure.

Next isolate the remaining Temporal input/reconstruction/history contribution
from actual video/frame/control evidence while preserving accepted non-Temporal
scene controls. Do not infer either unfixability or successful Temporal repair,
and do not use subjective comparison as a measured claim. This docs update does
no source/GPU/UI/app action and holds its final commit for root's runtime/video
observations and raw intake hash.

## Supplied active Temporal75 capture and scoped737 verification

Owner provides an explicit existing capture path collected through another chat.
Root does not perform a replacement recording/capture; setup delay is not presented
as successful root collection. No further viewer action is needed to analyze this
supplied data. Private capture-receipt.json/HANDOFF.txt are under
`artifacts/metal/issue-26-underwater/metal75-temporal-flicker-20261201T154833Z/`.
The receipt pins69783/PID14495, source3867, exact executable d57ac and candidate
path.15:48:32runtime log verifies active MetalFX Temporal;15:44:48startup/pixel
logs identify sole OpenHTJ2K0.27.0 decoding. The OpenJPEG runtime string is not a
pixel-decoder fallback. This capture identity is not silently assigned to the
separate earlier15:18recording/session, whose intake/hash remains separate.

Collector command uses gpucapture on boundary3/CAMetalLayer/ALMetalOverlayView,
count3, exit0/10.634s; trace size is6,254,676,456bytes. It reports3CAMetalDrawable,
but metadata `DYCaptureEngine.captured_frames_count=1` and replay unverified.
Do not call this three independently verified replayable frames or infer valid
pre-capture MetalFX history. Three recorded setter sequences are also not by
themselves such replay verification. The collector exposes no explicit history
capture option. Continued post-capture logs show3300/3400reconstruction counters,
not3,000additional frames, a UI responsiveness test or repair of prior736.

CPU-only `analysis-cpu/resource-catalog/` directly joins captured library
F63C26608AD230E6,2,893,685bytes, SHA256
`175d552758a470db07a7a68e8d4bbdb435de428b16e91f4033cda0558d2a29f9`.
Five recorded library objects reference those bytes. The capture is mixed storage:
large materialized flat snapshots plus xdic index/small compressed store metadata.
Missing flat descriptors require the native-proven hash(name→file index) and
recognized1internal/2external flags; old direct read_flat stays unchanged. No
positional zip, synthetic resource data or mutable trace rewrite is used.

`active-metalfx-resource-join.json` cross-references actual typed MetalFX setters
with actual texture descriptors. Active colour is0x762105f700 (base-light HDR
allocation), depth0x761f5d2a80, motion0x761f789e00 and reactive0x761f5d3c00, all
2592×1626; output0x76145f8780 is3456×2168. Both ratios are exactly.75, now
independently confirming active75% rather than relying only on owner wording.
This supersedes earlier Aurora collection assumptions. Exposure-hint objects are
1×1 and differ by sequence; their values are not proved by these descriptors.
A second allocated HDR output/main.screen colour
is not misidentified as active input/output. Explicitly labeled SSR histories do
not establish absence or validity of opaque native MetalFX internal history.
Resource catalogs decode755functions/64render PSOs/580textures/225views with0
errors across114,653device+5,504delta+124,936capture records. These describe
objects/functions/allocations, not rendered pixel contents or a complete system
MetalFX compute graph. Motion0x75eadc5800 is contact fragment,0x75eadaa400 ordinary;
0x761cc4b000 is fullscreen WATER haze, not atmospheric haze. Other agents own
actual draw/constant/frame/history attribution; no cause is inferred from labels.

With actual executable/source/decoder/shader joined,737 is verified narrowly for
the independent frozen-source fog numerical contract and owner-accepted non-
Temporal69783 rendering in this scene. Corrective tests and all failed attempts
remain retained. This is not acceptance of remaining Temporal flicker, complete
rectangle removal, a quantified comparison or push authorization.733remains
investigating/latest partial ownerpending;735failed-repair history and736earlier
capture freeze remain open. No owner reconfirmation is requested.

Next analyze actual pre-reconstruction colour/depth/motion/reactive/exposure and
MetalFX/history/output evidence from this trace to locate the first bad producer,
without another collection or speculative source repair. Hold final five-doc
commit for root's analysis outcome. This update performs only CPU evidence reads
and private catalogs/canonical docs, with no UI/GPU/replay/build/source/app action.


## Replay/export limit and requested another-AI handoff

Owner now requests a complete copy/paste handoff for another AI and stops GPU
investigation. Xcode actually opens the supplied trace and starts replay; this
supersedes the earlier not-opened checkpoint, without qualifying completed pixel
replay or three independently replayable frames/history. Selected phase2 RGB draw
API67361 binds texture0 `0x76145f8780` (MetalFX HDR output3456×2168) and texture1
`0x762105f700` (original scene HDR2592×1626). Resource grids remain disabled or
spinning. Two KTX save attempts produce no files: no rendered-pixel comparison,
flicker cause, successful extraction or renderer fix is claimed. No new capture
is collected. `gpudebug --list-sessions` reports none and no CLI replay starts;
that result does not mean Xcode has not opened/replayed the trace.

Private trace-parent `replay-stall-sample.txt`, `xcode-stall-sample.txt` and
`replay-stall-log.txt` are retained. The16:38:26 samples show ReplayService loader
workers idle on semaphores, Xcode's main thread idle in AppKit and canvas threads
waiting in nextDrawable. The lone shader-compiling log at16:37:41.779 has no error
or completed result. This does not prove active GPU hang, viewer fault, memory
cause or recurrence/repair of the older736 viewer freeze. Do not invent a tooling
root cause from these waits. Xcode is left open with replay unchanged; this final
documentation work performs no app/UI/GPU/replay/build/source action.

Next AI should preserve the current accepted69783/source3867/d87/175d baseline,
private evidence and owner session. Obtain actual source HDR, water coverage/mask,
reactive, motion and MetalFX output pixels for each of the3recorded phases, at the
proved input/output extents, and qualify available replay/history. Locate the
first incorrect colour/input/output before a behavioral repair. CPU bindings,
shader identities and selected textures already qualify the actual75% path; they
do not replace pixel evidence. Do not begin another speculative renderer change
or silently reinterpret3drawables as3verified replay frames.

PPD733 remains investigating with owner-reported Temporal flicker. PPD737 is
verified only for its independent numerical fog repair and accepted non-Temporal
scene appearance. PPD735 failed-repair/control history and736 previous capture
freeze remain open; all failed fixture/build/parser/candidate observations remain
retained. Non-Temporal subjective comparison is not a measured quality/FPS claim.
No whole-issue closure, further owner reconfirmation, source repair or push is
inferred. The final coherent local commit changes only the five owned canonical
documentation/index paths after index, harness and whitespace checks.


## Owner reboot/reload resumes existing-trace inspection

Owner rebooted, reloaded the existing trace and resumed the last attempt. This
supersedes the prior stop/handoff intent without erasing its failed exports and
sample history. Root uses Xcode UI only; no new capture, CLI GPU session or source
mutation is performed. Performance now populates96.58ms replay cost, not live
viewer FPS. At phase2 RGB draw API67361 the original texture and RGB composite
actually display after double-clicking original. This supersedes the earlier
spinning-grid observation for that selection, without qualifying a numeric pixel
comparison, all3phases/history or any flicker cause.

KTX Save still remains disabled despite33.7MB reported file size, native path and
simple filename. EXR is attempted too, but no export or actual pixel comparison
is available yet. Mac is now locked; root has an async unlock request pending and
performs no further CUA while awaiting return of control. New private restart-
analysis pixel comparison is planned, not complete. Do not reuse the earlier
samples to attribute the current tooling state or infer GPU/viewer/memory cause.

Next obtain qualified actual source HDR/water coverage-reactive-motion/MetalFX
pixels across3recorded phases, with metadata1frame/history limits explicit.733
stays open;737 remains narrowly verified and735/736 histories remain intact. No
renderer repair, cause, performance result or push is claimed. This docs update
uses only canonical documentation tools and holds the final commit for root's
actual comparison outcome; no UI/app/GPU/build/source action is performed here.


## Pending-unlock CPU preparation checkpoint

Mac remains locked and owner unlock request is pending. No further CUA, CLI
replay, new capture or renderer mutation occurs. Root verifies the private export
folder writable by uid501/mode700 with5514GiB free; this does not support a disk-
permission/full-disk explanation for disabled Save. No actual KTX/PNG export or
pixel comparison exists, and the current tooling cause remains unknown.

Private trace-parent `restart-analysis/compare_exports.py`, `prepared-01/` and
`checkpoint.json` are ready. The source-selected common contact domain has220,240
native input samples after a one-pixel outer-boundary inset, no diagonal inset.
Self-test03 passes KTX endian/half parsing, all PNG8/16 row filters and explicit
orientation/jitter/extent mapping. Initial self-test01's synthetic square below
64samples remains failed history; the synthetic square changes, not that minimum.
No test operates on actual exported pixels or proves incident cause. The eventual
manifest requires like encodings/precision, explicit native/flip_y orientation,
input2592×1626/output3456×2168 and identified captured group. One group supports
spatial comparison only; cross-phase interpretation needs at least two groups.

Private `analysis-cpu/opaque-control/control-candidate.json` records a conditional
208-inset-sample geometric control. Actual selected front-facing primitive/MVP,
position/index/vertex-colour ranges are stable across3groups; the rectangle is
away from contact and nearer captured canonicalH20 by>.001294reverse-Z. This is
not a proved opaque control: PBR alpha-mask flag/cutoff.5 remains, sampled texture
alpha and immutable opaque depth/actual water coverage are unqualified. Comparator
execution stays HOLD until those visibility gates and actual exports qualify; do
not label masked holes as solid control or infer opacity from RGB. No texture-
decoder expansion or GPU experiment follows from this bounded CPU preparation.

Owner resumption remains active; save this coherent local canonical checkpoint
while awaiting unlock, without marking the task paused/complete. Next qualify
actual source HDR, water mask/reactive/motion and MetalFX output across recorded
phases, then find earliest incorrect producer/output before repair.733 remains
open,737 narrowly verified,735/736 retained; no performance/cause/fix/push claim.


## Existing-trace CLI export succeeds; bounded pixel conclusion

The CLI workaround succeeds after the locked-Mac Xcode Save limitation. Private
`restart-analysis/cli-replay-01/` startup/export receipts show own session13 ready
and6RGB8/GenericRGB original/MetalFX PNGs fetched at the three selected RGB draws.
Session13 subsequently idle-expires and is verified absent. A second own session16
in `cli-replay-02/` exports18stage/mask PNGs in7.866s/exit0; cleanup receipt records
session16 termination0. No other replay or UI is changed, no new capture is made
and source3867/d87/175d remains unchanged. This supersedes previous no-export
checkpoints without erasing their disabled-Save/EXR/sample evidence.96.58ms remains
replay cost, not a live viewer FPS measurement.

Readiness's actual `actual-png-comparison-01/report.json` and
`actual-stage-comparison-02/report.json` retain input hashes, native orientation,
220,240 common source-selected contact samples and code-value-only analysis.
Original contact means are.312832/.316297/.314853. These three snapshots do not
show a whole-contact uniform brightness pulse; local variation is upstream.
For phase1→2/2→3,32input-pixel-tile RMS grows from haze.002318/.002330 to atmosphere
.005389/.004423, water.047112/.043603 and final original.044245/.040951. The water
stage carries the larger source change; a smaller broad atmosphere darkening is
also observed and remains unexplained. This does not classify changing waves,
refraction or jitter aliasing as normal versus defective, or explain owner-visible
Temporal flicker. No exposure/opaque-control normalization is claimed: the208-
sample masked geometry control remains conditional and is not used to normalize
primary metrics. The prior prepared strict comparator and its requirements are
retained; these raw-code-value reports have explicit narrower interpretation.

Actual coverage and reactive PNGs agree at every contact ROI point in each phase.
About99.5% of samples are255, with zeros confined to upper-boundary bands y672–695;
there are no observed interior rejection stripes in this domain. This qualifies
these exported masks, not every native resource/history decision. Native MetalFX
output PNGs and later composite PNGs for all3selected phases are byte-identical:
SHA256 `6f4a9a8b4b337475a3e8b7836eba923529fea5e8052c91cfd8773a34f11421b0`.
The original PNGs differ. Output/history/replay generation is not independently
qualified, so the frozen output is a replay-evidence limitation, not proof the
live viewer freezes output or MetalFX skips encoding. CLI API33595 formats
`encodeToCommandBuffer:(unresolved)`; that formatter text alone proves neither
missing encoding nor its success. Metadata1frame versus3reported drawables and
pre-capture history limits remain explicit.

`actual-stage-comparison-02/contact-stages-native-sheet-tagged.png` preserves the
input GenericRGB iCCP and native orientation for inspection. PNG RGB8/gray8 values
can clip/convert HDR; no native-linear radiance or measured quality/FPS conclusion
is inferred. [Official Apple capture guidance](https://developer.apple.com/documentation/xcode/capturing-a-metal-workload-in-xcode)
describes including MetalFX temporal scaler history to improve replay quality,
with slower capture; absence of that setting is not a proved cause
of this export behavior or owner symptom. Source `almetal_builtin.metal` atmosphere
fragment still reconstructs eye position from D32 and selects above water with a
strict plane dot>0. That is a possible coplanar consumer to qualify independently,
not an actual pixel-level precision/discard proof or a contradiction of737's
separate frozen-alpha-fog repair.

Both source contributions are observed; remaining displayed-flicker mechanism is
unproved. No behavioral change is justified by present evidence. If future work
resumes, obtain native HDR input and event/history-qualified output generations,
then prove actual atmosphere D32 reconstruction/classification at the same pixels
and the water contribution before repair. Preserve accepted non-Temporal scene
controls and source3867/d87/175d;733remains open,737narrowly verified and735/736
histories retained. No new capture/rebuild/owner request/source fix/push follows.
Final local five-doc index/harness/whitespace checks save this coherent conclusion.


## Owner-approved publication checkpoint and open issue 43

Root's duplicate checks find only issue 26 for the implemented scope and no
existing matching residual issue. Root creates [issue 43](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/43),
which remains open for waterline artifacts and underwater Temporal/Aurora flicker.
The owner explicitly authorizes pushing the existing issue branch, merging the
implemented source and closing issue 26 as implemented. That accepts the feature
and non-Temporal 69783 rendering; it does not accept a repair of the remaining
flicker. PPD-733 remains investigating with owner verification pending. PPD-737
is narrowly verified; PPD-735 failed-repair history and PPD-736 freeze remain open.

At the pre-publication snapshot HEAD 9cbf2eb556, origin/main is
1c9976b6773ffc5609ef8bb95ac23197d68806a2, an ancestor with 53 branch commits ahead.
Reuse `codex/issue-26-underwater-temporal`; no new default-branch worktree or
renderer change is needed. The tested application still pins source
3867e6feea647eed0003bdf77f5b436e3392b0d3, indra
d87cd79c3fd57c951e01a85609e3a82e40ba0e39 and shader 175d. Later documentation
commits do not change that renderer identity. Independent source and retained-test
cleanup reviews find no publication blockers, new debug dumps, dormant failed
experiment arms or weakened retained thresholds. No fresh build or GPU result is
invented by this documentation checkpoint.

Push approval is now granted for the implemented source, superseding historical
no-push decisions prospectively. Root still must publish the scoped PR, verify its
checks and approved scope, merge it and close issue 26; none of those actions is
reported complete here. Preserve issue 43 as open and link it from the PR/closure.
The [follow-up ledger](issue-43-underwater-temporal-flicker.md) points directly to
the actual exports, replay/history limits and native HDR / atmosphere D32 proof
needed before another repair. No quality/performance claim or speculative fix is
added. Only canonical documentation/index paths change in this checkpoint.


## Observed publication receipt — 2026-12-01

Root pushes the retained issue branch and merges [PR 44](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/44)
using the expected approved-head guard for f3a13e4b1c352cee482c40386505b5b89648e550.
The actual main merge is 857d8541a28981b6954991fa6da2e1a0bad8b75f.
The API verifies issue 26 closed/completed at 19:27:30 UTC and issue 43 open.
This executes the owner's explicit implemented-feature publication authorization;
it does not close PPD-733 or accept a remaining-flicker repair. The renderer's
indra tree d87 is unchanged, as are PPD-737's narrow acceptance and PPD-735/736 histories.

Hosted CI was queued/in progress when merged. The branch had no protection rules
or required gates; do not report hosted CI success. Previously executed local
checks and all failed observations retain their exact recorded source/scope.
The earlier pending-publication checkpoints above remain historical facts.
This small documentation receipt is prepared locally for root's separate scoped
publication; it changes no renderer source and performs no additional issue
closure, GitHub action, push, build or GPU collection. Future residual work stays
under open issue 43 with native HDR/event-history/output and atmosphere D32 proof.


## Final owner cleanup receipt

The owner explicitly ends this session's remaining assignments. PPD-733 is
parked/deferred under open issue 43 with no automatic resumption. PPD-732 preflight,
PPD-734 abandoned fixture, PPD-735 failed-attempt disposition and PPD-736 earlier
capture freeze are dismissed without a repair claim; their original failures and
owner histories remain intact. The obsolete PPD-731 test follow-up is dismissed
too, retaining the existing corrected M1 log (6 cases / 35,118,333 assertions,
API/GPU validation enabled) without inventing owner verification passed or another
owner QA request.
PPD-737 is unchanged. Xcode Insights suspicions and tooling problems are discarded
as follow-ups; private triage found no proved invalid binding and API 105 performs
a useful stencil clear. No new PPD or future task is created. CI runs automatically
without agent monitoring. SESSION COMPLETE applies only here, preserving other
repository issues. Source and already-merged improvements remain unchanged.
