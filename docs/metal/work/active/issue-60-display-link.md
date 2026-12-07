# Issue60 — bounded display-linked presentation

Status: doing; default-off implementation and qualification in progress.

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
Both direct UI and fused world/UI acquire through one surface boundary. The
existing route registers command-buffer presentation before commit. Apple requires
display-link drawables to use ordinary drawable `present` after render commits,
by `targetTimestamp`; GPU completion may follow. Timed present variants assert.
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
paths share its typed resource identity. A dedicated synchronous postcommit hook
owns ordinary present; cancellation/precommit failure releases it without present.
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
- Eight selected canonical CTests are running: surface, policy, retained-world,
  completion, telemetry, slack and fences pass; visibility lifecycle is pending.
  PPD808's256-poll gated regression is included in the passing fence suite.
- `python3 tools/metal/audit_gl.py --mode strict`: exit0, source gate only.
- Harness initially rejects the added recovery paragraph for the180-line cap;
  compact pointer retest passes0/51required files. Later PPD808 addition requires
  regenerating the compact issue index before the final harness run.
- Complete application build/verification, physical fixed/variable-refresh,
  actual display movement/fullscreen/dialog/sleep/wake and matched Home/Club/
  underwater samples plus owner smoothness review remain pending. No viewer
  has been launched for this task. Feature stays off by default.

Private logs: `artifacts/metal/issue-60/` in this worktree. Record failed controls
and exact final source/application identity before owner testing. Next action is
finish the selected tests and complete app build, fix in-scope failures and qualify
the complete candidate without changing the default.
