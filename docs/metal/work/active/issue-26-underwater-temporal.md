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
separate worktree. Independent read-only audits cover underwater native
shader/input semantics and GPU regression design before test ownership is assigned.

- doing: Trace current underwater haze/surface/refraction/alpha order, depth,
  exposure, copied raster jitter and motion/reactivity producers.
- doing: Add submission-owned medium identity so entering/leaving water resets
  history without advancing state for an abandoned world.
- todo: Enable only the proven underwater path, with actual water input coverage
  and conservative protection for animated/refracted surfaces.
- todo: Actual-body admission and physical-GPU regression checks: all MetalFX
  scales, Aurora, stationary/move/stop, water crossings, alpha/animated geometry,
  haze/refraction and cancellation/recovery. Preserve meaningful failing controls.
- todo: Canonical Release build, affected CPU/API/GPU tests, strict owned-source
  audit, ARM64/OpenHTJ2K/signature/symbol checks, harness and independent review.
- todo: Stage a new source-pinned local owner-test candidate and concise morning
  test steps. In-world appearance and issue closure remain owner verification.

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

The initial combined viewer/test build was deliberately interrupted130 after
1416/1810steps to finish the GPU test target first; existing fresh objects were
retained. Test-target rebuild/link passes, viewer build resumes independently.
Twelve affected existing native renderer suites and the accepted native G-buffer
control are running; no timing collected here is a performance claim.

## Next action

Complete the producer/consumer audit and implement the bounded integration;
run native fixtures and prepare the exact candidate. Build/test results do not
close issue26 or establish whole-product production readiness.
