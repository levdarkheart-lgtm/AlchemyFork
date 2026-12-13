Alchemy Metal Alpha 16 is an Apple Silicon preview for **macOS 26 or later**.

## Changes since Alpha 15

- Ordinary opaque lighting uses the qualified automatic-sphere probe traversal
  path while preserving probe contributions and the reference arithmetic.
- Native local lighting skips certified behind-eye lights and applies tighter
  conservative bounds to supported lights crossing the eye plane.
- People icons refresh correctly when staged texture uploads become available.
- Selected upstream fixes improve avatar appearance reload, material-response
  limits, local mesh preview and validation, manual texture reload, and closing
  360 Capture. Material-preview alpha no longer contributes to bloom glow.
- The public PFFFT dependency source is fetched from a pinned Git mirror for
  native build bootstrap.

## Optional rendering controls

Advanced Graphics now offers **SSAO resolution: Full or Half**. Half computes AO
and its filtering at half width and height, with depth-aware reconstruction; sun
visibility keeps its full-size target. Full remains the default and reference.

Develop → Render Tests retains **Unshadowed Projector Batching (Performance
Experiment)** and **Coarse Exposure Meter (Performance Experiment)**. Both are
OFF by default and retain the reference paths. Eligibility and fallback depend
on the active view and rendering mode. The coarse meter can change automatic
exposure, and Half SSAO is a quality trade. No general or combined FPS increase
is promised for these options.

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
