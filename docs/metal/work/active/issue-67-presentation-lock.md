# Issue67 — interpolation presentation lockup

[Open issue67](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/67), PPD841.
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

## Split candidate70021 and live rejection

Sourcef0a89b0c58d2ca1c408e77eb8e59df9f41aaaa14 contains the local split:
229089f004/c0b092d752 commit and settle ready-pair offscreen production before
either drawable acquisition. Seeds/Off/fallback retain one command. A separate
bounded copy frame uses the same scheduler/device queue and retains Consumers
independently. The production stack-only transaction helper reports the first
commit truthfully on every later acquire/copy/submit failure; its CPU48/4check
passes and its private old-order control fails as expected.

1aa11a6880 releases source Consumers/admission credit after copyGPU completion,
before the release-store that permits main retirement; lightweight native pair
ownership remains through callbacks. b6ec57f8c1/f0a89b0c58 retain a non-null
producer completion token for split pairs and reject any non-completed producer
status before native presentation, without waiting or holding application locks.
The actual native fixture covers unsplit, successful same-queue producer and
abandoned producer, source release before main pumping, and duplicate cancellation.
Physical GPU-error injection is not performed. Independent review finds no blocker.

Canonical configure/build pass for the separate
`Alchemy Interpolation Submission Review.app`, version26.4.0.70021. Seven affected
file suites pass3,265,373assertions/44cases in21.95s; four native processes report
both API/GPU validation enabled and their retained output has no failure/error
rows.346ARM64slices, deep/strict ad-hoc signature, strict owned-API audit
(0blocking/0scan errors), harness51 and diff check pass. This does not certify
DeveloperID/notarization. One extra native command/frame/planner transaction is
allocated per ready generated pair; the no-new-per-frame-allocation gate is not
claimed. No new queue or quality/FPS accounting change is introduced.

ExecutableSHA06eca282fea5a0126240ea2a11206095905bd5ed6d02815365e334a3bf1e22c3;
builtin metallib remainsff7eb11e36111bfb2377fab998d49d522d5940420f5d3d6c81db373ea4c5620c.
The compiled source and sole selectedOpenHTJ2K0.27.0 marker are verified. Old70013
is quit normally through UI: logout11:16:53UTC, Goodbye11:16:55, exactPID86703
absent/watcher-safeQuit11:16:57. New exact70021 launches11:17:40 asPID20794 with
normal profile, only interpolationOff override, new byte-zero watcher20795,
actual sole decoder and exactPID-open-log verification. Home login/world is
observed without successful camera/avatar/environment actions.

Owner reports On15–17, then17, then14FPS, then supplies13.2FPS/90.1msmean/
72.6msjitter and11.4FPS/100.7msmean/100msmedian screenshots, with150→42→150ms
oscillation. This is a failed performance/pacing result. Initial prospective
116s actual status window has1489real+1489generated positive notifications,
zero drops/cancellations/oldcallbacks and no budget-denial/producer-gate error;
notifications are not unique visible scanout cadence. Off logs are30.5/30.1/30.1.
The later steady On rate also declines; no net gain is claimed.

A bounded3second MetalSystemTrace is saved86,617,384bytes, exit0, recorder plus
finalization74.155s (11:23:58.591–11:25:12.758). Actual TOC duration3.912180s
(11:24:00.616–11:24:04.528) differs from requested3s. Four new unpresented
callbacks at11:24:01 are adjacent to collector attach; cause remains unassigned
and the complete collector-active interval is excluded from representative FPS.
GPU/submission and CPU/presentation exports are being analysed offline. Earlier
failed sample10:57:05–20 and LLDB10:58:15–20 are excluded from old-candidate pacing.

Owner confirms exactly: "OFF — FPS and frame times recovered". The toggle is
bounded after last On status11:28:14 and by the owner answer; its exact instant
is not invented. Subsequent Off logs29.3–29.9support recovery. Keep interpolation
defaultOff and this joint candidate local/unaccepted. Remaining work is the
saved timeline cause, not another speculative tuning round; no main merge,
code push or release is performed.

## Saved timeline result and next corrective boundary

Actual GPU execution joins1201/1202target command buffers to their current
native labels; the unmatched leading edge is excluded. Conservative per-label
first/last-edge exclusion yields combined named MetalFX compute+fragment Active
union median12.439ms/44samples, containing11.060mscompute and1.297msfragment
medians. These medians are not an additive whole-frame budget. UI producer
Active union is12.823ms/51samples; drawable copy Active union0.400ms/42samples.
The copy envelope13.374ms includes dependencies/gaps, not copy math alone.
Shader Timeline is disabled: no spill/per-draw-counter claim is made.

In the common interior0.458797–3.794042s, target main has979.661ms of actual
CoreAnimation next-drawable wait intervals. Across the complete exported wait
population there are82intervals/1036.170ms union;45waits exceed1ms, with
22.002msmedian and74.926msmaximum. Two approximately55ms gaps without recorded
GPU activity coincide with54.235/53.811ms of main drawable waiting. This is
blocked wall time, not CPU execution or hardware occupancy. The largest166.7ms
GPU gap has no drawable-wait overlap. Running-only CPU samples around it are
under immediate UI buffer/native IOGPU buffer allocation; the blocked primitive
and share of cost remain unclassified. No invented cause is assigned.

The first split removed holding the producer unsubmitted and eliminated the
observed budget-reset churn in the prospective test, but main still performs
both blocking acquisitions. Next repair must decouple that display work from
real-world production using a bounded owner, preserving immutable real UI and
generated source backings, Surface epochs/layer lifetime, source completion,
truthful history settlement and explicit queued-versus-submitted semantics.
One lifetime worker may wait for drawables; it must not capture a raw Surface,
NSView/window or renderer pointer, wait on main, create a second Metal queue,
or use an unbounded async job stream. Main remains the native presentation/
window-mutation owner. Best-case targeted avoidable stall is the measured
22ms median blocking acquisition; actual net saving remains to be tested.
MetalFX's measured GPU work is retained rather than disguised by changing delta.

Owner explicitly says to continue frame interpolation and leave the separate
array branch alone.70021does not include the array menu; that omission is
explained and accepted as the current experiment scope. Both branches share
main4198; issue127full0054342/eeb7500 and its app remain preserved, with no
application-source overlap with these presentation fixes. No integration occurs.

## Bounded deferred presentation candidate

The saved70021 session ends normally at11:52:20UTC; its byte0 log watcher records
process absence/safe Quit at11:52:22. Final main submissions/completions/failures
are55136/55134/0. All raw startup-to-Quit warnings and handled input failures
remain in the private live-review receipt. No viewer is left running during
native fixture/build work, and later teleport/content activity is excluded from
the original Home comparison.

The new candidate keeps two immutable real-UI snapshots and generated output
leases behind one process-lifetime serial CPU acquisition worker. It uses the
same canonical native Metal device, command queue and resource Plan. Main admits
without waiting; producer completion makes a slot ready. Copies retain their
source until GPU read retirement, then publish only native drawables and light
observations to the existing unlocked main-only presentation handoff. Full,
stale, hidden and old-epoch display work cannot trigger synchronous fallback.
Reference presentation remains available for an unsupported preflight generation
and initial startup authority. Queued/skipped frames are explicitly unpublished;
they do not advance current/startup/native-exact evidence or invent generated FPS.

Reviewer-written27eb08573f adds actual production-worker fixtures for BGRA8 and
RGBA16F bytes, real-only and generated pairs, source/lease retirement, fixed2
queue pressure, blocked acquisition with nonjoining stop, abandonment and late
epoch cancellation. Their project-flag syntax check passes; GPU execution and
canonical candidate build remain pending. Initial full-tool run under the
unconfigured system Python fails only because PyYAML is absent; the supported
project virtual environment is used for the retained rerun. No code push or
owner acceptance follows from this implementation.

Native core28c8ed743b and benchmark445055d27f are now frozen for combined
qualification, with test idle/stop extensionf0c6c5d452. Supported-venv tool tests
pass289checks(one existing skip); doctor confirms M1Max/nativeARM64/Xcode27.2.
Strict graphics source audit passes with0blocking/0scan errors. The initial
harness correctly rejects the stale compact issue index after PPD updates;
regeneration preserves634unresolved records and the rerun passes51required files.
No viewer/capture/GPU test overlaps the build.

Canonical e3032fc844/app70029 build completes0. Initial physical worker suite
with Metal API/GPU validation fails1/283assertions in4cases: abandoned producer
releases its generated lease but observer destruction is0instead of1. PPD843
retains this introduced candidate defect. libc++ small-buffer std::function
move can clone without clearing its source; persistent slot callbacks therefore
need swap/exchange into empty destinations. The immediate oracle is unchanged.
Actual-Surface integration fixture now adds real-only/generated sequential
admission, callback identity, cancellation and repeated stop; syntax0, runtime
pending. Benchmark CPU source-exact19cases/1860assertions pass0 privately using
canonical flags/static dependencies; initial missing probe-policy link is retained
and corrected by linking its actual existing CPU source. No viewer is launched.

## Qualified deferred review70031

Helper536fdce807 repairs the observed small-function retention; it leaves the
original immediate oracle intact. Canonical configure/build exits0 for
source536fdce80715bf1ad66ae8253c2c1b53bab41ac6, channelAlchemy Interpolation Deferred
Review, version26.4.0.70031. Eight focused CTests all pass in21.07seconds with
API/GPU validation:49cases/3,266,064assertions. These include the original failed
worker case, both actual-Surface adapters, the UI transaction, main handoff and
Temporal/Spatial presentation. The isolated first Surface run skips a real-only
visibility subcase; the complete affected Surface suite subsequently runs both
variants with no skips. Positive native callbacks are observed, not interpreted
as representative display cadence. No API/GPU validation errors are printed.

ExecutableSHA2565c131396ad5d662864b245edf6e39d69e042f95267c5ecda7c4449e33a6ee967;
builtinmetallibff7eb11e36111bfb2377fab998d49d522d5940420f5d3d6c81db373ea4c5620c.
All346Mach-O slices areARM64; deep/strict ad-hoc signature verification passes.
The embedded source literal matches536fdce807. An initial identity helper refuses
a relative path, and a private literal check uses mmap membership incorrectly;
absolute identity and mmap.find correct those tooling checks against the same
unchanged executable. Private receipts retain the failed attempts. This is a
local review app, not DeveloperID/notarization or broad release qualification.

Next: launch this exact candidate in the normal profile with interpolationOff
and byte0 log watch, verify runtime soleOpenHTJ2K and actual source/profile, then
owner prepares the unchanged view and triesOn. No camera/environment/quality
overrides are authorized here. PPD842 pacing remains unknown until that trial;
PPD843 remains pending joint owner acceptance. Arrays remain separate.

Exact70031 starts at12:32:57UTC asPID93490 with watcher93491 from byte0 and
only interpolationOff launch override. Actual kernel path/hash, target-open log
FD, normal AlchemyNext profile and both runtime OpenHTJ2K0.27.0 pixel-decoder
messages are verified. Through12:33:38startup has4warnings and no ERROR/FATAL;
caller/context review continues. CUA observes the correct70031 login screen
with saved Home destination; no login, camera or world navigation is performed.
Owner is asked to prepare the same Home view withOff before the On trial.
The session remains under continuous log watch; no owner performance result yet.

## Owner70031 On rejection and safe recovery

Owner confirms same Home Spatial75/EDR ready withOff. Last six loggedOff
periods12:58:56–12:59:46 are25.9/25.7/25.9/25.8/25.6/25.9FPS(mean25.8), not
raw presented-frame intervals. On starts12:59:52. First sixOnperiods average
20.4FPS; owner reports the display frozen. Main commands continue, so no
CPU-lock conclusion is claimed for this failure. At final13:02:53 counters are
producer3244real/19generated; positive presentation1real/0generated; deferred
queued2154/skipped1090/copies28/28; stale/cancelled/old0,dropped3. No gain or
generated display cadence is established. LLDB attach times out20s plus3s
interrupt without stacks; debugger terminates, target remains running.

ExactPID93490 receivesSIGTERM only13:02:53 and reachesGoodbye13:02:55; noSIGKILL.
Watcher process-absence13:02:57; byte0 raw==full log3,740,835bytes/10,410lines,
0rotation/truncation/UTF8 gaps.137warnings, noERROR/FATAL; actual logout snapshot
failure is preserved separately under493 rather than hidden by severity census.

Same70031 reopensOff as4104/watch4107 at13:02:57. Owner reports incomplete avatar/
world then frozen again. Logs instead establish simulator/capability failure: a
100.946second unanswered circuit reaches disconnect at13:04:47; noOnstatus orGPU
execution error. PPD348 retains the observation family and unknown root cause.
After exactSIGTERM13:07:43 the app reachesGoodbye13:07:46; noSIGKILL. Full raw
log965,118bytes/4,446lines matches watcher; terminalprocess_identity_unavailable
is reconciled by independent viewer+watcher absence, not silently counted as
the stronger watcher terminal. A native logout snapshot succeeds in this run.

Restore preserved70021/sourcef0a89b0c58d2ca1c408e77eb8e59df9f41aaaa14 rather than
retry70031: PID5521/watch5522,13:07:47, same normal profile and only interpolation
Off override. Original known artifact version/executable06eca282…/metallibff7eb…/
signature guards pass; restore launcher explicitly allows current checkout code
to differ from that preserved binary. Owner logs in themselves13:11:14. Actual
Spatial752592x1626→3456x2168/EDR, main/logical failure0 and continuing rendering
pass the prior100second disconnect boundary. Content403/material failures remain
real/unresolved under774; this is not a clean-content or new performance result.
No controls, login, environment, camera or world navigation are performed by root.

Two independent read-only reviews identify PPD844 before corrective edits:
spatial preparation active2 denial invalidates motion history, Bridge suspends
its effect predecessor and cancels Surface's shared epoch, and following seed
reset cancels it again. Asynchronous real UI snapshots check that same epoch and
are discarded silently. No direct observer→input credit cycle is found; two
legitimate incomplete producers can exhaust the lane. Do not simply keep
mismatched motion/color history or raise caps. Generic SDL/swap pumping was
traced and ruled out as the proposed missing-pump cause. Next proof must cover
continuous production and actual Bridge cancellation before another owner trial.

## PPD844 coherent Spatial pressure candidate

Renderer acceptance class remains Class3: the existing interpolation experiment
is explicitly defaultOff, with ordinary real presentation as reference; no
default/quality acceptance or cadence gain is inferred. This is a correctness
repair inside that experimental path. The earlier saved22ms main-drawable wait
remains the measured stall target; this repair does not remove MetalFX's measured
12.44ms GPU cost or promise a net gain. No shader math/cap/queue/decoder changes.

Typed spatial_budget_skip is admitted only for actual in_flight/frame_work
pressure with a matching last-admitted motion descriptor, Surface/device/output
context, dimensions/origin/medium/Z, fresh cut-free camera and0<delta<=200ms.
Denied real worlds do not begin/stage/commit motion history. Bridge retains the
matching admitted colour/time and leaves compatible real-display epochs alive.
The first next-admitted MetalFX call ingests that coherent longer predecessor
without exposing its already-old midpoint; only the following admitted pair can
expose generated output. Explicit cuts/context/time/failure resets stay strict.
Temporal/Aurora behavior, snapshot/nativeExact authority and Off reference stay
unchanged. New committed encoded/withheld/skip diagnostics distinguish the work.

Regression846895691f contains actual Bridge native seeds, four gated overlapping
producer bursts(fixed2slots plus skipped third), typed pressure, real callbacks,
ingest-only recovery and generated resumption, plus explicit camera-cut/Surface
generation cancellation controls. It assumes no nonzero native drawable IDs.
The shared-event test control intentionally uses documented nativeHandle and
asserts the resulting opaque test encoding; production typed-resource policy is
unchanged. Source-only canonical Release-flag syntax passes; physical GPU tests
and a negative control remain unrun while owner uses restored70021. The candidate
will compile into the inactive Deferred Review bundle, preserving running
Submission Review5521/sourcef0a89 and its profile. No owner On run is requested
until the actual overlapping regression and hard controls execute successfully.

Pressure candidate9977ee0a8abba1aef455a509254e887fe2d3b1cb builds canonically
as26.4.0.70037 in the inactive Deferred Review bundle. Its implementation is
1897ac80a2 plus diagnostics folded into the existing formatter at9977 (no new
per-frame formatter call). CPU-only temporal-history filter excluding metal
cases passes21cases/1994assertions. All346Mach-O slices areARM64; deep/strict
ad-hoc signature, embeddedsource and strictsource925informational/0blocking/
0scanerrors pass; harness51passes. Preserved running70021's executable hash
and deep signature are independently unchanged after this build. No new
physical GPU/performance/owner acceptance or allocation census is claimed.

Candidate executableSHA256e6821ba6fb0d4aa8d95ef969babb7932f3c5e7e3e1d4d29f0ea4388cc098b359;
builtinmetallib remainsff7eb11e36111bfb2377fab998d49d522d5940420f5d3d6c81db373ea4c5620c.
NewpressureCTest is registered but unexecuted. A private targeted negative
control is being prepared by restoring hard history invalidation only at the
typed pressure branch, retaining the current packet API. It is not labelled a
complete original536binary. Both control and repaired actual Surface/nativeFX
fixtures must execute after the owner closes the current viewer, before another
On review. Owner current scene/navigation/content activity is excluded from the
earlier matched Home baseline; root has performed no corresponding actions.

## Owner-directed exit from standalone scanout detour

After owner closes70021normally13:40:14, exactviewer/watchabsence isverified.
The targeted hard-reset mutant fails at the intended firstburstcopycount:
2cases/422assertions,1failure, no Metalvalidation error. Repaired9977 runs all
copy/history/ingest/withhold/resume/hardcancel assertions but fails one strict
positive-display assertion onburst0 (975/976assertions pass). This is not a pass.

A faithful one-frame Offreference prerequisite is added to the test and kept
strict. It returns0nativepresentedTime inallthree sections before interpolation
evenstarts. The corresponding primed mutant failure is at that reference
prerequisite, so it is NOTcounted as the intended negativecontrol success. A
subsequent owned-window layout/nonblockingrunloop/CAflush test-only attempt also
fails there. Metadata shows active/key/main/visible/unoccluded/fullattached
nonzero geometry, App-running0. Missinghostlifecycle remains a hypothesis, not
a proven production cause. All failed receipts and exacttestpatch are private.
No sleep/retry/tolerance/oraclewaiver is introduced; the failed fixture remains
retained and unqualified.

Owner explicitly objects to time spent on this standalone test. Stop this
detour. Run the other8affected native validation suites, rebuild/pin the actual
review app after test-only changes, and use the owner-prepared real Offview for
one bounded live check. This changes the validation plan, not the failed test
result or publication gates. No broad release/scanout/cadence/default acceptance
is implied. A test-target build changed inactivebundleInfo70037→70038 without
relinking viewer; it is not launched. Finalfullappbuild and identity/signature
checks must reconcile that metadata before any review launch.


## Owner70039 live result and PPD845

Final source64586c90c57bb5dd1ac043ec984595318603ffd4 builds70039; executable
f350dbc8cfa3902aea37dbb985123ad3d563fafa6867521c117e7b88599a530f,
metallibff7eb11e36111bfb2377fab998d49d522d5940420f5d3d6c81db373ea4c5620c.
Other8native API/GPU suites pass49cases/3266064assertions in20.84s; the separate
standalone pressure/scanout fixture remains failed, not excluded as a pass.
Startup14:00:12, ownerlogin14:00:49, Spatial75effective2/EDR active14:00:51.
Normalprofile, only interpolationOff launch override, OpenHT0.27 sole pixel
 decoder verified. Actual PID32427/watch32428 have continuous byte0 coverage.

OwnerOn14:05:22 stays responsive. Complete immediateOff6 mean31.733FPS versus
On6 mean22.633; earlier selectedOff6mean31.883 retained. Owner switchesOff and
confirms responsive/recovered; recoveredOff6mean29.467, not identical enough to
claim a paired speedup. At first33seconds757world producers yield318deferred
admissions/439skips and copies316/315. PositiveR315/G187 callbacks prove progress,
not unique display cadence. Of502ready MetalFX outputs250are withheld after
real-only budget skips. At63seconds callback deltasR597/G354 (~9.48/5.62 per
second, coarseUTCseconds) remain below Off real-loop rate. Performance fails.

SecondownerOn starts14:13:12; no stale-status freeze is inferred from the prior
Off interval. Both phases keep callbacks/copies progressing. FinalOn14:15:05
cumulativeR2443/G1443, deferred secondphase1075queued/1481skipped, copies1073/1072,
stale/drop/cancel0, oldcallback1. Owner closes; Goodbye14:15:16. Rawwatch exactly
matches8879574-byte log, no rotation/truncation/UTF8loss, no ERROR/FATAL/GPU or
circuit failure; logical/mainfailed0, snapshotreadback completes. Content28
material failures/6exhaustions/4texture403 transitions remain real unresolved.

PPD845 is registered before edits. Source confirms optional MetalFX is encoded
before display admission, then producers are committed even on slotfull. Fixed2
slots remain occupied across producerGPU, serial drawable acquisition and copyGPU;
which phase dominates is not measured. Owner correctly asks for that distinction.
Existing MetalFXbusy median12.439ms and58%displayrejection imply an optimistic
avoided-work ceiling about7.2ms per world, not a prediction or additive frame cost.
The next scoped Class3 correction keeps defaultOff, caps and queues unchanged:
Spatial capacity hint before optional motion/credit, authoritative slot reservation
before UI MetalFX, and gap withholding only for real-only worlds actually queued
for display. Temporal/Aurora full-slot behavior is outside this newgate. Add fixed
cumulative phase timings to the same status formatter for the next actualviewer
run; no separate private test-host rounds. Current source-only changes are not
a viewer performance result. No publication or default flip is authorized.


PPD845 implementation reviewed before qualification: Surface main-only capacity
hint precedes Spatial motion/credit; UI reserves the actual fixed slot before
Bridge encoding. Capture finalizes the same ticket and binds the current Surface
epoch after Bridge may reset. Both typed skips retain strict matched predecessor
validation; settlement marks a real history gap only when display admission is
queued/reference, not when a full/hidden owner rejects it. A transition that hides
a Surface between reserve/finalize cannot leak a slot: only queued capture is
acknowledged, and Ticket ignores acknowledgement without a producer token. New
fifth deferred case checks two pre-producer reservations, full rejection, immediate
RAII return including the unused-ack case, same-slot finalization, double-finalize
rejection and stopped-reservation retirement. Existing exact SDR/EDR snapshots and
producer/native lifecycle cases remain unchanged except timing assertions.

Read-only reviews find no remaining blocking lifetime/history issue. Important
scope limit: UI still invokes Bridge on skipped reservations. Ordinary Spatial75
full-slot packets have already skipped optional work through the main-only hint;
Temporal/Aurora and exceptional context transitions are not claimed universally
gated. Caps, queue depth, ordinary Off and shader math stay unchanged.

Fixed cumulative stats separate: producerwall capture-finalization→terminal
callback (includes failed terminal producers); producerGPU valid successful native
start/end; readywait producer terminal→worker selection (including stale ready
slots); G/R nextDrawable callwall includes nil/exception calls and records maxima;
copywall immediately before command creation→terminal callback (CPU encoding,
queueing,GPU,callbackdelay); copyGPU successful valid native start/end; slot
residence reservation→exactly-once free (including unused/abandoned reservations).
Each has its own sample count; nested intervals are NOT additive. All totals/max
use seconds internally and raw cumulative milliseconds in the existing status
formatter. No new queue/thread/block or per-frame heap owner is introduced; an
actual allocation census is unrun. These observations will describe the new
candidate, not retrospectively measure the old70039 residency split.

Doctor passes on M1Max/macOS27.2.1/Xcode27.2. Initial harness run correctly rejects
stale next-defect ID/index after registering845; update846/index637 repairs that
metadata and51required-file validation passes. Original failure log is retained.
Initial test-target compilation passes before final timing/acknowledgement edits;
it is not final source qualification or a runnable-app identity receipt.


PPD845 candidate `a042ae1200220d3a10fc8285e72a58505359ced9` builds canonically as `26.4.0.70040`.
ExecutableSHA256 `1d50e220084647b760b188538f437c0582e3b4b27298aafd3db657a3cee9d428`; builtinmetallib unchanged
`ff7eb11e36111bfb2377fab998d49d522d5940420f5d3d6c81db373ea4c5620c`. All8affected native CTests pass in20.56s,
50cases/3266137assertions, with MTL_DEBUG_LAYER=1 and MTL_SHADER_VALIDATION=1;
no validation failure rows. Deferred case now5cases/356assertions including
reservation/no-producer acknowledgement cleanup and timing populations. CPU
history filter excluding metal passes21cases/1994assertions. All346Mach-O slices
ARM64, deep/strict ad-hoc signature and embedded source pass. Doctor passes;
strict owned-boundary audit0blocking/0scanerrors. The separate standalone pressure
scanout failure remains retained/unqualified; these selected8are not a claim that
all registered tests pass. No live performance/cadence/allocation/owner acceptance
or publication yet. Reopen this source-pinned candidate with only interpolationOff
session override; owner drives login/camera and controls. Next On test checks
`display early skips` activation, encoded/withheld work, admission rate and raw
phase totals, with quick abort if presentation stops progressing.


## Rejected70040 and PPD846 transaction diagnosis

Normal-profile70040/sourcea042ae120022/PID45133 launches14:25:02 with only
interpolationOff override, source/hash/signature/decoder0.27/logFD3 verified.
Ownerlogin14:25:42, actualSpatial75scene2592x1626→3456x2168/EDR14:25:44.
Offselected6[33.0,32.1,32.3,31.9,31.4,31.6]mean32.05; On14:27:22.
The29s bounded phase has2completeOn periods28.5/27.7 mean28.1, not a median
or unique display cadence. Callbackdelta69real/29generated (~2.38/1.00 per
coarseUTCsecond), copies88/88, encoded35/withheld3, earlydisplay125,
Spatialbudget0, dropped7/oldcallbacks13/stale1. This is a FAILED live result,
not a gain despite improved real-loop FPS over70039.

|70040 interval observation|Mean ms|Samples|
|---|---:|---:|
|Producer capture-finalization→terminal callback|62.719|748|
|Producer nativeGPU start/end interval|11.386|748|
|Ready→worker selection|0.0183|748|
|Generated nextDrawable wall|12.547|32|
|Real nextDrawable wall|12.926|94|
|Copy command creation→terminal callback|52.700|88|
|Copy nativeGPU start/end interval|24.050|88|
|Reserved slot→free, including discarded/unused|71.114|748|

Raw totals retained; means have distinct sample populations. Nested intervals
are NOT additive or exclusive GPU busy time. Worker scheduling wait is tiny;
producer/copy/acquisition residency is substantial, but that is not the whole
cause of missingcopies. Newgate changes workload; this does not retrospectively
split70039's original58%full events.

Ownerfirst questionnaire response says smooth, then explicitly corrects it:
'During being enabled it was jerky', 'With off it recoveres', and 'jerky and
freezing occasionally'. Preserve the correction as rejection. Root says no
repeatOn needed. LastOn14:28:20 hasR147/G66, copies188/188, queued1437/skipped218,
encoded76/withheld5, displayearly276, Spatialbudget0, dropped17/old32/stale2.
QuietOnstatus afterward is owner-confirmedOff, not a stalled-On inference.
OwnerQuitGoodbye14:33:40; exactPID/watch absent, full3422092-byte rawwatch equals
log without truncation/rotation/UTF8loss. Main/logicalfailed0, noGPU/circuitfailure,
snapshotreadback succeeds. PPD482TextureFetch residuecleanupwarning retained.
Region restarts in5minutes; capture is saved and no more live check is requested.

Two read-only reviews identify PPD846 before repair: real3 reports earlyskip1
but queued3/skipped0—the denied no-motion frame takes a freed slot atterminalUI.
Real32 rejects time, real33 immediately fails missingBridgepredecessor. Real39→59
adds20queued, ready and retired producers while copies11/11 and acquisitions12
stayflat, stale/drop/cancel0. Sourcevalid(currentepoch) is the releasing edge
before acquisition. Pipeline motion/time commits earlier than Bridge effect/color;
a Bridge time rejection clears its predecessor while the next pipeline typedskip
can still refer to its newer committed motion. This repeats cancellation/reseed.
Actual numeric deltas/predicate operands are unlogged; do not pretend every
predicate was observed. Fix final display denial and generation-only expiry
without weakening actual cut/context/visibility/Surface or200ms generation gates.
No code/default/performance acceptance or push/main promotion is authorized.


PPD846 source correction (unqualified): terminalUI treats typed display denial
as final for that producer and cannot reacquire a newly freed slot. Fully admitted
ordinary Spatial packets carry explicit spatial_real_packet; Temporal/Aurora stay
generic. Hard pose/context/medium/Z/dims/origin checks remain before typed omission.
Omission encodes no motion/FX and may carry its true aged interval to expire only
optional generation. Bridge keeps its certified Spatial context independently of
optional predecessor color, checks owned native texturedevice rather than
 dereferencing borrowed Context.device, and preserves compatible real epochs on
ordinary generation expiry or missing FX history. An admitted aged packet still
executes NO MetalFX: the finitepositive<=200ms actualgenerationgate is unchanged,
also for seeds. A later genuinely fresh interval may internally seed current as
previous without exposing a generated midpoint or canceling compatible real UI.
Explicit camera reset, context/output/Surface change and visibility failure stay
hard boundaries. Actual evaluated delta is logged numerically without clamping.

New native component tag[interpolation-history-recovery] uses an explicit
non-scanout Fixture(false); existing two pressure/reference cases keep the same
TRUE default and strict reference/positive assertions, and remain unqualified.
Newcase gates a real-only GPU producer before expiry, exercises actual .26/.28
omitted intervals, a .30admitted noFX rejection, then a genuine .02native seed.
Compatible oldreal must still GPUcopy; camera cut, outputepoch and Surface resize
must cancel it. This proves native GPU/history ownership, never physical scanout
or performance. No fixturehost/runloop/sleep/oracle workaround is added.


PPD846 candidate `4ea9d0143beeb10e5cc556cf622fe13bfea7b843` builds canonically as `26.4.0.70042`.
Executable `1432c45bec5353db985a3fc6275dfad69d6bb963c672aca3250b9f9c46ea028f`; builtinmetallib unchanged
`ff7eb11e36111bfb2377fab998d49d522d5940420f5d3d6c81db373ea4c5620c`. New focused GPU/history component passes
689assertions/1case including compatible plus3hard-boundary variants, with actual
Metal API Validation Enabled and Metal GPU Validation Enabled log proof. Existing
8selected native suites pass50cases/3266137assertions in19.79s; CPUhistory excluding
metal passes21cases/1994assertions. Selected native total51cases/3266826assertions.
No API/GPU validation failure.346ARM64 slices/0invalid, deep/strict ad-hoc signature,
embeddedsource, strictGL0blocking/0scanerrors,51file harness pass. Doctor's prior
same-host M1Max/macOS27.2.1/Xcode27.2 receipt remains valid; no host/toolchainchange.

This component proves GPUcopy/history recovery and hard cancellation, not scanout,
cadence, latency, allocation or performance. The separate original pressure/reference
fixture remains failed/unqualified; its positive oracle was not waived or rerun.
No further private host/performance rounds. Candidate is readyOff for ownerlogin
once the region restart permits, with normalprofile/camera/settings unchanged and
only interpolationFalse sessionoverride. Root will monitor exact actualstartup
throughQuit and wait for owner scene readiness; no automatic login/navigation.
No owner acceptance, push/main promotion or release is authorized.


## LOCAL RESUME CHECKPOINT — 15 December 2026, owner reprioritization

**Interpolation is NOT fixed or accepted. Do not push/merge this repair branch.**
Owner now asks to preserve it locally, complete three separate main promotions
and the GitHub release, then return to interpolation. Do not restart old tests,
lose this lineage, or treat a newer main head as containing these local repairs.

### Exact stopped state

- Worktree: `/Users/dekstroza/.codex/worktrees/issue-67-frame-interpolation/Alchemy`.
- Working branch: `codex/issue-67-presentation-lock`; create a stable local
  `codex/issue-67-checkpoint-20261215` ref at this handoff commit.
- Last implementation4ea9d0143beeb10e5cc556cf622fe13bfea7b843; prior docs5c84d5d894.
- Last app26.4.0.70042, `Alchemy Interpolation Deferred Review.app` under
  `build-Darwin-ninja-os-arm64-issue67-spatial-pacing/newview/Release`.
- Executable1432c45bec5353db985a3fc6275dfad69d6bb963c672aca3250b9f9c46ea028f;
  builtinmetallibff7eb11e36111bfb2377fab998d49d522d5940420f5d3d6c81db373ea4c5620c.
- Owner session PID56708/watch56709 ended normallyGoodbye14:58:41UTC; both absent.
  No viewer, GPU test, capture or canonical build remains running.
- Normal profile, sole startup override interpolationFalse. Root never logged in,
  moved camera/avatar, changed environment/quality or toggled owner controls.
- Owner selected full-screen Home Spatial75/EDR; actual resize14:50:41 to
  scene2592x1626/output3456x2168. No cross-region/restart/view comparisons are valid.
- All evidence lives privately below `.codex/private/alchemy/issue-67-presentation-lock-20261215`;
  current `continuity.json`/`owner-session.json` identify exact runs. Do not upload
  raw logs, trace, account/environment details or private captures.

### 70042 live failure (preserve, do not repeat blindly)

OwnerOn14:51:36. Same-view completeOff4[27.4,26.7,26.3,26.0] mean26.6FPS;
On2[22.1,20.5] mean21.3. Over30s positive callback deltas188real/146generated
(~6.27/4.87 notifications/s, not unique displayed cadence), copies192/191,
queued235, stale37, earlydisplay399, encoded187/withheld0, dropped4/oldcallbacks21.
The residual queued−submittedcopy−stale6 is NOT6occupied slots; cancellation and
pending event populations require reconciliation (cancelled exists in Stats but
is not printed). Ownerexplicitly says OFF—stilljerky/freezing. No acceptance or
matched postOff recovery is inferred. No further ownerOn was requested.

30s timing means(ms,distinct N): producerwall90.126[235], producerGPUinterval
23.849[235], readywait0.0254[235], generatedacquire18.212[186], realacquire
37.623[229], copywall77.862[191], copyGPUinterval49.555[191], slotresidence
204.677[234]; acquiremaxG/R59.360/99.900. NativeGPU timestamps are command
ENVELOPES, not exclusive shader busy time. These intervals nest and cannot be
added. All12 status transitions with actualdelta>200ms had reseed/expired reason
and unchanged generated_encoded on that row; no clamp was used. This is joined
status evidence, not GPU argument readback.

Ownerlater independently changes toTemporal75 at14:56:44(request7/effective3),
thenOn14:57:21. That separate run is not the prepared Spatial comparison; by
14:57:51 realcallbackdelta35/generated0, copies130/130, queued270, stale0,
generationencoded172. Spatialdelta/earlyskip fields are stale in this generic
Temporal route. Preserve mode identity; do not combine phases or claim it works.

Full4131677-byte startup→Quit log equals continuousrawwatch, no truncation,
rotation orUTF8loss. Main/logicalfailed0, no logged GPUexecution/circuitfailure.
Drawable-unpresented callbacks remain cause unknown, native status4/error0,
visibleknown/value1/1; do not attribute them to the compositor without evidence.
One TextureFetch delete-list residue warning remains existingPPD482.

### What is implemented and proved locally

- Existing lock/observer/async-submission repairs and all rejected candidates stay
  in branch history; knownOffstable70021 SubmissionReview artifact stays intact.
- PPD845/846 final display denial: a no-motion typeddisplaySkip cannot reacquire
  a newly freed slot atterminalUI. Nextpreparation gets that opportunity.
- Explicit Spatialreal disposition separates optionalgeneration recovery from
  Temporal/Aurora. Hard camera/context/output/Surface/visibility boundaries stay.
- Aged/missingFX history expires without cancelling compatible real snapshots;
  fresh actualfinitepositive<=200ms permits internal seed, no fake/clampeddelta.
- New native GPU/history case689assertions/1case/4boundaryvariants passes.
  Existing8affectednative suites50cases/3266137assertions pass API+GPUvalidation;
  total selected51cases/3266826. CPUhistory21cases/1994 passes. Canonicalbuild,
  doctor,346ARM64/signature/embeddedsource, strictGL0blocking/0scanerrors,51file
  harness pass. This does NOT establish pacing or owner acceptance.
- Original standalone pressure/physical-scanout fixture remains FAILED and
  unqualified. Owner explicitly ended its test-host detour. Its strict reference
  and positive-display oracles remain unchanged; new component Fixture(false)
  tests GPUcopy/history only and does not waive them. Do not repeat host rounds.

### Current root cause / next design boundary (READ-ONLY; not implemented)

Source and log show requiredreal is coupled to optionalG twice. Worker acquiresG
thenR and commits neither copy until both return; stale/validity failure can drop
wholepair. After BOTH copies complete, Surfacepolicy intentionally schedules
G=max(now+1ms,previousR+half), R=G+half, withhalf=actualADMITTEDFXendpointdelta/2.
One realready request279118.529907 schedulesR279118.642570:112.663ms deliberate
additionaldelay. Sample145unique loggeddeadline snapshots had medianRlead74.886ms
andhalf73.135ms; this sampled subset is NOT a complete per-pair distribution.
LongerADMITTEDgaps enlargefutureRholds; held drawables inpool3 can stallacquisition,
lengthen fixed2snapshot residence, trigger display denials and further enlargegap.
Specific recycled-drawable/cost-share attribution still needs a joined timeline.
Changing one timing constant or raising caps does not solve this contract.

Proposed direction (not coded): stagedREAL-first copying with one existing serial
acquisitionworker. Acquire one unassigned drawable, then assign to readyrequiredR
beforeoptionalG—even ifR became ready duringacquisition. Submit/publishRcopy
independently. Realdeadline has a fixed explicit intentionallatencybudget B and
SAME CACurrentMediaTime hostclock, never moves because FXadmission slowed. Atmain
firstRreadydrain useG onlyifalreadycopied/timely/content-valid; issueG thenR.
OtherwiseRonly, permanentlycloseGopportunity. NeverissuefutureRthenassumelaterG
at an earliernative deadline will reorder safely. Do not drop real because G is
stale. Keeptwoimmutable slots/three nativeDrawables/no growing queue. Preserve
sourceUI andgenerated leases until respectiveGPUreads retire. Include generic
acquisition-in-flight in idle/resize/stop; stop nonjoining; no appmutex across
nativeissue. Main-only nativeissue remains the selected contract. FullGPUpriority
would additionally moveoptionalFX outof requiredUIproducer and admit its complete
motion/FX/copycost onlywhenknownslack exists; samecanonicalqueue is nonpreemptible.
Unknown slack meansnoG, not a fictional timing gain. Such a rewrite needs explicit
state/lease/cancellation tests before another owner run. No implementation chosen.

Before coding, establish B and independentrealdeadline/closure semantics plus
content eligibility: an output spanning skipped-but-already-displayed real frames
must not be replayed as their newest midpoint. A205ms average slotresidence with
2slots gives an illustrative stationarycapacityestimate2/.205*2≈19.5outputs/s,
belowOff26.6—not a hardlaw or prediction after changing retirement boundaries.

### Apple API / prior trace investigations (completed, no new runtime collection)

InstalledmacOS27.2SDK `MetalFX.framework/Headers/MTLFXFrameInterpolator.h` and
Apple docs confirmdeltaTimeSECONDS; .03 is correct, not milliseconds. Motion is
currentpixel→previousColorlocation; nativeoutput/input scaling and existing
rowstorage/finalflip/projection mapping are consistent at owned sourceboundary.
No units, polarity or missingmandatoryprovider bug was found. RequiresPrevColor
YES only makescaller ownpreviouscolor. Withoutreset, previousColor MUST equal
colorTexture from precedingMetalFX ENCODE, not preceding merelyrenderedworld.
SkippingrealB afterlastFX A permitsFX C onlywithA,C→A motion,actualC−A. LatestB/C
cannot be substituted unreset. Wrapper permits worldIDgaps, correctly no +1rule.
Two seedcalls are wrapperpolicy backed by retained actualM1Max evidence(first2
pass-through,3–6generatedchangedimages), not an Apple fixedcount guarantee.
Descriptor.scaler is optionalnullable; SpatialScaler is not the temporalprovider
protocol. MTL4 shares the continuity contract, no documentedstateless escape.
Sources: developer.apple.com/documentation/metalfx/mtlfxframeinterpolatorbase/
prevcolortexture, deltatime, motionvectorscalex; local SDKheader283 forseconds.

Offline raw reduction of retained70021/sourcef0a89b0/PID20794 MetalSystemTrace
ppd842-timeline-20261215T112358Z,11:24:00.616→11:24:04.528UTC(3.912180s):42interior
copycommands(excludefirst/last of44) combinedGPUActiveunionmedian0.4000415ms,
range0.354875–0.668542,sum18.515577ms; G-source-order median0.190333/R0.220854ms.
Labelsidentical; G/Rmapping uses exactsourceorder+encoderIDs, nottexturebinding.
Copyenvelopemedian13.3738125ms; gaps498.130ms,77.3%overlaprecordedMetalFXactivity.
MetalFXcompute+fragmentunionN44median12.438730ms. Intervals overlap/nonadditive;
event-loss coverageunavailable. This does NOT measurecurrent70042copycost or
quantitativelyexplainits49.55msenvelope. Privatecopy-active-offline-analysis.md/json
retain rawprovenance. Reuse these facts; do not inventanothercurrenttrace.

### Owner's ordered interruption / return procedure

1. Saveall interpolationstate LOCALLY oncheckpointbranch; no upload/merge/release
   of interpolation work. Current viewer and GPU tooling are closed.
2. Promote existing small-loop/array optimizations alwayson, remove experiment
   choice/reference wiring, scopedissue/PR, merge/pushmain andclose. Existing127
   covers this task; originalarraytree0054342 stayspreserved until integration.
3. Newbranch/issue for both poolfixes alwayson across ALL MetalFXTemporalmodes,
   excludeAurora; qualify modewidening, merge/push andclose issue/PR.
4. Newissue/PR retire CoarseExposureMeter and UnshadowedProjectorBatching
   completely, notjusthidecontrols. KeepHalfSSAO. Merge/push andclose.
5. Trigger existingGitHubrelease from finalmergedmain with explicitownerauthority.
6. ReturnHERE. Fetch/reconcile all new owneracceptedmainline into workingrepair
   branch, reviewconflicts/wholeacceptedlineage; do not overwrite or lose this
   checkpoint, or silently resume oldbaseline without newproductionchanges.
   Rebuildsourcepinnedcandidate onlyafterintegration. No furtherOnuntilcoherent
   realpriorityproposal/tests; ownerdriveslogin/camera/environment/controls.


Owner correction after the checkpoint: REMOVE HalfSSAO TOO. The retirement PR
must delete allthree performanceexperiments (HalfSSAO, CoarseExposureMeter,
UnshadowedProjectorBatching); fullresolutionSSAO/fullmeter/scalarprojectors remain.
This supersedes only the earlier keepHalf note above. Promotion order and local
interpolation pause remain unchanged. Current queue lives in the separate private
production-promotions-20261215/promotion-state.json; do not resume interpolation
before allthreeproductionpromotions and GitHubrelease are handled.


## Return after production work — 15 December 2026

The ordered interruption is complete. [PR128](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/128)
promotes arrays, [PR129](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/129)
promotes both pool fixes for all MetalFX Temporal modes except Aurora, and
[PR131](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/131) removes all three
performance experiments including Half SSAO. Issues127/125/130 close. Accepted
main936b9a7715 and exact [Alpha18 dispatch](release-alpha18-main-20261215.md) are
recorded; package/publication is still pending. No interpolation repair ships.

Working branch now merges that accepted main into local24a81ad4a6. Stable checkpoint
`codex/issue-67-checkpoint-20261215` remains exactly24a81ad4a6. Temporal-preparation
conflicts retain both local typed Spatial admission-reset flags and main's
automatic pool policy, deleting obsolete setting/configuration tracking and its
toggle-only invalidation. Generic hard-boundary/history invalidations remain.
CURRENT/WORK combine observed release and local repair state. No source reset,
viewer launch, owner-control change or performance round occurred. Post-merge
qualification has not yet run; this is lineage integration, not a repaired app.

Next: specify real-first copy ownership and fixed independent real deadline,
including content eligibility across skipped-but-displayed real frames. Two
read-only agent reviews are checking those contracts before code. The earlier
failed70042 result and the original unqualified physical-scanout fixture remain
unchanged. No push/main merge/release authority exists for this working repair.


### Resumed source review — no new behavior implemented

Local merge3955bc54d9 includes accepted main936b9a7715. Builtin/Aurora shaders,
pool-motion owner, settings/menu and presets are byte-identical to main; retired
Half/coarse/batch API names and obsolete pool-toggle configuration are absent.
Harness and diff checks pass. No post-merge canonical build, viewer launch,
GPU capture or new owner On test has run. Interpolation remains unaccepted.

Two independent read-only reviews refine the next contract:

- Reserve the existing Surface pair owner before its real copy. Submit real
  independently; generated completion must not publish the same owner twice
  into the mailbox, because duplicate publication currently cancels the owner.
- One acquisition worker takes an unassigned drawable. After it returns,
  recheck all ready required real outputs before optional generated work. Track
  acquisition-in-flight in idle/resize/stop; stop stays nonjoining.
- Publish once on real-copy completion. At the first main real-ready drain,
  freeze expected outputs to real-only or generated-plus-real and close the
  generated opportunity permanently before handlers/native calls. A late
  generated result releases its resources without cancelling the real output.
- Keep separate real-ready and all-copy-terminal facts. Submitted GPU reads
  retain each source until their own completion. Native releases/observer
  destruction and presentation remain outside application mutexes.
- Pin a real deadline to a CA host-clock stamp taken before optional Bridge
  encoding, plus an explicit fixed latency allowance. Never derive that
  allowance from slowed On/FX admission gaps or completion time. A late real
  output issues promptly; optional work cannot move its deadline.
- One healthy Off interval (about37.6ms in the retained Home run) is only a
  candidate latency allowance, not a measured cure or selected production
  policy. At14real/s it leaves less than2ms beyond the35.7ms midpoint gap for
  optional work. A larger allowance buys intentional input latency. The
  precise allowance and anchor/late-real rules must be chosen before coding.
- Require generated copy ready, matching context, a future native deadline
  with lead, and the last irreversibly issued real-world content equal to FX's
  previous encoded endpoint. An already-issued intervening real means ingestion
  only, even when FX A-to-C history is valid. Actual content comes from
  `color_owner->source_frame`, not the per-UI `packet.source_frame` serial.
- Preserve actual FX delta and previous-encoded-color continuity. Keep real
  and generated produced/copied/issued/positive-callback populations distinct.
  Native callback totals do not establish unique visible cadence.

Bounded regression cases belong in the existing fake-layer/real-Metal component
fixture: required real arriving during optional acquisition; real copy completing
while another acquisition is blocked; stop/resize with acquisition in flight;
GPU-gated source leases; late/duplicate generated closure; deadline invariance;
intervening content and retained-UI redraws. No new test host or weakened original
scanout oracle. Optional FX remains in the required producer/canonical queue, so
this stage alone cannot promise Off throughput or strict real deadline delivery.
Do not repeat another owner On run before a coherent implementation and tests.


## Selected next local repair — real-first deferred presentation

Owner explicitly corrects the premature stop and directs continued interpolation
work. Implement now in existing native owners; keep defaultOff, local/unaccepted.
Use an explicit50ms experimental real latency allowance anchored with the actual
CA host-clock observation before optional Bridge encoding. This is a declared
local test policy, not a measured cure or production latency acceptance. The
requested real deadline never scales with admitted FX gaps or copy completion;
late real/native-order constraints are reported separately. Generated deadline
is requested real target minus actual FX half-interval; missing/late/content-stale
generation is withheld without postponing the real target.

Required invariants: one unassigned acquisition with real priority after return;
independent R/G copy completion/leases; reserve the existing pair owner before
copy; publish once on R completion; final2/3mask and Gclosure before native calls;
no duplicate publication or late upgrade; current Surface/context/visibility
boundaries; monotonic content from retained-color source_frame, not UI serial.
An intervening already-issued real invalidates the older generated midpoint.
Two immutable slots/three drawables and existing main-only unlocked issuance stay.
No new test host or standalone scanout workaround. Optional FX remains inside
the producer/canonical queue: this repair cannot promise Off throughput.

Root integrates/builds/records evidence. Exclusive helper worktrees own policy,
native Surface/deferred lifecycle and Bridge/UI metadata wiring. Build and scoped
CPU/API/GPU regressions follow combined source review; owner login/camera/On
remains owner-controlled after a source-pinned candidate is ready.


Selected-stage integration safeguards: a deferred pair whose generated copy is
withheld must publish a frozen expected-output mask2, not leave Bridge waiting
for both callbacks. Track terminal callback observations separately from positive
display timestamps. An optional generated callback reporting no presentation is
counted/recorded without restarting successful real history; required-real/GPU
failures and proven reversed positive presentation order keep hard recovery.
This prevents a false500ms timeout after successful real-only selection.

Record independent real/generated copy commands and completed reads. Aggregate
copy samples now describe per-half commands rather than old combined-pair
commands; do not compare their means as unchanged populations. Unassigned
acquisition is attributed to the output actually served after native return.

Source review found two further real-first lifecycle requirements before the
combined build. A successful required-real callback must retire its display
admission credit and disarm the required-real watchdog even if its optional
generated callback is absent. Keep optional observation bounded and separate;
its expiry is not a GPU failure or reason to restart successful history. Arm
required-real timeout against the actual issued real deadline plus its grace,
and preserve independent older missing-real observations. Production real-only
paths also need the same required-real/GPU failure channel without counting a
real callback twice. Synthetic paired observers alone do not prove that wiring.

The two existing immutable deferred slots still retain all submitted GPU reads
until actual completion. Releasing required display admission does not retire
those reads. Captured but uncommitted producer abandonment must return its slot;
committed work still awaits completion. Advance native ordering only adjacent to
an irreversible native request, never merely when preparing a pair, so an aborted
ready item cannot leave a phantom future deadline. Keep the existing native tail
through hard invalidation. No new standalone host/scanout rounds are authorized.

Compatible display denial must also omit optional Temporal/Aurora FX before
encoding. If B displays without FX, C must reseed from actual C metadata rather
than invent A-to-C motion. This generation-only reseed preserves compatible real
work; camera/context/GPU failures retain hard cancellation. Spatial's existing
typed admission semantics remain. These changes remain local and unaccepted.

First combined source2995194537 builds as70070 (244 steps,225.69s). All six
focused policy/history/interpolator/handoff/deferred/UI CTests pass under Metal
API+GPU validation. The separate observer/history component reports2926/2930
assertions: its20 new observer scenarios pass, but all four existing history
boundary variants fail their unchanged observer-marker retirement assertions.
The new combined Ticket retains mPresentation after submitted(), even though
the captured slot/native handoff already owns that reservation. This delays
retirement until the caller destroys its ticket. Release that redundant owner
on successful producer acknowledgement; preserve unsubmitted abandonment and
all actual GPU-read leases. No owner launch or new pacing claim. Failed output
is retained privately; do not weaken the existing retirement assertions.


## Real-first candidate 70071 — local qualification, owner run next

Executable source `acb8e421010aecb33e1c3c9c4ca434e3dcea3444` fixes the
acknowledged Ticket's redundant presentation-owner retention. The unchanged
history retirement assertions now pass. Canonical configuration/build passed
(28 steps, 56.42 seconds). One earlier retry started before the test executable
finished linking and is excluded from new-source evidence; the qualified retry
ran after build exit. All failure output is retained, including 70070's four
retirement failures. The tests' original positive and lifetime oracles remain.

| Executed boundary | Actual result |
| --- | --- |
| Six focused CTests: interpolator, history, deadline policy, handoff, deferred copies, UI transaction | 6/6; 60 cases, 298472 assertions; Metal API and GPU validation enabled |
| Existing history boundaries plus 20 observer scenarios | 2 cases, 2945 assertions passed; API/GPU validation enabled |
| Existing native deferred Surface fixture | Failed: 285/286 assertions; paired round 1 did not receive its expected callback population. Real-only variant completes but reports zero positive timestamps. No native G scanout certificate. |
| Harness / strict owned-source audit | Passed at parent 2995194537; 51 required files, zero blocking owned graphics findings. Later production change is only shared-owner release in the Ticket header. |
| Main shader/Aurora/settings/menu and original standalone/history test prefix | Byte-identical to retained references at source audit; later change touches none of these |
| App identity / ARM64 / deep strict ad-hoc signature | 70071, embedded acb8e42101; 346 ARM64 files, all four static command results zero |
| Decoder provenance | Selected OpenHTJ2K 0.27.0 marker, pinned 72ea0450 source, ARM64 archive receipt/hash and packaged license verified. Runtime identity still requires actual viewer startup log. |

Executable SHA256 `7d25a7ddf68b06b91a37d27d68001053e44b09c3cb0257afea1014c348c79f1a`;
builtin metallib `0f5bc2baaa0acff13009ba1ad895489402143d109ad0d55acac056e4691dbde2`.
The private directory remains issue-67-presentation-lock-20261215. The native
Surface failure is retained, not waived or reported as a pass. No further
standalone pressure/host rounds or reference-oracle changes were made.

Material limits: the actual private Surface owner's missing-G credit/optional
watch behavior has source review but no injectable native-owner test. R-only On
packets add a small shared Observation allocation; no allocation gate is claimed.
Optional FX remains inside the producer/canonical queue. The fixed 50ms requested
real target is an experimental latency allowance, not a proven throughput cure.
Callback counts do not certify unique visible cadence. Broad mode/scanout,
performance, allocation and owner acceptance remain open. No interpolation push,
main merge or publication is authorized.

Next is one owner-assisted Home full-screen Spatial75%/EDR review, initially Off.
The owner controls login, camera and environment. Verify actual startup source,
OpenHT identity and continuous log coverage before On. Use the new independent
R/G copy counters, frozen mask and requested/actual deadline telemetry to learn
whether generation is admitted and whether real pacing improves. Do not retry a
private test-host loop to substitute for that owner run. Three temporary helper
worktrees were removed cleanly after integration; commits and checkpoint24a81ad4a6
remain local. Main936b9a7715 and published Alpha18 are unchanged.


Candidate70071 is now running as PID72144, with interpolation temporarily Off
and the normal AlchemyNext profile. Owner login/camera/environment controls were
not operated. Actual writer FD3 points to the unique private session log; the
continuous watcher began at startup and raw prefix matches were verified through
96635 bytes at22:04:52UTC. Runtime startup identifies both J2C engine and pixel
decoder as OpenHTJ2K0.27.0. Four startup warnings are reviewed against callers:
new unique logfile lacks a previous duration stat, optional per-user crash
settings are absent, and the custom Review channel explicitly falls back to
Test maturity twice. Async pipeline warming and configured/default worker counts
are informational caller states. No fatal/crash or new native renderer failure
was observed in this startup coverage. Watcher72145 remains running; owner Home
readiness was requested asynchronously. This startup does not establish world,
EDR, generation activation or pacing. Current live receipt: owner-session.json
and owner-run-20261215T220249Z/startup-review.json, retained privately.


## Owner rejects 70071 — generated output never reaches copy admission

Owner prepared Home full-screen Spatial75%/EDR with interpolation Off. Actual
PID72144, executable/source/decoder and writer FD match the qualified receipt;
the continuous raw watcher matches the log prefix. Off baseline22:23:17–22:24:11
has six logged rolling FPS observations25.9–26.2, median26.05. These are not raw
frame percentiles. Actual On telemetry spans22:24:34–22:25:45 (71 seconds, not the
requested approximate30); the Off request occurred after capture, and the owner
confirms Off restored responsiveness. Owner describes On as jerky/stalled with
heavy camera turning and movement. Later Off camera movement is not a matched
restored performance window.

Last On cumulative values:603 FX generations encoded;632 required-real copies
submitted/completed; zero generated copies and zero positive generated callbacks;
631 positive real callbacks,602 generated opportunities closed,943 early display
skips. No dropped/cancelled/old callbacks. The observed R callback rate is about
8.89/s; unique visible cadence is not certified. Six later On logged FPS samples
have median22.3 versus the earlier stationary Off26.05. Neither main-loop FPS
nor callback counts excuse the owner's visible failure.

Per-phase distinct means: producer wall88.131ms / GPU envelope23.993ms; required
R acquisition0.024ms (maximum0.077ms); copy wall84.292ms / GPU envelope9.254ms;
slot residence172.582ms. They are nested/different populations, not additive
isolated GPU costs. Last actual scheduled R lateness149.191ms beyond its fixed
50ms target. This identifies late delivery and an unusable G admission window;
it does not partition CPU callback delay, queue wait and active GPU work.

Source confirms a remaining ordering problem: capture appends the immutable R
snapshot after optional FX in the producer, waits for that entire producer's GPU
completion, then creates/commits a second R-copy command to the same canonical
queue. A future world committed while A is unfinished therefore precedes A's
late R copy. Exact live commit attribution needs a joined trace; source proves
that the route permits it. G eligibility is checked only after FX. Any actual
FX interval >98ms already leaves no positive1ms G scheduling lead within the
selected50ms target, even with zero-cost FX/copy. Do not repair this by silently
extending latency or fabricating delta/history.

Next selected investigation: reserve bounded worker-prefetched drawables before
optional generation, encode required R copy in its original producer order, and
admit G only when its drawable/content/time contract is viable before FX. Never
reserve an uncommitted canonical-queue placeholder ahead of a potentially
blocking drawable acquisition: it could block GPU/main presentation progress.
Keep2 credits/3 native drawables, actual previous-encoded-color/motion semantics,
hard context cancellation and all read retirement. Two independent source reviews
are refining this contract; no new code or further owner On test yet. Viewer
stays Off and usable; no running app bundle replacement/build while it is in use.

Independent full-log review through22:28:44 (private diagnostic-family-review):
138 warnings/23 callers, no ERROR/FATAL or logged GPU/device failure. All56 HTTP
Easy_28 POST timeouts match event-poll starts and the source's no-events long-poll
handling; the earlier broad asset-timeout description was too loose. Four real
texture403/missing chains and six exhausted material retries began before On.
Native mirror warm-up has same-second successful radiance publication. No asset
or personal worker settings were changed. Evidence lives in the same private
owner-run folder, including real-first-70071-owner-rejected.json. Interpolation
remains failed/unaccepted, defaultOff and local; main/release are unchanged.


### Selected producer-order repair contract (before code)

Continue locally/defaultOff as a correction to the same unaccepted experiment.
The existing worker may prefetch at most two unassigned native drawables within
CAMetalLayer's three-drawable limit. Reservation never waits: take R first and
only an already-ready spare for G. Encode R's drawable copy in the original UI
producer before optional FX and publish a GPU-event readiness proof. If G is
admitted, its copy and readiness signal follow FX in that same producer. Final
whole-producer success and all actual GPU read leases remain independently
tracked; an early R readiness event is not whole-command completion.

Do not close G immediately on early R signal, which would repeat G=0. A fixed
main-owner timer may wait for G only until H=D_G−1ms, within the unchanged
D_R=ready_CA+50ms. If G is ready/timely/content-valid before H, issue G then R;
otherwise issue R-only. Missing/late G never moves R's requested target. Once R
is irreversibly issued no older G may be inserted. Preserve the issued tail,
content ordering, true previous-encoded-color/motion intervals and hard context
cancellation. Early G rejection must be known before FX. Generation-only gaps
reseed from actual metadata and preserve compatible required-real work.

When no prefetched R exists, keep the current immutable R snapshot but wake its
worker at CPU-confirmed producer submission, not GPU completion. Same-queue order
protects the read; success/readiness proof still gates presentation. This is safe
progress without a strict same-producer latency guarantee, and must be counted
separately. Never enqueue a GPU queue placeholder while waiting for a drawable.
Off must stop/release unused prefetched drawables before ordinary reference
acquisition. Stop/resize remain nonjoining and retain all submitted readers.
No extra queue, unbounded acquisition, snapshot pool or native timing fallback.

Focused regression: gate producer A, commit future work B and prove R's repaired
GPU readiness precedes B, with exact pixels, cancellation and all read lifetimes.
Keep the original standalone/positive oracles; no private host pacing workaround.
Two independent edit worktrees will own native lifecycle/policy and Bridge/UI
respectively. The owner is using70071 Off; replacement build and GPU checks wait
until the running bundle is closed or a separately qualified build is selected.


GPU-event scope is explicit: [Apple's GPU/CPU event example](https://developer.apple.com/documentation/metal/synchronizing-events-between-a-gpu-and-the-cpu)
supports a CPU readiness notification between portions of one command buffer.
It does not prove that physical scanout bypasses later FX in that command.
[Current drawable timing](https://developer.apple.com/documentation/metal/mtldrawable/present(at:))
and [Apple's drawable guide](https://developer.apple.com/library/archive/documentation/3DDrawing/Conceptual/MTLBestPracticesGuide/Drawables.html)
retain outstanding-write/buffer-completion constraints. Claim only removal of the
second copy-submission bounce until actual display evidence establishes more.
A readiness event must not fabricate command completion or retire producer leases.
Late whole-producer error remains hard recovery, including after an early R issue.
Per-slot monotonic events and serial guards prevent another slot's higher event
value from falsely completing an older failed copy. Listener callbacks must not
run on the possibly blocked drawable-acquisition worker.

Warmup exception: strict displayed-pair predecessor eligibility cannot prevent
initial/reset FX seeding forever. Actual seed/history-ingestion calls require a
prepared prefetched R and valid real metadata, but make no G display claim and
need no G destination. Once output is potentially displayable, reserve the ready
G destination and validate content/delta/deadline before encoding. Denied frames
do not advance FX's encoded predecessor; subsequent mismatched motion reseeds
without cancelling compatible R. Seed progression follows actual committed FX
history, never an assumed fabricated predecessor or uncommitted call count.


## Paused after build 70080 — owner instruction

Owner explicitly directs: finish building, then stop until the owner is ready.
Producer-order source `6d7b52df7853532c2805c4de3d4493ea52d7d563` now builds
successfully as **Alchemy Interpolation Producer Test 26.4.0.70080**. Native
helper08680d5b9c integrates as6d7b52df78; Bridge7e9276d520 integrates as828960480a,
with root dimension/readiness telemetry5606bfed55/9307700796. Both temporary
helper worktrees are removed cleanly; their commits remain. Main936b9a7715,
Alpha18, original checkpoint24a81ad4a6 and rejected70071 checkpoint92cd517422
remain unchanged. Interpolation is still defaultOff/local/unaccepted.

Canonical commands: `tools/metal/doctor.sh`, then `tools/metal/build.sh configure`
and `tools/metal/build.sh build --target alchemy-bin almetal_tests llcommon_tests`,
using tests mode, Release, jobs6, existing issue67-spatial-pacing build tree,
shared pinned public dependencies and channel `Alchemy Interpolation Producer Test`.
Doctor/configure/build pass; build297 steps/303.86 seconds. Shader/settings/menu
and original standalone/history/20-observer test prefix preservation pass. Harness
51-file and strict owned-source audits pass. These are build/static results.

Static bundle verification passes: ARM64-only package, embedded full6d7b52 source,
deep strict ad-hoc signature, executable UUID783C748E-91A3-3F6F-80FA-AACCEDD31B33,
selected OpenHTJ2K0.27.0 marker, pinned72ea0450 ARM64 archive/receipt/hash and
packaged license. This is not Developer ID/notarization or runtime decoder proof.
Executable SHA256 `106a59a9f418b7a9725c6de1ecd3f68dc4cd15f5906358b9bc1c3ccadf5fb37a`;
builtin metallib `0f5bc2baaa0acff13009ba1ad895489402143d109ad0d55acac056e4691dbde2`.
The candidate app is in the existing build tree's `newview/Release` directory.

The new bundle has **not been launched**. Test executables compile, but no new
CPU/API/GPU test execution or owner On run was performed after this instruction.
Physical scanout timing, generation contribution, performance, allocation and
colour/mode qualification remain pending. The failed70071 evidence remains a
failure; its earlier passing2945 assertions/six CTests are not70080 evidence.
The GPU event's early CPU notification still does not establish early physical
scanout before later work in its command buffer.

The current user-owned70071/PID72144 was left Off. The separate named build has
no generated Ninja references to that old bundle; all8292 old bundle entries,
executable and metallib hashes are unchanged after building. Its watcher72145
continues. At23:12:37UTC,17,908,717 bytes of raw prefix match the actual log and
no fatal/crash indication is observed. Full model warning review pauses with
this handoff; automatic watcher evidence continues through user Quit. Owner
teleported after22:30, so later Off observations are not a matched Home result.
Private receipts are `producer-order-*.json/.log` and `continuity.json` in the
same retained issue67 directory. No source/artifact/evidence was pushed.

When the owner says ready: first reconcile the current process/log and this
exact app identity. Close/reconcile the owner-used old viewer before GPU checks
or another login. Run the focused existing policy/handoff/deferred/interpolator/
history/UI CTests and `[interpolation-history-recovery]` cases with Metal API/GPU
validation; new gated cases must prove original-producer R readiness before
future B, exact pixels and whole-producer lease/error retirement. Preserve failed
native Surface/standalone evidence and positive oracles; do not retry a private
host loop to coax timing. Fix actual regressions before launch. Then launch the
exact70080 candidate with normal profile/interpolation Off and continuous actual
log watch, verify runtime OpenHT identity, and let the owner prepare Home/camera/
full-screen Spatial75%/EDR. The next live decision uses producer R/G copy counts,
fallback counts, GPU-ready/whole-command flags, actual dimensions, deadlines and
positive callback populations. No performance/default/promotion claim follows
from this successful build.


## Resumed 70080 — required-real preparation fails before generation

Owner readiness ends the earlier pause. Old70071 closed normally at23:22:40;
its complete raw log is preserved. Six selected canonical CTests pass with
Metal API/GPU validation. The history suite first exposes obsolete copy-submission
and late-event fixture expectations; test-onlyb2ee7126bf corrects those while
retaining positive-presentation oracles. Its rerun is unqualified:338pre-visibility
assertions pass, but all cases skip because the contained Surface is not actually
visible (exit125). No further private window rounds are attempted.

The original70080 bundle is renamed with a70080 suffix to protect it during the
test-only relink. Exact executable106a59a9f418b7a9725c6de1ecd3f68dc4cd15f5906358b9bc1c3ccadf5fb37a
and builtin metallib0f5bc2baaa0acff13009ba1ad895489402143d109ad0d55acac056e4691dbde2
remain unchanged. Exact normal-profile launchPID35858 at23:33:58 has continuous
byte-zero log coverage and actual OpenHTJ2K0.27.0 pixel-decoder proof. Owner
confirms Home/fullscreen/Spatial75/EDR. The four complete OFF samples after ready
are24.7,24.7,24.6,25.8FPS (median24.7); later rendered-loop FPS is not ON evidence.
Actual scaling2592x1626 to3456x2168 and RGBA16Float/EDR are logged.

On at23:38:42 queues one initial fallbackR. Required-real preparation then fails:
`GPU readiness signal requires this device's uncommitted command and shared event`.
The error repeats through occurrence1400 at23:40:31. No generated output was
encoded. Preparation short-circuits Bridge.encode; failed renderer destruction
creates a fresh Bridge with untouched default state Off each frame. Therefore
Off text does not prove setting disablement or recovered presentation. Owner
reports frozen UI and cannot turn the option off. Source explicitly retains the
previous drawable when the ordered UI transaction fails closed, explaining a
frozen displayed image while CPU scene work can continue.

The command helper incorrectly comparesMTLSharedEvent.device with the command's
device. The SDK states this property is nil for device-independent shared events.
A same-binary plain-Metal control (allMTL overrides removed) fails the existing
producer-order first/third cases at prefetchedR preparation, while the missing-
prefetch fallback case passes:2failed/1passed,53assertions,0.16s,exit42. Earlier
validation-wrapped success concealed this production-path difference. The exact
native property value was not logged in the viewer; the source contract defect
and matching plain-Metal rejection are independently established. PPD849 records
this failure before repair. No stale-test-bundle or GPU-deadline explanation is
needed.

A three-second requested sample produces only two main-thread observations and
does not establish a deadlock. After that file is saved, identity-checkedSIGKILL
ends35858 at23:40:38. All5917lines/2000975bytes match the raw watcher mirror;
no normal-Quit claim. Actual asset403/material failures remain separate, not
excused as expected warnings. Private owner-run-20261215T233358Z receipts retain
all source/log/force-stop and independent reviews.

The owner asks to rethink after a day without a usable result. Stop deadline
tweaks. First correct the device-independent event API contract, preserve native
protocol/uncommitted/nonzero/closed-pass checks and whole-command lifetime, then
run the same synchronization tests with validation OFF and ON. Reliable real-
frame takeover and release are the next boundary before any new generated-frame
cadence claim. No new framework, default flip, push, merge or release is authorized.


## Shared-event correction 70083 — local build, pause before live review

Source `e2b2de3e2d3464ae869df76ca9f3dfd6152bea8f` removes the invalid event-device
comparison, adds a MTLSharedEvent protocol check and retains uncommitted/native
status/nonzero/closed-resource-pass checks. This changes neither queue/deadline
policy nor whole-command lease retirement. Apple's cross-device event example
also explicitly signals the same shared event from different devices:
https://developer.apple.com/documentation/metal/synchronizing-events-across-multiple-devices-or-processes
The local SDK MTLEvent.h documents nil device for shared events.

The exact old test binary4315fc053ad587c87963bbe6e05b1d150d77f76275a978bc9ee649e4ab292a35
passes producer-order3/3 with API/GPU validation (161assertions), and fails2/3 in
plain Metal. The corrected direct signal case proves actual event.device is nil
plain and nonnil wrapped, signals GPUvalue1, rejects null/zero/active-pass and
post-commit calls, and leaves the resource graph nonopaque.15assertions pass
in each environment. This explains why validation-only checks missed the defect.

Canonical `tools/metal/doctor.sh`, `tools/metal/build.sh configure` and
`tools/metal/build.sh build --target alchemy-bin almetal_tests llcommon_tests`
pass using the same issue67tree/Release/testsmode/jobs6. Build295steps/227.84s.
The selected canonical test regex is
`almetal_tests/almetal_(frame_interpolator|temporal_history|paired_presentation_policy|surface_handoff|deferred_presenter|ui_submission_transaction|command_timing)_test$`.
All7suites/66cases/298887assertions pass with allMTL overrides removed, then with
MTL_DEBUG_LAYER=1 andMTL_SHADER_VALIDATION=1 on the same rebuilt executable.
Direct `[shared-readiness] --success` records both actual property values.
No scanout/native-window/history-visibility qualification is inferred.

Static `tools/metal/verify_app.sh`, deep strict ad-hoc signature, embedded source,
sole OpenHTJ2K marker/pinned archive+receipt+license and strict owned-source audit
pass. Harness51 and diff check pass. Source review independently approves the
bounded API correction. The actual candidate is Alchemy Interpolation Producer
Test26.4.0.70083, UUIDBEE242A5-41BE-39DF-A208-90F9257A74CA, executableSHA256
e311250acdce8b45e720fd585a95a059cf3801c487855ac2b0c088ba7ff4357d.
Builtin metallib remains0f5bc2baaa0acff13009ba1ad895489402143d109ad0d55acac056e4691dbde2.
Test executableSHA256024943e7f54164d0f8c1508ccf9c5fc7058b7687af6851e0d979843f0b6bce0b.
Private shared-event-* receipts retain exact commands/environments/results.

No viewer runs;70083 has not been launched. Stop here before another live test.
On owner readiness use private launch_shared_event_off.py (not the older70080
launcher), verify this exact source/executable/log/runtime decoder, and leave the
owner in control of login/Home/fullscreen/Spatial75/EDR. The first decision is
actual required-real copy/presentation progress and Off recovery, followed by G
encoding/copy/positive-presentation and visible pacing. Abort immediately on a new
ordered native UI transaction failure even if logged INFO or status says Off.
The original failed native/standalone scanout and visibility-gated history suites
remain unqualified. No live freeze resolution, speedup, default or publication
acceptance is claimed. Original70080 and all local checkpoints remain retained.


## 70083 live result and selected late-copy ordering repair — 2026-12-16

Exact sourcee2b2de3e2d/70083 launched as63061 with watcher63062 and actual
OpenHTJ2K0.27.0 proof. Owner Home/fullscreen/Spatial75/EDR readiness23:58:58.
Six OFFperiods23:59:04..54 have median26.45FPS. Bounded30s requested window
00:00:27..57 hasRcopies422submitted/421completed and410positiveRcallbacks;
Gencoding, copies andpositives all0. Owner remainsON untilabout00:01:51;
lastrequested counters1129positiveR/G0,1141/1140Rcopies,1140producerR+1fallback,
577earlydisplayskips. Two bootstrapdrops/9cancellations/10oldcallbacks stop growing
by00:00:28. No PPD849 signal failure occurs. Owner says ONstayed smooth and
disables it. This accepts the narrow failed-real submission fix, not interpolation.

Mean logged ONloopFPS20.7 is not generated displayFPS. Last producer wall mean
89.396ms/GPUenvelope17.077 (N1140) does not isolate GPUqueue delay; unassigned
prefetch acquiremean72.855ms (N1140) is another nested/population interval.
Rcopies progress but earlyevent notification normally loses to whole-command
notification. Mainreal/Gcopies consume a three-drawable pool; G requires a second
already-prefetched spare after R consumes the first. Continuous R can starveG.
Existing generic denial cannot separate all content/tail/clock/capacity causes.

OFFreference publication resumes00:01:54 after bounded stopped-prefetch handoff
failures at01:51/52. OFF22.489FPS initially, later24.2. No continuing interpolation
request or Spatial-motion execution witness afterOff. Main lights differ11/19
points/projectors baseline versus11/20later; main/probe shadow draws and texture
memory also grow. Owner predicts an environment roundtrip will recover FPS.
With interpolationOff and camera unchanged, owner performs Middayabout5s then
Shared. FPSbriefly27.5–30.2; mainpackprobe count51before→18after→52rebuilt, then
FPSreturns23–24. Native default-probe resets retain the completed default while
nondefault rows repopulate. Light counts stay11/20across that reset. This supports
a transient probe-population confounder; no complete readiness census or isolated
causal GPUtime is available. Later UI/content activity and EDRpause14:34–16:33
are explicit unmatched boundaries, not comparison evidence. PID63061 remains
owner-usedOff with continuous watch; do not quit or replace its bundle silently.

Selected repair changes the handoff contract, not shader math or a deadline
constant. Keep two existing immutable offscreen R/G slots and one canonical GPU
queue; remove upfront drawable dependency. Actual UIproducer CPUcommit installs
an existing-Surface/slot-serial copy-commit obligation synchronously. The worker
acquires and CPUcommits requiredR first, never waiting for G before Rcommit.
OptionalGcopy commits or closes irrevocably; closure cannot release admission
while an oldG encoder can still commit behind laterworlds. Stop/hardcancel clears
admission obligations without retiring live GPUreads. No GPUqueue placeholder,
mainwait, workerjoin, extraqueue or unbounded event list.

At the outer viewer display boundary, pump native Surface ready/timer handoffs
before testing the obligation. While pending, coalesce new main/hero/shadow/
ordinary-probe/snapshot graphics, keep idle/input/network/media/quit progressing,
and advance no realworld pose/motion/history. Local beginMainFrameBatch failure
is not a coalescing gate because existing callers submit independent fallbacks.
After RcopyCPUcommit and Gcommit-or-closure, later graphics may enqueue; they
cannot bury the presentation copies. Add bounded stage pumps if a long main
encode would otherwise starve ready presentation service. Count coalesced ticks
separately; a faster idle loop is not a displayed frame gain.

Optional presentation opportunity starts from actual successful Rcopy readiness,
with an explicit50ms maximum added ownerhold (still not source-to-display latency).
Use true source halfinterval and issued-content/native-tail guards. Gmust already
be copied/timely before its cutoff; otherwise close it and issueR. No RthenoldG.
GPUready-to-main service delay remains measured separately; no timestamp may be
fabricated to claim the hold bound. A bounded ordering test must block an actual
Racquisition with producerA queued, prove futureworldB is not admitted, then
prove actualRcopyCPUcommit precedes B; Gblocked/closed, cancellation and all
resource retirement paths retain truthful lifetimes. Run plain and API/GPU.
Original standalone/native-positive/visibility limits stay unqualified; no retry
of private physical-window loops.

Root owns app/display/LLRender/UI/Bridge integration and ledgers. A single isolated
helper owns deferred presenter/Surface/policy plus focused native tests; no helper
canonical build or unrelated edits. Main936b9a7715/Alpha18 and exact70083 bundle
remain intact. This is local/defaultOff/unaccepted and supplies no publication
or release authority. Net output gain and live latency remain unknown.


## Late-copy 70088 — built and locally checked, awaiting owner

Native helpereac7200c6f integrates as900543ef8e; root integration/source
`72b73da9abfa314014bb67dea62074312d1a4da6` builds Alchemy Interpolation Late
Copy Test26.4.0.70088. The single helper worktree was removed cleanly after
integration; its local branch/commit remain. No helper canonical build or native
window run occurred. No shader/settings/menu/default changes were made.

The native worker now always snapshots R offscreen, acquires one R drawable and
commits its copy first, then handles optionalG. Fixed slot encoding claims keep
the CPU admission obligation closed until actual commit/failure, including a G
closure or current-selected epoch invalidation racing the last precommit check.
A prepared but unfinalized producer also releases its reservation correctly.
The successful Rcopy completion observation anchors optional opportunity; timely
Gissuesnow thenRone truehalfinterval later within the50ms maximum ownerhold.
Missing/lateGcloses without delaying R beyond that bounded opportunity. The cap
is not an end-to-end latency guarantee; irreversible prior native tails and
GPU-to-main service delay are separately observable.

Root outer admission is before new main/hero/shadow work; ordinary probes and
snapshots get an explicit deferred turn at the next open boundary, before a new
UIproducer can close their gate again. Coalesced ticks keep idle/input/network
and native presentation pumping; they do not call display/endFrame or advance
rendered-world history. A4msminimum foreground yield prevents busy retries.
No MainScope is constructed for idle-only retries, so graphics credits and the
last required-work estimate are not refilled/replaced. The next admitted scope
uses actual elapsed admission spacing rather than the4ms retry interval; motion
still uses its own true timestamp. Off/teleport/Quit cancel before pumping; direct
independent captures cancel a pending old copy obligation before bypassing it.
Off releases the optional Bridge/cache owner, while native submitted consumers
retain all GPUreads. On-only pumps at heavy existing stages service ready pairs
without waiting. New admission logs explicitly distinguish CPUticks from display.

Source review caught and corrected snapshot starvation, unpaced retry, mismatched
budget-interval operands, cancellation-before-pump and claimed-Gcommit races.
The original1065line prefix of the history/20-observer fixture remains identical;
the new producer-prefetch-only case was replaced by actual late-snapshot/history/
lease assertions. Surface fixture changes remove only obsolete upfront-prefetch
calls; its native positive/timestamp/expected-mask oracles are untouched. Those
visible-Surface/standalone/history suites remain unqualified and were not retried.
No new private native-window test host was run.

Canonical commands `tools/metal/doctor.sh`, `tools/metal/build.sh configure` and
`tools/metal/build.sh build --target alchemy-bin almetal_tests llcommon_tests`
pass (tests mode,Release,jobs6,existingissue67tree,sharedpinned public dependencies,
channelAlchemy Interpolation Late Copy Test). Build1107steps/887.80s; source clean.
The selected test regex remains
`almetal_tests/almetal_(frame_interpolator|temporal_history|paired_presentation_policy|surface_handoff|deferred_presenter|ui_submission_transaction|command_timing)_test$`.
All7suites/68cases/298934assertions pass with allMTL variables removed, then with
MTL_DEBUG_LAYER=1 andMTL_SHADER_VALIDATION=1 on the same rebuilt executable.
Actual queue tests gate a submitted producer/Racquisition, keep later-world
admission closed, then commit the Rcopy before an actual future GPUwriter and
verify the final pixel order. Blocked optionalGclosure, epoch/encoding claims,
abandonment, exactSDR/HDRcopies and read leases are covered. This is GPU/order
correctness, not actual Surface scanout or measured output gain.

Strict source audit0blocking/0scan errors and harness51 pass. Static verify_app,
ARM64-only package, embedded fullsource, deep strict ad-hoc signature and pinned
OpenHTJ2K archive/receipt/license/decoder marker checks pass. Runtime decoder proof
still belongs to the next actual launch. ExecutableSHA256
5248d0cd89f9f2bf6f6f72b53abbec8a1aadd26c79eb31b6b141f5f74ccd0804;
builtinmetallib0f5bc2baaa0acff13009ba1ad895489402143d109ad0d55acac056e4691dbde2;
testexecutablee94188274cc78826a747ddb4941e7a97e697c0b4aee19cc62e826e473fc94525.
All7858entries of the old70083bundle match its prebuild manifest; no generated
Ninja reference targets that old app. Evidence is private under late-copy-*.

Remaining bounded caveat: CPUcopy commitment does not imply free native pair
capacity. A delayedRcallback can leave two Surface credits occupied, producing
an occasional later UIadmission skip even after the copy gate opens. This is
unproved cost, not a resource/history failure. Do not add the raw capacity hint
to the outer gate: stopped/mismatched owners report false, while the suppressed
preparation path is what rebuilds them, creating a permanent stall. Any later
capacity policy needs a typed saturated-live-owner state and actual evidence.
The added nativecopy commands/FXoverlap need whole-owner cost/allocation/latency
qualification; no allocation/performance/mode-matrix certificate is claimed.

70083 owner session ends normally at00:39:11 after ownerQuit00:39:08. Complete
32294lines/13778328bytes match its single raw segment; SHA256
e30c5b7aa4ac18f1c758dce73066533d1267109ddeec4aa7bac1d974e393aa18.
Later mode/output/UI/probe/retention changes remain separate from the controlled
ONwindow. No viewer or GPU test process is running.70088 has not been launched.
Stop here with local/defaultOff candidate; use launch_late_copy_off.py only when
the owner is ready. First next run must prove actualGencoding/copy/positive native
presentation plus owner motion/Off recovery, not infer benefit from loopFPS.
No push/merge/release or whole-interpolation acceptance is granted.


## Owner run 70088 — generated presentation and smoother motion

At the owner's request, the guarded launcher opens source
`72b73da9abfa314014bb67dea62074312d1a4da6`, version 26.4.0.70088, at
2026-12-16 01:05:00 UTC. PID 2655 owns the verified executable hash recorded
above; writer FD 3 and byte-zero watcher PID 2656 bind the private session log.
The actual decoder is OpenHTJ2K 0.27.0. The owner logs in and confirms readiness
at Home; the displayed pool view and runtime 2592×1626 → 3456×2168, EDR
RGBA16Float/headroom 16 path are verified. No camera, avatar, environment or
quality settings are changed by the agent. Interpolation is initially OFF via
only the temporary launch override.

Six pre-ON logged real-loop FPS periods have median 25.35, range 25.2–25.7.
The owner enables interpolation; actual requested status starts 01:09:22 UTC.
The bounded capture ends 01:09:52 after 30.25 seconds, with last status at
01:09:51: real/generated positive presentation callbacks 455/441, G encoded 452,
R copies submitted/completed 456/455, G copies 451/450. Dropped, cancelled,
old-callback and stale-copy counters remain zero. The latest actual pair interval
is 20.83 ms; observed positive within-pair intervals span 16.67–37.50 ms in the
sampled status rows. Status holds only the latest completed pair, while printed
deadlines concern the latest requested pair; those columns must not be joined
as if they described one pair. Intended source scheduling and positive G→R
native timestamps establish functional generated output, not uninterrupted
inter-pair cadence, unique scanout count or an FPS gain. The ordinary FPS widget
counts real viewer frames and remains insufficient for generated display rate.

The owner reports “OFF — ON felt smoother”. The requested interval continues
until the actual OFF admission transition at 01:10:30 UTC. A single G closure
and intermittent capacity skips appear after the bounded 30-second window;
there is no freeze or repeated transaction failure. Five later OFF FPS periods
have median 24.2, range 23.6–24.3, after excluding the first mixed transition
period. This is below the pre-ON median; do not claim exact throughput recovery
or assign the residual difference to retained interpolation work. No requested
interpolation status or failed-closed renderer transaction appears after OFF
through 01:11:33. No environment reset was performed.

Independent review confirms startup continuity and source/runtime identity.
A single EventPoll HTTP-200 response missing events/id is caller-proven to
continue polling and has no recurring failure/disconnect in this window.
Existing material/HTTP retry warning families remain separately recorded;
no blanket warning exemption or whole-session clean claim follows. Private
receipts retain the exact baseline, bounded ON telemetry, owner answer and OFF
recovery. The viewer stays open, interpolation OFF, with continuous log coverage
required through eventual Quit. No raw private evidence is published.

This owner result is a qualitative improvement in the tested Spatial 75% / EDR
view. Sustained cadence, latency, per-frame allocation, GPU-validation live mode
coverage, UI/artifact quality across motion and other modes remain unqualified.
Earlier failed controls and unchanged native visibility oracles remain retained.
No code changes, new private host tests, default flip, push, merge or release
are part of this run. Main and the published release remain unchanged.


## Counter correction and benefit verification — owner request, 16 December

Register PPD-850 before repair. Root integrates LLRender, production diagnostics,
build and task ledgers. A separate counter helper owns viewer statistics/UI and
its regression tests; a native helper owns Surface presentation observations and
fixed-storage metrics. Both start from local 22a080c043, preserving 70088 and
accepted main lineage. Independent helpers do not build or control the viewer.
The current 70088 app remains intact with its continuous log watcher; the owner
re-enabled it at 01:16:15. No scene changes are authorized for the agents.

Correctness acceptance: service-only ticks add no rendered-frame FPS/time sample;
real rendered work retains ordinary elapsed intervals; actual positive native
real/generated presentations have separate rates and do not manufacture world
history. Metrics include ordinary OFF output, retain timestamp/order/generation
and capture overflow coverage, and use bounded storage without callback I/O or
new per-frame allocations. Preserve cancellation and GPU lease contracts.

Prepare one separately named canonical review app, focused CPU/native tests with
plain and API/GPU validation, then matched owner-assisted Home/full-screen
Spatial 75% EDR OFF/ON/OFF recordings with complete presentation intervals and
source-to-presentation age where actual source timestamps permit it. Record
camera-pan/stop quality and responsiveness separately. Use bounded live timeline
only to resolve measured cost/pacing questions. Display callback timestamps do
not establish physical input-to-photon latency; disclose that limit. No repeated
private native-window qualification rounds, settings/camera changes, publication
or promotion are authorized by this request.


## Counter and timestamp candidate 70099 — ready for the live comparison

Local source `c3d656e206cceb97db971facdd3730d76e9bb5f5` implements PPD-850.
Rendered FPS and render intervals now count actual display-frame advancement,
retain elapsed time across input-only ticks, and use total count / total elapsed
rather than an unweighted mean of period rates. Input/network/simulation timing
and world-history ownership remain unchanged. The top bar reports rendered FPS;
Statistics adds real presented, generated presented and total presented FPS from
one Surface-owned rolling two-second native positive timestamp population.
Rates refresh before UI callbacks even after disconnection. Startup/warming or
saturated windows remain explicit in the statistics contract/tooltips.

The Surface collector covers ordinary OFF output and paired R/G output without
changing queues, scheduling policy, shaders or lease retirement. Fixed arrays
bound rolling samples, request deduplication and optional private records; native
callbacks perform no file I/O or new per-frame C++ container allocation. Native
callback registration cost and internal framework allocation are not certified
zero. Records retain native generation, request/source/pair identity, validity,
actual/requested time and required-R-copy readiness. Matched real source IDs may
carry a render-admission timestamp; this measures admission age, not physical
input-to-photon latency. Generated source age remains unknown unless supplied.

An opt-in presentation-only filter uses the existing bounded asynchronous sink
and retains its source/hash/clock/loss contract. A new offline reducer includes
all adjacent callback intervals, coincident timestamps, distinct native timestamp
rates, source repeats, bracketing edge gaps/censored silence and known/unknown age
coverage. It requires OFF/ON/OFF phase manifests and checks actual mode/extents.
The authored input-dimension row is explicitly unscoped; it is accepted only with
one active Surface and matching output dimensions, without inventing a Surface
join. Camera/environment matching remains an owner declaration. Synthetic tests
retain a burst followed by a seven-second freeze as adverse, rather than calling
its short interior gaps a pacing improvement.

Canonical doctor/configure pass. Initial clean e38673908a compilation stops at
955/1117 steps after 685.3 seconds on a tooltip's required string wrapper. The
resolved clean c3d656e206 configure/build completes 166 remaining/rebuilt steps in
158.7 seconds. This is the final 26.4.0.70099 app, channel Alchemy Interpolation
Metrics Test; the earlier failed build is not executable acceptance evidence.
The three counter CTest entries pass; all eight selected native suites pass both
plain Metal and with MTL_DEBUG_LAYER=1 / MTL_SHADER_VALIDATION=1 on one unchanged
test executable. New reducer tests pass 29/29; existing portable tools pass 289
(one skip). Harness validates 51 files. Strict audit at e38673908a has zero
blocking findings/scan errors; the reviewed final delta contains only counter/UI
refresh, tooltip wrapping and offline Python, with no added graphics API use.
ARM64/import/source/OpenHTJ2K receipt/license/strict ad-hoc signature checks pass.
Executable SHA256 `0441b2add45ffafd882c8d6fa130efc2d6f3374f4e055572f28b3d845f52b059`;
builtin metallib remains `0f5bc2baaa0acff13009ba1ad895489402143d109ad0d55acac056e4691dbde2`.
All 7858 prior 70088 app entries are unchanged. Three scoped helper worktrees are
removed cleanly after integration; their committed local branches are retained.

Owner-authorized launch begins 01:56:13 UTC, normal AlchemyNext profile, with only
interpolation OFF and private presentation-only diagnostics. PID/executable/hash
and writer FD 3 bind the byte-zero watcher. Actual OpenHTJ2K 0.27.0 decoder is
observed 01:56:14. No agent login, camera, environment or quality changes occur.
The exact login window is verified. One early nonpositive drawable timestamp is
retained with unknown cause, outside the pending owner measurement phases; no
ERROR/FATAL is seen in the initial scan. Continuous log review remains required
through Quit. Owner Home/full-screen Spatial 75% EDR preparation and the matched
live OFF/ON/OFF result remain pending. No performance, latency, UI acceptance,
physical scanout or whole-interpolation completion claim follows from these checks.


## Owner-selected70088 baseline and UI defects — 16 December

The completed70099 matched OFF/ON/OFF comparison records positive native callback
rates24.97/29.46/23.34 per second, with ON real15.26 and generated14.20.
ON real render-admission age median137.15ms versus85.88/121.31ms OFF;
p95 presentation intervals worsen50→58.33→50ms. These are native callbacks,
not physical scanout or input-to-photon measurements. The owner reports smoother
motion but heavier controls, then explicitly prefers70088 after a pan/stop test.
The original reduction failed on unrelated unscoped presentation_noise and missing
build metadata; the repaired offline reduction uses the same immutable capture,
retains strict native scope checks and passes30 tests. Preserve failed receipts.

The owner now requests the usual single FPS display and directs the next fixes to
start from preserved70088/source72b73da9ab, excluding all later counter/metrics
product changes. Preserve that later branch and raw evidence; do not erase or
interpret its tests as owner acceptance. Current historical app PID33134 launched
08:46:53UTC with sole OpenHTJ2K0.27.0 observed08:46:54 and byte-zero continuous
watch. Its app remains unchanged. No agent camera/environment/avatar movement.

PPD851 records owner transparent UI/HUD/menu/name flicker, including world bleed
through the top menu on turns. Actual failing-frame/working-control attachment
attribution is pending. Native generated output consumes a composited UI texture
and relies on MetalFX UI extraction; source alone does not establish this incident.
PPD852 independently records a timing bug: display-only toolbar animation consumes
the last per-idle shared damping delta despite coalesced service ticks. Fix its
local elapsed-time accounting without global simulation or counter changes.
Root owns ledgers/integration/capture; the toolbar helper owns only its scoped
implementation/test paths in an isolated worktree. No publication is approved.


### 70088 repair branch and capture readiness

Local `codex/issue-67-ui-interpolation` starts at exact72b73da9ab with retained
current histories copied forward; no70099 counter/native-metrics product code is
included. Candidate source88656d7e9e changes only toolbar timing, its focused CPU
regression and canonical test wiring. Each toolbar edge now consumes actual
elapsed time since its last update using the existing30ms half-life. Root reviewed
and integrated helper9f67c3fc, then removed its clean worktree and reattached root.
The local helper branch remains retained. Hover24px,175ms linger, forced visibility,
sizing and draw scheduling are unchanged. Name-offset damping is a related lead,
not the attributed source of alternating name-tag pixels; it remains unchanged.

Canonical doctor and configure pass; doctor reports existing SDK deprecations in
capability reporting. Canonical toolbar target builds and CTest passes32 checks.
Helper ASan/UBSan32-check pass is retained independently. The whole review build
has started but is explicitly paused for the owner-assisted GPU capture; it is
not a finished review executable or owner-verified animation repair.

The first current-process capture preflight fails: gpucapture reports no
capturable processes / invalidPID33134 because the original session lacked
MTL_CAPTURE_ENABLED at process launch. No guessed pixel repair follows. Owner
closes that session, normal Goodbye09:15:25; exact same70088 executable reopens
09:16:01 as PID68493, source/hash unchanged, with only Metal capture enabled and
interpolation OFF. OpenHTJ2K0.27.0 is observed09:16:02, continuous byte-zero watcher
68494 is bound, and gpucapture now exposes the viewer device, queue and overlay
layer. Agent does not log in, change camera/environment or enable interpolation.
Owner scene readiness is pending. Prepared bounded external captures will inspect
an OFF control and ON UI producer/MetalFX/real/generated outputs; an available
capture path alone does not establish artifact attribution or a repair.


##70098 UI repair and owner acceptance —16 December

Owner-selected product baseline is72b73da9ab/70088. Current source
7284e5b51750f89a28ccf270e304b5a94b1f964a builds26.4.0.70098, channel
Alchemy Interpolation UI Test. The later70099 counter/native-metrics changes are
excluded. Exact-generation UI/HUD leases are acquired only for selected main
interpolation capture. Three bounded journals retain ordered draws and localized
depth operations through the original producer completion. MetalFX generates
world-only color; the existing UI owner replays exact blend/scissor/matrix/depth
operations over G before its existing deferred copy. Private G depth starts from
immutable world depth. Real snapshot placement, queue/slot bounds, scheduling
and history settlement remain the70088 contract. Incomplete/raw-only/overflowed
journals, selection/readback and uncertified skinned-debug transactions withhold
G and preserve real features. No UI alpha approximation or second viewer callback.

Independent review found and fixed exception-state cleanup and retired-journal
lease retention on Off. The diagnostic sampler label is omitted from snapshots
to avoid string allocation; sampler render state is retained. CPU journal tests
pass9cases/4356assertions. New actual-GPU compositor cases compare against a
separate real renderer: RGBA8/FP16, forward/reverseZ, RGB-only translucent menu,
AA coverage/foreground opacity, destination-color blending, indexed HUD and
localized depth clear/restore. Every stored color byte/depth matches; incomplete
capture controls leave G untouched and real features intact. The9-case retained
background suite passes30934assertions both plain and with Metal API/GPU validation.
Ten selected existing presentation/UI/journal CTest suites also pass both ways.

Commands use canonical tools/metal/doctor.sh and tools/metal/build.sh configure,
build and focused test, Release/tests mode on the M1Max. First native build catches
a unique_ptr/shared_ptr assignment mismatch, corrected before native qualification.
The first all-target build stops1713/1826 on a pre-existing Darwin snapshot-fixture
boundary (PPD853); the correction tests actual cancellation order and explicitly
enables the Darwin branch. Final7284configure/build pass; its remaining build is
39.47seconds after the earlier1113.73-second failed compilation. Do not call that
39.47seconds a clean build. Toolbar32checks and snapshot12cases/72checks pass;
portable tools289tests pass(one skip). Strict audit has0blocking/0scan errors;
harness51files and diffcheck pass. ARM64/import/source/OpenHTJ2K receipt/license
and strict ad-hoc signature checks pass. An initial static verifier invocation
uses an invalid local-label shape and is preserved; the corrected nominal alpha
label is utility input only, with no Git tag/release created.

Executable SHA25635e1e913055e662aa181c148f7b677132eca5524839cc2821f8a46079b6da5c7;
builtin metallib remains0f5bc2baaa0acff13009ba1ad895489402143d109ad0d55acac056e4691dbde2.
All7858prior70088app entries remain unchanged. Two new helper worktrees are removed
cleanly after integration; their local commits/branches remain retained.

The review launch10:19:54UTC uses normal AlchemyNext, interpolationOFF override,
no capture/metrics/Metal-validation environment. PID58756/watch58757 and writerFD3
bind the byte-zero log; actual OpenHTJ2K0.27.0 is observed10:19:55. Agents do not
log in, move camera/avatar or change environment. Owner prepares Home/full-screen
Spatial75/EDR, then enables interpolation. Positive generated presentations are
observed from10:23:21; by10:24:43 counters are R1272/G1177, encoded1269/withheld0,
no dropped/cancelled/old/stale in that prefix, and actual2592x1626→3456x2168.
These counters establish active G, not scanout cadence or input latency.

Owner confirms stationary menu/HUD steady, then toolbar normal and menu/HUD/names
steady while turning. PPD851/852 are verified for this scoped view/behavior.
Standing authorization supplies scoped branch/PR publication; issue67 remains open,
default staysOFF, and merge/release require their separate authorization. Full
five-view/mode, sustained pacing/latency and allocation qualification are absent.
Lease acquisition does not copy resources, but later writes may rotate buffers or
clone leased textures; native pass/encoder overhead is also unmeasured. No zero
allocation, whole-product or performance-gain certificate is claimed. Continuous
review of the still-running owner session remains required through eventual Quit.


Review preparation retains the owner-requested70088 presentation lineage as the
baseline, including its supported experimental default-OFF interpolation and
meaningful native regression/known-failed manual fixtures. No private captures,
launcher/replay scripts, rejected70099 runtime metrics/UI rows, or new debug menu
settings are included. Full merge-range review is broader than today’s UI delta;
the draft PR must state that stacking explicitly and leave issue67 open. During
continued owner use, an occlusion/recovery boundary10:27:39 and a visible unknown
nonpositive timestamp10:27:46 occur outside the accepted initial UI check; fresh
positive G resumes. Preserve these as unresolved pacing evidence, not UI-fix or
whole-run clean-scanout claims. Current viewer stays owned by the user.


### Scoped publication —16 December

Owner-accepted repair branch codex/issue-67-ui-interpolation is pushed and
[Draft PR132](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/132) is open
against main936b9a7715. The PR explicitly includes the70088 presentation lineage
and keeps the separate70099 counter/metrics candidate excluded. Issue67 is updated
with the scoped acceptance, original roadmap/history retained, and stays open.
PPD851/852 publication follows the standing authorization; default-branch merge,
release and private-evidence upload are not performed. The running app remains
source7284e5b517; subsequent commits are documentation only. Later visible unknown
nonpositive callbacks10:28:16/10:29:13/10:29:56 and intervening occlusion/reseeding
are retained separately from the accepted UI check. Ongoing positive G resumes;
no general pacing or complete-run failure-free claim is made.

### Owner-requested hot-path audit —16 December

[Read-only audit](issue-67-hot-path-audit.md) compares main936b9a7715,70088,
70098/product7284 and the excluded70099 metrics attempt. Confirmed source
candidates include per-frame diagnostic string construction, periodic synchronous
normal-run logging, log-only completion polling, repeated full idle processing
during interpolation service retries, resource-use bookkeeping and early UI replay
capture. A retained ON window has154 admitted iterations and799 coalesced retries;
this count is not a CPU-duration or performance measurement. Required lifetime,
admission and retirement work is distinguished from optional diagnostics. No code,
settings or app changes; no new build/profile/test-host run. Recommended first
cleanup is optional normal-path diagnostic work, followed by matched CPU/allocation
observation of retry scheduling and resource registration.70099 remains excluded.
The audit documentation is local only; PR132/main/release state is unchanged.


### Diagnostic cleanup candidate —16 December

Owner selects the first cleanup from the audit, with UI replay/toolbar fixes and
usual FPS display preserved. PPD854 tracks normal-path optional diagnostic work.
The candidate samples informational status every5seconds, emits verbose timing
text only under existing diagnostic controls, gates bulk resource logs and log-only
completion polls, and gates observational shadow-source timing/censuses. Actual
presentation result flags, admission, idle scheduling, resource leases, UI replay,
FPS/statistics and shaders remain unchanged. Shadow diagnostics' existing overlap
policy retains its exact original environment-only predicate; broader telemetry
can collect counters without changing rendering policy. Independent review caught
and corrected that predicate coupling before compilation. Initial registry-order
and trailing-blank documentation check failures are retained; final checks rerun.
Canonical build/focused CPU/native checks, static identities and owner launch are
next. No measured performance result, owner acceptance or new push/merge/release.

First70103all-target build stops after375.84seconds on an ambiguous conditional
between LLTimer's seconds wrapper and a plain double in the new diagnostic timer
gate. The explicit value conversion corrects it; completed objects remain reusable.
Original build log/receipt are preserved. No prior executable is used as new-source
proof; final build/source and focused checks remain pending.

Corrected70104build stops after528.75seconds on -Werror dangling-else in a newly
gated observational counter. Explicit braces preserve the original membership
deferral/collection branches. This second failure is retained, and final qualified
identity must come from the subsequent rebuilt source, not70103/70104 artifacts.


### Built and launched70105 diagnostic cleanup —16 December

Product sourcebada2a22407b7a78113864b1c71d6d0cef1cbc31, channelAlchemy Diagnostic
Cleanup, retains accepted70098UI/toolbar behavior and the usual single FPS display.
All almetal sources/shaders, viewer statistics, status-bar and stats XUI are identical
to7284. Final canonical configure/build pass; final incremental build154.57seconds
follows retained375.84/528.75second failed compilations. Do not call154.57seconds
clean-build time. Doctor and final strict source audit pass. Ten selected CTest
entries each pass plain and with Metal API/GPU validation: interpolation, UI
submission/journal, exact retained UI color/depth, stage timing/frame profiling,
frame budget/completion census, toolbar clock and graphics preferences. An initial
eleventh generic quiet-controller selector fails because all its cases are hidden;
the explicit supported quiet-controller-off case passes14assertions in a fresh
process. That selector failure is retained, not counted as a pass. Independent log
review finds no unexpected native validation error/warning.

verify_app.sh, strict deep ad-hoc signature and verify_release.py source/import/
OpenHT receipt checks pass; the alpha tag argument is a local verifier label only,
with no tag/release created. Executable SHA256a3f53ae5bd9e2ff90fbdf28e75afcdaff6167c1bdfd067452a7db3ce3d476f89;
metallib0f5bc2baaa0acff13009ba1ad895489402143d109ad0d55acac056e4691dbde2 unchanged.
All7858original70088entries and70098executable/metallib remain unchanged.

Old70098quits normally10:59:04UTC with complete8980499-byte log preservation.
New70105launch11:20:27UTC uses the normalAlchemyNext profile, interpolationOFF
override, no capture/validation/private telemetry/warning diagnostic environment.
PID32413/watch32414 bind actual executable and byte-zero private log. Actual sole
OpenHTJ2K0.27.0 pixel decoder is observed11:20:28; owner logs in at Home11:20:52.
GUI title/world and the usual FPS panel are observed; no agent login, camera,
avatar, environment or graphics-setting action. Normal bulk resource/completion
and verbose timing rows are absent as intended, not proof of zero renderer failures.
Continuous log review remains active; no whole-session or performance pass claim.

PPD854 is ready_for_owner. Next: owner ON/OFF checks UI/toolbar, movement/controls
and ordinary use; preserve open broader pacing/FPS-math work. Code remains local;
PR132remote/main936/release unchanged. Later local documentation does not alter
product sourcebada2a2240. Private evidence is under the existing issue67 directory,
subdirectorydiagnostic-cleanup-20261216; raw logs/recordings are not published.


### Owner acceptance and main publication authority —16 December

Owner reviews70105/productbada2a2240 and reports “seems ok”. Record scoped
PPD854 acceptance with the retained70098UI/toolbar acceptance. The owner then
explicitly says “commit this to main” and “push to github”, and confirms that the
interpolation implementation belongs in this same main result. This authorizes
PR132's full70088presentation/UI lineage and the accepted diagnostic cleanup,
keeping interpolation defaultOFF, the usual FPS display and exclusion of70099
expanded metrics. Product code is exactly the running70105; later changes are docs.

Complete merge-range/file review retains supported/defaultOFF interpolation and
its meaningful native tests, with no private recordings, scratch hosts or later
counter implementation. Independent review clears the scoped source. Main936 is
an ancestor of the tested head, so the prospective merge adds no untested base
code. Re-run harness/diff checks for the acceptance docs, verify exact remote PR
head and applicable required checks, then perform the authorized guarded merge.
GitHub PR132 records the actual merge SHA/check state. Issue67 remains open for
broader pacing, mode, allocation and FPS-math debt. No release is requested.

The active70105log is preserved/reviewed through11:27:30UTC. Existing material
retry exhaustions and texture403 chains remain separate unresolved content
families; no FPS/G-scanout/whole-run zero-failure claim follows from gated counters.
Owner session remains running with the same PID/watch and continuous monitoring.


### Main merge verified —16 December

[PR132](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/132) is merged as
55ccac2add933b465788bb53a4a675f298d3d328, expected head
eeb689a079ff965993391b1b36fdc82c18276009, base936b9a7715. Both prospective
and actual trees arebd7080ab425d7a3d62cf34e68c9df2639cfb3857. Exact Git comparison
of all indra/tools against the running70105sourcebada2a2240 is empty; main therefore
contains the same interpolation, UI/toolbar and diagnostic cleanup code, defaultOFF
and usual FPS display. Local main fast-forwards cleanly. Subsequent receipt edits
are documentation only and do not require a replacement owner build.

Actor/account and SSH remote are verifiedlevdarkheart-lgtm. Immediately before
merge, GitHub reports the expected head/base, ready/open/mergeable, no branch
protection or active rules/required checks. Hosted documentation/tooling succeeds;
native PR validation is queued, not passed. The owner explicitly authorizes this
merge/push. No settings/permissions are changed and no release is dispatched.
Issue67 remains open with the scoped acceptance, original investigation history
and remaining mode/allocation/cadence/latency/FPS-math limits. Current70105continues
running with its existing byte-zero log watcher and retained asset-warning families.

## Minimal single FPS correction — 2026-12-16

Owner reselects PPD850 with one normal FPS display for actual positive native
presentations, real plus generated, in both interpolation modes. Current main
b0b4d69ccb contains accepted70105 UI/diagnostic repair and always-eligible AO133.
New codex/issue-67-presented-fps reuses the clean prior67 checkout/cache, preserving
the old branch and exact70105 app privately before transition. No70099 recorder,
extra counters, loop-clock changes or presentation/pacing policy is reintroduced.

Surface owns one fixed1024-timestamp sink and a once-created heap observer for
ordinary presentation. Existing paired exactly-once callbacks feed the same sink.
Callback work is an enable/validity filter and two lock-free atomic writes, no
clock query, application allocation, new lock, retry, logging or dispatch. Native
handler registration has opaque framework cost; zero total overhead is not claimed.
UI requests collection only when its FPS controls are visible, queries at8Hz and
uses a linear bounded scan. Equal positive R/G timestamps count separately; stale,
zero, invalid and pre-enable events do not count, and a stalled stream expires.
Counter is a bounded UI rate estimate, not a lossless trace or scanout certificate.
Old FPS telemetry, frame-time/jitter and input/simulation/adaptive clocks are intact.

Separate agents provide the pure sink/tests and UI routing in exclusive helper
worktrees; root integrates Surface/CMake/native tests and reviews the combined diff.
Pure preintegration sink checks passed8cases/755assertions and one million observe
calls with zero C++new allocations; canonical combined/native/app checks and owner
review remain pending. No new repair push/merge/release approval is inferred.

Prebuild review removes an unnecessary explicit SampleAccumulator update on every
idle tick; its held value already survives LLTrace recording handoff. Publication
now occurs at8Hz. One standard UI SampleStat still participates in existing
LLTrace recording handoff/bookkeeping; that inherited cost is not claimed zero.
Actual status-FPS child visibility and parent chains gate collection, including
mouselook/cinematic hiding; minimized/parent-hidden stats and performance floaters
do not request it. Main remains untouched. Helper checkouts are removed cleanly
after their commits are integrated, preserving their branch refs/private tests.
Canonical sink test passes8cases/755assertions. First metadata check identified a
stale defect index after PPD850 update; regeneration fixes it and harness passes.
Strict owned-source audit and host doctor pass; doctor reports two existing SDK27
Swift capability-property deprecations, not viewer runtime warnings.

### Local qualification and onscreen gap

Canonical configure/build succeeds for alchemy-bin, almetal_tests and the new
standalone counter target. Reviewapp70118 embeds b5c1de41fb973af7271d770d485e189452b167cf;
its runtime product source is unchanged by the later fixture/receipt-only edits.
Five focused CTest entries pass with MTL_DEBUG_LAYER=1 and MTL_SHADER_VALIDATION=1:
117149 assertions,33 passed cases and2 skipped cases (plus the stray-case guard).
The ordinary positive-presentation witness and parameterized R-only/paired witness
cannot establish onscreen evidence: Cocoa reports the contained window occluded.
CPU callback ownership/reused heap block passes40assertions/2cases without Metal
validation. Sink tests pass755assertions/8cases in canonical build. ARM64 inspection
checks346Mach-O files with0bad slices; ad-hoc signature, embedded source/imports,
compiled feature and sole OpenHT0.27 dependency receipt checks pass. Strict source
and metadata/harness gates pass. No in-world counter or zero-cost claim follows.

First native witness fails its visibility prerequisite (no positive observations),
and existing deferred arms skip for the same occlusion. Bounded Cocoa layout and
transaction pumping from the retained pressure fixture does not establish visibility.
Temporary floating/all-Spaces/own-host activation attempts are ineffective; one
setter-return assertion also fails although policy was already Regular. All such
activation/level/Space changes are removed from the final fixture. An intermediate
fixture compile misses three AppKit/QuartzCore imports, corrected before final
checks. The final explicit SKIP matches existing availability handling and retains
the unproved boundary; every failed build/test log remains private. Static app
qualification initially rejects synthetic alpha0 syntax; alpha1 passes. Neither
value dispatches or publishes a release. Actual counter acceptance now needs the
normal owner viewer run; broader interpolation benefit remains separate/open.

Candidate stays local on codex/issue-67-presented-fps. The70105 archive and original
binary hashes remain unchanged; helper branches survive cleaned temporary checkouts.
No code push, main merge or release is authorized by this new task yet.

### Normal run and first owner observations

70118/sourceb5c1de41fb starts with exact kernel/FD/log binding and byte0 watcher;
actual sole OpenHTJ2K0.27.0 is verified. STATE_STARTED17:34:27, Spatial75 and EDR
are source-joined. No --autologin flag or UI login input is supplied; login occurs
without attributing it to a person or saved setting. Owned selection logs On at
17:33:39, Off17:35:44, On17:36:53. The owner reports a settled24–27FPS/40–50ms
Off and30+FPS/5–10msOn. Those FPS values are plausible native-presentation estimates;
no independent HUD/positive-callback capture certifies them yet. The unchanged
visible frame mean/median/jitter rows still derive from service-loop diagnostics:
5–10ms must not be presented as native display interval or input latency. At30FPS,
display interval averages about33ms. A UI-only correction of those rows remains
separate from preserved internal control clocks; this scope is not silently expanded.

Startup/content warnings and network/material failures are retained/classified
privately. No renderer ERROR/FATAL or logged logical-main failure/cancellation is
identified in reviewed bounds; gated callback counts remain unknown. The raw
watcher stays active for owner use, with later review gaps identified on resumption.
No code push, main merge, release or whole-interpolation acceptance is inferred.

Owner requests the Metal HUD. Exact running70118 is reidentified and CUA Shift+F9
adds the MetalHUD menu and visible overlay, with no scene/settings changes.
One simultaneous screenshot shows HUD29.84FPS/33.51ms frame interval, Stats30FPS
and topbar31; last logged interpolation selection isOn. This is the first live
independent HUD agreement at the visible-counter boundary, allowing for different
averaging/refresh windows. It is not a full pacing/latency/overhead certificate.
Old UI frame mean13.6ms/median5.4ms still expose the documented service-tick issue.
Raw session log/watch remains active; no publication/merge approval is inferred.

### FPS owner acceptance and standing publication authority

Owner independently confirms agreement after switching interpolation OFF, then
explicitly says FPS is correct. The normal single-FPS correction is accepted in
70118/runtimeb5c1de41fb; broader interpolation and old frame-time rows are not.
Standing authority covers cleaned FPS-only branch push and a draft PR. Main merge
and release remain unauthorized. Product runtime is byte/source-identical to the
owner-testedb5; subsequent commits are tests/receipts only. New owner-directed
frame-time UI work is filed in existingissue67 before implementation and will use
a separate follow-up branch preserving this accepted FPS dependency.

FPS-only branch is pushed after owner acceptance under standing authority:
[DraftPR136](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/136), initially
head0fa55954e77f296f1ad40486d52214e261883584, baseb0b4d69ccb. Verified actor is
levdarkheart-lgtm for connector and SSH alias. No main merge or release. The owner
quits70118 normally at17:45:25 and raw watcher exits17:45:27; entire3451-line log
matches retained raw bytes. Final review after17:39:50 is retrospective, with no
collection gap. TextureFetch's pending shutdown entry remains privately source-joined.
Exact accepted70118 app is APFS-cloned privately and executable hash verified before
follow-up build. New codex/issue-67-presented-frame-times will preserve the accepted
FPS dependency and reuse this worktree's own canonical cache; no copied objects.

## Owner-directed presentation frame-time rows — local follow-up

Existingissue67 intake is updated before implementation. Branch
codex/issue-67-presented-frame-times starts from the published acceptedFPS dependency
b3f8fee6c11b2b3f7c7492b7d936b6c004bd284a, with its reviewapp70118 preserved and
normalQuit verified. Root reuses the same owned build cache; no new full buildtree.
Independent helper worktrees own purecollector/tests and UI/widget paths; root
serializes Surface/CMake/shared records and combined qualification.

Opt-in UI snapshots compute mean/median of completed native presentation intervals
whose endpoint lies in(max(enable,now-1s),now], using a retained post-enable
predecessor when available. Jitter is mean absolute delta of successive selected
intervals. Equal timestamps remain distinct events and zero intervals. Fewer than
two timestamps has unknown interval statistics; one interval has unknown jitter.
Stale/future/pre-enable data does not become fresh output. A completed long gap
with a fresh endpoint remains observable. Bounded history describes retained
adjacencies, not lossless cadence or physical unique-scanout/input latency.

The FPS-only path stays linear. Only visible Statistics requests the fixed-array
sort/history copy at8Hz, using the existing buffer; observer/enable methods and
collector instance fields are byte-identical to the acceptedFPS source. Surface
adds a UI-only const snapshot query in the same host clock, preserving oldFPS API.
No extra native callback, timestamp write, allocation, lock, wait, clock query,
logging or scheduling change is introduced in render/presentation/control paths.
The proposed small widget cached-source hook preserves labels, row click/bar/history
features through retained native sample arrays, while avoiding three new LLTrace
metrics and their per-recording reset/timer work. Existing internal producers and
input/animation/adaptive clocks remain unchanged.

Canonical purecollector target passes19cases/1063assertions. A private allocation
probe reports zero C++new allocations across1M observations and100 FPS/summary/history
snapshots. Independent source review finds no collector/Surface blocker; UI and
combined compile/native/app/owner checks remain pending. FPSPR136 documentationCI
passes; hosted native compile/CPU remains queued. NewUI scope is local and not
covered by FPS-only publication acceptance; no main merge/release is authorized.

### Combined timing candidate70131

Clean runtime source6b8f6cd4570947450f574ee00cdae699c40d4525 builds canonical
alchemy-bin/almetal_tests/almetal_presented_fps_tests/llui_tests. Interval CPU tests
pass19cases/1063assertions; stat-bar tests pass14cases/122assertions, exercising
production cached-source refresh/history, unavailable values and live prefix changes.
Three affected CTest entries under actual Metal API/GPU validation pass116394assertions,
25passed cases and2onscreen fixture skips for occlusion. No positive live timing-row
acceptance is inferred. ARM64 gate checks346Mach-O images/0invalid; source/imports,
ad-hoc signature, OpenHT receipt and strict owned-source checks pass. Packaged Metal
library is byte-identical to the acceptedFPS70118. No shaders/pacing/control code changes.

Review corrects a stale borrowed-history count by reading the stable cache's live
prefix without provider repoll/copying. It also preserves retained graphs when the
fresh numeric summary is unknown; unavailable mean/current markers are omitted
rather than converted fromNaN. Native last-interval bar markers remain distinct
from the displayed mean/median. Static bound tooltips avoid an extra tooltip-string
copy; large history buffers follow old hot fields, preserving their offsets/locality.
Actual row visibility gates sorting so collapsed Basic does not request intervals.
No three new LLTrace entries are registered, and old timing/adaptive/asset producers
remain byte-identical. An independent final review finds native/idle paths unchanged;
normal owner UI/graph/HUD review remains required. New timing scope stays local.

## Combined70131 acceptance and authorized main/release integration — 2026-12-16

Owner accepts70131/runtime6b8f6cd4570947450f574ee00cdae699c40d4525 and explicitly
requests merge to main, GitHub push and release. PPD850 is verified for the visible
FPS and frame mean/median/jitter repair. ExistingPR136 will carry the accepted
combined scope, preserving its FPS dependency and reviewed mainb0b4d69ccb lineage.
Independent final source review confirms no new callback/observe/enable work in
the timing follow-up; no scheduling/input/animation/control-clock/shader changes.
The native timing/history summaries run only at the existing UI cadence when the
rows are visible. Production source matches accepted6b; later commits are records.
Canonical build/scoped CPU/native/app gates above pass;2occluded onscreen fixture
skips remain explicit. Owner acceptance is scoped, not whole-interpolation closure.

Alpha19 notes will describe the intervening accepted interpolation UI/toolbar and
diagnostic cleanup, automatic eligible AO blur, and normal single-FPS/native timing
correction. Interpolation remains opt-in/defaultOFF and broader pacing/latency/mode
qualification stays open in issue67. Hosted publication must pin the final immutable
main source and derive the version from that source's own revision count. The
currently running70131 app bundle is left unchanged during publication.

## Accepted presentation statistics merged; Alpha19 dispatched — 2026-12-16

PR136 merges by expected-head-guarded squash at
4f27b7adad0637eba4c24c3fa8beff9d33dc835e, from reviewed head
4a68d68b71920e262d052fcfac5d363f27bc4fc5 and unchanged baseb0b4d69ccb.
GitHub main and the clean local main checkout synchronize by fast-forward.
The complete merged tree equals the reviewed head, and indra/tools/workflow
source equals owner-tested70131/runtime6b8f6cd457. Independent final review and
harness pass. Hosted documentation/actionlint pass; optional native CI is still
in progress at merge. Main is unprotected with no applied rulesets; no protection
is bypassed. PPD850 is scoped verified; issue67 remains open for broader work.

Owner explicitly authorizes publication. Manual tag-release.yaml dispatch49920308471
pins source4f27b7adad0637eba4c24c3fa8beff9d33dc835e, alpha_number19,
release_tag26.4.0.70112-alpha19, channelAlchemy Native Preview and publish=true,
using workflowrefmain. Version26.4.0/revision70112 derive from that immutable source,
not the local70131 branch count. Correct Alpha19 release notes are included.
[Hosted release run](https://github.com/levdarkheart-lgtm/ReziumViewer/actions/runs/49920308471)
is dispatched; package verification and publication completion remain pending.
Subsequent receipt-only documentation does not change the pinned release source.

The running70131 app is not rebuilt/replaced. Exact session log is reviewed through
22:22:00; retained raw prefix matches, retrospective review gap is explicit, and the
raw watcher continues. No ERROR/FATAL or explicit failed-closed report is identified
within reviewed bounds. Old-epoch cancellation snapshots and content/UI/network
warnings remain separately source-joined, not waived or assigned to this repair.
