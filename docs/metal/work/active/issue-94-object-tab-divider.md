# Issue94 — Object edit tab divider overflow

## Scope and identity

- Status: owner-verified; authorized publication/PR merge and issue closure.
- GitHub: [issue94](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/94).
- Defect: PPD-825. IDs811–824 are already allocated on the separately published issue68 branch; do not reuse them from this older main register marker.
- Base: current fetched `origin/main` `ff3aae2cdc0c6f7733338cefa661bed401197e0b`.
- Branch: `codex/issue-94-object-tab-divider`, isolated from unrelated dirty root and published issue68 work.
- Owner report: 8 December 2026, switching Build/Edit floater General → Object draws the vertical column divider past the floater bottom into the world. The private macOS screenshot demonstrates the visible overrun, not its producer or exact executable.
- Ownership: root owns edits, defect/current-state/work ledgers and builds. Independent agents inspect original/current UI source and available runtime/build resources read-only.

## Required evidence and acceptance

1. Establish original Alchemy separator/layout and UI-coordinate invariant.
2. Locate the failing current widget/draw geometry or clipping boundary and match it to the reported line. Ordinary UI layout evidence can establish a layout defect; do not guess at a Metal renderer repair.
3. Implement the smallest correction in the established owner. Preserve the separator inside the panel, resizing, other tabs and object-edit functionality. Do not change object content to reproduce the UI defect.
4. Run meaningful affected checks and canonical native/app checks as appropriate. Record exact commands, identities, failures and unrun cases.
5. Prepare a source-pinned local candidate for owner verification; keep issue/PPD open until accepted. No push, main merge or release is authorized by this report.

## Initial observed state

- Host: native arm64, macOS27.2.1 / build26B131.
- Main is unchanged ff3aae2cdc. The separately published issue68 branch contains independent bounds/tooling repairs awaiting owner verification; they are not silently included in this UI branch.
- A native-preview viewer is running. Preserve the owner session; identify its executable/log before read-only runtime observations. No competing viewer launch, Quit or graphics/profile change has been performed.
- Original screenshot and session evidence remain private.

## Commands and findings

- Initial root status: unrelated dirty `codex/home-causal-diagnosis-20261122` / a6089d691c preserved.
- `git fetch origin main`: exit0; exact ff3aae2cdc confirmed.
- `git worktree add -b codex/issue-94-object-tab-divider ... origin/main`: exit0; attached checkout to this chat.
- Original reference: upstream/develop `408fd6c014e6e3b2b90dfe61265f34df0628f450` has the same divider XML, LLViewBorder drawing, LLView following and LLTabContainer page sizing. This is inherited layout behavior; no Metal clipping defect is established.
- Actual source invariant: LLPanel builds children before parenting; LLTabContainer then resizes the authored567-high Object page to456 (container480, top border1, tab23 minus overlap1, bottom border1). Top-only following preserves the divider's500 height and produces top450/bottom−50. The owner's screenshot shows its exact column position and approximately100-display-pixel overrun at2× scale, consistent with those bounds.
- Repair: bind this divider to both panel vertical edges and express its bottom as a parent-relative6-unit inset. Keep top6, left117, zero width and existing line style. At actual pageheight456, its bounds become top450/bottom6, height444. This deliberately replaces the historical61-unit authored bottom gap with an explicit symmetric6-unit inset; it preserves the full column separation without a fixed size or global clipping change.
- No shipping C++/Metal/shader, other widget, object-content or profile change is selected. Canonical build, existing relevant tests and actual tab transition verification are pending.

## Next action

Build the source-pinned local candidate, run affected existing UI checks, and visually verify General → Object → General with the divider confined to its panel. The initially observed owner process exited before log attachment; no normal-Quit claim or collected runtime result is made for it.

## Validation preparation

- Doctor exits0: M1 Max/64GiB, macOS27.2.1, Xcode27.2, CMake4.4.4 and native Metal device. Two existing Swift capability-property deprecation warnings are retained.
- Initial harness correctly rejects an ID gap811–824; preserve the published issue68 records, using pinned public evidence links, without importing their code or changing their states. A subsequent harness run exposes recovery-note line limits. Both failures are retained; compact superseded historical recovery prose into existing source-pinned references, regenerate the defect index and rerun before handoff.
- `xmllint --noout indra/newview/skins/default/xui/en/floater_tools.xml` exits0. No new mirrored layout test is added for this two-attribute correction; existing real UI tests and direct visual checks are selected.
- Native candidate code pin: bb0afef592, planned69871. Canonical tests-mode configure uses a new issue94 build tree and qualified shared OpenHTJ2K/installed pinned ports. No old CMake cache or application objects are copied. The selected existing vcpkg toolchain is explicitly supported by BootstrapVcpkg.cmake; manifest installation is disabled for read-only reuse of already pinned installed ports.

## Owner continuation and baseline reproduction — 8 December

- Owner explicitly authorizes autonomous completion, branch/issue/PR, push, merge and closure once the fix is verified and ready. This supersedes the earlier local-only handoff boundary for issue94 alone. It does not authorize unrelated PR93 changes or a release.
- Baseline69839/01c991f393/executable505bbd1489 is application-code identical to mainff3. Direct normal-profile saved login succeeds asPID86341 with continuous actual-log watch, soleOpenHTJ2K proof and full-screen world/Edit UI observation. General has no stray separator; returning to Object reproduces the overrun. No object-content edit is performed. Candidate69871 has not yet been launched.
- Baseline normal CmdQ exits0 withGoodbye; exact process and children are absent. Watcher returns2/process_identity_unavailable at final identity check, but its entire1483255-byte raw copy equals the final viewer log, includingQuit;0unwatched tail bytes and0ERROR/FATAL. Preserve the nonzero watcher receipt without claiming the helper passed. Existing material/texture403/404 and poll failures remain separate; main-completion failed counters stay0.
- A first detached launch was terminated with its short-lived command before useful log/UI evidence; no result is claimed. The second parent-owned launch above is the actual baseline.
- Default-all native build was interrupted deliberately (exit130) after preserving completed objects; focused canonical `build --target alchemy-bin llui_tests` continues in the same issue94 build tree to avoid unrelated tests. This is not a compiler failure.
- Early CTest invocation before LLUI executable linking exits8 with all3testsNotRun; no assertion ran. Retain the receipt and rerun after the focused build completes.

## Corrective qualification and owner acceptance

- Canonical configure exits0 in a new tests-mode build tree. Focused canonical `AL_METAL_MODE=tests AL_METAL_JOBS=6 tools/metal/build.sh build --target alchemy-bin llui_tests` exits0; no compiler errors. Its required post-link staging/signing completes. The earlier deliberate default-all interruption remains recorded separately.
- `AL_METAL_MODE=tests tools/metal/build.sh test -R '^llui_tests/(llview_test|llxuiparser_test|alxuilint_test)$'`: all3 pass, no skips. This reruns the initialNotRun attempt only after the actual test executable exists.
- `verify_app.sh`:346Mach-O files, allARM64. Deep/strict codesign verification exits0. `verify_release.py` validates embeddedbb0afef592, native imports, actual OpenHT receipt/compiled engine, three owned app bundles, licensing and version26.4.0.69871. An initial verifier-only alpha0 argument is invalid; its failed receipt is preserved and the valid alpha1-shaped local verification argument passes. Neither argument creates a tag or publishes a release.
- Executable SHA256: `81261b53df140b71560c00e72238022349128f2948740075024b4de27384d39f`. Actual staged XML has follows top|bottom|left, top6, bottom−6, width0. Application/test source remains exactlybb0afef592; subsequent changes are evidence/records only.
- Actual candidatePID1394/window69871 uses the normal profile and saved credentials, exact executable and actual opened private log, with runtime OpenHTJ2K0.27 decode. Native screenshot dimensions are3456×1980. In-world Edit General → Object → General → Object observations show the retained vertical divider ending inside the floater with its bottom inset, and no General overrun. The automated candidate observation uses no selection; source shows the divider is not changed by selection. The owner then personally checks the candidate and explicitly confirms “looks good, i checked” and “fixed”.
- Some native coordinate automation selects unrelated controls; no object fields or content are modified. Keyboard focus/tab navigation supplies the actual verified transition. A later Midday-shortcut attempt is refused because the owner changed the UI, so no successful Midday readback or world-pixel parity is claimed. This is a bounded UI-layout repair, not a graphics/world-quality comparison.
- Candidate continuous watch is active, actual log/executable FDs are joined, and zeroERROR/FATAL are observed at acceptance. Known asset/poll warnings remain visible and separate from UI correctness. Private logs/screenshots/helpers are not committed or uploaded.
- The owner explicitly authorized autonomous push, PR merge and closure once ready, then personally accepted69871. No further permission question is required. Publication uses the final cleaned diff and an expected-head merge guard; source/main/CI receipt is recorded on GitHub94.

## Final boundary

Publication/closure of the verified two-attribute repair are explicitly authorized. [PR95](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/95) and GitHub94 retain the final guarded merge/source receipt; do not restart completed build or owner review from historical instructions. Keep unrelated issue68 implementation/PR93 untouched; only its already-public defect histories are preserved to prevent ID reuse. No new debug instrumentation, shipping helper/test framework, shader or preference is included. No release is requested. Preserve the accepted running candidate while the owner is using it; its existing read-only log watcher remains until normal exit.
