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
- 269ea21a75 integrates the two-slot FIFO. 18b4b5131a/3475b04fd1 integrate call-local avatar factoring and canonical wiring. 987420330e/3074638c8f integrate bounded immediate stores and the reviewed detach/accounting-mode corrections. Read-only independent reviews found no remaining concrete blockers.

Prior139 full-suite failure remains retained:819pass/12baseline-classified failures/1skip. Those results are not a pass and are not new141 evidence. See139 ledger and private full-suite triage. No viewer is running during implementation.

## Combined qualification — 70141

Final application/test source: `f6ed08cc9432800dac4cfda619fa854fa050d9bf`.
Version26.4.0.70141, channel Alchemy Club CPU Review, canonical tests mode/Release,
build tree `build-Darwin-ninja-os-arm64-issue141`. Both canonical configure/build
commands pass on the local M1 Max; no copied CMake cache/object files. Inputs use
the shared provenance-checked pinned OpenHTJ2K/template bootstrap.

Canonical command environment uses the main checkout venv/bin, /opt/homebrew/bin
and system tools; `AL_METAL_MODE=tests`, `AL_METAL_BUILD_DIR=build-Darwin-ninja-os-arm64-issue141`,
`AL_METAL_DEPS_DIR=/Users/dekstroza/Programming/AI/Secondlife/Alchemy/.cache/alchemy-deps`,
`AL_METAL_CHANNEL='Alchemy Club CPU Review'`, `AL_METAL_JOBS=6`.
Commands: `tools/metal/build.sh configure`; `tools/metal/build.sh build`;
`tools/metal/build.sh test --parallel 1 -R <14 affected source-file filters>`
with MTL_DEBUG_LAYER=1 and MTL_SHADER_VALIDATION=1; then
`tools/metal/build.sh test --parallel 2 --output-junit <private full-suite.xml>`.
Exact filters/arguments/exits/durations are retained in private qualification-results.json.

All14 focused CPU/native suites pass in14.57s: observer lists, pointer identities,
avatar policy, CPU shadow accounting, resource planning CPU/native, shadow capture,
preparation/publication/context/task, immediate/ordinary vertex publication and
buffer storage. New same-group two-slot native cases run; native pixel/query,
completion/cancellation and delayed-reader checks pass. These fixtures do not
establish full-scene HDR parity or club performance.

Full ordinary suite:869 registered,34 manual/combined_pending excluded,835 run:
**822 passed,12 failed,1 CoreAudio skip**, exit8. The12 failing entry names match
the retained139 baseline; full assertions/signature comparison is retained
privately. The run is not green and baseline failures are not waived.
`python3 tools/metal/validate_harness.py`, `python3 tools/metal/audit_gl.py --mode strict`
and `git diff --check` pass. Tools/production Python were not changed.

## Review corrections and failed controls

Observer prototype duplicate-at32 allocation and duplicate-heavy weak expiry were
corrected before integration. Immediate prototype reuse incorrectly admitted
accounting_only mode, whose allocation views do not prove command uses; pooling
now requires enabled tracking. Detach must preserve unresolved raw frame pointers:
old-epoch entries remain charged under the16MiB/2048 bounds until independently
safe, then retire rather than reuse. Oversized requests retain exact-size allocation.
The unused reuse statistic was removed; no additional hot-path timing/logging was added.

First integrated70140 built and passed13/14 focused suites. A new fixture's last
assertion expected a112-byte COW replacement to return from a256-byte size class.
Test-onlyf6ed08cc94 separates that subcase onto a fresh immediate producer, retaining
both no-early-reuse and exact-identity-after-completion assertions. The native copy,
CPU lease and publication checks remain. Independent review confirms this is a
setup correction; production logic is unchanged. The failed70140 logs/XML and
initial static-app receipts are retained separately, not overwritten as passing.

## App identity

App: `build-Darwin-ninja-os-arm64-issue141/newview/Release/Alchemy Club CPU Review.app`.
Executable SHA256 `3eec995d8bada23678b44b3bc6f516ac94bc428ee58465d422d7dc1599fc1038`;
ARM64 UUID `1C837C70-FE6B-3927-9AED-1C48080A8806`.
Built/test/app built-in metallibs all equal
`6248df7251016bcb1670f8e6d0f44280040c207166d5f0f965e8d33fecb39c1a`,
identical to retained70130. No shader code/math changes.
`tools/metal/verify_app.sh <app>` passes346 ARM64 slices;
`codesign --verify --deep --strict <app>` passes (ad-hoc, no notarization claim).
`tools/metal/verify_release.py <app> --source-sha f6ed08cc9432800dac4cfda619fa854fa050d9bf
--tag 26.4.0.70141-alpha1 --openht-receipt <pinned receipt> --output <private JSON>`
passes source, owned imports, compiled feature and sole OpenHTJ2K checks. The alpha
tag is a static verifier argument only: no tag/release was created or published.
No separate dSYM was produced in the Release output; executable UUID is recorded.

## Next owner boundary

One grouped comparison remains **NOT RUN**: retained70130/overlapOFF versus
70141/overlapON, same club view/settings and one30-second Overview recording per
arm. Keep interpolation/probe walkOFF and the owner's actual effective settings
matched. Owner handles login/view; do not move avatar or reset their environment.
Before launch, verify exact executable and actual OpenHTJ2K startup identity and
start byte-zero log review through Quit. No viewer has been launched for141 yet.

Private measurement-plan/PLAN.md pins both apps and bounded collection. Its private
collector copy corrects only the native metric-name fmt lookup; numeric units,
PID/ref handling and historical failed receipts are preserved. Offline extraction
is tested, new recording is not. GPU in-flight envelopes remain distinct from
hardware occupancy. No live FPS/CPU saving or owner acceptance is claimed.

Three completed141 helper worktrees were removed after integration; their branches
and commits remain. Root candidate and old70130 remain. Local only; issue141 stays
open pending owner review. No code push/PR/merge/release is authorized.
