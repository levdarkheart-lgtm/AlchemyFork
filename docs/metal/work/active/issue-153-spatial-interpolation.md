# Issue153 — interpolation at every Spatial scale

Owner requests a separate task after accepted PR152 is merged and released.
Base is current main `99dad9e58b62bbab290140c5baec9efe11ba9ca8`. Root isolated
branch/worktree is `codex/issue-153-spatial-interpolation`; core and GPU-test
agents use separate worktrees from this same main SHA. This is an enhancement;
no new defect ID is invented. Keep source local until owner tests and accepts.

## Preserved baseline

PR152/owner70204 product1821863947: experimental Advanced Graphics control,
shared committed-mode/device/exact-camera guard, ordinary output for unsupported
modes, accepted UI/FPS/history/cancellation contracts, interpolation defaultOFF
and permanent accepted four-ray SSR. Owner verifies Standard disabled and
Spatial75→Standard responsive/inactive. Main/root synchronized at99dad9e58b,
prospective/actual merge treef43c929ec8afa0c2b2dc44638a46bf82f2a6d7fb; application
inputs equal accepted product1821863947. Broader issue67 qualification stays open.

Owner-authorized Alpha23 publication run50476185651 is in_progress against
immutable99dad9e58b, channel Alchemy Native Preview, publish=true:
https://github.com/levdarkheart-lgtm/ReziumViewer/actions/runs/50476185651
This records dispatch, not completed packaging/publication. Required branch
checks were absent (owner API BranchNotProtected404/appliedrules[]); hosted
documentation/native CI were in_progress with no failures observed at guarded
merge. Local canonical/CPU/API+GPU/app/owner gates passed.

## Design and owned changes

Three explicit75-only gates restrict an otherwise dimension-driven path. Widen
them to Spatial policy while still requiring effective MetalFX Spatial, not
Linear/native fallback. Current code derives motion/depth from actual input
extents, full-resolution colour/UI and output/input motion-vector scale; Spatial
motion is unjittered. History identity already includes mode and dimensions.
No 75%-specific shader math was found. Preserve leases, completion retirement,
mode-change reseeding and generic failure cancellation; add no hot-path counters,
logs, locks, waits or framework/native capability queries.

Core agent owns gates, comments/tooltips and CPU availability/admission fixtures.
GPU agent owns bounded all-ratio/depth/odd-size generation and history controls.
Root reviews/integrates, owns CMake/docs/build/session and final qualification.

## Acceptance

- Spatial50/67/75 permit interpolation only after effective Spatial commits.
- AA-off/Linear/pending/unknown/device-negative remain disabled and real-only.
- Correct input/output vector scaling, actual previous-pose history, zero jitter,
  both depth directions and50→67→75→50 reseeding/retirement.
- Canonical build, focused CPU and actual API/GPU tests; owner camera/UI review
  in each new scale. No FPS gain assumed. Do not push this new feature yet.

Accepted70204 remains open with continuous log watch; do not replace it until
the new review candidate is ready and owner closes the current session. New
review will use a separate named app; preserve the accepted executable.

## Integrated local implementation

Core agent134224c03d is integrated as06f690f367. Every Spatial policy now uses
the same availability, motion preparation and retained-UI predicates; effective
MetalFX and cached exact-camera/device guards remain. Tooltip/reasons/comments
are generalized, with no shader math, jitter, sharpening, AA or history-lifetime
change. Expanded actual-body CPU fixtures pass: admission6cases/4688checks
ASan/UBSan, reconstruction7cases/1012checks ASan/UBSan, packaging/preferences
1383checks. Old99dad9e58b production fails145admissionchecks as expected.

GPU agentd204f8ce3f is integrated as5fffdd6088. New bounded tests cover output
257x145 and actual129x73/172x97/193x109 inputs, input-pixel motion scaling, bothZ,
seed/generate submission, abandonment/reseed and real submitted pose history
50→67→75→50 with exact unchanged G-buffer/depth/stencil. Existing Spatial
presentation sequence uses odd extents. Test source reviewed; native execution
remains pending. These components do not claim display cadence or FPS gain.

Canonical tests-mode build is in progress with Xcode/SDK27.3, explicit sysroot,
tenjobs and new named Alchemy Spatial Interpolation Review app. A new isolated
worktree/build tree reuses an isolated APFS clone of already pinned public
third-party install via AL_VCPKG_INSTALL=OFF; no old CMake/application object
cache is copied. Doctor passes. The app-only build is intentionally interrupted
and resumed with integrated native GPU tests added to the target list; this is
not a hidden compile failure. No tests or qualification are inferred from build
progress. Affected source-extracted gates will also run in canonical CTest.

Hosted documentation/tooling for PR152 has since passed. Its native job and
Alpha23 package/publication remain in_progress at the latest observation. The
source review app70204 remains open with actual continuous log watch. No new
153source push, mode change or viewer replacement is performed.

## Qualified local review70210

Canonical app/native tests build passes at product
`5fffdd60884a5bf4fef5d2b66a3073e9202a9359`; later notes are documentation only.
Executable SHA256 `b217aae5cc31aa77adfe3b97a60918db744b7a6c4b49fcc0f65a9df00825e7b7`.
Builtin metallib SHA256 `677927b0c4c6043115fabf1e5c6e6cec2a67f0b11477cea00922c8eef6995ead`
is byte-identical to accepted70204; source MSL is unchanged. Actual SDK27.3 /
minOS26.0. The accepted70204 executable is preserved unchanged.

Four canonical CTests pass: native graphics preferences, reconstruction
eligibility, interpolation admission and graphics preset roundtrip. Actual
Metal API and GPU validation pass **6 cases /5,632,512 assertions** with filters
`[spatial-interpolation-ratios]`, `[spatial-scale-motion]`, `[spatial-motion]`,
`[frame-interpolator]`, `[resolution-selection][legacy-display]`. This covers
all ratios/bothZ/odd extents/abandon/reseed/history and unchanged real output.
No generated presentation/cadence or FPS-gain claim follows from offscreen tests.

295tooling tests pass(one existing skip); harness51requiredfiles and strict
source3678files/0blocking/0scanerrors pass. App check346ARM64 slices and
`codesign --verify --deep --strict` pass; signature is ad-hoc, not notarization.
No test threshold was weakened and no native compile/GPU failure occurred.

Owner70204 actually quits at10:37:32UTC with Goodbye/stopped and kernel absence;
this is verified before new launch. A provisional private concurrency flag is
corrected: the10:46GPU run happened after that Quit, not alongside the owner
viewer. Accepted run has complete retained log coverage, noERROR/FATAL; asset/
HTTP warnings remain unresolved evidence, not blanket-expected.

70210 is opened after observed Quit with normal saved AlchemyNext profile,
interpolationOFF and last location; no graphics/cache/preset substitution,
Metal capture/validation or diagnostic environment. New byte-zero watcher,
exact writerFD, binary hash, runtime sole OpenHTJ2K0.27.0 and OFF startup override
are verified. World/fullscreen readiness is not inferred solely from launch.
Owner is asked to test50% then67% with FXAA/SMAA enabled, pan/stop and steady
menus/HUD, then return interpolationOFF. New feature acceptance remains pending.
No153branch push/main merge/release; current run and receipts stay private.

## Owner acceptance and scoped main promotion

Owner reports70210 “tested works well” and explicitly authorizes merge to main
and GitHub push. This accepts the new Spatial50/67 support at product
`5fffdd60884a5bf4fef5d2b66a3073e9202a9359`; required local checks above passed.
No further behavior change or repeated owner confirmation is needed. Complete
cleanup/diff review and expected-head/check verification before merging.
Interpolation remains experimental/defaultOFF; broader issue67 cadence/latency
qualification stays separate. This instruction does not request another release.
Current accepted viewer stays open with its actual log watcher.


## Publication record

[PR154](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/154) is the
owner-authorized main promotion record for this accepted scope. The complete
proposed diff passes independent cleanup review: three Spatial admission gates
and explanatory text, with meaningful CPU/GPU regression coverage. There are no
new shaders, scheduling/counter changes or hot-path diagnostics. The final PR
head differs from owner-tested product5fffdd6088 only in documentation; GitHub
records the guarded merge and issue153 closure. Broader issue67 remains open.
The accepted70210 app and active session are retained.
