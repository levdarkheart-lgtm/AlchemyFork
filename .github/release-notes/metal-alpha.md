Alchemy Metal Alpha 14 is an Apple Silicon preview for **macOS 26 or later**.

This release packages the accepted native Metal viewer fixes on `main`:

- Optional HDR display output works with the selected tone mapping, colour grading,
  antialiasing and reconstruction while keeping interface white unchanged.
- HDR status now reports effective headroom and distinguishes active HDR, macOS
  suppression and unavailable highlight range. macOS controls available headroom;
  at 1× there is no highlight extension. The initial trigger of the recovered macOS
  headroom stall remains unknown.
- Terrain geometry that is not ready for a probe shadow is omitted from that
  capture without cancelling the main view.
- Accepted maintenance fixes cover WebRTC retry and lifetime handling, malformed
  hull/glTF bounds, seated region crossings, minimized inventory focus, conference
  rejection and ping timing.

**Standard rendering and SDR output remain the defaults.** To try HDR on a capable
screen, use Advanced Graphics → Display output → Automatic HDR (EDR) and inspect
its effective status. Snapshots and exports retain their SDR representation.

Optional world-resolution modes include 50% Linear and 50%,67% and75% MetalFX
Spatial or Temporal. Scaled modes keep the interface at native resolution and
retain full-size shadow budgets. Experimental 67% Aurora Temporal has its own
0–100 sharpening control. Unsupported views report their effective fallback;
selected mode labels alone do not prove active reconstruction.

Local HDR qualification includes 26 native cases with Metal API/Shader Validation,
three affected CPU suites and two normal-profile sessions with complete log watch
and normal shutdown. Actual window captures distinguish HDR highlights above
ordinary white from the explicit SDR control. These observations belong to the
recorded local candidates; the hosted package records its own exact source,
executable and shader identities. The publication workflow runs build/package
checks rather than the C++/GPU regression suites.

No new performance gain or overall feature-parity claim is made. Spatial numerical
precision follow-up#88 remains open. Same-process hidden-to-foreground recovery,
external displays, sleep/wake, optical luminance and comparative FPS are not
established by this release's HDR qualification. Existing asset delivery and
shutdown warning investigations remain separate.

Native Metal rendering, OpenHTJ2K-only texture pixel decoding, Apple IM translation,
parcel music, WebRTC and media functionality are retained.

The download is an **ad-hoc-signed ARM64 application ZIP** with a SHA-256 checksum
and build-provenance JSON. It is not Developer ID signed or notarized. Extract
the ZIP and copy the app to Applications; no engineering launcher, Python observer
or diagnostic command-line options are required. Build gates verify source identity,
owned graphics imports, ARM64 slices, decoder provenance, signature integrity and
archive checksums. Foreign browser/media internals remain a separate audit scope.
Raw captures, profiles, credentials and account data are excluded from release assets.
