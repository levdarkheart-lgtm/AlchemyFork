# STOPPED — owner rejected issue60implementation

Owner orders all implementation stopped and working code restored from fresh
origin/main. Full rejected work must remain/push on codex/issue-60-display-link
for another AI to analyze; no acceptance, merge or release is authorized.

## Report and exact identity

On2026-12-07 the owner reports that launching the delivered viewer killed this
Mac's WindowServer. Incident `F15030D1-1FBD-4266-BD94-6ED57F945288` captures
WindowServer404 at12:41:32.5799UTC on M1Max/macOS27.2.1(26B131). The termination
namespace is WATCHDOG, monitoring timed out after40seconds without a successful
check-in; displayState is OFF and thermal pressure is nominal. This is not an
ordinary viewer exception report. The initial2JSON objects parse; trailing pasted
text is retained without being treated as JSON.

The stackshot contains Alchemy Native Development70316 (uptime54.58s). The exact
normal-profile linked launcher receipt starts12:40:28.834090UTC with thatPID,
candidate69834/source`d5e922b1d3a2efd24eacbba846abfe16e5984e2c`, executable SHA256
`07a41aff469ccbd60dd9c068873b337574bd6c5356ae7116ca55d0bed41d2044`.
Receipt correlation establishes the candidate involved, not the crash cause.
The owner result supersedes the earlier isolated login-screen qualification.
PPD-813 owns the report; PPD811's screenshot symptom remains separately unproved.

## Private evidence and immediate actions

Original attachment SHA256:
`ac70c7adcaa13aed21a9a1cdb43aa8d2f4b181cf0e8be5e1b46b4a6828d7dc8d`.
Private copied stackshot, launcher receipt, pre-stop log/telemetry snapshots and
analysis are under `artifacts/metal/issue-60/windowserver-20261207T124132/`.
Do not upload raw reports/logs; the stackshot contains unrelated processes.

At intake the exact viewer70316 was still alive and its watcher reported watching,
155warnings/0ERROR-FATAL and no Goodbye. Live thread/log state was preserved before
stopping it; both owner launchers are now quarantined as detailed below. No
relaunch, speculative renderer change or GPU capture is selected while the
system-level failure is unexplained.

## Required investigation

Correlate the actual viewer startup/world path, effective display-link/VSync/
reconstruction state and last committed/completed GPU work with the WindowServer
and driver waits in the stackshot. Symbolicate against the exact69834binary/dSYM
and available OS images. Distinguish application wait, GPU/driver hang and
compositor watchdog; donation/wait lists alone do not prove an owner dependency.
Inspect the retained trace before selecting bounded additional evidence. Keep
the viewer closed and candidate unaccepted until a source-grounded correction
and appropriate owner verification. Publication remains unauthorized.

## Observed timeline and keyboard relationship

The exact log selects display-linked presentation at12:40:30 and actual sole
OpenHTJ2K0.27 decoding. STATE_STARTED occurs12:40:50; HDR output is active with
headroom changing at12:40:50–51. The owner states there was no window/fullscreen/
display transition immediately before failure. The later12:41:43SDR capability
loss follows the watchdog and cannot establish the initiating event.

Actual system .ips is byte-identical to the JSON prefix of the owner's pasted
report. The additional userspace-watchdog .spin contains12samples from
12:41:22.578–12:41:28.122 (5.54seconds). Its viewer main remains in:
`reserveShadowFrame → waitUntilCompleted`, reached through ordinary reflection
probe directional-shadow capture/cubeSnapshot. The GPU submission worker remains
in IOKit/IOGPU/AGX submission. Exact69834dSYM matches the report's application
UUID `BDFF0295-BD65-34A6-91CA-5F677DB08F9B`; system cache/kext UUIDs match as well.
WindowServer's main thread has active samples and Mach-message waits in10of12
samples; the process consumes0.474CPU-seconds during the interval. This does not
prove event-processing completion. Neither report identifies a shader/resource
fault or a complete driver→WindowServer wait ownership chain. The viewer's
last-run30.806s is not itself a40s captured timeline.

A bounded audit of unchanged69834ownership paths finds that this reservation
waits on older submitted work, rejects unsubmitted work and does not hold a mutex
across the native wait. No demonstrated retirement path requires blocked-main-
thread progress. A retained pending link drawable alone establishes no cycle.
Private `source-ownership-audit.json` pins file hashes/lines and missing incident
operands. This negative audit does not establish a driver cause.

The owner points out earlier temporary keyboard non-response. A main-thread GPU
wait prevents that owner's SDL input dispatch, so a common mechanism is plausible.
PPD806's earlier69825/source70e episode has no matching GPU/input sample and
predates this display-link patch. Keep the relationship unproved. PPD815 separately
records optional probe refresh reaching the same unbounded low-level wait. The
captured ordinary-probe identity does not distinguish required missing-default
lighting bootstrap from optional refresh. A valid deferral must occur before
face/slice mutation and preserve all completion/group/resource bounds.

## Containment and retained evidence

After the original report/launch/log/telemetry were copied privately, a bounded
1s live sample was taken at12:45:25.581. It retains only5main-thread observations
in background sleep after recovery, not the earlier GPU wait. Candidate identity
and SHA were rechecked before a single SIGTERM at12:46:26.069; the log emits
Goodbye12:46:27 and the exact viewer is independently absent. No force kill or
new viewer launch occurs. The watcher terminates `process_identity_unavailable`,
so do not report its final state as `normal_quit_observed`; its raw log and the
separate kernel/process checks retain the limit. The current WindowServer is
PID70447 on the same boot UUID, corroborating service restart after oldPID404.

Both candidate launchers check a local quarantine marker before any spawn;
calling the linked launcher exits2 with the withdrawal reason. The app and
matching symbols remain intact for offline analysis. No accepted app, profile,
cache or graphics preference is replaced. No raw crash/log/capture is uploaded.

Private evidence includes exact raw hashes, `report-analysis.json`, shared-cache
symbol mapping, actual .ips/.spin copies, `spin-analysis.json`, pre-stop snapshots,
live sample, stop receipt and a bounded12:40:20–12:42:00unified graphics log.
The latter contains post-watchdog DCP/reset/resource messages; it does not identify
the originating GPU draw. Actual-spin SHA256:
`ff5c5b9f9bbc3b4c53a0a0d367ed7b98aa2e40ac1b8ea73068ea57ff47f59f4e`.

## PPD814 command-history remedy and actual checks

The original recorder covers only12:40:30.244865–12:40:40.151438, ending at its
64MiB limit. It reports26003full/257contention/5171budget losses and one created,
uncommitted command at cutoff. World startup and the watchdog are not covered.
No analysis of this trace can identify the stalled shadow command.

An explicit `ALCHEMY_METAL_DIAGNOSTIC_PROFILE=command_timeline` now retains
command/create/commit/completion/abandon/wait/marker identities and the bounded
presentation/policy/scene metrics while filtering high-rate outer-loop frames and
general metrics before enqueue. Full remains the default; invalid profile values
fail closed. Headers name the profile and footers separate filtered counts from
losses. The actual program literal `Alchemy streamed shadow view` is allowlisted.
No shader, GPU submission, wait, presentation or keyboard behavior is changed.

- `tools/metal/doctor.sh`: exit0 after the incident.
- Canonical tests-mode `build --target almetal_tests` with6jobs: exit0.
- API+Shader Validation selected telemetry CTest: exit0,533assertions/11cases.
  The new65536frame/196608general-metric flood uses a16KiB output/64record ring,
  retains command/presentation IDs and footer, reports exact filtered counts,
  and preserves stop/restart/stale-callback controls. Existing full-mode bounds,
  native completion and privacy tests remain intact.
- Independent source review finds no blocking issue in this recorder change;
  that review does not qualify the WindowServer failure or live recorder cost.
- Source`68358f3d3d928d3c18e91ec373240a4dd150a930` canonical tests-mode
  `build --target alchemy-bin` with6jobs: exit0, diagnostic app69836. Offline
  `verify_app.sh`: exit0,346ARM64/0invalid. Static source/import/compiled-feature/
  OpenHT receipt verification and deep strict ad-hoc signature: exit0. Validator
  alpha1 is a format check; no tag/release is created. Executable SHA256
  `2fcf641faaee3f4284a4c5f80e6dbe30342b3e030a5c8a7da63d9c55e8b77c76`,
  UUID `D7D46FC2-CCF3-31F1-9A34-F466B8669953`. This app has not been launched,
  does not replace the withdrawn app, and is not qualified as a GPU-hang repair.
  Offline dsymutil exits0 and its retained dSYM matches the exact executable UUID.
- First CURRENT refresh exceeded the160line recovery cap; compacted retest
  passes51required files. Earlier source/owner failures are retained.

The owner subsequently authorized exactly one diagnostic replay, documented below.
That authorization is used; no further viewer launch is authorized. CPU wait
removal alone is not a GPU-hang fix.


## Single authorized69836 replay — failure reproduced

The owner explicitly authorizes one monitored launch with linked/VSync enabled,
normal profile and manual login. Separate single-attempt launcher preflight
verifies exact68358/executable hash; it preserves existing window/environment
state itself, clears inherited diagnostic/profile overrides and selects command_timeline.
The original69834quarantine remains intact. No automatic capture or second launch.

Actual launch13:16:58.315UTC/PID84960/watcher84962; runtime confirms sole OpenHTJ2K
0.27 decoding, display-linked mode and STATE_STARTED13:18:24. Owner reports the
same stuck viewer/WindowServer crash and3535displayed FPS before the freeze.
New incidentF5E9C47E-5602-44AA-AA4F-F4C2EA4267BC captures WindowServer70447 at
13:19:22.6369UTC, WATCHDOG40s/displayOFF, same bootUUID. ReplacementPID85405
corroborates restart. System .ips/.spin and byte-zero run/final snapshots are
private under `authorized-replay-69836/`; exact hashes remain in final/hashes.json.
For this second run the owner confirms entering fullscreen just before the freeze.
OldWindowServer logs a Space switch13:18:35.369; SDL delivers resize1728x1084/
pixel-size3456x2168 events at13:18:35. Display request/presentation policy and
surface generations remain3 across this interval and recovery. No prior→new
extent delta is independently observed. This is a useful trigger correlation;
the first incident's explicit no-window/display-change report remains unchanged.
At13:18:45.906 the oldWindowServer reports display1 stuck after10.00263seconds
unreadiness, then all displays stuck. That implied onset is near the completion
frontier; it does not identify a faulty application command or driver owner.

The full stream retains startup/world/stall/recovery/cleanup in44,533,885bytes.
Requested-stop footer reports0full/0budget/0IO loss,173contention drops and distinct
164972filtered frames/521094filtered metrics. Command totals created/committed41021,
completed40984/pending37 at cutoff are not a loss-free census or all-GPU-idle proof.
Record21559 completes13:18:35.812310; next recorded completion21566 occurs
13:19:23.038895, a47.226585s gap. Main-thread wait21567 runs47.221912s, endsstatus4;
21566–21611 later report completed/error0. The shadow wait is downstream evidence.

An attempted bounded live sample is interrupted without a retained sample file;
keep its console and report that gap rather than inventing main-thread samples.
After preserving the retained trace/reports, exact kernel-path/hash/start-token
checks precede one SIGTERM13:20:29.008. Goodbye13:20:31, watcher process_absent at
13:20:32.998 and independentPID absence verify cleanup. Both builds remain
withdrawn; single-attempt marker blocks replay. No raw evidence is uploaded.

## FPS816 and command attribution817

Original408fd6c014 counts one FPS event in idle/update_statistics with one display
per outer turn. Issue60decouples those clocks while retaining unconditional counts
and per-outer-period rate averaging. Statusbar/stats/performance FPS can therefore
count service loops even when rendering is skipped. Owner3535is not independently
logged and cannot be called GPU throughput or actual display cadence.816owns the
small elapsed-wall-time/submitted-render accounting correction, pending offline
qualification. Idle/network maintenance and its observation clock must remain.

Main/frame368 command21566 is masked as other_command because the fixed program
literal Alchemy production UI frame is absent from the label allowlist. Its commit
ends1.375microseconds before request9657's present-call in the same frame; this is
a strong source/temporal join, not captured per-command pipeline/resource operands.
Its native GPU interval spans47.04s; this is an envelope, not proven GPU busy time.
The positive presented timestamp precedes its reported GPUStart and remains
unexplained.817adds the exact fixed label and explicit producing-command identity.

Apple's [CAMetalDisplayLink contract](https://developer.apple.com/documentation/quartzcore/cametaldisplaylink)
documents committing before ordinary present; its [deadline contract](https://developer.apple.com/documentation/quartzcore/cametaldisplaylink/update/targettimestamp)
permits GPU work after that CPU deadline. Do not select a scheduled-present rewrite
from generic drawable guidance or the timestamp anomaly alone. Next: finish816/817
component checks and inspect the captured UI/resource/driver frontier offline.
No shader/resource fault, corrected hang, further launch or publication is claimed.

## Scoped offline corrections816–818

816counts successful surface transactions from the real LLRender submit owners
over a250ms elapsed-wall-time window; all FPS display/API consumers use that
sample. Idle/network maintenance and the outer trace clock remain unchanged.
First six-CTest attempt has five passes and one fixture failure: a freshly written
zero sample is not necessarily the completed LLTrace period's weighted mean.
The repair keeps transitional mean/last-value semantics explicit and checks the
next zero-valued period, without sleeps or a production clock change. Legacy
service-loop FRAMETIME/gFPSClamped/tuning statistics remain outside this correction.

817retains the exact fixed UI command label and puts the immutable same-session
producing command ID in presentation/missed values[7], or0when unobserved. Native
positive-presentation and expiry controls join it to real command lifecycles;
dynamic label privacy and stale-session rejection stay intact.

818observes the exact NSWindow's four public will/did fullscreen notifications
on the main thread and invalidates the existing callback epoch even at unchanged
extent. Teardown detaches/nulls the private observer before link/layer removal;
SDL keeps its delegate. No transition latch or failure-notification assumption
is added. Native posted-notification controls cover old acquired/pending demand,
fresh work after unmatched will, feature-off native presentation and old/different
window isolation. They do not prove actual fullscreen event ordering or the
WindowServer hang's correction. Independent reviews find no blocking issue.

Canonical incremental816–818component build exits0. Repeated six selected CTests
with API+Shader Validation pass0: surface128506/14cases, telemetry564/12,
frame-end8/3, FPS24581/5, frame-fences2232/10 and UI bindings7921/8; total163812/
52cases, no reported skip. Retain both the initial failed fixture log and final
test-offline-816818-02.log. Post-incident doctor exits0. Full app build/static
verification remains next; it will not include a viewer launch.

The failed69836app is copied byte-for-byte before rebuilding the build-tree app;
failed-app-preservation.json identifies its unchanged executable hash and matching
retained dSYM.69834also stays intact/quarantined. No failed evidence is overwritten.

Source`6d05ff120a06501b0f75c137564319204708eeac` full canonical app build exits0,
version69838, without launch. Final source review confirms inherited819logging
uses nominal10seconds even when its elapsed check is much longer. The scoped
repair snapshots actual elapsed time for both check/division, preserving the
threshold, admitted-attempt numerator, message/jitter fields and reset. This is
separate from816submitted-surface FPS and from physical display cadence. No new
test is added for this two-line arithmetic correction; exact app compilation and
static source review are the verification boundary. Final app rebuild is pending.

## Final offline application and next evidence

Source`4822613859a5cdbde6f68c155c0ec7d2cb468bf1` canonical tests-mode/6jobs
`build --target alchemy-bin` exits0 as69839. It includes the unchanged tested
816–818code plus819logging arithmetic. `verify_app.sh` passes346ARM64/0invalid;
source/import/compiled-feature/OpenHT receipt verification, deep strict ad-hoc
signature and strict GL source audit exit0. Validator alpha1 is a format check;
no tag/release is created. This is static provenance, not runtime decoder or
rendering acceptance. App69839has not been launched.

Executable SHA256 `051413f9485290de104a04ec61a427705dfb922fb176904f94fb9f4f1b71c0fb`,
UUID `F6A0D4EA-F448-33BF-9C91-2E63A9E1A3DA`. Offline dsymutil exits0 with an
empty diagnostic log and matching UUID; post-symbol hash remains unchanged.
Exact receipts/logs/symbols are private in `offline-69839/`. Both failed apps and
matching symbols remain preserved. No new owner launcher or further live scope.

The focused checks establish rate accounting, explicit command joins and observed-
boundary epoch retirement. They do not establish actual fullscreen event ordering,
normal-world stability, physical presentation/latency improvement or813repair.
Retain806unproved input relationship and815optional-admission follow-up. The next
missing evidence is the actual stalled production-UI encoder/resource context;
any further targeted GPU capture requires a separately authorized live scope.
Keep the viewer closed and all changes local; no owner acceptance, push or issue
closure is inferred from these builds/tests.


## PPD820 — unsafe Metal3handoff identified after rejected handoff

The owner correctly rejects the prior unresolved-crash handoff.816–819were
secondary corrections, not a resolution. Fresh API/sample comparison identifies
the actual synchronization bypass introduced by issue60: nativeMetal3commit
returns while status is Committed, then our immediate callback calls drawable
present before Metal registers scheduled writes. The accepted native method
registers command-buffer present before commit; its actual ordinary drawable
present occurs AFTER scheduling. There is no conflict with CAMetalDisplayLink's
commit-before-actual-present requirement. The earlier opposite interpretation
and header/test contract were wrong.

Native offscreen-only regression on the old003039production code observes
64/64premature callbacks and fails387checks/1case (386pass/1fail, exit42), with no
layer/window/onscreen present. Corrected native scheduled handoff gives0/64and
387/1pass0. Logs are retained as test-820-baseline.log and
 test-820-scheduled-offscreen.log in offline-69839/. An accidental old-binary
repeat before linking finished is labeled test-820-oldbinary-before-link.log;
it is not a failed result from the repaired code.

The selected repair replaces the synchronous postcommit API entirely. Native
scheduling invokes the one-shot handoff; invalid/expired work drops, submitted
resources still retire. A distinct atomic epoch and atomic present-call timestamp
make delayed callbacks independent of main-thread policy/Cocoa state. The drawable
is explicitly retained through GPU completion even when no presentation follows.
No CPU waitUntilScheduled, Metal4API, shader change or scheduler-bound removal.
Independent audits found no demonstrated UI backing-reuse dependency cycle.

Intermediate integration exits8because two fixtures asserted the old synchronous
contract: shared-event dependencies can defer scheduling itself, and actual present
may follow endFrame's CPU return. Corrected tests verify commit returns with GPU
work pending, then release the dependency; fresh slow-producer presentation is
bounded by the actual deadline. All original failure logs remain. Independent
review also finds draft callback allocation inside commit could escape scheduler
accounting;821preallocates/catches it during registration before admission.

Final native build and7API+Shader CTests pass0: surface128507/14cases,
completion467/3, telemetry564/12, frame-end8/3, FPS24581/5, frame-fences2232/10,
UI-bindings7921/8; total164280/55cases, no reported skip. This proves removal of
the unsafe source ordering; corrected startup/fullscreen and WindowServer outcome
still require the new actual application, which has not been launched.


## Final owner rejection and stop

The guarded69841run is rejected: owner reports8–11FPS at Home versus prior~20,
and the FPS statistics lose the prior dotted/smooth presentation. PPD822/823
retain these reports without inventing a baseline comparison or visual diagnosis.
The ordering counterexample and native tests do not establish an acceptable viewer.

Owner explicitly stops all work. Exact19843receives one identity-checked SIGTERM
at15:07:32.863; Goodbye15:07:34, watcher19845process_absent/safeQuit marker and
independent absence of viewer19843/watcher19845/guard19850verify closure. The
guard sends no signals. No further implementation, tests, profiling or viewer run.

Owner explicitly requests issue-branch publication for another AI to inspect.
All changes are retained on codex/issue-60-display-link. Restore this working
checkout to freshly fetched origin/main; do not revert/merge remote main. Private
raw reports/logs/captures remain local; code, tests and sanitized evidence are on
the issue branch. Branch publication does not grant acceptance, merge or release.
