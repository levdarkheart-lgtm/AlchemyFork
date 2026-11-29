# Current maintenance state

## Observed baseline

**Native baseline:** `7f5668579b31c97e573bf9f12f522954b1da53f5`

Transition branch: `codex/maintenance-transition-20261129`, isolated worktree
`Alchemy-maintenance-transition`. Local tool checkpoint `7a67b0a6e3`; no remote
refs changed. [Baseline provenance](../../maintenance/baseline.json),
[full evidence/promotion plan](../../maintenance/TRANSITION.md) and
[task ledger](../../maintenance/WORK.md) own the current task.
Current `indra` tree remains `7dc85d8b8a0763f88df5d1b059dbb83a5ddb9c26`, equal to
accepted native source. Later local69619/cache/CEF repair tasks are preserved
separately and not imported by this workflow transition. Previous
[port checkpoint](archive/CURRENT-pre-maintenance-transition-20261129.md) is historical.

## Validation

- Canonical docs,10 validated shared skills, archive identities and compact PPD
  index integrated. Fresh onboarding passes at2a1e2fd, with corrected doctor wording.
- Integrated242 Python tests pass/1 optional skip; actionlint, shell syntax,
  strict GL source audit and physical/toolchain-only doctor pass. GPU execution
  and rendered acceptance are not established by these checks.
- Disposable clone public bootstrap +169 ports configured from an empty build
  with package binary cache disabled; initial configure1134.9 s, tests reconfigure
 19.9 s. Viewer/selectedCPU compilation at f6bd94b is still running.
- Real LLVM 23.1.6 baseline149/149 TUs,9 inherited findings,0 parse errors and normal
  repeat0 new. PPD-670 subsequently found one test-target compilation context;
  selector repaired and corrected production-context scan is pending after build.
- PPD-668 is a confirmed short-width sysctl conversion defect, retained open for
  a separate maintenance task. No current-M1 symptom or runtime repair is claimed.
- Workflow/source repairs PPD-658–667/669–670 retain owner/push boundaries.
  Hosted changed CI, Sonar setup and remote promotion have not occurred.

Build/tests do not establish feature parity, prolonged stability, representative
performance, strict no-GL runtime qualification or independent build/review evidence.
[Release gates](../VALIDATION.md) retain their actual open status.

## Next actions

Build agent owns `/tmp/alchemy-transition-fresh` and its active build. Monitor
`/tmp/alchemy-transition-build-evidence/integrated-native-build.log`; do not switch
source or reconfigure while it runs. After f6build/CPU tests finish, switch to
7a67b0a6e3 (or later agreed tooling checkpoint), reconfigure, regenerate/repeat
analysis, then build/verify/stage the identifiable local Review package. Root
integrates receipts and final onboarding, updates register/ledger and prepares the
exact owner approval packet. No push, main promotion or release publication yet.
Future sessions follow their requested task/selected issue; no port-wide agenda.
