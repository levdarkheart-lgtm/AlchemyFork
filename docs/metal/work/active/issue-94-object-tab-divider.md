# Issue94 — Object edit tab divider overflow

## Scope and identity

- Status: investigating; owner-reported visual defect, no attributed repair yet.
- GitHub: [issue94](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/94).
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
