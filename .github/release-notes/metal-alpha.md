Alchemy Metal Alpha 15 is an Apple Silicon preview for **macOS 26 or later**.

## Changes since Alpha 14

- The Object edit panel keeps its divider inside the tab when switching between
  General and Object.
- Opaque lighting keeps four-ray screen-space reflections. The tracer and
  lighting resolve share the reflection result within the same GPU tile, and a
  conservative depth bound reduces tracing work.
- Opaque lighting evaluates packed spherical harmonics more efficiently for
  certified automatic sphere probes.
- Ordinary forward PBR alpha uses a spill-free shader for certified single-slot
  draws with High shadows. Water-contact and other draws retain their existing
  paths.

On M1 Max, the forward-alpha change matched stock HDR, depth and stencil in native
validation. It saved **1.00 ms** in a selected frozen replay and **0.79 ms** of GPU
activity in the complete live opaque and optical post command. Presented frame
delivery matched restored stock.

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
