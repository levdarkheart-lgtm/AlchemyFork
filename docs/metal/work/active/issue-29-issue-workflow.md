# Issue 29 — reusable Alchemy issue workflow

- State: initial local validation/root forward-test and clarified local validation complete; root review/install pending.
- Tracker: https://github.com/levdarkheart-lgtm/AlchemyFork/issues/29
- Base: root-assigned `origin/main` at `7fa2aaf558790bd7a742ee00a28356fa7f87ba05`; both HEAD and remote-tracking ref observed at that SHA before edits.
- Branch: `codex/issue-29-issue-workflow`.
- Worktree: `/Users/dekstroza/Programming/AI/Secondlife/Alchemy-issue-29-issue-workflow`.
- Host: ARM64 / macOS 27.2.1, observed with `uname -m` and `sw_vers -productVersion`.
- Scope: `AGENTS.md`, the new repository skill and its UI metadata, and this ledger only.

## Problem and owner policy

Actionable Alchemy work needs a discoverable issue-first default rather than a
different branch/publication workflow in each chat. The owner directs issue
creation/reuse, a new isolated issue branch from current `origin/main`, scoped
source investigation, implementation, checks and owner verification.

The dated 2026-11-30 standing authorization covers issue updates, scoped branch
push and PR creation after the owner confirms the repair and required local checks
pass. It removes a redundant publication permission question. Merge remains a
separate explicit authorization, with current head and required checks verified.
Existing scoped authorization, including the separately approved PR 27 merge,
remains valid; that example does not become permission to merge other PRs.

## Implementation

- Add `alchemy-issue-workflow` as the default routing entry for actionable bugs and
  enhancements, excluding read-only reviews, explanations and status requests.
- Preserve the older general push rule and state its narrow standing override.
- Make the skill self-contained and resolve repository paths from the active Git
  checkout, so an identical installed host copy works across Alchemy worktrees.
- Reuse existing issues/branches/PRs; preserve dirty worktrees, accepted behavior,
  pending repair lineage, private evidence and existing native product constraints.
- Distinguish local qualification, owner acceptance, PR publication, pending CI
  and separately authorized merge. Allow read-only CI monitoring alongside other
  independent work; never treat pending checks or an unexpected head as approval.
- Use the skill-creator initializer for only `SKILL.md` and `agents/openai.yaml`;
  no auxiliary scripts, references or templates are needed.

This is workflow/documentation work, not a reported viewer defect; no new PPD is
invented. The root owns canonical CURRENT/WORK/register updates and the independent
forward-test. The subtask does not change the host skills directory.

## Independent forward-test and clarifications — 2026-11-30

The root reports independent forward-testing of `bd1d5e7c5f` passed the B/D
boundaries. This is root-supplied evidence, not a second execution by the subtask.
The root requested four narrow clarifications before installation:

- Route each GitHub operation to the verified remote's repository/account and
  check actor/access when multiple accounts exist, without changing global auth.
- Verify the current base, prospective merge and CI-tested commit/integration;
  qualify relevant deltas without automatically rebasing/retesting on main movement.
- Permit minimal reading, duplicate search and necessary clarification before
  filing; an unidentified report must not become a vague issue.
- Keep explanation-only warning triage read-only unless the owner requests a fix
  or actionable investigation.

The clarified skill preserves standing post-acceptance issue/branch/PR authority
and the separate merge authorization. Only the skill and this ledger change in
this follow-up; AGENTS routing and automatic-invocation metadata remain intact.

## Validation and next action

| Check | Observed result |
| --- | --- |
| Skill initializer | `python3 /Users/dekstroza/.codex/skills/.system/skill-creator/scripts/init_skill.py alchemy-issue-workflow --path .agents/skills` with the three UI interface values; exit 0, only skill/metadata files created. |
| Initial skill validator | `python3 /Users/dekstroza/.codex/skills/.system/skill-creator/scripts/quick_validate.py .agents/skills/alchemy-issue-workflow`; exit 1 before validation because system Python lacks `yaml`. |
| Qualified skill validator | Same validator and skill arguments under a disposable Python 3.14 venv with `PyYAML==6.0.3`; dependency install and validator exit 0, `Skill is valid!`. Exact temporary interpreter is retained in the task tool receipt. |
| UI metadata | Qualified interpreter `yaml.safe_load` parses `agents/openai.yaml`; implicit invocation is `true`. |
| Repository harness | `python3 tools/metal/validate_harness.py`; exit 0, 51 required files validated. This harness has a fixed pre-existing skills list; the new skill is independently covered by the skill-creator validator. |
| Whitespace | `git diff --check`; exit 0. |

The qualified skill validator, 51-file harness and whitespace check were repeated
after the four clarifications and all exited 0. The entry point is now 86 lines.
The system-Python failure is retained as an environment limitation, not a failed
skill or an excuse to change machine Python. Automatic
invocation remains enabled in its metadata. No auxiliary skill resources exist.

No native build, viewer launch, settings mutation, GitHub write, push or merge is
part of this subtask. The root will review the clarified revision and install an
identical copy under the host skill directory after approval. Initial forward-test
success does not claim that the clarified revision has already been re-executed.
