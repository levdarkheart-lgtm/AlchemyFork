# Issue86 — terrain-shadow readiness

[Issue86](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/86), PPD805.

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

## Qualified local review — candidate69825

Main-based source patch `bd9c4e1431` is separable. Local integration
`70e75746ce46c129013b6e6d803610dc2139e9ea` preserves all in-flight HDR217fb
source/history, resolving the documentation allocation gaps rather than reusing
IDs or delivering an older main-only viewer. Only five native/test files differ
from217fb; no shader, cache/hash, environment, graphics setting or decoder change.
The existing HDR worktree is clean/detached at70e for canonical build-cache
ownership; its original issue61 branch217fb is preserved. The issue86 worktree
owns the active review branch and documentation updates.

Commands executed on M1Max/ARM64/macOS27.2.1/Xcode27.2:

- `tools/metal/doctor.sh`:0 (existing Swift property deprecation warnings).
- `AL_METAL_MODE=tests AL_METAL_CONFIG=Release AL_METAL_JOBS=6 tools/metal/build.sh build --target llrender_tests almetal_tests alchemy-bin`:0.
- `MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1 AL_METAL_MODE=tests AL_METAL_CONFIG=Release tools/metal/build.sh test -R '^(llrender_tests/(alpipeline_shadow_terrain_preflight_test|alterrainsurfacemaps_readiness_test|alshadow_height_publication_metal_test)|almetal_tests/almetal_shadow_capture_test)$'`:0;4/4suites,27cases/10497assertions, no skips. API validation startup observed.
- Physical normal/reverseZ populated→all-omitted overwrite, explicit batch commit,
  successful settlement/idle and every-pixel far-depth readback pass. Drawable/
  merge counts stay truthful; invalid admission and real preparation failures reject.
- `tools/metal/verify_app.sh <built app>`:0;346Mach-O images ARM64-only.
- `python3 tools/metal/verify_release.py <review app> --source-sha 70e75746ce46c129013b6e6d803610dc2139e9ea --tag 26.4.0.69825-alpha1 --openht-receipt .cache/alchemy-deps/openhtj2k/build-receipt.json --output <private receipt>`:0; actual embedded source/sole decoder provenance/owned imports verified. Tag is a validator input only; no Git tag/release created.
- `codesign --verify --deep --strict <review app>`:0; ad-hoc signing only.
- `python3 tools/metal/validate_harness.py`:0 after preserving allocated history
  and compacting recovery pointers; initial failed branch-local run retained.
- `git diff --check`:0. Independent final source review has no blocking findings.

Retained app:
`/Users/dekstroza/Alchemy-candidates/issue-86-terrain-shadow-review-20261207/Alchemy HDR Review.app`.
Version26.4.0.69825; executableSHA256
`11eb62f67817adcc84a20918576cad416c7b5ecd7af93d7ad01227c2b2ac96cc`.
Built-in metallib byte-identical to owner69821. `DELIVERY.json` and the executable
`Start Viewer.command` preserve the established Python wrapper, remembered
profile/login, Home destination and continuous log watch; no functional graphics
overrides or experimental renderer flags. Older69821 remains untouched.

No new viewer run performed. PPD805 is ready_for_owner, not closed. Check normal
terrain movement/loading in the owner review, observe omissions versus true
failures and obtain runtime/visual confirmation. No FPS or HDR precision claim;
PPD800 remains open and unchanged. Nothing pushed or merged to main.

`dsymutil` exits0; final executable/dSYM UUID match `D18B7111-1EC1-32F2-A1F8-2FBC5B7D6AED`.
Matching symbols are retained beside the separate review app; no intermediate
UUID result is used. See DELIVERY.json for DWARF hash.

## Owner runtime follow-up — transient input report

Owner starts69825 through the established .command at10:21:22Z, PID30854,
watcher30855 bound to exact executable from byte zero. Owner reports arrows do
not turn, then start working after a delay. PPD806 records this unproved startup
input symptom separately; no keyboard/profile/session intervention is made.
AX at inspection shows the viewer standard window focused. Startup reaches
STATE_STARTED10:21:38Z; no key/focus warnings or ERROR/FATAL through10:24:11Z.
The onset/recovery time is not measured, so startup completion is not an
attribution. Source/log review only; existing live watcher remains active.
PPD805 is not owner-accepted by this report; no terrain-preflight events are
observed yet, so absence of failures is not corrective reproduction proof.

## Owner final log audit — 2026-12-07

Owner says tested69825 seems fine unless the log reveals a problem. Exact
source70e/executable11eb normal-profile runs102122Z and102710Z are both closed,
with byte-zero watches ending process_absent/safeQuit,0ERROR/FATAL and no sampled
GPU completion failures. Private per-run owner-final-renderer-audit.json binds
these completed logs; no new run/build/settings change is performed.

| Observation | 102122Z | 102710Z |
| --- | --- | --- |
| Main/probe CPU shadow failures |31/0|0/0|
| Logical main failed/canceled |0/31|0/0|
| Main lighting projector-validation warnings |2|0|
| Hero post-publication rejection warnings |6|0|
| Nonfinite-origin reset warnings |31|0|
| Terrain-shadow preflight failures / omission census |0/no events|0/2omissions|
| Normal Quit / ERROR-FATAL |yes/0|yes/0|

The second run positively exercises the fixed PPD805 condition: two unready faces
are omitted and actual shadow/main transactions remain valid. The first run's
10:25:42–43 burst is separate PPD807: projector-shadow incompatibility, CPU output
admission and nonfinite origin need field/producer attribution. Their common
cause, visible impact and relation to movement/HDR/805/input are unproved.
Preserve genuine failure guards. PPD781's accepted directional repair stays
closed; PPD806 input recovery remains causeunknown. Existing asset/network
warnings are being independently classified. No whole-log-clean or unconditional
candidate/HDR acceptance, code push or main merge is claimed.

Independent warning review retains existing PPD774 material/texture403 leads
(first/latest material28/51, exhausted6/1, texture4036/13), no404 or malformed-poll
rows. Counts span overlapping request/retry layers and are not matched rates.
Known294old-region cleanup,695null-landmark and482shutdown worker residue remain.
A simulator-reported teleport refusal and its deprecated-location fallback do
not prove a new viewer defect. One modal-stack warning and one dummy-control
lookup are retained as unproved UI leads; do not silently classify them repaired
or attribute them to805. These are lower priority than reproduced807; private
logs remain the source for any focused continuation. No network/UI fix selected.

Source review maps807 to `validProjectorShadows` (`almetalworld.cpp12668`), whose
resource/constants predicates do not report the failed operand. `pipeline.cpp13759`
is prepared-source opaque admission; `llcoordframe.cpp199` proves a nonfinite
origin reached its vector overload. Projector FOV/scale/transform calculation at
pipeline28497 has no intervening finite/range guard before shadow-camera origin.
That is a bounded lead, not evidence that a specific input caused this incident.
Hero complete1/firstline0/post_attempted0/base1/composed0 supports unavailable post
publication downstream, without proving a shared cause. Exact runtime70e native
files are unchanged. Next807 work needs the actual rejected input/producer;
keep accepted781 and fixed805 guards intact.

## Owner acceptance and integration authorization — 2026-12-07

Owner explicitly accepts the tested69825 HDR+terrain work, requests merging it to
main and updating the issues. Candidate70e application/tools source is unchanged
through the subsequent evidence commits. Publish the scoped branch/PR and perform
a guarded main merge after final cleanup and base/head/required-gate checks.
Preserve open800/806/807 and all failed/unrun evidence; no release is authorized.

## Observed publication receipt — 2026-12-07

[PR87](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/87) merges expected head
`6aedd96117f02af323a7602ba0fe0e03cc2769af` into exact base7101b076af as
main`12be5c9111b97f2a4782e7b99059ebdd7f613335`. Fetched main has the reviewed tree and
application/test/tools match accepted69825/source70e. Cleanup review passes;
no temporary shipping path/private artifact. No rulesets/protected-branch
required checks exist. Hosted documentation/native jobs were in progress at
merge and are not represented as passed. Issues61/86 are closed/completed with
full results; roadmap57 is updated. Open88/89/90 retain800/806/807 respectively.
The owner also requests stale75–82 bodies be corrected: all8 now show actual
accepted implementation, PR84/main7101b0, source-pinned checks, historical plans
and explicitly unrun cells. Independent readback verifies all bodies/state.
No release, tag, private capture upload or new viewer run performed.
