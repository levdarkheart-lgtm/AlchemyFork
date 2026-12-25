Alchemy Metal Alpha 31 is an Apple Silicon preview for **macOS 26 or later**.

## Smoother camera turns in crowds

The viewer now avoids a severe stutter that could happen when you turned the
camera in a crowded scene. Crossing one compass heading used to make the viewer
redraw many distant avatars at once, even during a small turn. The fix is
automatic and keeps your current graphics and avatar settings.

## Installation

Download the ARM64 application ZIP, extract it and copy the app to Applications.
The release also includes a SHA-256 checksum and build provenance. The preview
uses an ad-hoc signature. Developer ID signing and notarization are unavailable
for this package.

Frame interpolation remains an opt-in experiment for supported configurations
on macOS 27 or later. Standard rendering and SDR output remain the defaults.
