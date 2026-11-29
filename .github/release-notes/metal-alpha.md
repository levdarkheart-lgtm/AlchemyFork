AlchemyMetal Alpha 10 is an early Apple Silicon prerelease for **macOS 26 or later**.

This release carries forward the owner-accepted viewer fixes:

- Prevents the object-cache ownership crash during world entry (PPD-652).
- Preserves authored texture scale and transparency in valid terminated glTF
  material updates, fixing the repeating floor tiles and opaque glass in the
  tested region (PPD-654).
- Shuts down media helpers promptly after Quit while preserving warm reuse for
  live viewer tabs (PPD-653).

The approved CEF frame-lifetime and browser-size corrections are also retained.
Accelerated browser paint remains opt-in while attended live qualification is
pending; this release does not enable it by default.

**Native remains the default.** MetalFX Spatial and MetalFX
Temporal offer 50%, approximately 67% and 75% modes where supported. Experimental
**67% Aurora Temporal**, sharpening OFF, uses a native-Metal port of Aurora's
WGSL reconstruction algorithm; the viewer has no wgpu runtime dependency.
Explicit scaled modes preserve output-based shadow budgets and native-resolution UI.

Earlier accepted water, tile-grain, foliage and rigged-overlay corrections are
retained. The water SSR correction preserves reflected detail and normal water
animation while excluding the water receiver from reflection hits. Its owner
acceptance remains specific to the tested scene. The retained mixed comparison
and receiver-band approximation remain documented limitations.

Actual GPU cost of the water correction remains unmeasured. Shader work counts
are not GPU timings or viewer FPS. Temporal recovered-area/settling quality bounds
and other tracked limitations remain open; these optional modes are experimental.
Use Advanced Graphics → World resolution to select a mode and check its effective
status. Unsupported cases report fallback. Use macOS screenshots/screen recording
for displayed Temporal quality; the independent viewer snapshot path can differ.

Native Metal, hardware-aware OpenHTJ2K streaming, Apple IM translation, parcel
music, WebRTC and media features are retained. The pinned OpenHTJ2K implementation
remains the sole texture pixel decoder. Overall feature parity, prolonged
stability and quality-equivalent performance gates remain open.

The public repository's `main` branch now carries the maintained native viewer,
public build instructions and native CI. The maintenance changes passed native
build/test and artifact-only package checks. These headless checks do not establish
GUI or in-world qualification for this new package; remaining attended workflow
checks remain follow-up work.

The download is an **ad-hoc-signed ARM64 application ZIP**, with SHA-256 checksum
and build-provenance JSON. It is not Developer ID signed or notarized. Extract the
ZIP and copy the application to Applications. No engineering launcher, Python
observer or diagnostic command-line options are required. This hosted artifact has
its own exact source/executable/shader identities in its provenance; prior accepted
test builds retain their separate identities.

Build gates verify source identity, owned-source OpenGL removal, ARM64 slices,
strict signatures, direct viewer/media-host graphics imports and archive checksums.
Foreign browser/media internals remain a separate audit scope. No raw private
captures, profiles, credentials or account data are included in release assets.
