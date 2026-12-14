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

## Implementation contract and ownership

Root owns pipeline/backend/MSL, canonical build, integration and this ledger.
Independent UI agent owns settings/preferences/status/presets and affected CPU
regressions in a separate worktree. Independent GPU agent owns one focused native
regression file. Read-only design review checks resource/history/display contracts.
The integrator reviews/cherry-picks scoped commits and removes helper worktrees.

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

## Explicit allocation-policy limit

Positive strength adds one CAS pass and ordinary per-pass CPU/native encoding
objects. The existing pool reuses GPU backing but allocates render-target
wrappers; pass/encoder owners also allocate. Tests require steady pooled backing
reuse and no target acquisition after opaque Temporal encoding. They do not prove
CPU allocation freedom or measure that CPU cost. The owner's strict no-new-
per-frame-allocation gate remains open; no waiver or merge-ready claim follows.
Removing all those objects would require a separately qualified lifetime/encoder
reuse change, not a generic pool rewrite hidden in this sharpening enhancement.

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
