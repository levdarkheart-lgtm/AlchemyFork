Alchemy Metal Alpha 18 is an Apple Silicon preview for **macOS 26 or later**.

## Changes since Alpha 17

- Uses the optimized Apple GPU shader implementations directly, including the
  updated Aurora shader modules. No general FPS increase is claimed.
- Applies the accepted animated-texture pool stabilization and history fixes
  automatically in MetalFX Temporal 50%, 67% and 75%. Aurora keeps its own policy.
- Adds optional output sharpening for MetalFX Temporal.
- Removes Half SSAO, Coarse Exposure Meter and Unshadowed Projector Batching.
  Full-resolution SSAO, full exposure metering and normal projector rendering
  remain available.

Frame interpolation remains an opt-in experiment, disabled by default; its
presentation pacing is still under investigation.

## Rendering and installation

**Standard rendering and SDR output remain the defaults.** To try HDR on a capable
screen, use Advanced Graphics → Display output → Automatic HDR (EDR) and check
the reported headroom. Snapshots and exports retain their SDR representation.

Optional world-resolution modes include 50% Linear and 50%, 67% and 75% MetalFX
Spatial or Temporal. Scaled modes keep the interface at native resolution and
retain full-size shadow budgets. Experimental 67% Aurora Temporal has its own
sharpening control. Unsupported views report their effective fallback.

This preview uses native Metal rendering and OpenHTJ2K for texture pixel decoding.
Apple IM translation, parcel music, WebRTC and media functionality are retained.

The download is an **ad-hoc-signed ARM64 application ZIP** with a SHA-256 checksum
and build-provenance JSON. Developer ID signing and notarization are unavailable
for this package. Extract the ZIP and copy the app to Applications. The hosted
workflow builds and verifies the package. Local GPU qualification is recorded
separately.
