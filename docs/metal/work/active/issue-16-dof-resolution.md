# Issue #16 — Depth-of-field radius across world resolution modes

[GitHub #16](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/16) is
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
