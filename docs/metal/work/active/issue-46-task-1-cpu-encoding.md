# Issue 46, Task 1 — CPU preparation and Metal encoding

Status: **in progress**. Parent: [issue 46](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/46).
Owner starts this task on 2026-12-01 and requires findings to be pushed as work proceeds.
Autonomous saved-profile login and navigation are authorized. Fullscreen/Midday
are comparison requirements; camera position and avatar counts must not be recorded.
Do not gate on exact coordinates/pose. Preserve other/regional environments.
Source baseline: `2521868948c34ceeabc6aee32a29540ba9f5ecf0`; reviewed head `f9d2588e84fa`.
The `indra` tree is `d87cd79c3fd57c951e01a85609e3a82e40ba0e39`, unchanged from main.

## Scope and checkpoints

Investigate Home, Club and underwater together. Separate scene/shadow preparation,
dependency/publication, resource planning, actual API encoding and waits/unknowns.
The HUD warning establishes a lead across workloads, not one proved common cause.

- [x] Reuse the fresh recordings and classify main-thread observations without double counting.
- [x] Map current CPU/source owners and existing caches, guards and counters.
- [ ] Explain actual revision/topology churn and relate it to shadow rebuilds and frames.
- [x] Evaluate the bounded observer-list candidate; retain its rejection and adverse cases.
- [ ] Select a justified production candidate or identify its exact missing cause measurement.
- [ ] Qualify a candidate across all scenes, loading/motion/stop and visual correctness.

## Current findings and next action

[Task 1 findings](../../research/issue-46-cpu-preparation-encoding-20261201.md)
retain the exclusive sample partition, actual log counter deltas, CPU-side encoder
intervals, existing optimizations and remaining attribution limits.

Common CPU preparation/resource/encoding work exists in all three scenes. Club
dependency/topology activity is much greater. Actual subscriptions do not by
themselves distinguish necessary new draw identities from avoidable invalidation.
Preserve the existing revision guards, topology reuse and owner deduplication.

The bounded fused expired-observer experiment is complete and rejected: both
variants pass 147 assertions / 14 cases but have mixed/adverse component results.
Production remains unchanged; no further variant runs are planned. Next inspect
content versus topology invalidation through the existing producer guards. Other
source candidates require evidence for repeated linear-view resolution and resource
registration costs. Do not mix independent changes or start a broad Metal 4 migration.

If the existing evidence cannot resolve preparation versus native API costs, use
narrow per-encoder aggregate request/hit/emission counters and split encoder begin
around resource registration/native creation. Avoid clocks or logging on every bind.
No new viewer run is needed for the current offline analysis; later candidate
validation retains normal profile, fullscreen, Midday, HUD and unchanged quality.

## Publication and acceptance

Push sanitized findings and task updates on the existing issue branch. Keep raw
traces, account/location data and private experimental code local. Production fixes
remain subject to owner testing and acceptance. Task 1 is not complete and no live
performance gain is established. PPD-319 and PPD-738 remain unresolved; issue 43 stays parked.
