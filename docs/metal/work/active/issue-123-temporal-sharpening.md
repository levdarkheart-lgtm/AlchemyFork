# Issue123 — optional MetalFX Temporal output sharpening

Issue: https://github.com/levdarkheart-lgtm/AlchemyFork/issues/123

Base: main/origin `dd766e9deb78b293d6740262fe630a3f4025cc70`.
Branch/worktree: `codex/issue-123-temporal-sharpening`, managed Codex worktree.

## Scope and owner authorization — 14 December 2026

The owner selects item1 of the Temporal/Spatial review: optional MetalFX Temporal
output sharpening. Foliage, reactive masks, motion, water and sampling policies
are explicitly unchanged. Normal-profile autonomous login at Home is authorized;
preserve the owner's avatar/camera and settings. The saved resolution setting is7
(Temporal75), but actual GPU execution still needs verification.

This is **Class3 image quality**, with no predicted FPS saving. The current
unsharpened output remains the unchanged default/reference. Source shows no
application-owned Temporal output filter; it cannot establish Apple's proprietary
internal sharpening behavior or prove a reported softness cause. The retained
[renderer acceptance policy](issue-107-ordinary-probe-traversal.md#owners-next-experiment-acceptance-rules)
applies. Owner visual acceptance, five views and any default change remain separate.
No main merge or release is authorized. No private evidence may be uploaded.
The retained Class3 policy separately authorizes a scoped review-branch push
before an owner build; this is not owner acceptance or default activation.

## Current fused implementation and ownership

Root owns pipeline/backend/MSL, canonical build, integration and this ledger.
Independent UI agent owns settings/preferences/status/presets and affected CPU
regressions in a separate worktree. Independent GPU agent owns one focused native
regression file. Read-only design review checks resource/history/display contracts.
The integrator reviews/cherry-picks scoped commits and removes helper worktrees.

Current source `ecfb21e312` fuses the optional filter into the existing full-
resolution `resolveTemporalColor` draw after MetalFX, before bloom/display mapping.
The saved0–100/default0control and its effective-mode/preset UI are unchanged.
The zero branch retains the original RGB and jittered alpha sampling expressions.
Positive strength reuses unused words in the same16-byte constant packet: CAS
peak and65504HDR ceiling. There is no added target, pass, encoder, buffer, history
owner or per-frame CPU allocation path. The original resolve already owns these
objects; only arithmetic and texture reads change. No backend lifetime redesign.

Only the MetalFX branch supplies positive strength. Aurora, Spatial, Linear,
snapshots, hero/mirror and early fallback retain their existing routes. MetalFX
raw output/internal history and current-frame glow alpha remain unmodified. The
filtered resolved image feeds the accepted bloom/display/presentation chain.
This is bounded scene-linear HDR CAS, not an assertion of RCAS equivalence or
Apple's internal filtering. Positive samples clamp finite signed RGB to0..65504
and map nonfinite components to0 using an exponent-bit check; Off does not sanitize
or change its reference. Comparisons reject invalid values in normal quality data.

Fresh fused qualification is required; the earlier post-display prototype's
measurements below cannot certify the changed placement. The final regression
compares raw history, resolved HDR, display and final presentation on frozen inputs,
including negative/nonfinite/extreme-HDR controls and unchanged pass/target counts.

## Initial post-display prototype — historical, removed from shipping source

Use the existing native one-to-one CAS filter on the full-resolution display
image, after MetalFX Temporal reconstruction and display mapping, before legacy
glow and native UI. Saved integer `RenderMetalFXTemporalSharpness`0–100/default0
is independent of ordinary CAS and Aurora RCAS. Zero bypasses the pass entirely.
Admit only successfully encoded effective MetalFX Temporal ordinary main views;
existing special-view/fallback gates preserve their reference routes.

Freeze strength before downstream resource preparation. Acquire the additional
pooled target before Temporal makes its native command opaque; consuming a
prepared owner avoids new backing allocation each positive frame. Keep normal
generation leases/retirement, history publication and cancellation contracts.
An opt-in CAS alpha-preservation parameter keeps the current display alpha exact;
ordinary CAS retains its existing zero-alpha behavior. Never sharpen the internal
Temporal history. SDR and EDR need independent rendered qualification.

## Validation and remaining gates

- Canonical doctor passes on M1Max/macOS27.2.1/Xcode27.2. Two Swift device-property
  deprecation warnings are retained; they are not renderer/runtime warnings.
- Public pinned submodules initialize successfully. Canonical tests-mode Release
  configuration succeeds using the existing authenticated OpenHTJ2K bootstrap and
  public binary cache; no copied CMake/object tree. The first all-target build was
  intentionally interrupted(exit130) after source/libraries compiled, then resumed
  with six workers on the viewer, Metal tests and three affected CPU targets.
  This is a build selection change, not a compiler failure; both logs are retained.
- UI source `9aa417383d`, integrated as `45dda68014`: ASan/UBSan preferences1107,
  eligibility994 and real-control/XML preset375 checks pass. An initial private
  preset link omitted re2/absl; the corrected run passes and both receipts remain.
- Native regression authoring `71ed7a4`/`c2e3ffd`, integrated as `fe54cb6`/`3eee268`:
  syntax checks pass, physical execution pending. Covers Temporal50/67/75,
  forward/reverseZ, SDR/EDR, live0/.35/1/0, exact unfiltered streams/alpha/depth,
  reference presentation and pooling/cancellation. The initial reference-wipe
  oracle incorrectly ignored its white seam; corrected before native execution.
- Required focused checks: UI/persistence/old presets; actual0/positive/live
  output; exact alpha/depth/unfiltered-history; failure/cancellation/recovery;
  pre-acquired target reuse; SDR/EDR and existing reconstruction controls.
- Same-frame comparison must use paired outputs from one reconstruction, report
  changed count and mean/p99.9/max display-step differences with a heatmap; EDR
  additionally records raw linear deltas and its fixed display transfer/headroom.
  Sequential SceneMonitor images are not this comparison.
- Live checks: exact app/source/shader/OpenHT identity, fullscreen Home, continuous
  log watch through Quit, preserved camera, actual effective Temporal75 and output
  sharpening pass. No broad performance study is assigned; if timing is collected,
  use four complete native Frame Profiles OFF/ON/OFF and disclose missing arms.
- Owner acceptance and five-reference-view checks are pending. Defaults remain0.

Private raw logs, captures and receipts: ignored `artifacts/metal/issue-123-temporal-sharpening/`.
Tests/builds/source inspection are not owner image-quality acceptance.

## Initial prototype allocation-policy limit — superseded by fusion

Positive strength adds one CAS pass and ordinary per-pass CPU/native encoding
objects. The existing pool reuses GPU backing but allocates render-target
wrappers; pass/encoder owners also allocate. Tests require steady pooled backing
reuse and no target acquisition after opaque Temporal encoding. They do not prove
CPU allocation freedom or measure that CPU cost. The owner's strict no-new-
per-frame-allocation gate remains open; no waiver or merge-ready claim follows.
Removing all those objects would require a separately qualified lifetime/encoder
reuse change, not a generic pool rewrite hidden in this sharpening enhancement.
The current fused design removes the additional pass/objects instead. All
prototype-only prepared-target fields, CAS API flags and their exclusive tests
are removed from the proposed production diff; Git and private evidence retain
the prototype. Its physical passes do not certify the fused HDR implementation.

## Actual-frame comparison plan

Installed Apple tools `/usr/bin/gpucapture` and `/usr/bin/gpudebug` are available.
Launch the exact candidate with `MTL_CAPTURE_ENABLED=1`, select the observed
`CAMetalLayer: ALMetalOverlayView` boundary and count1 for one displayed frame.
Inspect the Temporal output-sharpening draw, its fragment texture0 and color0.
Device/Queue count1 is only one command buffer and cannot replace the layer capture.
CLI texture fetch emits PNG; it cannot prove rawFP16 HDR/alpha. Quantitative live
EDR comparison requires actual KTX exports or another verified raw mechanism.
The focused fixture separately emits paired same-frame metrics/heatmaps with
raw linear units and an explicit fixed-headroom visualization; it is mechanism
evidence, not a completed live accepted-post-chain or owner visual certificate.

## Post-display prototype qualification before Home — retained history

The focused canonical Release build succeeds with the three affected CPU targets
and almetal tests. Actual pipeline/world compile commands use-O3/-DNDEBUG and
no-O0. Native API/GPU Validation is observed enabled in test output.

- New matrix:10548698assertions/3cases pass,20generated mode/failure combinations,
  including Temporal50/67/75, forward/reverseZ, SDR/EDR and0/.35/1/0. All zero
  arms have zero changed pixels; alpha/depth/unfiltered streams remain exact.
  Forty-eight paired CSVs and heatmaps are retained privately. Temporal75/.35
  authored SDR pattern differs by mean2.31779,p99.9=13.7097,max16.7009steps;
 12266/12288pixels change,zeroalpha mismatches. EDR headroom4-relative visualization
  gives1.27509/8.39044/12.1291steps,raw linear max.143555; these are deliberate
  pattern differences, not limits, JNDs or live scene acceptance.
- Six affected native suites pass: Temporal presentation/orchestration/scaler,
  EDR reconstruction/quality and legacy post-chain admission. The ordinary
  standalone CAS production-kernel control passes120assertions/1case.
- PPD838 retains the first failed48 submission-count assertions. Its fixture
  included a separately committed idle barrier; the corrected exact-one boundary
  is before that wait, without weakening output/history/pool assertions.
- Initial app architecture/signature checks pass346ARM64 files. A later test-only
  build regenerates app metadata, so a stale69942 verification argument correctly
  rejects its new69944version. That app is not launched; rebuild/re-identify the
  full app after final source selection, retain both failed and final receipts.

Home live execution, full same-frame raw exports, timing, layout and owner image
review remain pending at this checkpoint. No default change or FPS gain claimed.

## Fused candidate qualification — 14 December 2026

The source and test changes supersede the extra-pass prototype. Canonical fused
viewer and native-test builds pass. The final physical matrix passes
27660169assertions/4cases under observed Metal API/GPU Validation: all three
Temporal scales, both depth directions, SDR/EDR, live0/.35/1/0, exact raw history,
alpha/depth/source preservation, references, one resolve draw, unchanged target
plan, invalid-strength cancellation/recovery and bounded signed/nonfinite/HDR
inputs. The edge-case oracle normalizes by2^10 into the separately tested
standalone CAS, allowing only declared binary16 representation error.

Six affected native suites pass again with the fused shader, and the standalone
CAS production-kernel control passes120assertions/1case. UI CPU qualifications
remain applicable; no UI behavior changes after that qualification. The strict
source gate has0blocking findings. Harness passes51required files after compacting
the new recovery pointers to their160/180-line budgets; its earlier over-limit
failure is retained privately.

All144same-frame CSV populations and144heatmaps are retained. For the authored
Temporal75/35% forward-Z pattern, final SDR presentation differs by mean2.31405,
p99.9=18,max25display steps with10775/12288changed pixels. EDR's explicit fixed-
headroom4 visualization gives1.36402/9.85557/13.6996steps with12283changed pixels.
Resolved scene-HDR max difference is.335938radiance units. Every alpha comparison
is exact, and Off/restored-Off populations have zero difference. These are
intentional Class3 differences, not limits, JNDs or live scene acceptance. Export
filenames include display mode so both resolved-HDR populations remain separate.

The final production diff has no prototype-only target fields, standalone CAS
flags, extra pass, compare-only renderer instrumentation or abandoned tests. It
adds no per-world render owner/allocation path; the existing resolve's packet and
owners are reused. Independent design review established the placement/history
contract; final implementation and physical qualification were completed by the
integrator when delegated agents became unavailable. Helper worktrees are removed.

Fresh `origin/main` remainsdd766e9. The next boundary is exact-app verification,
normal-profile Home/Temporal75 live checks and owner visual acceptance. Defaults
remain0; no main merge, release, owner acceptance or FPS improvement is claimed.
