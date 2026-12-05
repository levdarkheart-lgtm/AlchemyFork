# Issue 56 — Firestorm and Aurora Viewer SSR comparison

Read-only source comparison, 2026-12-05, for PPD-628. The question is whether
other viewers have an applicable solution to the terrace's peppering. No
external viewer was launched or observed in the affected scene. This report
establishes implementation differences, not comparative appearance or FPS.

The external **Aurora Viewer** below is distinct from this fork's retained
**Aurora temporal upscaler**. No external backend or dependency is proposed.

## Source identity

| Viewer | Examined source |
| --- | --- |
| Firestorm | Official Release tag 7.2.5.81788: `4ac201fdc56127de27de34567286885f4e75d194`; Beta 7.4.0.83274: `a10520a5e7506fb4a6da21eb41deb0a2e1d60736`; default master: `847bfc54c3b7d1fb7801a755e4ef5bb3b03744c3` |
| Aurora Viewer | Release 0.9.14: `eed10a2105f72eb22969f02b092923ddfc8bfc6a`; main: `2d6759beaebc3421e5ca028df75e1707b4d6dcff` |
| Native Alchemy | Captured application source `8817e3b21454121d752daa47e4761351c60908b9`; relevant native paths unchanged at this investigation's `f0d616240cce18f5749e9a7ad2cf5c2865bd4953` checkpoint |

Firestorm's PBR probe wrapper is byte-identical across those refs. Its SSR
utility has only a transparent-stub literal difference between release and
current. Aurora's ordinary SSR shader is byte-identical across release/main;
its selected trace and material-filter helper bodies agree. Firestorm's
download website could not be verified, so its Release tag is not a claim about
an independently inspected installer. Private manifests retain file hashes,
remote refs and source queries.

## What actually differs

| Question | Native Alchemy | Firestorm | Aurora ordinary SSR |
| --- | --- | --- | --- |
| Enabled by registered default? | No; enabled in the owner's capture | No; also off in examined Mac presets | No; also off in examined presets |
| Opaque PBR coverage | Roughness below approximately 0.4333 | Roughness approximately 0.1 or less | Rejects roughness above 0.5 and fades strongly before that |
| Reflection rays | Actual paving uses four randomized rough rays | Default four rays where eligible | One deterministic mirror-direction ray |
| March count | Captured limit 25 per ray | Default limit 25 per ray | Limit 48 for its one ray; this is not 48 reflection samples |
| Scene being reflected | Most recent valid completed scene color/depth | Previous completed HDR scene color/depth | Current opaque scene copied before SSR composition |
| Dedicated ordinary SSR denoiser/accumulation | None in the selected path | None in the selected path | None in the selected ordinary path |

### Firestorm: materially narrower PBR coverage

Firestorm's PBR wrapper invokes SSR only at glossiness >= 0.9. Its caller passes
1 minus perceptual roughness. Rougher materials retain prefiltered reflection
probes, even when SSR is enabled. This gate does not apply identically to its
separate legacy-material consumer.
[PBR gate](https://github.com/FirestormViewer/phoenix-firestorm/blob/4ac201fdc56127de27de34567286885f4e75d194/indra/newview/app_settings/shaders/class3/deferred/reflectionProbeF.glsl#L737-L771),
[PBR caller](https://github.com/FirestormViewer/phoenix-firestorm/blob/4ac201fdc56127de27de34567286885f4e75d194/indra/newview/app_settings/shaders/class3/deferred/softenLightF.glsl#L166-L179).

Its selected utility still uses spatially fixed randomized rays, averages
successful hits and weights the probe mixture by hit fraction and receiver
fades. The changing noiseSine uniform is unused there. Its coefficient pattern
differs from ours; that is not evidence that copying it reduces noise.
[Ray sampling](https://github.com/FirestormViewer/phoenix-firestorm/blob/4ac201fdc56127de27de34567286885f4e75d194/indra/newview/app_settings/shaders/class3/deferred/screenSpaceReflUtil.glsl#L318-L394).

In the HDR path, the scene copy advances before exposure/tone mapping and is
read on a subsequent frame. Downstream FXAA/SMAA is spatial image AA, not reflection accumulation.
A compiled ScreenSpaceReflPost shader has no selected pipeline caller in the
examined code; its existence does not establish a live denoising pass.
[Scene copy](https://github.com/FirestormViewer/phoenix-firestorm/blob/4ac201fdc56127de27de34567286885f4e75d194/indra/newview/pipeline.cpp#L7956-L7981),
[finalization](https://github.com/FirestormViewer/phoenix-firestorm/blob/4ac201fdc56127de27de34567286885f4e75d194/indra/newview/pipeline.cpp#L8938-L9004),
[registered defaults](https://github.com/FirestormViewer/phoenix-firestorm/blob/4ac201fdc56127de27de34567286885f4e75d194/indra/newview/app_settings/settings.xml#L11247-L11323).

Our broader coverage and PBR dominant direction already exist in original
Alchemy references 1eb44bb/f66 and final408 class3 GLSL. This comparison does not
identify a Metal-port regression. Matching Firestorm's cutoff would change
which supported surfaces receive SSR; it would not demonstrate a denoiser fix.

### Aurora: deterministic mirror tracing, roughness fade and additional material AA

Ordinary fs_ssr traces a deterministic mirror direction and composites its result over
the lit image. Its weight includes Fresnel, hit confidence, planar-mirror
priority and `clamp(1-2*r,0,1)^2`. This differs from native rough-ray integration
into probe radiance before the BRDF. Comparing the roughness term alone is not
a whole-image brightness or energy comparison.
[Ordinary SSR](https://github.com/Aurora-Viewer/Aurora-Viewer/blob/eed10a2105f72eb22969f02b092923ddfc8bfc6a/crates/aurora-render/src/shaders/ssr.wgsl#L49-L87).

The renderer copies current opaque color before selecting the ordinary/RT SSR
draw; this is not merely an unused shader. Camera, normal, depth and whole-frame
jitter can still change a deterministic ray's result.
[Current-frame input](https://github.com/Aurora-Viewer/Aurora-Viewer/blob/eed10a2105f72eb22969f02b092923ddfc8bfc6a/crates/aurora-render/src/renderer.rs#L14803-L14864),
[selected draw](https://github.com/Aurora-Viewer/Aurora-Viewer/blob/eed10a2105f72eb22969f02b092923ddfc8bfc6a/crates/aurora-render/src/renderer.rs#L15131-L15138),
[SSR default](https://github.com/Aurora-Viewer/Aurora-Viewer/blob/eed10a2105f72eb22969f02b092923ddfc8bfc6a/crates/aurora-viewer/src/settings.rs#L3145-L3147),
[presets](https://github.com/Aurora-Viewer/Aurora-Viewer/blob/eed10a2105f72eb22969f02b092923ddfc8bfc6a/crates/aurora-viewer/src/graphics_presets.rs#L105-L252).

The separate fs_ssr_rt path consumes ray-traced reflection results.
Its glossy rays/filtering are not the ordinary screen-space implementation and
must not be counted as an SSR denoiser that runs by default.
[Separate RT consumer](https://github.com/Aurora-Viewer/Aurora-Viewer/blob/eed10a2105f72eb22969f02b092923ddfc8bfc6a/crates/aurora-render/src/shaders/ssr.wgsl#L120-L177).

With its default-enabled specular-AA preference, Aurora also adds sampled-normal-length
(Toksvig) variance to normal derivatives before widening material roughness. The widened value reaches the reflection
G-buffer in the pinned released/current code. Our opaque PBR path normalizes
the sampled normal first and uses derivatives only. Within-mip normal variance
is therefore a concrete difference, but the already normalized captured
G-buffer cannot recover the missing normal length or prove it caused the tiles.
[Aurora material producer](https://github.com/Aurora-Viewer/Aurora-Viewer/blob/2d6759beaebc3421e5ca028df75e1707b4d6dcff/crates/aurora-render/src/shaders/object.wgsl#L1294-L1307),
native `almetal_builtin.metal:5632–5656` and `12305–12316`.

There is a relevant **open, unmerged** Aurora [PR #5745](https://github.com/Aurora-Viewer/Aurora-Viewer/pull/5745)
reporting polished-rim sparkle under TAA. It proposes separating specular-AA
roughness for direct shading from reflection roughness, alongside TAA changes.
It concerns a different reported incident and is not accepted proof of a cure
for ours. It also argues against copying Aurora's current roughness treatment
without checking the producer and consumer contracts.

## Applying those policies to the existing paving data

No new viewer collection is needed for this check. A reproducible CPU projection
uses the existing 318,463-pixel paving interior and its captured filtered
roughness (median 0.205598).

| Policy applied to our captured roughness | Eligible pixels | Mean roughness-only fade |
| --- | --- | --- |
| Native | 100% | 0.666598 |
| Firestorm PBR | 0% | SSR omitted |
| Aurora ordinary SSR | 100% | 0.334790 |

This applies external policies to **our** inputs. External normal sampling/AA,
hit tests, Fresnel, composition and scene content differ. These figures are not
external rendered-image results or total reflection-energy ratios. They show
why an apparently clean Firestorm floor could simply receive no SSR, and why
Aurora's rough-surface contribution could be weaker.

## Consequence for the bounded investigation

The comparison identifies coverage, roughness handling, sampling and source
history as useful discriminants. It does not identify a ready-made ordinary SSR
denoiser or establish that either viewer is pepper-free.

1. Keep a narrower-coverage or smoother-fade trial explicitly labeled as a
   reflection policy comparison. Check reflected content as well as cleanliness;
   omitting SSR from these tiles is not equivalent output at lower noise.
2. Before selecting a material-AA change, inspect the captured tile's actual
   normal-map mip footprint and distinguish authored roughness from widened
   shading roughness. Include direct/probe lighting in any correctness check.
   Aurora's open proposal makes that separation especially relevant.
3. Preserve current rough-reflection coverage in the existing four-ray estimator
   comparison: use a higher-sample reference and a distribution-preserving
   four-ray candidate, with hit/miss/UV evidence and mean/detail checks. More
   march steps and more rays answer different questions.
4. Treat current-frame versus completed-history input as a separate hypothesis.
   A timing change must preserve water, transparency and resource contracts;
   source inspection alone does not attribute the peppering to feedback.

Current command-point depth/meter export remains the previously recorded
PPD-782 obstruction. Initial bundle snapshots are not silently substituted.
No application code, quality default, decoder, viewer session or capture changes
are part of this comparison. Native AA/GTAO remain separate tasks.

Private source manifests/audits, source-link checks and the reproducible policy
projection remain under ignored issue56 artifacts. Public findings are linked
from the issue ledger. Source verification checks 24 pinned Aurora files and
seven release/main helper equalities; the native policy projection asserts its
318,463-pixel input mask. Both CPU checks exit 0. Index regeneration,
`python3 tools/metal/validate_harness.py` (51 required files) and `git diff --check`
exit 0. No application build or runtime validation is claimed for this read-only
comparison.
