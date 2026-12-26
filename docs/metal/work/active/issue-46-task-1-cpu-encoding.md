# Issue 46, Task 1 — CPU preparation and Metal encoding

**Owner stop — 2026-12-02:** paused. Temporary diagnostic and CPUcandidate are reverted; source checkout is clean latest main. Do not resume until the owner returns and restarts. Raw evidence and prior history remain.


Status: **open; fresh-observer candidate rejected for promotion**. Parent: [issue 46](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/46).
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
- [x] Classify a short targeted Club interval: initial subscriptions versus revision/topology reuse.
- [ ] Explain actual revision/topology churn and relate it to shadow rebuilds and frames.
- [x] Evaluate the bounded observer-list candidate; retain its rejection and adverse cases.
- [x] Select a bounded candidate: omit impossible duplicate-owner lookup for a newly created relay.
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
No further fusion variants are planned. A layout-only refresh guard is unsafe:
material publication can replace image producers without changing draw layout.
Targeted sourcee6a1/build69799 counters instead identify initial relay installation
as the subscription source in both Club observations; revision updates reuse topology.
This does not establish unnecessary draw creation or its frame/shadow rebuild cause.

Local source `88446285da` on `codex/issue-46-task-1-fresh-subscriptions` adds a
fresh-owner registration path, retaining ordinary deduplication and eager pruning.
Release and assertions-enabled focused CPU checks each pass160assertions/16cases.
Root owns all four changed source/test files and the canonical build tree. Separate
CPU Candidate69800 passes canonical build,2/2publication/pipeline CTests,494/11direct
topology checks and346ARM64/source/OpenHT/signature verification. Both bounded
component orders favor fresh registration; this is not frame/FPS evidence.
Candidate69800/PID2982 runs in Club with verified OpenHT/fullscreen/Midday/HUD.
Current subscription rate3272.7/s versus recent3189.4/s demonstrates no call reduction;
the optimization is inside each registration. Total live CPU saving is unproved.
Bounded Club CPU/display-frame comparison completes B1/A/B2:124.99/118.54/131.17ms
whole-process CPU per application display frame,509/526/512frames over≈45s each.
44selected graphics controls agree between reconnect A/B2; fullscreen/Midday/HUD
and actual OpenHT are verified. No call-rate reduction or live CPU benefit is
demonstrated. Do not promote this candidate from its favorable synthetic result;
retain source884 privately as rejected investigation history. No more variant runs.
Owner redirects the active investigation to Task2's Apple HUD render-pass warning
and documented Xcode drill-down. Viewer9860 quits normally after the CPU/GPU and
frame captures are saved; kernel exit is verified. Stay Club/no TP remains current;
Home/underwater candidate checks are unperformed.
Remove temporary cause diagnostics before final production publication and requalify
the affected boundary. No live speedup, owner acceptance or production push yet.

Task 2 owns the HUD similar-attachment/render-pass warning; this CPU candidate
does not address it. Preserve Task 3's separate shader/cache scope. PPD-739 retains
native automatic-login/destination failures and the verified pre-login API workaround.

Source candidate branch: `codex/issue-46-task-1-fresh-subscriptions`, in the original
issue worktree with its qualified incremental build. Findings branch remains
`codex/issue-46-apple-gpu-efficiency`, separately checked out at
`Alchemy-issue-46-findings`. Keep the diagnostic code local until reviewed/tested;
push sanitized findings on the findings branch. Baseline 69791 app is APFS-cloned
under the original private run's `task-1-diagnostic/baseline/`, exact hash retained.

## Publication and acceptance

Push sanitized findings and task updates on the existing issue branch. Keep raw
traces, account/location data and private experimental code local. Production fixes
remain subject to owner testing and acceptance. Task 1 is not complete and no live
performance gain is established. PPD-319/738/739 remain unresolved; issue 43 stays parked.
