# Maintaining Rezium Viewer on Apple silicon

Rezium Viewer is the product maintained in `levdarkheart-lgtm/ReziumViewer`.
Use Alchemy for the upstream project and keep historical build identities intact.

Work on the user's current task or selected issue. The native viewer is the
product baseline; a new session is not an instruction to restart or finish the
entire port. Complete authorized work, including appropriate verification and
a reviewable handoff, without making the owner coordinate internal subtasks.

## Product constraints

- ARM64-only, macOS-only; application-owned rendering uses native Metal. No
  OpenGL/Vulkan/MoltenVK/Rosetta renderer, graphics translation or fallback backend.
  An upstream viewer may be an external comparison executable.
- Preserve the supported Alchemy features, UI, media and voice inherited by
  Rezium Viewer. Audit foreign subprocesses separately. Do not infer their
  API behavior from the owned renderer.
- Pinned PNJ2K is the **sole production texture pixel decoder**. OpenJPEG header
  parsing and encoding remain separate; OpenHTJ2K is a test/benchmark reference
  only. Do not configure a runtime decoder selector or a decode fallback. Verify
  actual decoder identity before runtime evidence collection.
- Prefer explicit implementations in existing owners. Preserve generation leases,
  cancellation, completion retirement and frame/history transaction contracts.
  Avoid unrelated subsystem rewrites and speculative graphics frameworks.
- M1 Max is the first execution target. Use capability checks for other Apple
  Silicon GPUs. Claim performance only from measured comparable workloads; Neural
  Engine work requires a supported Core ML workload and demonstrated net benefit.

## Find the source and current work

- [Build](doc/BUILD.md), [tests](doc/TESTING.md), [architecture](doc/ARCHITECTURE.md),
  [contributing](CONTRIBUTING.md), [releases](docs/RELEASING.md),
  [diagnostics](docs/DIAGNOSTICS.md), [quality](docs/QUALITY.md).
- [Issue index](docs/ISSUES.md) is the compact work entry point. The
  [PPD register](docs/metal/POST_PORT_DEFECTS.md) preserves stable IDs, original
  evidence, failed attempts and owner decisions; read the relevant records before
  repair. Register a new defect before fixing it. Tests/builds alone cannot close it.
- [CURRENT](docs/metal/state/CURRENT.md) records observed state;
  [maintenance work](docs/maintenance/WORK.md) links task-scoped actions.
  Dated investigations are evidence, not automatic task assignments.
- [Archive](docs/maintenance/ARCHIVE.md) indexes preserved porting knowledge;
  [product constraints](docs/metal/PRODUCT.md) and [release gates](docs/metal/VALIDATION.md)
  retain enduring requirements. Source is authoritative over dated implementation claims.

## Choose validation for the change

Every viewer run requires continuous review of its actual session log, including
startup, new warnings/failures and Quit/crash. For an already-running viewer,
verify identity and scan existing contents before following new entries. Follow
[the mandatory log-watch contract](docs/DIAGNOSTICS.md); retain private evidence
and report coverage gaps. Expected warnings need caller/context proof.

Check `git status --short --branch`, current SHA, relevant worktree ownership and
host capability before editing. Preserve other tasks' work and personal settings.
Before baseline/branch transitions, reconcile owner-accepted builds and repair
lineage with the selected source. A remote head alone does not prove all accepted
local behavior is included; preserve it and keep push authorization separate.

- Documentation/harness: `python3 tools/metal/validate_harness.py`.
- Python/shell tools: `python3 -m unittest discover -s tools/metal/tests -v`, plus
  representative supported inputs and failure/cleanup paths.
- Native application/build changes on Apple Silicon: `tools/metal/doctor.sh`,
  canonical `tools/metal/build.sh` configuration/build, relevant CPU tests, and
  `tools/metal/verify_app.sh <app>`. Use the build guide for dependency bootstrap.
- Renderer/shaders: add focused Metal compiler/API/GPU and rendered checks as
  appropriate, matching settings and actual reconstruction path. Use owner-assisted
  scenes when needed. A routine bugfix does not require a broad performance study.
- Run `python3 tools/metal/audit_gl.py --mode strict` for owned graphics boundaries
  and release qualification; source audit does not prove runtime or foreign API use.

Use the real commands and tools documented for this checkout. Record skipped,
unavailable, inferred and failed checks distinctly; never invent build, capture,
signing, screenshot, acceptance or performance evidence.

## Skills and coordination

Use `.agents/skills/` when the task needs its workflow:

- Default for actionable Rezium Viewer bugs and enhancements: read
  [`alchemy-issue-workflow`](.agents/skills/alchemy-issue-workflow/SKILL.md) before
  investigation/implementation. Reuse existing issue work; read-only reviews,
  explanations and status questions do not start this workflow.
- `viewer-session`: exact app/profile launch, readiness, dimensions and cleanup.
- `viewer-diagnostics`: logs/crashes and sanitized triage.
- `metal-capture`: bounded recording, coverage and offline analysis.
- `visual-regression`: matched displayed output, motion and settling review.
- `viewer-build`: source/executable/shader identity and review packaging.
- `upstream-intake`: source lineage, applicability and native adaptations.
- `agent-continuity`: substantial handoff or parallel integration.
- `metal-port`: edits to native renderer/window/resource/shader owners.
- `original-viewer-reference`: inherited semantics, upstream parity or specific
  upstream adaptations; ordinary native fixes use accepted native contracts.
- `gpu-validation`: physical GPU correctness or a requested measured comparison.

Use separate worktrees for independent edits. Assign exclusive paths; serialize
changes to `pipeline.cpp`, `llviewershadermgr.cpp`, shaders, render-state classes,
CMake presets, canonical state and shared ledgers. The integrator reviews diffs
and runs combined checks before integration. One build process owns a build tree.

## Review and completion

Coherent non-destructive local commits are permitted. **Keep proposed fixes local
until the owner tests them, agrees they work and explicitly approves pushing.**
Approval covers only the named scope. Do not force-push others' branches, merge
to default, change repository permissions, publish releases, deploy or upload
private evidence without explicit authorization. Preparation and validation do
not imply publication approval.

**Owner standing authorization — 2026-11-30:** For actionable Rezium Viewer issue work,
once the owner confirms the repair works and required local checks pass, update
the issue, push the scoped issue branch and open/update its PR without another
permission question. This supplies the otherwise-required additional push approval
only for that accepted scope; automated checks alone do not activate it. Follow
the issue-first skill above, including an isolated branch/worktree from current
`origin/main` for new work and preservation of accepted/in-flight repair lineage.
Merge into the default branch still needs separate explicit authorization for
that PR/scope; honor approval already given and verify the expected PR head and
required checks immediately before merging. Releases, deployment, permissions and
private-evidence publication remain separately authorized operations.

Finish with what changed, source identity, actual commands/results and material
limits. Update the relevant issue/PPD history and, at substantial handoff, CURRENT
and its task ledger with concrete remaining actions. Preserve failed and reverted
evidence. If blocked externally, record the exact missing decision/access and
continue independent authorized work. Do not claim whole-product completion until
the retained release gates have evidence.
