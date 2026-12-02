# Issue 46 — Home main-lighting candidate evaluation

The existing combined-lighting route runs successfully at Home and removes three
main-lighting render encoders. **This comparison demonstrates no speedup.** The
owner explicitly requests retaining the candidate regardless, for personal review
after work. Its app and named launcher are preserved locally. No renderer source
or production default is changed; findings publication does not promote it.

This continues [Task 2](../work/active/issue-46-task-2-render-passes.md), separately
from the [qualified HUD-report crash workaround](issue-46-hud-crash-workaround-20261202.md).
The original [complete Home frame/source map](issue-46-home-frame-encoding-20261202.md)
already established base→sky→point→projector on the same HDR allocation, including
the required downstream water/haze/refraction boundaries. No new broad scene
collection was needed.

## Candidate and correctness gate

Exact app26.4.0.69791, embedded source
`2521868948c34ceeabc6aee32a29540ba9f5ecf0`, executable SHA256
`aa7ad6c053469f7e7a1465090f9a05176eb32e539794d8fe81ff5615396786e7`.
Its complete application tree `d87cd79c3fd57c951e01a85609e3a82e40ba0e39` equals
current main `e05edc92b665ff324b98b33909491c35ae307173`. M1Max/64GiB,
macOS27.2.1(26B131), Xcode27.2(27B52). Sole runtime pixel decoder is OpenHTJ2K0.27.0.

Only `RenderMetalMainLightingRenderPass` changes: A=0, B=1. It is an existing
nonpersistent/default-off control selecting `renderMainLightingChain`, rather
than a new shader or architecture. Source review confirms eager compatible PSOs,
same native shader arithmetic, ordered sky/point/projector helpers, explicit
always-pass/no-write additive depth state and carried depth/stencil. Structural
decline uses exact staged serial inputs before a prefix; failure after encoding
poisons/cancels the transaction. Probe/snapshot/excluded owners keep their route.
The repaired historical PPD-308 is distinct from rejected PPD-307 overlap work.

Inherited reference `65c39b7bad928e165f1acdc0cbf39478e017ef1d` already accumulates
base, clear-depth sky and additive local/projector contributions into one bound
color target (`pipeline.cpp:11819–11885,12141,12179`). Its volume/fullscreen light
subgroups differ from today's native helper grouping. Preserve today's accepted
native modern-sky helper and point→projector order, not newer upstream shaders.
The relevant native order/state is `almetalworld.cpp:27134–27156`, with compound
failure handling at26666–26705 and caller staging/settlement at
`pipeline.cpp:17978–18066,18410–18450`.

Fresh `tools/metal/doctor.sh` exits0. Canonical `tools/metal/build.sh build --target
almetal_tests` exits0 using the existing Release configuration and four jobs.
`tools/metal/build.sh test -R` selects six suites: main lighting renderpass,
sky modernization, submission owner, borrowed target, base-lighting fastpath and
probe-lighting fusion. All six pass with `MTL_DEBUG_LAYER=1` and
`MTL_SHADER_VALIDATION=1`, HUD/capture absent. This includes actual serial/combined
GPU color/depth/stencil and encoder-census tests, not only compilation.
Exact app verification exits0:346ARM64 Mach-O slices,0invalid. The preserved review
copy has the identical executable hash and passes strict/deep signature checking.

Coverage limit: existing compound-chain fixtures use legacy environment input;
they do not directly cover active reflection-probe arrays through that entry
point. Separate probe suites and a Home visual sanity check do not erase this
gap. Regional/night, other scenes, motion/loading and owner acceptance remain
necessary before a production decision.

## Focused same-process A/B/B/A result

PID49687 uses the normal profile/cache and saved Home login, native fullscreen
3456×2168, actively applied Midday, Spatial2592×1626→3456×2168. No post-login
navigation or camera movement after setup; no camera coordinates/avatar counts
recorded. HUD/Insights stay on; optional encoder timing, capture and API/shader
validation are absent. Own stage counters/family-split diagnostics stay unarmed.
All45 live controls match, apart from the intended selector. An idle LEAP bridge
changes/reads it between windows, without continuous in-window viewer queries.
No builds or GPU tests run during the recordings.

Four30-second reports retain actual integer frame intervals from the HTML's
`frameintervaldata` array. Units are nanoseconds, checked against the displayed
distribution average. R7 percentiles below use those raw values, not rounded
histogram bins. Report frame totals and interval populations differ; retain both.

| Cell | Route | Report frames / raw intervals | Mean interval ms | p50 ms | p95 ms | p99 ms | Mean render encoders |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| A1 | Separate | 603 / 602 | 49.868 | 50.000 | 50.000 | 58.333 | 48 |
| B1 | Combined | 588 / 588 | 50.971 | 50.000 | 54.166 | 58.333 | 45 |
| B2 | Combined | 570 / 570 | 52.580 | 54.166 | 58.333 | 58.333 | 45 |
| A2 | Separate | 580 / 580 | 51.681 | 50.000 | 54.167 | 58.333 | 48 |

Raw interval spans are30.020679/29.970667/29.970662/29.974848seconds, respectively;
the report's requested/rounded duration is not invented timestamp coverage.
Distribution averages are used here; the separate Metrics table can differ
slightly after rounding/aggregation (for example B1 shows50.98ms there).

B1 is2.21% slower than A1 but1.37% faster than A2. B2 is5.44% slower than A1 and
1.74% slower than A2. The control itself drifts3.64% from A1 to A2. These changing
live windows establish neither a reliable improvement nor an exact causal
regression. Controls are not pooled to manufacture a favorable result.

Printed encoder-CPU averages are12.43/12.40/12.42/12.46ms, respectively. Their
0.01–0.06ms differences do not demonstrate lower whole-viewer CPU usage. Encoder
CPU is allocation-to-endEncoding duration, not sampled thread CPU. Frame interval
minus GPU time is never treated as CPU time.

Actual activation is proved: B1/B2 selected Frame timing frames7505/9538 contain
`Alchemy main base-sky-point-projector encoder`; A1/A2 frames5723/12047 do not.
Cumulative owner acceptance advances to1660/3700encoded with0structural declines,
failed-prefix, serial failures or missing-input counts; after returning to A it
stops at4323. Those are acceptance counts, not GPU completions or FPS.

The similar-attachment insight is present in A1/A2 and absent in B1/B2. This is
qualified to those windows. The fresh capture-enabled candidate session again
shows that warning despite successful combined-path acceptance. Merging this one
chain therefore does not guarantee eliminating every similar-attachment pattern.

The reports' Frame encoding lists are retained/stale: B1/B2 identify5842, outside
their report windows6916–7504 and8967–9537. Use selected Frame timing and acceptance
for activation. Do not count those retained objects/top-label occurrences as
current per-frame work. The separate complete-display capture verifies resources.

## Requested live HUD readings

| Observation | FPS | GPU ms | Frame Interval ms |
| --- | ---: | ---: | ---: |
| Control,15:15:24UTC, during A2 collection | 19.42 | 96.16 | 51.49 |
| Candidate,15:39:36UTC, report inactive | 19.02 | 103.27 | 52.57 |

These are noncontemporaneous snapshots, not the controlled comparison. GPU and
Frame Interval keep their different HUD meanings; no CPU subtraction or change
attribution follows from them. The candidate's render-pass warning is absent at
the second observation. Both actual readings were inspected on screen.

## Retention and remaining boundary

The app and `Launch Home Lighting Candidate.command` are saved under the local
`Alchemy-candidates/issue-46-home-lighting-20261202` review directory. Use the named
launcher: it explicitly selects the combined route, uses remembered normal-profile
Home login and requests Midday. Opening the bundled baseline app alone retains its
ordinary default. macOS native fullscreen must still be verified/applied each run.
No credential copy, raw report upload, production-default change or source push.
The candidate remains available regardless of performance findings, as requested.

All four HTML reports, raw intervals/CSV, comparisons, exact source/reference
reviews, native commands/logs, runtime settings/counters, closure and delivery
receipts stay private under `artifacts/metal/issue-46-home-lighting-candidate-20261202/`.
The complete-display candidate trace is recorded separately with capture support
enabled, without generating a HUD report. The live viewers quit normally before
offline replay. PID49687 is kernel-absent15:42:04.785UTC; capture PID51528 is
absent15:45:47.634UTC. The latter capture finishes0 in18.517seconds, retaining
10,318,293,843bytes; its space guard is actual available filesystem space, without
an arbitrary small trace-size abort.

## Candidate frame inspection

Apple `gpudebug` session110 reaches Ready on the candidate capture. Main command
buffer19 contains light-map, horizontal/vertical blur, then **one merged lighting
encoder re3**. Its70draws are base0, sky1, point2–15(14), projector16–69(54).
One2592×1626RGBA16Float HDR `@tex3205` is Clear/Store; the borrowed main depth and
stencil both use `@tex3199`, allocation11872973, Load/Store. Actual point/projector
PSOs are sampleCount1 and depth/stencil compatible, with One+One blending. Depth
state changes coverage→sky Equal→Always, without depth writes or stencil changes.
None of the70draws' vertex/fragment texture bindings samples that HDR output.

Command buffer20 preserves the actual dependencies: opaque work; depth→haze
snapshot`@tex3206`; water haze; HDR→refraction`@tex3207` and depth→refraction
`@tex3208`; water surface; refreshed haze-depth copy; atmospheric/alpha continuation.
The copies explicitly use mip0/slice0. This verifies the narrowly merged chain
without erasing the required water/haze sampling boundaries.

The whole captured workload has24command buffers,78encoders,14,120draws and
9dispatches. Its ancillary work differs from the earlier baseline frame, so those
whole-capture totals are not a matched before/after pass-count or speed comparison.
The selected main chain itself retains the earlier70draws within one encoder.
Collection requested one unique Layer boundary; actual presentation API calls
were not enumerated, so their exact count remains unknown.

Actual main-HDR PNG export shows the Home/avatar/lighting content, with texture
origin inversion. Final-presentation export is black and remains a replay-output
limitation, not evidence that the live viewer was black. Live screenshots showed
the scene. No pixel-exact live parity or complete presentation replay claim.
Session110 termination exits0; session listing exits0 with no active sessions,
and targeted status exits1 because110 no longer exists. No viewer/replayer from
this investigation is left running. Unrelated Xcode workspaces are untouched.

## Validation and publication scope

Private native command receipts record the exact Release build directory,
four-job build and selected CTest regex. `python3 tools/metal/issue_index.py`
exits0 (590unresolved/statuses unchanged), and
`python3 tools/metal/validate_harness.py` exits0 (51required files).
`git diff --check` passes. Independent HTML reduction verifies all four raw
nanosecond populations, R7 percentiles, settings and55comparison calculations.
Only documentation is proposed for publication; the renderer tree remains clean.

The next boundary is owner review of this retained candidate. A production
selection still needs the missing correctness coverage and affected scene/
environment validation. This result is not an optimization acceptance or an
instruction to start another general profiling exercise. PPD-308 remains open;
PPD-738/741 attribution remains separate and unresolved.
