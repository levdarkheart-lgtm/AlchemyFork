# Rezium Viewer maintenance and continuity

[AGENTS.md](../../AGENTS.md) is the canonical repository policy. Work follows the
user's current task or selected issue. Starting a session does not assign the
entire product roadmap or reactivate a historical experiment.

## Start and scope

Check branch/SHA, `git status --short --branch`, worktree ownership and host
capability. Read [CURRENT](state/CURRENT.md), the [issue index](../ISSUES.md) and
the relevant PPD records; read detailed history only when it bears on the task.
Use [maintenance work](../maintenance/WORK.md) for the active assignment and its
concrete next actions. Preserve other worktrees, uncommitted files and personal
configuration. Source is authoritative over old documentation claims.

Implement and verify authorized work to a reviewable result. Continue independent
work when an external decision blocks one part; record the exact blocker and
unblocking condition. Do not use uncertainty as evidence or ask the owner to
coordinate engineering subtasks. No automatic broad performance investigation
follows a routine fix.

## Shared ownership

Use independent worktrees for disjoint edit sets. Assign one integrator and
exclusive paths; serialize shared `pipeline.cpp`, `llviewershadermgr.cpp`, shaders,
render-state classes, presets, state and ledgers. One process owns a build tree,
including configure and metadata operations. Review diffs and combined checks
before integration. Never remove another task's worktree or helper while tidying.

## Evidence and defects

Record discovered defects before repair in [POST_PORT_DEFECTS.md](POST_PORT_DEFECTS.md).
Retain stable IDs, original evidence, failed attempts, reversions and owner history.
Use the [issue index](../ISSUES.md) for compact navigation; it does not replace the
register. Builds/tests alone cannot close a defect or confer acceptance/push approval.

Select validation from [testing](../../doc/TESTING.md), then record commands, exit
status, source/executable/shader identities as applicable, host and evidence paths.
Distinguish observed, source-derived, inferred, failed and not-run findings.
Do not confuse CPU work/waits, GPU command envelopes, measured GPU activity,
replay or live completion cadence. Compare matched actual settings/dimensions and
report collection gaps. Keep raw recordings, credentials and account data private;
version concise sanitized receipts and provenance.

## Handoff and publication

At substantial handoff, update CURRENT and the selected task ledger with verified
facts, open PPDs, decisions, failed checks and specific remaining actions. Archive
superseded recovery text through its index. Commit coherent local work when useful.
Keep proposed fixes local until owner testing, agreement and explicit push approval.
Default-branch promotion, tags pushed remotely and release publication are separate
explicit operations. See [releasing](../RELEASING.md).

The [old operating model](../maintenance/archive/port-operating-model.md) remains
historical evidence. Its whole-port assignment and dated measurement checkpoint
are superseded by this task-scoped policy; enduring product/release constraints
remain in [PRODUCT](PRODUCT.md) and [VALIDATION](VALIDATION.md).
