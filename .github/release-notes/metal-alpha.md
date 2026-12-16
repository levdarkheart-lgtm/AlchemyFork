Alchemy Metal Alpha 19 is an Apple Silicon preview for **macOS 26 or later**.

## Changes since Alpha 18

- Updates optional frame interpolation presentation and preserves translucent
  menus, HUDs and avatar labels on generated frames.
- Fixes toolbar auto-hide animation when input/network updates occur between
  rendered frames.
- Makes the existing FPS displays count presented real and generated frames.
  Statistics frame mean, median and jitter now use native presentation intervals;
  animation and adaptive-control clocks retain their existing timing.
- Uses the validated bounded AO blur automatically in eligible main views,
  retaining the original path for unsupported views and inputs.
- Keeps routine verbose renderer diagnostics behind diagnostic controls.

Frame interpolation remains an opt-in experiment, disabled by default. Broader
mode, pacing and latency qualification remains open; no general FPS or
input-latency improvement is claimed.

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
