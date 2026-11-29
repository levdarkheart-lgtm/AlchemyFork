# Current maintenance state

## Observed baseline

**Native baseline:** `045df56bc39e5534463907300fc36cc7fc30df3e`

Transition branch: `codex/maintenance-transition-20261129`, isolated worktree
`Alchemy-maintenance-transition`. Tested package source is
`3bd5235823cc35a7c2c867623a50998262519e6e`; final evidence-only commits follow it. No remote
refs changed. [Baseline provenance](../../maintenance/baseline.json),
[full evidence/promotion plan](../../maintenance/TRANSITION.md) and
[task ledger](../../maintenance/WORK.md) own the current task.
Current accepted `indra` tree is `04000b8aefc9c36d8832422bb139ddf6105739ae`.
Transition-owned changes remain documentation/build/tools/CI; approved native CEF
changes come from the new baseline. Local 69619 material/cache/quit repairs remain preserved separately; approved
CEF issue 20 is included through the new native baseline. Previous
[port checkpoint](archive/CURRENT-pre-maintenance-transition-20261129.md) is historical.

## Validation

- Current-native merge 9cdc33c00a exactly matches accepted 045's source tree.
  Native app/Metal/CEF/test build passes 213 steps; normal analysis 149/149 TUs
  retains 9 findings/0 new/0 parse failures before metadata-only baseline refresh.
- Focused API+GPU validation and CPU CTest pass 83/83 entries. GPU group:
  132,093 assertions/66 cases. Final verbose-log audit finds 11 distinct existing
  source-internal skipped cases (22 observations including combined runs):
  five disabled debug-message cases, one hang-prone main-thread task, two HTTP
  pthread-cancellation and three HTTP header assertions. The earlier two-case
  note was incomplete; GPU cases are unskipped. Broad coverage is not claimed.
- 245 Python tests/1 optional private-input skip, 51-file harness, strict owned-GL
  source scan 3,659 files/0 blockers, actionlint and physical doctor pass.
- 10 skills and fresh no-context onboarding exercised current routing. Original
  539 knowledge identities remain pinned 7f; current -r2 native milestone 045 is new,
  never a moved tag. Private raw records stay private.
- Initial 9fae package/smoke/symbols remain preserved as superseded current-native
  evidence: 346 ARM64, ad-hoc signing, no notarization, Gatekeeper 3, login-only.
- Current-native 69650 development/Review builds, package/extraction, source/
  decoder provenance and 346 ARM64 checks pass. Strict codesign 0, ad-hoc/no
  notarization, Gatekeeper 3(rejected). Archive SHA256:
  `e0d9a6a5c4acbe8aa86944fc147c55663dbe8b33705e3a679c8726fd92753c9b`.
  Matching dSYM UUID 798A97FB-E12A-37F9-89E5-F75268F1AB5A passes.
- Refreshed 69650 startup smoke is not_run: a new existing owner viewer session
  is running, so it was preserved. The earlier 69640 login-screen/normal-quit
  smoke is historical proof for 9fae only, not relabeled as 69650 proof.
- No remote operation by this task. Hosted changed CI/Sonar setup and main/tag
  promotion remain pending. Final promotion guards pass offline refusal checks.

Build/tests do not establish feature parity, prolonged stability, representative
performance, strict no-GL runtime qualification or independent build/review evidence.
[Release gates](../VALIDATION.md) retain their actual open status.

## Next actions

Owner tests the identifiable 69650 candidate when their existing session can be
closed normally; startup and relevant visual acceptance remain explicit.
After agreement and approval, publish only the reviewed transition commit/three
annotated tags and fast-forward main using the guarded plan. Enable the maintained
PR workflows only with approval and inspect hosted results before branch protection.
Sonar requires organization/project variables and token setup. Future engineering
follows a selected issue (including PPD-668/673); no standing whole-port task.
