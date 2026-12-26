# Issue #18 lens-flare visibility coordinates

## Source baseline

- Integration base `f545f449af1fa64f4a4add1354be7ea6fc8253c1` on `codex/apple-silicon-metal`.
- Review branch `codex/issue-18-flare-visibility`.
- [GitHub #18](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/18) and PPD-635 are the scope and disposition records.

## Coordinate contract

At `1eb44bbd`, `generateLensFlareState` and `colorCorrect` use the same projected sun/moon UV because the original HDR and depth use an unjittered projection. The original visibility edge fade, angular footprint, history filter and disabled/hold/active-body lifecycle carry forward.

The native state still reads sharp, pre-reconstruction HDR and completed world depth. The native modern-sky shader reconstructs a ray from `texcoord * 2 - 1` on both axes using the actual jittered inverse projection. The separate sky-body vertex route negates clip Y before Metal viewport conversion. In either case a source UV for a direction is `0.5 + 0.5 * clip.xy / clip.w` in the shader's stored-image convention. `alMetalApplyTemporalJitter` adds `(2*jitter/extent) * clip.w` to clip XY. The visibility coordinate therefore adds `jitter/extent` to both axes using the actual HDR/depth extent. The final flare anchor and its edge fade stay unjittered.

The viewer supplies the raster offset only when the current world actually uses the jittered camera. Native, Spatial and early Linear fallback use a zero offset. A failed already-jittered world retains the existing transaction cancellation policy.

## Rendered verification

The production flare fragment samples authored HDR and depth containing a bright
disc and an asymmetric occluding edge. The fixture positions them using
`alMetalApplyTemporalJitter` and compares the renderer's compensated input
against the projected center, using matched phase, depth, and previous state.
It also exercises the old policy by omitting the offset from the same images.
The fixture measures the flare before reconstruction. The two reconstructors
execute in separate existing regression suites.

| Jitter policy | Input / output | Depth | Old-coordinate phases with target-luminance error >0.025 | Corrected phases matching all flare-state channels |
| --- | --- | --- | ---: | ---: |
| MetalFX 67% | 48×32 / 72×48 | Standard | 13/18 | 18/18 |
| MetalFX 67% | 48×32 / 72×48 | Reversed | 13/18 | 18/18 |
| Aurora 67% | 48×32 / 72×48 | Reversed | 18/18 | 18/18 |
| Aurora 67% after odd resize | 49×33 / 73×49 | Reversed | 14/17 | 17/17 |

The phase-matched comparison allows the legitimate discrete coverage changes
of a point-sampled image. Raw flare-target luminance and smoothed drive are
both checked in the two-pixel state. The Native, Spatial and early Linear
zero-offset controls also match. CPU tests cover window-edge fade, an
unjittered display anchor, held clean-plate history, and a one-time
sun-to-moon history invalidation. The existing GPU visibility/history/display
oracle covers the authored flare appearance and temporal response.

- M1 Max, macOS 27.2.1, Xcode 26.6. The `[lens-flare-jitter]` case passes
  1,270 assertions with `MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1`.
  The existing `almetal: world lens flare owns visibility history and display`
  case passes 651 assertions. Eleven selected CTest suites pass, including
  flare policy, post-chain, resource planning, MetalFX/Aurora inputs and
  presentation, Spatial presentation, history and transaction finalization.
- `tools/metal/doctor.sh`, `AL_METAL_BUILD_DIR=build-issue-15 AL_METAL_JOBS=8
  tools/metal/build.sh build`, `tools/metal/verify_app.sh`, and deep strict
  ad-hoc signature checks pass. The app contains 346 ARM64 slices. Strict GL
  source audit reports zero blocking uses across 3,655 first-party files.
- The exact app reached `STATE_LOGIN_WAIT` full screen with auto-login off
  and reported OpenHTJ2K 0.27.0 pixel decode. It closed normally. Original
  settings bytes and restorable metadata were verified. No live flare
  comparison was performed.

## Application identity and review

- Release `26.4.0.69550`, Alchemy Metal Flare Review.
- Application source `e679df57c52f2894c08895685c4933bff1841c3c`.
- Executable SHA-256 `4de1e2f8624cd41891ef7fe3c237bacc6b27dea4776f55acec75ad2df0eeaace`.
- Built-in metallib SHA-256 `e8dbb23be140015875b36164f7c5e6ede8f2c7b0d39e80d6920c6bdc8196ef0b`.
  The tests use the same shader bytes as the app. The patch adds no GPU
  passes, resource allocations or shaders.
- Private verification receipts are under `artifacts/metal/issue-18-flare-visibility`.
  Ready for independent source review. In-world perceptual severity remains
  unmeasured.

The owner approved reviewed head `061712662f` on 2026-11-28. Integrated into
`codex/apple-silicon-metal` and closed GitHub #18. The retained 69550 results
are the verification basis.
