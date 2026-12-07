# Issue60 — bounded display-linked presentation

Status: central synchronization repair in progress. PPD820proves this branch's
immediate Metal3postcommit present can run before native scheduling. Old offscreen
control fails64/64; scheduled repair passes0/64and7focused suites. Corrected app
build/runtime qualification is pending.69834/69836failed; unlaunched69839also
contains the unsafe path. All remain withdrawn. [Current incident/repair](issue-60-windowserver-watchdog-20261207.md)
owns the next action; prior component success did not qualify the failed viewer.

## Source and scope

[Issue60](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/60) is an
enhancement, not a diagnosed regression. Fresh branch `codex/issue-60-display-link`
starts from fetched main `5aed0ec2e4b5a666467e4f7727dd1f267a69c5dd` on 2026-12-07.
It includes the accepted HDR/terrain integration; the old dirty Home investigation
checkout and all other candidates/worktrees are preserved. Worktree is
`/Users/dekstroza/.codex/worktrees/issue-60-display-link/Alchemy`.
PPD-808 records a defect discovered in the unpublished demand-gap draft; it is
separate from accepted-main behavior and unrelated reported renderer incidents.

Root owns surface/UI/render integration, CMake, canonical documents and the build.
Independent agents own the pure policy/fixture, command postcommit hook/fixture,
and SDL/main-loop/settings plus the native surface fixture. Shared edits are
serialized. No publication or owner acceptance is inferred.

## Native contract

This mechanism has no original OpenGL equivalent. Main5aed's accepted native
surface, frame scheduler, retained world/UI and completion owners are the baseline.
Both direct UI and fused world/UI acquire through one surface boundary. Metal3
command-buffer presentation REGISTERS before commit and ACTUALLY presents after
native scheduling. The initial implementation incorrectly replaced that ordering
with an immediate postcommit call. PPD820restores the scheduling boundary, then
checks immutable deadline/atomic epoch before ordinary present. No CPU scheduling
or GPU completion wait is added. GPU completion may follow; timed variants assert.
`targetPresentationTimestamp` is a display target, not a completion timestamp.

References: [Apple display link](https://developer.apple.com/documentation/quartzcore/cametaldisplaylink),
[deadline](https://developer.apple.com/documentation/quartzcore/cametaldisplaylink/update/targettimestamp),
[callback](https://developer.apple.com/documentation/quartzcore/cametaldisplaylinkdelegate/metaldisplaylink(_:needsupdate:)),
[latency](https://developer.apple.com/documentation/quartzcore/cametaldisplaylink/preferredframelatency).
Installed Xcode27.2/macOS SDK signatures were inspected. Link latency2 differs
from frame scheduler slots and frames-ahead; neither safety bound is removed.

One main-thread link belongs to the existing layer. A private run-loop mode is
explicitly serviced without blocking by demand/acquisition, including SDL callback
mode. Delegate callbacks only replace one bounded pending drawable/timing identity.
Main-thread lifecycle prevents concurrent callback/view destruction. Resize,
format/display changes, VSync/suspension and teardown invalidate requests. A
weak native delegate is retained explicitly. Invalidation precedes layer removal.

Import validates device, format, extent and surface/callback generations. Both UI
paths share its typed resource identity. The failed initial synchronous postcommit
hook is replaced under820by native scheduled handoff. Cancellation/precommit failure
releases it without present; submitted drawables remain retained through completion.
Missed postcommit deadlines omit present while GPU slots/resources retire normally.
An absent final demand still submits coherent offscreen world/UI work; it neither
clears the last displayed image nor fabricates a new simulation/world frame.

`AlchemyRenderDisplayLink` defaults false. VSync-off, unavailable/suspended link and
ordinary feature-off retain the native surface route. Display demand gates only
visible rendering and ordinary probes; events/idle/assets/network/voice continue.
Existing native completion pacing is preserved, rather than silently changing the
historical `gDisplaySwapBuffers=false` policy. A bounded detached timestamp census
separates registrations, deadline misses and actual presented callbacks. No world
age, input-to-visible latency, cadence gain or throughput gain is claimed.

PPD808 correction: no-demand iterations poll completed fences and uploads only;
they do not call render `endFrame`, create a UI clear, advance visibility tickets
or open logical render frames. Direct UI has a whole-transaction skip latch so a
new callback cannot admit only trailing UI batches. Delayed presentation telemetry
uses the existing session-qualified producer to reject callbacks after restart.

Optional bounded diagnostic metrics use nanosecond host timestamps. Callback
values are request/epoch/deadline/target/observed/accepted/superseded/expired;
presented and missed values are request/epoch/deadline/target/present-called/
actual-presented/surface-generation/reserved. Presented0 records a dropped image.
The attached frame tag identifies composition, not the retained source-world
frame. World-source age and repeat identity still require an explicit join.

## Validation and remaining work

- `tools/metal/doctor.sh`: exit0, M1 Max/64GiB/macOS27.2.1/Xcode27.2; two inherited
  Swift device-property deprecation warnings retained in the private log.
- `git submodule update --init --recursive`: exit0, exact pinned dependencies.
- `AL_METAL_MODE=tests AL_METAL_DEPS_DIR=/Users/dekstroza/Programming/AI/Secondlife/Alchemy-issue-61-display-edr/.cache/alchemy-deps tools/metal/build.sh configure`:
  exit0, fresh source-specific build tree, public verified decoder receipt; 846
  initial registered tests. No cache/objects copied from another source tree.
- Pure policy standalone C++17 warnings-as-errors build and fake-clock fixture:
  exit0, 30103 assertions/8 cases; integrated in canonical native binary.
- Canonical `AL_METAL_MODE=tests tools/metal/build.sh build --target almetal_tests llrender_tests`:
  exit0 after source freeze. First build/link attempt failed from an API edit
  during compilation (old surface object/new test signature); the consistent
  incremental rebuild passes. Retain build-metal-01/02 and build-focused-03.
- API+Shader Validation physical native filters: initial30438/12cases0; expanded
 42872/14cases0, including linked direct/fused UI, no-demand coherent offscreen
  output, skipped direct transaction, cancellation and session-restart controls.
  Actual clear control callbacks7/registered4/presented1/dropped3/deadline0;
  warmed UI direct2 and fused1 registrations each observe actual display. These
  are functional fixture observations, not representative cadence measurements.
- Eight selected canonical CTests pass0 with no reported skips:192243assertions/
  65cases across surface, policy, retained-world, completion, telemetry, slack,
  fences and visibility lifecycle. PPD808's256-poll gated regression is included.
  Separate canonical `alrender_tests/alframeend_test` passes0.
- Post-build slow-producer control sleeps100ms without link service, then obtains
  a fresh callback at final fused composition and an actual presented timestamp
  bracketed by that handoff. API+Shader control passes12391assertions/1case0.
  This later addition is test-only; the application remains exact code d5e922b1d3.
- `python3 tools/metal/audit_gl.py --mode strict`: exit0, source gate only.
- Harness initially rejects the added recovery paragraph for the180-line cap;
  compact pointer retest passes0/51required files. Later PPD808 addition requires
  regenerating the compact issue index before the final harness run.
- Complete canonical application build passes0 at source
  `d5e922b1d3a2efd24eacbba846abfe16e5984e2c`, version69834. Initial app build was
  intentionally interrupted130 after514completed steps to raise compiler jobs
  from3to6 with91%system memory free; incremental build-app-02 finishes0. No
  compiler defect is attributed to that interruption.
- Separately staged69834app:346ARM64components pass; source/owned-import/compiled
  OpenHTJ2K/decoder receipt verification and deep strict ad-hoc signature pass0.
  The first provenance command used unsupported `--app` and exited2; corrected
  positional invocation passes0. The validator's alpha1 argument is a format
  check only; no tag/release is created. Executable SHA256
  `07a41aff469ccbd60dd9c068873b337574bd6c5356ae7116ca55d0bed41d2044`,
  UUID `BDFF0295-BD65-34A6-91CA-5F677DB08F9B`; native library SHA256
  `f58f3653ca0115070f90495c04c34b42e3fe742d90fa9fe2db21ec605aefeb4a`.
  Generated1.7GiB dSYM passes0 and matches that exact UUID. No Developer ID,
  notarization, release publication or product performance result is implied.
- Physical fixed/variable-refresh,
  actual display movement/fullscreen/dialog/sleep/wake and matched Home/Club/
  underwater samples plus owner smoothness review remain pending. Feature stays
  off by default. Controlled pre-login smoke results follow.

## Runtime smoke, source-qualified warnings and limits

All three runs use the exact staged app/source/OpenHTJ2K0.27 decoder, a new empty
profile and nonpersistent link/VSync/debug controls. No account login, credential
copy, region navigation or normal-profile change occurs. Actual executable/log/
profile preflight passes before each CUA binding. Separate byte-zero log watchers
cover startup through normal UI Quit and finalized process absence; all six owned
viewer/watcher PIDs are absent. Return confirms the normal Quit prompt. A CUA
mouse-click attempt in the first prompt did not dismiss it; keyboard confirmation
did. This alone does not establish a viewer mouse-input regression.

| Run | Observed functional result | Retention and qualification limits |
| --- | --- | --- |
| linked001/PID67779 | Windowed3456x1916 login UI,8165callback metrics/8152presented callbacks/8118positive actual display times;2observed deadline misses. Normal Quit. | Contrary to the initial UI assumption this was not fullscreen. Telemetry stops at64MiB/68.58s before Quit;131contention/22budget drops. Full viewer log remains complete. No matched timing comparison. |
| off001/PID68882 | Native fullscreen button transitions3456x1916→3456x2168; ordinary login UI and normal Quit;0display_link metrics. |42contention losses; requested telemetry stop, no IO error or pending command at cutoff. CUA screenshots show a white/stale top-edge strip near system chrome; PPD811 remains unproved as a drawable/renderer defect. |
| linked002/PID69392 | Corrected native-fullscreen transition to3456x2168,7940callback metrics/7929presented callbacks/7842positive actual times; no missed event observed. Login widgets, changing web content and Quit prompt visibly render without the control's top strip. Normal Quit. | Requested telemetry stop,168contention drops, no budget/IO loss or pending command at cutoff. Zero observed missed events is not a loss-free deadline census. This is a functional control, not a cadence/latency or visual repair claim. |

All3logs have the same14warning caller/count set and0ERROR/FATAL. Independent
source review maps missing optional settings, previous-run marker/stat, channel
maturity, optional CA.pem and absent favorites to the deliberately fresh profile
or explicit caller branches. Thread-pool fallback INFO and pre-warm retained
renderer INFO keep their actual meaning. HTTP dumpStats intentionally logs at
WARNING; the pre-login logout marker is unopened because no region logout was
sent. The Quit notification itself logs its question at WARNING.

Separate PPD809 records source-confirmed missing-cache-directory purge/write
ordering,810the inconsistent disabled-SOCKS/HTTP-proxy defaults,811the screenshot
strip with unknown producer and812the unresolved modal-stack warning after Quit.
These are retained without speculative fixes or display-link attribution.
Private source reviews and immutable logs are under each smoke run; the first
telemetry cutoff and all losses are explicit. Native exact-world throughput,
CPU/GPU cost, queue-depth/bytes and input-to-visible latency were not measured.

## Historical delivery and superseded owner-test boundary

This delivery and its numbered gates predate PPD813. Candidate69834 is now
withdrawn and both launchers refuse to spawn it. Do not execute the historical
owner-test instructions; the [incident handoff](issue-60-windowserver-watchdog-20261207.md)
owns the current next action. These gates remain unqualified history.

Candidate folder:
`/Users/dekstroza/Alchemy-candidates/issue-60-display-link-d5e922b1d3-20261207`.
`DELIVERY.json` pins the app/executable, and the matching dSYM is beside the app.
`Start Display Link.command` and `Start Native Control.command` verify its hash,
refuse a competing viewer, use the normal profile/manual login with temporary
presentation controls, and require a byte-zero log watcher. They do not auto-login
or choose a destination. Private launcher Python/shell/XML checks pass; neither
owner launcher has been executed by this task.

1. Owner-test this exact local candidate's ordinary real frames and retained UI
   at Home/Club/underwater with matched VSync, resolution, refresh, power and
   window mode. Keep native fullscreen/actively applied Midday except deliberate
   environment checks. Subjective smoothness and supported-feature review remain.
2. Wire an explicit retained source-world identity into the presentation join
   before deriving world age/repeat counts. Current frame tags denote composition;
   callbacks, simulation worlds, completion and actual display stay distinct.
3. Qualify fixed/variable refresh, display movement, resize/fullscreen, native
   dialogs, minimize/background, sleep/wake and normal authenticated Quit. Do not
   change defaults from fixture or login-screen success.
4. Attribute PPD811 with accepted control and actual drawable/compositor/capture
   evidence before modifying rendering. Preserve809/810/812 as separate scoped
   maintenance tasks. Keep the first telemetry cutoff and later full control.

Private logs: `artifacts/metal/issue-60/` in this worktree. Historical next action
was owner scene/feature review and an explicit world-source join; PPD813 supersedes
that action. Keep the candidate quarantined and publication gate intact. No push
or issue closure.
