# Current maintenance state
- [Issue 187 · Rezium Viewer](../work/active/issue-187-rezium-viewer.md) · Merged in [PR 188](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/188). [Issue 189](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/189) updates [repository links](../work/active/issue-189-repository.md) after the rename.
- [Issue 184 · Viewer statistics](../work/active/issue-184-statistics.md) · PPD-876 · Owner approved integration and Alpha 32 after build 70334. Focused checks passed. See the ledger for remaining UI coverage.
- [Issue 175 · Guarded probe recovery](../work/active/issue-175-guarded-probe-recovery.md) · Owner approved integration of build 70319. All 48 focused tests passed. Live recovery under load remains unverified.
- [Issue 177 · Camera-turn stutter](../work/active/issue-177-impostor-yaw.md) · PPD-875 qualified on clean 084b4bd832 and f831b7789b. The fix preserves legitimate refreshes and removes artificial crossing bursts. See the [issue](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/177) for integration and Alpha receipts.
- [Issue171 — Tab merged; Alpha30 queued](../work/active/issue-171-lightbox-tab.md): owner-directed [PR174](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/174) merged/pusheda5e0d361ed, local main synchronized. Combined3533b97c4f passes canonical build,117UI CTests/no skips,346ARM64/full-source/PNJ/SDK/ad-hoc signature and strict audit. PPD873 retains unreported interactive Tab verification. [Alpha30 run51208942088](https://github.com/levdarkheart-lgtm/ReziumViewer/actions/runs/51208942088) queued from immutable merge,26.4.0.70304-alpha30/Native Preview/publish=true; package/publication pending, no duplicate dispatch. Highlights PR173 is included. Docs CI passed; optional native CI queued; two prior broader GPU fixture failures stay documented. Owner viewer/profile preserved with existing log follow/startup gap.
[Issue167 — High/Ultra avatar shadow correction](../work/active/issue-167-avatar-sun-bands.md): owner accepts70281ON and requests automaticHigh/Ultra with originalLow/Medium. Cleaned70285/c4d2c7b523 passes534339receiver/664544deferred/95real-control/CPU/app/strict gates; experiment/cost/export helpers removed. PPD871 scoped verified; [PR168](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/168) merged/pushed3c152964d2, local/main synchronized. Owner-authorized [Alpha29](https://github.com/levdarkheart-lgtm/ReziumViewer/actions/runs/51055444023) queued from immutable merge/publish=true; package pending. Optional nativeCI pending, docsCI passed. Owner70281 quit normally; quantitative cost/pixel attribution unproved. [Issue164 — PPD815 closed production repair](../work/active/issue-164-cache-bounds.md): [PR165](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/165) merged/pushed92075282a0; local/GitHub main synchronized, guard verified in fetched main. Qualified70271/de9b5c9ebd passes exact old-release failure,128ASan/UBSan checks,2cache CTests, native/311tools1skip/harness/strict/app346ARM64/source/PNJ/signature gates. PPD815 closed by explicit owner instruction; fresh owner live retest not asserted. Optional hosted checks pending at merge; no new release requested. Current old70267 remains untouched with existing read-only watch.
[Issue161 — six upstream correctness repairs](../work/active/issue-161-upstream-six.md): owner-authorized [PR162](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/162) merged8af53cf14c; local/GitHub main synchronized. Inputs equal qualified70264/source5e09d9ade6 (113CPU CTests/311tools1skip/sanitizer/app gates). [Alpha28 run50926548227](https://github.com/levdarkheart-lgtm/ReziumViewer/actions/runs/50926548227) in progress from immutable8af53cf14c, publish=true, expected26.4.0.70267-alpha28/Xcode27.2. Docs CI passes; optional native CI pending. No duplicate dispatch; package/publication and live PPD865–870 owner results remain unproved. Current viewer untouched.

[Issue157 — accepted upload tuning](../research/issue-157-upload-setting-20261221.md): owner accepts70250/sourcefb26627e07 and explicitly authorizes scoped main merge, GitHub push and release. [PR160](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/160) promotes persistent RenderMetalTextureUploadsPerFrame, default32/range1–64/live, without hot-path settings reads or temporary probes. Canonical build,65budget cases/6,714assertions, actual setting/clamp/persistence checks and app/audit gates pass; later changes are documentation only. Watcher classification limitations remain recorded. Owner review session confirms actual PNJ/default32; safe Quit/noERROR/FATAL retained. Release routing is Alpha27 from the immutable merge SHA, publish=true, with existing Xcode27.2 pin; actual merge/run receipts are recorded in [Issue157](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/157). PPD864 stays independently open/unfixed. [Ledger](../work/active/issue-157-scene-revisit.md).

[Issue155 — group/conference IM translation](../work/active/issue-155-group-im-translation.md): local70220/source62dbd6af1c builds and passes6focused native/CPU suites plus ARM64/source/OpenHT/signature gates; PPD862/863 ready for owner. Same controls and retained promotion choices; group originals display live/raw sent history is preserved. Owner authorizes scoped PR/main push and Alpha25 release; [PR156](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/156) tracks promotion. Current viewer stays running; separate live IM acceptance remains unreported. [Issue153 — all Spatial interpolation scales](../work/active/issue-153-spatial-interpolation.md): owner accepts70210/source5fffdd6088 and explicitly authorizes main/push. [PR154](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/154) records this scoped promotion; all4CPU/6API+GPU, tooling and app gates pass. Product source equals the accepted app; interpolation remains experimental/defaultOFF. Accepted viewer and continuous log watch retained. Broader issue67 stays open; no new release requested.

[Issue67 SDK27](../work/active/issue-67-sdk27-investigation.md): owner-authorized local release/CI pin Xcode27.2/SDK>=27, packaged Mach-O SDK gate preserves runtime26.0. Actual SDK26.5 package rejects, SDK27.2 control passes. Same-code70187 proves478G encoded/submitted,453G+478R positive presentations/30s; callback deficit grows, no clean FPS/latency claim. Diagnostic run quit normally; normal PID13744/watcher13745 restored with diagnostics absent/interpolationOFF. 295tooling tests OK/1skip, harness/strict audit/package controls pass; PR151 pushed; owner authorizes scoped main merge, then performance review. Hosted checks/guarded merge pending; no release requested. Emoji150source3812829de2/build70198 preserved locally, final checks/owner test pending; exposure149unchanged. [Issue145](../work/active/issue-145-ssr-grain.md): owner accepts retaining the optional four-ray SSR experiment and explicitly authorizes both changes merged to main, GitHub push and release. Accepted70187/sourceb74ec01698 remains running with log watch; defaultOFF/Persist0/menu/reference path retained. Twelve resolved same-view OFF/ON/OFF Frame Profiles give main-lighting fragment medians14.7251/12.0459/14.8093ms, about2.7ms/18% lower ON in this view; no FPS gain is inferred. Focused API/GPU, CPU, tooling and app/source/OpenHT gates pass; broader residual quality stays open under PPD858. [Issue146](../work/active/issue-146-media-zoom.md): owner confirms Destinations fixed; scoped PR147 merged8a53faedec, exact media source/fixtures equal accepted70187. Combined source integration and immutable release dispatch are in progress. [Issue142](../work/active/issue-142-shadow-preparation.md): owner accepts70173 CPU work and explicitly authorizes defaultON ProbeWalk/ShadowOverlap/LateJoin/LampDepth/UnshadowedProjector, removal of5Rendering entries, main merge/push and Alpha21 release. Cleaned70176/1163fae49b removes temporary142admission instrumentation; canonical build/29focused CPU/API+GPU/app/default/menu/preset and tooling gates pass; earlier full840/12baseline failures retained. Modes/presets retain quality/certificate/budget/reference guards. Owner uses preserved70173/all5ON/interpolationOFF with continuous log watch; never replace its app during build. [Issue141](../work/active/issue-141-club-cpu.md): owner accepts70157 quick test and explicitly authorizes main merge, GitHub push and release. Promotion source matches tested665b390812 outside docs;21focused API+GPU/app gates pass, full838 retains12baseline failures/1skip. Five performance experiments/defaults and CPU foundation retained. Newer untested CPU preparation is local under Issue142, excluded from promotion. PR/main/release receipts pending; no raw evidence uploaded. [Issue139](../work/active/issue-139-shadow-cpu.md): local review70130/source eb904dc62f builds and passes six focused API/GPU suites (41 cases,15855 assertions), ARM64/source/OpenHT/signature gates. Owner club OFF/ON/OFF confirms worker offload: shadow owner CPU35.94/24.58/31.70ms and wall36.02/30.49/31.77ms; FPS15/17/16 remains provisional because workload drifts. DefaultOFF retained. Full standard suite remains819pass/12baseline-classified failures/1skip. Viewer quit normally with byte-zero review; private comparison and full counts retained. Probe137 mergedb7df/PR138; main synchronized. No139push/PR/merge/release/Step C; helper worktrees removed. [Issue137](../work/active/issue-137-probe-direct-walk.md): local default-OFF certified probe-walk experiment from main5dff, app70122/source233560. Canonical build, CPU, all five focused API/GPU/render/cache suites and app/source/decoder/signature gates pass; failed fixture receipts remain. Test-only328920 corrects the SSR signal control without changing the app. Owner-authorized autonomous Home OFF/ON/OFF gives24.1/27.6/23.8 sampled presentedFPS and22.43/17.18/23.24ms lighting medians; all12profiles resolve and actual specializedONPSO is witnessed. Admission2230/2309, no listed certificate decline. Camera/settings match; owner visual/motion acceptance remains pending. Both sessions quit normally with private byte-zero review. Owner now explicitly approves scoped PR/main merge and push, retaining defaultOFF; no release requested. [Issue67 accepted presentation statistics](../work/active/issue-67-presentation-lock.md): owner accepts70131/runtime6b8f6cd457; PR136 merged4f27b7adad and local/GitHub main synchronized. [Alpha19 release run](https://github.com/levdarkheart-lgtm/ReziumViewer/actions/runs/49920308471) dispatched with immutable source4f27b7adad, tag26.4.0.70112-alpha19, publish=true; package/publication pending. Single FPS counts positive native real+generated presentations; visible mean/median/jitter use retained timestamps and UI-cadence summaries/history. Product source matches owner-tested6b; no new native callback work or control/pacing changes in timing follow-up. Canonical build/scoped CPU/API/GPU/app gates pass with2occluded onscreen fixture skips. PPD850 scoped verified; broader issue67 pacing/latency/mode work stays open. [Issue133](../work/active/issue-133-ao-blur.md): owner accepts branchless AO and explicitly authorizes always-eligible production path, toggle removal, main merge and GitHub push. AO-only codex/issue-133-ao-blur retains e73 baseline, frozen exact196-case fixture, conservative guards and reference fallback; no shadow134/trial telemetry. Cleaned e230e8bb7c/app70116 passes canonical build, exact196-case plain/API/GPU, actual selector/reference and rendered SSAO gates plus app/signature/source/OpenHT checks. [PR135](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/135) merged eb06d3a985 to GitHub main with owner authorization; local main synchronized. Documentation CI passed; optional hosted native CI queued. No release requested. [Issue67 / merged PR132](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/132): owner-accepted70105/productbada2a2240 is on main55ccac2add, with exact application/tools equality verified. Interpolation defaultsOFF; accepted translucent UI/name/toolbar fixes, usual FPS display and diagnostic cleanup are retained,70099 metrics excluded. PPD851/852/854 scoped verified; broader842/850/mode/allocation/cadence/latency remain open. Hosted docs passed/native CI queued at merge; no release or measured-gain claim. Owner viewer remains running with log watch. [Ledger](../work/active/issue-67-presentation-lock.md) and [audit](../work/active/issue-67-hot-path-audit.md) retain source/check/failure history. [Issue125 — animated-texture Temporal](<../work/active/issue-125-temporal-uv.md>): Owner accepts69969 pool-pan improvement atR0 and now explicitly requests poolOn/On/R0 with menu Off controls, interpolation retained/defaultOff, push and merge. Combined branch codex/pool-interpolation-integration preserves pool/issue123sharpening lineage and issue67callback repair. Shared motion/water/menu conflicts reviewed on both sides; combined source d683068476 is tracked in [PR126](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/126) for validation and promotion. Prior323093glass/CPU/package checks and one-view acceptance remain source-pinned in the ledger. Broad image/mode/reference/allocation/latency limits remain unproved; interpolation Quit-delay/settings anomalies remain recorded. Release publication is not requested. [Issue121 — accepted attachment recovery](../work/active/issue-121-avatar-attachments.md): PPD837 verified in owner review69932/source55eac366f4; all formerly incomplete avatars load after two automatic activations, no manual reset. Canonical build,756CPU checks,287portable tests(one skip),346ARM64/source/OpenHT/signature gates pass. [PR122](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/122) merged12467fd890; local main synchronized. [Alpha17 release](https://github.com/levdarkheart-lgtm/ReziumViewer/actions/runs/49182765112) is in progress with publish=true and immutable source12467fd890; [ledger](../work/active/release-alpha17-main-20261214.md) retains inputs/limits. Publication/package success pending. Initial delivery cause/child-only cases remain under466; no temporary diagnostics ship.

## Issue119 — owner-approved retention and main integration

[Task](../work/active/issue-119-combined-experiments.md): owner explicitly says keep all three and merge to main (13December2026). Retain Half SSAO115, projector batching117 and coarse exposure119 with Full/scalar/full-meter references and current Full/OFF source defaults. Qualified69922/d3d37c6263, affected GPU/UI/static gates pass; confirmedpre-existing debug-negative mismatch remains documented. Prior combined review launched all3ON through explicit session controls; actual combined GPU activation/performance and full-scene colour certificate are not inferred. Owner acceptance is a retention/integration decision overriding earlier experimental no-merge/gate instructions. Viewerquitnormal; private logs/HUD reports retained. PR120 merged11f3fa518e; localmain is synchronized. Both complete histories/final projector screen retained; redundant115/117worktrees removed, verified69922app retained in119. Branch has no protection/appliedrules/requiredchecks; optionalnative CI is pending; documentation/tooling passed on mergedF8head. [Alpha16 release/local-session ledger](../work/active/release-alpha16-main-20261213.md): owner now authorizes GitHub publication and keeps verified69922/PID50682 open with normal profile/no overrides, actualOpenHT and continuous log review during login/use. Alpha16 dispatch[source90c50b0621/run49134021586](https://github.com/levdarkheart-lgtm/ReziumViewer/actions/runs/49134021586) is accepted; hosted completion is separate.

## Issues104/106/107 — accepted native lighting improvements — 12 December 2026

[Probe task](../work/active/issue-107-ordinary-probe-traversal.md) records owner acceptance and explicit main/push approval. Review69898/source189eeb65a5 yields19.1368→21.4039FPS in separate30s native Standard windows; complete native lighting fragment medians24.4971→18.8835ms. Sequential one-scene evidence, one partial ON profile, no restored live OFF or raw percentiles; private audits preserve limits. Cleanupc21ebb901d removes the experiment UI/setting and directly enables the same certified main owner; generic tap math/fallbacks remain. Final69899 embedsc21; its packaged metallib is identical to measured69898. Final build/app and affected qualification/integration receipts are in the task ledger. Owner Quit is normal; all logs retained, startup19s watch gap explicit.

[Behind-eye104](../work/active/issue-104-behind-eye-lights.md)/PPD833 merged via[PR105](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/105) at6347940e6f. [Crossing-bound106](../work/active/issue-106-eye-crossing-bounds.md)/PPD835 is owner-accepted and merged via[PR108](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/108) ateea7777db4. Its19.15% saved scissor area is not an independent FPS result. PPD836 retains failed uncached PFFFT bootstrap; local cache-based builds do not resolve it. Shadow-slot consumer proof remains separate. [Probe PR109](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/109) mergedc06cc1b9ed; main/origin match and owned source equals qualifiedc21. Issues104/106/107 closed;109CI pending at merge, no release authorized.

## Issue #103 — People icons
[PPD-832](../work/active/issue-103-people-icons.md) fixes stale icon draw caching at native texture publication in review build 69880 (`90ffb10777`). The fixed source passes 46 native cases. The owner verified the People icon fix and authorized main integration, push and issue closure.

## Issue #102 — Selected upstream viewer fixes

[Task ledger](../work/active/issue-102-upstream-dec10.md) records Native Review build 69874 at `54d23c1857`, PPD-826–831, 16 passing CTests and 239 Metal assertions. Saved-profile fullscreen world entry and normal Quit pass. The first run rejected the bulk material reply, which qualified source preserves. The owner authorized main integration in `e88ef140f3`. Live remote-avatar recovery, local mesh workflows and 360 Capture close remain open.

## Issue46 — four-ray SSR execution qualification

[Owner-accepted build 69872](../work/active/issue-46-ssr-four-ray-execution.md) uses the bounded memoryless split at `1b13a6cc62`. PPD-628's four-ray output is byte-exact in packaged frozen and ordered checks. The split saves 3.601 ms in the complete lighting replay and 2.050 ms of lighting GPU elapsed at matched fullscreen Home. Mean presented frame interval falls by 2.935 ms. The owner authorizes push, main merge and Issue46 closure. Issue97 remains separate. [Issue99 / owner-accepted packed-SH build 69874](../work/active/probe-evaluator-69872.md) merged in `5809c28c40`. Renderer `46e16f6084` preserves exact packaged output and lowers prepared-resolve allocation 228 → 186 registers. Complete lighting saves 5.557 ms in reconstructed replay and 5.60 ms live. Candidate delivery is 20.007 FPS, 50.119 ms mean and 62.50 ms p95, with unchanged 50.00 ms median and fewer main-group waits. The directional atlas remains research only. [Issue #101](../work/active/issue-101-forward-alpha-probes.md) records owner acceptance of `69878` at `207366b5a9` and direct main integration authorization. The spill-free ordinary High-shadow alpha shader passes exact packaged output and the focused warm startup check. Frozen replay saves 1.00 ms and live complete post GPU activity saves 0.79 ms. Build 69875 remains private evidence.

## Issue94 — owner-verified Object tab divider repair

[Issue94](../work/active/issue-94-object-tab-divider.md)/PPD825:69871/bb0afef592 passes canonical build,3UI tests,346ARM64/signature/source/OpenHT/XML/harness/strict-source checks. In-world General/Object transitions keep the divider inside the panel; owner personally confirms “fixed”. Only two XUI attributes change. Push/PR/merge/closure are explicitly authorized; GitHub94 retains the publication receipt. The accepted candidate remains running for the owner with actual-log watch; no release is requested. Separate issue68 code/PR93 remains untouched.

## Manual release dispatches; issue92 closed

[Alpha15](../work/active/release-alpha15-main-20261209.md): owner-authorized publication with updated notes and no run monitoring. [Alpha14 history](../work/active/release-alpha14-main-20261207.md) retains run47937808112. [Issue92](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/92)/PPD808–810: [ledger](../work/active/issue-92-edr-headroom.md) retains failures/source/private evidence.
Original HDR/SDR shots had effective1; supported HDRVideo→XDR1600 roundtrip restores14.6093 to
identical native control and unchanged69825; all display preferences restored.
The original OS wedge trigger/internal component is unknown. No shader rewrite.

Local69835/application02f2a023de reports effective headroom truthfully and honors
AppKit suppression; PPD809 repairs divider spacing,810 repairs fixture service
boundaries. Canonical build,26native/152091checks with API+Shader Validation,
3CPU CTests/631sanitized graphics checks,346ARM64/embedded source/OpenHT/imports/
signature/matching dSYM/strictGL/harness pass. Shader bundle matches accepted69825.
Actual candidate window output peaks14.61,194489pixels above1; production log
executes suppressedH1/epoch62. Clean subsequent normal-profile fullscreen/Midday
relaunch restores14.61. Both candidate runs have continuous byte0watch, normal
Quit/PIDabsent,0ERROR/FATAL and inspected renderer failures0. Midday asset state
is independently read, not inferred from callback. All owned viewers are closed.

Candidate/launcher: `/Users/dekstroza/Alchemy-candidates/issue-92-hdr-headroom-review-20261207/`
Owner-approved non-force push5aed0ec2→7ff346b3e2 is remote-verified; issue92 closed completed.
Same-process recovery/external/sleep-wake/nits/FPS remain unqualified.
PPD774/482/800 stay separate; no consent change, shipping probe, private upload or release.

## Issues61/86 — accepted, merged and closed

[PR87](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/87) merges the owner-accepted HDR and terrain fix as main
`12be5c9111b97f2a4782e7b99059ebdd7f613335`; issues61/86 are closed/completed. Qualified69825/source
`70e75746ce46c129013b6e6d803610dc2139e9ea` is preserved byte-for-byte in application/test/tools source. Later changes are
documentation only. [HDR evidence](../work/active/issue-61-hdr-feature-compatibility.md)
and [terrain evidence](../work/active/issue-86-terrain-shadow-readiness.md) preserve
original rejected69818, qualified69821, full quality and normal-profile69825.
PPD794–799/801–805 are verified for the accepted scope; keep800/806/807 open.

Canonical build/18HDR+safety suites/5CPU checks,4terrain suites/27cases/10497checks,
346ARM64/source/OpenHT/signature/matching symbols pass. Latest normalQuit run
exercises2terrain omissions/0shadow failures and0main cancels. Earlier run's
2projector-lighting failures/31main cancels/nonfinite origins are independent807.
Input delay806 recovered; cause unknown. Spatial800 physical precision target
still fails2640components, retained as a follow-up; encoded context is separate.
External SDR-display movement/sleep-wake/physical luminance and FPS comparisons
remain unqualified. No release requested. Expected head6aedd96117/base7101b0/prospective tree were verified; guarded
merge succeeded. Hosted checks were pending with no required gates/rulesets.
Next: open [#88](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/88) precision,
[#89](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/89) input and
[#90](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/90) projector follow-ups.

Issue58 rejection reportPR85 remains published/unmerged; no clustering code is
introduced. Existing asset774/worker482/parked43 leads stay separate.

## Issues75–82 — merged and closed

[PR84](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/84) merged approved
bcf3e62c83 as7101b076af; all8issues closed. Full tree matches approved branch,
indra treea5ebc5c8 matches qualified e698/candidate69811. Native build/24CTest/
287tool(1optional skip)/app346ARM64/source/OpenHTJ2K/signature and Home/fullscreen/
normal-Quit proof remain in the [batch ledger](../work/active/issues-75-82-review.md).
PPD783–792 are owner-verified; live omissions stay recorded, no new test invented.
Issues75–82 bodies now record per-issue completion, acceptance, merge and actual
checks; original plans remain history and unrun live cells stay explicit.
No release dispatched. Separate782/774/482,83, parked43 and NativeAA/GTAO remain.

## Issue49 — Investigating asset-download failures

[Task ledger](../work/active/issue-49-asset-downloads.md) pins main47937802ee6a1d4c1ee5f79d49afb010a2ccd381. PPD774 separates inherited type probes from unclassified delivery failures. Source-confirmed PPD775 bake URL loss and PPD776 retained HTTP admission are locally repaired at243dc58b4dd9870a2dad646bdf8333fae877597c. Original actual-source75cases fail72assertions; fixed75cases/728assertions and existing fetch22cases/244checks pass, with independent review. Canonical Release/15CTest/app346ARM64/source/OpenHT/signature/strict-source checks pass (five internal HTTP cases explicitly skipped). Retained69797 has matching symbols and normal-profile logged-in/fullscreen evidence. Owner drives Club with byte0 log watch; no completed-run, verified Midday or performance claim. The owner explicitly accepts/authorizes publication and merge of PPD775/776 before resumed issue47. Remaining PPD774/495 stay open; this does not authorize merging issue47 itself. Another OpenHT packet decode failure is retained under existing PPD495 with input provenance unproved. No new renderer profile, cache reset or general403 retry is selected.

Issue46 accepted fixes are merged via PR48 as47937802ee, with successful final Release/core/Metal/full-pipeline/tooling/source/app checks. Main lighting defaults on; retained69844 selected it through its launcher. Earlier claims/failures and open renderer/tool/age leads remain in its task reports; paused Issue47 and parked Issue43 stay separate.

The owner-requested Alpha12 release is dispatched from exact47937802ee by run47313243600, publishtrue/channelAlchemy Native Preview. CLI accepts dispatch; no build/publication success is claimed or monitored, per owner direction. Personal graphics/environment preferences remain separate from release code.
**Native baseline:** `fa12e198ba992ebfbbf43f8577f51e214c0a61f6`

## Issue26 completed; issue43 parked

[Issue26 history](../work/active/issue-26-underwater-temporal.md) retains owner
acceptance, merged44/45source, failed evidence and publication. Do not remerge.
[Issue43](../work/active/issue-43-underwater-temporal-flicker.md) remains parked;
PPD733 is deferred. PPD731/732/734/735/736 are owner-dismissed without a fix claim;
PPD737 remains narrowly accepted. No automatic underwater/tooling task resumes.

## Issue34 — signal repair merged

[Signal task](../work/active/issue-34-signal-handler.md) pins main88560 and local codex/issue-34-signal-handler. Successful live69723/c349 callsite capture proves PIPE ignore/CHLD default are overwritten; LLProcess installer stack is recorded. Repair preserves these dispositions, other handlers/Sentry and checks syscall success before old_act with saved errno. Final69730/sourcee56229506d passes canonical Release build,4affected CTests/no skips,281normal/5Sentry ASan/UBSan checks and app346ARM64/OpenHT/signature/matching-symbol verification. Plain startup launches CEF and reaches logged-in state with0takeover/installation warnings or ERROR/FATAL in retained snapshot. Owner confirms “Yes, looks normal”. PPD691/718/730 verified; cleanup has no new trace/debug hooks. Branch is pushed; [PR40](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/40) merged as1c9976b677. 311 remains in [41](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/41),697/719 in [42](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/42).

## Issue38 — merged and closed

[PR39](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/39) merged approved
9fea40f743 as main88560ae254 after explicit owner acceptance/authorization.
[Task](../work/active/issue-38-aurora-sharpening.md) retains69723/c349, unchanged
indra c0186775378f041ed0f7bbd6ca1c1bb0b1a0c476, cleanup review and14native/
267tool(1optional skip)/4translation plus app/source/OpenHT/signature/symbol
checks.0–100/default80/true0off accepted; PPD728/729 verified. Issue38 closed.
Hosted PR checks were pending at merge; no required gates/rulesets configured.
At that merge311/691/697 stayed open;691is now accepted,311/697retain followups.

## Release and prior merged repairs

[Alpha11 ledger](../work/active/release-alpha11-main-20261130.md) retains dispatch46533574263,
main94b3b07c89/tag26.4.0.69718-alpha11, metadata/PPD727 and unverified publication completion.
[Issue34 ledger](../work/active/issue-34-warning-diagnostics.md) retains accepted PR37/d0994ddb37,
qualified69716 native/tool/app checks, excluded investigation code and installed cleanup skill.
311/697 remain in41/42;691 is accepted inPR40;725 is owner-dismissed. Issue38 is complete.

## Prior completed scopes

Issue32/PR33 merged `fcb7203506aa344399bf2c9fe9152e38240c5847`; issue32 closed.
[Resolution task](../work/active/issue-32-resolution-modes.md) retains owner69685
acceptance, exact six-file integration,69713canonical build and16validated suites.
No extra owner run, quality/FPS claim or awaited hostedCI was added. Issue28/PR30 merged693c4f490d and closed; owner69697 login/Home travel/logout passed. Issue29/PR31 merged4e55b120c3 and closed; reusable default workflow and identical host copy are installed/qualified. Their task ledgers retain source/failures and remaining independent consumer boundaries; no repeated collection is required.

## Observed baseline

[Baseline provenance](../../maintenance/baseline.json), [transition evidence](../../maintenance/TRANSITION.md) and [repair/test history](../work/active/ppd652-live-parent-crash-20261129.md) retain accepted fa12/69660, prior decoder/media/helper repairs and exact evidence. Current main and the active task supersede those historical source identities.

## Validation

[REVIEW_CORRECTIONS](../../maintenance/REVIEW_CORRECTIONS.md) retains the source-pinned PR21/package/CPU/analyzer evidence. Current accepted HDR/main state is above; unrun release gates remain open.

## Main promotion
The owner-authorized promotion `9cd0c904c5d3` retains the accepted fa12 viewer tree. Main is the canonical native checkout and manual-package default. Historic packages retain their actual source identities. [Promotion identities and checks](../../maintenance/MAIN_PROMOTION.md).
## Next actions
Issue94 build/UI checks and personal owner verification are complete; [PR95](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/95) and GitHub94 retain the authorized publication receipt. Accepted61/92 stay closed. Accepted51/52require no new repair collection. Preserve separate41/42 and parked43. Tests do not establish prolonged stability or strict no-GL runtime qualification. The [release gates](../VALIDATION.md), including independent build/review evidence, remain open; no whole-product completion claim.
