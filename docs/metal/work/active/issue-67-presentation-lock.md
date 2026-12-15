# Issue67 — interpolation presentation lockup

[Open issue67](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/67), PPD841.
The earlier [experiment/lifetime history](issue-67-frame-interpolation-experiment.md)
remains intact. This is a separate captured hang, not a recurrence of the
null-owner callback lifetime crash. A local repair is now prepared; owner
continuation and normal-Quit acceptance remain pending.

## Source and ownership

Reuse the completed isolated issue67checkout on new branch
`codex/issue-67-presentation-lock`, from fetched origin/main
`4198afc14c90a4e04d0bfc470e08c2e9e16089a0`. The old branch ref/app/evidence remain.
Main is untouched; the array experiment remains separately on its local127branch.
Surface/callback/interpolator bytes match the hanging70020/eeb7500 exactly.
Root owns ledger/PPD/CMake/integration/build/tests; native agent owns only assigned
Surface/helper/test paths after registration. No concurrent canonical build.

## Observed failure and recovery

Owner enables interpolation in normal-profile Home Spatial75. Shader arrays
wereOff. At10:08:56UTC generation reaches501real/2generated submissions,
498real/0generated positive presentations, one cancellation/oldcallback. Main
render/status logging then stops while background HTTP logging continues;
watchdog expires in Pipeline:RenderGeomDeferred at10:09:57. No product crash is
claimed. Continuous actual-log watcher remains present through forced exit.

Two bounded native sample attempts (3s/1ms with15sdeadline, then1s/10ms with45s)
time out without finished stacks; retain both failures. A read-only bounded
LLDB attach, all-thread backtrace45frames and explicit detach completes0 in4.7s.
Main thread is blocked in presentationVisibility atSurface720 on the same mutex
as the CoreAnimation presented callback atSurface181. Metal completion is inside
completePresentationPair atSurface300, generated presentAtTime, waiting on a
QuartzCore unfair lock while source scope holds both pair-event and Surface-state
mutexes. This proves an owned lock/native-call dependency obstructing main and
callbacks. QuartzCore's private reverse-edge owner remains inferred.

All raw logs/stacks/identities/failed samples are private under the issue127
owner-run hang receipt; no account data or raw trace is published. Exact native
fileSHA is5aec41825238c2de0dbe5363b7be5977ae58695ecaf05064427cbde8a4d56be7.
Owner explicitly authorizes forcequit/reopenOff. Identity-checked SIGTERM does
not exit in5seconds; authorizedSIGKILL ends only the frozenPID13876. Exact unchanged
signed70020 is reopened asPID49552 with only --set RenderMetalFrameInterpolation
false, preserving normal profile, camera/environment/quality/reconstruction.
New actual startup/soleOpenHTJ2K0.27.0 and UI login screen are verified with a
new byte0-to-Quit watcher. This is recovery, not a repaired interpolation test.

## Repair and validation boundary

Native presentation must be issued on the existing main Surface mutation owner
without holding application event/state mutexes across CoreAnimation calls.
Preserve strong presented-handler ownership, Surface generations/epochs,
visibility admission, bounded2pair budget, deadline-tail monotonicity and exactly
once lease retirement. Avoid a new per-frame allocation or an unbounded async
queue. A pure unlocked call on the worker would race Surface mutation and is not
an adequate repair. Use existing owners and a bounded handoff if required.

Require a deterministic actual-production helper/native-call reentry regression,
late/cancelled/abandoned pair controls and focused CPU/API/GPU checks. Canonical
build/package/strict-source/decoder/signature checks and owner same-mode continued
generation/presentation plus normalQuit remain necessary. No image, FPS, latency,
allocation or whole feature acceptance is inferred from host tests. No code push,
main merge or release authorization is supplied by this bug report.

## Local repair and executed checks

Source `d3f25e8eb252f90a40f40d05fcc0de0035d1e8a9` moves native pair issuance
to the existing main Surface owner. GPU completion writes facts into a fixed
two-slot owning mailbox and returns; one coalescing main dispatch source and
visibility/acquisition pumps drain it. Native presented-handler registration,
presentation, layer setters and consumer/native releases run outside application
state/event locks. Epoch/generation checks, bounded pair ownership, finite issued
deadline tails and strong callback ownership remain. Drawable acquisition can
wait at most100ms for an older submitted copy's worker handoff, with a steady
clock bound and no main-dispatch dependency. No new per-frame dispatch block or
growing queue is introduced. Interpolation remains defaultOff.

The focused CPU test executes the production lock-scope helper and mailbox:
55assertions/5cases pass. A private old-lock-scope control compiles and fails
exactly3reentry assertions, without hanging. Native Surface syntax using actual
project flags passes. These are host checks; the scheduler-release flag is a
model, not actual Metal scheduler/presentation evidence. Independent read-only
review finds no remaining scoped blocker. Strict owned-API audit passes with
0blocking/0scan errors; harness51 and diff check pass. Canonical configuration
passes for the separate `Alchemy Interpolation Lock Review` channel, reusing
only this checkout's existing build tree and shared pinned public dependencies.
Canonical build and applicable native API/GPU checks are next.

The recovered70020 session ends with owner logout10:39:16UTC, Goodbye10:39:26
and watcher process-absent10:39:28. It was not terminated by this repair task.
Full byte-zero-through-Quit review shows ongoing rendering and no logged GPU
command failures/ERROR/FATAL. Significant server403/material retry and missing
texture failures remain separately documented in the private review; they are
not excused or attributed to interpolation. All event-poll timeout endpoints
are attributed, but individual held durations are not logged, so expected
no-event completion is not certified for each timeout.

Private evidence root: issue-67-presentation-lock-20261215, including exact
CPU/syntax/negative-control commands and results, configure/audit receipts and
recovered session review. An agent's accidental Surface-only edit in primary
was preserved privately, applied to this assigned checkout and reversed only
from primary; primary4198 is verified clean. No app/settings were touched by
that correction. Source is not pushed; sustained same-mode owner interpolation
and normal Quit remain required before acceptance/publication.

## Canonical candidate70013

The first canonical build atdd757db94a passes. Its existing native hidden-pair
test, with API/GPU validation actually enabled, exposes one cancellation-reason
regression:75/76assertions pass, but the original Surface cancellation text is
replaced by the new generic handoff text. The failed control is retained.
Commit542e34c49a7593d850d012ef3abe11591bff207e restores that text inside the
existing locked preparation, keeping GPU-failure reasons distinct. The incremental
canonical build passes. No test oracle is weakened.

Final canonical test selection is six file suites: Surface handoff, paired
deadline policy, native Surface resources, frame interpolator, Temporal
presentation and Spatial presentation. All6pass:3,265,154assertions/39cases,
90.44s elapsed. Four native processes print both Metal API and GPU Validation
Enabled; hidden pair registration/cancellation is included, not actual paired
scanout. The test binarySHA is559dae04aef00537d569de4d2c3f681a44bc26b67f27f766364d1e887a7ad74d.

App `Alchemy Interpolation Lock Review.app`, version26.4.0.70013, embeds source
542e34c49a and selected OpenHTJ2K0.27.0 marker. ExecutableSHA:
c76cc4d26be7aa3ed9b4ea5a4a58431e4af4b87d3f086565f7cb5c8fa6ba44fb.
Builtin metallibSHA:
ff7eb11e36111bfb2377fab998d49d522d5940420f5d3d6c81db373ea4c5620c.
ARM64 verification passes346slices/0invalid; deep/strict codesign verifies
ad-hoc signing, not DeveloperID/notarization. The app is separate from the
preserved70020array and earlier69964interpolation apps.

Exact app launched10:49:41UTC asPID86703 with normal AlchemyNext profile and
only interpolationOff session override. Watcher86704 starts frombyte0; actual
PID-open log, sole OpenHTJ2K decoder and source/binary/shader identity verified.
Home is observed entering world without camera/avatar/environment interaction.
Owner then enables interpolation and reports responsive after a minute. Actual
Spatial75 motion/generation and positive paired presentations are confirmed;
the initial logged On span is shorter than the owner's report, so continued
log review is collecting the actual duration. Normal Quit remains pending.
No FPS, latency, whole-feature or broad image/mode qualification is inferred.

## Owner pacing failure, PPD842

Owner then reports10–12FPS and strange frame(mean). The responsive-after-minute
answer is not overall acceptance. Actual status over69logged seconds has
about11.4real plus11.2generated positive presentation callbacks/second, versus
about31.5logged real FPS beforeOn. Generated callbacks are real evidence of the
effect running, but do not certify unique visible cadence/order. Repeated
two-credit admission suspensions, reseeding, time-discontinuity resets and
variable pair intervals/tails remain observed. PPD842 is registered before
corrective implementation; no publication is approved.

The2second sample/10ms attempt times out15seconds without a stack file. A bounded
read-only LLDB attach/backtrace/detach succeeds0/5.43s at10:58:15UTC. The exact
candidate main stack is QuartzCore CAMetalLayerPrivateNextDrawableLocked →
ALMetalSurface::nextDrawable963 → appendDrawablePresentation435/generated=false
→ finishFrame3549. Actual source submits the still-unsubmitted offscreen
UI/interpolation/copy command later at3573. This confirms the live second-drawable
wait before that submission. It does not measure the total percentage of time
spent there; the debug pause is excluded from representative pacing observations.

Wall-clock time between real worlds sets the next half interval, while issued
future pairs hold the three-drawable surface and presentation-held generation
credits. Source therefore supports a scheduling feedback mechanism. Native work
will separate the finished offscreen UI/interpolation submission from later
bounded display-copy submission on the existing queue, retaining truthful effect
delta time, leases, cancellation and exactly-once history settlement. No FPS
counter, quality setting, camera or environment change is part of the repair.
