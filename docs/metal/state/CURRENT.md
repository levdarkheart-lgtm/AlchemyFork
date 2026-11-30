# Current maintenance state

**Native baseline:** `fa12e198ba992ebfbbf43f8577f51e214c0a61f6`

## Active issue 23 — 2026-11-30

PPD-653 recurs on macOS 27.2.1 / M1 Max: the owner-run Clean Review 69659 main
process exits by 08:56:59.752Z; CEF helpers remain until 08:57:15.881Z. CLI samples
show the media host waiting in its daemon loop. The owner screenshot confirms the
Dock's Running in Background label. The exact pending tab and OS contribution
remain unproved. Actual pixel decoding is OpenHTJ2K 0.27.0.

Branch `codex/issue-23-viewer-background-exit` starts from main `09e84e3d4c` in
`/Users/dekstroza/Programming/AI/Secondlife/Alchemy-issue-23`. Runtime source
`b0abdf394e` fixes PPD-684 (browserless cleanup reply/runtime ownership) and
PPD-685 (empty plugin handshake). The actual installed helper reproduces a
12.046749 s browserless delay; the final rebuilt helper takes 0.050084 s.

The complete **Shutdown Review 69672** app is under
`~/Alchemy-candidates/issue-23-shutdown-26.4.0.69672-b0abdf394e/`. It builds
incrementally in the original matching source/cache (38 steps); separate fresh
helper/tests pass. Redundant fresh full-app compilation was intentionally stopped
with exit 130 at 651 steps. No whole-viewer fresh-object proof is claimed.
Executable/hash `588a89d0ee19`, helper `4cc9cd9afd3a`, Metal library `e8dbb23be140`.
Source/import/OpenHTJ2K/346 ARM64/strict-signature and matching dSYM checks pass.
Three focused CTests and 267 Python tests pass (one optional skip; prior missing
PyYAML failure retained). Isolated startup reaches login wait/OpenHTJ2K/Metal;
receipt-guarded SIGTERM removes all seven recorded processes. Final mixed-peer
cleanup is 0.033480 s, followed by a 2.154588 s host exit; that tail is retained.

[Task ledger](../work/active/issue-23-viewer-background-exit.md) owns the exact
candidate identity and next attended normal login/Quit. Existing Dullahan 500 ms
per-browser close work is unchanged. PPD-686 retains the corrected private watcher
label. No viewer remains running. Owner acceptance and push approval are pending;
all proposed fixes and raw evidence remain local.

## Observed baseline

The owner-pushed fa12e198ba is authoritative. This transition integration starts
at that commit and merges the existing maintenance work without changing any
viewer files. The complete indra tree is f2a6e493bdff89fe3d337a53dee0278e386578f5,
byte-identical to pushed fa12 and the owner-tested 69660 application source 9a52b7d209.

All three accepted local repairs are included in fa12: PPD-652 cache crash,
PPD-653 prompt helper exit and PPD-654 authored tile/material overrides, with
their regression fixtures and approved045 CEF behavior. Native acceptance records
are retained verbatim. Earlier transition f1 omitted the local repair chain;
that was an integration error, not a revoked owner acceptance.

## Owner-tested clean build

Clean Review26.4.0.69659 is freshly built from pushed transition source
`5c769640f8be21401203ebb5d729564cc625e5f7` in a new independent checkout and
CMake build directory. Every viewer object is freshly compiled; no compiler cache
or old application objects are reused. Verified public third-party libraries use
a private copy-on-write dependency copy; OpenHTJ2K is bootstrapped afresh.

App/package/DMG source,346ARM64, decoder/import, checksum, strict signature and
matching UUIDCAB2818C-7545-3C3E-B9AA-BC901DF61BCB checks pass. Ad-hoc/not notarized;
Gatekeeper rejects3. Actual isolated login-wait startup verifies OpenHTJ2K 0.27.0
and M1Max Metal; workflow-owned SIGTERM closure is verified without post-exit UI
calls. No account login/world test or normal-UI-Quit acceptance is claimed here.
Delivery is clean-viewer-5c769640f8-20261129 under local Alchemy-candidates;
DELIVERY.json retains all paths, command/failure/parallelism-adjustment receipts,
identities and matching symbols. No repository viewer code changed for this build.

## Validation

- Owner confirms 69654 world load, then 69660 “Tiles/glass and exit both fixed”.
- Existing 69660 proof: 15 focused CTests/no skips, actual Metal API/GPU validation,
  cache ASan/UBSan 102/102 and material red/green with three expected control
  failures versus restored 0. These tested viewer files exactly equal fa12.
- Actual helper exits 0.025054/0.023530s versus 10.025249/10.010170s in the old
  control. Chromium host exits 0.825764s; five children are reaped in the next
  bounded 5s check, without claiming that as an exact last-child timestamp.
- Existing 69660 package/source/decoder/346ARM64/checksum/signature and matching
  dSYM proof is preserved. Ad-hoc/no notarization; Gatekeeper rejects 3. It remains
  package source 9a52, not a newly built fa12/transition executable.
- Transition helper PPD-676 supports the launcher's explicit log while retaining
  process/profile/hash/version/open-file gates; 248 Python tests/one optional skip.
  PPD-677 uses CLI-only checks after Quit to avoid accidental app relaunch.
- Final transition checks and publication receipt identify the actual integrated
  commit. No new viewer behavior, scene result or benchmark is invented here.

[Baseline provenance](../../maintenance/baseline.json),
[transition evidence](../../maintenance/TRANSITION.md) and
[repair/test history](../work/active/ppd652-live-parent-crash-20261129.md)
retain exact identities, original failures and owner decisions.

## Focused review corrections

The owner confirms Clean Review69659 works, including tiles. PPD-678–682 now
implement the requested instruction/test/CI/onboarding corrections without any
change to the accepted fa12 viewer or submodule tree. Integrated local checks
pass: 267 Python tests/one optional skip, 51-file harness, actionlint, shell syntax,
exact LLVM 23.1.6 provision/preflight and unchanged analyzer baseline. Native
analysis remains an initial 149-C++-file scope excluding almetal, llrender and
Objective-C++; expansion is subsequent maintenance, not coverage claimed here.

The public transition is `codex/maintenance-transition-20261129`; active BUILD
documents its actual HTTPS checkout before main promotion. Historical local-only
observations remain labeled in the transition report. Current package attended
GUI/skill checks and precise qualification evidence are retained in
[REVIEW_CORRECTIONS](../../maintenance/REVIEW_CORRECTIONS.md).

## Qualified review and artifact-only package

The owner accepted PR21 substantive changes at code-review level; all final
required hosted jobs pass. Qualified head is
`abaf8996997f04b0fcb3de0d34d9323888fde61b`; actual native PR checkout
`84d726ce6bad12b3c6a3fba6dae6dca8875932ea` has its identical full tree.
Native run 46308165659 compiles viewer/Metal/CPU targets, passes 78/78 ordinary
CTest entries and 149/149 initial analyzer TUs (9 inherited, 0 new, 0 failures).
Docs 267 / five Linux skips and workflow lint pass. Case-internal skips are not
counted from nonverbose CTest output. No GPU/runtime/performance claim is added.

Artifact-only run 46308174280 succeeds on the exact qualified head, with publication skipped.
Artifact 15333078506 contains 26.4.0.69666-alpha10 ZIP/checksum/provenance. ZIP SHA256
is `2364e1182d1bf99b089b1969e699310a3fada1d79b4e5f216a9e915a7677c403`.
Independent checksum/source/executable/import/346 ARM64/strict-signature/license
comparison passes without app launch. An optional builder-helper repeat cannot
access its original hosted license-source path locally; that failure is retained
without a substituted receipt. Hosted verification passes. Exact identities and
scope are recorded in REVIEW_CORRECTIONS and PR21.

PR21 is merged into the public transition at
`8b5ac17329b9eff65f4efa324da83b9dacecbe28`, whose tracked tree exactly equals the
qualified head. The requested PPD-683 issue-status/evidence follow-up changes
documentation only and preserves qualified viewer/tools/workflows/dependencies.
PPD-678–682 are verified for their focused corrections, with code-review owner
acceptance; this does not close broader product gates.

PR22 is closed unmerged after a sole-root-vcpkg diff actually selected native
validation and passed exact LLVM preflight. Its deliberately canceled duplicate
build is trigger proof only. Superseded canceled runs are not qualification.
Renderer-analysis expansion and current-package attended gates remain in WORK.

## Main promotion

The owner explicitly authorized merging corrected transition
`9cd0c904c5d3d3644daa70f3ae456fc26ee02556` into main. This promotion commit makes
main the canonical native checkout and manual-package default. It retains the
entire accepted fa12 viewer tree and qualified D implementation; changes from
9cd0 are onboarding, publication-default metadata, its assertion and current state.
[MAIN_PROMOTION](../../maintenance/MAIN_PROMOTION.md) records exact prior/source
identities, checks and the normal fast-forward command. Historic PR/package
sources above remain their actual identities, not builds of the promotion commit.

## Next actions

Continue selected maintenance from main. Native-renderer analysis expansion and
current-package attended GUI/skill gates remain explicit subsequent work; no broad
new performance or visual investigation is assigned by this promotion. Tags,
release publication and repository protection/settings changes still require
separate explicit owner authorization.

These results do not establish whole-product feature parity, prolonged stability,
representative performance or strict no-GL runtime qualification. Hosted build and
code-review evidence remain limited to the scope above. Requirements for
independent build/review evidence for a full release remain in the retained
[release gates](../VALIDATION.md), which remain open.
