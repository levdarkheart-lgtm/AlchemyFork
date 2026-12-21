Alchemy Metal Alpha 25 is an Apple Silicon preview for **macOS 26 or later**.

## Changes since Alpha 24

- Adds native Apple translation to group and conference IMs, with the same
  **Send in**, **Receive in** and **Write in** choices as direct IMs.
- Keeps your language choices when you add a participant to a direct IM.
  Incoming messages from each participant are detected and translated separately.
- Preserves drafts when translation cannot finish and prevents late results from
  sending into a different conversation. Original incoming messages stay visible.
- Your outgoing original and its translation appear together in the live group
  conversation. Saved group transcripts retain the text that was sent.

Translation uses installed on-device Apple language models and remains optional
for each conversation. Use **Languages…** in the chat's translation controls when
a needed model is missing.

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

This preview uses native Metal rendering and OpenHTJ2K for texture pixel decoding.
Parcel music, WebRTC and media functionality are retained. Hosted packages use
Xcode 27.2 and verify SDK 27 or later; the minimum runtime remains macOS 26.

The download is an **ad-hoc-signed ARM64 application ZIP** with a SHA-256 checksum
and build-provenance JSON. Developer ID signing and notarization are unavailable
for this package. Extract the ZIP and copy the app to Applications. The hosted
workflow builds and verifies the package. Local GPU qualification is recorded
separately.
