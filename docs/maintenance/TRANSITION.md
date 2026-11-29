# Maintenance transition — 2026-11-29

Current accepted native source is `045df56bc39e5534463907300fc36cc7fc30df3e`,
integrated locally by transition merge `9cdc33c00aeb94001c223ebab2f84e4e2cecbe63`.
The original7f milestone and verified9fae package remain preserved; current-native
focused verification/package refresh is in progress. No remote operation has been
performed by this task. Earlier sections retain their explicitly scoped history.

Work in progress on `codex/maintenance-transition-20261129`. No remote refs changed.

## Preserved source

Initial observed native baseline: `7f5668579b31c97e573bf9f12f522954b1da53f5`; verified with `git ls-remote --symref origin HEAD refs/heads/main refs/heads/codex/apple-silicon-metal`. Previous default `main`: `65c39b7bad928e165f1acdc0cbf39478e017ef1d`. `git merge-base --is-ancestor origin/main 7f5668579b31c97e573bf9f12f522954b1da53f5` exits 0, allowing history-preserving fast-forward promotion after owner approval.

The original checkout on `codex/home-causal-diagnosis-20261122` at `a6089d691c113b9e6bc66a09f6b65b020e70960f` has four modified tracked reports, one untracked research report and nested worktrees. None are removed, stashed or reset. There were 279 registered worktrees before this task: 65 existing worktrees (10 with changes) and 214 absent/stale registrations. Each existing tree was inspected read-only with git status; the full path/status inventory remains private and none were pruned. The native baseline worktree was clean. Separate cache/quit/material/CEF tasks remain on their original refs. Contemporary PPD-652–657 reports/evidence are retained from the separate material review task, without importing its runtime repairs.

## Initial workflow findings (historical checkpoint)

PPD-658 initially lacked mandatory decoder bootstrap inputs; the shared public pinned bootstrap is implemented and verified below.
PPD-659 initially rejected review/release executable names; the narrow correction and operational tests are verified below.

## Verification

This initial pending-integration checkpoint is superseded by the exact build, harness, analysis, packaging and fresh-onboarding results below. Build or fixture success does not establish owner visual acceptance, feature parity or release readiness.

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

On M1 Max/64GiB/macOS27.2.1/Xcode26.6(17F113)/SDK26.5, doctor exits0. Strict owned-source GL audit exits0:3,657 first-party files,925 informational rows,0 blocking/scan errors. This is lexical source proof, not runtime/foreign-process GL qualification. Official skill-creator validation passes all10 shared skills. Actionlint1.7.12.25 exits0 for the integrated workflows. Temporary virtual environments use the shared pinned requirements; the first direct actionlint invocation failed because that optional executable was not yet installed there, then installation of the workflow's pinned package and rerun passed.

The intermediate full tool suite ran239tests with1 optional skip and1known harness failure while the real quality baseline was absent. No placeholder baseline was substituted. Final integrated checks follow after the actual native analysis receipt.

PPD-666: integration review reproduced `bash -n valid.sh invalid.sh` returning0 while the second file has syntax errors (checked alone:2). Both tooling and manual-package workflows now explicitly run `bash -n` per script; no meaningful syntax gate was removed.

The real LLVM correctness control ran the configured checks on a disposable native ARM64 fixture: an injected null dereference produced one new `clang-analyzer-core.NullDereference` finding, while the corrected fixture produced zero, with no parse errors. Both clang-tidy invocations returned0, demonstrating why the runner gates its selected findings separately from tool exit status. This is synthetic gate verification, not a repository defect or viewer runtime claim.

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

## Prepared history-preserving promotion — not executed

Local annotated tags (created without replacing any existing tag):

| Ref | Exact commit target | Annotated tag object |
| --- | --- | --- |
| `native-baseline-20261129` | `7f5668579b31c97e573bf9f12f522954b1da53f5` | `cf32e4227552b78c628d090b34567913bd2ae8ba` |
| `native-baseline-20261129-r2` | `045df56bc39e5534463907300fc36cc7fc30df3e` | `a533ce2f48e047cc6560448d0b5ab91ce688a9bc` |
| `pre-native-main-20261129` | `65c39b7bad928e165f1acdc0cbf39478e017ef1d` | `b6da29ca1f7a8d59e7f5047496098c3a1fe63718` |

After reviewing the exact final candidate commit and receiving owner approval,
recheck the remote refs and use a normal atomic fast-forward push. Preserve
`codex/apple-silicon-metal` at its existing head as the former port reference.
No history rewrite, force push or default-branch merge is necessary. A local
transition integration merge preserves both histories after the native branch
advanced during this task; main promotion itself remains a fast-forward. Stop for review if
either observed remote head has changed. Never move/overwrite a milestone tag.

```sh
CANDIDATE="$(git rev-parse codex/maintenance-transition-20261129)"
test "$(git ls-remote origin refs/heads/main | cut -f1)" = 65c39b7bad928e165f1acdc0cbf39478e017ef1d
test "$(git ls-remote origin refs/heads/codex/apple-silicon-metal | cut -f1)" = 045df56bc39e5534463907300fc36cc7fc30df3e
git merge-base --is-ancestor 65c39b7bad928e165f1acdc0cbf39478e017ef1d "$CANDIDATE"
test "$(git rev-parse native-baseline-20261129^{commit})" = 7f5668579b31c97e573bf9f12f522954b1da53f5
test "$(git rev-parse pre-native-main-20261129^{commit})" = 65c39b7bad928e165f1acdc0cbf39478e017ef1d
test "$(git rev-parse native-baseline-20261129-r2^{commit})" = 045df56bc39e5534463907300fc36cc7fc30df3e
# Execute only the exact candidate SHA approved by the owner:
git push --atomic origin \
  "$CANDIDATE:refs/heads/codex/maintenance-transition-20261129" \
  "$CANDIDATE:refs/heads/main" \
  refs/tags/native-baseline-20261129 refs/tags/native-baseline-20261129-r2 \
  refs/tags/pre-native-main-20261129
```

The final response supplies the exact candidate SHA; verify CANDIDATE equals it
before executing. The milestone describes accepted source and known limitations,
not blanket product qualification. Contemporary local material/cache/CEF repair
branches remain separate and require their existing owner/push decisions.

After approved source promotion, the separately identified CI activation steps are:

```sh
gh workflow enable metal-harness.yml --repo levdarkheart-lgtm/AlchemyFork
gh workflow enable lint-workflows.yaml --repo levdarkheart-lgtm/AlchemyFork
gh workflow enable native-pr.yml --repo levdarkheart-lgtm/AlchemyFork
```

Do not enable retired upstream jobs. Keep manual releases manual and their
publication input false for package-only validation. Run and inspect the maintained
checks on the approved source before setting protection recommendations. No
publication, account/token setup or branch-protection mutation is part of these
prepared commands.

PPD-667: the relocated upstream build guide retained twelve source-relative file links that resolved from the wrong directory. They now point to the original baseline objects, with original-path provenance. Archive links are checked separately from current command guidance; historical failed/superseded instructions remain intact.

## Actual initial code-quality baseline

Committed receipt: [tools/quality/baseline.json](../../tools/quality/baseline.json),
source `f6bd94bdd21d699bc0ad69f933b3d586e1a12be9`, clean `indra`, tree
`7dc85d8b8a0763f88df5d1b059dbb83a5ddb9c26` equal to accepted baseline. Actual
Homebrew LLVM 23.1.6:149/149 TUs analyzed from9,968 database entries;9 selected
inherited findings;0 parse/timeout failures. Exclusions count entries (including
other configurations), not unique source coverage:7,476 other-configuration,
1,593 outside scope,722 vendor/generated/test,27 non-CFamily.

[Independent triage](QUALITY_TRIAGE.md) records asynchronous ownership/model limits,
current caller proof gaps, the nonshipping example and source-confirmed PPD-668.
No runtime defect is repaired, warning suppressed or historical result relabeled
by accepting the inherited baseline. A normal non-writing gate repeat is running.

Integrated tooling suite passes240 tests with1 optional skip; the final added archive
link fixture passes separately. Final stable-source suite count follows below.

PPD-669: CI source review found the native compile job required a live Metal device
through default doctor. The new explicit `--toolchain-only` mode skips only that
device probe and marks GPU validation unverified. The unavailable-device fixture
proves default exit2 versus toolchain-only exit0; both modes pass on the actual
M1 Max. Toolchain/Metal compiler checks remain required. This is not a claimed
hosted headless run; compiled source remains the pinned f6 checkpoint.

Final independent onboarding at2a1e2fd606 passes the48-file harness, safe command
helps, both doctor modes and11 synthetic log workflow assertions. It caught a
wording overclaim within PPD-669: doctor locates the Metal compiler, while the
actual native build executes it. TESTING now states that exact boundary.

PPD-670: coverage accounting found one duplicate Release source command for
llimageworker.cpp. The scanner's last-per-file choice used the test target's
context (extra test includes, different prefix header) instead of its shipping
owner. Production-target selection is being repaired and the baseline will be
repeated; the original149/9 scan remains retained, not rewritten as different proof.

Portable quality-baseline integrity now checks source identities, scope/check hashes, selected-unit coverage and clean parse receipts. It correctly rejects the pre-PPD670 scope hash while the corrected production-context scan is pending; no check was bypassed to hide that expected intermediate failure.

PPD-671: the late top-level audit found two active port-era instruction sources:
DEPENDENCIES still described OpenJPEG decode/bare-preset setup and BACKLOG still
assigned the whole port. Original bodies are archived and active replacements
now require sole OpenHTJ2K/bootstrap and the selected task. Other dated top-level
source/reference/instrumentation documents have explicit routing banners.

The maintained portable PR job now enforces the existing strict owned-graphics
source policy instead of port-era inventory-only mode. The current3,657-file
probe has0blocking calls/scan errors. This lexical gate prevents reintroduced
owned GL source and does not replace runtime/foreign-process/API/GPU evidence.

The [baseline identity file](baseline.json) also pins the separate owner-reviewed
26.4.0.69619 source/executable/metallib/CEF identities and its exact PPD-654
acceptance scope. It is preserved on its original local branch; the earlier
cache/quit repairs retain their own owner boundaries. Those runtime fixes are
not silently included in this7f-based workflow transition or claimed retested.

Existing-recording workflow exercised without new collection: the retained native
serializer utility stream (`cost-native-0.jsonl`,133,353bytes, SHA256
`123d016dc3632d0363bf3b52011efa9a9c882f461864b43da05272063b154359`)
enables the normally optional source-format integration fixture. All19summary
tests pass, including actual96command completions/paired waits, expected partial
classification with frame telemetry unavailable, and byte-for-byte input
preservation. This proves retained-format analysis, not live current-viewer GPU
activity, FPS or rendered acceptance. The raw stream remains private; the
standalone portable suite still reports its optional private-input skip.

PPD-672 was a mistaken current-source report: the ROOT-prefixed package path was
present in intermediate1abde61695 but already corrected in09d1e1e9c0/ced73c5b3f.
Committed-source/history review and the new absolute-path regression test prove
no new wrapper repair was needed. The dismissed record retains this attribution
error; it is not included in the claimed newly fixed defects.

First native application/Metal/selected-CPU compile at f6bd94bdd2 exits0 after
1,779Ninja steps. Selected CPU CTest exits0:80/80entries (68common,12HTTP),
116.61seconds, including the selected combined runs. Other C++/GPU tests are not
claimed executed. Corrected production-context analysis and final package/source
identity preparation follow; the first build receipt is retained unchanged.

## Corrected production-context baseline

Source `0496d2b1628015a595ef6ac8f0e21c6d537b6a66`, clean `indra` tree7dc85d8b:
149/149TUs,9inherited findings,0parse/timeout failures. Real-database assertion
selects `llimage.dir/Release/llimageworker.cpp.o`. Entry exclusions are7,476other
configurations,1,492outside scope,57vendor/generated/test,7non-CFamily and
787explicit test-target commands. The final baseline replaces only its receipt;
original f6 scans/repeats are retained in private evidence. A normal non-writing
production gate is running before the clean final packaging source is selected.

Corrected normal production gate repeat passes:149/149TUs,9identical inherited
findings,0new and0failures. Portable baseline integrity and all51maintained
file/reference checks pass. The stable integrated Python suite passes245tests
with1optional private-input skip; the retained private input was separately
exercised successfully by19summary tests. The prior private-provenance path
notation and one trailing-space integration failure were corrected; no validator
was disabled.

Fresh CMake cache contains zero references to the original checkout's build
paths. Only this task's fresh dependencies/cache are reused for final profile
changes; the first empty configure and public dependency receipts remain retained.

Final no-context onboarding on clean source X9fae866a9e passes the51-file harness,
build/log/quality help, toolchain doctor,19focused tests and synthetic-log success/
refusal paths. It found no blocking canonical onboarding defect. Its distinct
source diagnostic limitation (missing sysctl warning key/width) is PPD-673, retained
for normal maintenance with no current runtime occurrence claimed. All reports
and command/hash receipts remain private with the transition evidence.

The first private extraction selector incorrectly expected CFBundleName to equal
the Review channel; its assertion failed. Actual CFBundleName remains Alchemy.
Inspection now uses CFBundleExecutable and bundle/channel/source identities. This
was a one-off inspection assumption, not a build/package/app failure; the failed
receipt is retained. Shared session identity already resolves CFBundleExecutable.

## Accepted native update during final recheck

The remote native branch advanced to `045df56bc39e5534463907300fc36cc7fc30df3e`
while verification was running. Its merge explicitly integrates owner-approved
review8b492ebea9 for issue20; only CEF/native media lifetime/copy code and tests
changed since7f. Source `indra` tree is now04000b8aefc9c36d8832422bb139ddf6105739ae.
The original7f milestone is never moved. A new annotated -r2 milestone preserves
the new accepted head, and a local transition merge retains both Git histories.
Main remains65c39b7bad928e165f1acdc0cbf39478e017ef1d and is still an ancestor.

The completed9fae package/smoke/symbols remain immutable, explicitly superseded
for the final current-native proposal. Focused new-baseline build/Metal/analysis
and package checks are being repeated; old7f evidence is not relabeled as proof
of the new CEF implementation. No external push was made by this task.

## Current-native refresh verification

Merged source `9cdc33c00aeb94001c223ebab2f84e4e2cecbe63` exactly matches native
045df56bc3's `indra`/submodule tree. Native build exits0 after213incremental steps
for app,almetal,CEF snapshot,ASan/UBSan shutdown contract andCPU targets. Normal
analysis exits0:149/149TUs,9identical inherited findings,0new/parse failures. Only
after that comparison is its current-source receipt made the final baseline.

Focused CTest exits0:83/83entries,133.65seconds. Metal group passes132,093assertions
in66cases/16.67seconds with actual MetalAPIValidationEnabled and
MetalGPUValidationEnabled messages. Helper snapshot0.06s andASan/UBSan shutdown
0.08s pass. CPU80entries pass, while two existing HTTP pthread-cancellation
cases remain internally skipped (also in combined runs); those cases are not
claimed covered. No new in-world/performance collection occurred.

Root245-test Python suite/1optional skip,51-file harness, actionlint and strict
GL source policy pass after integration. Strict scan now covers3,659first-party
files with0blocking/scan errors. Old9fae package remains immutable; current-native
final clean-source package/smoke/symbols follow this verified merge.
