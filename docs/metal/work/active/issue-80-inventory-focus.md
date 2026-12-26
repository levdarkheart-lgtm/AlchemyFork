# Issue 80 — Inventory focus-sensitive queries

## Scope and source

- Issue: [#80](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/80), coordinated by [#74](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/74).
- Defect: **PPD-788**, registered by the integration owner before implementation. The integrator owns the central register, CURRENT and maintenance work updates.
- Starting source: `origin/main` **985b21e751137411656837959a3af9ec63f6c948**, clean isolated branch `codex/issue-80-inventory-focus` in `Alchemy-issue-80-inventory-focus`.
- Upstream: official Second Life viewer **a0d172be4421666b61356b1694b04ea036d59f91**, Maxim Nikolenko, 1 December 2026, “#6815 fix crash after right-click an item in Settings picker with Inventory being minimized.” Inspected the exact Git object already fetched for this intake.
- Host: Apple M1 Max, ARM64, macOS 27.2.1, Xcode 27.2 / 27B52.
- Exclusive production ownership: `llinventorypanel.cpp/.h`, `llinventorybridge.cpp`, `llavataractions.cpp`. No shared CMake/build settings, canonical build or viewer session is changed by this task.

## Applicability and implementation

The baseline query restores a minimized chosen inventory floater regardless of `auto_open`. Both upstream-selected callers still use that restoring query. The change applies directly at the existing owners; no renderer adaptation is needed.

`getActiveInventoryPanel` now accepts `restore_minimized = true` independently of `auto_open = true`. Only `isPanelActive` and `action_give_inventory::get_active_inventory_panel` pass `false, false`. Other callers retain their original default restoration. The existing z-order selection, panel/outfit fallback, RLVa `canShowInstance` opening guard and Alchemy inventory behavior are preserved.

The source-backed fixture compiles the actual production query, exact public declaration and both caller bodies, plus the outfit-editor fallback. The registry, z-order, permission and UI side effects are controlled at their existing boundaries. It exercises minimized/non-minimized inventories, caller focus, appearance selection, missing/hidden panels, default opening/restoration, multiple floater selection and RLVa opening permissions. A fixture restore models the focus boundary reached by production `LLFloater::setMinimized` through `setFrontmost`; it does not execute the full focus manager or Settings-picker event sequence.

## Executed verification — 6 December 2026

Commands run from the isolated issue worktree. Private generated source and ASan/UBSan binaries are under `artifacts/metal/issue-80-inventory-focus/` and are excluded from Git.

| Command | Result |
| --- | --- |
| `python3 indra/newview/tests/inventory_focus_contract_test.py --revision 985b21e751137411656837959a3af9ec63f6c948 --output-dir artifacts/metal/issue-80-inventory-focus/baseline` | **Expected failure, exit 1:** unchanged baseline compiles; 14 cases / 56 checks / 14 behavioral failures. Restoring and caller-focus failures are retained as the old-behavior control. |
| `python3 indra/newview/tests/inventory_focus_contract_test.py --output-dir artifacts/metal/issue-80-inventory-focus/candidate` | **Pass, exit 0:** 14 cases / 56 checks / 0 failures under AddressSanitizer and UndefinedBehaviorSanitizer. |
| `python3 indra/newview/tests/inventory_open_policy_test.py --output-dir artifacts/metal/issue-80-inventory-focus/open-policy` | **Pass, exit 0:** existing attachment/wearable policy, 300 checks / 0 failures under the same sanitizers. |
| `tools/metal/doctor.sh` | **Pass, exit 0:** physical Apple M1 Max device and native toolchain found. Retains the existing macOS 27 deprecation warnings for `isLowPower`/`isRemovable`. |
| `python3 tools/metal/validate_harness.py` | **Pass, exit 0:** 51 required files, including rerun after adding this ledger. |
| `python3 -m unittest discover -s tools/metal/tests -v` | **Environment failure, exit 1:** 284 loaded tests, one import error (`test_manual_workflows`: no `yaml` module), one optional skipped fixture. No issue-80 source/test failure. |
| `python3 -m venv artifacts/metal/issue-80-inventory-focus/tooling-venv`; task-local `python -m pip install PyYAML` | **Pass, exit 0:** installed PyYAML 6.0.4 without changing the global Python environment. First isolated suite rerun failed because this fresh environment also lacked NumPy: 287 tests / 10 import errors / 1 optional skip. Retained `tooling-tests-pyyaml-only.log`. |
| Task-local `python -m pip install numpy`; `artifacts/metal/issue-80-inventory-focus/tooling-venv/bin/python -m unittest discover -s tools/metal/tests -v` | **Pass, exit 0:** installed NumPy 2.5.5; all 287 tooling tests complete, 1 explicitly optional serialized fixture skipped. Retained `tooling-tests.log`. |
| `python3 indra/newview/tests/inventory_focus_contract_test.py --emit-source artifacts/metal/issue-80-inventory-focus/emitted/inventory_focus_actual.cpp` | **Pass, exit 0:** generated-source mode works without compiling or opening the viewer. |
| `git diff --check` | **Pass, exit 0.** |

## Integration and remaining acceptance

The integrator will run the canonical `tools/metal/build.sh` configuration/build, affected CTests and `tools/metal/verify_app.sh <app>` for the combined source-pinned candidate. This task does not mutate a shared build tree. The new focused fixture is independently runnable and supports `--emit-source` for build-harness integration.

**Not run here:** a logged-in Settings-picker right-click with Inventory minimized, actual focus-manager/crash behavior, ordinary selection in the live viewer, multiple live Inventory floaters and runtime RLVa restrictions. These remain concrete owner/runtime acceptance checks. Automated checks do not close PPD-788. No viewer was launched or private runtime evidence collected; no decoder identity or in-world success is claimed.

Keep the repair local for owner testing. No push, pull request, merge or release action is authorized by automated success.

## Combined review candidate

Integrated code `e698ffe8b40b56204cd4220816bfe5a133afdaab`, candidate69811,
passes the fresh canonical Release build,24affected CTests, ARM64/import/sole
OpenHTJ2K/signature gates and bounded normal-profile Home/fullscreen/normal-Quit
smoke. [Batch evidence](issues-75-82-review.md) records exact receipts, the helper
CMake correction, remaining live acceptance and environment/symbol limitations.
This supersedes earlier pending integration checks in this focused worktree
history; it does not invent a live voice/crossing/focus case or owner acceptance.
Fixes remain local; no issue closure, push, default merge or release.

## Owner acceptance — 2026-12-06

Owner expressly approves delivered candidate69811/review02d329 and directs merge
to the default branch. This supersedes this ledger's earlier publication/owner
hold; it does not invent a personally performed live call/crossing/focus test.
[Batch publication record](issues-75-82-review.md#owner-acceptance-and-publication--2026-12-06)
and the linked issue/PR retain the guarded head and resulting main SHA. Approved
scope may be pushed and merged; no release or unrelated repair is authorized.
