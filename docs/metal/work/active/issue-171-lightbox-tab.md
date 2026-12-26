# Issue171 — Lightbox Tab traversal

Issue: https://github.com/levdarkheart-lgtm/ReziumViewer/issues/171. PPD873.
Baseline fetched origin/main ee1586cc0da7b6923556e6504ec311fee95cb066; isolated
branch codex/issue-171-lightbox-tab. Existing accepted main behavior is preserved;
the failed quit-policy candidate and unrelated sky investigation are excluded.

The owner reports Tab does not advance between numeric Lightbox inputs and asks
another agent to fix it. ALSettingRow::Params sets tab_stop=false to keep the
wrapper out of the focus order, but inherited LLUICtrl::canFocusChildren returns
the same flag. LLTabStopFilter consequently stops descending before reaching the
slider's editor or vector component editors. Relevant source matches original
pre-Metal822c6b4 and1eb44bb. This is source proof, not a new interactive run.

Owned paths: ALSettingRow header/implementation, existing row test source, this
ledger and PPD873/index registration. Root owns CURRENT/WORK integration. Keep
the correction in the existing row owner, preserving ordinary control policy,
value validation, commits, resets, hidden/disabled filtering and component rows.

Acceptance: meaningful production-row/query Tab and Shift-Tab regression with an
old-source failing control; existing affected UI tests; canonical doctor/build,
ARM64/app/signature checks; owner interactive confirmation remains separate.
No viewer launch/quit, UI operation, settings edit, commit, push, PR, merge or
release by this agent without root coordination. Current owner run97557 remains
under root's log watch and control.

Initial host: M1 Max MacBookPro18,2,64GiB, macOS27.3(26C62). New source tree and
owned build directory; canonical pinned dependencies reused by supported paths,
without copying a CMake cache or prior application objects. Baseline tests and
repair qualification follow below.

PPD872 and its exact existing Issue170 ledger are carried as registration-lineage
preservation from a80c4a5010941aee080c6f9e0bc82d678874f4be, with root authorization.
The initial harness rejected the missing872 gap before this preservation. Its
paused/unresolved status and absence of coat product changes remain explicit.

## Prepared production-path regression

Two new cases in existing alsettingrow_test.cpp instantiate real production UI
controls. The query checks scalar/component inputs, hidden/disabled rows, hidden
section ancestry, wrapper exclusion and unchanged ordinary non-stop controls.
The keyboard case routes Tab and Shift-Tab through LLPanel, crosses row boundaries
and types a replacement through LLLineEditor before checking one committed write.
No product change is present in this first local commit; executable old/new proof
is the integrator's next action.

Doctor exits0 on the stated host. Fresh canonical configure used tests mode,
channel Alchemy Lightbox Tab Review, own build-Darwin-ninja-os-arm64-lightbox-tab,
pinned public dependencies and six jobs. It reached145/169 packages, rebuilding
uncached media/font dependencies despite this being a UI-only target. Root then
authorizes stopping that redundant preparation and reusing its existing owned
canonical build tree for focused red/green and final app verification. Exact
CMake PID99652/cwd and all five members of owned process group99638 were guarded
before one SIGINT; command exits130. No viewer or unrelated process is signaled.
Partial logs/cancellation receipt remain private under
issue-171-lightbox-tab-20261222. No fresh configure/build pass is claimed.

Initial harness failure from the absent872 record/next-ID marker was corrected
by preserving its existing registration lineage and advancing next-ID to874.
Issue-index generation,51-file harness and git diff --check pass. No CPU test,
full-app build, runtime acceptance, publication or scene repair is claimed here.

## Executed failing controls and corrected focus policy

Root preserves the failed Issue23 branch at2b4639985c and its prior review apps,
then reuses its own canonical build in place on codex/issue-171-review-build,
created from fetched main ee1586cc0d. No other worktree/cache is copied; current
owner Alpha29/PID97557 and personal settings remain untouched. Tests-only commit
19d6794feb is cherry-picked as e6ade06b18. Doctor/configure/llui_tests build exit0.
`tools/metal/build.sh test -R '^llui_tests/alsettingrow_test$' exits8 against the
old row: both new cases fail, including all three queried numeric editors.

The first proposed child-traversal override is not sufficient: its query passes,
but real Tab handling exits8 because findRootMostFocusRoot also stops at the
non-tab-stop row. The private partial patch and failed log are retained. It is
removed. No shared focus function or header override is changed in the repair.

The final correction sets the existing row's default tab_stop=true. Both upward
focus-root discovery and downward child traversal now work. The existing query's
leaves filter excludes the wrapper when its eligible children are present; no
extra wrapper stop is introduced. Ordinary non-stop controls, hidden/disabled
rows and hidden sections retain their policy. Typed numeric input commits once.
Final focused test exits0; all117 existing llui_tests CTest entries pass in108.04s,
with no skipped test entries. Canonical full-app build/qualification follows;
owner interactive acceptance and publication remain pending.

Commands use tests mode, channel Alchemy Lightbox Review, six jobs, root-owned
build-Darwin-ninja-os-arm64-upstream-review and supported pinned dependencies at
issue-157-production-20261221/deps. Exact commands/results and failure logs remain
private under issue-171-lightbox-tab-20261222/integration. This is a UI repair;
no renderer, grading, exposure, quit-policy or normal-profile behavior is changed.

## Qualified local review app

Application source4abc9a1b0aaedbcab722a73b32cb9c0f17b372e1,26.4.0.70293,
Alchemy Lightbox Review. Canonical full configure/build exits0. Independent named
private app copy passes verify_app (346 ARM64/0invalid), verify_release with exact
source/PNJ receipt/compiled SDK27.3/deployment26.0, and deep strict codesign.
Signature is ad-hoc, not Developer ID/notarized; spctl exits3/rejected. No security
policy is modified. Strict graphics source audit:3678files,0blocking/0scan errors.
No renderer/shader change or GPU/visual/performance qualification is claimed.

Canonical `tools/metal/build.sh build --target symbols` exits0:346binaries,
8debug files. Matching main/dSYM UUID9913BECC-BE83-327C-BC0C-C5B66E294FBB and
app executableSHA256879089fef92e0681b54058571c5e450f2e8f11cbac361e3905f19e0432b2cd57
are retained with metallib/dSYM hashes in private review-receipt.json. Debug symbols
are copied beside the source-pinned review app. Initial verifier alpha0 syntax
rejection and private helper's wrong beside-app symbol lookup are preserved;
positive alpha1 verifier-only syntax and the canonical symbols target resolve
them without changing the app. No Git tag/release is created by those checks.

Final merge-scope product diff is only the existing row default and meaningful
production-control regression tests. Other new files preserve PPD872 registration
lineage and this task's evidence; no coat/shader/quit product change is included.
Owner interactive Tab acceptance remains pending. Ready for owner, local only;
no app launch, source push, PR, merge or release. Current Alpha29 session97557
continues under read-only log watch, with startup live-monitoring gap and actual
content/region/animation/voice warnings retained; no whole-session clean claim.

## Owner-directed main promotion and release — 23 December 2026

Owner explicitly instructs merge Tab, push GitHub and kick off a release. This
supersedes the earlier keep-on-branch instruction and grants this scope's merge,
push and publication authority. No separate interactive Tab success was reported;
record the owner's integration decision without inventing a live test.

Promotion branch codex/issue-171-main-promotion starts from current fetched main
d7f74850b8062c63cdd84088841c78907bedf7d8 in the root-owned reusable build worktree.
Qualified Tab branchc06e90597e and both named Tab70293/Highlights70296 app copies
remain preserved. Only alsettingrow.cpp and its test are copied byte-for-byte
from qualified4abc9a1b0a. Current accepted Highlights and all main behavior stay
included; no shadow, exposure, shared environment or personal settings change.
Product diff is the row-local default plus real focus/query/commit regressions;
no temporary child-only experiment or logging/helper ships. Combined canonical
build, complete affected UI CTests and app/source/decoder checks follow. Release
will use the merged immutable main SHA and a fresh alpha number after querying
existing runs/releases/tags. Do not duplicate a dispatch or claim publication
completion from a queued run.

## Combined main candidate qualification

Application source3533b97c4fa0c309552b6bb913ec145adf1bf131, version26.4.0.70302,
retains the qualified two Tab files byte-for-byte from4abc9a1b0a and every other
indra/tools input from maind7f74850b8. Canonical doctor/configure/full native
build exit0; all117 llui CTest entries pass in77.21s with no skips. This includes
actual query/Tab/Shift-Tab/component visibility and one numeric edit commit.
Strict owned-graphics audit passes3678files/0blocking/0scan errors. Linker reports
existing duplicate-library warnings, retained in the private build log.

New app passes346ARM64/0invalid, exact full source SHA, sole PNJ receipt,
SDK27.3/deployment26.0/imports and deep strict ad-hoc signature checks. Executable
SHA689a20d136b0567151c0a2336f1116623b0b2d0a851634eb7025537a91e6e2cd;
metallibd983d7df9ff717ac6c8fafaa6063092918aea9ed2b0e009db52f17dfebd35d50
matches accepted Highlights. Initial abbreviated-SHA verifier argument is rejected
before app inspection; the corrected full-SHA run passes, both receipts retained.
The alpha30 verifier syntax creates no release/tag. No fresh owner viewer run,
interactive acceptance, GPU performance or all-product test pass is claimed.
Known unrelated broader GPU fixture failures stay in Issue172. No temporary
instrumentation/helper or shared focus-policy change is included. Later receipt
edits are documentation only. Owner explicitly directs push/merge/release despite
no separately reported live Tab result; PPD873 retains that verification boundary.

Latest published release is Alpha29, and recent manual release runs are all
complete; alpha30 tag is absent. Next release is Alpha30/Alchemy Native Preview,
publish=true, dispatched once after the exact approved main merge. GitHub plugin
supports PR operations but lacks manual dispatch; the configured gh CLI actor is
independently verified as levdarkheart-lgtm for that authorized workflow action.

## Main merge and Alpha30 dispatch completed

Owner-authorized [PR174](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/174) merges exact headaa38933a4e4e63dd6e2a4253a9bab1b889031912
into unchanged based7f74850b8 as a5e0d361edfd88a826139146518ca54bc15970af.
The expected-head guard was used. Prospectivef4807b9a0f and final merge trees equal
reviewed head39441e4a691648073b0350c2c8bbb0328e52261f. Final cleanup retains
only the two qualified Tab product/test files plus task/registration receipts.
Local main fast-forwards and all indra/tools inputs equal qualified3533b97c4f;
Tab files also equal the original qualified4abc9a1b0a. The accepted Highlights
shader remains included. Main is unprotected, required contexts empty, applied
rulesets empty. At merge docsCI was running and optional nativeCI queued; docsCI
51208590343 subsequently passes, nativeCI51208590346 remains queued. No pending
check is called passed and no required protection is bypassed. Issue171 closes
for the shipped scope; PPD873 retains unreported owner interactive verification.

One explicitly owner-authorized manual release dispatch succeeds at00:31:04UTC:
[Alpha30 run51208942088](https://github.com/levdarkheart-lgtm/ReziumViewer/actions/runs/51208942088), status queued. Inputs: immutable
source_ref=a5e0d361edfd88a826139146518ca54bc15970af, alpha_number=30,
release_tag=26.4.0.70304-alpha30, channel=Alchemy Native Preview, publish=true;
workflow refmain resolves to the same SHA. CLI actor is levdarkheart-lgtm. Existing
Alpha29 is published; prior manual runs were complete and no alpha30 tag existed.
No duplicate dispatch. Package/build/signing/publication success is not claimed
from queueing; the workflow will validate and publish on success. Private dispatch
and build/source receipts remain local. This receipt commit changes docs only;
the release's source stays pinned to the merge. Current owner viewer and profile
remain untouched, with the existing actual-log watcher and retained startup gap.
