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
https://github.com/levdarkheart-lgtm/AlchemyFork/actions/runs/50476185651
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
