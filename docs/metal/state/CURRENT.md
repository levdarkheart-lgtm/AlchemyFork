# Current maintenance state

## Observed baseline

**Native baseline:** `045df56bc39e5534463907300fc36cc7fc30df3e`

Transition branch: `codex/maintenance-transition-20261129`, isolated worktree
`Alchemy-maintenance-transition`. Local tool checkpoint `7a67b0a6e3`; no remote
refs changed. [Baseline provenance](../../maintenance/baseline.json),
[full evidence/promotion plan](../../maintenance/TRANSITION.md) and
[task ledger](../../maintenance/WORK.md) own the current task.
Current accepted `indra` tree is `04000b8aefc9c36d8832422bb139ddf6105739ae`.
Transition-owned changes remain documentation/build/tools/CI; approved native CEF
changes come from the new baseline. Local69619material/cache/quit repairs remain preserved separately; approved
CEF issue20 is included through the new native baseline. Previous
[port checkpoint](archive/CURRENT-pre-maintenance-transition-20261129.md) is historical.

## Validation

- Current-native merge9cdc33c00a exactly matches accepted045's source tree.
  Native app/Metal/CEF/test build passes213steps; normal analysis149/149TUs
  retains9findings/0new/0parse failures before metadata-only baseline refresh.
- Focused API+GPU validation andCPU CTest pass83/83entries. GPUgroup:
  132,093assertions/66cases. Two existing HTTP pthread-cancellation cases are
  skipped internally; broad C++/GPU/world/performance coverage is not claimed.
-245Python tests/1optional private-input skip,51-file harness, strict owned-GL
  source scan3,659files/0blockers, actionlint and physical doctor pass.
-10skills and fresh no-context onboarding exercised current routing. Original
  539knowledge identities remain pinned7f; current -r2native milestone045 is new,
  never a moved tag. Private raw records stay private.
- Initial9fae package/smoke/symbols remain preserved as superseded current-native
  evidence:346ARM64, ad-hoc signing, no notarization, Gatekeeper3, login-only.
- Clean current-native final package/smoke/symbols are next. No remote operation
  by this task; hosted changed CI/Sonar setup and main/tag promotion remain pending.

Build/tests do not establish feature parity, prolonged stability, representative
performance, strict no-GL runtime qualification or independent build/review evidence.
[Release gates](../VALIDATION.md) retain their actual open status.

## Next actions

Root commits the current-native analysis receipt and supplies clean final source R.
Build agent owns `/tmp/alchemy-transition-fresh` and
`/tmp/alchemy-transition-refresh-20261129`; it then performs default development
configure/build, Release Review configure/build/package, exact source/decoder/
signature/checksum/extraction, matching dSYM and isolated login-only smoke.
Keep9fae immutable. Root records final artifact identities and exact approval refs,
then rechecks remote045/main65. No publication without explicit approval.
