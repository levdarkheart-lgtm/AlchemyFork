# Issue115 — half-resolution SSAO, crude live gate

Owner selects this Class3 quality trade before projector batching. PR114 is
closed unmerged;113 remains retired. Fetched origin/main d87ea8e62d includes the
accepted104/106/107 renderer and merged PFFFT bootstrap repair111. Local main9c3e
is an ancestor; its accepted renderer is preserved. Isolated branch
codex/issue-115-half-ssao owns this prototype only.

## Opportunity stated before code

Retained113 owner OFF/restored profiles prove non-overlapping H/V fragment
interval unions of6.5358/6.7373ms. Ideal quarter-pixel scaling gives gross blur-only
saving4.90/5.05ms, above the owner's3ms cutoff. AO generation is additional
unisolated opportunity; a separate full-size sun-shadow producer adds cost.
These are optimistic stage bounds, not a whole-frame/FPS prediction. Historical
unshadowed projector allocation is6.24ms after removing now-culled behind-eye
cases, before tighter bounds; reassess before step2. Exposure meter2.09–2.30ms
cannot reach3ms even if eliminated, so step3 is skipped under the owner's rule.

## Authorized crude prototype

One nonpersistent default-OFF switch: Half-resolution SSAO (Performance
Experiment). OFF retains full-size combined RG8 production/filtering. ON retains
full-size sun visibility and separately generates/filters AO at ceil(W/2)xceil(H/2).
BASE reads full sun R point and reduced AO G bilinear. No depth-aware upsample or
graphics quality option before the live gate; no point lights/tiles/projectors.
Native main Standard HDR-lighting only; EDR display allowed. Other views/modes
retain Full. Root owns newview callers/UI/profile context/tests/docs/build;
agent half_ssao_review exclusively owns world.h/cpp and builtinMSL.

Raw AO retains full G-buffer radius/noise units and normalized source UVs.
Half-grid blur depth/packed-normal reads map to full source texels without
interpolation; blur axis deltas preserve displayed radius. Separate targets use
the existing command, pool leases and success/cancel retirement. No new history
or submission owner. Original control blur avoids per-tap half-grid overhead.

## Live decision boundary

No private performance harness rounds before live. Canonical compile/static and
minimal focused correctness checks precede owner normal-profile EDR fullscreen
OFF/ON/OFF, four complete Frame Profiles each and separate frame-interval windows.
The first ON profile must show actual half target extents, full shadow extents
and two selected half blur fragments; requested switch state alone is insufficient.
Profile effective dimensions are recorded after display from successful main
producer descriptors and carry their producer frame.

Report one table: light-map+blurs (including added full-shadow work), combined
lighting and frame interval, medians OFF/ON/OFF with actual coverage/limits.
Do not sum overlapping GPU intervals. Continue to depth-aware upsample/graphics
option/retained Full only if light-map+blurs drops>=4ms. Otherwise retire crude
prototype before the next selected change. Projector batching then has its own
opportunity check and>=2.5ms combined-lighting continuation gate. No main/default/
release approval, private-evidence publication or scene/camera automation.

## Current evidence

Doctor, public bootstrap, canonical tests-mode configure and final-source build
pass on nativearm64 macOS27.2.1. Built source6d57c5a33e; build targets alchemy-bin,
almetal_light_map_normal_tests and newview_tests. Focused canonical CTest selection
passes: three GPU correctness cases/6170 assertions with Metal API/GPU validation
enabled, plus five CPU retry/reset cases/1741 assertions. The empty stray-case
selection also passes. No validation diagnostic was emitted. Harness metadata,
strict owned-GL source audit and diff checks pass. This is narrow correctness
coverage, not a quality certificate or performance result. Python-peer/compiler
tests were unavailable at configuration because Python3.14 lacks llsd.

Static review verification passes: app26.4.0.69910, embedded source6d57c5a33e,
346ARM64-only slices, strict ad-hoc signature, owned imports, OpenHT receipt and
exact built/packaged metallib. No adjacent app dSYM; no symbolication/release claim.
Normal-profile exact-binary launch and byte-zero log watch are active; startup
confirms OpenHTJ2K0.27.0 pixel decoder. Initial watch delay0.148s is retro-scanned.
The owner drives login/fullscreen/scene; prepared settings/camera are untouched.

No private performance rounds ran. Private evidence:
artifacts/metal/issue-115-half-ssao-20261213. Previous113 source and failed/no-gain
evidence remain separately preserved. PR116 remains draft; PR114 closed unmerged.

## Owner live crude screen and decision — 13 December 2026

Build69910/source6d57c5a33e runs in the owner's unchanged normal EDR fullscreen
view. Four OFF and four ON main-view profiles are saved. The first ON profile,
and all four, prove AO1728x1084, sun visibility3456x2168, matching producer/main
frame, four expected passes and two half-blur shader bindings. All ON encoders
are complete. OFF03 lacks one hero-view face4 opaque-post counter; all main-view
stages in all four OFF profiles are complete. No missing counter is filled in.

| Stage (ms) | Initial Full | Crude Half | Careful Half | Restored Full |
|---|---:|---:|---:|---|
| Light-map producer (Full sun+AO; Half sun only) | 6.978 | 6.499 | 4.703 | Not taken |
| Separate half AO generation | Included above | 0.995 | 0.726 | Not taken |
| Horizontal SSAO blur | 4.239 | 1.321 | 1.134 | Not taken |
| Vertical SSAO blur | 3.043 | 1.317 | 1.083 | Not taken |
| Light map plus blurs, fragment interval union including full sun | 14.337 | 10.142 | 7.666 | Not taken |
| Combined BASE/sky/point/projector lighting | 19.475 | 20.891 | 26.492 | Not taken |
| Displayed frame interval, weighted mean | 47.612 | 42.523 | 48.597 | Not taken |

Stage rows are medians of four main-view observations; the total is the median
of per-frame interval unions, not a sum of overlapping intervals or medians.
Delivery is separate uncaptured approximately30s Apple always-on windows:
630/705 on-glass intervals,30positive bins per phase, full active coverage,
no presented-bin head/tail gap and reconciled count/total/mean. These exports do
not provide raw interval percentiles. Single RGBA16Float3456x2168 configuration
records clip to25.00/28.01s of each29.994s export; retain that metadata limit.
All component medians/ranges and original partial/missing data remain private.

Observed light-map+blurs saving4.194ms meets the owner's4ms crude screening
threshold on this pair. Combined lighting increases1.416ms; displayed mean
interval falls5.089ms. Initial OFF union samples16.520/14.988/13.487/13.685ms
drift downward; ON union samples10.468/10.297/6.755/9.987ms include a shorter
full-sun/G-buffer observation with cause unproved. Keep every observation.
The owner explicitly declines the restored OFF run and directs using the
existing before/after. Record that protocol change, rather than inventing a
restored result or claiming repeatability/isolated causation from this pair.

Continue the already-authorized Class3 careful version: depth-aware upsample,
one Full/Half graphics choice with Full default/reference retained, unchanged
scope/fallbacks and no new per-frame diagnostic allocations. The measured4.194ms
is the available saving budget before the extra edge-aware work; it is not a
guarantee that the careful version retains that saving. Careful build, physical
correctness, same-input/display comparison, owner visual checks and performance
remain pending. No default/main/quality acceptance follows from this screen.

## Careful candidate preparation

Half now reconstructs from four coarse AO taps with full-depth guides, using
normalized squared linear weights and max(2cm,1% eye depth) rejection tolerance.
Guide mapping matches the half producers for odd extents and both depth
conventions. Invalid/sky/other-surface guides are excluded; absent matching guides
produce neutral AO rather than background occlusion on a thin foreground.
Full returns the original point-sampled RG pair before any extra guide work.
Existing command/resource leases and BASE bindings/entry identities remain.

One persisted graphics choice RenderMetalSSAOResolution replaces the temporary
Develop bool: Full0(default), Half1. Existing ordinary main HDR/Standard admission
and Full fallback remain. Presets/Cancel/old-preset loading/hardware Default
generation include this quality choice without silently capturing Half as Full.
Authored regressions cover actual BASE legacy/PBR, both Z conventions/normal
formats, odd/even extents, flat AO, sharp depth edges, sky/thin foreground,
interpolation, restored Full and malformed optional input.

Careful source6062da69f2 now passes canonical build (alchemy-bin, almetal_tests,
almetal_light_map_normal_tests, alnative_graphics_preferences_tests and
algraphics_preset_roundtrip_tests) and five selected CTest groups. Native normal
and BASE cases pass24145assertions/5cases with Metal API/GPU validation enabled;
the new BASE matrix includes16legacy/PBR x Z x normal-format x extent cells.
Graphics packaging/runtime and231real preset roundtrip checks pass. Strict GL
source audit, doctor, XML, harness and whitespace checks pass. No private cost
screen is run. Native commands use the same tests-mode canonical configuration
and channel, without changing dependency or compiler setup.

Review app26.4.0.69912 embeds6062da69f286bf6c8cd392f1d51e540e17bffe26.
Executable SHA256e9f99fdb49d2b724ffa451a6aee95066a5b87cfa59ab4698a57fa6b6d66e03f4;
UUID5CEE407E-3C3F-30A1-B03F-E5EEEA067F5B. Static verification passes346ARM64-only
slices, owned imports/features, OpenHT receipt/license, exact built/packaged
metallib and strict ad-hoc signature. No adjacent app dSYM; no symbolication or
release claim. The measured69910 executable/metallib are preserved privately.
The careful app is open with byte-zero continuous log watch and verified writer
FD. Startup confirms actual OpenHTJ2K0.27.0 pixel decoder;0.141s initial delay is
retro-scanned. Owner login, same prepared EDR view, effective Full/Half selection,
visual/difference review and careful timing remain pending. No new scene/camera
automation and no restored-OFF request follows the owner's decision.

## Corrected careful live run and interpretation

The first four69912profiles use75%Spatial and correctly fall back to Full AO at
2592x1626 despite Half being requested. The owner identifies and corrects that
setting. Those observations remain private under ineligible-spatial75 and are
excluded from the comparison. Four corrected profiles all prove depth_aware,
Half AO1728x1084/full sun3456x2168, current producer frame, four expected passes
and two half-blur bindings; all encoders are complete. Owner attests Midday,
not Shared. No environment/camera automation occurs.

Corrected AO union samples7.728/10.962/7.150/7.605ms give median7.666ms; main
lighting median26.492ms ranges25.826–27.265ms. Separate29.9945s delivery has
618on-glass intervals/30positive bins, reconciled weighted mean48.597ms, no
presented-bin head/tail gap and one RGBA16Float3456x2168 config with28.992s
clipped configuration coverage. No raw interval percentiles are available.

This is not a controlled isolated upsample comparison: every corrected careful
profile binds almetal_world_base_light_geometry_candidates_fragment while all
earlier Full/crude profiles bind its automatic_traversal companion. That native
selector requires an exact all-automatic-sphere published probe certificate and
an available optional PSO. Half SSAO is not an eligibility predicate; native
selection CPP did not change. Actual live certificate/PSO-availability bits are
not recorded, so neither legitimate manual/mixed-probe fallback nor a transient
missing PSO is proved. Midday alone does not establish those packet bits.

The existing canonical almetal_probe_candidate_lighting_test passes5048307
assertions/3cases under API/GPU validation using a test metallib byte-identical
to the careful app. It verifies actual automatic selection and exact HDR/depth/
stencil/fallback behavior, ruling out a reproducible current-library failure;
it does not prove availability inside the ended viewer session. No new code or
performance harness is used for this check.

AO producer/blur source is unchanged between crude and careful, yet its timings
also move; do not credit that change to the upsampler. Current observations show
no demonstrated careful whole-viewer FPS gain over the earlier Full window.
Full remains default/reference, PR116 stays unmerged, quality acceptance and
same-input/display difference gates remain pending. All data are saved and the
owned viewer exits with normal Goodbye/statusstopped. Watcher retains safeQuit,
no crash, exit2 after final process-identity disappearance as previously noted.
Proceed to the owner's second selected projector-batching screen separately;
do not turn this route uncertainty into an unrelated probe optimization.

The recorded viewer exits with normal Goodbye/statusstopped after owned SIGTERM.
Its watcher retains the safe-Quit marker and no crash indication, but exits2 on
the final unavailable process identity; preserve this monitoring-end limitation.
No careful candidate performance or full-scene/display quality certificate is
claimed. The extra guide reads consume part of the crude saving budget.


## Owner retirement decision — 15 December 2026

The owner now explicitly requests removal of Half SSAO, coarse exposure and
unshadowed projector batching, superseding the earlier retention decision.
[Issue130](issue-130-retire-performance-experiments.md) removes their exclusive
production paths/controls while retaining full SSAO/full metering/scalar projectors.
This record and its original measurements, failures and acceptance remain intact.
No new performance claim follows from retirement.
