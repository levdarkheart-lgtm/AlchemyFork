# Issue38 — configurable Aurora Temporal sharpening

Issue: https://github.com/levdarkheart-lgtm/AlchemyFork/issues/38
Base: current main94b3b07c893d53ef5521d7ed748ccd6bed6782c0.
Branch: codex/issue-38-aurora-sharpening, isolated sibling worktree.

## Owner request and authorization

Implement a0–100% Aurora Temporal sharpening slider, default80%,0% genuinely
bypassing RCAS, like original Aurora. Build an exact candidate for owner testing.
Owner explicitly requests separate public issue and pushed work branch with
progress updates; this permits that scoped pre-acceptance branch publication.
It does not authorize main merge, closing an untested enhancement or another
release. Clean production code and meaningful regressions only; no investigation
instrumentation. Existing311/691/697 remain open; no unrelated MetalFX change.

Alpha11 release is already dispatched separately: run46533574263, source94b3,
tag26.4.0.69718-alpha11, publish=true. This feature branch cannot affect it.

## Upstream mapping and initial source observations

Pinned Aurora ee458fbf1d95e98c5b3a55c0027a523bb28d7e7f viewer setting defaults
fsr_sharpness80;0 maps to None,positivepercent to normalized Some. Actual renderer
calls RCAS only when FSR is active and sharpening is Some. Rust rcas_scale maps
positive normalized strength to exp2(2*strength-2);Some(0) is not Off.
The existing native translated accumulate library already contains fs_rcas, but
the host creates/runs only accumulation and unsharpened output. The current native
u.rcas=.25 is unused and does not enable the pass. Existing Aurora frame/encode
interface can carry per-frame normalized sharpness, avoiding an unrelated graphics
configuration framework or new renderer backend.

RCAS remains within the ordered main-world graph before glow-alpha resolve and
native UI. Preserve temporal history/commit/cancellation, effective exposure,
transparency reactivity, depth/motion, output-alpha and supported-mode behavior.
Original capture/quality notes remain historical; no new FPS or quality acceptance
is inferred from enabling a post-filter. Slider affects effective Aurora only;
separate saved normal CAS preference and fallback behavior remain intact.

## Ownership and validation plan

Root owns main pipeline integration, shared build/CMake, register/state/ledger,
GitHub progress and the sole canonical build/delivery. Independent renderer agent
owns Aurora header/host and affected native RCAS correctness tests. Independent
UI agent owns settings/preferences/status/preset wiring and meaningful existing
preference regressions. Independent read-only research checks public MetalFX
sharpness controls; that question does not authorize new MetalFX filters.

Check actual0/80/100 rendered output, upstream mapping,0-pass bypass, positive
pass execution, glow/depth/history preservation and live strength changes. Cover
preset/cancel/reopen and effective/fallback UI state; retain normal CAS/MetalFX
behavior. Run canonical doctor/build, affected native API/GPU tests, app/source/
OpenHT/signature verification, harness and tests appropriate to any tool changes.
Stage a new source-pinned candidate and preserve prior apps/settings/cache.
Owner world acceptance remains pending; issue/branch progress stays explicit.
