# Issue 46 — Apple GPU efficiency across Home, club and underwater

**Latest checkpoint — 2026-12-03:** [CPU reconstruction report](../../research/issue-46-source-rebuild-cost-20261203.md) qualifies local767/768 and retained69833/source2e507: cached immutable texture estimates and one PBR constant pack for both normal formats. Native checks, bounded actual CPU costs, package/signature/dSYM and normal Home/fullscreen/actualMidday/75%Spatial/Quit pass; no FPS claim, miss/control adverse results retained. [Source-cache census](../../research/issue-46-source-cache-pressure-20261203.md) finds no stale entry at3actual denials and a94.48%texture charge; pressure remains open with budgets/guard unchanged. Earlier763target-reuse/69827,752/755/760 and all owner apps/history are preserved. Source fixes remain private pending owner approval; sanitized findings push and every viewer run includes continuous log watch.

**Owner priority update — 2026-12-02:** crash first; Home only, normal saved profile,
native fullscreen and actively applied Midday. No exact camera/spot/avatar gates.
[Task4 findings](../../research/issue-46-hud-crash-workaround-20261202.md) verify two
saved30sHUD reports on unchanged69791 with capture/API-validation layers absent.
HUD/Insights/encoder timing remain on; normal Quit/kernel absence is verified.
PPD738/741 remain investigating, with different signatures and no Apple acknowledgment.

## Current disposition: findings published; usable report workflow

**Active 2026-12-03:** [Resource-cache/reconstruction ledger](issue-46-resource-cache-turnover.md) owns qualified767/768, retained69833,763target reuse, source-pressure attribution and mandatory log watch. Viewer is closed after the completed normal Home smoke check; root owns integration and runtime. Owner review remains pending; further work uses specific retained evidence and preserves budgets, generations, regional lighting and rejected experiments.

Owner requires independently updateable tasks and continued sanitized findings
publication. Raw reports/captures remain private. Production fixes stay local until
owner verification and explicit push approval. Current Home-only scope supersedes
historical Club/no-TP and broad scene collection below. Preserve regional/all-time
lighting. No general profiling round; each additional capture needs a specific gap
or candidate. No renderer change in the crash-workaround test.

- [ ] [Task 1 — CPU preparation and encoding](issue-46-task-1-cpu-encoding.md): active; selected752/755 and rejected753/756 are retained in the [execution ledger](issue-46-shadow-cpu.md). Qualified767/768 CPU reconstruction candidates and remaining source-cache cost are in the [cache ledger](issue-46-resource-cache-turnover.md); no whole-frame gain is claimed.
- [ ] [Task 2 — Render-pass/attachment structure](issue-46-task-2-render-passes.md): Home candidate evaluated and preserved for owner review; no production promotion.
- [ ] [Task 3 — Runtime shader compilation/cache](issue-46-task-3-shader-compilation.md): PPD760 ready for owner; warm archive reuse verified, broader stall attribution open.
- [x] [Task 4 — Usable HUD report workflow](issue-46-task-4-hud-report-crash.md): two successful30sreports;738/741 attribution/acceptance remain open.
- [ ] [Task 5 — Main base-lighting GPU execution cost](issue-46-task-5-main-base-cost.md): capture route recovered and SSR candidate native-qualified locally; current HUD per-family GPU attribution remains open. Retain profiler failures and limits.

[Task 1 findings](../../research/issue-46-cpu-preparation-encoding-20261201.md)
reuse existing CPU/encoder/log evidence. No new general measurement round is
assigned. A bounded private observer-list experiment is rejected on adverse results;
later captures must answer a specific question or validate a candidate. Two short
Club log-counter observations on diagnostic69799/e6a1 identify initial subscriptions
and topology reuse. Local884/69800 fresh-owner candidate passes canonical qualification;
no viewer speedup or render-pass warning repair is established. PPD739 retains
native automatic-login failures and the verified direct-from-login API workaround.

2026-12-02 supersedes that candidate checkpoint: the live Club B/A/B CPU/display-frame
comparison shows no benefit, so source884 remains private rejected history. Owner
directs Apple-guided drill-down from the render-pass HUD warning. Targeted10s
Game Performance and one complete Metal display frame are saved. Viewer9860
closes normally before offline Xcode replay/profile/Insights. Current owner
navigation direction is stay Club/no TP. [Task2findings](../../research/issue-46-render-pass-attachments-20261202.md).

The fresh Home → busy Club → underwater exercise is collected and analyzed.
[Cross-scene findings](../../research/issue-46-cross-scene-gpu-efficiency-20261201.md)
owns the current numbers, interpretation, limits and ranked follow-up program.
[Earlier Home qualification](../../research/issue-46-home-gpu-efficiency-20261201.md)
retains PID41621 history and PPD-738; its timings are excluded from the fresh matrix.

| Workload | Fresh coverage | Remaining qualification limits |
| --- | --- | --- |
| Home | Three90s stationary windows, left/right camera motion,60s stop settling; CPU and successful GPU clip | Fresh arrival/loading not retained; GPU clip is earlier qualification within the same fresh PID50813. |
| Club |90s arrival/loading, three90s fixed-camera windows, motion/stop, loading and post-motion GPU, CPU | Actual avatar counts unknown; decode work still present in post-motion CPU clip. |
| Underwater | Same recorded phases and CPU/GPU diagnostics as Club | Eight motion drawable metadata anomalies retained; actual path change unproved. |

All23phase coverage gates pass:18132stationary and29162total disjoint raw on-glass
intervals. All43sampled controls agree across scene starts. Sixteen selected
collection receipts exit0; positive CPU and target-owned GPU exports are verified.
No optimization, FPS gain, release qualification, source push or raw capture upload.
Baseline collection closes when the owner logs out and50813is absent; the later
focused Club diagnostic uses distinct69799/PID81486 and does not replace that baseline.

Compare the complete matrix before choosing a change. Retain normal quality,
fullscreen/Midday/HUD and normal profile/cache. Historical no-report restriction is
superseded only by the explicit crash investigation and verified separate-launch
workaround above. Do not impose generic file-size aborts;5.4TiB was free. Any later candidate must retain
visual correctness and pass Home/Club/underwater plus movement/transition checks.
Issue46 remains open for the ranked investigations. PPD319 remains unresolved;
PPD738 now has a locally verified report-launch workaround, not a proved renderer repair. Issue43 remains owner-parked.

## Ownership and exact source

Root owns integration, canonical records, build and runtime on
`codex/issue-46-apple-gpu-efficiency`. This report and ledger are delegated for
wording/disposition edits only; agents do not launch or collect. Preserve the older
dirty Home checkout and other worktrees.

- Baseline `2521868948c34ceeabc6aee32a29540ba9f5ecf0` includes underwater PR 44.
  Main advanced during the build to `e05edc92b665ff324b98b33909491c35ae307173`:
  seven documentation/index files only, with identical renderer, shader, build and
  dependency inputs. Main records were merged locally in `8a1c208eb970` after setup
  commit `ac4589cd56a9`. The WORK conflict resolution retained both tasks.
- Keep PPD-733 owner-parked and PPD-736 dismissed without repair. This task does not
  authorize an automatic issue 43 repair.
- Host: M1 Max, 64 GiB, macOS 27.2.1 (26B131), Xcode 27.2 (27B52), AC power.
  Doctor exited 0; Apple family 7 is supported, families 8/9 are not. Frequency and
  occupancy remain unknown. All 1,647 Release translation units used `-O3`.
- App **26.4.0.69791**, source `2521868948c3`, at this worktree's
  `build-Darwin-ninja-os-arm64-development/newview/Release/Alchemy GPU Audit.app`.
  Executable SHA256: `aa7ad6c053469f7e7a1465090f9a05176eb32e539794d8fe81ff5615396786e7`.
  UUID: `8FCFF4A0-5A05-3A4E-80E1-6D7A8A763CF0`.
  Metallib SHA256: `175d552758a470db07a7a68e8d4bbdb435de428b16e91f4033cda0558d2a29f9`.
  Verification passed: 346 ARM64 components, no invalid slices, strict deep ad-hoc
  signature, native/source checks and OpenHTJ2K archive. Actual PID 41621 logged
  sole OpenHTJ2K 0.27.0 pixel decoding, one caller per image. OpenJPEG 2.5.4
  header/encoding support is separate. No matching dSYM is available.

The rerun must identify its actual PID/start, executable, source and shader bytes;
PID 41621 belongs to the closed qualification session and must not be reused.

## Standing session contract

Ordinary testing uses the **normal AlchemyNext profile, remembered login,
preferences and cache**, **native fullscreen**, and **World → Environment → Midday**,
unless the owner explicitly requests another condition. Preserve the prepared Home
camera and proceed on readiness without repeated setup questions. These defaults
are saved in the canonical viewer-session and installed visual-QA/metal-capture
skills; `owner-session-defaults-receipt.json` retains their paths, hashes and checks.
Never copy credentials or claim isolation for a normal-profile session.

For the rerun, verify the live environment, foreground/fullscreen state, drawable
and display dimensions, graphics controls, actual reconstruction path and sole
OpenHTJ2K decoder. Keep graphics quality and observer configuration consistent.
Record changing club population and streamed content instead of assuming 90+
avatars or identical loading. The owner handles teleporting; record the actual
transition boundaries and wait for scene settlement before stationary windows.

## Historical normal-profile Home session

Initial isolated PID 39235 stayed at login without remembered credentials and
supplies no Home evidence. UI Quit did not complete; owned graceful SIGTERM closed
it, with exit-0 receipt. Normal PID 41621 launched at 20:40:59.7962 UTC without an
isolation environment or session/graphics overrides. Return submitted the viewer's
remembered login. Kernel executable, open-profile and log evidence qualify that
session; isolated-only preflight was not claimed. No credential was read, copied
or typed.

The owner said Home ready; the camera was preserved. Fullscreen at 3456 × 2168 was
observed; Midday was recorded as owner-prepared. Spatial 75% rendered
2592 × 1626 → 3456 × 2168; far clip 112, shadow detail 2, probe level 3. Lighting
and tile diagnostics were 0, which retains normal separate encoders and automatic
hardware tile size. Exact avatar/object counts remain unqualified. The older
coordinate mismatch was retained rather than declared passed.

All windows used the same visible HUD. Insights, encoder timing and HUD logging
were initially off; capture was permitted but no GPU frame capture occurred.
Per-frame system signposts were enabled successfully. LEAP polled 41 graphics
controls plus 2 window assertions every 3 seconds: its pause guard failed before
signalling, so polling remained active. Observer overhead is unknown. No builds ran
during sampling. The listener was safely stopped; no active owned collector was
intentionally left running.

## Historical timing qualification and reusable syntax

Private root: `artifacts/metal/issue-46-home/`. The closed runtime evidence is in
`home-normal-session-01/`. Preserve raw traces, command receipts, failed attempts,
reduction scripts and summaries. The report retains the complete tables.

1. `metalperftrace setup --enable per-frame-metrics --pid 41621` exited 0.
2. `metalperftrace listen --json --pid 41621 --interval 1 --output <private-json>`
   observed the planned 20:46:32.335555–20:51:02.335555 UTC interval, three 90-second
   phases. Its stop guard rejected a relative-path mismatch before mutation; safe
   owned stop completed at 20:52:35. Closed JSON has 362 rows; the tail is excluded.
3. Baseline collection exited 0 and saved 22,459,774 bytes. The exact window was
   `--start @1796157992.335555 --end @1796158262.335555`. Direct overview exported
   the raw `On-Glass Drawable Timeline`, superseding the aggregate-only conclusion
   that percentiles were unavailable while preserving that qualification history.
4. A predeclared same-configuration P4 at 20:56:48.413383–20:58:18.414767 UTC
   collected successfully: 9,783,861 bytes, raw export exit 0. P2/P3/P4 contain
   1,630/1,650/1,628 intervals. Their p50 values are 54.1662/54.1664/54.1662 ms;
   p95 79.1661/58.3331/79.1662 ms; p99 83.3329/70.8329/87.4994 ms. R7 percentiles,
   complete containment and a 1 ms endpoint guard were independently reviewed.

The 4,908 selected intervals are disjoint, within-session drawable-persistence
observations. They are not independent runs, a before/after result, new-world
frequency, occupancy or completed matrix evidence. P3 retains one scaler metadata
anomaly. P1 retains a 208.920-second held drawable spanning 67.520 seconds of its
window and another 9.492-second hold; only 220 complete ordinary intervals remain.
Its cause is unqualified; do not infer an application freeze or dropped-frame count.

Coarse P2/P3 next-drawable waits are 9.10/7.93 μs. On-GPU walltime is
80.58/100.28 ms and CPU end-to-end walltime 63.80/72.65 ms: overlapping wall
latencies, not occupancy or thread CPU time. Physical footprint around 14.7 GiB and
Metal allocation around 11.5 GiB are descriptive, not residency or leak proof.

For each new scene/phase, resolve the current PID and private paths. Correct syntax:

```sh
/usr/bin/metalperftrace setup --enable per-frame-metrics --pid "$VIEWER_PID"
/usr/bin/metalperftrace collect \
  --start "@$WINDOW_START_UNIX" --end "@$WINDOW_END_UNIX" \
  --json "$PRIVATE_COLLECT_DIR"
/usr/bin/metalperftrace overview --json-include-timeline \
  --predicate "pid == $VIEWER_PID" "$TRACE_FILE" > "$PRIVATE_TIMELINE_JSON"
```

`--json` alone yields aggregates; raw timeline units, selected layer, actual
coverage and exclusions must qualify before percentiles. Commands are reusable
interface examples, not evidence that the rerun occurred.

## Historical HUD observations and PPD-738

After timing, Insights showed similar-attachment passes and 11 compilations
totalling 47.47 ms with unknown accumulation scope. It also warned about a future
Game Mode plist key while displaying Game Mode On. These are unranked qualification
leads until the full matrix supplies costs and context; no old diagnostic flag is
selected from them. The report preserves the attachment-consumer source map.

Selecting **Generate Performance Report → 5 Seconds** then crashed original
PID 41621. Crash capture was 21:01:05.1437 UTC; report timestamp 21:01:07 UTC.
Executable UUID and launch identity match. Exception:
`EXC_BAD_ACCESS / SIGSEGV / KERN_INVALID_ADDRESS 0x20` on
`com.Metal.CompletionQueueDispatch`, through `HUDUIDownloadTexture`, metrics
interposition and `AGXFramebufferDriverConfig`.

This CPU-address crash does not prove a GPU fault, sole Apple bug or invalid
viewer resource. No speculative renderer fix or repeated HUD-report request is
justified. PPD-738 remains open; exact HUD download texture/descriptor evidence is
missing. The association does not establish that ordinary HUD monitoring is unsafe.

`session-end-investigation/` retains the IPS, summary, original log and last
controls. A bounded temporary-file search found no completed report candidate.
Later PID 47003 at login was distinct; its launch mechanism and ownership were
unproved. UI work stopped there to avoid accidental rebinding or relaunch.
No successful repair/retest is claimed.

## Retained failures and verification

- Bootstrap exited 0. The public-dependency APFS clone matched manifest, registry,
  triplet and overlays; install-status SHA256 is
  `3988dbbfefcb3f2eb0247f61f2e6ef0e0be5eaac848d8585859605ff60782cdf`.
  Configure 01 started unwanted reinstalls because `AL_VCPKG_INSTALL` overrides
  `VCPKG_MANIFEST_INSTALL`; owned stop exited 143. A fresh clone and configure 02
  with `-DAL_VCPKG_INSTALL=OFF -DVCPKG_INSTALLED_DIR=<private-clone>` exited 0.
- The final build exited 0 using the following command. The initial four-job build
  was interrupted with exit 130 after 900 steps; the same exclusively owned fresh
  tree resumed with eight jobs. The first custom verification caller failed on a
  missing commands list; the corrected caller exited 0. Logs and receipts remain.

  ```sh
  AL_METAL_CHANNEL='Alchemy GPU Audit' AL_METAL_JOBS=8 \
    tools/metal/build.sh build --target alchemy-bin
  ```
- Qualification `metalperftrace collect --last 20s` saved a readable 1,071,370-byte
  trace but hung and was stopped. Mixed login/loading at 20:43:03–20:43:23 is
  excluded. `sample 41621 3` exited 0 but yielded only five main-thread observations;
  it cannot support hotspot attribution.
- The Overview thread-state instrument was unavailable before recording. A separate
  Overview recorder exited 0 with 19,785,646 bytes over 3.778822 seconds, but CPU
  and four GPU exports had zero target rows: **coverage failed**, not zero work.
  Implicit `xctrace` import exceeded 20 seconds with debug-map errors; termination
  and stderr are retained. Direct raw overview succeeded. `gpudebug profile run`
  requires M3/A17+ and is unsupported on M1 Max.
- Initial harness attempts 01/02 failed CURRENT's 160-line and WORK's 180-line
  recovery limits; reflow fixed attempt 03, exit 0 with 51 required files. Merge
  resolution drafts stopped before writing on a budget assertion and then an
  upstream-heading check; final merge/harness exited 0. A documentation patch
  refused duplicate-path operations before writing; subsequent whole-file rewrite
  succeeded. No production source was affected.
- Installed skill validation first failed because default Python lacked PyYAML.
  Existing QA-venv `quick_validate.py` passed for both skills. Final canonical
  documentation/index checks are recorded at handoff. No shipping tool/source
  changed; the tool unit suite was not rerun for these documentation edits.

## Next executable work and acceptance

1. Execute Task 1's bounded CPU work: observer-list fusion is rejected; inspect
   content-versus-topology refresh through actual producer paths. Keep the existing
   revision/ownership/dedup guards. Use the existing source/log/trace evidence;
   any additional capture needs a specific unresolved question or candidate.
2. Join actual source revision, subscription, draw and frame counters before calling
   CPU samples a per-frame cost. Keep short GPU intervals separate from uncaptured
   pacing, preserve overlapping stages and exclude ambiguous cross-process joins.
3. Any later implementation needs its own concrete source-pinned candidate,
   output correctness and whole-matrix before/after validation. A Home gain alone
   cannot compensate for Club/underwater regressions. No impact percentage is known.
4. PPD738's exact HUD download texture/descriptor remains missing. Do not repeat
   report generation or change framebufferOnly/ownership/synchronization by guess.
5. Owner approves pushing the sanitized issue 46 report/docs branch on 2026-12-01.
   Raw/private uploads, production changes and default-branch merge remain outside this approval.

## Fresh rerun execution history

Normal-profile69791/PID50813/source252/executable aa7a/shader175d uses actual sole
OpenHTJ2K0.27.0, fullscreen3456×2168, Midday, Spatial75%, HUD/Insights and normal
cache. Owner confirms Home location/camera preset. Home stationary windows run
21:30:28.996502–21:34:58.996502UTC, with1478/1493/1497contained intervals; motion
and60s stop also pass. CPU-only collection succeeds, and the fresh successful GPU
qualification retains4302positive target-owned execution intervals over2.3166s.

Root's generic512MiB cap aborts later Home GPU attempts during temporary recording
finalization despite5.4TiB free. Preserve every unfinalized failure. Owner rejects
that cap; after removing it, Club and underwater2s GPU recordings finish normally
at83–104MB. Do not repeat collection merely to fit a generic size budget.

Owner explicitly requests measuring Club while loading. Arrival/loading90s starts
21:45:26.564108UTC; stationary windows21:47:06.564108–21:51:36.564108UTC, followed
by5s left/right sweeps and60s stop. CPU and post-motion GPU receipts exit0.
Owner teleports underwater and says there: loading90s starts21:56:44.354605UTC,
stationary21:58:24.354605–22:02:54.354605UTC, then matched keyboard sweeps/60s stop.
All final CPU/GPU collection finishes22:05:37UTC. Owner is told logout is safe;
kernel census later finds50813absent. No CUA call is made afterward to relaunch it.

The full matrix retains18132stationary/29162total intervals across23phases, all
bracketed and complete within declared bounds, plus eight underwater motion scaler
metadata anomalies. No fresh Home loading phase is invented. Club worker decode
samples prevent claiming all asset streaming finished. GPU direct-PID and exact
command/encoder maps disambiguate cross-process IDs. All55selected GPU main-table
and5compiler exports finish0; compiler tables0rows describe only those shortclips.

Owner photos confirm CPU encoding62.92% and pass/attachment warnings; CUA records
underwater62.46→59.01%. Old11compiles/47.47ms remains original-PID qualification,
not per-frame cost or fresh session-wide compilation. Current report distinguishes
Apple's documented guidance from the forgotten actual overlay wording.

## Final report handoff

CPU/source and GPU/presentation reviews are complete. The cross-scene report has
an independent wording/claim review; its numeric tables remain unchanged. Current
state and maintenance pointers now refer to those findings, rather than pending
analysis. Issue 46 receives a sanitized checkpoint; raw captures stay ignored/local.
Final command receipts are retained in `session-01/final-handoff/` under the rerun
artifact root. No shipping source/tool changes or renderer rebuild are required by
documentation. The coherent evidence/docs commit was initially local only; issue 46
remains open for bounded follow-up. Later report publication approval is recorded below.

- `python3 tools/metal/issue_index.py`: exit 0, 587 unresolved records; statuses unchanged.
- `python3 tools/metal/validate_harness.py`: exit 0, 51 required files validated.
- Existing QA-venv Python + skill-creator `quick_validate.py .agents/skills/viewer-session`:
  exit 0. `git diff --check`: exit 0. No shipping tool changes require the tool suite.
- GitHub issue 46 sanitized checkpoint updated at 22:25:07 UTC; normalized API
  response verifies the exact body and open state. No raw evidence is uploaded.

## Owner-approved report publication — 2026-12-01

Owner explicitly instructs “well push it”, authorizing the report and findings on
`codex/issue-46-apple-gpu-efficiency`. Reviewed scope against main e05edc92b6 is nine
documentation/skill/index files only, including report commit e9462c7c9f. No renderer
code, private captures or account credentials are included. GitHub SSH authenticates
as levdarkheart-lgtm. Use a normal branch push; no force, PR merge or issue closure.
Publication verification receipts remain in `session-01/final-handoff/`; the issue
checkpoint links to the published report after remote-head verification. This
supersedes the earlier report-only no-push decision, not unresolved defect acceptance.

## Accepted fixes publication — 2026-12-04

The owner states: “Merge all the fixes to main they are accepted”. This accepts
the selected cumulative Issue46 fixes and authorizes their push, pull request
and main merge. It supersedes earlier pending owner/push gates prospectively;
all original observations, rejected experiments, failed tests and performance
limits remain history. Issue46 investigation and unresolved Apple tooling/
retained-world/age-turnover leads are not automatically closed.

Integration begins from accepted177a and published findings9ad9a43. Latest remote
main remains e05edc92b665ff324b98b33909491c35ae307173; source and documentation
merge without conflicts. The accepted indra tree is a418edb49cd49f0b2b93e0a9ce32d6ab2cd97a0c.
Cleanup removes completed manual research-cost/external-frozen-library fixtures,
preserving ordinary regression coverage and every selected production repair.
The secure scene-ready capture control is retained as a reusable tool supporting
the owner's targeted capture workflow, with no ordinary-rendering activation.
The log watcher and numeric admission outcomes remain owner-directed production
diagnostics; no per-run observer or private capture is published.

PPD308 selection is normalized from launcher-only to the accepted ordinary
default. Eligibility guards, explicit diagnostic override and shader math stay
unchanged. Final affected correctness/build and guarded PR merge are pending.
Initial system-Python tooling execution fails because PyYAML is absent; the
existing pinned project environment is selected for the corrected run. This is
an environment failure, not a viewer defect. Exact private receipts are under
artifacts/metal/issue-46-accepted-integration-20261204.

### Final accepted integration qualification

Sourcebee95663e70b76c4d7a405a824f860de5598d9c9 retains every selected fix. Its
production delta from accepted177a is only main-lighting selection (XML1/caller
true); cleanup changes six test/CMake/support paths and preserves all four
ordinary encoder/owner case bodies byte-for-byte. Independent cleanup review
accepts the full prospective diff. The reusable capture-ready marker and
owner-directed numeric/log-watch diagnostics remain intentionally supported.

Canonical Release build of alchemy-bin, llcommon_tests, llrender_tests and
almetal_tests passes44.141s. With Metal API and shader validation enabled,
source accounting passes901assertions/25cases, the affected native Metal scope
passes2,889,298/84 (47.985s), and the complete pipeline scope passes445,410/102
(63.253s). This final full scope closes the earlier fixture-only broad failure;
all initial failures and corrected-case evidence remain history.

Built69911/exe d6836b62ff2f141ab1a08c82c654891b3fe946b16891eb3c06d37fcf542ecff5
passes346ARM64/0invalid and strict signature checks27.968s. Packaged Game Mode
key istrue and main-lighting default1; libraryb918e697… is unchanged. Existing
69844 live acceptance covers the selected path under normal profile, fullscreen,
HUD, Midday/shared-regional and reconstruction checks; this is not a new69911
runtime/FPS claim. A first receipt parser incorrectly treated LLSD settings as
plist after successful native/signature checks; corrected XML parsing and the
final explicit receipt are retained.

Tooling287tests/1optional skip passes12.527s in the existing pinned project
Python environment. Syntax checks pass15Python modules/6shell scripts. Strict
graphics-source audit scans3660files with0blocking findings/0errors; source
policy does not establish runtime GPU usage. Final harness and whitespace checks
pass. No private captures or raw viewer logs are staged.

[PR48](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/48) publishes the
accepted implementation and source-pinned findings. The owner explicitly
requests this main merge. Remote main e05edc92 remains the qualified base;
its branch is unprotected and repository rulesets are empty. Hosted native and
documentation checks start automatically; pending checks are not reported as
passes. Exact final head, prospective merge and remote outcome are retained in
private publication receipts and the issue. Issue46 stays open for unresolved
investigation leads; issue43/PPD733 and rejected experiments are not reactivated.
