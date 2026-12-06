# Issue 61 — Display-aware HDR/EDR output

Status: implementation in progress; no EDR display or owner acceptance claimed.

## Baseline and ownership

Owner selects the HDR item in [roadmap 57](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/57):
[issue 61](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/61).
Fresh isolated branch `codex/issue-61-display-edr` starts at exact fetched main
`7101b076afacf38242df26d15cb73d31b70e45ab`, including accepted PR 84. The rejected
issue-58 consumer is not included. Its separate local report uses PPD-793;
reserve a different ID for any newly discovered defect here. This is a new
quality feature; no defect or FPS benefit is invented.

Root owns shader/world/pipeline/LLRender, preferences, build integration and
canonical records. Platform agent owns surface API/implementation and existing
surface tests. UI agent owns UI renderer/retained background and their tests.
Color agent independently audits Apple guidance and owns the new focused EDR
test. No concurrent edits of shared files or build trees. All proposed work stays
local for owner review; no merge or release authorization is inferred.

## Color contract agreed before shader edits

| Boundary | Primaries / transfer / range | Alpha and extent |
| --- | --- | --- |
| Scene and reconstructed HDR | Existing linear sRGB; scene radiance and existing exposure contracts unchanged | Existing glow/coverage contracts; actual world extent |
| EDR display transform | Linear sRGB, SDR reference white 1, finite nonnegative RGB up to current headroom H | Existing source alpha retained; no cutout; actual source extent |
| EDR presentation / retained color | RGBA16Float, same extended-linear sRGB values | Existing intermediate alpha; final drawable forces opaque; format/interpretation/epoch must match |
| Authored UI | Existing display-sRGB colors/textures decoded once at final fragment output for EDR | Existing straight alpha/blend factors and ordered HUD/depth/selection behavior |
| EDR drawable | RGBA16Float + extended-linear sRGB + wantsEDR | Window extent; UI white 1 independent of world exposure |
| SDR route | Existing normalized intermediates, display-sRGB values and BGRA8 drawable | Existing alpha/quality/feature behavior retained |

The EDR shoulder is deliberately distinct from the SDR artistic tone curves.
After the existing static/adapted exposure, let x be the largest finite positive
RGB component. For x≤1 retain the linear RGB; for x>1 map x to
`1 + (H-1) * (1-exp(-(x-1)/(H-1)))`, scaling RGB uniformly to preserve its ratios.
At H=1 the upper branch bounds to 1 without division by zero. Black, white and
midtones therefore stay stable when headroom changes. Sanitize nonfinite input;
never multiply an already clamped SDR image to manufacture highlights. Headroom
does not feed exposure metering/adaptation or reconstruction pre-exposure.

## Bounded initial support and policy

Opt-in display request defaults to SDR. Requested/automatic EDR must distinguish
the actual window's known screen capability, potential headroom, current
headroom and a concrete effective-mode reason. Potential headroom can arm EDR
while current headroom is still 1. Disabled mode does not poll EDR capabilities.
Latch the complete decision before native frame work, never change a layer in
the middle of a UI/drawable transaction, and drain prior presentation work only
on a color-format transition. Obsolete drawable generations cannot present.

First qualify the ordinary modern HDR main view at native world resolution with
no effective SDR AA/CAS, display grading/LUT/curve, RLVa display distortion,
reference comparison, capture/cutout, or SDR lens/print/preview effects. Existing
pre-tone-map linear bloom and exposure remain candidates for explicit tests.
Floating EDR output does not perform the SDR 8/10-bit quantization/dither step.
Spatial and initially unqualified Temporal/Aurora combinations select the full
established SDR route with a visible reason; no reconstruction quality or user
setting is silently disabled. Legacy/no-post environments, snapshots/exports,
login/logout and alternate views retain SDR semantics. The final supported table
must be updated from actual execution, not assumed from source formats.

UI uses qualified linear-light blending in EDR. A separate transparent SDR UI
overlay would not preserve ordered HUD depth/selection/destination-dependent
operations. UI reference white stays at 1; world exposure never brightens the
whole UI. SDR shader specialization is unchanged. Selection contrast metadata
remains SDR and converts sampled EDR color before its contrast computation.

## Required evidence

Run canonical doctor/build, affected CPU/native tests under API/Shader Validation,
app/decoder/source checks and strict owned-graphics audit. Native fixtures must
exercise ramps, >1 highlights through actual display→presentation→UI, saturated
color, white/black, NaN/Inf, nonzero alpha and translucent UI over bright world.
Keep SDR parity explicit. Cover surface generation/format transitions, retained
redraw/resize, stale/canceled/failed commands, unavailable PSO/allocation and
resource completion. No UI-only frame may advance main temporal history.

On the capable display, use the normal profile/Python launcher, fullscreen and
ordinary Midday with continuous log watch. Regional environment is an additional
correctness control, not a second broad performance campaign. Record actual
display/effective mode/format/headroom; screenshots alone do not prove >1 pixels.
Quit the viewer before offline analysis. Preserve exact commands, hashes,
failures, memory/GPU cost and unrun checks. Issue 56 brightness/grain stays open.

## Executed implementation checkpoint

- Fresh doctor/bootstrap/configure exit 0. First recursive submodule setup overlapped bootstrap's own setup and returned 128 while vcpkg was initializing; sequential retry after bootstrap exits 0. No other worktree or global submodule was reset.
- Canonical Release native test build exits 0. Initial seven affected CTest suites pass under Metal API/Shader Validation: temporal/spatial presentation, surface/resource, retained background, postchain parity, EDR output and linear-screen boundary. This precedes the additional joined-drawable and emboss regressions below; do not treat it as their proof.
- PPD794: actual-source ordered-read baseline fails 3/7 checks; fixed code passes 65,559 ASan/UBSan checks including all half bit patterns and mixed queued interpretations. Source/commands/failures are private under platform/pixel-queue-receipt.json.
- PPD795: actual native test fails 3/3 inactive-control sections (3 failures/3,855 assertions), then the seven-case EDR suite passes after effective reference/CVD preflight repair. Active unsupported effects still reject; cached reference state is not deleted. The same run preserves PPD796's red control.
- PPD796: actual HUD emboss neutral-multiply regression fails one assertion in the six-case retained suite (29,776 assertions); ordinary cases and SDR control pass. Repair leaves the multiplier raw and excludes that shader from authored-color FC5 specialization. Final green run remains next.
- FC6 specializes the EDR display transform out of ordinary SDR PSOs; EDR PSOs are created only on request. Output request0 performs no capability poll, surface mutation or EDR pass.
- Added a test-only joined actual HDR→display→presentation→UI→real EDR drawable/readback case using the existing production copy shader, with no new shipping diagnostics or API. Compilation passes; execution is next.
- Settings/XUI XML parse, harness51, defect index and diff checks pass. Preserve the earlier recovery-metadata validation failures (missing historical ID/invalid confirmation spelling, then recovery heading/line budget) and corrected results; these were documentation errors, not viewer defects.
- Accepted issue58 no-go is now published report-only in PR85; historical PPD793 is reconciled with pinned report/register links. No clustering source is included and main is unchanged.

## Next action

Run final affected native suites including both regressions and the joined drawable. Build the complete normal-profile viewer from a source-pinned checkpoint, fix in-scope compile/runtime failures, verify app/decoder/imports/signature and test actual full-screen Home/Midday EDR plus complete SDR fallback with continuous log watch. Review regional environment correctness. Record memory/GPU cost without an FPS benefit claim, and prepare local owner-review candidate; no automatic HDR push/merge/release.
