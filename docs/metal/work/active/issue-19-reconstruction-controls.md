# Issue #19 effective antialiasing and sharpening controls

[GitHub #19](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/19)
is tracked as PPD-636. Starting point is approved integration
`a542a70075bef4b8b1323a01907a7a504f30cb92`; the #18 branch and build 69550
are preserved.

The original viewer at `1eb44bbd` filters the Advanced Graphics AA menu by
GL program availability and disables its CAS for vintage mode. Its post
chain applies its chosen FXAA/SMAA and CAS; Lightbox directly edits the CAS
value. It has no reconstructed main-view status. The Metal equivalent
publishes effective reconstruction after successful ordinary main-world
final presentation. Native and Linear run separate AA and CAS. Spatial
requires a completed AA image, and bypasses CAS. MetalFX Temporal and
Aurora supply AA and bypass CAS. Existing pass selection and graphics
settings bindings remain authoritative.
