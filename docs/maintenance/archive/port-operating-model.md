> Historical record, superseded 2026-11-29. Original: `docs/metal/OPERATING_MODEL.md` at
> [`7f5668579b31`](https://github.com/levdarkheart-lgtm/ReziumViewer/blob/7f5668579b31c97e573bf9f12f522954b1da53f5/docs/metal/OPERATING_MODEL.md).
> Use [current guidance](../../metal/OPERATING_MODEL.md) for new work. Commands below describe the recorded platform and are not the maintained build procedure.

# Codex operating model: one outcome, self-directed execution

The owner gives **one product objective**. Codex manages all internal engineering tasks and context. We do not require the owner to drive phases, approve each workstream, or repeatedly restate the mission. Work is never called complete just because a plan, demo or isolated experiment works.

## Every new session
1. Read `AGENTS.md`, `PRODUCT.md`, this document, [POST_PORT_DEFECTS.md](../../metal/POST_PORT_DEFECTS.md), `state/CURRENT.md` and `work/active/metal-port.md`. Use relevant `.agents/skills/` guidance only when triggered.
2. Run `git status --short --branch`, inspect `git log -3`, determine local machine capabilities; ensure not to discard uncommitted user/other-agent changes.
3. Confirm environment and build facts; use actual source to update inaccurate assumptions. Select the highest-impact unblocked engineering action and **start modifying code**.
4. Verify at the narrowest practical scope, then integrate. Do not defer validation indefinitely; no fake passing test reports. If GPU execution is unavailable, explicitly record that limit and use Mac when available.

## Work ledger
`work/active/metal-port.md` is the single current execution plan. Add work items as needed; each has an ID, dependencies, acceptance/evidence and current state (`todo`, `doing`, `blocked`, `deferred`, `complete`). User does not need to approve every row. Long investigations may get a separate file using `work/TEMPLATE.md`; index it from the active ledger. Move chronological checkpoint detail into an indexed file under `work/archive/` and fully verified standalone records into `work/completed/` (create when needed), retaining links.

`state/CURRENT.md` is a brief recovery snapshot: commit/branch, observed local build, Metal implementation status, test/profiling evidence, complete-product advancement assessment, deferred critical work and high-impact next action. Move superseded observations into the indexed `state/archive/`; do not grow the recovery file into a chronological transcript. `state/BLOCKERS.md` contains reproducible blockers only with symptoms, commands, attempted remedies, owner/decision and unblocking condition.

## Mandatory defect retention

[POST_PORT_DEFECTS.md](../../metal/POST_PORT_DEFECTS.md) is the authoritative defect register.
Every discovered defect and owner-reported regression must be entered before a
repair attempt or handoff, including suspected cases with an unknown cause.
Use its stable `PPD-NNN` ID in work notes, tests and checkpoint summaries. Keep
source-confirmed defects distinct from incidents they have not been proved to
cause. Update evidence, next action and dated history after failed tests,
retests, reverts, deferrals and owner decisions. Never delete or renumber records;
retain verified and duplicate entries, and reopen an existing ID on recurrence.

Build/test success alone cannot close a record. Verification needs the register's
evidence and owner-confirmation requirements. Proposed fixes and their records
remain local until explicit owner push approval; verification is not publishing
permission. Run the harness after register changes. Ordinary validation permits
open defects, while `--release` rejects unresolved records. The harness checks
structure, evidence links and retained IDs against available Git history; humans
must still register discoveries and assess whether the evidence supports a claim.

## Engineering ownership and parallel agents
- One **integrator** owns app entrypoint, shared render execution, final build and merged work queue. Independent agents may own resource memory, shaders, UI text, media, performance or tests in separate worktrees **only if edit sets do not overlap**.
- No concurrent edits to `pipeline.cpp`, `llrender.cpp`, `llviewershadermgr.cpp`, `llwindowsdl.cpp`, shared shaders, CMake presets or work ledger without explicit serialized integration.
- Delegate an agent a concrete bounded outcome, paths, known contracts, expected tests and target branch. Review its diff and test proof before integration. Never outsource integration correctness to another agent's self-report.
- Prefer compact commits with runnable evidence and ability to bisect. Do not accumulate unrelated incomplete changes in one commit. No force push, default-branch merge, release, credential access or public deployment without explicit owner authorization.

## Autonomous delivery loop
Discover -> choose real work -> implement -> compile/test -> verify visually/with GPU traces as relevant -> self-review -> update ledger/state -> commit -> continue. Continue even after one subsystem is finished. If context or tools limit a session, record a specific executable next command and unfinished source locations so the next Codex session resumes. A new user prompt should not be required for each task while a Codex session can continue.


### Integrated viewer evaluation checkpoint (owner instruction,2026-11-16)

1. Deliver one source-pinned, separately staged candidate with explicit active,
disabled, unfinished and demonstrated boundaries. Preserve the prior candidate.
2. At the agreed checkpoint, launch only the exact authorized candidate. The
owner controls login, quiet scene, teleport to the busy scene, logout and close.
Capture startup through shutdown logs, including all warnings, plus CPU/GPU and
whole-viewer cadence, loading/resource/power context when exposed. Verify actual
retained sample coverage, runtime binary/settings and path activation.
3. Confirm quiet collection has started; after its agreed interval tell the owner
when to teleport. Mark owner arrival and collect the busy interval. Tell the owner
when collection is complete and they can log out/close; preserve shutdown evidence.
4. Suspend builds, native tests and unrelated engineering throughout measurement.
Then assess the engine as a coupled frame pipeline under normal CPU/GPU overlap,
including FPS/pacing, quality/functionality/loading, queues, and every warning
category. Keep inherited, unexplained and confirmed defects distinct.
5. Use that assessment to choose targeted repairs or architecture work, implement
and verify them, then deliver the next coherent candidate and repeat. Component
checks diagnose/correct mechanisms; they never establish whole-viewer gains.
Repeatedly unsuccessful variants trigger reassessment. Owner profiling is useful
when offered, not a prerequisite for every implementation step. Do not drift past
an agreed integrated evaluation checkpoint into another architecture experiment.

Continuous collection must use a low-overhead CPU/GPU configuration; reserve
detailed Metal system tracing for bounded diagnostic intervals. Before spending
owner test time, verify retention, successful finalization, trace growth and
collector cost against a representative native GPU workload. A short CPU-only
retention check does not qualify long detailed viewer tracing. Record unavailable
metrics and collection perturbation explicitly; a saved trace alone is not a
whole-viewer performance result. PPD305/309/310 retain failed collector history.

## Technical changes
- Keep source behavior where possible, rewrite OpenGL-bound implementation where required. No general renderer framework, Vulkan translation, GL emulation or permanent dual-backend toggle.
- Any graphics semantics change must be justified by source/validation evidence. Preserve build and feature correctness of the working fork while progressing, but no requirement to maintain a second renderer inside the fork.
- For rendering changes, inventory read/write dependencies and shader permutations before changing pass ordering. Capture validation traces and compare reference behavior.
- Prioritize engine correctness and concrete performance results; do not produce style refactors while regressions/blockers remain.

## Definition of a verified claim
A table row moves to `verified` only if an executable check ran on the claimed platform with command, exit code, Git SHA, system details, and evidence pointer. `not_run`, `inferred`, `blocked` and `waived_by_owner` are distinct states. No agent self-approval for feature loss or performance regression.

## Process improvement
If a recurring agent failure appears (missing context, flaky build, invisible GPU fault, stale docs), improve the nearest deterministic tool, test or focused instruction. Keep root `AGENTS.md` short, put detail in docs/skills, retire stale instructions. Minimize procedural overhead that isn't protecting correctness.

At every substantial engineering checkpoint, explicitly record: (1) which
complete-product or release requirement the work advanced and its causal
evidence, (2) deferred critical requirements, and (3) whether dependency/risk
evidence changes the next priority. A large diff, elapsed time, test count or
number of checkpoints is not by itself product advancement. Run
`python3 tools/metal/validate_harness.py` so live-document links, repository
command paths, concise-state limits, state/ledger consistency and declarative
release-invariant coverage cannot drift silently.
