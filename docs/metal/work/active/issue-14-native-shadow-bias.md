# Issue14 — native shadow bias and filtering qualification

## Assignment and ownership

Owner instruction,2026-12-08: investigate, adapt and qualify upstream
`9efd4c8d061996886c52ac242d785bca26b6e309` and
`65c9493c71cc330953bc99aba5833e85490a9a4d` against current native source.
[GitHub14](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/14) is the existing
intake; its historical69531/f971 baseline is superseded for this work.

- Base: accepted main `2fd91a38f6f0c0ef6a901807ca0b26589a8736c6`.
- Branch/worktree: `codex/issue-14-native-shadow-bias`,
  `/Users/dekstroza/.codex/worktrees/issue-14-native-shadow-bias/Alchemy`.
- Root owns shipping shader, projection producer, settings, shared build wiring,
  documentation and integration. Three parallel audits are read-only initially.
- Preserve accepted PR27 legacy hair normals, PR54 finite projections and PR87
  terrain readiness, all shadow tiers/resolutions/budgets and other features.
- Deliver a separate source-pinned review app with rendered evidence and bounded
  baseline/candidate/restored GPU costs. No push, main merge or release is selected;
  owner acceptance remains a later boundary. Existing installed viewer/settings,
  dirty initial checkout and other tasks' worktrees remain untouched.

## Acceptance and sequence

1. Trace complete upstream shader, projection, setting and rendered-test changes;
   inventory current producer/consumer contracts and already-retained work.
2. Before algorithm changes, adapt native rendered counterexamples with independent
   expected lit/shadow regions: smooth-shaded facets, slopes, contact and
   perspective fits. Reuse existing GPU infrastructure. Establish available gain.
3. Implement applicable projection-gradient surface-normal offsets for fixed PCF,
   correct PCSS receiver-plane derivatives/discontinuities, projection clearance
   and default-policy handling without overwriting saved owner settings. Preserve
   the already-centered PCSS gathers. Check both depth conventions and gather order.
4. Qualify affected directional/projector, deferred/forward/probe, legacy/PBR,
   rigged/alpha-mask/terrain consumers and reconstruction modes with actual native
   rendering, independent masks, matched images and retained correctness bounds.
5. After quality passes, run a bounded matched baseline/candidate/restored GPU cost
   comparison at common shadow qualities without concurrent builds or validation.
   Report stage costs, no inferred FPS gain. Reject a failing quality/cost adaptation
   rather than widening scope or tuning one screenshot into apparent success.
6. Native build/app/decoder/signature checks, affected CPU/GPU suites, independent
   review, private evidence receipts and an exact separately named review app.

## Observed intake and PPD-826

- Canonical physical-host doctor exits0: native M1 Max/64GiB, macOS27.2.1/26B131, Xcode27.2/27B52, CMake4.4.4; Apple7 supported. Existing device-property deprecation warnings retained in private doctor log.
- Isolated branch starts clean from accepted main, including merged PR95.
- Both exact upstream commits are present as Git objects; no replacement refs used.
- Issue14 is open. No native baseline failure, corrective result, cost improvement
  or broad feature qualification is established yet. Register confirmed discoveries
  under stable PPD IDs before repair; this enhancement does not invent a defect.
- Private raw evidence belongs under ignored `.cache/issue-14/` or
  `artifacts/metal/`; no account, location, log or capture upload is authorized.

## Current next action

Fresh tests configure exits0 using the exact pinned vcpkg/Dullahan and provenance-checked OpenHTJ2K dependency inputs; no application objects/CMake cache were copied. Native test build is running. Complete rendered fixture and retain baseline controls before editing shipping algorithms.


## Initial source findings

PPD-826 records the missing fixed-PCF map-gradient normal push and still-clamped
PCSS slope. The intended PCSS gather block is already centered; leave that helper
and its independent integer-read regression unchanged. Current producer already
has the upstream near_free formula; only its policy comment is stale. Old/default
bias−0.002 yields0.028 clearance; proposed−0.0005 yields0.022. Upstream sphere tests
still hardcode0.028, so the native adaptation must explicitly test0.022 too.

Deferred light-map and projector consumers already compute marker-guarded geometry
normals but pass shading normals to shadow lookup. Use those guarded values in
these two upstream-equivalent wrappers; retain shading-normal facing and the
legacy PPD699 branch. Forward PBR's distinct upstream perturbed-normal contract
is not a blanket substitution target. Singular synthetic projection gradients
need a finite zero-push guard, while real projection/finite checks stay unchanged.
