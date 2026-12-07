# Issue 61 — optional display HDR/EDR review

## Scope and source

The implementation starts from main
`7101b076afacf38242df26d15cb73d31b70e45ab`, including accepted PR84. It adds a
bounded, opt-in HDR display path; it does not change scene lighting, exposure
adaptation, reconstruction history, the SDR default, or issue56 attribution.
The rejected issue58 clustering prototype is absent. Its report remains in PR85.

The [source contract and execution ledger](../work/active/issue-61-display-edr.md)
define primaries, transfer, reference white, alpha and compatibility before the
shader implementation. Local implementation checkpoints are `98c7380232` and
`2ece1be723`. Final app source is `66d47f1c2f0743c8bdfb7caaa0aea1a3157e91df`,
version26.4.0.69818; executable SHA256
`8533641014af7f4a9c71e8587b99bc105c23118721683532384021857e4db713`.
The full build,346 ARM64 slices, owned imports, embedded source, OpenHTJ2K
receipt/license and deep/strict ad-hoc signature checks pass. No release or
notarization is claimed.

## Supported combinations

| Condition | Effective output |
| --- | --- |
| Default SDR selection | Existing SDR path; no EDR capability polling or EDR PSO allocation |
| Automatic/requested HDR, modern HDR scene, Native100, AA off, CAS0, compatible effects, capable display | Float linear-sRGB display → presentation → UI → drawable |
| Spatial, Temporal, Aurora, linear-scaled world, or other unqualified post effects | Complete existing SDR route with a visible reason; saved feature settings retained |
| Legacy/no-post environment, snapshot/export, reference/scope/color inspection, startup/logout or debug view | SDR |
| Unknown display or no potential EDR headroom | SDR with a visible reason |

The initial HDR transform preserves reference-white values at or below 1 and
rolls brighter values into actual available headroom with a ratio-preserving
shoulder. It is a different quality mode from the artistic SDR tone curves.
Headroom changes do not feed back into scene exposure or temporal histories.
Authored UI colors decode once for linear-light composition; UI white remains 1.
Known premultiplied color-font atlases carry explicit producer metadata, and
emboss multiply coefficients retain their data meaning. Source alpha/blend
semantics are preserved; the final drawable copy makes output opaque.

## Executed native evidence

Eight affected native suites pass under Metal API and Shader Validation. They
cover all four scalar/GPU-exposure and bloom EDR display permutations, actual
joined float drawable readback, SDR controls, headroom/finite-color cases,
retained resources, surface generations, UI depth/alpha and failure boundaries.
The actual production copy shader carries values above 1 to a correctly
configured extended-linear-sRGB drawable; a macOS screenshot is not the numeric
proof. PPD794–798 retain original failures and their bounded repair evidence. The extra selection suite checks all eight SDR/EDR wire/contour/contrast combinations and the full viewer build now passes.
These tests do not establish physical display acceptance or every live widget.

## Output-stage cost

An independent audit checked the private fixture, compiler/input/binary pins,
raw rows, ordering, timers, completed command census and memory accounting.
There are 1,200 measured samples, 300 per quality mode and extent, in 30 alternating
ABBA/BAAB blocks per extent. The fixture serializes actual display/presentation
completion before its UI command. GPU figures sum these two nonoverlapping
command envelopes. Calling-thread CPU is measured directly.

| Extent | Quality mode | GPU envelope median | Calling-thread CPU median | Owner wall median |
| --- | --- | ---: | ---: | ---: |
| 1920×1080 | SDR ACES/mix0.7 | 0.256126ms | 0.044084ms | 0.796209ms |
| 1920×1080 | EDR shoulder/H4 | 0.184084ms | 0.043792ms | 0.747500ms |
| 3456×2168 | SDR ACES/mix0.7 | 0.659854ms | 0.053938ms | 1.268834ms |
| 3456×2168 | EDR shoulder/H4 | 0.441312ms | 0.053917ms | 1.020875ms |

CPU is essentially flat; 8/30 and 10/30 blocks respectively have higher EDR CPU.
Individual adverse GPU pairs are retained too: 7/300 and 19/300. All raw samples,+p95 values, phase pairs and failures remain private. No scene lighting,
drawable/compositor, live pacing or display-transition cost is measured here.
Different transforms, warmed quality caches and serialized commands prevent an
image-parity, FPS or optimization claim.

The distinct display, presentation and UI target descriptor estimates are
24,883,200→49,766,400 bytes at 1080p and 89,911,296→179,822,592 bytes at native
extent. Float storage doubles those outputs; the common HDR source is unchanged.
These are not peak resident memory. Driver, typed-resource, ResourcePlan and pool
censuses overlap and must not be added together. Both modes remain cached in
this fixture, so shared process census equality is not zero added HDR footprint.

Independent final policy/lifecycle source review at `2ece1be723` found no
additional actionable defect. Live behavior remains a separate gate.

## Live display and lifecycle observation

The established Python wrapper launches the exact app with the normal profile,
remembered login and continuous byte0 log watch. Actual runtime selects sole
OpenHTJ2K0.27.0 pixel decode. Home is observed; no camera/coordinates/avatar-count
recording or general three-scene measurement is performed. Native macOS
fullscreen is activated through AX; HUD drawable extent is3456×2168. The saved
SDL FullScreen control remains0 and is not used as fullscreen proof.

| Actual condition | Observed result |
| --- | --- |
| Original75% Spatial/FXAA/CAS0.4 with HDR requested | Complete SDR; visible native-resolution reason |
| Standard100/AAoff/CAS0 with grading still enabled | SDR; explicit color-grading reason |
| Qualified settings and grading off | Display1, RGBA16Float extended-linear sRGB, active HDR |
| Display activation | Current headroom1→7.92243, potential16; output epoch unchanged during the ramp |
| Regional environment | Rendering continues in active HDR |
| Explicit SDR followed by requested HDR | Both effective modes reached |
| Midday (Legacy) negative control → ordinary Midday positive control | Actual legacy SDR selection → active HDR return |
| Return to original75% Spatial/FXAA | Spatial renders again; SDR with intended reason |
| Restore original preferences and normal Quit | Persisted values restored; Goodbye, process exit and watcher completion |

Ordinary Midday is actively applied by the source-verified callback; the two
later controls map to distinct known sky assets and produce the observed actual
policy changes. CUA canvas clicks did not reliably activate SDL controls, so
this report does not claim independent menu-checkbox readback or broad live
interactive-widget coverage. Screenshots are private display observations;
the joined native drawable readback supplies numeric >1 proof.

The completed watch contains6,406 INFO/157 WARNING and zero ERROR/FATAL or crash
indication. All warning families remain in private evidence. Asset/network
failures and inherited XUI parser warnings remain separate unresolved leads;
this is not a claim that the viewer has no warnings. The viewer is closed before
offline analysis. The initial artistic color grade, Spatial mode, AA, CAS and
SDR output request are restored; ordinary Midday/fullscreen are retained.

Independent final log audit verifies byte-for-byte watch coverage through Quit,
all16 native failure/cancel families (1,540 emitted values) zero, and no observed
HDR-format/UI/command/allocation/archive-save warning. The last census is not a
GPU-drain proof. Asset/timeouts remain unresolved; stderr PNG, Apple HUD metric
and HUD menu key diagnostics are retained separately. No numeric OS exit code
or successful archive-write claim is inferred from Goodbye/process exit.

## Remaining owner review

The executable Start Viewer.command retains the normal launcher. To review HDR,
select Standard resolution, AA Disabled, sharpening0, Color Grading off in
Lightbox/Look, then Automatic HDR (EDR). The status explains any unsupported
combination. This initial vertical slice preserves all those other settings;
it does not silently disable them to force HDR.

Physical movement to an external SDR display, sleep/wake, exhaustive live
glyph/widget coverage and owner luminance/visual acceptance remain unrun or
pending. Native fixtures cover their stated format/generation/failure cases;
they do not replace omitted physical checks. No HDR push, merge, default
activation or release is authorized.
