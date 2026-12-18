Alchemy Metal Alpha 22 is an Apple Silicon preview for **macOS 26 or later**.

## Changes since Alpha 21

- Fixes Destinations content changing scale during hover by retaining requested
  browser zoom before plugin creation and across plugin recreation.
- Adds **Develop → Rendering → Evenly Distributed Four-Ray SSR (Experiment)**.
  This optional sampling pattern reduces peppering on some rough reflective
  opaque PBR surfaces. It starts OFF each session and retains the original path
  for comparison; other materials, views and ray counts keep their existing rules.
- In one matched Home view, four OFF/ON/OFF Frame Profiles per arm measured
  combined-lighting fragment-stage medians of 14.73 / 12.05 / 14.81 ms. This is
  about 2.7 ms less stage time with the SSR option ON, not a whole-viewer FPS result.

Frame interpolation remains an opt-in experiment, disabled by default. Broader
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
