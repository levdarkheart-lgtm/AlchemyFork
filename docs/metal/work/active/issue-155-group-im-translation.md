# Issue155 — native translation for group and conference IMs

## Scope and baseline — 20 December 2026

Owner requests the same per-chat incoming/outgoing Apple Translation controls
in multi-person conference/ad-hoc and actual group IM, including continuity when
a direct chat is expanded with another participant. Existing P2P-only scope
explicitly excludes these modes; extending it is an enhancement. Preserve
on-device processing, originals/logging, sender identity, notifications, protected
message bytes, installed-model readiness, cancellation and send restrictions.
Do not send test IMs to other people or alter the owner's current session.

GitHub155 filed before substantive implementation. Integration branch
codex/issue-155-group-im-translation starts currentorigin/main
386bd16f3c8e995e2d4414f15e98534b86507f5d, retaining accepted70210/product5fff and
permanentSSR/UI/FPS behavior. Separate core/tests worktrees own exclusive paths;
root owns build/CMake/docs and integration. At intake, push/main merge/release were not authorized.
The prior issue140analysis branch and all unaccepted experiments remain separate.

## Necessary lifecycle defects registered before repair

PPD862 records floater reuse before existing-conference deduplication. PPD863
records pending translation row identity invalidated by server-history reindexing.
Source confirmation is distinct from live owner reproduction or verification.
Core retains normal session transport and adds safe group-native behavior.

## Validation and handoff boundary

Use actual-source CPU fixtures for group/multiple-sender routing, default-off
controls, direct-to-conference choices, server echo, session-ID/language changes,
close/cancel/reentrancy and history merging. Run existing protection/bridge/handle
checks and canonical native build/app/source/decoder/signature checks. Prepare
named review app without replacing accepted viewer; owner tests real conference
and group messages. Tests/build alone do not claim delivery/owner acceptance.

## Integrated implementation and CPU review

Local core5459c2bbf9 is integrated as6c08a41610; tests52f1dcefb7 as a826f91864.
One existing settings owner/button now serves P2P, GROUP and ADHOC. Promotion
retains language choices while retiring requests/old initialization text. Existing
conference dedup occurs before floater rekey; exact live message tokens survive
history reindexing. Outgoing group/conference originals are live display metadata
only: raw sent text remains the transcript/server-history/notification body.
There is no synthetic second server echo, additional unread event or network
translation provider. Incoming source is detected independently per message.
Native-selected sends fail closed during model/readiness/restriction changes;
unrestricted ordinary initialization queuing retains its original behavior.

Independent production review found and corrected candidate-only post-signal
borrowed argument access, ordinary null-model/RLVa factoring, and stale cancelling
status; toolbar kind changes are cached rather than reconfigured each draw.
Focused actual-source C++23 ASan/UBSan fixtures pass135session +173send/echo
checks against integrated production bytes. Out-of-order senders, disturbed
scroll restoration, language/session/close changes, promotion, model replacement,
raw transcripts, fragment echo metadata and pending reply limits are covered.
Baseline386bd compiles but rejects group initialization (19failures); its echo
control fails expected feature assertions and the synthetic borrowed-argument
lifetime contract. This last ASan control is not a traced reachable baseline
viewer defect; normal receive owns stack arguments and voice/system uses static
null sender data. Preserve it as defensive contract evidence, not runtime proof.

XML parses; strict owned-graphics audit and harness pass. Initial harness run
failed only because the new PPD records preceded the next-defect-id update;
next ID is now864. Doctor succeeds on M1Max/macOS27.3/Xcode27.3, retaining existing
Swift deprecation warnings for isLowPower/isRemovable. Canonical tests-mode dependency preparation started normally but was deliberately
stopped (exit143) before compiling the viewer, after confirming all46manifest,
registry, triplet/toolchain and overlay inputs match accepted70210. The interrupted
installed tree/log is retained. The isolated build now reuses an APFS clone of
that accepted installed public vcpkg cache with AL_VCPKG_INSTALL=OFF; its212status
records are byte-identical. This is cache reuse, not fresh bootstrap evidence.
The separately pinned OpenHTJ2K receipt gate remains active. No old CMake cache
or application objects are copied. Canonical build, CTests, app/source/decoder/
signature checks and owner chat test remain.
Current installed Native Preview owner session is left untouched; no IM sent.
Private evidence: ~/.codex/private/alchemy/issue-155-group-im-translation-20261220.

The actual LLIMMgr::addSession fixture extension is integrated fromdfcbbf8828
as7dadcdcfb4. It adds25checks for dedup isolation, genuinely new conference
immediate binding/translated-only init queue and synchronous observer replacement
or destruction. The isolated manager-body baseline386bd compiles and fails5
expected assertions. Current source passes135session checks plus173echo checks.
CMake regenerates this source when either floater or model/manager source changes.

## Review build70220 — source62dbd6af1c

Canonical configure succeeds in tests mode using the accepted dependency cache;
canonical build targets alchemy-bin, native translation policy/echo/session/bridge
and newview_tests finish exit0. All application objects are newly compiled from
this worktree. The initial Codex-child build was CPU-throttled; two controlled
scheduling resumptions retained completed objects in the same build tree. Final
one-shot launch job used the same build.sh command,8jobs and ordinary app resource
class, and exited0. The private launch service was removed afterward. No global
scheduler, app setting or owner's viewer process was changed.

`build.sh test -R '^(newview/native_im_translation_(policy|bridge|live|echo|session)|newview_tests/alnativeimtranslationhandle_test)$' --parallel 1 -V`
passes6/6 in38.60s:716policy checks,342bridge checks,342live checks,
14real weak-handle assertions/2cases,173actualsend/echo and135actualsession/
manager checks. Installed on-device English/Spanish/Japanese translations and
source detection succeed without downloads, accounts or real IM recipients.
This is targeted coverage, not an execution of all877registered tests.

`verify_release.py` validates embedded source62dbd6af1c, SDK27.3/deployment26.0,
owned native imports, compiled feature identity and actual OpenHTJ2K archive/
license receipt. Its alpha1 argument is a local format check, not a created tag
or release. `codesign --verify --deep --strict` passes; display proves ad-hoc
signature/TeamIdentifier absent, not DeveloperID/notarization. Local spctl exits3
(rejected); no distribution/Gatekeeper acceptance claim. Main Mach-O UUID is
retained privately; no dSYM was generated. Built-in metallib SHA256
677927b0c4c6043115fabf1e5c6e6cec2a67f0b11477cea00922c8eef6995ead
is byte-identical to accepted70210. Executable SHA256:
f7e6a74bdf9871dbf25e0a9da72e85e769d4e182cffa15ae2cc2aecdde63542b.
`verify_app.sh` passes:346Mach-O files checked,0non-ARM64 slices. This completes the targeted static app checks; runtime and public distribution gates remain separate.

App: build-Darwin-ninja-os-arm64-group-translation/newview/Release/Alchemy Group
Translation Review.app. Owner explicitly keeps the installed Native Preview
running; candidate is not launched and no live conversation/profile change is
claimed. Next owner check: open the candidate after closing the current viewer,
confirm Send in/Receive in choices in a conference, add a person to a translated
direct IM and check both senders' incoming annotations. Fresh real group IM and
history/pending-close behavior remain owner acceptance boundaries. Group outgoing
originals display live; persisted transcript history retains raw sent text.
At the review-build handoff, no code push, PR, main merge, release or private-evidence upload had been authorized.

Final metadata validation initially reported the derived compact index stale after
the PPD next-action/status update. Canonical issue_index.py regenerated its646
unresolved records; only the two issue155records are retained as changed bytes.
This was a documentation/index mismatch, not a source/test failure.

## Owner-authorized publication — 21 December 2026

Owner explicitly requests "merge to main and push, kick off release" for this
scope. This authorizes branch/PR/main promotion and Alpha25 workflow publication;
no additional real-conversation runtime result was reported. Keep PPD862/863
ready_for_owner rather than inventing observed group/history acceptance.
Independent final cleanup review of0bb3db53cb against main386bd16f3c finds no
temporary instrumentation, abandoned paths, generated artifacts or raw private
evidence; source/tests/CMake/XML equal qualified70220/source62dbd6af1c.

Alpha24 release source67e090f331 differs from main386 only in release notes, so
its accepted product lineage is retained. Alpha25 notes correct the stale Alpha22
notes on main, describe group/conference translation, and retain current Spatial
interpolation/support controls and automatic four-ray SSR behavior. No product
code changes after qualification. Main has no required branch status checks at
this preflight; verify exact PR head/base, rules and check state immediately before
merge. Recalculate release revision from the exact merged SHA; dispatch the active
manual workflow with channel Alchemy Native Preview, alpha25 and publish=true.
[PR156](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/156) tracks this
promotion; its base is unchanged386bd16f3c. No branch protection or rulesets
require remote checks at preflight. Recheck exact head/base and CI before merge.
The issue records actual main/release receipts after dispatch. Runtime group/
history confirmation remains pending; no new viewer run is needed for publication.

Publication preflight occurred2026-12-21 UTC; the earlier publication-preparation
commit used the prior implementation date in its authorization annotation. This
entry and the PPD fields correct that date without changing qualified code.
