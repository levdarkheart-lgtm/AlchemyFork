# Issue 29 — reusable Alchemy issue workflow

- State: validated local workflow integrated with published main; owner explicitly authorizes branch push, main merge and issue closure; root publication is next.
- Tracker: https://github.com/levdarkheart-lgtm/ReziumViewer/issues/29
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

Root reviewed final7b9f98fa53 and installed an identical copy into the standard
host skills directory without overwriting an existing skill. Installed SKILL.md
SHA256 is c7776b33584ba139f44d342dd756ba0b9b7e997c9c437923805d22edb1ebe30e;
agents/openai.yaml is be89db4710209f4dd65a2ae348f632dcc2d641c8cd0625d3d037c1b23537ade3.
Both source/installed byte comparisons and the qualified validator pass0. This
establishes installed content/metadata, not a fresh application's automatic
discovery result. Initial forward-test success is retained separately from the
four root-reviewed clarifications; no second blind execution is claimed.

No native build, viewer launch, settings mutation, GitHub write, push or merge is
part of this skill subtask. Owner review of the concrete installed workflow is
the next acceptance boundary before its scoped publication/PR; main merge still
requires separate authorization.

## Current-main integration and owner approval — 2026-11-30

The owner explicitly requests issue28 branch publication/main merge/closure, then
asks to check issue29 and, if unfinished, publish its branch, merge it into main
and close the issue without waiting for CI. This authorizes this workflow scope;
it does not grant release/tag/private-capture publication or change the permanent
required-check policy. The no-CI-wait direction is an exception for these two
specific authorized merges, not a new default for future work.

Read-only audit finds issue29 remains open and its repository deliverable is absent
from published main, while the existing clean branch already contains the scoped
implementation. Reuse this branch and its three original commits rather than
creating duplicate work or replacing the installed host skill. Parent integrator
owns remote operations and canonical CURRENT/WORK/register updates.

Parent reports issue28 PR30 merged to main
`693c4f490dd6c755eaae5ea1b927a2a464370a17`; its observed main protection/rules
have no required checks. This subtask fetches and independently confirms that
exact origin/main, then integrates it with the existing issue29 branch at merge
`fff911c22303cc7e430f0a436524e1d4fedddcb5`. Merge is clean and brings all accepted
issue28/issue25 source forward. Relative to the resulting main, only the four
original issue29 paths differ: SKILL.md, agents/openai.yaml, AGENTS.md and this
ledger. No viewer, test, workflow or shared canonical-state file is edited here.

Read skill-creator guidance and repeat qualified quick_validate for both repository
and installed skill, YAML invocation metadata checks, byte comparisons, the51file
repository harness and git diff --check; all exit0. Repository and host hashes
remain c7776b33584ba139f44d342dd756ba0b9b7e997c9c437923805d22edb1ebe30e
(SKILL.md) and be89db4710209f4dd65a2ae348f632dcc2d641c8cd0625d3d037c1b23537ade3
(agents/openai.yaml). Existing installed content is preserved byte-for-byte; no
native build/launch is needed for these instruction-only changes.

An independent fresh-context read-only forward-check evaluates7realistic cases:
explanation-only warning triage; reuse of an existing dirty older issue worktree;
owner acceptance/local passes activating standing push/PR authority; a changed
behavioral PR head after merge approval; documentation-only main movement; this
run's explicit CI-wait exception with no required checks; and issue-merge approval
without release/capture authority. All produce the intended bounded decisions,
with no material contradiction or necessary skill correction. These are reasoned
behavioral checks, not external execution or automatic-discovery proof. Two
optional wording refinements are not applied because existing precedence and
scope already handle the cases. No GitHub write, push, merge or permission change
is performed by this subtask. Parent will publish and merge the exact reviewed
head under the owner's existing approval, without representing pending CI as pass.

## Owner-requested cleanup rule — direct main follow-up

On2026-11-30 the owner requests that accepted fixes be stripped of investigation
instrumentation and temporary working code before publication/main, and explicitly
authorizes this skill update directly on main without another issue/branch/PR.
After native repair PR37/main d0994ddb37, update canonical SKILL.md and its installed
host copy together. This task-specific exception does not alter future default
issue/branch/PR routing or separate merge authority.

Cleanup gate reviews the complete merge diff, removes temporary capture/debug/
experimental paths and exclusive wiring/tests/settings, preserves supported
production diagnostics/safeguards and meaningful regressions, and validates the
cleaned candidate. Changed behavior outside accepted scope gets affected
qualification/owner confirmation; existing push/merge permission is retained.
Private evidence and unresolved PPDs remain preserved. A clean git status or
simply disabling debug code does not satisfy the gate.

Skill frontmatter validates with the existing qualified Python venv; agent system
Python lacked yaml and that failure is retained privately. Independent six-case
review passes after clarifying supported production diagnostics and changed
behavior acceptance. Canonical/host SHA256
67ab673e5fe5982a7eaf9ab65249f60b9c6331985a00225bd1897f3242cde4a0;
YAML interface/implicit invocation remain unchanged. Final harness and direct-main
publication receipts are recorded in the issue34 ledger/current state. No viewer,
workflow, tool or dependency implementation is changed by this follow-up.
