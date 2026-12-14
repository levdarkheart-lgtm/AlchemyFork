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
  public binary cache; no copied CMake/object tree. Initial full build is running.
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
