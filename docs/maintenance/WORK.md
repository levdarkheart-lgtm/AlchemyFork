# Maintenance transition work
- [Issue 187 · Rezium Viewer](../metal/work/active/issue-187-rezium-viewer.md) · Merged in [PR 188](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/188). [Issue 189](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/189) updates [repository links](../metal/work/active/issue-189-repository.md) after the rename.
- [Issue 184 · Viewer statistics](../metal/work/active/issue-184-statistics.md) · PPD-876 · Owner approved integration and Alpha 32 after build 70334. Focused checks passed. See the ledger for remaining UI coverage.
- [Issue 175 · Guarded probe recovery](../metal/work/active/issue-175-guarded-probe-recovery.md) · Owner approved integration of build 70319. All 48 focused tests passed. Live recovery under load remains unverified.
- [Issue 177 · Camera-turn stutter](../metal/work/active/issue-177-impostor-yaw.md) · PPD-875 qualified on clean 084b4bd832 and f831b7789b. The fix preserves legitimate refreshes and removes artificial crossing bursts. See the [issue](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/177) for integration and Alpha receipts.
- [Issue171 — Tab merged; Alpha30 queued](../metal/work/active/issue-171-lightbox-tab.md): owner-directed [PR174](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/174) merged/pusheda5e0d361ed, local main synchronized. Combined3533b97c4f passes canonical build,117UI CTests/no skips,346ARM64/full-source/PNJ/SDK/ad-hoc signature and strict audit. PPD873 retains unreported interactive Tab verification. [Alpha30 run51208942088](https://github.com/levdarkheart-lgtm/ReziumViewer/actions/runs/51208942088) queued from immutable merge,26.4.0.70304-alpha30/Native Preview/publish=true; package/publication pending, no duplicate dispatch. Highlights PR173 is included. Docs CI passed; optional native CI queued; two prior broader GPU fixture failures stay documented. Owner viewer/profile preserved with existing log follow/startup gap.
[Issue167 — quality-based shadow correction](../metal/work/active/issue-167-avatar-sun-bands.md): owner accepts70281 visual fix; cleaned automaticHigh/Ultra70285/c4d2c7b523 preserves Low/Medium and custom bias overrides. GPU/95real-control/app/harness/strict gates pass; 4initial fixture failures and corrected stimulus retained. PPD871 scoped verified; [PR168](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/168) merged/pushed3c152964d2 under explicit owner approval; [Alpha29 run51055444023](https://github.com/levdarkheart-lgtm/ReziumViewer/actions/runs/51055444023) queued/publish=true with exact merge source. Package pending, no duplicate dispatch. Owner70281 quit normally. [Issue164 — PPD815 merged and closed](../metal/work/active/issue-164-cache-bounds.md): [PR165](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/165)/92075282a0 is on GitHub/local main with guard verified.128corrective checks,2cache CTests/native70271/app/tooling gates pass; owner directs815closure. Existing current viewer retained; no new release. No remaining source promotion action; reopen815on recurrence.
[Issue161 — six upstream correctness repairs](../metal/work/active/issue-161-upstream-six.md): [PR162](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/162) merged8af53cf14c; local/GitHub main synchronized. Owner-authorized [Alpha28 run50926548227](https://github.com/levdarkheart-lgtm/ReziumViewer/actions/runs/50926548227) started from immutable merge SHA/publish=true. Qualification unchanged; docs CI passes, native/release still pending. Do not redispatch; current viewer and live-feature evidence boundary retained.

[Issue157 — accepted upload Debug Setting](../metal/work/active/issue-157-scene-revisit.md): owner accepts70250/sourcefb26627e07 and authorizes main/push/release via [PR160](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/160). Default32/range1–64/live control retains all guards; no temporary recorder or hot-path settings reads.65budget cases/6,714assertions, actual setting/persistence checks and app/audit gates pass; watcher classification limitations remain recorded. Owner session confirms PNJ/default32 and safe Quit. Alpha27 uses immutable merge source/publish=true with existing SDK27.2 release pin; actual remote receipts are retained in Issue157. PPD864 remains independently open/unfixed.

[Issue155 — group/conference IM translation](../metal/work/active/issue-155-group-im-translation.md): local70220/source62dbd6af1c builds and passes6focused native/CPU suites plus ARM64/source/OpenHT/signature gates; PPD862/863 ready for owner. Same controls and retained promotion choices; group originals display live/raw sent history is preserved. Owner authorizes scoped PR/main push and Alpha25 release; [PR156](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/156) tracks promotion. Current viewer stays running; separate live IM acceptance remains unreported. [Issue153 — all Spatial interpolation scales](../metal/work/active/issue-153-spatial-interpolation.md): owner accepts70210/source5fffdd6088. [PR154](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/154) records authorized main/push after independent cleanup review and local qualification. Preserve accepted app/watch and prior SSR/UI/FPS behavior; broader issue67 stays open.

[Issue67 SDK27](../metal/work/active/issue-67-sdk27-investigation.md): owner-authorized local release/CI pin Xcode27.2/SDK>=27, packaged Mach-O SDK gate preserves runtime26.0. Actual SDK26.5 package rejects, SDK27.2 control passes. Same-code70187 proves478G encoded/submitted,453G+478R positive presentations/30s; callback deficit grows, no clean FPS/latency claim. Diagnostic run quit normally; normal PID13744/watcher13745 restored with diagnostics absent/interpolationOFF. 295tooling tests OK/1skip, harness/strict audit/package controls pass; PR151 pushed; owner authorizes scoped main merge, then performance review. Hosted checks/guarded merge pending; no release requested. Emoji150source3812829de2/build70198 preserved locally, final checks/owner test pending; exposure149unchanged. [Issue145](../metal/work/active/issue-145-ssr-grain.md): owner accepts retaining the optional four-ray SSR experiment and explicitly authorizes both changes merged to main, GitHub push and release. Accepted70187/sourceb74ec01698 remains running with log watch; defaultOFF/Persist0/menu/reference path retained. Twelve resolved same-view OFF/ON/OFF Frame Profiles give main-lighting fragment medians14.7251/12.0459/14.8093ms, about2.7ms/18% lower ON in this view; no FPS gain is inferred. Focused API/GPU, CPU, tooling and app/source/OpenHT gates pass; broader residual quality stays open under PPD858. [Issue146](../metal/work/active/issue-146-media-zoom.md): owner confirms Destinations fixed; scoped PR147 merged8a53faedec, exact media source/fixtures equal accepted70187. Combined source integration and immutable release dispatch are in progress. [Issue142](../metal/work/active/issue-142-shadow-preparation.md): owner accepts70173 CPU work and explicitly authorizes defaultON ProbeWalk/ShadowOverlap/LateJoin/LampDepth/UnshadowedProjector, removal of5Rendering entries, main merge/push and Alpha21 release. Cleaned70176/1163fae49b removes temporary142admission instrumentation; canonical build/29focused CPU/API+GPU/app/default/menu/preset and tooling gates pass; earlier full840/12baseline failures retained. Modes/presets retain quality/certificate/budget/reference guards. Owner uses preserved70173/all5ON/interpolationOFF with continuous log watch; never replace its app during build. [Issue141](../metal/work/active/issue-141-club-cpu.md): owner accepts70157 quick test and explicitly authorizes main merge, GitHub push and release. Promotion source matches tested665b390812 outside docs;21focused API+GPU/app gates pass, full838 retains12baseline failures/1skip. Five performance experiments/defaults and CPU foundation retained. Newer untested CPU preparation is local under Issue142, excluded from promotion. PR/main/release receipts pending; no raw evidence uploaded. [Issue139](../metal/work/active/issue-139-shadow-cpu.md): local70130/source eb904 passes build, six focused API/GPU suites, app/source/OpenHT gates. Owner club OFF/ON/OFF saved; actual worker offload reduces main CPU with modest elapsed benefit, live workload drift prevents firm FPS claim. DefaultOFF, no Step C or139publication. Full suite retains12baseline-classified failures. Viewer/watch closed cleanly; helper worktrees removed, branches retained. Probe137 mergedb7df viaPR138; main synchronized. [Issue137](../metal/work/active/issue-137-probe-direct-walk.md): implement owner-authorized local default-OFF certified probe walk; app70122/source233560 from main5dff passes canonical build/CPU/five focused API+GPU/render/cache/app gates. Test-only328920 fixes the positive control; preserve failed evidence. Autonomous matched Home OFF/ON/OFF yields24.1/27.6/23.8 sampled presentedFPS and22.43/17.18/23.24ms lighting,12resolvedprofiles and actualONPSO;2230/2309 direct admissions, no listed cert decline. Owner explicitly authorizes scoped PR/main merge and push with defaultOFF retained; broad visual/mode evidence stays limited. No release requested. [Issue67 accepted presentation statistics](../metal/work/active/issue-67-presentation-lock.md): owner accepts70131/runtime6b8f6cd457; PR136 merged4f27b7adad and local/GitHub main synchronized. [Alpha19 release run](https://github.com/levdarkheart-lgtm/ReziumViewer/actions/runs/49920308471) dispatched with immutable source4f27b7adad, tag26.4.0.70112-alpha19, publish=true; package/publication pending. Single FPS counts positive native real+generated presentations; visible mean/median/jitter use retained timestamps and UI-cadence summaries/history. Product source matches owner-tested6b; no new native callback work or control/pacing changes in timing follow-up. Canonical build/scoped CPU/API/GPU/app gates pass with2occluded onscreen fixture skips. PPD850 scoped verified; broader issue67 pacing/latency/mode work stays open. [Issue133](../metal/work/active/issue-133-ao-blur.md): owner accepts branchless AO and explicitly authorizes always-eligible production path, toggle removal, main merge and GitHub push. AO-only codex/issue-133-ao-blur retains e73 baseline, frozen exact196-case fixture, conservative guards and reference fallback; no shadow134/trial telemetry. Cleaned e230e8bb7c/app70116 passes canonical build, exact196-case plain/API/GPU, actual selector/reference and rendered SSAO gates plus app/signature/source/OpenHT checks. [PR135](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/135) merged eb06d3a985 to GitHub main with owner authorization; local main synchronized. Documentation CI passed; optional hosted native CI queued. No release requested. [Issue67 / merged PR132](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/132): main55ccac2add contains owner-accepted70105/productbada2a2240 exactly, defaultOFF interpolation/UI/diagnostic cleanup and usual FPS display. Broader67qualification remains open; no release/measured-gain claim. [Ledger](../metal/work/active/issue-67-presentation-lock.md) retains actual merge/checks and active log watch. [Issue125 — animated-texture Temporal](<../metal/work/active/issue-125-temporal-uv.md>): Owner accepts69969 pool-pan improvement atR0 and now explicitly requests poolOn/On/R0 with menu Off controls, interpolation retained/defaultOff, push and merge. Combined branch codex/pool-interpolation-integration preserves pool/issue123sharpening lineage and issue67callback repair. Shared motion/water/menu conflicts reviewed on both sides; combined source d683068476 is tracked in [PR126](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/126) for validation and promotion. Prior323093glass/CPU/package checks and one-view acceptance remain source-pinned in the ledger. Broad image/mode/reference/allocation/latency limits remain unproved; interpolation Quit-delay/settings anomalies remain recorded. Release publication is not requested. [Issue121 — accepted attachment recovery](../metal/work/active/issue-121-avatar-attachments.md): PPD837 verified in owner review69932/source55eac366f4; all formerly incomplete avatars load after two automatic activations, no manual reset. Canonical build,756CPU checks,287portable tests(one skip),346ARM64/source/OpenHT/signature gates pass. [PR122](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/122) merged12467fd890; local main synchronized. [Alpha17 release](https://github.com/levdarkheart-lgtm/ReziumViewer/actions/runs/49182765112) is in progress with publish=true and immutable source12467fd890; [ledger](../metal/work/active/release-alpha17-main-20261214.md) retains inputs/limits. Publication/package success pending. Initial delivery cause/child-only cases remain under466; no temporary diagnostics ship.

## Issue119 — owner-approved retention and main integration

[Task](../metal/work/active/issue-119-combined-experiments.md): owner explicitly says keep all three and merge to main (13December2026). Retain Half SSAO115, projector batching117 and coarse exposure119 with Full/scalar/full-meter references and current Full/OFF source defaults. Qualified69922/d3d37c6263, affected GPU/UI/static gates pass; confirmedpre-existing debug-negative mismatch remains documented. Prior combined review launched all3ON through explicit session controls; actual combined GPU activation/performance and full-scene colour certificate are not inferred. Owner acceptance is a retention/integration decision overriding earlier experimental no-merge/gate instructions. Viewerquitnormal; private logs/HUD reports retained. PR120 merged11f3fa518e; localmain is synchronized. Both complete histories/final projector screen retained; redundant115/117worktrees removed, verified69922app retained in119. Branch has no protection/appliedrules/requiredchecks; optionalnative CI is pending; documentation/tooling passed on mergedF8head. [Alpha16 release/local-session ledger](../metal/work/active/release-alpha16-main-20261213.md): owner now authorizes GitHub publication and keeps verified69922/PID50682 open with normal profile/no overrides and continuous actual-log review. PPD727 notes are refreshed; Alpha16 source90c50b0621/[run49134021586](https://github.com/levdarkheart-lgtm/ReziumViewer/actions/runs/49134021586) is accepted, with hosted completion separate.

## Current assignment — accepted native lighting integration

[Probe107](../metal/work/active/issue-107-ordinary-probe-traversal.md) preserves104+106, exact-output qualification and owner-confirmed19.1368→21.4039FPS (+11.85%) in one settled Standard scene. Owner explicitly approves main integration/push. Cleanupc21ebb901d removes experiment controls and retains the identical admitted ON behavior; final69899 passes build/static and7focused CTests/31cases/5,083,762assertions. PR109 mergesc06cc1b9ed; main/origin match and issues104/106/107 close. Receipt-only changes preserve the qualified owned source. Do not infer broad release performance or independent light-bound FPS gains.

[104](../metal/work/active/issue-104-behind-eye-lights.md)/PPD833 merged6347940e6f viaPR105; [106](../metal/work/active/issue-106-eye-crossing-bounds.md)/PPD835 accepted and mergedeea7777db4 viaPR108. Preserve private/Xcode evidence and all failed attempts. PPD836's PFFFT410 remains an external uncached-bootstrap failure. New renderer experiments must use the owner's declared acceptance classes; scope and measurements precede a new implementation. No release or unrelated repair is selected.

## Issue46 — Four-ray SSR execution qualification

[Qualification and reproduction](../metal/work/active/issue-46-ssr-four-ray-execution.md) retain the packaged fused, memoryless and bounded comparisons. The owner accepts native build 69872 and authorizes push, main merge and issue closure. The bounded split matches accepted PPD-628 four-ray output and saves 3.601 ms in the full replay. At matched fullscreen Home it saves 2.050 ms in the complete lighting command and 2.935 ms in mean presented frame interval. Build 69846 remains experimental evidence on its separate branch.

## Current assignment — Issue94 verified; publication authorized

[Task/evidence](../metal/work/active/issue-94-object-tab-divider.md), PPD825, branch `codex/issue-94-object-tab-divider` from mainff3aae2cdc. Candidate69871/bb0afef592 builds and passes3UI tests and app/source/decoder/signature/static gates; actual in-world tab transitions are correct and owner personally confirms “fixed”. Publication and closure are owner-authorized; [PR95](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/95)/GitHub94 record the final head/base-guarded merge receipt. No further repair or owner approval is required for this accepted scope. No release or unrelated PR93 integration is assigned.

Current: [Alpha15 release](../metal/work/active/release-alpha15-main-20261209.md) is owner-authorized for publication without monitoring. PPD-727 covers the notes refresh. [Alpha14 history](../metal/work/active/release-alpha14-main-20261207.md) retains the prior dispatch.
**Native baseline:** `fa12e198ba992ebfbbf43f8577f51e214c0a61f6`

## Issues61/86 — merged through PR87

[PR87](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/87) merged accepted69825/code70e as main12be5c9111; issues61/86 are closed. [Terrain](../metal/work/active/issue-86-terrain-shadow-readiness.md) and [HDR](../metal/work/active/issue-61-hdr-feature-compatibility.md) retain source,
checks, original rejection and live evidence. Native code matches the tested
candidate. Base/head/prospective tree and cleanup passed; guarded merge succeeded.
Keep800/#88precision,806/#89input and807/#90projector open;
external-display/sleep-wake/FPS gates are unrun. No release authorization.

## Issues75–82 — merged

[PR84](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/84) merges approved
bcf3 as7101b076af; all8issues closed. [Batch evidence](../metal/work/active/issues-75-82-review.md)
retains unchanged e698/candidate69811 code, checks and live limits. PPD783–792
owner-verified; separate782/774/482/83and parked43 remain. All75–82 issue bodies now contain the actual accepted completion/merge/checks,
with historical plans and unrun cells preserved. No release dispatched.

## Issue47 accepted — integration verified

[Issue47 ledger](../metal/work/active/issue-47-retire-abandoned-experiments.md)
retains owner-approved retirement, exact8817combined native/runtime/source proof,
accepted cache51/shadow52 and final PR/main integration. Main985contains the
accepted scope. No new retirement collection is required; NativeAA/GTAO, parked43 and unrelated asset leads remain separate.

## Issue49 — Investigating asset-download failures

[Task ledger](../metal/work/active/issue-49-asset-downloads.md) pins main47937802ee6a1d4c1ee5f79d49afb010a2ccd381. PPD774 separates inherited type probes from unclassified delivery failures. Source-confirmed PPD775 bake URL loss and PPD776 retained HTTP admission are locally repaired at243dc58b4dd9870a2dad646bdf8333fae877597c. Original actual-source75cases fail72assertions; fixed75cases/728assertions and existing fetch22cases/244checks pass, with independent review. Canonical Release/15CTest/app346ARM64/source/OpenHT/signature/strict-source checks pass (five internal HTTP cases explicitly skipped). Retained69797 has matching symbols and normal-profile logged-in/fullscreen evidence. Owner drives Club with byte0 log watch; no completed-run, verified Midday or performance claim. The owner explicitly accepts/authorizes publication and merge of PPD775/776 before resumed issue47. Remaining PPD774/495 stay open; this does not authorize merging issue47 itself. Another OpenHT packet decode failure is retained under existing PPD495 with input provenance unproved. No new renderer profile, cache reset or general403 retry is selected.

Issue46 accepted fixes are merged via PR48 as47937802ee, with successful final Release/core/Metal/full-pipeline/tooling/source/app checks. Main lighting defaults on; retained69844 selected it through its launcher. Earlier claims/failures and open renderer/tool/age leads remain in its task reports; paused Issue47 and parked Issue43 stay separate.

The owner-requested Alpha12 release is dispatched from exact47937802ee by run47313243600, publishtrue/channelAlchemy Native Preview. CLI accepts dispatch; no build/publication success is claimed or monitored, per owner direction. Personal graphics/environment preferences remain separate from release code.

## Issue34 — signal691

[Signal task](../metal/work/active/issue-34-signal-handler.md) resumes691 from main88560. Live ownership captured; clean69730/e562 passes4suites and app gates. Owner authorizes PR40 main merge/34closure; remaining311→41,697/719→42 stay open. No shipping debugging code; verify guarded merge and preserve accepted source.

## Issue38 — accepted and merged

[PR39](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/39) merged9fea as main88560; issue38 closed. Qualified69723/c349 indra tree unchanged, cleanup passes. Preserve610/311/691/697; [task](../metal/work/active/issue-38-aurora-sharpening.md).

## Owner-requested Alpha11 release

[Release ledger](../metal/work/active/release-alpha11-main-20261130.md) records the
main release request, metadata correction and immutable manual publish inputs.
Trigger one verified-owner workflow, retain its run URL/status and distinguish
accepted dispatch from completed package publication.

## Prior issue34 repairs

[PR37](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/37) merged terrain692,
CA690 and compiler724 asd0994ddb37. Clean7d2/69716 passes13native and267tool/
1optional skip; owner69733 accepts world travel. Temporary investigation code
is excluded.311/691/697 remain in34;725 owner-dismissed. [Task](../metal/work/active/issue-34-warning-diagnostics.md)
retains identities/failures. Cleanup workflow skilldc4 matches installed copy.

## Issue32 — owner-verified resolution-mode integration

[Task](../metal/work/active/issue-32-resolution-modes.md) isolates exact accepted
PPD693 pipeline/fallback text and CPU/GPU fixtures on current-main4e55 branch.
Integration13bc/69713 passes canonical build/app checks,16focused suites under
API/GPU validation and267tool tests/1skip. Owner69685all-mode acceptance remains
valid; no repeat manual run is requested.717wires the new CPU regression into
hosted selection while retaining seed coverage. Owner authorizes push/main merge/
closure; tracker/PR timeline retains execution without claiming pendingCI passed.
No unrelated experiment, settings change, release or private upload is included.

## Issue29 — default issue workflow

[Task](../metal/work/active/issue-29-issue-workflow.md) records qualified repository
skill/default routing and identical installed host copy. Separate issue29 branch
integrates current main693c4f490d; no native/workflow/tool change. Metadata/YAML,
harness and7reasoned decision cases pass. Owner explicitly approves push/merge/
closure and directs not to wait for CI. Tracker/PR timeline retains execution.

## Issue28 — published and merged

[PR30](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/30) merged the approved
branch4eed560a79 as main693c4f490d; issue28 auto-closed completed. Owner-tested69697/
source0854 viewer tree is unchanged.708actual-body checks/35scenarios and app/
symbol verification pass; real login/travel13grants/0seed errors plus owner normal
Home loading and logout acceptance verify689/713.716adds the previously omitted
CPU regression to hosted CI; local267tool tests/harness/actionlint pass. Hosted
CI not awaited by explicit owner direction; pending is not pass. Remaining
consumer/continuation records stay separate; raw evidence stays private.

## Issue25 — isolated hair-shadow correction

Owner authorizes an isolated branch, issue, publication and main merge.
[Task](../metal/work/active/issue-25-hair-shadow-flicker.md) owns the exact accepted
legacy receiver-normal guard and physical-GPU regression; only3indra paths change.
PPD-698/699owner acceptance is69693/sourceb6a2157df5; main-based027independently
builds/verifies and passes13GPU suites, retaining timeout/quiet rerun701. PR27
records final hosted status/main merge. Selector693 stays outside this scope.
Stable688–697allocations are retained compactly; no unrelated repair is claimed.
Underwater enhancement26 is tracked separately. No raw capture/release upload.

## Scope

Follow the owner's 2026-11-29 maintenance-transition request. Preserve native viewer
behavior, history, engineering evidence, unrelated worktrees and private data.
The transition review branch is public. The owner now authorizes focused review/CI
qualification, including artifact-only packaging. The owner subsequently explicitly authorizes merge into main. Milestone tags and release publication remain separate.

## Work

Historical transition checkpoints retain original observations.

| State | Work | Evidence / next boundary |
| --- | --- | --- |
| complete | Baseline/remote/worktree inspection | [Transition](TRANSITION.md); three annotated local tags (initial native 7f, updated native 045-r2, previous main), remote unchanged. |
| complete | Canonical docs and scoped instructions | Integrated, source map spot-reviewed; fresh onboarding corrections PPD-664/665 included. |
| complete | PPD-658 public dependency/build/CI repair | Initial fresh public build retained; current 9cdc 83 CTest/API+GPU and 149-TU gate pass; source 3bd523, build 69650 package/identities/signatures/dSYM pass. |
| complete | PPD-659 session checks and shared skills | Integrated 10 validated skills, 29 focused lifecycle/profile/log tests; no live viewer disturbed. |
| complete | Harness, issue index, quality baseline | 245 Python tests/1 skip pass; corrected 149-TU/9-finding production baseline+repeat pass; 51-file harness passes. |
| complete | Independent onboarding | Final no-context 9fae: 51-file harness/helps/doctor/19 focused tests/log fixtures pass; current native update does not change canonical workflow. |
| complete | Final review packet | Exact local refs/three tags, package source and guarded fast-forward plan; PPD-674/675 review corrections retained. |
| owner check | Current 69650 startup/visual acceptance | Existing owner viewer preserved; refreshed smoke not_run. Initial 69640 smoke is separately retained, not current-source proof. |
| owner approval | Remote promotion/CI activation | No push, tag upload, main update, workflow enablement or release publication performed. |

| complete | Work from owner-pushed fa12 | First parent fa12; entire viewer tree retained byte-for-byte; maintenance history integrated separately. Owner acceptance records for652/653/654 come from fa12. |

Clean build handoff: pushed source5c769640f8 produced Clean Review69659 from a fresh checkout/build directory, with fresh decoder and copied verified public third-party dependencies. App/DMG/package/source/ARM64/signatures/symbols and actual isolated login-wait/owned-close checks pass. See CURRENT and the private clean-viewer-5c769640f8-20261129 DELIVERY.json. No new viewer source change.

## Focused external-review corrections

PPD678–683 and PR21/22 qualification, source/package identities, checks, failures and remaining limits are preserved in [REVIEW_CORRECTIONS](REVIEW_CORRECTIONS.md). They do not establish whole-product acceptance or restart completed work.

## Accepted review follow-up

PR21/22 review history and exact evidence remain in [REVIEW_CORRECTIONS](REVIEW_CORRECTIONS.md).
| State | Follow-up | Concrete next action |
| --- | --- | --- |
| todo | Native-renderer static-analysis expansion | Inventory shipping almetal/llrender and Objective-C++ commands; pilot SDK parsing, triage findings and review an intentional scope/baseline extension beyond the initial 149-file gate. |
| todo | Current-package attended-skill qualification | Record actual window/fullscreen dimensions, live LEAP/login/teleport/profile/reconstruction gates and the applicable exact reference/candidate flow; retain current normal-UI-Quit evidence boundaries. |
These are subsequent scoped tasks, not a new broad performance or visual study.

## Main promotion
[MAIN_PROMOTION](MAIN_PROMOTION.md) retains accepted9cd0/fa12 identities and native onboarding/manual-package proofs. Historic packages retain their sources.

## Issue23 — accepted shutdown repair

[Issue23 ledger](../metal/work/active/issue-23-viewer-background-exit.md) retains owner69675 acceptance, merged1ef9 parent/child idempotent shutdown, failed69672, 452native checks/3CTests/267tools(1skip), app/decoder/signature/symbol proof. Normal helper drain4–5s versus prior16s is scoped evidence, not release latency. No further owner collection; unrelated release/tag publication remains separate.
## Next actions

Accepted issue51/52 scopes have no further repair collection. Build/test success does not establish feature parity or publication permission.
