# Issue92 — persistent EDR headroom1 and misleading active status

Status: complete for owner-approved scope; published to main and issue92 closed.
Autonomous normal-profile login/log watch was authorized and all owned viewers
are closed. No new optical/performance observation is inferred from approval.

## Source, ownership and retained lineage

Issue92: https://github.com/levdarkheart-lgtm/ReziumViewer/issues/92 . Isolated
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

## Initial checkpoint (history)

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

## Final candidate and completed local qualification

Application pin02f2a023deef40b3f4a50bd8418150f378372b18 /26.4.0.69835.
Scoped local commits319b2c9db5/02f2a023de contain suppression/status and divider
repairs. The final successful canonical build isbuild-final-resume.log, exit0.
PPD810 additionally repairs only the extracted graphics-preferences fixture's
missing published-status/string-text service boundaries. Generator and original
assertions remain unchanged;9new actual-draw label checks verify stale14.61 text
is removed across paused/no-headroom/SDR states. Direct ASan/UBSan631checks0fail;
this test-only source delta is recorded separately from the application build pin.
No shipping source changes after02f2a, no additional renderer hooks/settings.

Final native API+Shader Validation rerun passes26cases/152091assertions, actual
child51432 exits0; canonical CTest3/3 passes native_graphics_preferences,
reconstruction_eligibility and graphics_preset_roundtrip. verify_app exits0:
346ARM64 Mach-O/0invalid. verify_release exits0 for embedded source, owned imports,
compiled native features and OpenHT receipt;26.4.0.69835-alpha1 is a validation
argument only, not a created tag/release. Ad-hoc deep/strict signature validates.
Matching dSYM UUID9C472BCE-D37A-3231-8E44-235B7BF1D7BB is retained. Shader bundle
f58f3653ca0115070f90495c04c34b42e3fe742d90fa9fe2db21ec605aefeb4a is byte-identical
to accepted69825. Strict GL source gate/harness/diff checks pass; no FPS claim.

Review directory:
`/Users/dekstroza/Alchemy-candidates/issue-92-hdr-headroom-review-20261207/`
contains Alchemy HDR Repair.app, matching dSYM, normal-profile Start Viewer.command,
identity-pinned launcher/helper and DELIVERY.json. Executable SHA256:
a606b0c9543a785588e6046ce9435cfcd01433c2720b9c3521b4e35ed6f23c6d.
Launcher clears inherited graphics diagnostic overrides, never copies credentials,
and starts byte0 continuous log watch. Both runs attest actual soleOpenHTJ2K0.27.0
decode. Existing normal profile/cache and Spatial75/FXAAUltra/ACES.7/grade/exposure1
are read back; nativefullscreen is3456×2168, scene2592×1626. Divider/status text
are inspected in the actual dialog. No personal display preference change remains.

Candidate run20261207T211811Z/PID59843 actual own-window float capture is finite,
opaque, encodedP3 peak3.169921875 /decodedlinear14.6096668;194489pixels exceed1.
Capture metadata attests active foreground PID59843, suppressionfalse/headroom
14.609313. No synthetic highlight is injected. Only documented currentProcess/
exact-ownwindow access is used; general capture consent remainsfalse. Private
helper initial compile omits module flags and fails before execution; corrected
-fmodules/-fcxx-modules compilation succeeds. Helpers stay outside the bundle.

The production pipeline itself records activeH14.6093/suppressed0/epoch61 at
21:18:32Z → paused by macOS/H1/suppressed1/epoch62 at21:26:33Z, preserving float
format. Hidden UI value can remain cached until draw. CUA activation attempts
through another fullscreen Space do not establish same-process foreground
recovery; no such claim is made. The normal Quit/relaunch below independently
re-establishes the foreground state. Menu clicking did not qualify the environment
checkbox; raw debugger data does instead, without inferior function calls:
selectedLOCAL=1; local/current environment and sky pointers match, nonnull, and
both asset IDs equal KNOWN_SKY_MIDDAY c46226b4-0e43-5a56-9708-d27ca1df3292.
The first synthetic-formatter field read returns invalid zeros and is explicitly
unqualified; corrected GetNonSyntheticValue field reads establish the result.

First candidate run endsGoodbye21:30:13Z, PIDabsent; exact byte0watch equality
8449lines/2841240bytes,7348INFO/166WARNING/0ERROR-FATAL. Inspected renderer
failure/cancel/allocation/upload/failed-view counters0; UI0/38366rejected. Private
source-data read and debug capture make this unsuitable for performance claims.

Clean relaunch20261207T213030Z/PID60941 uses the same unchanged executable,
loads no private capture module, reaches14.6093/suppressed0 at21:30:47Z and
nativefullscreen3456×2168. Midday is independently verified again by raw selected/
local/current asset reads. Normal QuitGoodbye21:32:15Z/PIDabsent; exact byte0watch
2682lines/636986bytes,2051INFO/73WARNING/0ERROR-FATAL; inspected renderer failure
counters0/UI0of37275rejected. Existing asset774/worker482 warnings remain open;
Spatial800 precision and external-display/sleep-wake/optical/performance gates
are not closed. No push, merge, release or private capture upload has occurred.

Next: owner opens Start Viewer.command, judges actual on-display highlight
quality and confirms the repaired scope. If persistent1 recurs, retain the actual
active/suppression/current/potential state before the supported preset roundtrip;
the original macOS wedge trigger/internal component remains unknown. Do not
substitute potential headroom, change exposure or rewrite accepted tone mapping
without new causal evidence. Same-process hidden→foreground and external-display/
sleep-wake cases remain bounded follow-up validation, not demonstrated fixes.

## Owner-directed publication — 2026-12-07

The owner explicitly requests “commit and push to main and close the issue if
this fix was tracked”. This authorizes direct main promotion and issue92 closure
for the reviewed scope, overriding the usual PR route; no additional permission
question is needed. It does not claim a new owner optical test or resolve the
unknown initial macOS trigger. PPD808–810 record that scoped acceptance.

Fresh origin/main remains5aed0ec2e4b5a666467e4f7727dd1f267a69c5dd, the exact
validated branch base. Independent final review of f2ba379cf1 confirms only the
8reviewed application/test paths and6documentation/index paths; no temporary
helpers/captures, shader/quality/profile change or abandoned code. Existing native/
CPU/build/runtime evidence remains applicable; publication changes documentation
only. Run harness/index/diff checks, commit approval, then non-force fast-forward
HEAD to main, verify exact remote SHA and close issue92 as completed. Preserve
all old candidates and unrelated worktrees. No release or capture upload.

Approval documentation initially fails the existing recovery line limit and enum-only
owner/push fields. Correct the formatting, retain the explicit owner direction in
history and rerun the unchanged validator. The guarded push attempt stops on a
dirty-tree assertion without changing the remote; no failed check is bypassed.

## Observed publication receipt — 2026-12-07

Matching GitHub accountlevdarkheart-lgtm/ID233551245 and repository remote are
verified. The clean approved branch non-force pushes directly to main, as the
owner requested:5aed0ec2e4b5a666467e4f7727dd1f267a69c5dd →
7ff346b3e2e07e4d4e04dbfa990060803fd3ed50. Exact gitls-remote main SHA matches
local HEAD after successful push0. This adds the three qualified implementation/
fixture/evidence commits plus owner-approval documentation; no new application
code is introduced after qualification. No unrelated worktree or branch is reset.

GitHub issue92 body now records diagnosis, supported display recovery, stable
PPD808–810 IDs, source, actual validation and explicit remaining limits, retaining
the original report as history. The matching connector confirms stateclosed,
reasoncompleted and closed_at2026-12-07T22:36:26Z. This is the owner-approved
closure; neither permanent correction of the unknown macOS trigger nor missing
optical/performance/display cases is invented. Raw evidence/candidates stay local.
The final publication-receipt commit changes documentation/index metadata only;
validate the unchanged harness and remote fast-forward again before handoff.
