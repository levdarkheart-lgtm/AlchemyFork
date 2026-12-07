# Issue92 — persistent EDR headroom1 and misleading active status

Status: doing. Owner requires diagnosis and correction, with autonomous normal
profile login/log watch authorized after closing the current viewer.

## Source, ownership and retained lineage

Issue92: https://github.com/levdarkheart-lgtm/AlchemyFork/issues/92 . Isolated
branchcodex/issue-92-edr-suppression starts from current origin/main
5aed0ec2e4b5a666467e4f7727dd1f267a69c5dd. Application/test/tools source matches
accepted70e75746ce/candidate69825, including merged HDR/terrain fixes. Preserve
accepted61/86, dismissed input806 and independent projector807. Root owns all
tracked files, live GPU sessions and build. Independent agents inspect private
CPU/API evidence only. No push or merge is authorized by this new report.

The initial read-only assessment ran in the older detached issue61 tree and
drafted this report as806 before fetching current main. That unpublished draft
and raw history are retained privately;806 already belongs to accepted history.
This report receives the next available ID808, without changing806/807.

## Observed failure and controls

Owner macOS images19:55:50/19:58:12/20:01:13 show EDR1 across dark and snowy scenes
and correct AutomaticHDR/Spatial75/FXAAUltra/ACES.7 preferences. Actual source
atH1 returns the SDR rendition. The active label is selected from potential>1,
so it does not prove a luminance extension. The retained16:32log attribution is recorded below.

Read-only host checks: builtin M1Max XDR, current1/potential16/reference0,
brightness slider.4375, Apple XDR(P3–1600nits) preset, AC/charged, lowPowerfalse,
thermal nominal. No viewer/display preferences changed. Private artifacts are in
the previous issue61 checkout underartifacts/metal/issue-61-headroom-20261207
and this checkout underartifacts/metal/issue-92. Scripts/logs/hashes retained.

Separate visible float Metal controls attest actual layer bounds, completed
commands and nonzero drawable presentedTime. Raw current/fresh/window samples
stay1. One20:07:50–20:08:04Zcontrol joins253CoreBrightness rows at20:07:51–53
with requested16/applied14.609313; this is system telemetry, not optical proof
or a supported alternate public limit. Initial helper failed to exit after
window hide; only its own process was terminated. Later controls close/exit0.

Live debugger attests69825's actual layer: RGBA16Float115, wantsEDR1, visible,
drawable3456wide, preferredstandard, contentHeadroom0, toneNever. Background
NSAppactiveNO/suppressHDRYES; foregroundactiveYES/suppressHDRNO. Suppression
must be reported but is not the whole cause: regular active native controls
still report1 with suppressionfalse, including Apple-managed HDR10 metadata.
No screen-parameters notifications arrive during those controls.

## Diagnosis and implementation requirements

The public getter directly forwards a lower display query; no shader controls
its returned1. Trace that producer rather than substituting potential16. SDL's
potential fallback is a documented bootstrap convention, not a current reading.
Actual system suppression must be respected. Source/window setup is unchanged
from earlier69818's observed1→7.92ramp; no new API migration alone is proved a fix.

1. Reconcile public-current producer/policy with actual presentation. Keep
   background suppression distinct from the remaining active-app failure.
2. Correct the confirmed cause through supported native APIs. Preserve selected
   quality, grading, UI white and the accepted SDR route. Add no fake HDR pixel
   or forced display brightness to production.
3. Make status distinguish enabled float output, macOS suppression, no headroom
   and actual HDR range. Qualify suppression/recovery and output epochs.
4. Build source-pinned local candidate using canonical doctor/build/verify,
   affected native tests and normal-profile logged-in/fullscreen/Midday checks.
   Require public headroom and final float highlight proof together; owner
   display acceptance remains separate. Keep all failures and old candidates.

## Current checkpoint

Doctor exits0 on this isolated tree. Owner closed PID29277 normally at20:22:57Z;
Goodbye20:23:00Z and process absent. Native status/suppression correction and
affected fixture are implemented; the full canonical build passes. No owner
acceptance or publication for this scope.

## Confirmed recovery of the stuck display state

Under the original Apple XDR(P3–1600nits) preset, public AppKit and direct private
diagnostic SkyLight current-headroom reads agreed on1; the value originates in
WindowServer's realtime display record. Private getters are not shipping code.
The system brightness service could ramp independently, so its scalar was not a
valid replacement. Foreground controls/suppressionfalse still reproduced1.

A temporary switch to HDR Video(P3–ST2084) immediately reports current10,
potential10/reference10. Restoring the original Apple XDR(P3–1600nits) preset
also restores automatic brightness andTrueToneON, unchanged resolution/ProMotion.
The IDENTICAL native control then ramps1.2→14.609313 with230screen-parameter
notifications at20:36:12–14Z; before the preset roundtrip it remained1 with0.
No renderer/shader modification or potential-headroom substitution caused this
recovery. A stuck display-system EDR state is observed; its initial trigger and
the responsible macOS internal component remain unproved.

The retained16:30owner log directly resolves the original screenshot comparison:
16:32:04 is within HDRenabled/current1;16:32:28 is within explicitSDR/current1.
Both therefore use the SDR-range rendition. The original source-curve critique
does not establish this incident's cause and does not justify a tone-map rewrite.

The normal launcher reopens exact69825/executableSHA256
11eb62f67817adcc84a20918576cad416c7b5ecd7af93d7ad01227c2b2ac96cc asPID38385,
run20261207T203740Z with byte-zero watcher ready. Actual OpenHTJ2K0.27 decode is
logged. At20:37:58–20:38:00Z the unmodified viewer itself ramps1.2→14.6093.
Normal Spatial75/FXAA/grading/ACES.7/exposure1 are read back. Nativefullscreen
is applied through the actual window full-screen button; renderer/status shows
2592×1626→3456×2168. GUI preference status visibly reports14.61x. Midday callback
is sent by the established helper; menu checkbox readback remains unavailable,
so this is not an exhaustive matched-environment visual-quality comparison.

Separate consent-free currentProcess/exact-ownwindow SCK HDRLocalDisplay control
captures float1/2/4 as encodedP3 1/1.353515625/1.8251953125, headroom metadata4,
exit0. This is a capture rendition, not optical/physical scanout proof. General
screen-capture preflight isfalse; no permission is requested or bypassed and no
other application content is captured. Earlier NSImageViewPQ control resolves
imageDynamicRange0 even with explicitCGImage headroom4; retain as an unqualified
HDR-image control, not proof all native HDR images fail.

## Implementation and remaining qualification

Capabilities expose public AppKit HDR suppression. Policy honors it by limiting
effective output to1, retains the float surface, and distinguishes paused/no
highlight headroom/active HDR status. Existing headroom epoch invalidation
handles suppression/recovery without resetting scene histories. UI labels
the rendering value as effective headroom rather than physical display headroom.
No shader/lighting/exposure/grading/reconstruction change is selected.

Canonical configure initially finds Python withoutllsd and disables affected
peer tests; that receipt remains. Reconfigure with the existing qualified
Python3.14venv containingllsd/yaml succeeds/851tests registered. Build uses the
normal pinned OpenHT receipt, current-main submodule pins and a new build tree;
no old cache/application objects are copied. Full1808task build and final UI
incremental build exit0. Replacement source-pinned runtime remains to finish.

## Actual window output and affected native qualification

Accepted69825 run20261207T203740Z exits normally21:01:22Z with Goodbye and
PID38385 absent; continuous watch starts atbyte0 and endsprocess_absent.
Actual own-window HDRLocalDisplay RGhA16 capture, under the recovered original
XDRpreset, exercises HDR A0 / explicitSDR B / restoredHDR A1 at3456×2168.
All samples finite, alpha1. HDR A0/A1 encodedP3 peak3.169921875 decodes to
linear14.6096668 (FP16 rounding), matching headroom14.609313;195402/194210pixels
have a channel above1. SDR B peak1 and0pixels above1. Tiny negative encoded
roundoff is under7e-7. Raw captures/status/numeric summaries remain private in
artifacts/metal/issue-92/viewer-hdr-baseline/{hdr-A0,sdr-B,hdr-A1}. This proves
extended-range viewer window rendition; no physical-nit/optical scanout claim.
Initial debugger @import fails before execution; compiled/ad-hoc signed private
own-process capture helper succeeds. The helper is not added to shipping code.

Canonicaldoctor/configure/build all exit0. Affected native suites run sequentially
with no viewer live, Metal API and Shader Validation enabled:
`MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1 lldb --batch -o 'process launch --shell-expand-args false' -o 'process status' -- build-Darwin-ninja-os-arm64-tests/almetal/Release/almetal_tests.app/Contents/MacOS/almetal_tests '[surface-resource],[edr-output],[retained-background]'`
passes26cases/152091assertions; actual child46176 exits0. First LLDB `run` fails
in shell argument expansion, launches no test, and is retained separately.
Independent6file source review finds no blocking issue. Selected checks cover
surface capabilities/thread boundary, native float output, reconstruction and
retained-background invalidation. No shader/graphics-quality change is made.
Final source pin/build, static bundle checks and candidate foreground/background
suppression/recovery are next; owner display acceptance remains pending.

## PPD809 packaging failure exposed during source-pinned rebuild

Final configure with qualified Python enables all peer generators. The pinned
build fails before candidate launch in native_graphics_preferences_test.py's
existing divider spacing assertion. Earlier successful viewer/full Metal builds
do not establish that newly enabled peer generator passed. Retain the failed
build-pinned.log. History proves actual layout omission: Aurora876ff7da98 grows
footer/divider together by22; HDR98c7380232 grows footer509→579 by70 but leaves
divider471. PPD809 registered before repair; only XUI divider471→541 changes.
The original unchanged generator now passes, preserving established22pixel bottom
gap. Agent review confirms origin and exact one-attribute change. Complete final
pinned rebuild and live dialog inspection next.

Baseline audit covers all16488lines/6180850bytes, identical watch/log;0ERROR/FATAL,
all inspected renderer failure/cancel/allocation/upload/failed-view counters0,
UI0/40204eligible batches rejected.95display status rows cover both HDR ramps.
Nonzero admission declines are not failed captures. HTTP/material/texture403
failures remain PPD774, shutdown TextureFetch residue1 remains PPD482, and the
single mirror warmup lacks explicit recovery proof. No blanket warning dismissal.
Strict lexical GL gate exits0; it is not runtime or third-party subprocess proof.
