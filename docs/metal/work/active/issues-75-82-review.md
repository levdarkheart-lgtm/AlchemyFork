# Issues 75–82 — Focused upstream implementation review

Status: owner explicitly accepts candidate69811 and approves publication/default-branch merge of issues75–82. Code and completed checks are unchanged; no release authorization.

## Baseline and ownership

The owner requests issues [75–82](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/74). Exact fetched current main is `985b21e751137411656837959a3af9ec63f6c948`, unchanged from the reviewed parent intake. Accepted PR48/50/53/54/55 and native renderer/decoder behavior are preserved. The dirty historical checkout and retained issue56 findings are untouched; issue83, parked43, renderer/SSR, Native AA and GTAO are excluded.

Integration branch: `codex/issues-75-82-review`, worktree `Alchemy-issues-75-82-review`. Independent issue worktrees start from the same main. Root owns central register/index/state, combined build, CMake and integration. Voice work serializes the two llimview.cpp edits; the combined patch merges cleanly and both actual-body suites are rerun together. Agents independently review voice and bounds/crossing/inventory; reports remain in private artifacts. No agent starts a viewer or mutates a shared donor build.

PPD782 is already allocated on retained issue56 findings. Its record is preserved to keep IDs contiguous, importing no issue56 implementation. Batch defects are PPD783–790. PPD791 is the adjacent region-cleared voice shutdown callback discovered and registered before repair; PPD792 records newly introduced helper-test CMake wiring and its failed generation/correction. Existing records/history are retained.

## Individual review units

| Issue / defect | Local integration commit | Result and ledger |
| --- | --- | --- |
| [75](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/75) / PPD783,791 | `c56cd3f967` | [Provisioning/retry/shutdown](issue-75-webrtc-retry.md): rejected/malformed answers back off, no nonexistent-session logout, quit and late replies preserve ownership; cleared-region callbacks guarded. 92 candidate sanitizer checks pass. Native drain/device ownership retained. |
| [76](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/76) / PPD784 | `f32fb7b341` | [Channel lifetime](issue-76-voice-channel-lifetime.md): ownership-aware map removal, LLHandle across HTTP, mainloop reply, consistent group/P2P flags and keep started calls. 63 candidate sanitizer checks pass. |
| [77](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/77) / PPD785 | `a4cfafb7f9` | [Hull bounds](issue-77-hull-position-bounds.md): complete Positions bound before decode/publication, safe arithmetic, zero-as256 and existing empty/trailing policies. 281 assertions /10model cases pass under ASan/UBSan. |
| [78](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/78) / PPD786 | `cfafd8e752` | [glTF helper bounds](issue-78-gltf-helper-bounds.md): texture then image limits with safe size_t conversion; materiallist untouched. 16 assertions /4cases pass under ASan/UBSan. Ledger `6f24197d4c`; subsequent CMake adaptation below. |
| [79](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/79) / PPD787 | `58e446b648` | [Seated crossing](issue-79-seated-crossing.md): ignore outgoing live vehicle deletion while preserving sender-cache handling, held teleport policy and valid deletes. 2,313 sanitizer checks /283cases pass; old source fails110; existing cache102pass. |
| [80](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/80) / PPD788 | `3a73bb7269` | [Inventory focus](issue-80-inventory-focus.md): preserve restoring default, disable it only for selected focus queries; RLVa/topmost behavior retained. 56 sanitizer checks /14cases pass; old source fails14; existing opening-policy300pass. |
| [81](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/81) / PPD789 | `8ece76eaf8` | [Conference rejection](issue-81-conference-rejection.md): require surviving viewer session after message-policy rejection before acceptance. 27 sanitizer checks pass; old source fails8. Voice invitation branch unchanged. |
| [82](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/82) / PPD790 | `ac061a4830` | [Ping timestamp](issue-82-ping-send-time.md): exact upstream cherry-pick uses real send time. All12cases /51assertions pass, expected125ms; old-source control reports140ms (140.625ms truncated). Ledger `a04504a1c9`. No latency/FPS gain claimed. |

Every child ledger retains upstream SHA/author, native adaptation, exact commands, failures and live omissions. Source attribution remains in commits, including the upstream author on the unchanged ping cherry-pick. Corrected issue75 license wording to match the LGPL-2.1-only source header.

## Combined proof and private receipts

Root private evidence: `artifacts/metal/intake-75-82-20261206/`. GitHub issue snapshots74–82, voice-review.md, bounds-inventory-crossing-review.md, launch-notes.md and command/result logs are retained there. Child private evidence remains in each named worktree; it is not publicly uploaded.

- Host: native M1 Max/64GiB, macOS27.2.1, Xcode27.2/27B52; doctor exit0, physical Apple7 device available. Doctor output was observed in the tool transcript, not saved as a file.
- `tools/metal/build.sh bootstrap`: exit0, exact argv/result in bootstrap.json and bootstrap.log. Fresh public OpenHTJ2K source72ea0450d2b522a88e7dbb9c1a9c164fb029c1f2, ARM64 Release receipt/archive SHA2566d7ff16130bbb7e2f60fcdead2d744e7e0e02011070b080266dee4218023bb47. No decoder fallback.
- `AL_METAL_MODE=tests AL_METAL_CHANNEL='Alchemy Upstream Review' AL_METAL_JOBS=6 tools/metal/build.sh configure`: exit0 after fresh169-package public vcpkg preparation; configure.json/log. No copied CMake cache/object tree. Python3.14 lacks llsd, so Python-peer cases and LL's optional compiler are explicitly not registered/built; affected focused tests do not require them.
- First combined `build --target alchemy-bin llprimitive_tests llcircuit_test lltinygltfhelper_tests seated_crossing_kill_contract_test inventory_focus_contract_test inventory_open_policy_contract_test alwebrtc_exception_abi_tests`: exit1 in auto-generation before compilation. PPD792: helper target used PROJECT newview, which does not exist. Corrected to existing test_project in `e698ffe8b40b56204cd4220816bfe5a133afdaab`, following neighboring tests. Failed build.json/log retained.
- Same canonical build retry from exact e698 succeeds: exit0,901.59s. build-retry-start.json and build-retry.json pin argv/environment/source; full build-retry.log is retained. All changed production translation units compile and the final app links/stages/signs.
- All three combined voice scripts on integrated source exit0; voice-combined-checks.json and per-suite logs. Independent candidate review separately reruns92/63/27checks without old invalid-memory demonstrations.
- New CMake tests registered in `1bc5c61e93`; crossing/inventory generated fixtures have complete source/header dependencies and ASan/UBSan. glTF uses existing Catch2; model/ping extend existing suites. Workflow selection now includes all eight exact CPU contracts, preserving existing CI scope and excluding unrelated GPU/manual populations. Discovery selects90tests; discovery is not hosted execution.
- `python3 tools/metal/audit_gl.py --mode strict`: exit0; audit-gl.log. Lexical owned-source gate only, not runtime or foreign-media API proof.
- Harness initially rejected skipped/out-of-order PPD allocation and an extra EOF blank line. Preserved existing782, sorted791 after790, corrected whitespace; harness51passes. Later state edits hit recovery-line/invariant checks; shortened historical copies while preserving pointers/requirements, then harness51passes. No failed check is claimed successful.
- Final tools unit discovery after the workflow guard adjustment: exit0,287total/286passed/1optional skip,13.787s; raw tool-tests-final.log and exact tool-tests-final.json retained. The narrower four workflow guards also pass. Environmental attempts without PyYAML/NumPy remain in child ledgers. Final metadata/index/harness/diff checks pass before the review checkpoint.

Earlier bounds-agent invalid-read old-source control actions were automatically rejected as a possible cybersecurity risk. Root/independent reviewer proceeded with candidate-only defensive validation; no malformed-input old hull/helper executable was run. Prior compile/link failures used absent donor RelWithDebInfo/other test objects; corrected private Release commands compile/link only focused tests. Private objects use current actual functions; donor inputs are read-only and provenance/limitations remain in child ledgers. Missing dynamic old bounds controls are explicit coverage omissions.

## Runtime and publication boundary

One normal-profile Home startup/fullscreen/Quit smoke is now complete; exact runtime evidence follows. No live group/ad-hoc/P2P, simultaneous hang-up, multi-region vehicle crossing, Settings picker/focus, graphical parity or performance pass is claimed. Fixtures validate selected production bodies with deterministic external boundaries, not complete simulator/UI/device behavior. App ARM64/import/decoder/signature gates and source-pinned local review staging pass; no matching dSYM is produced by this canonical Release build, so symbol-level crash qualification is not claimed.

Prepare a new named app and an actual executable Start Viewer.command using the established Python wrapper, adjacent DELIVERY manifest and normal profile/cache. Do not hand out a link to a bare Python script or select an old candidate. Ordinary runs use fullscreen and actively applied Midday; no diagnostic encoder-splitting/capture mode. Every run needs continuous actual-log review through Quit. No camera/avatar-count collection or broad measurement campaign is required.

The original qualification held publication pending owner acceptance. That hold is superseded by the explicit owner decision below. Automated build success alone still authorizes neither unrelated publication nor private evidence/release distribution.

## Final local candidate and runtime evidence

Code source: `e698ffe8b40b56204cd4220816bfe5a133afdaab`, candidate **26.4.0.69811**. All later review edits are CI/docs only; `git diff --exit-code e698 -- indra` verifies unchanged application/test/CMake tree. Remote main is independently rechecked and remains985b21. No build is attributed to the later documentation-only review head.

- Canonical selected test invocation uses the exact pattern in affected-tests.json. **24/24pass**, exit0,5.49s, no selected execution skip. Default wrapper excludes the separately labelled combined primitive process;25discovered entries therefore become24ordinary invocations. Coverage includes all eight changed contracts, full individual primitive suites, circuit/helper stray cases, WebRTC exception/decoder ABI, inventory-opening policy and cache recovery. These are CPU/source-contract tests, not multi-party/simulator proof.
- Staged app: `/Users/dekstroza/Alchemy-candidates/issues-75-82-review-e698ffe8b4-20261206/Alchemy Upstream Review.app`. Actual executable SHA256`0de3582a02611963364804498fbc91939d8b8ecd421a60f3adcbc6886acfa206`, UUID`4060C4AA-10DB-3AB9-A26A-1B7FECEFA92D`; builtin metallib SHA256`26c5f7732e335bed9a70249869169c789fef92840c641198d0523aba860d6e82` equals retained main shader. verify_app checks346Mach-O files, all ARM64; verify_release checks embedded e698/source, owned Metal imports, compiled feature/sole OpenHTJ2K and fresh decoder receipt/license. All exit0. Its `26.4.0.69811-alpha1` argument is a format-validation input only; no Git tag/release is created.
- Strict deep codesign passes, actual signature is **ad hoc**, no TeamIdentifier/DeveloperID or notarization. Gatekeeper assessment returns3/rejected, retained as expected local-review distribution limitation. No security bypass/policy change. No .dSYM exists under canonical Release output; dsym-identity.json records the empty discovery. No invented matching symbols.
- Executable `Start Viewer.command` is staged alongside the app, manifest, established Python wrapper and helper; shell syntax and Python compilation pass. Wrapper source-root pointers select current tools while retaining the accepted interpreter, normal saved profile/cache, Home/autologin, Metal HUD and continuous byte-zero watcher. Ordinary launch has no capture, post-family split, diagnostic archive probe or functional graphics override. The manifest is source/executable pinned. Old candidates and personal files are preserved.
- Exact run: candidate directory `runs/20261206T210316Z`, PID37480. Kernel path/hash match; lsof independently confirms the actual private viewer.log opened by that PID. STATE_STARTED and Home rendering are observed. Runtime log explicitly identifies sole pixel decoder OpenHTJ2K0.27.0; OpenJPEG runtime mention remains separate header/encoding support.
- Native macOS fullscreen is confirmed by **Exit Full Screen** and visible HUD3456x2168/Input2592x1626. Initial native menu pick times out in the UI tool; the app remains responsive and keyboard fullscreen succeeds, then the native menu is cancelled normally. This is a tooling attempt failure, not a proved app hang. Ordinary Midday is requested twice through the verified `World.EnvSettings/noon` callback; active preset is **not independently read back**. No matched environment/FPS/performance claim is made. Camera and avatar-count measurements are not collected.
- Normal application `requestQuit` API, not a signal/force quit, completes. Goodbye21:10:23Z, independent kernel absence and watcher outcome normal_quit_observed. Complete log **2,107,329B**,SHA256`07acf7233a1debfb0f388edc407c78085a25ee43c5c2d015c19df0c12b6cdfd3`,6501lines/5628INFO/147WARNING/**0ERROR-FATAL**. The one raw byte-zero segment is byte-identical; no rotation/truncation/byte gap. One-second watcher is continuous; independent reviewer maximum polling gap51.647s is explicitly retained, reconciled by final full-byte review.
- Log content:28material HTTP403 callbacks,6retry-exhausted,4texture HTTP403 failures; two other404delivery types unclassified. Preserve under PPD774. All50timeout-adapter URLs map EventPoll endpoints, but held duration/no-event completion is unproved; two malformed replies stay distinct. Renderer allocation/source/completion/main-lighting failure tuple fields remain0. One-time mirror warming notices are not an image-recovery claim. Shutdown reaches known worker cleanup PPD482, an object-inventory callback-removal warning and warning-level HTTP stats; no leak/crash cause is established. No pipeline archive serialization warning observed.
- Spatial voice remains **unverified**: device-init and drain messages are not proof of connected/joined state. No group/ad-hoc/P2P call, simultaneous hang-up, actual vehicle crossing or physical Inventory-focus interaction is performed. Those owner acceptance boundaries remain explicit. No more viewer collection is required for this local handoff.

Private stage-checks.json and per-command logs retain copy/static/signature/launcher outcomes; delivery.json points to the immutable app. Runtime launch/login/smoke receipts and reviewer/review.md/final-review.json/final-coverage.json retain identity, exact log joins, failures and limitations. Raw account/log data stays private.

## Owner acceptance and publication — 2026-12-06

The owner replies **“approved, merge to master”** to delivery of candidate69811
and review head `02d329aca5a8aa4f865a4147fedce0ce800c909b`. This accepts the
reported #75–82 implementation plus its bounded791/792adaptations and expressly
authorizes scoped push/PR/default-branch merge. GitHub repository metadata shows
**main** is the default branch; there is no master branch. No new branch alias,
release, issue83 intake or unrelated renderer work is authorized.

Current remote main is independently fetched and remains exact985b21. The full
43-file proposed diff and candidate equivalence are reviewed; application/test/
CMake tree `a5ebc5c8ea4b54663aab2410ec212b191d51efcb` equals e698 exactly. New
acceptance bookkeeping is documentation only, so completed native/CPU/app/smoke
proof is reused without rebuilding or inventing owner-performed tests. All live
coverage omissions above remain factual limits. PPD783–792 are owner-verified
for this bounded repair; separate PPD782/774/482 and issue83 remain unchanged.

The repository currently has no protected-main required checks and no rulesets
(protection API404“Branch not protected”; rulesets[]). Preserve optional hosted
CI state honestly; do not describe queued work as passed or bypass a later gate.
Immediately before merge verify actual PR head, current base, prospective tree,
mergeability and checks with an expected-head guard. Exact push/PR/main merge
receipts are retained privately and in the linked issues/PR conversation, which
records the authoritative resulting main SHA. No private raw logs/captures are
published. No release/tag is dispatched by this approval.

## Next action

Complete the owner-authorized publication using the guarded reviewed head. The
linked #75–82 issues and PR retain the resulting main SHA and actual hosted CI
status. No further repair collection or owner acceptance question is needed for
this approved scope; unrelated investigations and full release gates remain open.

## Issue-body completion correction — 2026-12-07

Owner notes75–82 were merged/closed but their bodies still showed original intake
and unchecked plans. Verified levdarkheart-lgtm actor updates all8 with exact
PR84/main7101b076af,69811/e698 source, per-issue behavior/PPDs/checks and retained
limits. Only proven source/CPU checklist cells are checked; live voice/crossing/
focus and old malformed-input controls stay not_run. Original intake is preserved
as history. Independent connector readbacks match each body exactly; all remain
closed/completed. No native/source change or new runtime result is implied.
