Alchemy Metal Alpha 11 is an Apple Silicon preview for **macOS 26 or later**.

This release packages the maintained `main` branch with the recently accepted
login, reconstruction and renderer-maintenance fixes:

- Capability updates retain coherent region endpoints across login and teleports.
- Selected reconstruction modes can operate in eligible legacy/no-post HDR views.
- Numeric terrain maps no longer request byte-oriented alpha/picking analysis.
- Runtime world-shader compilation uses the same Metal 3.1 language contract as
  the packaged shaders, avoiding the reproduced compiler-language mismatch.
- The expired Entrust trust anchor is removed; all120 remaining PEM certificates
  are retained byte-for-byte, with no added trust anchors.
- Accepted hair-shadow and viewer/media-helper shutdown corrections are retained.

**Standard remains the default.** Optional MetalFX Spatial and Temporal modes
provide50%, approximately67% and75% scene-resolution choices where supported.
Experimental **67% Aurora Temporal** uses a native-Metal port of Aurora's WGSL
reconstruction algorithm, with its RCAS sharpening off and separate viewer CAS
bypassed while Aurora is active. The viewer has no wgpu runtime dependency.
Scaled modes retain native-resolution UI and output-based shadow budgets.
Unsupported reconstruction reports its effective fallback. Use Advanced Graphics
→ World resolution to select a mode and inspect the effective status.

The owner-tested repair candidate completed fresh Club login, Home→Club travel
and normal shutdown with correct environment switching and no terrain alpha-layout
warnings. Clean integration passes13 selected native suites, including actual
Metal material/texture/terrain execution and certificate policy checks. Local
app/source/OpenHTJ2K/signature checks and267 tool tests pass, with one optional
private-input skip. These results belong to their recorded candidates; the hosted
package has its own exact source/executable/shader identities in provenance.
The publication workflow performs build/package checks rather than C++/GPU tests.

No new performance gain is claimed. Temporal quality/settling limitations and
other tracked product gates remain open. Skin-matrix content/range, signal-handler
and early sound-startup follow-ups PPD-311/691/697 remain open; the isolated shared
environment delay was dismissed by the owner after a normal retest. Investigation
instrumentation and exclusive troubleshooting tools added for those repairs are
excluded from main. Pre-existing production safeguards remain in place.

Native Metal rendering, OpenHTJ2K-only texture pixel decoding, Apple IM translation,
parcel music, WebRTC and media functionality are retained. Overall feature parity,
prolonged stability and quality-equivalent performance remain separate gates.

The download is an **ad-hoc-signed ARM64 application ZIP**, accompanied by a
SHA-256 checksum and build-provenance JSON. It is not Developer ID signed or
notarized. Extract the ZIP and copy the app to Applications; no engineering
launcher, Python observer or diagnostic command-line options are required.
Build gates verify source identity, owned graphics imports, ARM64 slices, decoder
provenance, strict signature integrity and archive checksums. Foreign browser/media
internals remain a separate audit scope. Raw captures, profiles, credentials and
account data are excluded from release assets.
