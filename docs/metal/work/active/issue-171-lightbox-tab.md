# Issue171 — Lightbox Tab traversal

Issue: https://github.com/levdarkheart-lgtm/AlchemyFork/issues/171. PPD873.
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
