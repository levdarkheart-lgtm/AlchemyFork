# Issue127 — Apple GPU private-array investigation

Issue: https://github.com/levdarkheart-lgtm/ReziumViewer/issues/127

Base: current origin/main `4198afc14c90a4e04d0bfc470e08c2e9e16089a0`.
Branch: `codex/issue-127-apple-gpu-arrays`, local and not published.
The completed issue125 isolated worktree is reused sequentially to preserve its
build cache without creating another checkout. The accepted integration branch,
review app and private evidence remain intact. Main is clean and synchronized.

Root owns the investigation and this ledger. Parallel agents performed read-only
probe/shadow/terrain/Aurora/embedded-MSL audits; no renderer path was edited.
Serialize any later shader, pipeline, generation, CMake or shared-ledger edits.
This is an enhancement investigation; no new PPD defect is invented before a
performance problem is demonstrated. Register a discovered defect before repair.

## Grounding and candidate inventory — 15 December 2026

Small mutable per-thread arrays and runtime vector-lane indexing can force stack accesses or expensive selection on Apple GPUs. Investigate the native shader sites and the pinned Aurora modules on M1 Max; preserve current output and accepted pool/interpolation behavior. This is an enhancement investigation, not a proven new rendering defect or an FPS claim.

Owner request: after merging the accepted pool/interpolation work, create this separate branch/issue, audit the supplied Apple GPU performance report, and find additional applicable sites. [PR #126](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/126) is merged as `4198afc14c90a4e04d0bfc470e08c2e9e16089a0`. Its complete tree equals tested/audited head `3ba892b9a47e623544120ca8f6bf0ac48f5b30c4`; pool, interpolation and sharpening ancestry are preserved. Shader line references below are pinned to this identical source.

The mechanism is grounded. [Apple’s 2016 talk](https://developer.apple.com/videos/play/wwdc2016/606/) and [Apple’s 2020 talk](https://developer.apple.com/videos/play/wwdc2020/10632/) warn about dynamically indexed per-thread arrays and recommend compiler statistics. They also say fixed loops may unroll. Array syntax alone does not establish a spill. Constant resource tables and threadgroup reductions are different cases.

[Aurora PR #6141](https://github.com/Aurora-Viewer/Aurora-Viewer/pull/6141) combines scalarization, value structs and duplicate history-read removal. Its author reports accumulation 8.8 → 5.1 ms and reactivity 2.0 → 0.6 ms on iPad Pro M5; this is neither an isolated attribution nor an M1 Max forecast. The modified passes are Aurora/FSR, not MetalFX. Our committed/generated Aurora modules predate that patch.

Initial source inventory, all in `indra/almetal/shaders/almetal_builtin.metal` unless stated:

| Priority | Candidate | Qualification needed |
| --- | --- | --- |
| First | `ALMetalBaseProbeSums`6530: five mutable two-family arrays, runtime `family`, passed by thread reference into taps | Generic path is a credible candidate; automatic-sphere specialization makes family 0. Existing profiles share a function name between these PSOs and do not prove which is selected. Establish actual selected specialization and emitted cost first. |
| First, only in Aurora | Four vendored/generated Aurora modules; private neighbor/history arrays and pointer helpers | PR6141 is absent. Import only the scoped shader changes, regenerate the embedded `sources.h` with the pinned offline translator, verify provenance/ABI/output, then measure Aurora selected. Re-pinning metadata alone changes no runtime shader. |
| Next | `almetal_shadow_gaussian_pcf`8078: `wx[6]`, `wy[6]`, runtime widths 2/4/6 | Check function-constant propagation and emitted spills/selects. Preserve tap order, shadow orientation and reverse-Z. |
| Additional | Native-water hex helpers4185–4366: `corners[3]`, `offset[3]`, array helper arguments and vector-lane accesses | Actual source match, both fragment/vertex routes. This is Linden/native water, distinct from the animated object pool. Measure active cost before prioritizing. |
| Conditional | Terrain10076/10476/10693: rows[4], cells[3], slopes[3], weight/luma lanes | Literal 3/4 loops and constant reads may already scalarize. Compiler evidence before changes. |
| Low | Probe SH reduction12356: `sums[4]`, `values[8]`, dynamic slot/RGB lanes | Four reduction threads per coherent probe update, not main-view per-pixel evaluation. Preserve half packing and row accumulation. |
| Low | Selection-wire clipping20333–20552: runtime clip count/corners and private array helper arguments | Selection-only route; no ordinary world FPS attribution. |
| Low | Material-preview exposure histogram; probe debug intersection pair; DoF blur taps/weights | Preview/debug/optional effect routes, several fixed loops. Confirm activity and compiler cost first. |

The five owned `.metal` files and production embedded MSL were inspected. No further equivalent hot candidate was found outside builtin/Aurora. Fixed constant PCSS tables, constant probe-neighbor buffers, texture arrays, and shared reduction storage are not classified as private stack-array defects. No universally redundant probe cubemap read was proven. A source-level duplicate Half-SSAO depth fetch exists, but the retained matched profiles explicitly attest Full AO, so it is not evidence for the current workload.

Proposed implementation boundary: one measured candidate per change, preserving operation/texture-tap order, probe families and traversal limits, UVs/LOD/samplers, shadow math, address spaces and ABI. Do not mix in half precision, fast-math, probe caps, global unrolling, disabled bounds checks or unrelated upstream updates. Private working-array structs may be scalarized; constant buffer references stay constant references.

Acceptance for each renderer candidate, including while default Off:

1. Declare Class 2 for scalarization. Byte-identical output alone does not establish the owner’s Class 1 definition of removing noncontributing work. Default-off candidate/reference and same-input comparison; retain current fallback and certify supported modes. At identical exposure, no display channel may differ by more than 1/255; stored HDR difference must stay within 1% plus a proposed 1e-4 linear floor near black. Report changed-pixel count and maxima with a heat map; larger differences require explanation or correction. The floor is a proposal, not owner approval. Retain the five-view owner review.
2. Record actual selected pipeline/function constants, effective reconstruction path, compiler register/spill/instruction remarks where available, and a timing-independent source/emitted-work count. Record unavailable telemetry explicitly. Source suspicion alone is not a performance result.
3. Live matched off/on/off with four Frame Profiles each, stage medians/ranges and frame interval, plus image checks. State best-case saving from the measured stage before code; do not forecast from another GPU or the historical 27 ms aggregate. No private harness timing rounds before the live check.
4. Canonical build, focused CPU/Metal/API/GPU/output checks, no new per-frame allocations, strict owned-graphics audit and exact shader/executable identity. Every viewer run gets actual startup-to-Quit log review and OpenHTJ2K identity verification.

Initial audit result, before the owner-directed bundle below: read-only audit only. No array optimization, new GPU capture or new performance measurement has been implemented/performed. First next action is proving the active ordinary probe specialization using retained capture metadata where possible; then choose the largest demonstrated source/emitted-cost candidate. Owner acceptance and publication of a future renderer change remain separate.


## Source and execution boundaries

The builtin shader SHA256 is
`65600bb2d9401e928003a900ba1c87ea75723b410a641afec0673c4f6f24d5cb`.
Merged main and audited3ba source agree exactly. Actual Aurora algorithm pin is
`ee458fbf1d95e98c5b3a55c0027a523bb28d7e7f`; the offline Naga pin is
`6c13013b3f9c8a7e45154d45d120ada0cbe55a23`. Runtime `almetalaurora.mm`
compiles the committed embedded `sources.h`, which exactly matches the four
committed generated modules. Metadata re-pinning alone changes none of them.

The retained twelve pool profiles use the ordinary mixed base/sky/point/projector
encoder with `almetal_world_ssr_tile_base_fragment`. Generic and automatic-sphere
PSOs share that entry. Frame Profile metadata does not record their differing
function constant 9, so those names do not prove which family index runs. The
separate automatic-traversal entry would be discriminating, but is not bound in
these profiles. Do not equate aggregate lighting duration with array overhead.

These profiles explicitly report effective Full SSAO (`half_resolution_active`
false, full-point upsample and matched producer frame), despite a requested Half
setting. Therefore a possible duplicate depth read in the Half-only helper is a
source lead, not current-workload evidence. No universally redundant probe-cube
sample was established: directions, LODs or resources differ. Private-array
rewrites may increase live values or instruction size; measure the complete path.

Fixed-loop local `const` arrays in DoF/debug remain per-thread runtime data;
they are distinct from compile-time constant/resource tables. The probe SH
reduction dispatches four threads per coherent irradiance update; selection
clipping is selected-triangle work; preview exposure is a material-preview path.
These are not ordinary full-screen base-lighting costs. Native-water hex helpers
belong to Linden/native water, not the animated object pool accepted in issue125.

The wider report's blanket register-pressure diagnosis is not established for
this M1 Max frame. [Aras’s measured example](https://aras-p.info/blog/2026/10/05/Unroll-a-loop-make-shader-10x-faster/)
also changed selection/addressing instruction mix while register count stayed
constant. Keep generated addressing cost, spills, register occupancy and texture
work as separate hypotheses. Do not generalize private working-data value
passing to constant-buffer owners: Apple also recommends bounded constant data
passed by reference for uniform preloading.

## Validation and next boundary

Read-only source/provenance checks and independent review are complete. No new
shader/compiler/GPU test, capture, viewer run or performance experiment belongs
to this array task yet. No array optimization or FPS improvement is claimed.
The initial source is the qualified integration in the [issue125 ledger](issue-125-temporal-uv.md); the new branch changes documentation only. The canonical-venv `python3 tools/metal/validate_harness.py` passes (51 required files), and `git diff --check` passes. The first pointer update exceeded CURRENT/WORK recovery line limits; the pointers were compacted without deleting historical content, then the harness passed. No native build was repeated for this documentation-only audit.

Next: establish actual selected probe specialization from existing capture or
pipeline metadata where possible; confirm its relevant emitted cost. Choose one
measured candidate, state its best-case saving before code and honor the owner's
under-3 ms skip rule. Aurora work must be measured with Aurora actually selected;
it cannot improve Apple's opaque MetalFX Temporal implementation. Keep other
candidates as a ranked inventory rather than bundling unmeasured rewrites.


## Owner-directed bundled review — 15 December 2026

The owner now explicitly requests optimization across all audited sites followed
by their own viewer test. This supersedes this task’s earlier one-candidate and
under-3 ms screening plan for a bundled review only. No isolated M1 Max saving
can be derived from the existing aggregate profiles; no pre-code estimate or
external-GPU speedup is presented as an expected result. The requested candidate
is Class2, with a default-Off same-session reference/optimized switch and no
quality/sample-count change intended. Full image/certificate/heat-map/default
acceptance remains separate; the owner is requesting an initial performance
trial, not approving production promotion or publication.

Root owns newview pipeline/display/settings/menu, CMake, integration, checks and
this ledger. Three temporary isolated source-only worktrees own (1) builtin MSL,
(2) Aurora vendor/generation/runtime, (3) shared pipeline variant creation/bind
and its GPU regression. Shared shader edits are serialized to one owner. Root
alone owns the existing canonical build tree. No proposed native code is pushed.

Implementation contract: constant10 `almetal_scalar_arrays` selects builtin
reference or scalarized code at PSO compilation. Only affected PSOs precompile
both immutable states. The frame-boundary selector chooses them without shader
compile or allocation on switch; history resets at the boundary. Aurora keeps
its current generated source/reference and imports only the scoped PR6141 work,
regenerated with the existing translator. Constant resource tables and shared
reductions remain unchanged. The new menu is Shader Array Optimisations
(Experiment), setting RenderMetalShaderArrayOptimizations, source defaultOff.


## Combined implementation prepared

Builtin source66eb3da774 is integrated with separate constant10 reference/On
paths. The complete checklist covers probe sums (generic/automatic/water),
Gaussian PCF, terrain height/hex/PBR/weight lanes, native-water hex, probe SH
packing, DoF, selection topology, preview histogram, debug intersections and
fixed skin/display lanes. On-only Half-SSAO depth reuse forwards BASE's already
sampled depth without changing the guide kernel. Constant/resource tables,
threadgroup reductions and literal-only SMAA offsets are unchanged. The retained
Off bodies pass26/26 source-token comparisons; standalone Metal3.1 compile and
metallib link pass. Preview64-bin scalar state/code expansion is a known
qualification risk, not an asserted performance benefit.

Aurora e2ac33c/1daee223 is integrated with the exact four scoped PR6141 patches
applied to the existing ee458 base. Current reference WGSL/MSL/header bytes are
unchanged. The locked Naga translator regenerated them byte-identically using
installed Rust1.100.1 before emitting the optimized namespace/tree; actual
compiler/import identities and whole-file differences from upstream PRhead are
in optimized-wgsl/IMPORT.json. Six translation/provenance checks pass, and all
four optimized modules compile with the actual Metal4.0 compiler. No Rust/wgpu
runtime dependency was introduced. Both Aurora bundles are prepared once;
optional failures preserve reference availability with explicit diagnostics.

The pipeline owner prebuilds affected vertex/fragment/compute pairs, preserves
caller fragment constants and uses the safe common compute dispatch limits.
Runtime toggles select immutable native states without compile/allocation and
without invalidating cached indirect commands (those inherit bound PSO). Failed
optional optimized states retain reference and increment a live fallback count.
Frame Profile records actual selector, pair/fallback counts and actual encoded
Aurora variant. Existing raw-Metal fixtures now specialize the selector too.
New GPU checks cover stage selection, fallback/lifetime, production-factory
availability, exact stored probe/depth Off/On/Off and chronological Aurora
HDR/actual offscreen SDR comparison plus submission/abandonment on toggles.

The subsequent builtin followup a6c027c76f also scalarizes legacy terrain material lanes and makes optimized probe sums pass/return by value. All 27 retained Off bodies compare token-identical to their original source. Three independent reviews, including the followup, found no semantic blocker. Execution results follow; source/compiler checks alone are not a viewer image or FPS result.


## Review build 70020 — local validation

The owner-test application is **Alchemy Array Optimisation Review26.4.0.70020**,
built from `eeb7500c8be70588821bb6b63a02580457050542` on M1Max/macOS27.2.1,
Xcode27.2/27B52. The later `8cc0e75f98` changes only the frozen HDR test control;
no application/shader source changed. Previous accepted70008 remains byte-identical.
The issue branch is local, with no code push, PR, merge or release for issue127.

Application path (in the reused isolated checkout):
`build-Darwin-ninja-os-arm64-issue125/newview/Release/Alchemy Array Optimisation Review.app`.
Executable SHA256 `1ddca0e1ff890df666c3fcf565111c93914e3081d1ab3c35e56624f3d144e7e9`;
packaged builtin metallib `54bb2cffc364c1efa246b98d33e7153b820526666c3c8bebe55099860a088358`;
builtin source `08e581c00d9c91fe9fcf15bb1088a479c9e0ea8ef4657f5e6152cae7bd5eaf7e`.
The binary embeds the exact eeb7500 source identity. Normal profile startup and
sole OpenHTJ2K runtime identity are recorded separately at launch, not inferred
from this static receipt.

| Check | Actual result |
| --- | --- |
| `tools/metal/doctor.sh`; canonical `build.sh configure/build` Release/tests, channel Alchemy Array Optimisation Review | Pass; application and affected test targets built. Root alone owned the build tree. |
| Portable Metal tooling suite | 287 tests:286 passed,1 explicit retained-fixture skip. |
| Aurora translation/provenance; actual offline compiler | 6 passed; all4 optimized modules compiled with Metal4.0. Builtin standalone Metal3.1 compile/link passed. |
| CTest native graphics preferences, preset roundtrip, reconstruction eligibility | 3/3 passed. |
| `verify_app.sh`; `codesign --verify --deep --strict`; `audit_gl.py --mode strict` | 346ARM64 objects,0 invalid; ad-hoc integrity passed; no blocking owned-graphics boundary finding. No DeveloperID/notarization claim. |
| New pipeline variant/API/GPU group | 1475 assertions/3 cases passed, including actual production factories, zero unavailable optimized pairs, transition/failure/lifetime paths. |
| New same-input probe/Aurora comparison/API/GPU group | 697502 assertions/3 cases passed. Stored probe colour/depth Off/On/Off byte-identical. Four chronological Aurora input sequences showed0 changed HDR/intermediate/actual offscreen SDR pixels; transaction/abandonment checks passed. |
| Binding plus instrumented cache checks, Off and On | 1960 assertions/6 cases each passed under API+GPU validation. |
| Disk archive/recovery checks, Off and On | 13121 assertions/8 cases each passed with shader validation absent, as required for durable archive tests. |
| Probe/transparency/water/HDR/hero/HalfAO/post checks | Off7920573 assertions/28 cases passed. On27/28 initially passed; only the frozen HDR control failed18 assertions. Corrected HDR-only On rerun1343 assertions/2 cases passed; production code, expectations and tolerances unchanged. |
| Selected production lighting/terrain/SH/DoF/preview/selection GPU cases, Off and On | 35081 assertions/8 cases each passed under API+GPU validation. |
| `ctest -R ^almetal_rigged_depth_invariance$`, Off and On | 1/1 passed in each mode with API+GPU validation, using the exact offline library. |

GPU test mode is test-only environment `AL_METAL_TEST_SCALAR_ARRAYS=0` or `1`;
the Catch listener and raw fixtures actually specialize the affected functions.
Validated groups use `MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1`; GPU work is
serialized. Exact selectors, commands, outputs and failures are retained in the
private issue127 receipts. They are correctness checks, not private FPS/timing
benchmark rounds. No performance number or spill/register reduction is claimed.

Retained failures: the first build exposed a Catch INFO ternary precedence error,
fixed in5bafe3f19c. An initial disk-cache command incorrectly enabled shader
validation: instrumented pipelines intentionally bypass durable archives, so12
cache expectations failed. Correct uninstrumented runs pass. The new On selector
also selected the unmodified safe scalar SH code in the intentionally unsafe HDR
control. Pinning only that frozen library to referenceFalse restores the original
negative control; all18 expected-infinity assertions remain. Independent review
confirmed the test-only correction. No shader fix or relaxed assertion hid it.

All three temporary agent source checkouts have been removed after clean-status,
commit/receipt preservation and integration; their branch refs remain. The root
reuses the existing issue125 checkout/build cache. Other tasks' checkouts and the
main checkout are untouched.

Owner test: **Develop → Rendering → Shader Array Optimisations (Experiment)**.
Off is the complete reference; On selects the bundled changes. Keep the same
scene/camera/settings and let each state settle before comparing FPS and four
Frame Profiles. Aurora changes apply only with Aurora actually selected; builtin
changes apply on the relevant routes with Standard, Spatial or Temporal as well.
Frame Profile records actual builtin pair/fallback counts and actual encoded
Aurora variant. No automatic camera, environment, login or graphics override is
part of this handoff. Startup-to-Quit actual log review remains required.

Limits: this is a default-Off initial owner trial, not the full Class2 mode/image
certificate, a full-window EDR/display comparison, heat-map comparison UI, five
reference-view acceptance, or measured M1Max improvement. Preview scalarization
may increase code/live state. Compiler spill/occupancy attribution and matched
live Off/On/Off stage/frame interval results remain unmeasured. Keep reference
fallbacks; owner acceptance and the standing scoped publication authorization
remain separate from automated correctness passes.


### Packaging preflight correction and first startup

The test-target rebuild's automatic CMake configure refreshed only the review
bundle's two Info.plist version strings to70021, although its unchanged signed
executable still reports70020. The initial launch helper checked executable and
metallib but missed that bundle-metadata mismatch. The final deep signature check
caught it. The exact owned first process was ended with bounded identity-checked
SIGTERM after two native UI Quit attempts were refused by the desktop target
change guard. This is not recorded as a normal UI logout. Its full byte0-to-exit
watch and failed signature check are retained privately.

Restoring just those two version strings to70020 restores the **original** deep
strict signature, exit0; no re-signing or executable/shader modification was
needed. The next-launch helper now also requires matching bundle versions and
a passing deep signature. The corrected application remains sourceeeb7500 and
retains its original hashes; no further configure/build touches its bundle.

That first run used the actual normal AlchemyNext profile with no CLI graphics,
login or environment overrides; its remembered behavior entered the world.
Startup identifies sole OpenHTJ2K0.27.0 pixel decode and binary70020. Continuous
review retained107warnings and0ERROR/FATAL: remote material requests failed,
four texture HTTP403 responses became missing assets, stale appearances and
pre-capability/startup messages were observed. These are not blanket dismissed
as expected or attributed to the array changes. A shutdown exact-snapshot refusal
is also retained under the existing PPD493 boundary, not treated as a successful
logout snapshot. No new FPS, owner visual acceptance or full mode coverage is
inferred from startup. The next owner-use session gets a new exact-PID watcher.


Corrected second launch: exact70020 is open for the owner. Native UI observation
confirmed the login screen and remembered normal profile; no UI input, pose,
graphics or environment command was performed. Actual startup reports70020 and
sole OpenHTJ2K0.27.0 pixel decode, the normal AlchemyNext settings path, and its
private logfile self-path. Kernel PID/executable and open logfile FD agree.
The new watcher scanned byte0 and remains active through owner use/Quit; its
latest reviewed state had0ERROR/FATAL and no critical renderer finding. Warnings
remain retained for caller/context review, not blanket suppressed. Deep strict
signature passes again after corrected launch. Owner FPS/image acceptance remains
pending. Private readiness/session receipts bind this ongoing run precisely.


## Owner live Spatial75 trial — 15 December 2026

The owner records four ON profiles09:45:50–09:46:15UTC, a second requested-OFF
set09:49:26–09:49:53that still attestsON, then four confirmed-OFF profiles after
the actual09:53:41OFF transition. The second set is preserved asON, never relabelled
as an OFF control. Every profile attests821livepairedPSOs,0reference fallbacks;
currentAurora_encoded=false. Runtime source/app/shader identity remains70020/eeb7500.
All12profiles have40complete main-view encoders. One confirmedOFFprofile has an
unavailable extra hero/view2/face3spot-shadow counter (54/55overall); all main
stage rows remain complete. All938validstage intervals recompute exactly from
calibrated raw timestamps. Eighteen shared bound entry-point sets select different
nativePSOidentities ON/OFF,42remainstable; bothONsets select identical identities.
This verifies actual compiled-pipeline switching, not just the checkbox.

Main fragment-stage elapsed intervals, except exposure compute, median[range]ms:

| Stage | ON1, four | ON2, four still ON | Confirmed OFF, four |
|---|---:|---:|---:|
| Combined base/sky/point/projector | 17.327[17.060–17.422] | 17.324[17.100–18.378] | 17.391[17.357–17.496] |
| Full light map/sun+AO | 5.382[4.215–5.820] | 4.842[2.552–5.814] | 5.216[2.730–6.274] |
| Horizontal AO blur | 2.787[2.738–4.099] | 2.769[2.758–4.285] | 2.744[2.727–2.828] |
| Vertical AO blur | 2.303[2.203–2.531] | 2.547[2.337–2.758] | 2.498[2.209–2.776] |
| G-buffer fragment | 3.184[3.177–3.270] | 3.177[1.602–3.275] | 3.181[1.720–3.190] |
| Ordered alpha/haze | 5.367[5.323–5.418] | 5.114[4.644–5.193] | 5.051[4.906–5.282] |
| Exposure meter compute | 1.308[1.231–1.378] | 1.220[1.083–1.359] | 1.269[1.205–1.308] |

Combined lighting differs by only0.064–0.068ms/about0.4%, with overlapping ranges;
other stages move in both directions. **No meaningful stage benefit or FPS gain
is established in this workload.** Do not sum overlapping intervals or infer an
exclusive frame saving. No capture-free presented-frame interval distribution
was collected for these phase windows; rolling UI stats are not substituted.

The owner reportsSpatial75 and requestedHalfAO/projector batching/coarse meter.
Actual world inputs2592x1626 upscale to3456x2168. HalfAO isfalse/full_point at
2592x1626; projector batching isfalse with16scalarprojectors,2shadowed and0batches,
with current-frame witnesses. Those paths requireNative. Coarse exposure is also
excluded by theNative-only caller certificate; its per-frame tap witness is
unavailable/frame0, so its zero fields do not certify actualtaps. The batch-request
checkbox istrue only inON1 andfalse inON2/OFF, but never changes actualencoded
batching in any arm. Other checked controls/window/owneravatar position agree;
completecamera/environment/sceneinput matrices and GPUclockstate are unexported.
Historical12DecemberNative3456x2168data remains preserved as context, not a
matched arraycontrol. CurrentSpatialdoes not exercise the importedAuroraFSRwork.

Two independent source reviews confirm real construct removal inOn: probe
privatefamilyarrays become namedfield value structs; Gaussianwx/wy arrays and
runtime taploops become explicitweights/blocks; terrainrows/cells/slopes/luma and
fixedlanes become namedvalues. Genuine content-dependent probe walks, external
constant tables/resource arrays and referencebranches remain. Actual source
references and scoped16historytap nominaloffset/reuse audit are retained privately.
This does **not** prove reducedmachineinstructions, registerallocation or spills.
The earlier suggestion thatthecompiler mightalreadyhaveoptimizedtheoldsource is
an unverified possibility, not a finding or an explanation for these timings.

The owner points again to the full Apple GPU Metal performance tips report.
Its first-tip mechanism is supported by the linked Aras missed-unroll/stack/select
analysis and AuroraPR6141. Exactreport and primarysources have been read. The
remaining observation is compiledOff/OnGPUcode for activeM1Maxspecializations;
installed metal-tt/metal-objdump/metal-binary-perf capability discovery is underway.
No additional performanceclaim, codechange, owneracceptance orpublication follows
from these source/data audits. Original arrayexperiment stays defaultOff/local.


## Owner production promotion — 15 December 2026

The owner explicitly requests always-on retention, deletion of the experiment
choice, scoped issue/PR/main merge/push and closure. Existing issue127 is reused.
This changes the prior defaultOff policy for this named scope; it does not prove
an FPS/spill benefit or waive output correctness. Original0054342arraytree and
all comparisons above remain historical evidence. Frame interpolation is parked
locally at codex/issue-67-checkpoint-20261215/91b74c9955; none of those native
repairs belongs in this promotion.

Fresh isolated production-promotions-20261215/Alchemy starts at current
origin/main4198afc14c90a4e04d0bfc470e08c2e9e16089a0 on branch
codex/issue-127-shader-arrays-production. Keep accepted4198pool/sharpening lineage.
Flatten promoted builtinshader bodies, keep one canonical patched Aurora bundle
with pinnedbase/scopedpatch provenance; delete selectorconstant10 and pairedPSO/
secondbundle/settings/menu/profile/reference-only machinery. Keep legitimate
constant9 and output/resource/ABI guards. Useful behavioral regressions stay;
selector/fallback/A-B-only cases retire, SHunsafecontrol must target the promoted
namedpack clamps and retain18expectedinfinities. No new rendererfeature or
reconstructionroute is introduced. MainC++singlePSO owners need no experimental
infrastructure transplant. Fresh canonical build and focused tests are pending.


### Clean production candidate

The candidate is implemented directly on4198 with one runtime route.28 builtin
constant10 arms are flattened,12 obsolete reference definitions removed and10
forwarding wrappers consolidated.316 vertex/fragment/kernel entry signatures and
bindings remain token-identical to4198; legitimate constant9 stays. All27 named
SH pack clamps are retained, and the HDR frozen negative control removes exactly
those scoped clamps while keeping18 expected-infinity assertions. Main's existing
singlePSO/runtime classes and no-array-selector state remain unchanged; no paired
PSO/control/profile/toggle code is transplanted.

Aurora's four canonical WGSL modules and generated MSL match the preserved0054342
optimized bytes (embedded namespace is canonicalalAuroraShaders). Original vendor
common, fsr.rs, graph/ABI, Cargo/Naga pins remain unchanged. Single-input translator,
scoped PR6141 receipt, generatedmanifest and truthful algorithmIdentity are retained;
no secondbundle/selector/fallback exists. Offline locked generation, six translator
tests, manifest and deterministic second generation pass. Rust/Cargo1.100.1, locked
Naga6c13013b; logs private. Builtin offline Metal compilation passes. Full canonical
app/test build, affected GPU correctness and package/owned-boundary checks follow;
no new performance or spill claim. No interpolation checkpoint source is included.


### Production qualification — 15 December 2026

Core source `39dcd1c729c716f16404ea2141f998d6c7306dc5`, fresh main4198 ancestry.
Independent review finds all717 remaining builtin function bodies preserve the
enabled implementation's operation order and all316 entry signatures/bindings
remain intact. Four Aurora modules regenerate deterministically; six translator
tests, manifest and offline builtin Metal compilation pass. No spill/FPS claim.

Canonical `tools/metal/build.sh build --target alchemy-bin almetal_tests
llcommon_tests` and separate supported `alrender_tests` build pass on M1 Max.
Retain initial unsupported `alrenderresourceplan_tests` target failure, corrected
without source repair. Python suite:287 tests pass, one existing skip; initial
harness line-limit failure was repaired and the complete suite rerun. Harness51
files, strict owned-GL audit and `git diff --check` pass.

32 focused CTests run with `MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1`:30 groups
pass, including Aurora, temporal water/glass/motion, probe/BASE/main lighting,
material, HDR finite, shadow/cutout, reload, post/display/selection, resource plan
and native frame budget. Two broader groups fail only four stale HDR-rejection
cases/eight assertions (retained baseline mismatch). Cache tests without instrumentation: pipeline,
encoder and world-library pass; function-constants fails six assertions (retained baseline mismatch).
The preserved earlier binary SHA256
`3282b5eff8cbf459efa1a4f7f06b6068621911dbfd9d9b586d3e2fa8cb1e4b2a`
reproduces all four HDR cases/eight failures and the six function-constant
failures. Those owners/tests are unchanged from4198; these are retained baseline
debt, not a clean whole-suite claim. No assertions were relaxed.

Review app26.4.0.70010 embeds39dcd1c729;346 ARM64 slices, explicit deep/strict
ad-hoc signature verification pass (no Developer ID/notarization claim).
Executable SHA256 `76cb61e081c9ae746102bdb0f14a5ce64b7638cfa5029805d9c71f56e5dca209`;
builtin metallib `883e2b1559dd2d62e05e7b1f815579275a22fc6c58092a289359e3c185ae43ce`.
Supported pinned OpenHTJ2K bootstrap/provenance passes; no new viewer login or
runtime decoder observation is claimed. Private logs/receipts are retained under
production-promotions-20261215, not uploaded. Owner explicitly authorizes this
production promotion/main merge; prior live evidence and its limits stay above.
Interpolation checkpoint is now24a81ad4a6 (local only); next scoped task is pool
promotion, then retirement of all three experiments and final GitHub release.
