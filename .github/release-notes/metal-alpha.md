Alchemy Metal Alpha 32 is an Apple Silicon preview for **macOS 26 or later**.

## See what the viewer renders and what reaches the screen

Open **Advanced → Performance Tools → Statistics Bar** to compare two rates.

- **Original FPS** counts new world frames the viewer successfully renders.
- **Displayed FPS** counts images Metal actually presents, including generated frames.

Both rates show one decimal place. The status bar shows Displayed FPS. Hover
over it to see both rates. The Statistics window also separates original frame
times from displayed pacing and shows how many generated images reach the screen
per second.

Frame-time variation, jitter and event counts now follow displayed images.
If you use automatic FPS tuning, it now judges performance from original frames.
Short updates between frames no longer make the viewer appear faster to the tuner.

## Reflection probe copies and rendering preparation

The **Probe copies** line in Advanced Graphics shows when optional reflection
probe copies are active or paused for memory pressure. Once memory has stayed
within budget for 30 seconds, the viewer can gradually restore the copies
without a restart.

This release also reduces CPU work when checking animation data, uploading
RGB textures and preparing projections with no camera jitter.

## Installation

Download the ARM64 application ZIP, extract it and copy the app to Applications.
The release also includes a SHA-256 checksum and build provenance. The preview
uses an ad-hoc signature. Developer ID signing and notarization are unavailable
for this package.

Frame interpolation remains an opt-in experiment for supported configurations
on macOS 27 or later. Standard rendering and SDR output remain the defaults.
