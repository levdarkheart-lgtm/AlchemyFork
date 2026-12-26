# Issue #19 effective antialiasing and sharpening controls

[GitHub #19](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/19)
is tracked as PPD-636. Starting point is approved integration
`a542a70075bef4b8b1323a01907a7a504f30cb92`; the #18 branch and build 69550
are preserved.

The original viewer at `1eb44bbd` filters the Advanced Graphics AA menu by
GL program availability and disables its CAS for vintage mode. Its post
chain applies its chosen FXAA/SMAA and CAS; Lightbox directly edits the CAS
value. It has no reconstructed main-view status. The Metal equivalent
publishes effective reconstruction after successful ordinary main-world
final presentation. Native and Linear run separate AA and CAS. Spatial
requires a completed AA image, and bypasses CAS. MetalFX Temporal and
Aurora supply AA and bypass CAS. Existing pass selection and graphics
settings bindings remain authoritative.

## Implementation contract

A shared read-only policy interprets the last committed ordinary world. Unknown
status, a pending render-input application, and a status from a different saved
choice all mean Pending. Pending permits edits subject to the normal base gates.
Active Temporal and Aurora disable separate AA and CAS. Active Spatial keeps
AA available and disables CAS. Native and Linear preserve normal availability.
AA quality is editable when FXAA or SMAA is selected and separate AA is available.

Advanced Graphics keeps its existing Vintage CAS restriction. Lightbox applies
the same reconstruction restriction to the CAS row and its reset actions. Both
panels refresh displayed state on draw and reopen. They do not write AA or CAS
preferences while reflecting renderer state.

The committed status includes a compact reason for known eligibility failures.
Spatial's actionable AA hint appears when that was the reported cause. Other
view restrictions have short localized messages. Low-level failures remain in
the renderer log, while the visible status identifies the committed fallback.
No pass admission, saved option IDs, graphics defaults, preset fields, or
shaders changed.

## Verification

The full-screen M1 Max session kept a 3456×2168 output. The table combines
the native scaling log with actual viewer-widget enable-state readback.
Lightbox's column covers the CAS row and its section reset. The Sharpen
section was not expanded during these reads, so the label's live layout
still needs visual review. The label's binding and translation are checked
by the packaging fixture.

| Requested and observed path | Scene extent | AA type | AA quality | Advanced CAS | Lightbox CAS/reset |
| --- | --- | --- | --- | --- | --- |
| Standard, Native | 3456×2168 | On | On | On | On |
| Spatial 75%, active | 2592×1626 | On | On | Off | Off |
| Spatial 75%, AA disabled, Linear fallback | 2592×1626 | On | Off | On | On |
| Spatial 75%, SMAA restored, active | 2592×1626 | On | On | Off | Off |
| MetalFX Temporal 67%, active | 2304×1446 | Off | Off | Off | Off |
| Aurora 67%, active | 2304×1446 | Off | Off | Off | Off |
| Aurora 67%, HDR disabled, Linear fallback | 2304×1446 | On | On | On | On |
| Aurora 67%, HDR restored, active | 2304×1446 | Off | Off | Off | Off |
| Standard restored | 3456×2168 | On | On | On | On |

SMAA Ultra and CAS 0.35 survived the mode sequence. The Vintage check
disabled Advanced CAS and retained the existing Lightbox CAS availability.
Reopening Advanced restored the current Native control state. The live
Cancel action restored Standard, SMAA, Ultra and CAS 0.35 after changing all
four controls. The exact app reached login and reported OpenHTJ2K 0.27.0
before the saved-account test. Both sessions closed and the original settings
bytes and restorable metadata were verified. The initial live UI query walked
the whole view tree and exceeded the LEAP helper's packet limit. The retry
queried only the required panels. Private receipts remain in
`artifacts/metal/issue-19-reconstruction-controls/live`.

- Graphics-preferences fixture: 495 checks, including Pending when the
  request or render-input state changes, odd dimensions, explicit fallback
  causes, Vintage, and control-value retention. In-world resize was not
  exercised.
- Preset round trip: 123 checks with real settings and preset serialization,
  including AA type, quality, CAS and saved resolution.
- Nine selected CTest suites passed. Seven renderer suites ran with Metal API
  and GPU validation, covering the post chain, Spatial, Temporal and Aurora
  inputs/presentation, and transaction orchestration.
- `tools/metal/doctor.sh`, Release `tools/metal/build.sh build`,
  `tools/metal/verify_app.sh` and deep strict ad-hoc signing passed. All 346
  checked Mach-O slices are ARM64. The strict GL source scan found zero
  blocking uses. No new GPU passes or quality changes are part of this fix.

## Review identity

- Alchemy Metal Controls Review `26.4.0.69555`.
- Application source `17e78af928e718fc265c67f867d8e293355e50b8`.
- Executable SHA-256 `0c62b9726e6268e3ef1d0f12d63d63f23d303dceddb09b8d42e047f51b6f6a5a`.
- Built-in metallib SHA-256 `e8dbb23be140015875b36164f7c5e6ede8f2c7b0d39e80d6920c6bdc8196ef0b`.
- Review branch `codex/issue-19-reconstruction-controls`. Test registration,
  test fixtures and documentation follow the application source checkpoint.

The owner approved reviewed head `66617e2251` on 2026-11-29. The correction
is integrated into `codex/apple-silicon-metal`. The 69555 evidence remains the
verification basis, with the expanded Lightbox note layout still unverified live.
