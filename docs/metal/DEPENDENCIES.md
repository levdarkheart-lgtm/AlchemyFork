# Dependency policy and provenance

The maintained [build guide](../../doc/BUILD.md) owns prerequisites, public source
bootstrap, presets and local/CI commands. The old bare-preset/decoder inventory is
[archived](../maintenance/archive/port-dependencies.md).

- **OpenHTJ2K 0.27 is the sole texture pixel decoder.** The canonical bootstrap
  pins source `72ea0450d2b522a88e7dbb9c1a9c164fb029c1f2`, builds the ARM64 archive
  and records provenance that CMake checks. Verify the actual executable's decoder
  before runtime collection; a source SHA alone is insufficient.
- OpenJPEG header parsing and encoding are separate supported uses. Do not enable
  OpenJPEG/Kakadu pixel decoding or a fallback decoder.
- The parent source pins vcpkg and Dullahan submodules. The manifests and overlay
  ports under `indra/` select public dependency versions. First builds may fetch
  published vendor ARM64 binaries such as CEF; a disabled package binary cache
  does not mean every upstream package is source-built.
- Preserve open-source physics, audio, WebRTC voice and CEF/VLC media functionality
  and their separately managed subprocesses. Do not infer a foreign subprocess's
  graphics/API behavior from the owned Metal renderer or claim Havok-specific parity.
- The supported build disables proprietary integrations and needs no private
  registry, copied private decoder archive, unpublished dependency patch or account
  credential. Optional delivery/cache services are not clean-clone requirements.

Retain LGPL and dependency licences/notices and distinct fork identity.
[Release instructions](../RELEASING.md) require resolved versions, architecture,
owned imports, actual signature/notarization state, provenance and checksums.
Local private-use authorization does not grant distribution rights to separately
licensed components. Existing media/voice and broader feature qualification stays
in the [feature matrix](feature-matrix.csv) and [release gates](VALIDATION.md).
