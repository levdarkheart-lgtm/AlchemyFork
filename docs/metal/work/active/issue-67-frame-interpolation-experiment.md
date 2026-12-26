# Issue 67 — temporary MetalFX frame interpolation trial

Owner selected a default-off on/off experiment at Home around 24–26 real FPS on
2026-12-14. This does not authorize publication, merge, release or replacing an
active viewer. The main Temporal animated-texture task remains separate.

## Source and ownership

- Isolated branch `codex/issue-67-frame-interpolation`, from `origin/main`
  `dd766e9deb78b293d6740262fe630a3f4025cc70`.
- The saved/default-false setting and Develop → Rendering entry originated in
  helper commit `43e1b6b9730e104510e1c9ea9da82d7ff76a1422`, integrated as
  `8bf6629083e90c0903a77783c8b06a445b48b714`.
- This separate experiment does not include the unmerged issue 123 sharpening
  review branch and is not an equivalent replacement for owner build 69952.
- No changes to the main checkout, personal profile, owner camera, credentials,
  running application bundle or Temporal 125 source. Parent owns shared ledgers.

## Initial bounded implementation (build 69941)

`RenderMetalFrameInterpolation` is saved, default false. It consumes only a newly
submitted ordinary Temporal/Aurora world with coherent raw motion/depth; other
modes/views remain real-only with a stated reason. It preserves the selected
reconstruction and SDR/EDR output. Actual submitted world IDs, camera, projection,
raw input jitter, seconds and exact backing leases are copied at the real-world
producer. The budget frame serial is distinct from `gFrameCount`.

The existing ordered UI owner uses MetalFX's composited-UI input. A native
intermediate and the real composed frame are copied to two distinct ordinary
CAMetalLayer drawables on the existing UI command. No display-link, new GPU queue,
simulation tick, exposure history or reconstructed real-frame history is added.
`afterMinimumDuration` holds the previous drawable; the requested interval is half
the measured real-world interval, not a fictional higher input frame rate.

Actual color target, raw motion/depth target, generated target and outer budget
credit remain owned through their command and drawable callbacks. The dedicated
admission lane has one generation per actual real frame, two in flight and
128/256 MiB logical destination caps; memory pressure, drain and invalid plans
fail closed. Main-busy state alone does not veto the owner's 25 FPS experiment.

The two observed startup pass-through calls remain real-only. Warmup resets with
descriptor/context/depth convention, abandoned commands and observed GPU failure.
Exact retained UI redraws preserve history without generating. Late presentation
callbacks cannot activate a newer toggle/reset epoch. Diagnostics distinguish
requested/warmup/suspended/awaiting/active, real/generated submissions, actual
positive presentation callbacks, drops and actual/target pair intervals. Positive
callbacks explicitly remain **pacing unverified** pending a visible run.

## Physical evidence retained privately

Host: Apple M1 Max, ARM64 macOS 27.2.1, Xcode 27.2. The classic descriptor's actual
`supportsDevice` predicate is true. Both RGBA16F and BGRA8 descriptors construct.
These construction probes encoded/submitted no commands.

Private evidence root:
`~/.codex/private/alchemy/issue-67-frame-interpolation-20261214/`.
Raw evidence is not published. All bounded native runs below used Metal API and
GPU validation; their logs contained no validation failures.

| Check | Observed result and limit |
| --- | --- |
| Initial two-call SDR/EDR × UI fixture | Signal health finite and highlights/UI preserved; moving feature stayed at current frame. The two presented callbacks had time 0, so physical presentation failed. |
| Corrected content/matrix/window fixture | Same short-sequence pass-through; owned window occluded. No paired display retry was accepted as proof. |
| Explicit previous-color two-call control | Native property readback true; 0 changed pixels from current. Still failed genuine-image gate. |
| Reset plus five coherent pairs at 25 FPS and 60 FPS | First two calls were pass-through; steps 3–6 generated changed images with centroids between the real controls at both rates. No low-FPS API cutoff was observed. |
| Strict ±1 pixel ideal-centroid bound | Final step failed at both rates (observed 156.837 versus ideal 155.5). This failure is retained, not waived or relabeled as image parity. |

The final delta-control source SHA256 is
`87a5e24d3a68afdee671f81b0fcb84471d6e36519277161bce9333a714f2621e`;
its executable is
`d71127febf1e2ebb06a7710243bb1aa03c1690b36fcd384945bfb1e3d99aa0a3`.
It ran 12 tiny native encodes in 0.203 s, no window or display work. The coarse
health observations do not prove midpoint parity, viewer speedup or latency.

SDK/default correction: on this actual host content dimensions already default
to the input extent, disproving the earlier zero-content suspicion. In contrast,
`requiresPrevColorTexture` read false despite the SDK header describing true;
the adapter explicitly sets true where the property exists. That correction did
not by itself explain the first two pass-through outputs.

## Qualification and material limits

- Doctor, canonical fresh configure and the final source-pinned own-tree build
  passed for `alchemy-bin`, `llcommon_tests`, `almetal_tests` and
  `alnative_graphics_preferences_tests`, with six workers and the qualified
  dependency cache selected explicitly.
- Standalone compiler checks passed for the adapter, bridge, UI renderer and
  focused native transaction test. These are not GPU execution of the wrapper.
- Canonical `llcommon_tests/alnativeframebudget_test` passed (all cases in the
  file, including the five new interpolation cases). An initial case-name regex
  selected no tests and exited 8; it is retained separately from the corrected
  file-level invocation. Graphics-preferences ASan/UBSan fixture passed 631 checks.
- Harness and final strict owned-API audit passed. Both canonical CPU CTests
  passed again against the final code. After the parent's explicit GPU release,
  `almetal_tests/almetal_frame_interpolator_test` passed295,038 assertions in one
  case under confirmed Metal API/GPU validation, with no validation failures.
  CTest time was0.17s; the independently55s-bounded invocation completed in0.655s.
  Six native encode calls/five submissions exercised two seeds, third ready,
  precommit refusal, meaningful last-color/output alias negatives, abandon/reseed
  and stream reset. The fixture used private RGBA16F color/UI/output,
  128×72 motion/depth →256×144 color, finite forward depth and zero jitter.
  This is transaction/finite-output evidence, not visible pacing or image parity.
- Physical visible paired order/spacing, bounded drawable backpressure and
  latency remain unverified. No viewer FPS improvement is claimed.
- The direct moving-feature fixture used finite forward depth and zero jitter.
  The viewer's reverse/infinite projection, reconstructed color plus raw jittered
  depth/motion, static/pan output and transparent/world UI require a visible check.
  Apple's jitter property documentation does not by itself settle this standalone
  reconstructed-color pairing. Raw input jitter is a candidate convention, not a
  qualified claim. Normal EDR and selected reconstruction are not turned off.
- Composited UI cannot perfectly undo arbitrary blending; moving transparency,
  animated textures, disocclusion and camera motion are quality risks to inspect.
- New host consumer/credit/callback allocations remain in this crude path. The
  owner's no-new-per-frame-allocation acceptance gate is **unpassed**, as are
  final quality/default acceptance. Target allocation is bounded by the pool and
  admission; this is not a claim that the whole trial is allocation-free.
- Owner reference is default-off. No push, merge, release, owner-app launch or
  default flip has occurred. Temporal capture has priority over GPU execution.

## Initial local candidate (subsequently owner-launched)

Code source: `fd7215a501c955a95af931417689111fe4fb8a03`.
Later task-record-only commits do not change that compiled app code identity.
App: `build-Darwin-ninja-os-arm64-issue67/newview/Release/Alchemy Frame Interpolation Experiment.app`,
version 26.4.0.69941, bundle ID
`org.alchemyviewer.viewer.frame-interpolation-experiment`.

The native property guards preserve compilation against older SDK headers;
actual SDK26.4 compilation was not run. Infinite projection is real-only without
SDK/runtime27 exact matrices. The ordinary main stream's real world serial may
restart, so only exact retained backing identity classifies a UI redraw; an ID
collision cannot suppress a reset transaction.

`verify_app.sh` checked 346 Mach-O slices, with 0 non-ARM64 slices. Deep/strict
codesign verification passed; signature is ad-hoc, not Developer ID/notarization.
Executable UUID: `3D28F163-BBC3-38A8-B09F-DF2D6B91B2F8`.
Executable SHA256:
`c0eda7cf514d2dbf978086e7b687db211202a060db8872bae0614b9bb21b955d`.
Built-in metallib SHA256:
`c91fd109e06f62ff13381d0b40769c1cbfc58633cf0c067da1c52beb3071fc7c`.
Full commands, build logs and artifact receipt remain private under the evidence
root above. No viewer run means actual runtime decoder/log identity is still
unobserved; the canonical build consumed its CMake-verified OpenHTJ2K receipt.
The prior unlaunched source08da/version69938 receipt is preserved separately;
that artifact was superseded by SDK/stream-reset follow-ups.

One early ad-hoc surface syntax check lacked the SDL dependency include and
failed; the later canonical configured builds compiled the surface successfully.
The corrected alias negative control uses the last submitted color for both
current and previous, so the existing previous-world identity check would pass
without the new alias guard. The test binary SHA256 was
`5f60d0caeacd9d1da0d2271e92dc2517b28a34be625a3e18a46fa1043d197f98`;
its later validation run passed. Viewer remained closed and no display work ran.

Next: keep the app closed until the separately coordinated owner trial. In that trial,
verify actual positive generated/real presentation counts and spacing in the
visible normal EDR view, then static/pan quality and real-vs-display FPS. The
advanced graphics resolution-status tooltip and five-second Metal log report
expose the distinct counters; the ordinary viewer FPS remains the real rate.


## Owner live trial and Spatial75/pacing follow-up — 2026-12-14

The owner launched build69941, PID78633, at21:44:18 UTC. Root verified its
identity and scanned the actual normal-profile log from byte zero before
following it; live watch started21:48, a recorded startup coverage gap. Actual
startup decoder was OpenHTJ2K0.27.0; OpenJPEG remained parsing/encoding support.
Normal Quit at21:55:24 was observed by root. The app was never replaced, closed,
or relaunched by this agent; the owner camera/avatar/environment were untouched.

This supersedes the earlier unlaunched status above. The initial setting was On
while no fresh coherent Temporal packet arrived; it truthfully stayed real-only.
After real Temporal work resumed, generated/real positive presentation callbacks
proved generation was displayed (381 generated positive callbacks), but **did not
qualify pacing**: observed8.33ms pair gap versus26.79ms target. Three timestamp-zero
callbacks then permanently latched the original path real-only. Their underlying
cause was not captured: do not infer occlusion or blame the compositor.

The owner then explicitly selected Spatial75 support and a pacing/recovery repair.
The local follow-up:

- Shares the existing submission-owned real pose ledger with explicit jitter
  disabled for Spatial75. Current camera, actual object/avatar/cloth previous
  poses and the existing raw depth/motion replay are genuine; zero raster jitter
  does not manufacture zero object motion. Pristine opaque depth is copied before
  forward content; actual water depth/coverage uses the existing capture pass.
- Keeps Spatial AA, material sampling bias, compact/source routing, real color
  reconstruction and SDR/EDR output unchanged. Only actual successful native
  Spatial output (effective mode2) can generate; AA-off/linear fallback, unsupported
  views/modes, wireframe/restricted vision and missing inputs remain real-only.
- Reserves the existing outer generation lane before extra Spatial GPU work,
  retains that credit through real GPU/source use, and transfers the actual raw
  target lease into the UI packet. Pose history advances only with the submitted
  matching real world; abandoned work does not advance it. Observed real-command
  GPU failure invalidates its history before another pair.
- Replaces same-command minimum-duration convenience presents with two absolute
  host deadlines issued only after successful GPU completion. Generated first,
  real one actual half-real interval later. Pairs cannot overtake the previous
  issued real deadline, are limited to two retained pairs and500ms future horizon.
  This conservative crude path adds latency; deadline arithmetic is not proof of
  physical display cadence.
- Samples actual window visibility on the main thread. Toggle/context cancellation
  invalidates unscheduled work, preserves an already-issued native tail and orders
  subsequent real-only fallback behind it. Off cannot retract issued platform
  requests instantaneously. Missing callbacks retire only GPU-complete heavy
  source/pool/admission ownership after the last requested deadline plus500ms;
  display outcome stays unknown. GPU-incomplete ownership never times out.
- Presentation callbacks retain only lightweight observation state, so late
  callbacks cannot pin heavy generation credits or activate a newer epoch. A
  dropped/incomplete pair triggers bounded cancellation, cooldown/reseed recovery,
  rather than requiring Off/On forever. Counters separate real/generated
  submissions, positive presentations, drops, cancellations and old callbacks;
  diagnostics retain exact deadlines and the last known display failure.

Independent read-only review found no concrete Spatial transaction/source-routing
blocker. Surface and deadline policy had Release/-Werror compile-only checks.
Doctor passed on the actual M1Max/ARM64/Xcode27.2 host. Harness and strict owned-API
audit passed. A **fresh separate** canonical tests-mode build tree/channel is being
qualified: `build-Darwin-ninja-os-arm64-issue67-spatial-pacing`, channel
`Alchemy Spatial Interpolation Experiment`; no old app/build tree is reused.

New focused checks cover unjittered history reset/commit/abandon and real previous
transforms, CPU future-deadline/order/horizon/GPU-incomplete retirement policy, and
native rigid/attachment/avatar nonzero motion with byte-identical stored real
G-buffer color/depth/stencil. Build/execution results will be recorded below;
source review or compilation is not GPU/visible evidence.

Qualification still pending: visible Spatial75 activation, screen cadence,
static/pan/disocclusion/transparency/UI quality, real cost and end-to-end latency.
The existing ideal-centroid failure and unpassed no-new-host-allocation gate remain.
This branch still excludes issue123 sharpening and root issue125 pool changes;
root owns any later combined accepted-lineage integration. No push/merge/release,
new viewer launch, owner settings change or final quality acceptance is claimed.


## Qualified local handoff — build 26.4.0.69957

This remains a **Class 3 deliberate-quality-trade experiment**, default off;
no final image-quality/default acceptance or release qualification is implied.

Final compiled source is `85b4b091ddae0cdf0aa5423944dbc09ecc6abf31` (also verified in the generated
`LL_VIEWER_SOURCE_REVISION` header and executable). Later task-ledger-only commits
do not change this app. Canonical fresh configure/build and final repin/rebuild
passed for `alchemy-bin`, `almetal_tests` and `llcommon_tests`, six workers, the
explicit qualified dependency cache and channel `Alchemy Spatial Interpolation
Experiment`. The normal duplicate-static-library linker warnings are retained;
there was no compile/link failure.

| Focused check | Actual result |
| --- | --- |
| Production interpolation wrapper | 295,038 assertions / 1 case passed |
| Real pose/history ledger | 2,237 assertions / 25 cases passed |
| Paired deadline/timeout policy (CPU) | 56 assertions / 5 cases passed |
| Outer frame budget | 6,301 assertions / 62 cases passed |
| Motion/depth/render regression, including new Spatial case | 53,014 assertions / 17 cases passed |

Native tests confirmed Metal API and GPU validation enabled with no validation
failure. The initial combined invocation took 23.49 s, exited 8 because the new test
called the batch-only opaque-depth copy outside a batch; the other four selections
passed. That failure and its receipt remain private. Production already uses the
proper active main batch. Test-only commit `e8f97120be` began the depth/motion batch
and committed before readback; the affected motion selection then passed in 19.01 s
CTest / 19.47 s bounded invocation. The new case verifies real nonzero rigid,
attachment and avatar motion at zero raster jitter and byte-identical original
G-buffer colors, depth and stencil. It does not claim whole-scene final-HDR parity.

Native evidence source is `e8f97120be` (the four unchanged selections ran on
`273b6b9424`). The only subsequent product-code change was one diagnostic string:
latency is now explicitly unmeasured rather than described by an assumed amount.
No extra GPU run was performed for that wording change. GPU ownership was released
to the parent immediately after the affected check, with no viewer/window launch.

Final app: `/Users/dekstroza/.codex/worktrees/issue-67-frame-interpolation/Alchemy/build-Darwin-ninja-os-arm64-issue67-spatial-pacing/newview/Release/Alchemy Spatial Interpolation Experiment.app`.
Bundle ID: `org.alchemyviewer.viewer.spatial-interpolation-experiment`.
Executable UUID: `62082F36-D97F-3382-9494-68B5EB4A1131`.
Executable SHA256: `0b536a86c4237884aa72868fc919c8a547ca645cebaee69ff3c6da2b7a1ce3da`.
Built-in metallib SHA256: `c91fd109e06f62ff13381d0b40769c1cbfc58633cf0c067da1c52beb3071fc7c` (unchanged shader source).
`verify_app.sh` checked 346 Mach-O slices, zero non-ARM64; final deep/strict codesign
verification passed. Signature is ad-hoc, not Developer ID/notarized. Harness,
strict owned-API audit and `git diff --check` passed. Full command/log/source/app
receipts are in the private evidence root above, notably
`spatial-pacing-app-receipt.json`; no private captures are uploaded.

To try later, when the parent releases the owner viewer boundary: use the named
app, keep normal EDR, select Spatial75, then Develop → Rendering → **Frame Interpolation
(Performance Experiment)**. Preserve the normal camera/environment. The ordinary
viewer FPS still counts real rendering; inspect increasing generated/real positive
presentation counts and actual/target pair intervals in the graphics resolution
status tooltip and five-second Metal session-log reports. States include warmup,
suspended with reason, awaiting presentation and generated/cadence-pending. Exact
requested deadlines, GPU completion/request times, old callbacks, cancelled/dropped
counts and the last native/visibility failure observation remain inspectable.
A checked setting alone is not activation proof. Every future viewer run still
requires the parent's continuous actual-session log watch from startup to Quit.

Visible activation/cadence/backpressure, static/pan/animated content/transparent UI
quality, real rendering cost and end-to-end added latency remain **pending**.
The earlier centroid failure and no-new-host-allocation gate remain **unpassed**.
This app was not launched, and no camera/avatar/personal settings, old app bundles, other
worktrees, main/shared ledgers, publication or releases were changed.


## Failed owner trial 69957 and declared-pass repair — 2026-12-14

The owner launched69957/source85b4b091dd at22:52:48 UTC, PID47185. Root adopted
its continuous actual log watch at22:57:44 after verifying identity, scanning the
entire existing log and confirming actual OpenHTJ2K decoding; the startup watch
gap remains explicit. Kernel exit was verified and actual Goodbye/stopped markers
occurred23:02:12 UTC before any app-tree configure/build write. The failed
executable, metallib, plist/build metadata and complete final5.19MB log were
cloned privately under`failed-owner69957/`, with hashes in`identity.json`.

This owner trial was a **failure**, not a performance result:6,257 interpolation
status rows, maximum generated-submitted0. Offline counts were3,125 warmup,
1,717 interpolation/UI abandonment,1,403 outer-budget denial, and12 other
occlusion/time-discontinuity/retained-UI statuses. No improvement or successful
Spatial generation can be inferred from that trial.

The actual log also stated`Paired presentation command has no native handle`.
The deterministic source cause was the new Surface pair path closing its typed
present-resource pass **before** calling`nativeHandleForDeclaredResources()`.
That accessor correctly rejects an inactive pass with the production planner
enabled. Every ready third call therefore abandoned the UI command before
submission and reset the stream. This was an implementation error in the
experiment, not a MetalFX capability limitation or compositor diagnosis.

Repair`2ffb6552ab` acquires the declared handle while the pass is active, then
closes the pass, matching the ordinary presentation owner's contract. It does
not substitute an opaque/raw accessor. UI settlement now preserves the actual
submission error. Budget denials now name the exact reason, active/this-frame
counts, retained bytes and memory-pressure state. Independent source tracing did
**not** prove a persistent cache pin: the known credit owners are current CPU
inputs until the next prepare/abandon and actual G-buffer/motion GPU completion.
The cache-leak hypothesis is retained as unsupported; no speculative lifetime
rewrite or fake cross-skipped-world interpolation was made. Any remaining budget
pressure loop must be assessed from the new live diagnostics.

Focused regression`[surface-resource-pair]` passed **76 assertions in1case** in
0.385s with Metal API/GPU validation confirmed. It used the real production
Surface with an explicitly enabled planner and two actual hidden drawables,
checked2 resources/3 declared passes/no active pass/nonopaque state, cancelled
before submit, then proved successful GPU completion, exact old-epoch cancellation
and credit-sentinel retirement. It was **not skipped**, never showed/activated the
window and requested no native presentation. Thus it proves registration,
submission and cancellation retirement, **not visible pacing**. Test binary and
source hashes, exact command and timing are in
`pair-pass-hidden-validation-receipt.json`. GPU ownership was immediately released
to the parent. There was no viewer launch.

Corrected app remains at the named Spatial Interpolation Experiment path above,
now **26.4.0.69960**, compiled/embedded source`2ffb6552abc847306c264f2da23583ef45b1008d`.
Executable SHA256:`0969919464efc4bdc4d4c57d34fe0766a7944c18f248f4d335b0f203ca883649`.
UUID:`FC66A6A9-BFF6-3045-9186-3D62FE7CDDE5`.
Metallib SHA256 remains`c91fd109e06f62ff13381d0b40769c1cbfc58633cf0c067da1c52beb3071fc7c`.
Canonical source-pinned configure/build, final346-slice ARM64 inspection,
deep/strict ad-hoc signature verification, harness and strict owned-API audit
passed. Full private identity is`pair-pass-app-receipt.json`. Later ledger-only
commits do not change this compiled app. No publication or default flip occurred.

The next owner-assisted run must first show increasing **generated-submitted and
positive generated-presented counts**, then actual/target spacing, in normal EDR
Spatial75. Cadence, quality, cost, latency and allocation acceptance remain pending;
the root's pool/motion task retains priority and owns the launch/log-watch boundary.


## New loading crash under investigation — before repair

Owner build69960/source2ffb6552ab exited during world loading in two retained
sessions (23:35:47–23:36:09 and23:37:30–23:37:50 UTC). The current executable
identity is unchanged from the69960 receipt. The later log reaches its first
generated submission, successful GPU completion/scheduling, then unexpectedly
emits the PairOwner destruction/abandonment event before any presentation callback.
Both logs, static debug records and exact executable/metallib/metadata are retained
privately under`loading-crash69960/`; these owner runs have posthoc log evidence,
not an invented startup-to-crash continuous watch. No matching new system .ips or
minidump has been found; the exact owner fault/stack remains unavailable so far.

Independent CPU-only Objective-C++ proof confirms a concrete ownership defect:
completePresentationPair's const shared_ptr reference parameter is captured as a
reference by its nested presented blocks. The owner can expire when the completed
block returns while those callbacks still exist. An owning value-copy control
keeps it alive. This predicts the observed sequence but is not yet a captured
owner backtrace. No renderer fix has been made. Root authorized one bounded LLDB
normal-profile Home reproduction, without a competing viewer, to catch the first
fault before repair. Primary pool work remains separate.


### Confirmed first fault before owning-callback repair

The root-authorized single LLDB reproduction used the unchanged69960 executable
SHA096991…883649, normal profile and transient --autologin only. There was no
competing viewer. Its watch was initialized while PID75417 was stopped at entry,
before application startup; raw preexisting/rotated log segments remain distinct.
The run caught the first fault in32.6s: thread31, Core Animation reply queue,
EXC_BAD_ACCESS address0x150, PairedPresentationOwner::presented(this=0x0,
generated=true) at almetalsurface.mm173, called by CAMetalDrawable::didPresentAtTime.
This establishes the reference-captured callback ownership failure as the actual
loading crash. All thread stacks, registers, modules and a16.8MB stack-only core
were preserved before terminating the stopped faulted owned process. Its kernel
absence was verified. The watch reports process-identity-unavailable at debugger
teardown; that qualification is retained rather than calling this normal Quit.
No avatar, camera, environment or personal settings were changed.

The repair will give both native presented callbacks independent owning copies
and add a CPU lifetime check against the actual production callback factory.
GPU/live ownership was released to the root before offline repair/build.
Private receipt: loading-crash69960/lldb-repro/first-fault-identity.json.


### Owning factory repair and validation limits — 2026-12-15

Codea9e2fe99cd routes both generated and real presented callbacks through
ALMetalSurfaceCallbacks::makePresentedHandler, whose shared_ptr parameter owns by
value. A CPU regression exercises that actual production factory through a
const-reference caller, both callback release orders, timestamps and exactly-once
owner destruction. It passed30 assertions in1case in0.062s without constructing
a Metal device, window or GPU work. Source-pinned canonical build69964, ARM64
inspection, deep/strict ad-hoc signature, harness and strict owned-API audit passed.
The original69960 dSYM was generated and UUID-matched before object rebuild.

The subsequent live run86944 is **not a complete validation pass**. Its initial
post-detach controller used the wrong process_identity module accessor and exited
with AttributeError after launch. The startup watcher existed before entry, but
its lifecycle finalization was incomplete. A recovery monitor adopted the same
PID without relaunch; its original empty counters are superseded by offline
review of the complete retained actual log. The fixed app reached world-ready
at00:08:09 UTC and delivered genuine positive generated callbacks, reaching
55 generated submissions /53 positive presentations by00:08:12. That narrowly
demonstrates the original first-callback null-owner fault did not recur.

Frame/status progress then stopped while HTTP worker logging continued. The app
logged QUITTING at00:09:08 and exited around00:09:11 without a final Goodbye.
Neither the failed controller nor root recorded a Quit request; the actor/cause
is unknown and no new actual fault stack proves another app crash. Whole loading,
continued progress and normal Quit remain **inconclusive**. The failed supervision
is retained, not relabeled as product success or a second confirmed renderer bug.
Saved resolution/interpolation controls remained semantically unchanged. The only
requested runtime controls were unsaved Spatial75 and interpolation On overrides;
no avatar, camera or environment change was made.

Supervision was corrected offline to import the verified process identity helper
before launch and use a native start-suspended/new-session spawn with exact
waitpid status capture. A CPU-only /bin/sleep smoke proved stopped identity,
resume, exit0 and absence. No additional viewer was launched. A later bounded
retry was explicitly held when the owner chose the primary pool69969 review;
GPU/viewer ownership was released immediately. Root owns the next live boundary.

Private receipts: owner-copy-app-receipt.json, owner-copy-cpu-receipt.json,
fixed-live/result-offline-reviewed.json and supervision/smoke-receipt.json, under
loading-crash69960/. Current build69964 remains local/default-off and unpushed.
The required next check is supervised world loading, continued increasing
generated/presented counts and normal Quit; cadence/quality/cost/latency/allocation
acceptance still remain pending afterward.

### Correctly supervised loading/callback validation — 2026-12-15

After the primary pool trial exited normally, the parent released one bounded
validation window. The unchanged **69964/codea9e2fe99cd** app was launched in the
normal profile, with temporary Spatial75/interpolation-On arguments and a private
explicit logfile. Its executable SHA256 remains
`e38c6ec437037f12c6056c074fbfcfb2e775b133fd86966304f48acf0c208bd9`.
The repaired supervisor imports the verified process identity helper before any
launch, starts a new-session child suspended, confirms its exact executable and
waits for log-watch readiness before resuming it. The watcher covered the actual
session from byte zero before startup through process absence: one328,989-byte
segment,1,809 lines, no invalid UTF-8 and no ERROR/FATAL rows. It reported
`normal_quit_observed`, `process_absent` and a Goodbye marker. Its explicit
launcher/PID/log binding was not an independent writer-FD verification.
Startup independently identifies OpenHTJ2K0.27.0 as the pixel decoder on the
Apple M1 Max/macOS27.2.1 native Metal renderer.

PID99796 loaded the world and continued making progress for45.35s before cleanup,
reaching **236 generated submissions /235 positive generated presentations**.
The last observed progress was0.51s old; the last status had274/236 real/generated
submissions,273/235 positive presentations and zero reported drops, cancellations
or old-epoch callbacks. The captured69960 first-callback null-owner crash did not
recur. These counts establish actual live generation/presentation and continued
loading progress, not an FPS, quality, latency or pacing acceptance result. The
last measured pair50.00ms/target54.92ms remains explicitly cadence-pending.
No avatar, camera or environment was changed.

**Shutdown remains qualified.** The owned-PID normal Quit API returned accepted,
but the process was still present after12s, so the bounded supervisor sent
SIGTERM only to that verified child. It then logged Goodbye/stopped and the
native waitpid result was a normal exit0, not a signal exit. Kernel absence was
verified. This proves eventual owned cleanup; it does not prove prompt normal
Quit or a clean shutdown-only path. No new fault stack was observed. No additional
viewer launch is planned for this trial; GPU/viewer ownership was released.

The immediate prelaunch direct disk read recorded saved mode7/interpolation1.
After exit the viewer had persisted mode4/interpolation1 despite the temporary
launch override. Only that named resolution value was atomically restored to7
after verified kernel exit; interpolation1 and all other bytes were preserved by
the restore operation. The parent's earlier pool before/after receipts each
record mode string4/interpolation1. The intervening4-to7 transition is unattributed;
the restoration used this supervisor's immediate prelaunch disk value, not an
older cached baseline. Both scopes and the immutable raw result are preserved.

Independent caller/context review found21 material-load failures across10 IDs,
each correlated to that same ID's HTTP403; three non-map textures also received
403, had no usable data and were marked missing. Their server/authorization/asset
cause is not established. Four Easy_28 POST timeouts remain unattributed to an
asset class. The hero-radiance warning was followed in the same timestamp by
successful six-face publication. The shutdown last-screen snapshot really failed:
source rejected stale frame563 while current565 and read zero tiles; no evidence
links it to the earlier12s Quit delay. HTTP DATA SUMMARY is unconditional WARN-level
statistics, not another failure. Other profile/list/marker/inventory/appearance
and teardown warnings remain scoped observations; without a matched baseline they
are neither proved new regressions nor waived. Total67WARN/0ERROR-FATAL; no
whole-product or release pass is claimed.

Private evidence under`loading-crash69960/`:
`corrected-validation/result-final-reviewed.json`, the original`result.json`,
`corrected-validation/saved-control-provenance.json`, complete`viewer.log`,
`watch/summary.json`/raw segment and updated`owner-copy-app-receipt.json`.
The previous failed supervision and actual69960 crash/core remain intact.
Production source is stilla9e2fe99cd; subsequent ledger commits are documentation
only. This isolated issue67 branch remains local/unpushed/default-off, does not
include the separate accepted-for-review issue123/125 changes, and still needs
owner visual quality/cadence/cost/latency acceptance and the allocation gate.

### Owner-selected retention and publication cleanup — 2026-12-15

The owner explicitly selected retaining this experiment **default off**, available
to enable alongside the separately retained pool options, and authorized the
parent integrator to push and merge the combined work. This decision permits
retention despite the recorded experimental limits; it does not convert those
limits into passes. The parent owns combined source qualification/publication.
No push, merge, release, build or viewer launch was performed by this child.

Complete merge-diff audit against local`origin/main`dd766e9 found no abandoned
tracked probe, capture, private fixture or ownership-reproducer helper. Backend,
Surface/pacing, actual-motion history, bounded budget and UI/menu integration are
the retained feature. The callback factory and meaningful regression tests cover
the observed native-handle registration and callback-lifetime faults. Runtime
state, submission/presentation counts, timing and failure diagnostics remain
because a checked menu/real FPS counter cannot prove generation or pacing; these
are supported experiment diagnostics, not hidden capture tools. Raw evidence,
standalone native fixtures, controller code and the core stay private/untracked.

Verified defaults: saved Boolean`RenderMetalFrameInterpolation`Value0; packet
requested=false and status=off; lazy bridge/native pair allocation only after an
On request. Exact Spatial75 additionally needs that request, real submitted
motion/history and actual native Spatial output; Temporal/Aurora use their genuine
submitted history. Other modes/views, missing capability, budget/resource failure
and incoherent inputs remain real-only with reasons. Before any pair is enabled,
Surface real presentation delegates to its ordinary path. After Off, an already
issued bounded pair tail remains ordered until retirement. The unconditional
Develop → Rendering check menu uses existing CheckControl/ToggleControl handlers.
Saved preferences are preserved: a prior saved On remains On until explicitly
toggled Off; default0 is not a forced personal-profile rewrite.

Cleanup is comment/formatting only: normalized SPDX banners on four new owners
and one CMake-list indent. No shared pipeline/pool hunk was changed. A targeted
XML check confirms default0/Persist1 and exactly one unconditional existing-handler
menu item; its first generic all-settings walker failed on unrelated XML shape,
then the targeted check passed. Harness validation and`git diff --check`passed.
No build/test run was repeated for comments/whitespace; the parent must build and
test the integrated source, including preserving newer issue123/125 behavior.
In particular, integrate issue125's current motion options into this branch's
shared`encodeRealMotion`helper rather than restoring the older inline assembly.

Focused integrated regression commands (substitute the combined build tree):

```sh
ctest --test-dir "$build_dir" -C Release --output-on-failure -R '^llcommon_tests/alnativeframebudget_test$|^newview/native_graphics_preferences$'
env MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1 ctest --test-dir "$build_dir" -C Release --output-on-failure -R '^almetal_tests/almetal_(frame_interpolator|paired_presentation_policy|temporal_history|temporal_motion|surface_resource_native)_test$'
```

The native ownership factory also has the narrower CPU filter
`[surface-resource-pair-owner]`; hidden pair registration/retirement uses
`[surface-resource-pair]`, and genuine unjittered motion uses`[spatial-motion]`.
Record skips distinctly and serialize physical GPU tests. Build69964/a9e remains
the last actually loaded standalone artifact; comment cleanup is not represented
as a new runtime result. Shutdown delay, override persistence, quality/cadence,
added latency/cost and host per-frame allocations remain as recorded above.

## Owner integration decision — 2026-12-15

Owner explicitly requests this experiment retained with defaultOff and menu
enable control, combined with the reviewed pool defaults and merged to main.
[PR126](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/126) preserves the
fdc5e36d43 implementation/callback repair and separately owned pool/sharpening
lineage. Root audited shared conflicts and set the one current interpolation
preferenceOff for the next launch, preserving all unrelated settings. Existing
qualification, Quit and persistence limits remain; no defaultOn or release
publication is inferred. Actual combined validation/promotion lives in that PR.
