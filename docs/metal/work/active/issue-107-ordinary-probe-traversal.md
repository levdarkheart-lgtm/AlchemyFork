# Issue107 — ordinary opaque probe traversal

[Issue107](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/107) follows the
owner's authorization to try the probe-path optimization and compare it through
Develop → Render Tests → Frame Profile. This is a bounded enhancement; no defect
or FPS saving is invented from the existence of a generic path.

## Baseline and retained work

New checkout `codex/issue-107-opaque-probes` was created from fetched
`origin/main` d5a564a46b6f9604bdc114f63d571c3d58ae8a1e, then fast-forwarded to
Issue106's b20ec86d7a68660f1367c0a8b86c2d041a8bc195. This preserves accepted104
and in-flight106 in both experiment arms, plus the retained diagnosis. Those
checkouts/apps remain unchanged. No main merge or code publication is authorized.

The original main69883 completed Xcode diagnosis identifies base-probe evaluation
as the largest base-shader hotspot. The owner-triggered native profiles compare
earlier69878 with69894: combined fragment median25.859→25.124ms, with adverse and
variable other stages. Packaged shaders/profile implementation are identical.
This compares complete builds, not a single repair or matched sustained FPS.
Private raw evidence and a qualified comparison are retained under the main
checkout's ignored `artifacts/metal/issue-106-live-comparison-20261212/`.

## Selected experiment

The ordinary prepared entry calls generic probe traversal even for an exact
published packet certified as all automatic spheres. Existing accepted opaque
specialization is selected on the SSR-tile path. Add an optional ordinary prepared
companion only for the ordinary main owner and certified packet. Explicitly retain
generic tap arithmetic (`AutomaticTapMath=false`), accepted order/caps/weights,
packed SH, parallax and all actual probe contributions. Preserve the existing
SSR/probe-tile, hero, water, forward and uncertified/missing-PSO paths.

A local nonpersistent/default-OFF `RenderMetalAutomaticOpaqueProbeSpheres`
control is exposed next to Frame Profile. The scene flag is latched with the
existing exact main-view diagnostic predicate. A distinct companion fragment
name attests effective selection in the profile; requested state is separately
recorded in context. This selector/menu and any experiment-only paths require
cleanup before a final publication decision. The owner has authorized preparing
the experiment, not accepting or publishing it.

## Evidence and qualification plan

- First use private captured-input controls to distinguish traversal versus tap
  sensitivity. The reusable typed frozen fixture is an older2592×1626 captured
  workload, adapted to ordinary SSR-OFF lighting; it is not the current3456×2168
  owner frame. Diagnostic ablations deliberately change output and cannot qualify
  a production candidate. Preserve originals and compiler/intervention limits.
- Require exact stored native HDR/depth/stencil and applicable attachment parity
  for ordinary prepared OFF/ON using identical masks/resources, real signed SH
  and radiance, positive independent contribution controls and restored OFF.
  Exercise material/depth modes, caps/neighbors/order, certificate/mixed/manual
  fallback and actual PSO identity. Preserve PPD355's129-pixel water failure and
  Issue101's discarded37-HDR-pixel one-ULP variant. No shared tap-math rewrite.
- Canonical doctor/bootstrap/configure/build and targeted GPU checks, app/source/
  OpenHTJ2K/signature/strict graphics/doc gates. Use provenance-checked shared
  public dependencies; the distinct PFFFT410 uncached-bootstrap blocker remains.
- Owner-assisted same-session alternating OFF/ON Frame Profiles and separate
  capture-free delivery windows. Profile stage elapsed intervals overlap and
  exclude ordinary probes/blits; keep them separate from FPS and shader samples.

Root owns tracked shader/renderer/header/settings/menu/profile/test/ledger edits
and the one canonical build. Independent agents provide read-only source/tests/
measurement review and private frozen-input work; physical GPU work is serialized
against builds and viewer profiling. No performance/owner acceptance is claimed.

## First offline screen

Canonical doctor/bootstrap/configure pass on M1 Max;169 provenance-checked
dependency packages restore from the normal vcpkg cache, including PFFFT.
This does not qualify its unavailable uncached archive. Initial documentation
checks found recovery-file line budgets exceeded; content-preserving compaction
restores the limits and the51-file harness passes. Independent host/control/PSO
and shader/test reviews find no remaining source-level blocker. The radiance
positive control was corrected from fade/weight slot2 to radiance-scale slot1
before any native test run.

Private adapter retains the older2592×1626 captured inputs and adapts the pass
to ordinary SSR-OFF lighting without modifying the originals. Original034fa,
current generic and new traversal paths have exact raw HDR/depth/stencil/lightmap
parity on both20/40-probe retained workloads. Two deliberately image-changing
ablation controls retain finite nonempty changed HDR and restored reference.
One packaged input has75samples per A/B/A phase: original/restored about10.26ms,
walk-kept/taps-stubbed6.430ms, helper-stubbed0.5725ms, and candidate7.296ms.
Three candidate screens report−28.82/−28.90/−29.01% relative to bracket controls.
Compiler interventions are not additive helper self-times. This is isolated
older-input screening, not current-owner-frame replay or viewerFPS. Nominal
thermal state/AC are observed; GPU clock/state is not sampled. Eight subprocesses
exit0 in18.44s; raw scripts/libraries/CSV/hash receipts remain private under
`artifacts/metal/issue-107-opaque-probes-20261212/offline/`. Current-library generic
was checked for exact output but not yet timed separately; a same-library control
will distinguish variant benefit from library/compiler drift. Canonical native
tests/app build and live owner measurement remain pending.

The first canonical build stops at the new late-neighbor fixture: CPU
`ref_neighbor` is a flat4096-int array, while MSL exposes int4 vectors. Three
invalid two-dimensional subscripts are corrected to flat offsets0/63 before any
new native test executes. Original failed `build.log` is retained; no preceding
executable supplies evidence for the failed source. Same-library private A/B/A
then removes the compiler/library-arm confound: generic10.264ms, candidate7.303ms,
restored generic10.264ms, with exact HDR/depth/stencil/lightmap. This remains an
isolated older-input screen. Canonical build resumes in a separate log.
