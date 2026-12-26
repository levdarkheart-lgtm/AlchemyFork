# Issue #15 — Lens Dirt and native world presentation

[GitHub #15](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/15) is tracked
as PPD-607. The issue branch starts at `3dcf1bd1a3ba533e3832031b663f4d537b1c04ea`
on `codex/apple-silicon-metal`. The review boundary is this issue alone.

The original Lens Dirt generator at `f77024a20a^` keyed a procedural plate by its
post source size and authored settings. Native Metal's earlier Temporal repair
corrected generation and binding dimensions. However, the viewer's admission
predicate independently checked the plate against the reduced `mRT->screen`
extent. With Lens Dirt enabled, an output-sized plate could pass its local check
and still be rejected. That predicate was also used by early bloom, snapshot and
scope scheduling, before the current plate could be prepared.

Display-post preparation now selects the actual post source. Active MetalFX
Temporal and Aurora use the reconstruction output. Native, Spatial, early Linear
fallback and independent captures use the actual scene/DoF source for display
post. Spatial and Linear can scale later at final presentation. The dirt cache
uses that descriptor and all the existing procedural generation controls for
both preparation and texture lookup. Strength, bloom and flare response remain
consumer settings. Identical keys reuse the same submitted plate. Native and
Spatial keep failed-attempt debounce and slider behavior. A requested Temporal
mode can retry after a missing plate, including when it falls back to Linear.

The early presentation gate checks whether the world can be prepared. Final
display admission checks the required dirt texture against its actual source.
This preserves fail-closed rendering and the existing Temporal cancellation,
retained-image and submitted-history rules. Plate generation owns its original
separate same-queue submission. Scope sampling uses an admitted current display
source's extent and keeps the prior readback stride when there is no new source.

The focused Metal fixtures exercise the production plate cache, real display and
presentation passes, both Temporal backends, mode and extent transitions, failed
preflight followed by Linear presentation, and cancellation/recovery with a missing
plate. The CPU finalization fixture checks actual scope admission by current
output dimensions and frame generation. The offscreen Linear fixture declines a
scaler descriptor and runs the equivalent renderer path, without changing viewer
preferences.

## Verification

Application 26.4.0.69537 Release was built from
`4425c4bf752ca5f297b3dc5c7e3471fefeaff517` on an Apple M1 Max (ARM64,
64 GB, Xcode 26.6). Executable SHA-256 is
`20e8da0d89186a06a3c102da4593d774ccb3462c6c52cb5cac6a74fdcf756437`.
The built-in metallib SHA-256 is
`86ebf38d847cd9ef9b37afbbaff5981d1bdf57309e8e195f6ff83da0765e12a5`,
matching the accepted 69531 library. The Aurora library SHA-256 is
`9dd3a205ff55b2e401f7d3c4b4faba17c62051bd94f39401806b65c95d9f8070`.
The live log identifies OpenHTJ2K 0.27.0 as the pixel decoder.

- Release build and `tools/metal/verify_app.sh` passed, including 346 ARM64
  checks and deep strict ad-hoc signature verification. The first configure
  needed initialization of the Dullahan submodule. Strict OpenGL audit passed
  across 3,655 files.
- Seven Metal suites (Aurora inputs, Temporal presentation and orchestration,
  Spatial presentation, post-chain parity, lens admission and cutout coverage)
  and the CPU finalization suite passed with Metal API and shader validation
  enabled for the Metal suites.
- The explicit Lens Dirt subset passed 265 assertions. The 50%, 67% and 75%
  rendered MetalFX cases respectively changed 7,608, 4,448 and 3,843 pixels
  relative to their own zero-strength control, after rejecting an incompatible
  plate. The Aurora fixture checks missing-plate cancellation, prior image and
  history retention, reset on recovery and warm reuse.

In one full-screen Home session, Lens Dirt strength read back as 1.0 in both
arms, combined lighting was off, and both paths reconstructed 2304×1446 to
3456×2168. Each count uses a five-second window after the effective backend
had been observed. A row joins one published frame to its successful native
main-post command completion and the matching current-world UI selection.

| Requested and effective mode | Joined worlds | Application frame range | Join exclusions |
| --- | ---: | --- | ---: |
| 67% MetalFX Temporal | 122 | 753–874 | 0 |
| 67% Aurora Temporal | 129 | 987–1115 | 0 |

Two independent Lens Dirt producer commands completed successfully at initial
publication. The quiet stream records 136 contention drops across the entire
session, with the joined windows containing consecutive frame IDs. The UI
selection observation does not measure drawable scanout. The stream does not
record plate dimensions or colors. Those contracts are checked by the strict
display consumer and the rendered fixtures. Camera readback was unavailable
for this smoke check. These short windows establish live current-world
publication, without a performance comparison or owner visual acceptance.

The viewer was closed and the original settings files and restorable metadata
were verified. Raw receipts, logs and configuration backups remain private
under `artifacts/metal/issue-15-lens-dirt`.

Issue branch is ready for independent review. Owner verification is pending.

## Independent review findings

Review of `b3daeb6d9e` confirms PPD-632. The producer lost its main-world
guard for Native/Spatial. The earlier requested-Temporal path already allowed
this work on probes. Their shared cache can regenerate on extent changes.
The source establishes the redundant work path. Its runtime cost is unmeasured.

PPD-607 also lacks automated coverage of the viewer's real admission wiring.
The live check passed for effective MetalFX and Aurora; the tests supply the
viewer prerequisite or manually choose Linear. Review should remain open
until a production-path regression fails on the original scene-sized veto and
passes with the effective post source, including early Linear fallback.

## Review corrections

Application source `4aa4fa12edb1d548b1b601b25555f774f1b6a72c` uses one
main-display ownership decision for early admission and Lens Dirt preparation.
Ordinary post-processed snapshots use their own display source. Regular and hero
probe captures do not prepare a plate. Suppression for clean and cutout captures
remains explicit in the Lens Dirt configuration. Preparation runs before the
Temporal command becomes opaque, and final lookup uses the actual consumed
source. The implementation keeps existing retry and cancellation behavior.

The CPU regression invokes the viewer's production Lens Dirt configuration,
display-owner decision, preparation predicate and bloom planning. It uses a
cold cache and a 65×49 scene with a 97×73 output. The Metal fixture calls the
same preparation and final dirt binding as the viewer, draws through the real
display and presentation passes, and covers Temporal, Native, Spatial,
a declined scaler followed by Linear, and ordinary and clean snapshot policy.
Four alternating non-display 32×32 and 48×48 visits submit zero dirt commands.

Two temporary mutations confirmed the tests fail on the original mechanisms.
Requiring a prepared plate at the early gate failed 7 of 45 CPU assertions,
including admission and bloom scheduling. Removing the display-owner restriction
failed 16 Metal assertions and submitted four unnecessary producer commands.
The restored implementation passed all 45 CPU and 337 focused Metal assertions.
These offscreen tests cover the production policy and renderer without driving
the full viewer's login, probe capture manager or snapshot UI.

### Corrected build and live fallback

Release build 26.4.0.69539 passed the eight Metal suites (GPU and API
validation) and two CPU suites. This includes the original eight suites
plus native finalization admission and CPU lens policy. Strict OpenGL source
audit found zero blocking uses across 3,655 files. Application verification
checked 346 ARM64 slices and its deep, strict ad-hoc signature. Executable
SHA-256 is `cb7fa32ee8d759d11dac50e6619a8c7b71fe8b3aff6e39265026df9fadb9f255`.
The shipped built-in metallib is byte-identical to 69537. The earlier app is
preserved privately.

One full-screen Home session requested 67% MetalFX Temporal and enabled
Lens Dirt at strength 1.0 with HDR disabled in cloned session settings.
The viewer reported early Linear fallback because Temporal requires the
linear HDR path. Runtime records confirm zero material mip bias, 2304×1446
scene and 3456×2168 output. A five-second window joined 196 current worlds
(frames 351–546) to successful post completion and matching UI selection,
with zero join exclusions. The new main-view plate producer completed once
during startup. The shutdown snapshot read back successfully at 3456×2168;
two additional plate submissions occurred in the snapshot/return sequence.

Quiet telemetry observed 492 regular probe and 229 hero lighting observations
at 256×256, with no Lens Dirt producer tagged as either probe kind. Live probe
sizes were equal. The alternating-size no-submit proof is the Metal fixture.
The observer dropped 145 records to contention across the session. Full
viewer live fallback, GPU fixture behavior and logged selection do not
establish a performance or owner image-quality result.

The viewer was closed, and original settings bytes and restorable metadata
were verified. Raw evidence stays private. PPD-607 and PPD-632 are ready for
another independent review on this branch.

On 2026-11-28 the owner approved the reviewed fix for integration. The usual
Metal branch includes the approved issue head `d4696bbc3400d689f29b98fc1a58fcd09b7a6827`.
This records the review decision alongside the automated and live 69539
evidence. There was no additional owner scene test.
