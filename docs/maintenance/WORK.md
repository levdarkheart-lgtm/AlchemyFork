# Maintenance transition work

**Native baseline:** `7f5668579b31c97e573bf9f12f522954b1da53f5`

## Scope

Follow the owner's 2026-11-29 maintenance-transition request. Preserve native viewer
behavior, history, engineering evidence, unrelated worktrees and private data.
No remote push, main promotion or release publication is authorized yet.

## Work

| State | Work | Evidence / next boundary |
| --- | --- | --- |
| complete | Baseline/remote/worktree inspection | [Transition](TRANSITION.md); two annotated local tags, remote unchanged. |
| doing | Canonical docs and scoped instructions | Independent docs worktree; integrator reviews. |
| doing | PPD-658 public dependency/build/CI repair | Independent build worktree; fresh checkout build underway. |
| doing | PPD-659 session checks and shared skills | Independent operational worktree; offline and safe preflight tests. |
| doing | Harness, issue index, quality baseline | Integrator; maintain evidence IDs/owner boundaries. |
| todo | Independent onboarding | Fresh agent without conversation context, fix observed problems. |
| todo | Final review packet | Exact local refs, verification, limitations and fast-forward promotion. |

## Next actions

Integrate coherent commits, complete available verification and record exact results
in [TRANSITION.md](TRANSITION.md). Owner assistance or external dashboard setup
will not stop independent implementation. Future work follows a selected issue.

Build/test success does not establish feature parity. Owner acceptance and
publication permission remain separate from automated proof.
