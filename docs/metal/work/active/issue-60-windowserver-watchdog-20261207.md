# Issue60 — owner WindowServer watchdog on candidate launch

Status: investigating; candidate69834 is withdrawn from owner testing.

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

Next: retain the verified diagnostic build and matching symbols offline. A further
live replay is a separate owner decision because the prior launch
restarted the desktop service; do not make it an automatic test step. The missing
evidence is incident-spanning command completion/submission plus actual failing
GPU/driver/resource context. CPU wait removal alone is not a GPU-hang fix.
