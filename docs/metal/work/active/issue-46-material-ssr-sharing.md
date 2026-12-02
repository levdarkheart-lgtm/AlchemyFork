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
