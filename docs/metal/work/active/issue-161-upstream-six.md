# Issue161 — six upstream correctness repairs

- Issue: https://github.com/levdarkheart-lgtm/ReziumViewer/issues/161
- Baseline: origin/main `3d0cfdf386cefe8e899239ab26458b93476f10d3`, fetched21December2026. Clean main; owner-accepted upload32/PNJ/translation/interpolation/SSR lineage is retained.
- Branch: `codex/issue-161-upstream-six`; isolated worktree. Root owns integration, shared ledgers and the only build tree.
- Scope: PPD865materials,866HTTP cancel,867blender lifetime,868RLVa disable,869toast lifetime only,870classic texture clipboard. Upstream identities and adaptation boundaries are in each PPD record. Three Alchemy changes are from open/unmerged PRs; no blanket upstream merge.
- Authorization: owner explicitly requests main merge, GitHub push and release after qualified70264 handoff (21December2026). This authorizes publication of the six-fix scope; no additional live-feature test result is asserted. Existing viewer stays untouched without log monitoring by explicit override.
- Validation plan: meaningful focused failure/reentrancy/lifetime/clipboard controls, relevant native CPU suites, canonical native build, app/source/decoder/signature checks, harness/strict graphics audit. No FPS claim or performance campaign.
- Host: M1 Max ARM64/macOS27.3/Xcode27.3. Release pin remains Xcode27.2; local SDK27.3 interpolation regression remains separate.
- Status: merged through PR162 at8af53cf14c; local/GitHub main synchronized. Owner-authorized Alpha28 dispatched from immutable8af53cf14c, publication still in progress.
- Remaining: hosted native/release outcome and retained unexecuted live-feature coverage. Do not redispatch Alpha28; raw evidence stays private.

## Integrated changes and reference contracts

| Defect | Local commit | Result and boundary |
| --- | --- | --- |
| PPD865 | `18abf14c82` | Retire failed full-region requests and release callbacks; copy region UUID, retire queue and refresh pending timestamp before immediate coroutine dispatch. Existing 256 MiB full-list / 1 MiB batch unzip policy retained. This is legacy RenderMaterials, not the measured texture-upload tail. |
| PPD866 | `112f950b69` | Keep valid handle in a local before cleanup, then cancel that handle. Cleanup still precedes reentrant completion. No new request polling/logging. |
| PPD867 | `a446dfd28d` | Keep blender alive across completion and both caller continuations. Below-completion constructor calls still need no shared owner. Timed completion does not access members after callback. |
| PPD868 | `3ddd92bd08` | Undo active RLVa restrictions while enabled, then clear flags/handlers; retain reinitialization and repeated-toggle guards. |
| PPD869 | `9d293492ab` | Finish attachment type/UI reads before synchronous response can delete offer. Same user-triggered accept and notification rule; no recovery/autosave/autoaccept feature. |
| PPD870 | `b10143c94d` | Omit null PBR clipboard key and orphan override data for classic faces. Actual PBR permission and downstream destination-clear code remain unchanged. |

`41b06c496b` wires sanitized source-backed regional-material regression cases into the existing Catch2 harness. Three Alchemy fixes retain exact upstream author/head/PR attribution; toast takes only the lifetime hunk. No shader, renderer, profile, decoder, normal-FPS or interpolation scheduling changes. Added work belongs to repaired request/completion paths, not per-frame diagnostic loops.

## Executed qualification so far

- M1 Max ARM64/macOS27.3/Xcode27.3 doctor passes, with two SDK27 deprecation warnings for existing device-report properties. No release toolchain pin changed.
- Canonical tests configure succeeds from a fresh build directory. Public pinned vcpkg installed dependencies were APFS-cloned; no old CMake cache or application objects copied. PNJ receipt/source/archive gates remain active; test-only OpenHT reference stays separate.
- `build.sh build --target llcommon_tests llcorehttp_tests`; matching ordinary CTest selection: **79/79 pass**. `build.sh build --target llmessage_tests`; matching selection: **23/23 pass**, including actual adapter/queued cancellation, with no network worker needed by that new case.
- Actual production settings TU and new actual-class Catch2 tests under ASan/UBSan: **5 cases /30 assertions pass**. Unmodified source and a candidate missing only the outer update hold each reproduce use-after-free. Initial weak-owner fixtures masked allocation retirement; corrected controls and original attempts remain private.
- Three private exact-body fixtures with external boundary substitutes pass ASan/UBSan: RLVa69, toast26, clipboard12 checks. Original controls fail at the expected disabled-cleanup condition, deleted-offer read and null clipboard key. These are **not full linked UI classes/live inventory/server acceptance**. Independent final RLVa/toast consequence review found no blocker.
- Strict owned-graphics source audit: **0 blocking /0 scan errors** (925 informational compatibility findings). Source audit is not runtime/foreign API proof.
- Harness passes after regenerating the compact defect index and folding two unchanged historical lines to retain the WORK180-line limit. Initial stale-index/line-limit failures are retained.
- Initial tooling invocation used system Python without PyYAML and ran while WORK exceeded its limit; failed receipt retained. Documented venv re-run after correction: **311 tests OK /1 optional skip**.

Private evidence: `/Users/dekstroza/.codex/private/alchemy/issue-161-upstream-six/` (build/test logs, source-pinned upstream reviews, sanitizer commands and failing controls). No private recordings or user data uploaded.

- Additional actual canonical HTTP-TU old-code control fails the two expected handle assertions; repaired actual queued-request test passes. Harness return42 differs from plain Catch2 expected2; original wrapper mismatch retained.
- Regional-material actual-class/source-backed fixture under ASan/UBSan: **4 cases /46 assertions pass**. Unmodified HTTP/unzip failure controls each fail6 retirement assertions; immediate-dispatch control reproduces use-after-free when copying the invalidated region UUID. Synthetic app/world boundary is explicit; real LLSD, materials, signals and coroutines remain. macOS sanitizer abort−6 versus wrapper expected1 is retained, not counted as repaired-code failure.

## Final native qualification and delivery

- Exact build input: `5e09d9ade6efa191b051808c6a00c7abfd587adb`; numeric review **70264**. Final canonical command uses the recorded environment and `build --target alchemy-bin llinventory_tests alregional_material_tests llmessage_tests`; exit0. Two sequential canonical builds converge on this exact source, with no copied application objects/cache. Existing public installed dependencies only were reused.
- Final ordinary CPU selection `^(llinventory_tests|llmessage_tests|alregional_material_tests)/`: **34/34 pass** (inventory9, message23, material2entries). Together with common/corehttp79, **113 distinct selected CTest entries pass**. New material owner target is ASan/UBSan-enabled. Broader CTest/GPU/live feature population not run for this bounded CPU/UI batch.
- Source generator current and original inputs compile/run; missing-source input fails without creating generated output. `git diff --check`, final harness and strict source gate pass. Final build warnings are duplicate static-library link arguments and the existing Catch2 copyright-holder metadata warning; doctor also reports existing SDK device-property deprecations. No warnings are described as runtime evidence.
- Separately copied app: `/Users/dekstroza/Applications/Alchemy Upstream Fixes Review 70264.app`. `verify_app.sh`: **346ARM64 slices /0invalid**. `verify_release.py` verifies embedded source, owned imports/features, PNJ pinned receipt/archive and SDK27.3. Qualification-only tag input `26.4.0.70264-alpha1` creates no tag/release. Deep strict codesign passes, **ad-hoc**, no Developer ID/notarization. dSYM not built.
- Executable SHA256: `e8e47f00264ce872ce7665a8d7d52cb748911c50f741f3b4b0d3421a62609805`; UUID `84E2EF7C-5A08-377E-AC45-52ED25CFBC14`. Packaged built-in metallib SHA256: `677927b0c4c6043115fabf1e5c6e6cec2a67f0b11477cea00922c8eef6995ead`. Private delivery/package receipts retain exact commands, host/toolchain and hashes.
- Review app was **not launched**. Existing viewer, cache/settings and session log were not read or altered. Local SDK27.3 interpolation regression remains separate; no interpolation requalification is claimed. Release/CI still pins Xcode27.2.

## Remaining boundary

The canonical build, affected tests and packaged-app checks are complete. Do not start/close/monitor the owner's existing viewer. Owner review of real RLVa toggles, group attachment receipt, classic/PBR paste and environment transitions remains distinct from automated proof. Owner explicitly authorizes scoped source push, main merge and release after handoff. Runtime/feature confirmation remains unreported; preserve this distinction through publication.

## Owner-authorized promotion — 21 December 2026

- Owner instruction: “merge to main, push to github and kick off release”. Covers only this six-fix batch and its regression/record updates. PPD865–870 retain pending live owner verification; publication authorization does not invent a test result.
- Fresh origin/main remains `3d0cfdf386cefe8e899239ab26458b93476f10d3`; it is the recorded/tested base. Full proposed diff reviewed for scope and temporary code before publication. No temporary production diagnostics, experiments or unused branches were added; retained fixtures are regression coverage. Independent review recorded separately.
- Application/tool/build inputs remain byte-identical to qualified70264/source5e09d9ade6. Later changes are evidence/authorization records only; no repeated native build or viewer run required for those text changes.
- Repository actor is levdarkheart-lgtm. Main has no branch protection or applied rulesets at preflight; required hosted checks are absent. Optional hosted checks and actual merge/release dispatch will be reported distinctly from local test results.

## Merge and release receipts

- [PR162](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/162) merged with expected-head guard `9461216e7bc3dcdaefd8f2e1ff3bc696ab09196a` into main `8af53cf14cf228c881d5e08e52b852c34dbeb97d`; Issue161 auto-closed. Actual merged tree `f2311b95de807e95b9bb45fb39c62412a91b90a7` equals the reviewed PR head/prospective merge tree. Production/build/tool inputs equal qualified70264/source5e09d9ade6. Local main fast-forwarded cleanly to the same SHA; existing app untouched.
- Fresh protection404 and empty rulesets plus required-check query establish no configured required checks. Optional PR checks were queued at merge; documentation/tooling subsequently passed, native compile/CPU remains pending at this receipt. They are not relabeled local or hosted passes.
- Next-unused Alpha28 checked against releases, tags and dispatch history. Actual command: `gh workflow run tag-release.yaml --repo levdarkheart-lgtm/ReziumViewer --ref main -f source_ref=8af53cf14cf228c881d5e08e52b852c34dbeb97d -f alpha_number=28 -f channel='Alchemy Native Preview' -F publish=true`. No explicit release_tag override; source count70267 derives expected `26.4.0.70267-alpha28`.
- [Release run50926548227](https://github.com/levdarkheart-lgtm/ReziumViewer/actions/runs/50926548227) exists and is **in_progress** with the exact source SHA/title. Source/header/package gates and existing Xcode27.2 pin remain in the dispatched workflow. Publication/package completion is not yet established. Do not create a duplicate run or claim the release is available before completion.
- This receipt update changes documentation only; no source build, viewer launch, settings change or log collection. Private sanitized API/dispatch/app/qualification receipts remain under `issue-161-upstream-six/promotion-alpha28/` and its parent. Runtime PPD owner verification remains pending even though implementation issue is shipped/closed.
