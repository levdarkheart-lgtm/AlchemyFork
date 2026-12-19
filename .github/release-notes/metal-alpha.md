Alchemy Metal Alpha 24 is an Apple Silicon preview for **macOS 26 or later**.

## Changes since Alpha 22

- Frame interpolation now supports **50%, 67% and 75% MetalFX Spatial**. It uses
  the existing motion/depth path and preserves the interface at native resolution.
- Moves **Frame interpolation (Experimental)** to **Preferences → Graphics →
  Advanced**. The checkbox is available only when the effective rendering path
  and device support it; Standard and other unsupported paths keep it disabled.
  Changing to an unsupported mode safely deactivates interpolation.
- Uses the accepted evenly distributed four-ray SSR sampling automatically on
  eligible opaque PBR surfaces. The experiment switch is removed; other materials,
  views and ray counts keep their existing rules.
- Pins hosted native builds to Xcode 27.2 and verifies that the packaged executable
  was compiled with macOS SDK 27 or later. The minimum runtime remains macOS 26.

Frame interpolation requires **macOS 27 or later** and remains an opt-in
experiment, disabled by default. Broader
SSR motion/material quality and interpolation mode, pacing and latency
qualification remain open; no general FPS or input-latency improvement is claimed.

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
