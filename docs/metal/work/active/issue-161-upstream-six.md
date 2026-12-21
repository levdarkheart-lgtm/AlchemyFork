# Issue161 — six upstream correctness repairs

- Issue: https://github.com/levdarkheart-lgtm/AlchemyFork/issues/161
- Baseline: origin/main `3d0cfdf386cefe8e899239ab26458b93476f10d3`, fetched21December2026. Clean main; owner-accepted upload32/PNJ/translation/interpolation/SSR lineage is retained.
- Branch: `codex/issue-161-upstream-six`; isolated worktree. Root owns integration, shared ledgers and the only build tree.
- Scope: PPD865materials,866HTTP cancel,867blender lifetime,868RLVa disable,869toast lifetime only,870classic texture clipboard. Upstream identities and adaptation boundaries are in each PPD record. Three Alchemy changes are from open/unmerged PRs; no blanket upstream merge.
- Authorization: implement all six as one local review candidate with separate commits. No source push/main/release authorization yet. Owner uses existing viewer without log monitoring by explicit override; do not touch it.
- Validation plan: meaningful focused failure/reentrancy/lifetime/clipboard controls, relevant native CPU suites, canonical native build, app/source/decoder/signature checks, harness/strict graphics audit. No FPS claim or performance campaign.
- Host: M1 Max ARM64/macOS27.3/Xcode27.3. Release pin remains Xcode27.2; local SDK27.3 interpolation regression remains separate.
- Status: all six repairs integrated locally; final native build and combined regression qualification in progress.
- Remaining: implement, integrate/review, qualify and prepare identifiable app for owner. Keep raw evidence private.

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

## Remaining boundary

Finish canonical viewer/inventory/material target build, run combined affected CPU cases and app ARM64/source/PNJ/signature gates, then prepare a separately named app. Do not start/close/monitor the owner's existing viewer. Owner review of real RLVa toggles, group attachment receipt, classic/PBR paste and environment transitions remains distinct from automated proof. Proposed code stays local; push/main/release not authorized.
