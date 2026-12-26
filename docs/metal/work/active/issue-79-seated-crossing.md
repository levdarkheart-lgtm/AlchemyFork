# Issue 79 — Preserve a seated linkset on outgoing-region kills

## Scope and source

- Issue: [#79](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/79), coordinated by [#74](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/74).
- Defect: **PPD-787**, registered by the integration owner before repair. The integrator owns the central register, CURRENT, maintenance work and batch-ledger updates.
- Starting source: `origin/main` **985b21e751137411656837959a3af9ec63f6c948**, clean isolated branch `codex/issue-79-seated-crossing` in `Alchemy-issue-79-seated-crossing`.
- Upstream: official Second Life viewer **0c5dfdf5a5aed3b38696865d13440601227ceaa7**, Roger Luedecke, 2 December 2026, “Fix vehicle unseating on region crossings by ignoring outgoing sim kills (#6170)”; co-authored by Andrey Kleshchev. Inspected the exact Git object already fetched for this intake.
- Host: Apple M1 Max, ARM64, macOS 27.2.1, Xcode 27.2 / 27B52.
- Exclusive production ownership: the scoped `process_kill_object` edit in `llviewermessage.cpp`. No shared CMake/build settings, canonical build or viewer session is changed by this task.

## Applicability and adaptation

The baseline handler has no seated-linkset/outgoing-region guard. It retains Alchemy's protected local-avatar and teleport-held-attachment skips, unknown-UUID cache-only processing, refusal tracking when culling is disabled, and deletion-before-selection ordering.

An outgoing sender now preserves the live object when a valid local avatar remains seated and the object's edit root is the avatar's root. Only root-prim kills log the crossing notice. Child and deeper-linkset kills receive the same protection. Current-region, unknown-region, unrelated-object, invalid-avatar and unseated kills retain their original deletion behavior.

The upstream early `continue` is adapted to a per-block `ignore_crossing_kill` flag: skip the live deletion/debug blip and selection removal, while executing the existing `ALObjectUpdate::killReachesCache` block unchanged. This retains sender-cache invalidation for refused bytes with culling disabled. A literal upstream `delete_object`-only branch would miss that retained behavior. The prior `killHeldForTeleport` early skip remains before the new guard, preserving its cache and selection semantics. The destination/current-region cache is never substituted for the sender's cache.

No cache generation, UUID ownership, refusal, retirement or recreation implementation changes. The new fixture observes the actual handler's cache-invalidation boundary; the existing cache-recovery fixture separately exercises the production invalidation/replacement lifecycle. These CPU checks do not prove an in-world crossing.

## Focused regression proof

`seated_crossing_kill_contract_test.py` compiles unchanged production bodies for the handler, `killHeldForTeleport`, `killReachesCache`, `isAgentAvatarValid`, `LLViewerObject::getRootEdit`, `LLXform::getRoot` and refusal-query methods. Message transport, live-object deletion, region-cache invalidation, selection and debug drawing are controlled at their existing owner boundaries. No simulator or viewer is started.

Coverage includes root/child/grandchild kills; seating on root/child/grandchild; outgoing/current/unknown senders; normal, first-refused, repeated-refused, discarded and absent cache entries with culling on/off; all teleport-held attachment inputs; invalid/missing/local avatars; known missing/null UUIDs; mixed-message blocks; sender-local-ID selection; destination-cache isolation; root-only logging; and ordinary deletion-before-selection ordering.

## Executed verification — 6 December 2026

Commands run from the isolated issue worktree. Private generated source, logs, local Python environment and ASan/UBSan binaries are under `artifacts/metal/issue-79-seated-crossing/` and are excluded from Git.

| Command | Result |
| --- | --- |
| `python3 indra/newview/tests/seated_crossing_kill_contract_test.py --revision 985b21e751137411656837959a3af9ec63f6c948 --output-dir artifacts/metal/issue-79-seated-crossing/baseline` | **Expected failure, exit 1:** unchanged baseline compiles; final 283 cases / 2,313 checks / 110 behavioral failures. Retained `baseline.log`. Initial 281-case version failed 104 checks; adding nested seating expanded the control. |
| `python3 indra/newview/tests/seated_crossing_kill_contract_test.py --output-dir artifacts/metal/issue-79-seated-crossing/candidate` | **Pass, exit 0:** final 283 cases / 2,313 checks / 0 failures under AddressSanitizer and UndefinedBehaviorSanitizer. Retained `candidate.log`. Initial 281-case version also passed all 2,301 checks. |
| `python3 indra/newview/tests/vocache_recovery_contract_test.py` | **Pass, exit 0:** 102 checks / 0 failures under ASan/UBSan, exercising existing actual cache identity, refusal, invalidation and replacement bodies. |
| `tools/metal/doctor.sh` | **Pass, exit 0:** physical Apple M1 Max device and native toolchain found. Retained `doctor.log`, including existing macOS 27 deprecation warnings for `isLowPower`/`isRemovable`. |
| `python3 -m venv --system-site-packages artifacts/metal/issue-79-seated-crossing/tooling-venv`; task-local `python -m pip install PyYAML` | **Pass, exit 0:** installed PyYAML 6.0.4 in the private environment; global Python packages/settings unchanged. |
| `artifacts/metal/issue-79-seated-crossing/tooling-venv/bin/python -m unittest discover -s tools/metal/tests -v` | **Pass, exit 0:** 287 tests / 1 explicitly optional serialized-fixture skip. Retained `tooling-tests.log`. |
| `python3 indra/newview/tests/seated_crossing_kill_contract_test.py --emit-source artifacts/metal/issue-79-seated-crossing/emitted/seated_crossing_kill_actual.cpp` | **Pass, exit 0:** generated-source mode works without compiling or opening the viewer. |
| `python3 tools/metal/validate_harness.py` | **Pass, exit 0:** 51 required files after adding this ledger. |
| `git diff --check` | **Pass, exit 0.** |

## Integration and remaining acceptance

The integrator owns canonical `tools/metal/build.sh` configuration/build, affected CTests and `tools/metal/verify_app.sh <app>` for the combined source-pinned candidate. The standalone fixture supports `--emit-source`; suggested CTest inputs are both test files plus `llviewermessage.cpp`, `llviewerobject.cpp`, `llviewerobjectlist.cpp`, `llvoavatarself.cpp`, `llvocache.h`, `../llmath/xform.cpp` and `../llprimitive/alobjectupdate.cpp`. No shared build tree was mutated here.

**Not run here:** an in-world vehicle crossing across two regions, actual simulator kill timing, live selection/attachment teardown, and ordinary in-world current-region deletion. Owner/runtime acceptance remains pending; automated checks do not close PPD-787 or establish that every crossing defect is resolved. No viewer was launched or private runtime evidence collected; no decoder identity or in-world success is claimed.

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
