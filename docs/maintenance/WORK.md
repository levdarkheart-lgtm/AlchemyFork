# Maintenance transition work

**Native baseline:** `045df56bc39e5534463907300fc36cc7fc30df3e`

## Scope

Follow the owner's 2026-11-29 maintenance-transition request. Preserve native viewer
behavior, history, engineering evidence, unrelated worktrees and private data.
No remote push, main promotion or release publication is authorized yet.

## Work

| State | Work | Evidence / next boundary |
| --- | --- | --- |
| complete | Baseline/remote/worktree inspection | [Transition](TRANSITION.md); three annotated local tags (initial native 7f, updated native 045-r2, previous main), remote unchanged. |
| complete | Canonical docs and scoped instructions | Integrated, source map spot-reviewed; fresh onboarding corrections PPD-664/665 included. |
| complete | PPD-658 public dependency/build/CI repair | Initial fresh public build retained; current 9cdc 83 CTest/API+GPU and 149-TU gate pass; source 3bd523, build 69650 package/identities/signatures/dSYM pass. |
| complete | PPD-659 session checks and shared skills | Integrated 10 validated skills, 29 focused lifecycle/profile/log tests; no live viewer disturbed. |
| complete | Harness, issue index, quality baseline | 245 Python tests/1 skip pass; corrected 149-TU/9-finding production baseline+repeat pass; 51-file harness passes. |
| complete | Independent onboarding | Final no-context 9fae: 51-file harness/helps/doctor/19 focused tests/log fixtures pass; current native update does not change canonical workflow. |
| complete | Final review packet | Exact local refs/three tags, package source and guarded fast-forward plan; PPD-674/675 review corrections retained. |
| owner check | Current 69650 startup/visual acceptance | Existing owner viewer preserved; refreshed smoke not_run. Initial 69640 smoke is separately retained, not current-source proof. |
| owner approval | Remote promotion/CI activation | No push, tag upload, main update, workflow enablement or release publication performed. |

## Next actions

Owner tests 69650, then reviews the exact candidate/three tag targets and grants
scope-specific approval before the guarded promotion. Run maintained hosted checks
after approved publication/activation; set protection only from observed results.
Sonar organization/project/token setup is external and does not block local analysis.
The 83 CTest entries include 11 distinct internally skipped CPU cases; GPU 66 cases
are unskipped. [TRANSITION.md](TRANSITION.md) retains exact proof and limitations.
Future work follows a selected issue.

Build/test success does not establish feature parity. Owner acceptance and
publication permission remain separate from automated proof.
