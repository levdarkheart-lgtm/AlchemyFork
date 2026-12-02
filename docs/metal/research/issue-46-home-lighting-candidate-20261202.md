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
Its complete indra tree `d87cd79c3fd57c951e01a85609e3a82e40ba0e39` equals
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
1.74% slower than A2. The control itself drifts3.635% from A1 to A2. These changing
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

## Owner review — intermittent warning, 16:16UTC

The owner supplies a screenshot showing the same similar-attachment warning while
the retained candidate runs. Read-only verification joins review PID52872 to the
preserved69791 executable hash, normal profile and runtime OpenHTJ2K0.27.0. Its
actual main lighting acceptance advances1800→1920→2040 between16:17:12–16:17:23UTC,
with0structural declines, encoded-prefix failures, serial failures or missing
inputs. The candidate's combined main route is active. This counter belongs to
the main capture object; it does not prove that separate probe views are merged.
No viewer controls, camera, environment, location or lifecycle were changed.

Apple describes a rolling API-pattern detector: by default, an insight appears
when the pattern occurs in at least half the frames over five seconds. The
[official insight guidance](https://developer.apple.com/documentation/xcode/gaining-performance-insights-with-metal-performance-hud)
identifies sequential encoders with similar color attachments as investigation
candidates. Intermittency is consistent with that detector and changing workloads;
the screenshot does not identify a particular encoder, cost or removable boundary.

Retained candidate-frame command lists contain these other lighting sequences:

| Captured sequence | Base / sky / point / projector draws | Following context |
| --- | --- | --- |
| CB3/re0 → CB4/re0 → CB5/re0 → CB6/re0 | 2 / 1 / 39 / 77 | CB7 continuation; CB8 reflection-probe Gaussian/downsample/publication |
| CB9/re3 → re4 → re5 → re6 | 2 / 1 / 13 / 55 | CB9 continuation and hero-probe mip-zero conversion/publication |

Their labels/context support reflection/hero-probe attribution. Exact view/face,
color/depth identities, load/store actions and selected subresources for these
eight non-main encoders were not retained by the earlier focused inspection.
They remain plausible groups to investigate, not a proven HUD trigger or safe
merge. IDs from other captures or stale HUD encoding5842 cannot fill this gap.
Known main CB20 HDR reopens instead have the explicit snapshot consumers already
documented above; its later water-provenance mask is a different RGBA8 target,
not another continuation of the HDR image.

Source explains the main/probe difference. `pipeline.cpp:18410–18416` excludes
reflection/hero views and a pending probe light-map. `renderMainLightingChain`
requires view_kind1 (`almetalworld.cpp:26641`), while `renderProbeLighting`
supports eligible view_kind2/3 light-map+base memoryless fusion (`:26540–26548`;
producer `pipeline.cpp:18220`). Broadening the main gate would not preserve that
producer contract. Probe depth is already carried/borrowed; missing depth is not
the reason for exclusion. The subsequent sky/point/projector native helpers still
have their own encoders.

Next bounded evidence: query the eight named encoders in this existing trace for
actual attachments/subresources/actions and intervening work, then explain each
boundary. Only if compatible and worthwhile should a smaller probe continuation
(for example sky+point+projector after the existing fused base producer) be
evaluated. Calling the public main function on an already-lit target would clear
and redraw base lighting; it is not that continuation operation. No new capture,
replayer, source change or claim of improved FPS follows from this owner report.

The screenshot/log verification and retained-only/source reviews stay private in
`artifacts/metal/issue-46-recurring-warning-20261202/`. The owner viewer remains
running and untouched. Candidate retention and pending acceptance are unchanged;
the intermittent warning remains unresolved rather than globally repaired.

## Original metric and subsequent cost map

The original structural metric was four same-HDR lighting encoders, now one; average total render encoders per frame changed48→45. The warning and compatible dependencies justified a bounded test, without establishing a costly bottleneck. Reported encoder CPU duration stayed about12.4ms and frame intervals did not improve reliably. The [component-cost follow-up](issue-46-home-component-costs-20261202.md) publishes the explicit before/after table, completed probe dependency inspection and separate larger main-stage costs. No subsequent source change or performance gain is inferred.

## Owner-requested commit checkpoint

The owner requests a checkpoint of the demonstrated pass-count improvement before the next component. The [checkpoint manifest](issue-46-home-lighting-checkpoint-20261202.json) pins exact renderer/tree, executable/library/source hashes, launch selector and local helper hashes. The retained app signature and hashes are reverified. It records the existing selected implementation and its results; it does not change the production default or claim a speedup. The owner app/launcher remain preserved while the separate main-base shader diagnostic is prepared.

## Owner Club observation — 17:01 screenshot

The owner supplies a Club HUD crop from the retained candidate: **17.70FPS**, **51.77ms GPU**, **56.49ms Frame Interval**, **45render encoders /17.80ms CPU duration**, **20command buffers /31.78ms**,5compute/.02ms and10blit/.11ms. Drawable3456×2168; Spatial2592×1626→3456×2168. Pipeline states1900, cached shaders3608, compiled shaders33/196.40ms, current compilation graph0.00ms. The owner explicitly confirms the previously seen HUD warning has not appeared even once in the current Club candidate session and accepts that as a good indication for this checkpoint. No additional before/after run is requested or required to retain this owner observation. No exact scene/camera/avatar counts are recorded.

This is a positive owner-tested Club warning result. The45encoder count is consistent with the earlier candidate result. Preserve this checkpoint and move to the next component; do not make a further Club A/B comparison a gate for recording it. GPU and frame interval remain distinct; their difference is not CPU time. The owner session is preserved while the separate [main-base diagnostic](../work/active/issue-46-task-5-main-base-cost.md) is prepared. Raw screenshot remains private.

### Club follow-up — intermittent recurrence and focus hypothesis

After the initial no-warning observation, the owner reports that the warning has now appeared once or twice. The current Club result is **intermittent recurrence**, retaining the earlier period of absence. The owner suggests a possible correlation with switching focus to Codex while the fullscreen viewer is not visible. This is a hypothesis; no focus/visibility event was joined to the warning and no causal conclusion is established. Preserve the structural checkpoint and do not require another before/after round for this owner observation. Future targeted evidence should identify foreground/visible versus background/occluded frames. Do not mix those states when attributing normal rendering cost. No live viewer control or new capture was performed for this update.

The owner further confirms that the warning does not appear while focus stays on the Club viewer; rendering slows while focus moves to Codex/the fullscreen viewer is not showing, then ramps back to normal on return. Record **foreground Club warning-free during the owner's observation, with occasional recurrence around focus/visibility changes**. This is stronger owner-observed correlation; the exact HUD trigger remains unjoined to frame events.

Source at e05edc92, `llappviewer.cpp:1769–1788`, deliberately background-yields when the window is not visible or app focus is lost, except exit/native-dialog cases. `BackgroundYieldTime` defaults to40ms; its live value was not queried for this observation. Inactive/hidden/minimized display has further early returns. Focus loss and actual occlusion/minimization are different states; do not assume macOS fullscreen-space changes set every visibility flag. No throttle setting is changed.

Apple [insight rules](https://developer.apple.com/documentation/xcode/gaining-performance-insights-with-metal-performance-hud) evaluate a potential pattern over a default5-second interval and require it in at least half the frames. [Display configuration](https://developer.apple.com/documentation/xcode/customizing-metal-performance-hud) gives a default10-second insight timeout. Therefore the appearance time can reflect preceding frames; focus correlation alone does not identify which encoder sequence triggered it. These are documented defaults, not verified current HUD overrides. Future targeted evidence should retain the preceding insight interval and focus/visibility transitions, with no new broad baseline or repeated Club A/B gate.
