# Viewer diagnostics

## Mandatory live log watch — owner direction, 2026-12-03

Every viewer run must include continuous review of its actual session log, from
startup through normal Quit or a crash. For an already-running owner session,
verify the exact PID/executable and log path, scan the existing contents, then
follow new entries. Preserve the log and a private running summary with warning
families/counts, first/last occurrence, renderer failure counters and lifecycle.
Check progress during the run, rather than discovering its warnings only at the
end. Correlate actionable messages with source and existing PPD records; record
new defects before repair. Report unexpected ERROR/FATAL, failed GPU work,
repeated resource failures and continuing content failures promptly.

A warning count is not a diagnosis. Keep expected messages visible but identify
them only from verified caller/context evidence: for example, sufficiently held
simulator event-poll timeouts are normal no-event completion, while an unrelated
HTTP timeout may be a failure. Never blanket-ignore a severity, subsystem or
timeout code. Log absence, truncation, rotation or a stopped watcher must be
reported as a monitoring gap. This rule applies to normal saved-profile,
isolated, owner-prepared, capture and smoke sessions. It does not authorize
changing settings, ending an owner's viewer or publishing raw/private log data.

Start with the question and existing evidence. Use the exact build, executable,
source revision, shader library, profile and session times. The accepted native
viewer is the comparison baseline. [Current issues](ISSUES.md) locate active work;
[retained PPD records](metal/POST_PORT_DEFECTS.md) preserve original evidence,
failures and owner acceptance. A warning or timing coincidence is not a cause.

## Owner diagnostic method — 2026-12-02

For Apple GPU performance investigations, start with the actual HUD warning or
Xcode finding and follow Apple's documented drill-down. This is the investigation
method, not a request to launch another tool whenever the owner discusses it.

1. Retain the exact warning and consult its current Apple guidance. Reuse existing
   evidence and name the specific missing observation before recording again.
2. Correlate CPU work/waits, GPU execution and display timing in Instruments Game
   Performance. A short targeted interval can answer a scheduling question; CPU
   samples remain statistical, and frame interval minus GPU time is not CPU time.
3. Use the actual Metal frame in Xcode: replay and profile it, inspect Summary /
   Insights and Performance, then follow relevant passes through Dependencies,
   attachment load/store, resources, shaders and source. Inspect completed results;
   pass counts or generic API hints alone do not establish the costly cause.
4. Once all required live captures are saved and the next step is offline replay /
   profiling, normally quit the authorized test viewer and verify kernel exit.
   Free its CPU/GPU/memory for analysis. Keep it running only when the next selected
   diagnostic actually needs the live process or the owner directs otherwise.
5. Link a proposed change to the cost and dependency evidence the method identifies.
   Preserve correctness and all environments; validate the relevant benefit before
   calling it an optimization. Do not select fixes from a high call count alone.

Use the Apple tools and views suited to the evidence gap, including Xcode's GPU
profiling and Insights; do not replace them with speculative source tuning. Verify
real capture coverage and replay/profiling completion, keep replay costs distinct
from live FPS, and preserve failed attempts. Choose frame/time bounds for the
question; do not impose arbitrary trace-size aborts unrelated to available storage.
After answering an intermediate question, continue the authorized investigation.

Primary guidance: [HUD insights](https://developer.apple.com/documentation/xcode/gaining-performance-insights-with-metal-performance-hud),
[CPU/GPU performance analysis](https://developer.apple.com/documentation/xcode/analyzing-the-performance-of-your-metal-app),
[HUD metric definitions](https://developer.apple.com/documentation/xcode/understanding-metal-performance-hud-metrics).

## Find the right session

### Metal HUD report launch workaround — verified 2026-12-02

On M1Max/macOS27.2.1, two30-second HUD reports succeed with capture and
API-validation layers absent after earlier capture-enabled crashes. See the
[source-pinned findings](metal/research/issue-46-hud-crash-workaround-20261202.md).
A [public native reproduction](https://github.com/athei/mtld3d/issues/1083) closely
matches PPD738; this is not an Apple-confirmed diagnosis or a proven741repair.

For HUD reports, launch the exact viewer directly with `MTL_CAPTURE_ENABLED`,
`MTL_DEBUG_LAYER` and `MTL_SHADER_VALIDATION` absent. Check `DebugSession`,
`RenderDebugMetalSession` and legacy `RenderDebugGLSession`: the app can set
`MTL_DEBUG_LAYER=1` from these saved controls before creating its device. Do not
silently alter an owner-requested validation session; use a separate launch.
HUD/Insights and optional encoder timing can remain on when viewer stage-counter
buffers are unused. Verify actual saved HTML and process survival. For GPU frame
capture/API validation, use a separate fresh launch with its required layers.
If the wrapper-free report crashes, preserve the original first fault rather
than repeating the same action or guessing a resource/renderer fix.

### Session identity

For a workflow launched through `tools/metal/viewer_session.py`, use its private
`attempt.json`/`run.json`, `viewer.log`, `stdout-stderr.log`, and `profile/logs`.
The helper resolves CFBundleExecutable, hashes it, records PID/start identity and
creates an isolated `ALCHEMYNEXT_USER_DIR`. Its `status --run-dir "$RUN"` checks
process identity; it does not establish login, camera or rendered dimensions.
For Computer Use preflight on `viewer_session.py launch` or `launch-smoke`, pass the actual
`--log-file "$RUN/viewer.log"` alongside the exact app/profile/version/hash.
The default preflight log is `PROFILE/logs/Alchemy.log`; the explicit path keeps
the same target-open-file and startup self-path checks.

For an existing owner session, read startup's actual log/profile path and inspect
the running process/open files. Do not assume a bundle display name, yesterday's
PID, a cached source SHA or the ordinary support directory is authoritative.
The macOS source honors `ALCHEMYNEXT_USER_DIR` in
`indra/llfilesystem/lldir_mac.mm`; absent that override the ordinary AlchemyNext
support/cache paths derive from the current user's Library directories. Never
copy remembered credentials into a test profile or overwrite normal settings.

Crash reports normally appear in `$HOME/Library/Logs/DiagnosticReports` or
`/Library/Logs/DiagnosticReports`. Match report timestamp, executable path/UUID,
process and dSYM to the selected build. Record whether a report is from the viewer,
CEF/media helper, recorder or another process. Saved crash reports can contain
account and machine identifiers. Keep raw reports private.

## Offline log triage

```bash
python3 tools/metal/viewer_logs.py "$LOG" --output "$RUN/log-census.json"
```

The stdlib helper scans at most the last 8MiB per input by default, drops a partial
first line, reports omitted bytes and UTF8 replacement, and hashes the exact
analyzed tail. It counts severity tokens and lifecycle/decoder mentions. Default
output includes no raw log text, paths or account names. Multiple input files
remain in argument order. It refuses an existing output file.

`--include-examples` applies preliminary redaction to at most twelve warning/error
examples. It cannot recognize every avatar name, parcel, private host or arbitrary
secret. Inspect every example before sharing. Default counts also need context:
a decoder mention does not prove the actual sole pixel decoder; a shutdown mention
does not prove all resources retired; absence in a truncated tail proves no absence
in the session. Join full identity/provenance and retained source evidence.

For each significant event, locate its source producer, severity, lifecycle and
known PPD. Distinguish inherited noise, confirmed source defects, reproduced
runtime failures and unproved attribution. Register a new defect/report before
repair, retaining its ID through retests and reverts. Build success alone cannot
close runtime/owner acceptance. Share a short reviewed summary containing symptom,
identity/time bounds, source/PPD links, result and specific next action. Reference
private evidence by receipt/hash without copying its raw contents.

Native JSONL can be reduced with `quiet_diagnostic_summary.py`; submission exports
with `trace_submissions.py`; matched frame CSV with `perf_compare.py`. Inspect each
helper's `--help` and actual schema. Historical review-only tools are indexed in the
[tool inventory](maintenance/LOCAL_TOOLS.md), with their source checkpoints.

### Command history across startup

For a selected command/progress incident, set
`ALCHEMY_METAL_DIAGNOSTIC_PROFILE=command_timeline` alongside the existing owned
mode0700 `ALCHEMY_METAL_DIAGNOSTIC_DIRECTORY`. Configuration is read once at
startup; invalid values disable collection. Omitted or `full` retains the full
existing recorder. Keep `ALCHEMY_METAL_QUIET_CAPTURE=off` unless an actual GPU
capture is separately selected. Byte/duration/ring bounds remain enforced.

`command_timeline` retains command creation, commit, completion, abandonment,
waits and markers, with their original frame/view/session identities. It keeps
only the fixed display-link callback/missed/presented, quiet-policy, scene-resource,
scene-start and capture-control metrics. It excludes outer-loop frame rows and
other CPU/general metrics before queue admission. Header `profile` and footer
`filtered_frames`/`filtered_metrics` distinguish intentional exclusions from
contention/full/budget losses. This mode cannot establish whole-app CPU cadence
or iteration coverage; inspect retained timestamps, losses and pending commands.

PPD814 records a normal-profile incident whose full recorder filled64MiB in
9.91seconds, before world startup and the WindowServer watchdog. A larger budget
alone is not proof of coverage. The command profile passes a bounded synthetic
startup-flood fixture and retains one actual startup/world/watchdog/cleanup run
in44.53MB with0full/budget/IO losses and173contention drops. That establishes
coverage for that run, not loss-free recording or measured collection cost. Never
infer the GPU fault from the recorder's truncated tail or from an application
completion wait. Preserve the OS report and exact command/resource evidence.

Display-link presented/missed metric `values[7]` is the producing command ID in
the metric's session, or0if creation was not observed in that session. The frame
tag denotes composition; it does not identify a fresh source-world frame. Join
command creation/commit/completion explicitly and keep native presented-time
observations distinct from render registration or long GPU interval envelopes.

Native displayed FPS counts CPU-submitted surface render transactions over an
elapsed wall-time window. Skipped service turns and offscreen-only transactions
add no frames; a submitted image later dropped by presentation still counts as
render work. It is not physical scanout or new-world throughput. Legacy service-
loop timing statistics remain separate; do not infer them from this FPS sample.
The legacy FPS log instead counts admitted display attempts over its actual
elapsed observation window; its ten-second threshold is not the denominator.

## Select a recording only when needed

| Question | Evidence | Limits |
| --- | --- | --- |
| Startup failure, warnings, teardown | Existing log/crash and exact build/dSYM | Messages alone do not prove a cause or full lifecycle |
| Running CPU work | Instruments CPU samples | Running-only samples cannot attribute blocked wall time |
| Thread/queue waits | Thread states plus required-main/completion joins | A long command envelope is not isolated GPU execution |
| Live coarse CPU/GPU cadence | Qualified bounded Overview recording | Verify actual exported coverage, drops and perturbation |
| Resource/pipeline/pass correctness | Complete-display Metal frame capture with API/GPU validation | Replay can alter overlap and cost |
| Fine live GPU overlap | Bounded detailed Metal System Trace | Normally 2–5seconds, with explicit size/finalization bounds |
| Displayed stationary/motion/stop quality | Matched macOS window screenshots/recordings | Viewer snapshots can use a different reconstruction path |

`python3 tools/metal/quiet_capture.py preflight` inspects installed tools/template
without recording. Its explicit `record` command attaches to an already identified
PID/executable; it does not launch/login/set controls. Set duration, raw/export byte
caps, startup/finalization/export deadlines and retry bounds first. Preserve failed
and truncated receipts. Inspect first/last exported timestamps, gaps, process,
settings and native joins; saved bytes or requested duration are insufficient.
`tools/metal/capture.sh` is tool discovery only, never a recorder.

Use the shared [metal-capture](../.agents/skills/metal-capture/SKILL.md) skill and
relevant [instrumentation section](metal/INSTRUMENTATION.md). A routine maintenance
fix does not require an entire performance investigation. Stop when its diagnostic
question has an evidenced answer. Keep CPU work, waits, GPU envelopes, measured GPU
activity, replay and completed new-world/presentation cadence distinct. Any
whole-viewer gain needs matched uncaptured/qualified measurements and quality.

## Runtime and visual boundaries

Before runtime collection verify actual OpenHTJ2K pixel decoder identity, alongside
build provenance; OpenJPEG header parsing/encoding is separate. Inspect the actual
reconstruction execution/fallback, not just `RenderMetalMainResolutionMode` intent.
Effective controls are necessary but do not prove the selected GPU path executed.

Use [viewer-session](../.agents/skills/viewer-session/SKILL.md) for exact lifecycle
and [visual-regression](../.agents/skills/visual-regression/SKILL.md) for scene gates.
Match camera/EEP, effective settings, drawable/window dimensions and display scale.
Review stationary quality, continuous motion and movement-stop settling separately.
Keep accepted foliage, glass69520 and water69531 cases and original failed bounds
in their reports. Automated fixtures and owner acceptance are separate evidence.
The session helper never attests window layout, GPU execution or image quality.

Cleanup restores and verifies workflow settings/window changes, finalizes only
owned recorders and closes only an owned/authorized viewer. Keep raw images,
recordings, account/session data and credentials private; preserve failed receipts
and original accepted apps. Packaging/signing checks are documented in
[RELEASING](RELEASING.md), with exact-build preparation in [BUILD](../doc/BUILD.md).
