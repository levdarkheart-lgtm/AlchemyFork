# Issue141 — combined club CPU candidate

Tracking: https://github.com/levdarkheart-lgtm/AlchemyFork/issues/141

Owner requests one grouped implementation and one subsequent club CPU/GPU comparison, rather than separate live measurements. Local commits only; no code push, PR, merge or release is authorized. The existing Shadow View Overlap switch remains default OFF.

## Source and lineage

Worktree `/Users/dekstroza/.codex/worktrees/issue-141-club-cpu/Alchemy`, branch `codex/issue-141-club-cpu`, starts from origin/main `b7dfca2d53ef6bc3d3c9a3e16282f3018398cdea`. Commits206be0bf77/90c8d183c5/a1b536c26f/137e271178 preserve the complete local139 baseline and measured review70130 behavior. The tree at137e271178 equals retained139 head2f60bd581d01866c84e36193876100105ddddb05. The retained70130 app is not overwritten.

## Grounding and scope

Issue140's club CPU recording attributes11.201% of main-thread samples to publication observe, with prune nested inside; approximately5.76ms per associated presentation is a sampled attribution, not an already achieved saving. Main scheduler running is98.767%. Geometry rebuilding and markVisible totals include other work and are not wholly removable. GPU metrics exist in the recording but command in-flight envelopes do not establish hardware occupancy or a hard GPU FPS ceiling.

1. Indexed long observer lists, retaining order, call-driven expired-owner cleanup and allocation exception guarantees. Supplied prototype needed corrections at the32-entry duplicate boundary and under duplicate-heavy expiry.
2. Contiguous pointer identity sets for world/shadow capture leases, preserving first-insertion order and immediate rollback.
3. Bounded immediate UI/name buffer reuse only after frame, actual command completion and CPU-write authority checks. No generic resource lifetime weakening.
4. Call-local avatar policy factoring; dynamic settings, mute/friend changes, control avatars and RLVa forbid an indiscriminate per-frame cache.
5. Two bounded FIFO shadow jobs using existing task/context owners. Preserve ordered settlement, cancellation, query-camera drains, publication and CPU timing attribution. DefaultOFF,1024 batch threshold and existing budgets remain.

No Step C quality/filter rewrite, unretained commands or reduced memory tracking. One combined ordinary full suite and focused native correctness qualification precede the owner build. One combined club before/after recording is planned, not yet run.

## Progress and evidence

- M1 Max arm64/macOS27.2.1/Xcode27.2; canonical doctor passes. Pinned submodules initialized. Private evidence root: `/Users/dekstroza/.codex/private/alchemy/issue-141-club-cpu-20261217`.
- 8154cd3d49: contiguous pointer sets; standalone Release and ASan/UBSan tests pass, including randomized differential/rollback and move/reuse.
- 7dda2acdff: corrected observer index. Release and ASan/UBSan14cases/245assertions pass. Private fault matrix41insertion+34transition points and400000operation differential pass. Synthetic timing is not a viewer result.
- Immediate reuse, avatar factoring and two-slot shadow changes are being independently reviewed and integrated. Canonical combined build, full suite, physical GPU, app identity and owner comparison remain NOT RUN.

Prior139 full-suite failure remains retained:819pass/12baseline-classified failures/1skip. Those results are not a pass and are not new141 evidence. See139 ledger and private full-suite triage. No viewer is running during implementation.
