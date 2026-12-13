# Issue110 — Class2 GPU-built bounded-point lighting

[Issue110](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/110) is the
owner-authorized next experiment. Class2 is declared before renderer edits:
point equations/coverage/order remain; bounded-light intermediate RGBA16F blend
boundaries may become one FP32 sum/store. No quality reduction is intended.

## Source and authorization

Isolated `codex/issue-110-gpu-point-tiles` starts at fetched origin/main
**9c3e2cf0a3dc911f0bacba4d08e376eb5941d67e**, containing accepted104/106/107.
Their completed worktrees were removed; qualified69899 and private evidence are
preserved in the main checkout's ignored artifacts. Main stays untouched.
Owner: “well then lets do it”, following the [declared acceptance rules](issue-107-ordinary-probe-traversal.md#owners-next-experiment-acceptance-rules).
Scoped branch push for Claude review is authorized before the owner build;
main merge/default activation/release/private-evidence upload is not authorized.

## Distinct hypothesis and stop gates

Closed/rejectedIssue58 and PPD793 remain unchanged: its CPU bins plus ordered
RTZ16 blend emulation lost complete owner/CPU/GPU costs. This experiment uses
GPU-built fixed tile bitsets and deliberately classifies regrouped accumulation
asClass2. Historical main69883 points represent2.70ms of shader allocation,
not current isolated time or promisedFPS. First test actual numerical feasibility
and complete producer/consumer costs. A failed gate produces a retained no-go,
not a relaxed threshold or a dormant shipping path.

Initial candidate:16x16screen tiles, fixed at most32bounded point lights, exact
half-open pixel rectangles and stable index order. More lights/invalid inputs/
unqualified modes use the complete original route, with no light-budget loss.
Keep each original per-light clamp and classic scaling/clamp, original additive
pass ceiling, camera-inside groups, projectors/cookies/shadows/base/sky/probes and
downstream attachment consumers. Build lists before the existing combined main
encoder, using bounded completion-leased reused storage; no new per-frame
allocations or fresh CPU bin/upload owner. Final capacity/admission is qualified,
not chosen from an unmeasured sweep.

## Acceptance and mode contract

DefaultOFF runtime switch plus current route/reference. Initial applicability
may be ordinary main, Standard reconstruction, HDR lighting and SDR output only;
all other modes must explicitly fall back until qualified. Certificate covers
actual frame/view/input generations, depth/format/dimensions, shader epoch and
published output transaction; not just a saved setting. Failure before prefix
can select original; failure after an encoded prefix cancels the transaction.
Never add partial candidate lighting then retry the ordinary accumulation.

Raw finite HDR RGB per channel: `abs(candidate-reference) <= .01*abs(reference)+.0001`.
The proposed1e-4 absolute near-black allowance uses the actual linear HDR target
units. Report changed-pixel counts/maxima/zero violations; invalid/nonfinite
samples fail before error arithmetic. Alpha/coverage/depth/stencil and untouched
pixels stay exact. Independent same-exposure full-post SDR RGB difference must
be<=1/255perchannel. EDR needs a separately defined transform/headroom metric or
fallback. The synthetic44-blend result is not actual renderer proof.

Same-frame compare mode needs frozen identical scene/exposure/history/dither
inputs, independent accepted post chains and a heatmap/max/count report. It must
publish selected temporal/probe state once. Existing different-frame RGB8
SceneMonitor is not the oracle. Prewarm/reuse bounded diagnostic resources;
comparison frames are excluded from timing. No camera/user settings mutation.

Run canonical build, focused CPU/Metal/API/GPU and mode/failure/retirement checks,
app/source/OpenHTJ2K/import/signature and strict source/docs gates. Complete cost
includes preparation/uploads/allocations/consumer/retirement and a non-time work
count. Live OFF/ON/OFF requires four complete Frame Profiles each with all-stage
medians/ranges plus separate delivery windows. Owner checks five reference views
both ways before default activation; old path remains one more cycle. No owner
viewer build/launch until the scoped review branch is pushed for Claude review.

## Ownership and first work

Root owns every tracked renderer/header/shader/pipeline/settings/menu/test and
canonical-state edit, plus the single canonical build tree. Read-only peers audit
resource admission and same-frame comparison; a private numerical peer owns the
early physical-GPU screen until released. Bootstrap/configure CPU work may run
concurrently; no competing GPU tests or viewer launch. Private evidence lives
under ignored `artifacts/metal/issue-110-gpu-point-tiles-20261213/` in main.

First actions: canonical host/dependency/configure receipts; actual accepted
packaged point-shader versus a private regrouped sum across finite/material/
depth/scissor/count controls; inspect same-input comparison and resource reuse.
No renderer implementation, numerical pass, timing, app or owner acceptance is
claimed at this initial record. Enhancement scope does not invent a defect.


## Numerical feasibility and retained failed controls

Canonical doctor/bootstrap/configure and the initial `almetal_tests` target build
pass on M1Max, using the existing provenance-checked public dependency cache.
This does not resolve PPD836's unavailable uncached PFFFT archive. No viewer run
or runtime decoder execution is claimed for these headless checks.

Private screening uses the actual accepted c355point fragment. Reference makes
one RGBA16F additive draw per bounded light. The screen obtains the same shader's
per-light full-float outputs through an RGBA32F PSO, gathers in stable FP32 order,
then adds that one sum to the same RGBA16F seed through one hardware additive
blend. These are different attachment PSOs, not literally the samePSO. Exact0/1
controls and sequentialRTZmodel checks support blend-boundary attribution; this
is not an integrated tile consumer, whole post chain or owner frame.

Run01 stops at a private fixture PSO/attachment mismatch under API Validation;
source/binary/log are retained before correction. Runs02/03 use camera-inside
spheres and are excluded from bounded-domain rejection. Run04 corrects actual
native-helper scissors/outside-eye geometry but colour2.4 needs global scale>1;
it is retained as renderer-valid, not a default-scale producer case. These
premise corrections are explicit; no earlier executable supplies new-source proof.

Final run05 uses actual-helper rectangle[1,0,30,16], centre(0,0,−3), deferred
radius1.4, linear colour153/255=.6, intensity/global scale/settled fade1 and HDR
seed32. It satisfies actual gather's outside/near-plane predicate and has positive
in-sphere receivers. Forty cells cover forward/reverseZ ×legacy/PBR ×classic
on/off ×counts0/1/8/16/32. All8sixteen-light cases fail:32pixel-instances /
96RGBcomponents exceed the budget; maximum absolute error.46875, maximum
error/budget1.464386. All8thirty-two-light cases fail:64pixel-instances /
192components, maximum.9375 and2.928772×budget. Coordinate unions are4/8pixels
respectively, not32/64unique positions. Counts0/1 are byte-exact;8passes these
fixtures only, not a certified beneficial scope. All40finite/alpha/D32/S8checks
pass; the per-light CPU RTZ model matches40/40actual references.

Concrete16-light legacy witness: reference32, candidate32.4375, error.4375 versus
allowed.3201. Saved positive per-light FP32 contribution.028508072719 sums to
.456129104 before the final hardware blend. Reference remains32 because each
individual half-float blend swallows that increment. Independent source/raw
review and root byte-audit reproduce the failures. Run05 exits0 in.770s because
collection completed; that is neither acceptance nor a performance/FPS result.
Both Metal API and GPU Validation are enabled and the corrected run has no
validation failure. Library hash before/after is
`c3550027d1c273c209526477a4178f992eaa7afc9371f601c91e9dab51f794a8`;
private source SHA256 `e8439526a13719cafa070a8d38246bef5369a81f70554d82e280b89a82aa8cd1`.
Raw inputs/outputs, all failed attempts and command/hash receipts remain private.

## Owner's temporary performance-only exception

After this failure the owner explicitly requests a quick side experiment:
“lets say we accept the difference, for the sake of seeing what FPS and
performance would all this make”. This authorizes measuring the numerically
changed prototype despite the failed gate. It is not Class2quality compliance,
permanent quality acceptance, a default flip, main merge or release authorization.
The ordinary path stays default and the failed quality result remains above.
A complete same-frame full-post heatmap/five-view quality acceptance is not
claimed; those remain necessary before any production acceptance/default decision.

Root implements a bounded performance prototype: optional native compute/fragment
PSOs; fixed4mask slots with8completion tokens each; exact rectangle/count/extent/
library/epoch keys; same-command or successfully completed producer reuse only.
Busy/capacity/unsupported states retain ordinary lights. Masks are prepared on
the existing main command before its combined encoder. Current light bytes are
published once and reused;32bounded lights maximum, exact per-pixel scissors,
per-light clamps/classic scaling and existing inside groups/projectors remain.
Failed encoded prefixes cancel; errors/abandonment never certify cached contents.

Nonpersistent defaultOFF `RenderMetalExperimentalPointTiles` / Develop→Render
Tests→GPU Point Tiles (Performance Experiment) controls only ordinary native
Standard main HDR/SDR output, without SSRtile/probe/hero/snapshot selection.
Requested state and actual distinct pipeline identity are separate. Fixed native
mask buffers reuse after warmup; fresh compute encoders still allocate wrapper
objects, so the complete no-new-allocation gate is not claimed. Complete-cost
screen includes that overhead and separates settled cached masks from fresh
one-pixel rectangle updates. No FPS is inferred from draw count or shader samples.
Before an owner viewer build, push the scoped experimental branch for Claude
review, preserving the owner's rule. No renderer source is integrated to main.


## Prototype native checks before the cost screen

Prototype test-target compilation passes. The first native regression run fails
four draw-count checks because the test did not enable the existing optional
command counters (both observed zero), not because the selected shader failed.
Its full73s cold/API+GPU log and120516passing assertions are retained. The test
then enables counters explicitly, uses sampled actual device depth to author a
positive receiver atZ−4 in both depth conventions, fixes the light-dark control's
projector/additive budget, and corrects frame/view diagnostic tags. No renderer
quality threshold is relaxed. The corrected main suite passes120520assertions/
9cases. Completed slot tokens are also retired when OFF/unsupported, avoiding
retained old command graphs; source review finds no remaining cache/shader blocker.

Final affected run passes3CTests/**14cases/121228assertions** under Metal API+GPU
Validation,8.67seconds: main_lighting_renderpass, zero_lighting and shader_reload.
The new test witnesses the actual tile fragment,16→1bounded-point draws, real
positive contribution, finite RGB/exact alpha/depth/stencil, warm exact-mask
reuse/no extra mask allocation, restoredOFF output,33-light/inside-only fallback
and abandoned-producer recomputation before a successful retry. RGB candidate
quality equivalence is deliberately not asserted under the temporary waiver.
Native/static build and source receipts remain distinct from owner/FPS evidence.

Actual static library SHA256 at the complete-cost boundary is
`def8f6740aa6edad1070b4012be5562c801bd3d87be8f95e8c9f653a70b4a674`;
canonical built-in library is
`7d832c1cc64bfe7f6de495bee26cb6303c24f7b5debd75ca5619c731d0a16da7`.
The private cost app links these exact artifacts and uses the public combined
main-chain API. CPU build/GPU tests stop while measuring. No timer is inferred
from overlapping stage sums, no viewer app has been built or launched, and no
actual FPS saving is yet established.
