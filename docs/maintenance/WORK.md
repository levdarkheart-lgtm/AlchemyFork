# Maintenance transition work

**Native baseline:** `fa12e198ba992ebfbbf43f8577f51e214c0a61f6`

## Scope

Follow the owner's 2026-11-29 maintenance-transition request. Preserve native viewer
behavior, history, engineering evidence, unrelated worktrees and private data.
The transition review branch is public. The owner now authorizes focused review/CI
qualification, including artifact-only packaging. Main promotion, milestone tags
and release publication still require separate approval.

## Work

Historical transition checkpoints: the table retains the original local
observations; current work follows below.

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

| complete | Work from owner-pushed fa12 | First parent fa12; entire viewer tree retained byte-for-byte; maintenance history integrated separately. Owner acceptance records for652/653/654 come from fa12. |

Clean build handoff: pushed source5c769640f8 produced Clean Review69659 from
a fresh checkout/build directory, with fresh decoder and copied verified public
third-party dependencies. App/DMG/package/source/ARM64/signatures/symbols and
actual isolated login-wait/owned-close checks pass. See CURRENT and the private
clean-viewer-5c769640f8-20261129 DELIVERY.json. No new viewer source change.

## Focused external-review corrections

PPD-678–682 cover reference scope, ordinary test selection, the root dependency
gitlink, exact LLVM provisioning/preflight and public onboarding. The accepted
fa12 viewer tree and analyzer finding baseline are unchanged. Integrated local
checks pass: 267 Python tests (one optional private-input skip), 51-file harness,
actionlint and shell syntax. Real CTest selection fixtures cover default exclusion
and opt-in without removing or qualifying manual/combined suites. Exact LLVM
23.1.6 provisioning and preflight pass on the local ARM64 macOS 27 host.

Hosted PR/native checks, an unmerged root-gitlink-only trigger probe and
`publish=false` packaging are the next qualification steps. Record actual source,
run URLs and artifacts in [REVIEW_CORRECTIONS](REVIEW_CORRECTIONS.md) and the PR;
do not relabel local checks as hosted success. Subsequent native-renderer analysis
expansion and current-package attended checks remain explicit there.

## Next actions

Qualify the correction review branch against the public transition branch,
activating only maintained workflows as needed under the present authorization.
Keep main, tags and release publication unchanged. Owner confirms the clean69659
viewer works and its tiles are correct; earlier69660 tile/glass/exit acceptance
maps to the identical viewer tree. Automated startup remains distinct from normal
UI Quit or the outstanding attended workflow gates.

Build/test success does not establish feature parity. Owner acceptance and
publication permission remain separate from automated proof.
