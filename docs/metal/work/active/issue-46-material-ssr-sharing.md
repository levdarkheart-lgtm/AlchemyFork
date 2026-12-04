# Issue46 — Material-alpha SSR sharing experiment

## Active scope — retained PPD328

The complete retained Club encoder census now resolves all616draws:303material,
145simple,103glow,62fullbright,2PBR and1atmospheric haze. Actual material draw2 binds
almetal_world_pre_water_material_fragment with real SSR color/depth history and
High-shadow material PSO. Source world/pipeline equals the captured884lineage;
only the previously qualified SSR origin hoist differs in the scoped shader.
Counts/triangles do not establish shaded pixels or material GPU-time percentage.
GPUDebug198terminates and session list verifies none before native cost tests.

This selects a bounded qualification of existing PPD328, after the dominant
main-lighting/SSR origin candidate. Material shade9338–9356 invokes identical SSR
sampling for gloss and environment lobes; helper7293usesincoming color only for
final mix. Original1eb44 reflectionProbeF.glsl928–958 shares one sample. Proposed
experiment shares exactly one sample under union of the current nonlegacy/lobe
guards, preserving each individual mix guard and later hero calls/gloss values.
No ray count/steps/LOD/threshold/quality change. Existing two source calls do not
prove duplicated compiled GPU work or a CSE failure. Implicit-derivative/nonuniform
fragment behavior requires actual neighboring-fragment coverage checks.

Root owns canonical docs, integration/build/GPU validation. Separate worktrees own
MSL-only candidate and actual production material PSO parity/cost fixture. Use
frozen control versus candidate optimized libraries; preserve mixed both/one/neither
lobe gates, hit/miss, hero override, contact, shadow/rigged output and exact depth/
coverage. Measure actual command completion GPU timestamps with matched normal
rendering/validation off for cost; use validation-enabled correctness separately.
Keep this independent of completed sky-bake optimization749. Reject/revert if
actual cost or correctness does not support selecting it. Raw captures stay local;
findings pushed and proposed source local pending owner approval.


## First native attempt — fixture751

Source3b4integratesfa9, test3a26integrates9163075; optimizedshader/canonicaltestbuild
exit0. Frozenbf14control and b918e697candidate libraries are retained independently.
First nativeAPI+shader-validation parity run exits42 after92.132s:483/484assertions
pass, baseline render rejects batch0 before comparing either shader. Exact error
is attributecontract(textures2,materialslots2,alpha1,min-alpha.05). Register751
before fixing authored inputs; do not weaken actual renderer validation. No
candidate image mismatch, GPU cost, CSE or production acceptance result follows.

Before a second native run, independent complete source-preflight finds further
invalid authored combinations: SSRhistoryRGBA16instead of acceptedRG11B10/RGBA8;
legacycube simultaneously withprobe/SSRresources; underwaterhaze retainingabove-
watercellmap/draws; riggedContactcellwithunsupportedsourcewaterplane. Correct
allfixtureinputs to accepted productionroutes together. Preserve actual4lobe/
SSRhit/miss/contact/motion coverage and frozenexactoutput comparison; no production
validator weakening or repeated knowingly invalid runs. Metadata/APIvalidation
flags in the retry wrapper follow parity-prefixed runnames explicitly.


## Qualified shader comparison — 2026-12-02

Production change `3b4bd415c8` integrates as `fa9f9de576`; final test integration
is `462171f1ab3b286e62bce084de4be1515285335c`. The MSL change shares the existing
SSR sample under the union of the two current nonlegacy lobe guards. Each lobe
still uses its original mix guard, and subsequent hero-probe operations retain
their order and arguments. Configured per-sample ray/step budgets, history, LOD
and quality are unchanged; total executed-ray count remains unproved.
Independent source review accepts this scope; it does not establish compiler CSE
or count executed rays. The actual captured Club material path motivates the
change, but 303 draws are not a frame-time budget.

The immutable optimized libraries are control
`bf14de5dfaf1f99084ed576f523303681fbbf52bb3dc2214ef7bd3f3c0ba0388`
and candidate
`b918e697a6ca4c288278973840e2a6e63002e64ce715ea7c34804f3e718719c0`.
Candidate shader-source SHA256 is
`4f347a485fca13057c18793347eec1efee5b1c717fc0f870e49321d8512ea3e4`.
Both use the same optimized Metal3.1/fast-math/invariance/target26 configuration.
The fixture selects actual production PSOs, rather than a rewritten helper.
Normal resource planning is explicitly enabled.

After the PPD751 input corrections, all invoked native processes exit0:

| Run | Metal API/shader validation | Result |
| --- | --- | --- |
| parity-02 | On | 20,020 assertions; frozen exact color/depth/stencil, positive SSR signal, lobe gates, hit/miss, legacy/hero, rigid/rigged, shadow/HDR/reverse, water contact |
| motion-parity | On | 18,808 assertions; exact color/depth/stencil plus actual motion/reactive/represented-depth outputs |
| parity-03 | On | 21,972 assertions; expands parity-02 with four actual post-water material DoF depth-only cases |
| cost-01 | Off | 7,731 assertions; 4 warmup +12 measured ABBA blocks per cell |
| cost-02 | Off | 7,731 assertions; 4 warmup +12 measured blocks, alternating ABBA/BAAB |
| cost-03 | Off | 7,731 assertions; one unchanged follow-up to cost-02's nonstationary first cell; alternating ABBA/BAAB |

DoF cases prove the color prefix leaves far depth, the selected depth-only suffix
produces depth, and frozen A/B color/depth/stencil match exactly; color and stencil
are unchanged by the suffix. Motion parity does not prove temporal-history
acceptance: reactive output may legitimately reject history. Mixed-neighbor
coverage proves authored lobe inputs and exact outputs, not executed branch counts.

### Bounded GPU cost

Each cell draws one rigid unshadowed material through the real post-deferred owner
at1024×576, using shared authored resources and frozen production shader libraries.
It records the command batch's GPU start/end timestamps, encoding/commit elapsed
wall time, call-through-completion wall time and calling-thread CPU time separately.
The command includes required copies and the draw: it is not isolated fragment
execution or a live viewer frame. Each arm has24 measured observations/cell/run;
warmups are retained separately. Cost-02/03 have6 ABBA and6 BAAB measured blocks.
HUD, capture, API validation and shader validation are off for cost.

| Cell | cost-01 A→B GPU median ms | cost-02 A→B GPU median ms | cost-03 A→B GPU median ms |
| --- | --- | --- | --- |
| Both lobes, hit | .714979→.668334 (6.52%) | .982104→.975875 (.63%) | .982938→.957459 (2.59%) |
| Both lobes, miss | .808250→.714500 (11.60%) | .808854→.716792 (11.38%) | .811438→.715125 (11.87%) |
| Mixed neighbors, hit | .673750→.644959 (4.27%) | .680979→.644375 (5.38%) | .668146→.641313 (4.02%) |
| Mixed neighbors, miss | .729605→.678959 (6.94%) | .735688→.682021 (7.29%) | .738750→.685958 (7.15%) |

Retain the adverse observations. Cost-01 mixed-hit has two adverse paired blocks
(−1.59% and−.58%). Cost-02 mixed-hit range is−5.29%..8.48%; cost-03 is−2.74%..8.10%.
Both-hit cost-02 has strong first-cell nonstationarity: warmups approximately
2.1–2.3ms, then measured observations fall toward.7ms. Its paired range is
−18.54%..22.67%, with near-zero paired median. The single unchanged cost-03 check
retains first-cell variability (paired−3.10%..21.27%); do not keep repeating until
it wins or claim a stable both-hit saving. Clock/power cause is unproved.

The other three cells retain positive median reductions in both order groups:
cost-02 ABBA/BAAB both-miss11.68/10.58%, mixed-hit5.43/5.48%, mixed-miss7.68/6.65%;
cost-03 gives11.85/11.87%,5.43/2.44%,6.43/7.09%. Independent review accepts bounded
candidate selection with the both-hit uncertainty retained. These results support
keeping the small implementation for owner review. They do not prove universal
4–12% savings, reduced CPU consumption, compiler CSE failure or improved viewer FPS.
No more component timing repetitions are assigned.

Private raw evidence remains under
`artifacts/metal/issue-46-material-ssr-qualification-20261202`: immutable libraries,
source/executable/environment receipts, original failed parity run, all successful
logs, CSV rows and per-sequence summaries. No private captures or account data are
published. Proposed source remains local pending owner testing and push approval.

## Retained candidate — owner review pending

Canonical `tools/metal/doctor.sh`, `tools/metal/build.sh build`,
`tools/metal/verify_app.sh <app>` and `codesign --verify --deep --strict` all exit0.
All346 Mach-O slices are ARM64; no invalid slice. The three existing
`[temporal-glass-alpha],[temporal-glass-boundary],[temporal-glass-metalfx]` cases
pass11,082 assertions with API/shader validation, including actual MetalFX history
use and the common Aurora path. These complement the frozen SSR comparisons.
No shipping diagnostics, preference or alternate path is added: new controls and
external-library inputs are confined to hidden manual tests under AL_BUILD_TESTS.
The existing SSR helper retains another live production consumer and stays.

A separate local app and `Launch Material SSR Candidate.command` are retained in
`Alchemy-candidates/issue-46-material-ssr-20261202`. Build26.4.0.69804 pins source
`462171f1ab3b286e62bce084de4be1515285335c`, executable SHA256
`19151af6c958f807555c2a532dde10cba24666242ac576420832eafb71968a40`,
UUID`28DFC057-0704-30FD-ACA1-1F621E717E79` and the qualified candidate libraryb918.
The copied executable hash matches; all older review apps remain untouched.

Normal saved-profile run77674 reaches STATE_STARTED with the actual sole
OpenHTJ2K0.27.0 pixel decoder. Shared-regional environment is requested after login;
no Midday override is applied to this affected-environment check. Native fullscreen
Exit-menu is observed. Fresh live status reads Active75%MetalFXSpatial,
2592×1626→3456×2168; world publication advances beyond2400. No sky-bake or motion
publication-rejection warnings and no ERROR/FATAL-level rows are observed. There
are22 GLTF material-asset fetch warnings, so this is not a warning-free log.

CUA cannot obtain a screenshot of this fullscreen app. Actual environment visual
verification and image comparison are therefore not claimed. Normal UI Quit
succeeds; Goodbye and kernel PID absence are verified. Only missing backed-up PSO
archives are restored, without deleting newer cache data. Runtime receipt, copied
app identity and launch configuration remain private alongside raw evidence.
The launcher uses normal remembered login/cache, HUD+encoder timing for owner
inspection, no API/shader validation, no GPU capture and no family-encoder split.

PPD328 is ready for owner review, not owner-accepted or pushed. Owner visual
acceptance and ordinary live FPS/pacing benefit remain pending. The independently
qualified749sky-bake change and verified748regional-stars repair are included.
Preserve69798/69796/69794/69791 review apps. Do not restart three-scene baselines or
change quality to obtain better figures. Next issue work should follow a named
remaining encoder/CPU cost or warning boundary from actual evidence; this small
SSR change does not resolve every similar-attachment boundary or shader workload.


## Owner working-session feedback — late2026-12-02

Owner runs the retained69804 candidate (normal-launch receipt22:19:01/PID78604)
and reports Home feels “much much better FPS”, supplying a30.73sClub
clip and later screenshot. [HUD review](../../research/issue-46-club-hud-review-20261202.md#owner-club-recording-at2227-and-screenshot-at2231)
retains31sampled Club frames:17.50–17.94FPS/43.15–45.32msGPU/26.22–27.16msFragment;
later snapshot16.17FPS/45.10msGPU/34.54msCPU command encoding. Top labeled buffers
and changing ranks are explicitly reviewed. Shader counter32/1.81s is unchanged
with a flat compile graph. Normal owner viewer remains running and untouched.

This is positive owner-observed Home feedback on the combined build. Individual
SSR/sky contributions and causal live FPS percentage remain unproved; formal
image acceptance and explicit source push approval are not inferred. Preserve all
runs, adverse named costs and prior apps. Continue from concrete retained CPU/
encoder evidence rather than another general scene measurement cycle.

The later22:31:27snapshot overlaps local video OCR (22:30:59–22:31:29); host-load
effect is unmeasured. Retain the numbers with this confounder rather than treating
the FPS dip as a clean regression. The owner22:27clip predates that processing.
