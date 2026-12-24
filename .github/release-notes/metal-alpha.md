Alchemy Metal Alpha 30 is an Apple Silicon preview for **macOS 26 or later**.

## Metal rendering and performance

- Reflection probe updates now skip geometry outside the probe view and reuse validated calculations. This reduces CPU work and can improve frame pacing and camera responsiveness in complex scenes.
- An optional texture optimization can reduce severe hitches in texture-heavy scenes. It uses additional GPU memory and may soften fine details in reflections.

## Reflection probe settings

In **Debug Settings**, set the values below and restart the viewer for changes to take effect. Guarded textures are experimental and off by default.

| Mode | `RenderMetalProbePreparation` | `RenderMetalGuardedProbeTextures` |
|---|---|---|
| Default | TRUE | FALSE |
| Experimental texture optimization | TRUE | TRUE |
| Original rendering | FALSE | FALSE |

## Other changes since Alpha 29

- Corrected the Highlights control's response to bright whites and HDR content.
- Restored Tab navigation through Lightbox settings.

## Installation

Download the ARM64 application ZIP, extract it and copy the app to Applications.
The release also includes a SHA-256 checksum and build provenance. The preview
uses an ad-hoc signature. Developer ID signing and notarization are unavailable
for this package.

Frame interpolation remains an opt-in experiment for supported configurations
on macOS 27 or later. Standard rendering and SDR output remain the defaults.
