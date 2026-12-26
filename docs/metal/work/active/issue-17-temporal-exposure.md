# Issue #17 — Temporal reconstruction exposure

[GitHub #17](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/17) is PPD-634.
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

## Implementation

The viewer computes display exposure admission once before temporal encoding
and shares the static multiplier and exact current adapted texture with
display post. The temporal pack writes their product to a pooled R16Float
texel before native command access. Static-only exposure uses a 1×1 clear.
Unity without adaptation uses the existing backend defaults. Values round
to R16Float for reconstruction. Display retains its original float
multiplication and therefore its existing precision. Tone-map mix and grade
parameters are handled later. The hint does not scale the reconstructed HDR
or the optical effects applied afterward.

MetalFX declares the actual hint generation as a resource read and binds
it with automatic MetalFX exposure disabled. Aurora's integration dispatch
copies the existing constants and replaces the exposure word from the same
texel. The pinned renderer passes consume this constant buffer. Each pending
command uses a completion-safe parameter slot. Upstream shaders are unchanged.

A late preparation or reconstruction failure cancels the existing main-post
transaction and drops the unpublished adaptation. Required-world exposure
writer receipts are retained through completion and checked without waiting,
including if the next view selects a different backend. A failed receipt
invalidates retained exposure history. The new code adds at most one 1×1
pack or clear encoder when a hint is needed, and one constants dispatch for
Aurora. Logical storage is one two-byte exposure texel per needed world plus
208 bytes per Aurora parameter slot. These are logical payloads, not native
allocation sizes. Stable slot counts are governed by in-flight completion.
There is no readback or additional command submission in the viewer path.

## GPU checks

The `[temporal-exposure]` cases passed 333,324 assertions on M1 Max
with Metal API and GPU validation. The MetalFX wrapper matched the direct
native call at 1×, 4×, 0.125×, and 2×; the unit-hint control differed by
up to 0.08594 RGB in that fixture. The isolated constant-color frame
retained its linear HDR level. The GPU meter and pack readback for five
worlds returned 0.50000, 0.14026, 0.11102, 1.21777, and 2.00000. Those
steps cover static and adapted exposure, a bright/dark transition,
compensation, meter selection, and odd resize. Display matched the
single-exposure reference to within one RGB10 code. Reconstruction history
reset only at first use and resize.

Aurora read back its actual bound GPU parameter at 0.50000, 1.19824, and
1.26270 in the submitted worlds, matching each source texel. The
intentional abandoned world submitted no reconstruction or adaptation.
Recovery started from EV zero and the next world adapted from the
successfully submitted history. Flat HDR plateaus retained their brightness
through reconstruction. These checks do not attribute any previous
water, glass or foliage symptom to exposure.

The same direct MetalFX case with `MTLFX_EXPOSURE_TOOL_ENABLED=1` produced
no observable response distinct from the validation run. Apple's debugger
overlay could not be corroborated in this offscreen classic-scaler setup.
The GPU texture, vendor parity and parameter checks supply the evidence here.

## Application and live verification

Release build 26.4.0.69546 is pinned to
`6fb5888547e17ff0c53599fb7210591304a240ea`. Executable SHA-256 is
`fd7938eec1da76cd6e527fde7a7d4f2858250592ebd278eb0b582d7155298224`.
Built-in metallib SHA-256 is
`e8dbb23be140015875b36164f7c5e6ede8f2c7b0d39e80d6920c6bdc8196ef0b`.
The test bundle uses those same shader bytes.

- Release build, strict ad-hoc signature and all 346 ARM64 slice checks
  passed. Strict OpenGL audit found zero blocking uses across 3,655 files.
- Thirteen CTest suites passed with Metal validation where applicable,
  covering exposure transitions, both reconstructors, history,
  cancellation, presentation, Spatial, tile sampling, water and glass.
- Four Aurora provenance tests passed. The tool suite passed 198 tests
  with one existing skip. The first interpreter lacked NumPy. The rerun
  used the host's pinned NumPy and the QA environment's pinned PyYAML
  together, with no repository tool change.

In one full-screen Home session, `RenderExposure` read back 1.25,
automatic exposure and HDR were enabled, and combined main lighting
was off. Both effective backends reconstructed 2304×1446 to 3456×2168.
A five-second window for each joins current-world publication, successful
main-post completion and matching UI selection.

| Effective backend | Joined worlds | Frame range | Join exclusions |
| --- | ---: | --- | ---: |
| 67% MetalFX Temporal | 140 | 484–623 | 0 |
| 67% Aurora Temporal | 126 | 885–1010 | 0 |

The session logged 194 contention drops overall. The joined windows each
contain consecutive frame IDs. This proves live publication and mode
switching with the exposure settings active. Numerical GPU exposure
readback was confined to the offscreen fixtures. No live brightness,
cost or FPS comparison was conducted. OpenHTJ2K 0.27.0 was the active
pixel decoder. The viewer was closed, and the original settings bytes
and restorable metadata were verified. Raw evidence stays private in
`artifacts/metal/issue-17-temporal-exposure`.

Ready for independent review on `codex/issue-17-temporal-exposure`.
The application source commit precedes this documentation handoff.

On 2026-11-28 the owner approved integration of reviewed head
`2c1a5b72f8656faab3675ca85cc78be005fadd9f` into the usual Metal branch.
This records review acceptance alongside the retained 69546 evidence.
