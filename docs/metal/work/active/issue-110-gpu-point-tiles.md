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
