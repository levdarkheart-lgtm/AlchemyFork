# Issue14 — native shadow bias and filtering qualification

## Assignment and ownership

Owner instruction,2026-12-08: investigate, adapt and qualify upstream
`9efd4c8d061996886c52ac242d785bca26b6e309` and
`65c9493c71cc330953bc99aba5833e85490a9a4d` against current native source.
[GitHub14](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/14) is the existing
intake; its historical69531/f971 baseline is superseded for this work.

- Base: accepted main `2fd91a38f6f0c0ef6a901807ca0b26589a8736c6`.
- Branch/worktree: `codex/issue-14-native-shadow-bias`,
  `/Users/dekstroza/.codex/worktrees/issue-14-native-shadow-bias/Alchemy`.
- Root owns shipping shader, projection producer, settings, shared build wiring,
  documentation and integration. Three parallel audits are read-only initially.
- Preserve accepted PR27 legacy hair normals, PR54 finite projections and PR87
  terrain readiness, all shadow tiers/resolutions/budgets and other features.
- Deliver a separate source-pinned review app with rendered evidence and bounded
  baseline/candidate/restored GPU costs. Original qualification scope selected no
  push, main merge or release; later branch-publication authority is recorded below.
  Owner acceptance remains a later boundary. Existing installed viewer/settings,
  dirty initial checkout and other tasks' worktrees remain untouched.

## Acceptance and sequence

1. Trace complete upstream shader, projection, setting and rendered-test changes;
   inventory current producer/consumer contracts and already-retained work.
2. Before algorithm changes, adapt native rendered counterexamples with independent
   expected lit/shadow regions: smooth-shaded facets, slopes, contact and
   perspective fits. Reuse existing GPU infrastructure. Establish available gain.
3. Implement applicable projection-gradient surface-normal offsets for fixed PCF,
   correct PCSS receiver-plane derivatives/discontinuities, projection clearance
   and default-policy handling without overwriting saved owner settings. Preserve
   the already-centered PCSS gathers. Check both depth conventions and gather order.
4. Qualify affected directional/projector, deferred/forward/probe, legacy/PBR,
   rigged/alpha-mask/terrain consumers and reconstruction modes with actual native
   rendering, independent masks, matched images and retained correctness bounds.
5. After quality passes, run a bounded matched baseline/candidate/restored GPU cost
   comparison at common shadow qualities without concurrent builds or validation.
   Report stage costs, no inferred FPS gain. Reject a failing quality/cost adaptation
   rather than widening scope or tuning one screenshot into apparent success.
6. Native build/app/decoder/signature checks, affected CPU/GPU suites, independent
   review, private evidence receipts and an exact separately named review app.

## Observed intake and PPD-826

- Canonical physical-host doctor exits0: native M1 Max/64GiB, macOS27.2.1/26B131, Xcode27.2/27B52, CMake4.4.4; Apple7 supported. Existing device-property deprecation warnings retained in private doctor log.
- Isolated branch starts clean from accepted main, including merged PR95.
- Both exact upstream commits are present as Git objects; no replacement refs used.
- Issue14 is open. No native baseline failure, corrective result, cost improvement
  or broad feature qualification is established yet. Register confirmed discoveries
  under stable PPD IDs before repair; this enhancement does not invent a defect.
- Private raw evidence belongs under ignored `.cache/issue-14/` or
  `artifacts/metal/`; no account, location, log or capture upload is authorized.

## Current disposition — stopped at the cost gate

The owner-directed conditional stop applies: the native quality adaptation works
on the controlled counterexamples but two measured cost brackets retain fixed-tier
overhead. No further algorithm, profiling or viewer work is selected. The owner
now authorizes preserving the source/results on the GitHub issue branch for later
decision. No qualified review app, main merge or release exists. See the final
qualification and publication handoff below. Owner acceptance remains absent.

## Branch publication handoff — 8 December 2026

The owner explicitly requests: “ok, push this all to branch on github, so i can
come back later to it and decide”. This authorizes publication of the complete
issue14 source, tests and aggregate findings on
[`codex/issue-14-native-shadow-bias`](https://github.com/levdarkheart-lgtm/AlchemyFork/tree/codex/issue-14-native-shadow-bias).
It does not accept the cost tradeoff, resume qualification, close issue14, merge
to main or publish a release. PPD826 remains deferred and827–832 retain pending
owner verification; their push approval covers this research branch only.

The final tested implementation is commit
`9ccb46861021a4603ec0a4f66a6564d1de5aa35d`. The publication handoff changes only
documentation/index records; its `indra`, `tools` and `.github` trees must match
that implementation. Native correctness/cost results above and below are reused,
not rerun or relabeled. Publication-only checks pass: `python3 tools/metal/issue_index.py`,
`python3 tools/metal/validate_harness.py` (51 required files), `git diff --check`
and `git diff --quiet 9ccb46861021a4603ec0a4f66a6564d1de5aa35d -- indra tools .github`
all exit0. Independent full-diff/history privacy review passes. The verified remote
delivery SHA and report link belong in
[issue14](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/14).
Raw logs, captures, images, compiled artifacts and session data remain ignored
and private under `.cache/issue-14/`; aggregate source-pinned findings are tracked.

## Initial source findings

PPD-826 records the missing fixed-PCF map-gradient normal push and still-clamped
PCSS slope. The intended PCSS gather block is already centered; leave that helper
and its independent integer-read regression unchanged. Current producer already
has the upstream near_free formula; only its policy comment is stale. Old/default
bias−0.002 yields0.028 clearance; proposed−0.0005 yields0.022. Upstream sphere tests
still hardcode0.028, so the native adaptation must explicitly test0.022 too.

Deferred light-map and projector consumers already compute marker-guarded geometry
normals but pass shading normals to shadow lookup. Use those guarded values in
these two upstream-equivalent wrappers; retain shading-normal facing and the
legacy PPD699 branch. Forward PBR's distinct upstream perturbed-normal contract
is not a blanket substitution target. Singular synthetic projection gradients
need a finite zero-push guard, while real projection/finite checks stay unchanged.


## Native baseline build and accepted controls

Private logs under `.cache/issue-14/` retain exact commands/output. Doctor/configure
and canonical tests builds exit0. No application source/objects were copied from
another worktree; pinned dependency installations alone are reused. Build channel
is `Alchemy Shadow Bias Review`, revision69872, source2fd91a38f6 at configure;
local c5fad0e6cf changes documentation/index only.

- `AL_METAL_MODE=tests AL_METAL_JOBS=6 tools/metal/build.sh build --target almetal_tests`: exit0.
- Same wrapper/build targets `almetal_light_map_normal_tests llrender_tests`: exit0.
- `MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1 AL_METAL_MODE=tests tools/metal/build.sh test -R '^almetal_tests/almetal_(shadow_gather|light_map_normal_contract|shadow_opaque|shadow_extended|rigged_depth_invariance|terrain_pass_publication)_test$'`: exit0, exactly4registered suites execute (gather/opaque/extended/terrain publication); the unmatched names do not add coverage.
- Same validated wrapper with `-R '^(almetal_light_map_normal_tests/|llrender_tests/(alpipeline_sun_shadow_projection_test|alpipeline_shadow_terrain_preflight_test|alterrainsurfacemaps_readiness_test|alshadow_height_publication_metal_test)$)'`: exit0,6CTest entries, including the normal binary's stray-case check;5actual test-file suites. This preserves current PR27/54/87 controls before behavioral changes.
- Frozen accepted shader SHA256: `16f7ca5b14be2bff2801b460b19011d164a3b6d27fdd9ca46b11b9a531eede5e`.
- Intake documentation/index harness passes; ordinary native build emits existing
  duplicate-static-library linker warnings. No native compile/test failure is
  concealed; new rendered quality controls are not yet executed.

## Baseline receiver and producer census

Current shader source2fd91a38f6 has7directional receiver sites: water8582,
plain-forward8984, simple probe/candidate9132, legacy/pre-water9292,
legacy-alpha9666, forward-PBR12918 and deferred light-map13636. The sole projector
receiver13279 calls shared projector8678. Keep each forward contract, use the
existing material-guarded geometry normal only in the two deferred wrappers,
and preserve shading-normal facing/cookie/frustum decisions. Existing constants
already contain every matrix, actual map resolution, signed bias, offsets,
PCSS scale, quality/probe flags and target height; no new CPU ABI is needed.

Raw shadow rows retain lower-row ordering and comparison is forward reference<=depth,
reverse reference>=depth. The producer signs constant bias once (pipeline26330);
sun×2 and projector×0.8 remain. PR54's finite-fit helper and PR87's ordered terrain
admission/omission are unchanged. Caster material/alpha/rigging/terrain paths stay
on existing raw-map production, including native depth clamp and current budgets.


## Preserved fixture build failure — PPD-827

First new rendered-fixture build exits1 before GPU execution: two Catch INFO
ternary expressions bind to the stream insertion before their condition, producing
MessageBuilder-to-bool compile errors. `.cache/issue-14/build-rendered-baseline.log`
retains the failure. No old executable is run as new-source evidence. Root takes
ownership of the completed new test file and corrects diagnostic grouping only.


## Preserved fixture validation abort — PPD-828

After correcting PPD827's two diagnostic parentheses, rebuild exits0. First
validated new-fixture run exits8/SIGABRT before rendering: direct Objective-C
pipeline creation omitted specialization of referenced optional shadow function
constants. Metal explicitly rejects i14_plane_receiver and macOS shows a test
crash popup to the owner. Seventeen assertions reached; no quality red is claimed.
Match production's empty specialization and retain validation; failure log is
`.cache/issue-14/rendered-baseline-01.log`. User reports the popup and directs
continuing work; main/installed viewer are untouched.

PPD829 records the separately inherited constant-biased perspective PCSS derivative
term. Both current/upstream share it; an independent known-plane GPU control is
required before changing that term or attributing a visible defect to it.


## Valid rendered baseline — before shipping algorithm edits

Corrected fixture source after diagnostic grouping and explicit empty optional
specialization builds0. Baseline02 runs with Metal API+shader validation and
unchanged accepted shader16f7ca5b, all268cells,7112assertions:7080pass/32fail.
Exit8 is an ordinary test failure, no new crash. Every adverse cell is one of
32self-lit perspective sphere cases: lit population39297, false-dark13.749–82.462%
across2m/5m fits, q0–3, forward/reverse and bothbias-clearance policies. Required
false-dark fraction is<0.5%. All224plane/silhouette cells and12sphere-contact
cells pass their independent expected masks. Mean brightness is not the oracle.

Private `.cache/issue-14/rendered-baseline-02/` retains all268floatRGBA maps,
per-cell counts, shader-hash manifest and baseline test executable hash; no image
or account data is uploaded. Baseline01's API abort and earlier compile failure
remain separate and are not quality evidence. Native pipeline shader algorithm
is still unchanged at this checkpoint. PPD826 is now reproduced.


## First native adaptation result

Core shader8650156c reproduces the upstream map-gradient normal push for every
fixed tier and removes the PCSS slope cap. Same compiled rendered fixture and
independent masks now pass all268cells/7112assertions with API/shader validation.
Fixed-PCF sphere false-dark is0; worst PCSS sphere fraction0.137415%, below the
unchanged0.5% bound. All contact controls remain within their original bounds.
Private candidate01 retains matched float outputs and full per-cell counts.

Actual deferred light-map candidate01 passes18300assertions/4cases, including
unchanged accepted High controls and new Ultra opaque/sky boundaries, bothnormal
precisions/depthconventions and an actual-source guard-disabled negative control.
It takes170.79s with validation/compilation; this is correctness run time, not
shader/stage GPU cost. Do not equate it with steady viewer performance.

PPD830 retains a later combined-test compile failure (ungrouped Catch logical OR)
before the separate829analytic GPU control ran. Correct test grouping and rerun;
no failed compile is called a rendered result.

Primary Apple MSL specification2026-06-04 §§6.11.1.1/6.11.1.3,pp235–236 confirms
Metal2.3+ discard_fragment continues execution and alone does not undefine later
rejoined derivatives. Both actual compilers targetMetal3.1. The earlier audit's
GL-style sky-order warning was too broad; no speculative shipping relocation is
selected. Retain the executed sky-edge controls and source-pinned spec finding.


## Independent inherited derivative control — PPD829

After correcting the separately retained Catch grouping failure830, actual-source
extraction of core8650156c executes140native analytic projective jets under API+
shader validation:895assertions/32fail, exactly16nonzero-bias perspective rows
with both slope axes wrong. The124other rows and all comparison-depth/determinant
checks pass. Extracted-body hashd0627d81 and all values stay in private
`derivative-baseline-01.log`. This proves the inherited mathematical term before
repair; it is not itself a visible-scene measurement. Correct only the unbiased
quotient z input; preserve final comparison bias, relative determinant guard and
all filter behavior, then run actual native red/green and raster qualification.


## Extended qualification and invalid test fit — PPD831

The unbiased quotient correction passes all140analytic cases/895assertions.
Full candidate01 then passes737724assertions/5actual deferred cases, including
perspective off-axis projector lighting with unchanged−0.0002/.04defaults,
allqualities/bothZ/bothnormalprecisions and separated geometry/shading normals.
Original268quality cells and actual native offscreen/near-plane depth-clamp
case also pass. The added140transition-cell case fails58assertions; retain full
candidate-quality-complete-01.log rather than calling this a complete pass.

The authored transition fits incorrectly used upstream's fixed fz atys0.36/.41.
For sphere radiusR=.12, light/axis orthogonality gives a conservative maximum
D/W=R/sqrt(ys²-R²). Therefore minimum receiver depth is0.5-(fz/2)*R/sqrt(ys²-R²).
At clearance.022/fz3.1866667 the two minima are−.0633284 and.0123020; neither
meets.022. Native fitting already enforces clearance. Register831 and assert the
independent geometric bound before selecting valid.45/.46/.48/.5fits (minimum
.0591473/.0694393/.0886031/.1060871). Do not alter bias/kernels/thresholds or drop
adverse source history. Retest; real remaining quality failures still block cost.


## Valid extended quality result and first measured cost

With independently validated receiver-fit bounds, transition02 passes all3raster
cases/532570assertions:268original cells,140two/four-cascade cells with distinct
maps and the actual native offscreen/near-plane caster clamp on/off control, all
fourtiers/bothZ. The actual deferred suite passes737724assertions/5cases,
including perspective off-axis projector with unchangedspotdefaults; derivative
control passes895assertions/140jets. Combined1,271,189quality assertions pass.
The invalid831fits, pre-specialization crash and compile failures stay retained.
No whole-viewer/motion/complete-feature acceptance follows from these fixtures.

First exact-command cost run succeeds with310448assertions, all23760rows,
21600measured/2160warmup samples,72cells and completefooter. No builds, viewer or
other GPU tests run concurrently. M1Max/ACpower98%charging; pmset reports no
recorded thermal/performance warning. Baseline16f7ca5b/candidate97b0907a shader
hashes, wrapper/input recipes and source stat identities are stable. Test binary
SHA2566418bd1b7f64a178d1fd894558b28e87c6f6b9fa2a548c1d757a487c11352f0c.
Private cost-main-01 retains rawJSONL, exact command output and power/thermal data.

GPU timing is the512²clear+single receiver fragment pass+store command envelope,
not isolatedshader time or viewerFPS. Acrosssixrecipes, Highq2median increases
~1.8–4.5%againstinitialbaseline/~3.6–5.3%againstrestored; Ultraq3mostlynearflat,
with two ~20%baseline-restoration drift cells acrossalltiers. Lowq0has~10–16%
representativeoverhead and Mediumq1~7–10%; p95contains large scheduling outliers.
Do not discard adverse cells or call performance passed. Independent cost review
is in progress. One exact same-algorithm simplification is under mathematical
review: dot(gu,side)=dot(gu,n) becausegu/gv are orthogonal to cross(gu,gv).
Only if valid, remove redundant ray normalization/projection, retain singularity
andfinitefallbacks, rerun unchanged quality gates and one bounded cost comparison.
No bias/kernel/tier/budget changes or other-subsystem optimization is selected.


## Existing broad regressions and selected local algebra trial

First broad API/shader-validated run executes22suites/328.94s:19pass,3fail.
Temporal foliage exactly repeats retained PPD610(5cases/54of70785failures);
SpatialHDR exactly repeats800(2640failures). Current same-binary accepted-shader
foliage override control is running; do not broaden into fixing reconstruction.
The mega-GPU file passes62/65cases, with6stale HDR admission assertions registered
under832: accepted49810alreadyadmitsRGBA16F, while negatives predate that change.
Use R32F for those negative inputs and preserve allerror/rejection assertions,
still-valid SDR-half rejection and separatepositiveHDRcoverage. No rendererfix.

Two independent mathematical reviews approve one bounded simplification of
normal-push arithmetic: gu/gv are perpendicular to their cross product, so
projecting n off the normalized ray before dotting gu/gv is redundant in real
arithmetic. Remove only ray normalization and the side vector; retain all finite,
positive gradient/cross guards, normal normalization, reach/denominators and final
finite/nonzero-w fallback. It is not promised bitwise equivalent; same strict
rendered/analytic/constant-matrix/specialization gates must pass before one
repeated measured comparison. First implementation/cost is preserved at local
fc08555241/source97b0907a; no other-subsystem optimization is selected. If this
single attempt still fails the owner's gates, stop rather than forcing adoption.


## Final qualification and decision — 8 December 2026

**Outcome: native visual improvement demonstrated; cost gate unmet; attempt stopped
without promotion under the owner's explicit instruction.** PPD826 is deferred for
this cost-rejected attempt; underlying main quality limitation is not declared
fixed. PPD827–832 retain tested corrections and all failures. Issue14 stays
open for owner disposition; no further experiment is assigned automatically.

### Exact source and artifacts

- Accepted base: `2fd91a38f6f0c0ef6a901807ca0b26589a8736c6`.
- First port and first cost: commit `fc08555241`, shader
  `97b0907a90c23b7a654ae669d90af266f2ee0ece6ef56e266ade79e30131aca8`.
- Final shader after the single reviewed direct-dot simplification:
  `7bef9f828e80406c5b0682d73b12548001e8cdc9e20b11bf17be64845fe4407e`.
- Frozen accepted shader:
  `16f7ca5b14be2bff2801b460b19011d164a3b6d27fdd9ca46b11b9a531eede5e`.
- Final native test executable SHA256:
  `d4e76dd80f1dc21c2940b29b1aea40b8049d65431d51c247c79e1e427f720885`.
- Final tested implementation commit: `9ccb46861021a4603ec0a4f66a6564d1de5aa35d`.
  Worktree/branch and canonical build identity are above; issue14 retains the remote
  publication receipt. Owner-installed viewer and settings are untouched.

### Final executed correctness checks

Canonical tests build targets `almetal_tests almetal_light_map_normal_tests` exit0.
`MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1 AL_METAL_MODE=tests tools/metal/build.sh test`
with the10suite selection in private `direct-dot-quality-01.log` exits0/253.73s:

| Test file | Cases | Assertions | Result |
| --- | ---: | ---: | --- |
| Light-map normal/depth/sky and actual perspective projector |5|737724|pass|
| Water clip rendering |4|744953|pass|
| Alpha contact/fog |2|234341|pass|
| Positive EDR quality |13|30348|pass|
| Full native GPU suite, corrected unsupported-format controls |65|129492|pass|
| Shared main lighting/projector encoder |8|6126|pass|
| Independent raw gather/order oracle |1|34626|pass|
| Independent rendered shadow/cascade/native caster controls |3|532570|pass|
| Actual-source projective derivative oracle |1|895|pass|
| Function constants/specialization |1|431|pass|

Original native self-lit sphere baseline failed32quality assertions, with13.7–82.5%
false-dark populations across smooth facets/perspective fits. The candidate fixed
PCF populations are0false-dark; worst PCSS remains below the unchanged0.5%bound.
Nearby contact, steep-plane, silhouette, cascade and offscreen caster controls
retain their original bounds. Test fit/grammar/specialization failures remain in
PPD827/828/830/831 and are not disguised as algorithm red controls.

The initial broader22suite run passed19, with exact retained610foliage and800HDR
Spatial failures and six stale832HDR negatives. The832fixture repair now passes
all65native GPU cases and explicit positiveHDRcoverage. Accepted-shader override
proves the same54foliage failures with the same executable;610/800stay open. No
threshold, feature, resolution, tier, bias override or budget was reduced.

### Measured cost — both runs retained

Each bracket has30warmups plus300measured completed native commands per cell,
all4tiers×6recipes×baseline/candidate/restored:23760rows,21600measured,2160warm,
72cells. Both pass310448assertions with complete/stable-source footers. Independent
read-only audits recompute every quantile and verify source hashes, input recipes,
counts, timestamp order and durations. No builds/other GPU tests/viewers run during
these comparisons. Both are AC-powered M1Max runs with no recorded thermal warning.

| Final candidate vs restored median GPU envelope | Observed change |
| --- | ---: |
| Low, all6recipes |+8.3–12.8%|
| Medium, all6recipes |+6.8–9.8%|
| High,5ordinary cells |+1.4–5.2%|
| High, flat directional transient, all300samples retained |+57.9%|
| Ultra, all6recipes |−3.9%to+3.1%|

The anomalous High cell is109.750/174.167/110.333microseconds at baseline/candidate/
restored medians. Its candidate30-sample block medians decline from~211–265us to
~115us;169/300samples exceed150us. Cause is unproved. It is not discarded, called
one outlier, declared a stable57.9%algorithm cost, or used to infer viewerFPS.
Other Low/Medium overhead persists independently of that anomaly. The first run's
lower-tier overhead and two19–21%restoration-drift cells also remain retained.

GPU scope is attachment clear + one receiver fragment render + store at512²,
using identical proposed-bias/clearance inputs and6directional/projector recipes.
This is actual completed GPU command time, **not isolated fragment duration,
whole-viewer frame time or FPS**. Three contiguous legs are not randomized or
interleaved pairs. Large p95outliers do not justify a tail-improvement claim.
The local algebra refinement was the only additional trial; it preserved quality
but did not establish the required cost result. Stop rather than invent a pass
threshold, waive the observed overhead or expand into another subsystem.

### Evidence and unexecuted boundaries

Private `.cache/issue-14/` retains all failed builds/API aborts, accepted/candidate
shader snapshots,268matched raw baseline/first-port images and per-cell counts,
correctness logs, both complete costJSONL streams, power/thermal observations and
source/executable receipts. Numerical visibility PNGs under `visual-evidence/`
show the matched first-port before/after at fixed bias; they are source-pinned to
16f7ca5b versus8650156c, not relabeled as final7bef9f images or beauty screenshots.
No raw log/capture/image/account data is uploaded.

Two independent source/algorithm audits and final full-diff cleanup/privacy review
find no implementation blocker; cost audits do not overturn the stop decision.
No temporary shipping diagnostics, runtime preference, new resource owner, CPU ABI,
retired backend or quality reduction is introduced. Existing High/probe constants,
gather ordering, forward normal contracts, legacy marker guard and accepted
finite-projection/terrain-readiness repairs remain intact.

A full viewer application build, app/signature/decoder-package verification,
separately qualified review app and normal-profile static/motion/stop observations
across Native/Spatial/Temporal/Aurora were **not run after the failed cost gate**.
No in-world/owner acceptance or whole-product completion is claimed. The existing
local-only one-frame profile route was inspected, not executed; it would add
observer work and disable shadow overlap, so it is not profiler-freeFPS evidence.
The owner requested stopping on failed gates; do not silently resume this path.
