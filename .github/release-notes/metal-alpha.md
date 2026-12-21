Alchemy Metal Alpha 26 is an Apple Silicon preview for **macOS 26 or later**.

## Changes since Alpha 25

- Uses **pnj2k 0.3.0** as the required texture pixel decoder, with no experimental
  switch or automatic decoder fallback. OpenJPEG continues header parsing and
  encoding; the compressed texture cache remains compatible.
- Keeps decoded previews in a separate, UUID-validated cache. Legacy previews
  are preserved before shared cache slots can change.
- In a Home comparison on M1 Max, decode-call wall time fell about **46%** and
  decoder admission wait fell about **83%**. The sampled loading queues settled
  at roughly 33–35 seconds with either decoder: no end-to-end loading-time or FPS
  gain is claimed. Decoded images still waited for downstream creation/upload.

Group and conference IM translation from Alpha 25 is retained, including per-chat
language choices and continuity when adding participants to a direct IM.

## Rendering and installation

Frame interpolation requires **macOS 27 or later** and remains an opt-in
experiment, disabled by default. **Frame interpolation (Experimental)** is in
**Preferences → Graphics → Advanced** and is available only when the effective
rendering path and device support it. MetalFX Spatial interpolation supports
50%, 67% and 75%; changing to an unsupported mode safely deactivates it.

Eligible opaque PBR reflections use evenly distributed four-ray SSR sampling
automatically. Broader SSR motion/material quality and interpolation pacing and
latency qualification remain open; no general FPS or input-latency improvement
is claimed.

**Standard rendering and SDR output remain the defaults.** To try HDR on a capable
screen, use Advanced Graphics → Display output → Automatic HDR (EDR) and check
the reported headroom. Snapshots and exports retain their SDR representation.

Optional world-resolution modes include 50% Linear and 50%, 67% and 75% MetalFX
Spatial or Temporal. Scaled modes keep the interface at native resolution and
retain full-size shadow budgets. Experimental 67% Aurora Temporal has its own
sharpening control. Unsupported views report their effective fallback.

This preview uses native Metal rendering and pnj2k for texture pixel decoding.
Parcel music, WebRTC and media functionality are retained. Hosted packages use
Xcode 27.2 and verify SDK 27 or later; the minimum runtime remains macOS 26.

The download is an **ad-hoc-signed ARM64 application ZIP** with a SHA-256 checksum
and build-provenance JSON. Developer ID signing and notarization are unavailable
for this package. Extract the ZIP and copy the app to Applications. The hosted
workflow builds and verifies the package. Local GPU qualification is recorded
separately.
