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
root owns build/CMake/docs and integration. No push/main merge/release authorized.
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
