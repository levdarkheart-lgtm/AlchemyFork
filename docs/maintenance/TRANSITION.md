# Maintenance transition — 2026-11-29

Work in progress on `codex/maintenance-transition-20261129`. No remote refs changed.

## Preserved source

Accepted native baseline: `7f5668579b31c97e573bf9f12f522954b1da53f5`; verified with `git ls-remote --symref origin HEAD refs/heads/main refs/heads/codex/apple-silicon-metal`. Previous default `main`: `65c39b7bad928e165f1acdc0cbf39478e017ef1d`. `git merge-base --is-ancestor origin/main 7f5668579b31c97e573bf9f12f522954b1da53f5` exits 0, allowing history-preserving fast-forward promotion after owner approval.

The original checkout on `codex/home-causal-diagnosis-20261122` at `a6089d691c113b9e6bc66a09f6b65b020e70960f` has four modified tracked reports, one untracked research report and nested worktrees. None are removed, stashed or reset. There were 279 registered worktrees before this task, including stale registrations; they are inventoried privately and not pruned. Contemporary PPD-652–657 reports/evidence are retained from the separate material review task, without importing its runtime repairs.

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
