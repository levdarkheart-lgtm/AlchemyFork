---
name: alchemy-issue-workflow
description: "Handle actionable bugs and enhancements in levdarkheart-lgtm/ReziumViewer through issue-first intake, isolated implementation, owner verification and a scoped pull request. Use for Rezium Viewer repair or enhancement requests, not read-only reviews, explanations or status questions."
---

# Rezium Viewer issue workflow

Apply only to Rezium Viewer in `levdarkheart-lgtm/ReziumViewer`. Resolve the active
checkout with Git and read its `AGENTS.md`. Resolve all paths below from that
repository root, including
when this skill is installed under the host skills directory. The repository copy
at `.agents/skills/alchemy-issue-workflow/` is canonical. Explicit task restrictions
and existing owner authorization take precedence over this default workflow.
Route every GitHub operation to the repository/account matching the verified
remote. With multiple accounts, verify the actor and access for that operation;
do not change global authentication to switch accounts.

## Issue-first intake

1. Check repository/remotes, branch/SHA, worktree ownership and dirty files. Read
   the selected issue, relevant PPD records, `docs/metal/state/CURRENT.md` and
   `docs/maintenance/WORK.md`. Preserve other worktrees, private evidence and
   personal settings. Read-only reviews, explanations (including warning triage)
   and status requests do not create issues/worktrees unless the owner asks for
   a fix, actionable investigation or enhancement.
2. Reuse the matching issue and any in-progress branch/worktree or PR. Minimal
   reading, duplicate search and necessary clarification are allowed before filing;
   do not open a vague issue when the problem is unidentified. Once actionable
   work is identified, file before substantive investigation/implementation. Record
   reported behavior, source findings, bounded scope and validation; mark hypotheses.
3. For a new issue branch, fetch current `origin/main`, record its exact SHA and
   create an isolated `codex/issue-N-short-scope` branch/worktree from that ref.
   Follow an explicitly assigned existing branch instead of repeating setup.
   Reconcile accepted and in-flight repair lineage before baseline transitions:
   preserve dependent work and record any necessary integration, rather than
   silently delivering an older candidate or resetting another task's checkout.
4. Register a discovered defect in `docs/metal/POST_PORT_DEFECTS.md` before repair,
   reusing its stable ID when applicable. An enhancement need not invent a defect.
   Maintain a task-scoped ledger with source identity, owned paths and concrete
   acceptance criteria; distinguish observed facts from hypotheses.

## Repair and qualify

5. Implement the bounded change in existing owners. Assign parallel edits
   exclusive paths/worktrees and serialize shared files and builds. Keep the
   native Metal/macOS ARM64, sole production PNJ2K decoder and feature-retention
   constraints from `AGENTS.md`. Use the relevant build/session/renderer skills when needed;
   ordinary issue work does not imply a broad port or performance investigation.
   For an unexplained owner rendering report, use repository-root
   `.agents/skills/visual-regression/SKILL.md` for the attribution gate and
   `.agents/skills/metal-capture/SKILL.md` for the actual-frame procedure.
   Before behavioral repair, require actual failing draw/attachment evidence
   consistent with the reported failure and available known-good controls;
   reuse applicable actual evidence already established.
6. Run checks appropriate to the change and preserve meaningful failing controls
   where useful. Record exact commands, exit status, source/artifact identity,
   failed attempts and unexecuted checks. Run `python3 tools/metal/validate_harness.py`
   after documentation/skill changes; follow `AGENTS.md` for native/tool changes.
   Commit coherent local work and prepare the source-pinned review result.
7. Obtain the owner's confirmation that the affected problem is resolved, using
   the review/runtime evidence appropriate to the change. Honor confirmation
   already supplied; do not request it again. Automated checks alone do not prove
   a visual repair or close an unresolved PPD. Preserve acceptance by exact scope
   and candidate identity; changed behavior needs its own affected validation.

## Cleanup before publication

Before pushing an accepted fix or opening its final PR, review the complete
proposed merge diff against the target branch. Remove temporary instrumentation,
debug and capture helpers, temporary or abandoned experimental paths, and their
exclusive tests, build wiring and settings. Trace consumers before deleting;
retain the production repair, safeguards, supported functionality and meaningful
regression tests. Disabling debug code, adding a flag or leaving dormant helpers
does not satisfy cleanup. Preserve explicitly requested production diagnostics
and pre-existing safeguards; names or opt-in gates alone do not make supported
code temporary. Record why any new diagnostic code belongs in production.

Keep raw evidence private; preserve source-pinned summaries and experiment
history in existing task records and Git history outside shipping code. Retain
unresolved PPDs and issues with concrete next actions; reopen any that remain
unresolved instead of deleting their records or treating removal of diagnostics
as resolution.

Validate the actual cleaned candidate with affected checks and source-pinned
acceptance evidence. If cleanup changes behavior outside the accepted scope, requalify that scope
and obtain owner confirmation of the changed behavior before publication. Honor
existing push/merge authorization without asking for the same permission again. If a branch or PR
already exists, push the cleaned update and refresh its description and evidence
before completing publication or merging.

## Standing publication authority — 2026-11-30

8. Once the owner confirms the repair works, cleanup is complete and required
   local checks pass, the owner's standing authorization covers updating the
   issue, pushing the scoped issue branch and opening/updating its PR **without
   another permission ask**.
   This is the narrow override to the older additional push-approval rule; it
   does not authorize unrelated changes. Describe the concrete resulting behavior,
   source, validation and remaining limits, and link the issue/PPD evidence.
9. Monitor pending CI read-only while continuing independent authorized work.
   Retain failures, repair in-scope problems and rerun affected checks. Pending CI
   is not a pass. If behavior or scope changes beyond owner acceptance, qualify
   that changed behavior before publishing it under the standing authority.
10. Merge requires **separate explicit owner authorization** for that PR/scope;
    honor authorization already given without asking again. Immediately before
    an authorized merge, verify the expected PR head, current base/prospective
    merge and the commit/integration tested by required CI; use the expected-head
    guard. Review the final prospective merge diff for leftover temporary or
    abandoned code; a clean working tree alone does not satisfy cleanup.
    Qualify relevant base/head deltas and conflicts; do not automatically
    rebase or repeat every test solely because main moved. Stop on an unreviewed
    head, unresolved conflict or unmet required checks; do not bypass protection.

## Handoff

Update issue/PPD history, the task ledger and current-state pointers as appropriate.
Report the commit/PR, executed checks, owner acceptance and exact next boundary.
Preserve failures and outstanding items; do not call the whole product complete.
Release/tag publication, deployment, permissions changes and private capture or
credential uploads still require their own explicit authorization. Keep cleanup
within workflow-owned resources; never discard someone else's work to finish.
