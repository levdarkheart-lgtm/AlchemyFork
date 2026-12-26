---
name: agent-continuity
description: Resume, coordinate and hand off a specific Rezium Viewer maintenance task across sessions or independent worktrees. Use for continuity, integration and coherent commits; do not start unrelated port or performance work.
---

# Maintenance continuity

Read root `AGENTS.md`, [operating model](../../../docs/metal/OPERATING_MODEL.md),
[current issues](../../../docs/ISSUES.md) and current state/selected task evidence.
Confirm branch/SHA, host, worktree ownership and uncommitted files before edits.
Inputs are the current user task or selected issue, existing acceptance constraints
and evidence. Prerequisites are Git and the applicable tools from the build guide.

- Before changing a baseline, reconcile accepted build/repair lineage with the
  actual pushed source. Preserve every accepted behavior; do not equate an older
  remote head with the full tested product. Record whole-tree equivalence when available.
- Keep work within that task. Select the next unblocked implementation or proof
  it needs; do not resume the full historical port plan by default.
- Assign independent changes exclusive paths/worktrees and concrete checks.
  The integrator owns shared renderer files and canonical state/ledger updates.
  Review diffs and executed proof before integrating another worktree.
- Track actual commands, exit codes, platform, source/artifact identity and evidence.
  Builds cannot establish rendering, performance or owner visual acceptance.
- Register discovered defects/reports before repair under retained PPD IDs. Keep
  original failed tests/reverts and owner decisions. Read relevant register records,
  rather than treating every old investigation as current priority.
- At a substantial handoff update the current state and task ledger with scope,
  exact source, owned paths, completed evidence, failures and executable next step.
  Use `not_run`/`blocked` explicitly. Keep private captures and credentials private.
- Commit coherent non-destructive local work. Owner testing/agreement and explicit
  push approval remain required; default-branch promotion and publication are
  separate operations. Existing scope-specific approvals do not cover new work.

Success: a new session can continue the selected task from repository evidence
without previous chat context. Failure: record the specific external blocker and
continue independent in-scope work. Cleanup means a clean or explained worktree,
reviewable commits, retained evidence and no orphan workflow-owned processes;
do not erase someone else's branch, profile or investigation.
