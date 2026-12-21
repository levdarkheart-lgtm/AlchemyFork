---
name: viewer-session
description: Identify, launch, reuse, arrange and close the intended Alchemy viewer session on macOS. Use for login-screen smoke or an authorized attended session; scene comparisons also require visual-regression.
---

# Exact viewer session

**Owner requirement, 2026-12-03:** every viewer run includes continuous log watch
from startup through Quit/crash. For an existing session, verify its exact
PID/executable/log, scan existing contents, then follow new entries. Review
warning families, renderer failure counters and lifecycle during the run; retain
private raw evidence and report monitoring gaps. Classify expected messages only
from actual caller/context proof, never blanket-ignore timeouts or severities.
See [the maintained log-watch contract](../../../docs/DIAGNOSTICS.md).


Inputs: intended `.app` or executable, expected executable hash/version/source,
profile, window/fullscreen state and readiness goal. Discover candidate paths from
[build instructions](../../../doc/BUILD.md) or an explicit receipt; never choose an
app from its registered display name. Prerequisites: native macOS, Python3, and a
GUI control surface only when window manipulation or attended steps are needed.

## Owner session defaults — 2026-12-01

Owner offline-analysis default (2026-12-02): after all required live captures are
saved, normally quit the authorized test viewer and verify kernel exit before
replay/profiling. Free its CPU/GPU/memory rather than leaving it idle during
offline analysis. Retain a session only when the next selected diagnostic needs
it or the owner directs otherwise; preserve other applications and sessions.

For ordinary authorized viewer testing and benchmarks, use the existing normal
AlchemyNext profile with remembered login, preferences and cache. Use an empty
isolated profile only for an explicitly selected isolation/clean-start task.
Never copy credentials. The repository launch/launch-smoke helpers force an
isolated profile; normal-profile sessions need an exact-binary direct launch
without ALCHEMYNEXT_USER_DIR or preset/session/graphics overrides.

Every test session uses **native fullscreen and World → Environment → Midday**,
unless the owner selects another setup. Verify live fullscreen/drawable size and
Midday each run rather than assuming saved settings applied. When the owner has
prepared Home/camera/settings and says ready, preserve that preparation and
proceed without another setup question. Keep exact app/PID/source/PNJ2K and
actual-profile evidence; never label a normal-profile session isolated or claim
that the isolated-only preflight attests it. The isolated workflow below remains
for tasks that actually require isolation.

For issue 46 the owner authorizes autonomous continuation, normal-profile saved
login and navigation to the supplied three scenes. Private destinations are in
`/Users/dekstroza/.codex/private/alchemy/issue-46-scene-access.json`; never publish
them. Do not record camera position or avatar counts, or gate work on exact
coordinates/poses/population. Confirm the intended scene is reached normally.
Fullscreen and actively applied Midday are the comparison setup. Midday is not an
optimization target: preserve all environments and use focused regional/non-Midday
correctness checks when affected. Reuse existing evidence; further captures must
answer a specific question or validate a candidate, not restart general profiling.

1. Inspect process state before launch. Respect an existing authorized session;
   identify its kernel executable and profile before reuse. Never kill another
   session or launch a competing viewer sharing its settings/cache/GPU silently.
2. `python3 tools/metal/viewer_session.py identity --binary "$APP"` resolves
   CFBundleExecutable and SHA256. Match this identity with source/build/shader
   provenance, using `viewer-build` when verification is needed. A Git SHA alone
   does not identify the executable or actual sole production PNJ2K pixel decoder.
   Verify the engine-info/runtime decoder identity before collecting evidence;
   OpenHTJ2K is a test/benchmark reference, not a runtime viewer option.
3. For isolated login-screen smoke use `launch-smoke --binary "$APP"
   --expected-sha256 "$HASH" --run-dir "$RUN"`, first with `--dry-run`.
   RUN must be new and absolute. It creates a private `profile` and sets
   `ALCHEMYNEXT_USER_DIR`; no account data is copied. Optional `--settings` takes
   an LLSD session override. For a scene profile, use the `launch --config` mode
   described in [session reference](references/session.md).
4. Process launch is not readiness. `status --run-dir "$RUN"` verifies recorded
   PID/start identity and executable. Observe the login/world UI and actual
   profile/log opening. For isolated Computer Use binding run
   `tools/metal/cua_preflight.py` with exact app, profile, version and hash.
   For both `launch` and `launch-smoke`, pass `--log-file "$RUN/viewer.log"`.
   Preflight defaults to `PROFILE/logs/Alchemy.log` only for viewers actually
   launched with that log. The selected log must be open by the
   target process and identify its own path; ordinary owner profiles remain refused.
5. Bind the GUI by exact app/PID. Apply the requested window/fullscreen state
   through available accessibility/UI controls, then inspect actual window and
   drawable dimensions/display scale. A startup setting or screenshot file size
   alone does not establish rendered dimensions. Do not reuse old GUI coordinates.
6. Hand necessary login/teleport/account steps to the owner if this task has no
   authorization or means to perform them. Continue independent offline work.
   Reuse existing authorized login only within its agreed scope. Do not place
   credentials in commands, config, logs or repository files.

Success evidence: exact app/executable/hash, source/decoder/shader identities as
required by the task, running PID/profile, observed readiness and window dimensions,
and private receipt path. A login-screen smoke establishes no in-world rendering.
On mismatch or startup failure keep stdout/log/receipt and stop that launch; do not
substitute another app. The helper does not attest login, camera or dimensions.

Cleanup: prefer normal UI Quit of the owned process. After submitting Quit,
verify exit through CLI PID/start/path and log checks. Do not call app AX/state
APIs after it may have exited: those observations can relaunch the application
with its ordinary profile and invalidate cleanup attribution. A later process
requires a new identity/ownership check; do not assume who launched it.
`close --run-dir "$RUN"`
sends bounded SIGTERM only when its receipt proves ownership and PID/start/path
still match; it never force kills. It refuses older receipts without ownership.
Do not close a reused owner session without authorization. Retain isolated profile
and logs privately as evidence; no normal profile settings were changed. If the
workflow changed a reused profile/window, record previous values and restore them,
then verify restoration. Do not delete captures or accounts as cleanup.
