# Issue 46, Task 2 — Render-pass and attachment structure

Status: **in progress; current priority**. Parent: [issue 46](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/46).
Owner redirects work to the HUD warning and Apple's documented drill-down after
the Task1 fresh-observer candidate fails to demonstrate a live benefit.

[Current findings](../../research/issue-46-render-pass-attachments-20261202.md)
retain Apple guidance, requested10sCPU/GPU recording (5.510s common coverage), complete display-frame capture,
Xcode replay/profile and specific pass/dependency investigation. The viewer is
closed after capture; continue offline analysis, stay Club/no TP for any later session.

## Scope and checkpoints

Use the [cross-scene baseline](../../research/issue-46-cross-scene-gpu-efficiency-20261201.md)
and [retained source map](../../research/issue-46-home-gpu-efficiency-20261201.md).
Map actual attachment lifetime, load/store, intervening reads and encoder boundaries,
with costly Home lighting and Club geometry/shadows as context. Include ordinary
probes, forward/alpha, water and downstream post-processing consumers.

- [ ] Correlate actual complete-display attachments with retained encoder evidence.
- [ ] Identify required boundaries and credible fusion/attachment-mapping candidates.
- [ ] Evaluate one bounded candidate at unchanged rendering quality.
- [ ] Validate output, depth/stencil, blending, later reads and all-scene pacing.

The HUD similar-attachment warning does not prove a safe merge. Conditional probe
fusion/memoryless storage and ordinary shared forward-alpha encoding already exist.
Historical single-encoder/tile diagnostics require live selection and dependency
evidence; do not enable them automatically or repeat rejected experiments.
GPU shader execution costs remain distinct from runtime shader compilation.
Task 1's local fresh-observer candidate changes CPU dependency registration only;
it neither merges passes nor adopts color attachment mapping. Do not claim that
candidate resolves this warning. The owner explicitly asks about this distinction.

## Publication and acceptance

Record findings, failed candidates, next action and acceptance here and in issue 46;
push sanitized findings as work proceeds. No renderer change is selected yet.
Any candidate must retain all supported features and pass Home/Club/underwater,
including loading, motion and stop settling. No gain or safe fusion is established.

## Current drill-down — 2026-12-02

- Actual captured lighting chain shares HDR @tex2239 across base/sky/point/projector,
  with one Clear/Store then three Load/Store encoders. Check its recorded boundary
  costs and current retained PPD308 compound implementation before choosing a change.
- Shadow unused-texture lead has a matching later @tex2234 binding and enabled
  directional flags. SMAA edge/weight share @tex11742 stencil; its Store/Load and
  Equal/ref1 test are confirmed. Neither hint alone justifies removing stores.
- Profile stalls85% for7hours in shader-sample streaming; PPD740 retains failure
  and targeted service cleanup. CLI static analysis is Ready; no new viewer run,
  teleport, completed GPU-profile claim or production source change.

- Current source native qualification: canonical test-target build0/96.914s; API1/
  GPU1 lighting6126/8 and SMAA2552/4 pass. Existing64-pair native frontier retains
  all8cells: CPU/GPU medians improve, settled wall worsens3/8. Next one same-app
  Club selector comparison answers the live benefit gap; no general rerun or TP.
