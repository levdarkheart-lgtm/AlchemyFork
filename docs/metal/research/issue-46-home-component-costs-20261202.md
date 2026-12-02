# Issue 46 — Home component costs and the original candidate metric

The main-lighting candidate reduced the average render-encoder count from **48 to 45 per frame**. Within the selected lighting chain, four passes became one and all 70 draws remained. This was worth a bounded test because the captured passes repeatedly stored and loaded the same HDR target without an intervening sampled-HDR dependency, and Apple reported similar attachments. The warning did not establish the size of the cost.

## What improved, and what did not

The already completed same-process Home A/B/B/A comparison supplies the actual before/after result:

| Metric | Separate A1 / A2 | Combined B1 / B2 |
| --- | ---: | ---: |
| Lighting-chain render encoders | 4 / 4 | 1 / 1 |
| Average render encoders per frame | 48 / 48 | 45 / 45 |
| Reported encoder CPU duration, ms | 12.43 / 12.46 | 12.40 / 12.42 |
| Raw mean frame interval, ms | 49.868 / 51.681 | 50.971 / 52.580 |

**The count improved; a CPU, frame-time or FPS benefit was not demonstrated.** The controls drifted 3.635%; the candidate windows do not show a reliable gain. Encoder CPU duration is a measured encoding lifetime, not total viewer CPU time. No matched before/after GPU-stage cost was isolated. The owner explicitly keeps the review candidate regardless. See the [complete comparison and correctness limits](issue-46-home-lighting-candidate-20261202.md).

The recurring warning with an active combined main route confirms that this selector does not merge every similar-attachment group. There is no global warning-resolution or architecture-performance claim.

## Existing evidence identifies several component scales

No broad recording was repeated. This reduction uses the retained instrumented Home timeline: app69791, source2521868948c34ceeabc6aee32a29540ba9f5ecf0, executableaa7ad6c05346, full indra tree d87cd79c3fd57c951e01a85609e3a82e40ba0e39, identical to latest main e05edc92b665. M1 Max, macOS27.2.1, Xcode27.2.

Actual common CPU/GPU coverage is **3.997627500 seconds**, rather than the requested10seconds. Exact encoder/command-buffer joins reproduce all70 previous main chains. Another44 complete named hero-face chains and37 qualified standalone nonmain temporal sequences have complete selected endpoints. The latter lack an exported logical face ID; they are not asserted exact ordinary-probe face joins or presented-frame populations.

| Main context | Retained encoders | Median Fragment-active interval, ms |
| --- | ---: | ---: |
| Base lighting | 70 | 16.961 |
| Atmospheric-haze-labelled mixed continuation | 69 | 7.751 |
| Projector lighting | 70 | 6.082 |
| SSAO horizontal blur | 70 | 1.699 |
| SSAO vertical blur | 70 | 1.720 |
| Local point lighting | 70 | 1.604 |
| Light-map producer | 70 | 1.427 |
| Sky | 70 | 0.144 |

These are independently observed encoder-stage activity intervals under instrumentation. Contexts can overlap; do not sum them into frame cost, call them isolated shader durations or treat all of a component's work as removable. The mixed continuation contains171draws in the separate display capture, including alpha/material work;7.751ms cannot all be assigned to haze math.

The actual base draw uses `almetal_world_base_light_geometry_fragment`, calling `almetal_world_base_light_geometry` (captured-source shader lines14235 and13923). The captured bindings and source include G-buffer reconstruction, probe inputs, SSR/history, hero finishing and PBR/legacy lighting paths. Existing evidence does not split their costs or prove their per-pixel branch frequencies. The next GPU question is which part of this expensive main draw dominates, using supported M1 counters/source profiling, rather than choosing an inner loop by inspection alone.

CPU remains a separate branch of the investigation. The same retained running-thread samples contain substantial inclusive sun/spot-shadow preparation, plus concrete source-working-set/resource-planning lookups. Inclusive stacks overlap and contain capture instrumentation; they cannot be added or called removable overhead. Neither GPU minus frame interval nor encoder lifetime supplies total CPU usage.

## Remaining probe groups: dependencies now inspected

The candidate display capture contains two distinct views using one256×256RGBA16Float scratch HDR allocation, @tex440. The ordinary reflection group uses depth@tex54 and the hero group depth@tex59. Each base pass already fuses tile light-map production and base lighting through a second **RG8 memoryless attachment**. Preserve that implementation.

Within each view, sky→point→projector has no intervening copy/compute operation, uses Load/Store on the same HDR resource, and none of the186 suffix fragment binding lists samples that HDR resource. A bounded suffix merge is structurally supported. It would retain the base producer, use depth-compatible additive PSOs and explicit depth-state reset after sky. This would reduce **eight lighting encoders to four across these two views**, while preserving the190captured draw operations; it is not every probe pass becoming one.

The views must stay separate: reflection HDR is filtered and copied into cube@tex3194 level0/slice0; hero HDR is converted/copied into cube@tex441 level0/slice2, then mipmapped. Ordinary opaque/water/haze continuation and these consumers remain required. Actual copies establish the cube levels/slices; attachment-selected mip/slice fields were not exported and have not been invented.

| Existing suffix | Complete chains | Median CPU encoding envelope, ms | Median Fragment-active union, ms |
| --- | ---: | ---: | ---: |
| Named hero face | 44 | 0.210 | 0.166 |
| Qualified standalone sequence | 37 | 0.319 | 0.188 |

The removable fraction is unknown. Necessary input preparation and draw/shader work remain. Long standalone GPU gaps mostly contain interleaved main rendering; they are not evidence of idle boundary bubbles. No probe-suffix implementation or before/after test has been made. Its smaller scale is now explicit before prioritizing it over larger measured work.

## Source-level profiling prerequisite — PPD-742

On2026-12-02 Xcode successfully replays the saved candidate display capture with **Profile after replay unchecked**. Selecting main-base draw API87662 and its fragment function reports **Shader source not found**. Import Sources lists11libraries with **Invalid UUID**, with external-source support unavailable. No shader source was imported, changed or fabricated; no GPU performance profile or line-cost result completed.

The current source has an existing diagnostic build option, `AL_METAL_RECORD_SHADER_SOURCES`, defaultOFF. Its inspected build cache isOFF. ON retains optimization and adds `-gline-tables-only -frecord-sources`, producing a separate `shaders-with-source` library. The inspected built library exactly matches the baseline SHA256175d552758a470db07a7a68e8d4bbdb435de428b16e91f4033cda0558d2a29f9; its compiler-options stamp omits source/line flags. Read-only metal-dsymutil debug-map inspection lists no object/source entries. Exact executable/source identity does not supply missing compile-time shader metadata.

Apple documents [embedded shader sources](https://developer.apple.com/documentation/xcode/building-your-project-with-embedded-shader-sources) and [matching Metal library symbol files](https://developer.apple.com/documentation/metal/generating-and-loading-a-metal-library-symbol-file). A bounded search of the exact implementation build, dependency cache and relevant issue46 Home/continuation artifacts found no `.metallibsym` companion. This is not a whole-Mac search. Prepare the same optimized code with the existing source-recording option, explicitly preserving `AL_BUILD_TESTS=ON` during canonical development configuration, and obtain only the new representative frame needed for line profiling. Preserve the owner's existing app/launcher; do not replace it or use a newly compiled library as a matching symbol file for an older capture.

Apple's [Shader editor](https://developer.apple.com/documentation/xcode/inspecting-shaders) supports the older per-line/category profiling route on M1. Installed `gpudebug profile run` requiresM3/A17+; it is not an M1 fallback. New shader-cost flamegraphs and heatmaps are not promised here. PPD740's earlier Club profiling stall remains separate and deferred.

The inspected Xcode trace tab is closed afterward. No new viewer launch, teleport, graphics/environment/camera change, GPU capture or renderer edit occurred. The owner-review viewer remained running and untouched during the structural inspection; this replay is not a live performance comparison. Performance profiling should run after that viewer is closed, as previously directed. Xcode's late-object-creation insights are additional leads, not measured savings.

## Evidence and next executable boundary

Private retained evidence lives under `issue-46-probe-continuation-20261202/{capture-analysis,cost-attribution,design-audit,test-design,tool-capability,shader-metadata-check}`. The cost scripts reproduce exact main-chain IDs/distributions and retain missing-stage exclusions; capture receipts retain372explicit suffix queries and all186fragment binding lists. Scoped gpudebug113 is terminated and both list/status verify absence. Raw captures, XML, reports and account/location information remain private.

Preserve the review candidate and published adverse results. Prepare source-profile metadata for the named expensive main draw; then use Apple's M1-supported tool output to choose a specific inner-stage remedy. Keep the smaller probe suffix design actionable, with producer preservation, clean-decline/prefix-cancel tests and component-cost validation before promotion. No source/default change or speedup is claimed by this report.
