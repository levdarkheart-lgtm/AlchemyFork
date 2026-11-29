# Maintenance transition — 2026-11-29

Work in progress on `codex/maintenance-transition-20261129`. No remote refs changed.

## Preserved source

Accepted native baseline: `7f5668579b31c97e573bf9f12f522954b1da53f5`; verified with `git ls-remote --symref origin HEAD refs/heads/main refs/heads/codex/apple-silicon-metal`. Previous default `main`: `65c39b7bad928e165f1acdc0cbf39478e017ef1d`. `git merge-base --is-ancestor origin/main 7f5668579b31c97e573bf9f12f522954b1da53f5` exits 0, allowing history-preserving fast-forward promotion after owner approval.

The original checkout on `codex/home-causal-diagnosis-20261122` at `a6089d691c113b9e6bc66a09f6b65b020e70960f` has four modified tracked reports, one untracked research report and nested worktrees. None are removed, stashed or reset. There were 279 registered worktrees before this task: 65 existing worktrees (10 with changes) and 214 absent/stale registrations. Each existing tree was inspected read-only with git status; the full path/status inventory remains private and none were pruned. The native baseline worktree was clean. Separate cache/quit/material/CEF tasks remain on their original refs. Contemporary PPD-652–657 reports/evidence are retained from the separate material review task, without importing its runtime repairs.

## Workflow defects

PPD-658: clean local build lacks mandatory decoder bootstrap inputs. Build workstream implementing a shared public pinned bootstrap.
PPD-659: preflight rejects review/release executable names despite exact identity checks. Operational workstream repairing and testing the narrow policy.

## Verification

Pending integration. Build, harness, analysis, packaging and fresh onboarding evidence will be recorded here. Build or fixture success does not establish owner visual acceptance, feature parity or release readiness.

## Independent quality review

Before the initial baseline was generated, an independent agent found PPD-660 scope drift, PPD-661 dirty-source attribution and PPD-662 vendor-path exclusion mismatches in the new runner. These were registered before correction; negative fixtures and real-scan results follow below.

## Fresh onboarding — first pass

A new agent with no conversation history inspected source `59e8c9690d9a42405ca6ce849b05c7d321c2fcb2`. Doctor and safe help commands passed. The harness failed because the actual quality baseline was still pending (not hidden by a placeholder). Synthetic log census and existing-output refusal passed, without raw paths in the receipt. The agent found PPD-664: BUILD and viewer-build overstated verify_app.sh beyond ARM64 slice checking. Both active claims were corrected; final harness/onboarding retest remains required.

The same onboarding pass found PPD-665: source selection appeared after the copyable clone/build block. BUILD now provides a source-pinned local disposable clone before publication, with remote-default clone instructions explicitly conditional on promotion. This was a documentation audit finding, not a claimed failed clone.

## Worktree and helper preservation

| Existing work | Source observed | Disposition |
| --- | --- | --- |
| Home causal diagnosis | `a6089d691c113b9e6bc66a09f6b65b020e70960f` | Original checkout's six status entries retained, including uncommitted reports and nested worktrees. |
| Accepted native branch | `7f5668579b31c97e573bf9f12f522954b1da53f5` | Clean reference worktree; unchanged by transition. |
| Cache/quit owner review | `6da56fbe6963b8afe12c331f55e8f7794103fb16` | Separate local repairs, not imported. |
| Material owner review | `ced0199e1638bbbd444a2a5952a71db80483bfea` | Separate accepted local repair with publication pending; evidence only retained. |
| CEF ownership/sizing | `8ce1c8ec1778a5cb7f947b22ade713683b791c70` | Separate local task preserved. |

All source refs here are observations, not automatic acceptance of later commits.
[Asset inventory](INVENTORY.md) and [Mac tool inventory](LOCAL_TOOLS.md) map useful
helpers to current skills/scripts or historical evidence. No private raw recording,
credential, saved account/profile or iCloud configuration is added to Git.

## Available integration checks

On M1 Max/64GiB/macOS27.2.1/Xcode26.6(17F113)/SDK26.5, doctor exits0. Strict owned-source GL audit exits0:3,657first-party files,925informational rows,0blocking/scan errors. This is lexical source proof, not runtime/foreign-process GL qualification. Official skill-creator validation passes all10shared skills. Actionlint1.7.12.25 exits0 for the integrated workflows. Temporary virtual environments use the shared pinned requirements; the first direct actionlint invocation failed because that optional executable was not yet installed there, then installation of the workflow's pinned package and rerun passed.

The intermediate full tool suite ran239tests with1optional skip and1known harness failure while the real quality baseline was absent. No placeholder baseline was substituted. Final integrated checks follow after the actual native analysis receipt.

PPD-666: integration review reproduced `bash -n valid.sh invalid.sh` returning0 while the second file has syntax errors (checked alone:2). Both tooling and manual-package workflows now explicitly run `bash -n` per script; no meaningful syntax gate was removed.

The real LLVM23.1.3 correctness control ran the configured checks on a disposable native ARM64 fixture: an injected null dereference produced one new `clang-analyzer-core.NullDereference` finding, while the corrected fixture produced zero, with no parse errors. Both clang-tidy invocations returned0, demonstrating why the runner gates its selected findings separately from tool exit status. This is synthetic gate verification, not a repository defect or viewer runtime claim.

## Remote CI state — read-only observation

GitHub Actions API on2026-11-29 reports repository Actions enabled, allowed actions
`all`. The manual `tag-release.yaml` workflow is active; old build/check-PR/CodeQL/
label/lint/harness/sanitizer definitions are disabled manually. Default `main` is
unprotected at `65c39b7bad928e165f1acdc0cbf39478e017ef1d`. No settings were changed.

After approval and promotion, enable only the maintained harness/lint/native PR
workflows. First observe their actual hosted results before requiring checks.
`Documentation and tooling` and `Native compile and CPU tests` are proposed job
names, not passing hosted check observations on this candidate. The native job is
path-filtered and must not be a global required check without an always-present
aggregator. Existing Alpha9 hosted success is a build/package/source/Python result,
not C++/GPU regression proof. No new branch protection rule is installed.
