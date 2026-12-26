> Superseded scope (2026-12-07): the owner rejects the restricted first slice.
> Continue the [full HDR compatibility task](issue-61-hdr-feature-compatibility.md).
> Retain the observations below as historical evidence, not acceptance.

# Issue 61 — Display-aware HDR/EDR output

Status: local review candidate69818; source/native/live qualification complete as scoped below, owner display acceptance pending.

## Baseline and ownership

Owner selects the HDR item in [roadmap 57](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/57):
[issue 61](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/61).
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

## Final native color qualification and build handoff — 2026-12-07

Implementation checkpoint is `98c738023246eef61ef71d18352a66782825582f`; the following reviewed follow-up qualifies the real live exposure permutation and color-font association. Explicit Color-atlas metadata reaches immutable UI batches; only EDR textured UI specializes FC7. Unassociate by sampled texture alpha, decode, reassociate by that alpha, then keep the existing blend/foreground opacity. SDR ignores the flag and creates no association variants. Shadow masks remain authored colors. PPD797's actual native control fails two assertions/29,934 before repair and passes afterward; no inherited double-alpha repair is included.

Final seven affected native suites pass under API/Shader Validation, exit0/26.38s. They now include eight EDR cases (all four scalar/GPU-exposure+bloom families), joined actual float drawable readback, format/lifecycle/retained/UI depth/alpha/selection owners as covered by the fixtures, and the 795/796/797 regressions. Do not equate these deterministic fixtures with physical owner display review or every live widget.

The first full viewer build was invalidated when root allowed the font metadata header edit during its precompiled-header build; exit1 is retained in viewer-build-first.log. No app from that attempt is used. Headers are now settled; regenerate/rebuild dependencies normally and verify the resulting source. No copied CMake cache/object or erased failure is used.

Private actual-backend cost fixture compiles0 and smoke completes0. A quiet-host serialized display/presentation+UI comparison completes0 with 1,200 measured samples (300/arm/extent) plus explicit warm-up/preflight. SDR uses ACES/mix0.7; EDR uses its H4 shoulder, so this is a quality-mode cost and not image parity or FPS. At 3456×2168 median two-command GPU-envelope sum is0.659854ms SDR/0.441312ms EDR; output-stage texture estimates total89,911,296/179,822,592bytes. This does not imply a viewer speedup; both quality caches stay warm, driver/typed/pool metrics are not disjoint RSS, and whole-world/presentation overlap is absent. Independent raw/timer/memory review passes with no findings, retaining all adverse pairs and overlapping-census limits. Full receipts/raw records stay private under cost/.

Native-only EDR has no original upstream display equivalent; accepted SDR/native contracts are the baseline. Source/output alpha and primaries are documented above. This is separate from brightness/grain56, rejected58 and other roadmap items.

## Full viewer integration checkpoint

Follow-up `2ece1be723` includes the qualified Color-atlas association and GPU exposure tests. Full viewer compilation then caught PPD798: a texture format check incorrectly used a render-target descriptor field. The failure is retained in viewer-build-final.log. The direct texture format correction is registered before repair; canonical complete viewer plus native test target build now exits0 (viewer-and-selection-build-retry.log). The extra actual selection fixture passes all eight SDR/EDR wire/contour/contrast combinations under API/Shader Validation (2.33s), including >1 background, authored midpoint conversion, contrast metadata, alpha and depth. Native-selection-validation.log retains the result. No failed-build app was launched. Independent final policy/lifecycle source review finds no additional actionable bug.

## Source-pinned local review candidate

Final application source is `66d47f1c2f0743c8bdfb7caaa0aea1a3157e91df`, version26.4.0.69818, executable SHA256 `8533641014af7f4a9c71e8587b99bc105c23118721683532384021857e4db713`. Canonical final build exits0; staged app checks346 ARM64 slices, owned imports, embedded source, actual OpenHTJ2K receipt/license and deep/strict ad-hoc signature all pass. No Developer ID/notarization or release is claimed. Private DELIVERY.json retains the actual metallib identity and exact local app/launcher paths. A later WORK.md181-line recovery validation failure is corrected to180, with harness51 passing; it does not change application source.

Normal-profile Python wrapper run20261207T002927Z reaches Home; actual runtime selects OpenHTJ2K0.27.0. Native macOS fullscreen is activated through AX and the HUD observes3456×2168. The SDL FullScreen startup control remains0 and is not misrepresented as native fullscreen proof. Ordinary Midday is applied through its source-verified callback. A later actual Legacy Midday negative control selects SDR, then ordinary-noon restores eligible HDR; the source maps these to distinct known sky assets. CUA content clicks did not activate SDL controls reliably, so retained evidence describes live LEAP controls and actual policy results rather than claiming unchecked menu readback or broad interactive widget coverage. No camera, coordinates or avatar counts are recorded.

The initial normal profile retains75% Spatial/FXAA/CAS0.4/color grading and displays explicit SDR eligibility reasons. Focused runtime controls select Standard100/AAoff/CAS0/gradingoff, after which actual window display1 activates RGBA16Float extended-linear sRGB. Headroom rises1→7.92243, potential16, with unchanged mode epoch1 during that ramp. Regional environment remains rendered in HDR. Explicit SDR→requested HDR succeeds; Legacy Midday selects SDR and ordinary Midday restores HDR. Returning to75% Spatial/FXAA succeeds with SDR and the expected reason. Original graphics controls, including ColorGrade=true and output0, are restored and verified in persisted settings after normal Quit. Midday and native fullscreen are retained as required.

The byte0 watcher follows the exact process/executable through Goodbye and kernel exit:6,406 INFO/157 WARNING, zero ERROR/FATAL or crash indication. Private raw records and source-based warning audit remain with the run; asset/network failures and inherited XUI parser warnings remain separate unresolved leads, not blanket-ignored or attributed to EDR. Viewer is closed before offline analysis. Physical external SDR-display movement, sleep/wake, exhaustive live widgets/glyphs and owner luminance/visual acceptance remain not_run/pending. Deterministic fixtures cover selected generation/format/failure cases, not those omitted physical conditions.

Independent final log audit verifies byte-for-byte watch coverage through Quit,
all16 native failure/cancel families (1,540 emitted values) zero, and no observed
HDR-format/UI/command/allocation/archive-save warning. The last census is not a
GPU-drain proof. Asset/timeouts remain unresolved; stderr PNG, Apple HUD metric
and HUD menu key diagnostics are retained separately. No numeric OS exit code
or successful archive-write claim is inferred from Goodbye/process exit.

## Next action

Owner reviews candidate69818 using its executable Start Viewer.command and the explicit HDR setup in the local README. Keep this optional feature and PPD794–798 ready_for_owner, with no push/merge/release until acceptance. Preserve supported SDR/reconstruction paths and the separate56 brightness/grain issue. Remaining physical display/lifecycle checks stay explicit; do not restart broad three-scene measurement.
