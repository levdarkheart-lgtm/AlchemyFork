# Issue61 — full HDR compatibility review

Owner acceptance update, 2026-12-07: tested combined69825/source70e is accepted
with explicit main-merge authorization. This dated report below retains the
original69821 qualification and limits;800precision/806input/807projector remain
separate follow-ups. No external-display/sleep-wake/FPS result is invented.


The owner rejected candidate69818's mandatory Native100/AA-off/CAS0/grading-off
setup. The replacement locally integrates retained quality features into linear
EDR output. No architectural reason to disable those features was established.
This is a functional review candidate, not an all-quality-gates-passed release:
PPD800's stricter physical-RGB numerical target still fails and remains visible.
No push, merge, release or owner visual acceptance is claimed.

## Exact candidate

- Source: `49810d07fd34c35152374feac76fad7a25fc840f`, based on current main
  `7101b076afacf38242df26d15cb73d31b70e45ab` and the retained initial implementation.
- App version: `26.4.0.69821`; executable SHA256
  `e5941ce6df1b31b64e4933a53e864df68644d5fa81065f319e0c0d7c8aed1fc0`.
- Private local package:
  `/Users/dekstroza/Alchemy-candidates/issue-61-full-hdr-review-20261207/`.
  Its executable `Start Viewer.command` invokes the established Python wrapper,
  remembered normal AlchemyNext login and private Home destination. Launch
  applies no graphics/quality overrides and enables continuous byte-zero log watch.
- Host: Apple M1 Max, ARM64, macOS27.2.1(26B131). Canonical complete viewer/native
  build0;346ARM64 Mach-O checks, exact embedded source, owned graphics imports,
  OpenHTJ2K receipt and deep/strict ad-hoc signature checks pass. No DeveloperID,
  notarization or public tag claim. Matching dSYM and executable UUID is
  `77DB4B37-1256-39D9-B6CB-A6D73BFD90F8`; DWARF SHA256
  `a816972ad402c44717896c1d47d0bee165b92631b40384bfe85490b14c27b4df`.
  Actual runtime decoder is OpenHTJ2K0.27.0;
  the OpenJPEG runtime remains parsing/encoding support.

The initial restricted app remains unchanged in its original package. The main
branch and the accepted viewer are unchanged; HDR's shipping default stays SDR.
The owner's profile currently selects Automatic HDR, independently of that default.

## Retained features and explicit color contracts

| Path | Implementation and evidence |
| --- | --- |
| Native/linear and Spatial | Float linear display/presentation owners; fixed64 normalization into legal Apple Linear0–1 processing, explicit rescale before effects. Same descriptor/resource/opaque-command contracts; ordinary SDR Perceptual unchanged. Home75%Spatial active withFXAA/grading. |
| Temporal/Aurora | Remain scene-linear before display, using existing exposure hint, history and resource contracts. Pre-acquire float display/presentation/reference owners. Native joined commit/cancellation tests and Home75%Temporal/67%Aurora, including regional environment, pass. |
| AA/CAS | FXAA/SMAA retain all quality controls, perceptual guides and linear HDR payload; original stencil/predication/SamplePath contracts remain. CAS has explicit finite HDR range. Native positive-work tests and HomeNative+SMAA+CAS.4 check pass. Temporal/Aurora retain their existing reconstruction-controlled AA/sharpening policies. |
| Tone mapping/grading | Preserve selected type/strength and original creative SDR reference; explicitly extend LUT boundary cells and curve endpoints for actual unclipped RGB highlights. Native tests cover7tone maps, mixes, H1/near1, exposure, gain/hue/vibrance and identity/black/colored/extreme LUTs/curves. |
| Effects/RLVa | Existing bloom/DoF/flare/dirt/chroma input remains; linear display variants retain lens/vignette/CVD/grain/dither/preview and RLVa tint/blur. Late cutout coverage comes from its original plane, not FXAA/CAS/MetalFX alpha. |
| References/inspection | Float stills preserve highlight bits. SDR reference texels decode before EDR bilinear gathering; ordinary SDR keeps its original filtering. Scopes/monitor explicitly project to SDR analysis; live output stays HDR. Actual pixel-color inspection works in Home regional Aurora. |
| Snapshots | Independent encoded SDR offscreen product, retaining coverage/UI/export semantics without reconfiguring the live HDR surface. Native exact-color/UI fixture plus actual source contracts pass; one live3456×2168 24-bit BMP saves while HDR stays active. |
| Lifecycle | Headroom changes advance display compatibility epoch; retained depth and exact-color contexts use the complete format/linear/epoch/actual-surface tuple. Native surface/retained/selection/reload checks and normal runtime/Quit pass. |

The artistic HDR rendition is explicit, not an inference that arbitrary SDR LUTs
have a uniquely defined out-of-domain intent. U follows the exact creative SDR
chain; V retains actual unclipped RGB excess through an extended chain. Their
headroom blend and per-channel shoulder retain H1 SDR behavior and finite range.
No gain is stored in coverage alpha. See the [implementation contract](../work/active/issue-61-hdr-feature-compatibility.md).

## Verification and retained failures

Fourteen affected native suites pass under Metal API/Shader Validation (48.70s),
including13quality,11grading,11output and3joined reconstruction families.
Four additional native safety suites pass (surface/resource, selection, shader
reload, utility reload); five actual-source snapshot/retention CPU checks pass.
The documentation harness and strict owned-GL lexical gate pass. Static/source
proof is not exhaustive runtime or third-party subprocess graphics proof.

Retain all failures: initial skipped grading/tone strength, grain guide behavior,
stale exact-half/unsupported-format and transaction-settlement assumptions,
test-only nonexistent UI public call, reference-edge red control and document
harness failures. PPD804's actual edge red control fails4/69assertions with a
storage difference.276123; the correction passes all reference variants. These
receipts are private under `artifacts/metal/issue-61-20261206/`.

### Spatial numerical precision — PPD800 stays open

Apple supports Linear/HDR Spatial processing; its documented Linear input is0–1.
[Apple's Spatial integration guidance](https://developer.apple.com/videos/play/wwdc2022/10103/)
also prefers post-tonemap, antialiased data. Direct vendor controls confirm our
wrapper reproduces native output. RawHDR mode has much larger high-value loss
and is rejected; it is not left as a dormant shipping path.

Fixed64 Linear is the least-error documented integration tested. Its worst
retained physical highlight error is about0.65%, still outside the unchanged
`max(.004, reference*.004)` physical-RGB target. The active native suite passes
3/4cases and fails2,640/273,269assertions in that quality case. There is no
all-tests-pass claim, tolerance relaxation, arbitrary gain or hidden skip.
CPU unit-field compensation was stopped because variable-content results did
not support a descriptor-only explanation. No Apple internal kernel cause is proved.

For context only, applying the same numerical formula after extended-sRGB
encoding passes all50retained constant cases/407,775RGB components. Encoded
reference-white error is.0025801 versus ordinary SDR Perceptual's.0029297.
This is a separate domain analysis, not a replacement physical target, JND test,
perceptual-uniformity claim or proof of invisible error. Preserve both results;
owner display/quality acceptance remains pending. Official guidance/known-issue
search, code/binary hashes and raw planes stay in the private precision report.

## Actual Home session and cleanup

Run `20261207T091716Z` binds the exact69821 executable/source and normal profile.
Native fullscreen is activated through AX; HUD/renderer observe3456×2168.
The startup FullScreen control remains0 and is not fullscreen proof. Ordinary
Midday is actively applied with the source-verified `World.EnvSettings/noon`
callback, distinct from `legacy noon`; regional environment is also selected
for a focused correctness check, then ordinary Midday restored. Menu checkbox
readback remains unavailable; native canvas clicks did not open the menu, so no
unchecked-menu attestation is made. No camera transform or avatar counts are
collected for the study.

Initial profile still had the rejected restrictions. Per owner direction it is
restored to75%Spatial,FXAAUltra,CAS.4stored,grading enabled and tone strength.7;
Automatic HDR remains the owner's selected mode. Actual UI/LEAP and renderer
logs verify Spatial,Temporal,Aurora andNative/SMAA/CAS phases. Pixel-color overlay
works and a regular SDR BMP is produced; native/macOS decoder checks its format/
extent. Export-preview tools failed, so no additional live export pixel/aesthetic
comparison is claimed. Private fullscreen screenshots show live retained quality
and regional Aurora/HDR; screenshots do not prove physical HDR luminance.

Normal Quit is requested through source-verified LLAppViewer.requestQuit. PID is
gone; the watcher retains identical bytes throughGoodbye, with no gap detected.
End reason is `process_identity_unavailable`, not a numeric exit receipt.
7886INFO/169WARNING,0ERROR/FATAL/crash indication; all sampled main/scheduler
failure/cancel fields0 and0/40505UI batch rejection. All102 exactness-withheld
rows lack main-presentation ownership; they do not prove failed main exposure.
No command/allocation/archive-save warning is found; absence of an archive
message does not prove a disk save. Asset/material403, poll timeouts/malformed
responses, mirror warming and bridge warnings stay distinct unresolved leads,
without new HDR attribution. The private final audit preserves caller evidence.

Persisted normal quality is independently read back afterQuit, resolving omitted
controls from exact source defaults. Offline analysis occurs with the viewer
closed. Physical external SDR-display movement, sleep/wake, exhaustive live
widgets/glyphs, performance comparison and owner visual acceptance remain unrun.
No FPS improvement or full product release qualification is inferred.
