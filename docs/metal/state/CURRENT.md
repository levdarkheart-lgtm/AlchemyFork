# Current maintenance state

**Native baseline:** `fa12e198ba992ebfbbf43f8577f51e214c0a61f6`

## Issue 29 — reusable issue workflow, 2026-11-30

[Task](../work/active/issue-29-issue-workflow.md) records the existing local skill,
its qualified integration with current main693c4f490d, and owner publication/merge/
closure authorization. Repository default routing now selects
[alchemy-issue-workflow](../../../.agents/skills/alchemy-issue-workflow/SKILL.md)
for actionable repairs/enhancements; explanation/status work remains read-only.
Standing post-acceptance issue update/push/PR authority is explicit; main merge
still requires scoped approval. Host installed copy and UI metadata match exactly.

Repo/host skill validators, YAML/implicit invocation, byte hashes,7independent
reasoned workflow cases and51file harness pass. No viewer/workflow/tool changes
are part of29. Owner explicitly directs both28/29 merges without waiting for CI;
no pending hosted job is represented as passed or protection setting changed.
[Issue29](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/29) and its linked
PR timeline retain final publication/merge execution. No new viewer test is needed.

## Issue 28 — merged and closed, 2026-11-30

[PR30](https://github.com/levdarkheart-lgtm/AlchemyFork/pull/30) is merged on main
`693c4f490dd6c755eaae5ea1b927a2a464370a17`; issue28 closed completed. Merge tree
equals reviewed4eed560a79; viewer source equals owner-tested0854/69697.708checks/
35scenarios and native app/bundle/symbols pass; actual owner login/travel accepts
13grants with0seed validation/HTTP/retry failures. Owner confirms normal Home
loading and logout/closed; CLI0processes. PPD689/713 verified. Failed69692 and
mixed-entry regression retained.716CI selection correction and267tool tests pass.
Hosted CI was not awaited by explicit owner direction; no release/privacy approval.
[Task](../work/active/issue-28-capability-map.md) retains remaining consumer limits.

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
