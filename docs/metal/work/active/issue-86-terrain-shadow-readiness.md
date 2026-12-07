# Issue86 — terrain-shadow readiness

[Issue86](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/86), PPD805.

## Scope and baseline

Fetched main `7101b076afacf38242df26d15cb73d31b70e45ab` on 2026-12-07;
branch `codex/issue-86-terrain-shadow-readiness`, isolated worktree of that name.
Root owns production/header/pipeline/docs; test agent owns the two existing
shadow preflight/admission tests. Separate reviewer is read-only. Source/test
preflight bodies equal observed owner candidate69821/code49810d07fd. In-flight
HDR work stays separate and must be preserved in any combined review candidate.
No push, default-branch merge or release authorization is inferred.

PPD805 was registered on the local HDR branch before this task. IDs793–804 are
allocated by separate issue58/61 work, not reused here;806 is the next free ID.

## Observed evidence and invariant

Owner session20261207T094415Z, fixed cutoff09:56:42Z: three probe CPU shadow
captures fail with missing_buffer, presence63/observed0 (face/drawable/object/
patch/surface/region exist; buffer absent). Main failed views, sampled main
admission failures/cancels and scheduler failures are zero. Stable three after
09:51:03; visible impact, per-view recovery and HDR causality are unproved.
Raw logs remain private under the69821 candidate run; no new scene collection.

Original1eb44bbd1bdc76d0100c75699bad1fb337e8cb45:
LLDrawPoolTerrain::renderShadow/drawLoop calls LLFace::renderIndexed
(llface.cpp1969), which emits nothing without a vertex buffer. Native classic-lit
terrain already preserves that narrow omission. Native terrain-shadow preflight
currently invalidates the entire capture/clears valid preceding batches.

Terrain caster hashes include every face and readiness-dependent geometry. Keep
those cache dependencies and expected totals. Track omitted sources separately
from drawable source/merged record counts; final reconciliation must account for
both without submitting a fabricated batch. Preserve owner checks, current height
publication, nonnull native preparation, geometry/numeric validation, resource
lifetimes, quality settings and genuine failure/cancellation behavior.

## Verification and next action

Before repair: independent source/accounting review complete; exact original
null-buffer behavior inspected. Actual-body regression and admission tests are
being prepared, including prefix preservation, ready/unready/ready, earlier owner
failure, later true failure, invalid admission, exact expected counts, reset and
opaque merge barrier. Baseline-red, corrected tests, canonical build/app checks
are not_run. Owner's existing running viewer remains unchanged.

Next: execute failing controls, implement bounded omission/accounting, qualify
focused CPU/native checks and prepare a source-pinned local review candidate.
Runtime owner verification and visual acceptance remain pending; no FPS claim.

## Focused actual-source control — 2026-12-07

The actual unmodified preflight body plus new accounting API compiles/links0 and
fails14assertions across2of12cases (356total). This explicitly preserves the
bad prefix-clearing behavior as a failing control. Narrow corrected preflight
compiles/links0 and passes458assertions/12cases. This standalone CPU runner uses
the canonical Release test compiler flags and pinned Catch2 archive from the
existing HDR build, with the issue86 actual source/includes. It does not claim a
complete new-main app build or physical GPU execution.

Private exact argv and baseline/fixed build/test logs:
`/Users/dekstroza/.codex/private/alchemy/issue86/`.
`tools/metal/doctor.sh` exit0: M1Max/ARM64/macOS27.2.1/Xcode27.2/SDK toolchain;
its two existing Swift deprecated-property warnings are retained in the log.

Original owner69821 session ends normally on its own by10:11:10Z with safeQuit
and no fatal/crash indication. Root left its viewer/profile untouched. The
follow-up review must preserve the complete69821 HDR source lineage rather than
replace it with a main-only build. Focused all-omitted physical clear coverage
is being added; canonical combined build/native/app checks remain pending.

The first documentation harness run fails on deliberate branch-local ID gaps
(793–804 live on issue58/61) and recovery-document length after adding task text.
No test or renderer failure is implied. Integrate the existing HDR lineage for
the combined local candidate, preserve all allocated records/history and shorten
the new recovery pointer; rerun the harness before delivery.
