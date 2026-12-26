# Issue #16 — Depth-of-field radius across world resolution modes

[GitHub #16](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/16) is
tracked as PPD-633. Implementation starts at `e7b82c236085f38ca772d675966b8e61650d1974`,
after the owner-approved #15 merge. The isolated review checkout and Release
build cache are reused sequentially. The #15 branch and 69539 app are preserved.

The original Alchemy `dofCoFUtilF.glsl` at `97d0b8a20e` describes the signed
circle of confusion in screen pixels and clamps it with `CameraMaxCoF`.
`CameraDoFResScale` separately controls gather resolution and combine response.
The Metal viewer retained the angle computed from the raw window. The gather
and near-focus transition divide pixel offsets by scene dimensions. A reduced
scene is later reconstructed to the same world viewport, so an unchanged
pixel radius spreads over more displayed pixels.

DoF should use the actual final world viewport, including ordinary snapshot
overrides, and retain its focal transition and authored optics. CoC, the cap,
shape and blend policy stay in output pixels. The post effect samples scene
textures by converting an output-pixel offset to normalized coordinates once.
Scene and depth descriptors and the separate gather resolution still govern
texture allocation and sampling density. Non-DoF users of the old drawable
angle have separate contracts.

## Implementation and result

The DoF scene packet carries the same raw world-viewport dimensions as final
presentation. The viewer computes `tan(vertical FOV / output height)` at
scene assembly. The renderer still sizes its gather from the actual source
and `CameraDoFResScale`. The shader converts each near/far gather offset and
near-focus transition offset from output pixels to UV. Shaped apertures use
the output aspect. The optical clamping, blend, shape and tap-count formulas
and pre-reconstruction placement are retained. Standalone calls may omit
both output dimensions for a same-size source. A partial extent fails before
target allocation.

A reversed-perspective authored fixture places a fixed lens and focus
between known near and far planes. Vertical and horizontal HDR edges give a
10–90% edge-spread measurement in output pixels. The old-offset control
supplies the scene extent to the offset calculation while keeping the
optics and quality settings fixed. This reproduces the old offset law in
the same renderer. These are horizontal far-edge examples at 157×121,
70% DoF gather and a 32 px cap above the computed CoC.

| Mode | Scene | Old offsets | Corrected |
| --- | --- | ---: | ---: |
| Native reference | 157×121 | 24.09 px | 24.09 px |
| 50% Linear | 79×61 | 47.78 px | 24.21 px |
| 67% Aurora | 105×81 | 35.96 px | 24.09 px |
| 75% Spatial | 118×91 | 32.06 px | 24.10 px |

Across 104 rendered profiles and both axes, the largest corrected
difference from matched Native was 0.4352 output px. The predeclared bound
is two source texels projected into output space, allowing source-edge
rounding, nearest taps and gather interpolation. The matrix uses all nine
saved modes at the odd 157×121 viewport, then four representative modes at
177×139. It covers near/far, clamped and unclamped radii, 70% and 100% DoF
gathers, refocus, disabled near-blur, and a malformed extent. The
renderer outputs are measured before any reconstruction. The focused case
passed 1,667 assertions with Metal API and GPU validation.

Actual MetalFX 50/67/75 and Aurora reconstruction fixtures separately
consume their scene-sized DoF outputs and verify RGB defocus, glow-alpha
retention and output-size presentation. Native Spatial and post-chain
regressions exercise downstream presentation. Reconstructed image quality
may differ with sampling density and history. The footprint measurements
do not assess in-world motion, final reconstructed image equality or FPS.

## Verification and application identity

The M1 Max Release build 26.4.0.69542 is pinned to
`89261ac278ae175ecc55ba8e6820e62ab1353775`. Executable SHA-256 is
`8911c7596c3dca614d97686ebda6e1936e633758c5057865499a2ce246d5b7b0`.
The built-in metallib SHA-256 is
`8f2e9fbf434edb8855abfef320c1e6c7ca440dab42880c317133125a97a9862e`.
The test bundle used those same shader bytes.

- `tools/metal/doctor.sh`, Release `tools/metal/build.sh build`,
  `tools/metal/verify_app.sh`, deep strict ad-hoc signature and all 346 ARM64
  slice checks passed. Strict OpenGL audit found zero blocking uses across
  3,655 files.
- Nine CTest suites passed, including legacy post-chain admission, DoF
  finalization, temporal presentation/orchestration, Aurora inputs, Spatial
  presentation, post-chain parity, resource planning and CPU finalization.
  Metal tests ran with `MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1`.
  The original HDR gather/combine reference separately passed 2,493
  assertions. The new measurements are in the `[dof-world-resolution]` case.
- The chosen formula retains the optical tap-count policy and the existing
  passes and allocations. No component timing or live FPS measurement was
  needed for the unit correction.
- The application reached the full-screen login screen with auto-login off,
  reported OpenHTJ2K 0.27.0 pixel decode, and closed. Original settings
  bytes and restorable metadata were verified. Live DoF appearance remains
  for owner review. Private receipts are in `artifacts/metal/issue-16-dof-resolution`.

Ready for independent review on `codex/issue-16-dof-resolution`. The app
source commit precedes the test and documentation handoff.

On 2026-11-28 the owner approved integration of reviewed head
`15826159a3cc6f5cc05ec160ebf9cdecaebaeb72` into the usual Metal branch.
This records review acceptance alongside the retained 69542 evidence.
