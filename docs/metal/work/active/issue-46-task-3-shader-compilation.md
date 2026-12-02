# Issue 46, Task 3 — Runtime shader compilation and cache behavior

Status: **queued**. Parent: [issue 46](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/46).
This task is independently updateable; Task 2 is the current investigation priority.

## Scope and checkpoints

Inspect actual effective pipeline-cache configuration, hit/miss/invalidation,
pipeline creation and blocking behavior during loading and movement. Reuse the
existing native cache. The old 11 compilations / 47.47 ms and five short fresh clips
with zero compiler rows do not establish session-wide cost or per-frame stutters.

- [ ] Explain startup cache clearing and verify effective cache configuration.
- [ ] Correlate compilation/pipeline creation with actual presentation stalls.
- [ ] Identify a bounded candidate if repeated/blocking work is demonstrated.
- [ ] Validate loading/motion/steady-state behavior across all three workloads.

`RenderShaderCacheEnabled` defaults true in source, but was not among the 43 live
assertions. Do not assert the active cache was disabled. Memory allocation snapshots
are context for transition/lifetime work, not proof of a leak or a cache-budget defect.
Keep GPU shader execution/specialization work separate from compilation scheduling.

Candidate69800 startup HUD observation recovers the owner's missing suggestion:
144shaders/2218.62ms, with advice to adopt `MTL4Compiler` for finer compilation
control. The HUD's aggregation extent is unqualified; do not treat this as total
session cost or blocking wall time. This is a new channel/app identity and startup,
so inspect cache scope/invalidation before attributing recurring scene stutters or
choosing a compiler API migration. No cache/compiler change is selected.

## Publication and acceptance

Record findings, failed candidates, next action and acceptance here and in issue 46;
push sanitized findings as work proceeds. No cache or pipeline change is active.
Do not rewrite caching or reduce quality without measured evidence. Any candidate
must pass Home/Club/underwater, including loading, motion and stop settling.
