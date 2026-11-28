# Issue #17 — Temporal reconstruction exposure

[GitHub #17](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/17) is PPD-634.
The base is `e9d8fa5a5c33a789d569a32f9cc50b29bcd81e4d` after the approved
#16 merge. The isolated review checkout and Release cache are reused
sequentially. Build 69542 and its issue branch are preserved.

The original viewer at `97d0b8a20e` meters the scene, adapts an exposure map
and applies its red-channel multiplier with the clamped static
`RenderExposure` during color correction. The native meter/history retains
that contract, including compensation, EV bounds, metering, asymmetric
adaptation speeds, fixed EV zero on classic-sky policy and epoch-aware
admission. SceneHDR remains unpreexposed. Display multiplies linear RGB once
when HDR tone mapping is active. Color grading and tone-map curve mix are
separate. A bypass uses unit exposure.

MetalFX receives an exposure hint in a 1×1 R16Float texture as declared in
the installed classic SDK. Its pre-exposure divisor remains one.
Aurora applies the current exposure for reconstruction-space comparisons
and removes that exposure when writing results and scene-linear history.
Old and new samples normalize with the same current multiplier. The
pre-exposure ratio remains one because history and new color both remain
unpreexposed. See [Apple's integration guidance](https://developer.apple.com/videos/play/wwdc2025/211/)
and the [FSR 3.1 exposure contract](https://gpuopen.com/manuals/fidelityfx_sdk/techniques/super-resolution-upscaler/#exposure).
