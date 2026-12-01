# Issue26 — underwater temporal reconstruction

Issue: https://github.com/levdarkheart-lgtm/AlchemyFork/issues/26
Base: current origin/main `1c9976b6773ffc5609ef8bb95ac23197d68806a2`.
Branch: `codex/issue-26-underwater-temporal`, isolated sibling worktree.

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
  object breakup/flicker; add the missing producer case and repair before retest.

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

Withdraw failed69757 and restore8100 viewer/test inputs. Owner is updating Xcode.
Prepare one complete-display capture of the actual affected object and matched
working69745 Standard control; identify actual material/pass and first incorrect
attachment before another fix. Preserve current owner session and private evidence.
Issue26/PPD733/735 remain open; no publication from partial support acceptance.

## Water-exclusion counterexample and local repair

Actual0138 GPU fixture isolates a textureless invisible rectangle (stencil only)
over a farther wall, with cameraZ18/waterZ20 and translatedXY. Minus1mm excludes
all13,690interior pixels; exactplane incorrectly excludes0/13,684 with independent
undistorted-RGB error0.671344. API/GPU validation enabled; original static and
jitter-cycle red logs retained. This avoids opaque/water coplanar depth contention.
It proves an exclusion-producer defect; actual owner underside material is unknown.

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

Restore all8production/dependent-test paths to8100, including the initial6
underwater cases. Entire indra tree must equal original69745 source d2363c26ae;
retain failed attempt/fixtures in Git. No new build/test pass is inferred from
restoration. DirectM is algebraically valid, but float-baked vertices and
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
