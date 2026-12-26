# Issue141 — combined club CPU candidate

Tracking: https://github.com/levdarkheart-lgtm/ReziumViewer/issues/141

Owner requests one grouped implementation and one subsequent club CPU/GPU comparison, rather than separate live measurements. Local commits only; no code push, PR, merge or release is authorized. The existing Shadow View Overlap switch remains default OFF.

## Source and lineage

Worktree `/Users/dekstroza/.codex/worktrees/issue-141-club-cpu/Alchemy`, branch `codex/issue-141-club-cpu`, starts from origin/main `b7dfca2d53ef6bc3d3c9a3e16282f3018398cdea`. Commits206be0bf77/90c8d183c5/a1b536c26f/137e271178 preserve the complete local139 baseline and measured review70130 behavior. The tree at137e271178 equals retained139 head2f60bd581d01866c84e36193876100105ddddb05. The retained70130 app is not overwritten.

## Grounding and scope

Issue140's club CPU recording attributes11.201% of main-thread samples to publication observe, with prune nested inside; approximately5.76ms per associated presentation is a sampled attribution, not an already achieved saving. Main scheduler running is98.767%. Geometry rebuilding and markVisible totals include other work and are not wholly removable. GPU metrics exist in the recording but command in-flight envelopes do not establish hardware occupancy or a hard GPU FPS ceiling.

1. Indexed long observer lists, retaining order, call-driven expired-owner cleanup and allocation exception guarantees. Supplied prototype needed corrections at the32-entry duplicate boundary and under duplicate-heavy expiry.
2. Contiguous pointer identity sets for world/shadow capture leases, preserving first-insertion order and immediate rollback.
3. Bounded immediate UI/name buffer reuse only after frame, actual command completion and CPU-write authority checks. No generic resource lifetime weakening.
4. Call-local avatar policy factoring; dynamic settings, mute/friend changes, control avatars and RLVa forbid an indiscriminate per-frame cache.
5. Two bounded FIFO shadow jobs using existing task/context owners. Preserve ordered settlement, cancellation, query-camera drains, publication and CPU timing attribution. DefaultOFF,1024 batch threshold and existing budgets remain.

No Step C quality/filter rewrite, unretained commands or reduced memory tracking. One combined ordinary full suite and focused native correctness qualification precede the owner build. One combined club before/after recording is planned, not yet run.

## Progress and evidence

- M1 Max arm64/macOS27.2.1/Xcode27.2; canonical doctor passes. Pinned submodules initialized. Private evidence root: `/Users/dekstroza/.codex/private/alchemy/issue-141-club-cpu-20261217`.
- 8154cd3d49: contiguous pointer sets; standalone Release and ASan/UBSan tests pass, including randomized differential/rollback and move/reuse.
- 7dda2acdff: corrected observer index. Release and ASan/UBSan14cases/245assertions pass. Private fault matrix41insertion+34transition points and400000operation differential pass. Synthetic timing is not a viewer result.
- 269ea21a75 integrates the two-slot FIFO. 18b4b5131a/3475b04fd1 integrate call-local avatar factoring and canonical wiring. 987420330e/3074638c8f integrate bounded immediate stores and the reviewed detach/accounting-mode corrections. Read-only independent reviews found no remaining concrete blockers.

Prior139 full-suite failure remains retained:819pass/12baseline-classified failures/1skip. Those results are not a pass and are not new141 evidence. See139 ledger and private full-suite triage. No viewer is running during implementation.

## Combined qualification — 70141

Final application/test source: `f6ed08cc9432800dac4cfda619fa854fa050d9bf`.
Version26.4.0.70141, channel Alchemy Club CPU Review, canonical tests mode/Release,
build tree `build-Darwin-ninja-os-arm64-issue141`. Both canonical configure/build
commands pass on the local M1 Max; no copied CMake cache/object files. Inputs use
the shared provenance-checked pinned OpenHTJ2K/template bootstrap.

Canonical command environment uses the main checkout venv/bin, /opt/homebrew/bin
and system tools; `AL_METAL_MODE=tests`, `AL_METAL_BUILD_DIR=build-Darwin-ninja-os-arm64-issue141`,
`AL_METAL_DEPS_DIR=/Users/dekstroza/Programming/AI/Secondlife/Alchemy/.cache/alchemy-deps`,
`AL_METAL_CHANNEL='Alchemy Club CPU Review'`, `AL_METAL_JOBS=6`.
Commands: `tools/metal/build.sh configure`; `tools/metal/build.sh build`;
`tools/metal/build.sh test --parallel 1 -R <14 affected source-file filters>`
with MTL_DEBUG_LAYER=1 and MTL_SHADER_VALIDATION=1; then
`tools/metal/build.sh test --parallel 2 --output-junit <private full-suite.xml>`.
Exact filters/arguments/exits/durations are retained in private qualification-results.json.

All14 focused CPU/native suites pass in14.57s: observer lists, pointer identities,
avatar policy, CPU shadow accounting, resource planning CPU/native, shadow capture,
preparation/publication/context/task, immediate/ordinary vertex publication and
buffer storage. New same-group two-slot native cases run; native pixel/query,
completion/cancellation and delayed-reader checks pass. These fixtures do not
establish full-scene HDR parity or club performance.

Full ordinary suite:869 registered,34 manual/combined_pending excluded,835 run:
**822 passed,12 failed,1 CoreAudio skip**, exit8. The12 failing entry names match
the retained139 baseline; full assertions/signature comparison is retained
privately. The run is not green and baseline failures are not waived.
`python3 tools/metal/validate_harness.py`, `python3 tools/metal/audit_gl.py --mode strict`
and `git diff --check` pass. Tools/production Python were not changed.

## Review corrections and failed controls

Observer prototype duplicate-at32 allocation and duplicate-heavy weak expiry were
corrected before integration. Immediate prototype reuse incorrectly admitted
accounting_only mode, whose allocation views do not prove command uses; pooling
now requires enabled tracking. Detach must preserve unresolved raw frame pointers:
old-epoch entries remain charged under the16MiB/2048 bounds until independently
safe, then retire rather than reuse. Oversized requests retain exact-size allocation.
The unused reuse statistic was removed; no additional hot-path timing/logging was added.

First integrated70140 built and passed13/14 focused suites. A new fixture's last
assertion expected a112-byte COW replacement to return from a256-byte size class.
Test-onlyf6ed08cc94 separates that subcase onto a fresh immediate producer, retaining
both no-early-reuse and exact-identity-after-completion assertions. The native copy,
CPU lease and publication checks remain. Independent review confirms this is a
setup correction; production logic is unchanged. The failed70140 logs/XML and
initial static-app receipts are retained separately, not overwritten as passing.

## App identity

App: `build-Darwin-ninja-os-arm64-issue141/newview/Release/Alchemy Club CPU Review.app`.
Executable SHA256 `3eec995d8bada23678b44b3bc6f516ac94bc428ee58465d422d7dc1599fc1038`;
ARM64 UUID `1C837C70-FE6B-3927-9AED-1C48080A8806`.
Built/test/app built-in metallibs all equal
`6248df7251016bcb1670f8e6d0f44280040c207166d5f0f965e8d33fecb39c1a`,
identical to retained70130. No shader code/math changes.
`tools/metal/verify_app.sh <app>` passes346 ARM64 slices;
`codesign --verify --deep --strict <app>` passes (ad-hoc, no notarization claim).
`tools/metal/verify_release.py <app> --source-sha f6ed08cc9432800dac4cfda619fa854fa050d9bf
--tag 26.4.0.70141-alpha1 --openht-receipt <pinned receipt> --output <private JSON>`
passes source, owned imports, compiled feature and sole OpenHTJ2K checks. The alpha
tag is a static verifier argument only: no tag/release was created or published.
No separate dSYM was produced in the Release output; executable UUID is recorded.

## Planned owner comparison (subsequently executed below)

Original plan: one grouped comparison: retained70130/overlapOFF versus
70141/overlapON, same club view/settings and one30-second Overview recording per
arm. Keep interpolation/probe walkOFF and the owner's actual effective settings
matched. Owner handles login/view; do not move avatar or reset their environment.
Before launch, verify exact executable and actual OpenHTJ2K startup identity and
start byte-zero log review through Quit. No viewer has been launched for141 yet.

Private measurement-plan/PLAN.md pins both apps and bounded collection. Its private
collector copy corrects only the native metric-name fmt lookup; numeric units,
PID/ref handling and historical failed receipts are preserved. Offline extraction
is tested, new recording is not. GPU in-flight envelopes remain distinct from
hardware occupancy. No live FPS/CPU saving or owner acceptance is claimed.

Three completed141 helper worktrees were removed after integration; their branches
and commits remain. Root candidate and old70130 remain. Local only; issue141 stays
open pending owner review. No code push/PR/merge/release is authorized.

## Paired club recording — 17 December2026

The owner prepared both normal-profile club sessions. Baseline70130/PID69659
captured20:57:04.723Z; candidate70141/PID71183 captured21:15:13.638Z, each with
one30-second external Game Performance Overview recording. Both save/export/
coverage checks pass: CPU spans30.572/30.514s; native GPU spans29.995/30.379s;
maximum GPU start gaps about1.02s. Both exact executables and actual startup
OpenHTJ2K pixel-decoder receipts match their source-pinned identities. The
private name-only fmt-normalized collector successfully qualified both exports.

Actual controls match Spatial75/EDR/High2/AA3/VSync1 and1728x1084logical root.
The intended change is overlapOFF→ON, with the other four CPU changes in70141.
Interpolation/probe walk are OFF during both traces. Candidate session XML alone
did not set Global overlap; an explicit existing LLViewerControl set/get confirms
true before owner login/capture. This control is nonpersistent/defaultOFF in source.

Complete-period native bucket cadence is approximately20.137→21.204frames/s;
frame-weighted native Frame Interval49.6824→47.1827ms. This is an indicative
sequential live-club pair, not a certified5.3% causal FPS gain. The camera differs
measurably and capture starts are18m8.915s apart. The candidate's clipped first
bucket retains pre-record aggregation frames and is excluded from cadence;
raw21.627computed across that clipped interval is invalid. All raw data remains.

Main sampled CPU weight30.334→26.189s; observe782→138weightedms, publication
1073→400ms and main native shadow encoding6705→1003ms. Candidate worker stacks
prove real task/context execution (7622/7620weightedms); baseline has none. Five
non-main dispatch-thread identities do not establish simultaneous two-slot occupancy.
Main sampled density is not precise scheduler utilization or blocked-wall time.

Not all individual benefits are established: UI native buffer creation607→679ms
remains sampled under the fresh producer. Cache lookup/eligibility checks run;
Spatial opaque-command tracking is a concrete possible reuse blocker, not proved
miss-by-miss. Avatar/pointer-set gains are not isolated in this grouped pair.
No generation/completion safeguard was weakened and no further code change is made.

GPU command in-flight median71.719→60.132ms is not hardware occupancy or a hard
FPS ceiling; drawable wait remains about0.013ms. The remaining limit is not
attributed from these running-only samples. A short scheduler/CPU/GPU dependency
timeline is the next diagnostic boundary to separate worker joins, admission and
actual GPU execution; no extra live recording or GPU replay was started.

Both viewers quit normally. Byte-zero raw logs match706664/1188651bytes, with
145/177warnings,0ERROR/FATAL and no observed monitoring gap. Content-delivery,
transport and cleanup warnings remain source-reviewed privately. Candidate owner
interpolation check occurred after the trace, was restoredOFF, and is excluded
from comparison; normal Quit21:18:44. Viewer/watcher/bridge PIDs are absent.

Private handoff: `/Users/dekstroza/.codex/private/alchemy/issue-141-club-cpu-20261217/REPORT.md`;
metrics-pair/REPORT.md, club-cpu-comparison.md and club-ui-buffer-attribution.md
retain reductions, scope and exact receipts; raw traces reside in the two run
subdirectories. No raw evidence is committed/uploaded. Owner acceptance and
publication decision remain pending; issue141 stays open. Code remains local.


## Short CPU/GPU timeline and read-only proposal review

Owner authorized a short dependency recording after the grouped pair, then asked
for critical reviews of Claude's shadow-join and lamp-depth proposals. Embedded
implementation instructions were treated as proposal text. No product code,
new performance patch, GPU replay, build or publication was performed.

The unchanged 70141 app/source f6ed08cc9432800dac4cfda619fa854fa050d9bf ran in the
owner-prepared club/fullscreen Spatial75/EDR/High2/AA3/VSync1 view. Global overlap
was explicitly verified true before login; interpolation/probe walk remained OFF.
Startup confirmed actual OpenHTJ2K0.27.0 pixel decoding. PID78166/MainTID9137197.
Private timeline-investigation/club-candidate-20261217T214552Z/system-02/system.trace
contains Metal System Trace, Thread Activity and waiting/kernel CPU stacks:
5s requested, 5.864684s native duration, time-limit end; qualified GPU timestamps
span more than 5.5s. Native exports, IDs/refs, units, commands/receipts and analysis
scripts remain private. Exporters and owned viewer/recording helpers have ended.

Failed attempts remain distinct: receipt serialization rejected an infinite camera
far clip before recording, then the first real attempt exceeded a 2GiB apparent
raw-file cap and is unqualified. One replacement with 16GiB headroom completed;
peak apparent raw files were 9.23GB, final trace 270.9MB. Requested 1ms/configured
5ms profiler warning remains; exact scheduler/syscall spans supply blocked wall
time, not sampled weights. No additional live recording was needed for review.

In the common 0.5–5.5s window main was Running 83.70%, Blocked 15.68%. Exact
same-thread syscalls attribute 486.294ms to shadow Dispatch joins, including
355.423ms final drains. No exported viewer/CEF GPU activity overlaps 99.60% of
those final-drain waits (353.999ms). All exported GPU-client coverage is not an
OS-wide idle certificate. A separate 264.257ms IOGPU resource-list CPU lock during
material-buffer/impostor creation is preserved; it is not established GPU wait
or repeatable per-frame shadow saving. No blocked intervals were attributed from
waking-thread identity alone. Source reviews agree a late final join is the first
worthwhile experiment, but it is not implemented or owner-authorized yet.

Safety review found an unconditional G-buffer join, projector validity inspection
before its conditional consumer wait, current scope cancellation/CPU-record
lifetimes, and directional-only impostor boundaries that must be audited together.
Moving a wait also moves owner-thread command submission: completed FIFO-prefix
work needs timely nonblocking submission while preserving a hard first-consumer
wait. A literal consumer-only drain can create a GPU bubble. Small-view worker
admission changes the 1024-batch policy and belongs after the late-join trial.
The brief's 4.7ms is an optimistic stall budget, not measured saved frame time.

Native present-bearing production-UI CPU submission periods reproduce the peer's
39.155ms viewer GPU execution/60.514ms instrumented period and overlapping costs:
lighting fragment13.012ms, shadow vertex8.619ms, haze4.553ms, exposure2.296ms.
These are not ordinary-play FPS or additive pass totals. GPU Maximum state covers
98.69% of represented state time, with 0.767s of the five-second window missing
state representation. Around 25.5FPS is a conditional same-workload GPU service
budget, not a fixed ceiling or a promise of late-join results.

The lamp-depth proposal is grounded: conservative far-side sphere rejection can
skip zero-contribution fragments, retaining legacy shine outside projector cones.
Production needs a certificate for actual projection/depth/reconstruction-W clamp,
conservative rounding, loaded depth attachment and restored state; unsupported
routes fall back. Class1 stored color/depth equality is required. Historical
ALDepthBounds code/removal is confirmed, but actual old Apple GL extension use and
savings were not measured. The separate shadowless shader is Class2 because of
compiler rounding; same-exposure display/HDR gates and exact coverage/depth remain.
Reported isolated replay 4.18→1.91ms is promising, not independently reproduced
or a live full-chain gain. Supplied scripts lack raw input/output/timing receipts;
synthetic cookies and query-mode differences limit inference. Exposure-only
exclusive GPU time is not a strict removal bound; no new live benefit justifies
reopening the previously discarded coarse meter. Probe-list declines alone do
not establish a defect.

Viewer normal Quit21:55:11 is proved by Goodbye/status stopped and process absence.
Complete 918242-byte log equals the byte-zero watcher copy; 170WARN/0ERROR/FATAL,
92 admission observations with failed/canceled/width-denials0. Content delivery,
HTTP500 invitation and cleanup warnings remain reviewed/unresolved. Watcher ended
with process_identity_unavailable rather than normal_quit_observed; that anomaly
is recorded separately and no log bytes are lost. No viewer is left running.

Detailed private report:
`/Users/dekstroza/.codex/private/alchemy/issue-141-club-cpu-20261217/timeline-investigation/REPORT.md`.
Adjacent source reviews and system-02 CPU/GPU/syscall reductions retain all
commands, exact joins, limitations and failed attempts. Read-only proposals do
not grant implementation approval. Current CPU candidate stays local; owner
acceptance, push, PR, merge and release remain pending.

Documentation handoff validation: `python3 tools/metal/validate_harness.py` passes
(51 required files); `git diff --check` passes. No rebuild or GPU test was run
for this read-only source/timeline review; the retained product source is unchanged.


## Authorized combined follow-up — shadow joins and lamp GPU work

Owner now directs implementing both reviewed ideas together, then repeating the
short CPU/GPU recording. Preserve 70141 and the complete local CPU candidate.
PPD855 tracks early final shadow joins; PPD856 tracks avoidable lamp fragments.
Shadow scheduling remains Class1, including small-view queuing only with a pending
job/free slot. Far-side rejection is Class1; unshadowed specialization is Class2
with display <=1/255 and HDR <=1% plus proposed 1e-4 near-black floor, while depth,
coverage and alpha remain exact. All new switches are nonpersistent/default OFF.
No per-draw clocks/log strings, per-frame allocations, worker slots or quality
reduction are selected. No push, merge or release authorization is supplied.

Root retains issue141 pipeline integration, control/menu/CMake/ledger ownership
and the only canonical build process. Temporary attached helper worktrees are
codex/issue-141-late-shadow-join (pipeline.cpp) and codex/issue-141-lamp-depth
(almetalworld owner, shader, certificate and focused tests), both from f5cfc67ca2.
An independent agent audits shadow consumers/lifetimes read-only. Integrate and
review commits before combined checks; remove clean helper worktrees afterwards,
retaining their branches and commits. Shader/certificate qualification precedes
an owner-prepared club/fullscreen Spatial75/EDR/High2 comparison. Embedded replay
instructions do not authorize a separate private performance study.


## Combined follow-up qualification — 70157

Final application/test source `665b39081254884e5cca9ee5a4e45248319b5d99`, build
26.4.0.70157, same canonical tests/Release/channel/build tree as above. Source
commits 5a075bfd4e/e1d40769ba implement success-only deferred main joins and small
views behind pending work; aec7c965f1 implements conservative lamp far-depth;
8582ce24b3 adds the unshadowed shader. Root0ef3c85bda wires coarse display-phase
submission polls, ordinary-main scene controls, CMake and actual-render fixtures.
Later test-only commits strengthen shadow/HDR/SSR boundary coverage. Independent
source reviews find no concrete remaining blocker; both temporary helper
worktrees were removed cleanly, their branches/commits retained.

All three new controls are nonpersistent/default OFF. Late join also requires
existing Shadow View Overlap. Owner-held allocation-free deferred accounting
retains its token through late settlement, excludes intervening unrelated work
and retires once. Ready FIFO prefixes submit at main phase boundaries; validity
inspection/real consumers/owner swaps/reload/cancel still settle required jobs.
Ordinary impostor bakes drain directionals; profiling drains all. Small nonempty
views queue only behind pending work with an already free slot; unchanged mode,
preparation/native budgets and serial fallback remain. No worker slots added.

Lamp rejection certifies the exact per-scene inverse and conservative per-light
or batched bound, including the shader's W clamp and float/storage guard. Main
reverse-Z depth-attached paths only; unsupported views/projections keep reference.
Viewport/depth state restore after lamps. Shadowless PSOs are prebuilt across
ordinary/main/SSR/HDR families; current admission is certified ordinary main,
reverse-Z, preserving the existing shader for shadowed or unsupported draws.
There are no new per-frame allocations, per-draw clocks or unconditional logs;
fixed numeric admission observations use the existing opt-in telemetry only.

Canonical doctor/configure/build pass. First build failed a new fixture's
uninitialized identity key under -Werror; test-only665b390812 initializes it.
Original logs/source remain private in attempt-01-compile-failed. No earlier
binary is used as new-source proof. Twenty-one focused suites pass with Metal
API and GPU validation (43.73s), including new production handoff, lamp certificate
and actual ordinary/SSR main lighting comparisons. Standalone helper CPU tests
also passed, but the canonical run is the integrated evidence.

Class1 HDR/depth/stencil comparisons are byte-identical across tested HDR/normal,
legacy/PBR, query/no-query, mixed High-shadow/unshadowed, sky, eye/behind-eye,
radius-adjacent, finite-far, W-clamp and point-batch cases. A following ordinary
projector draw proves point-lamp state restoration. Actual StageTiming pipeline
entries witness SSR tile and both projector executables. Class2 comparison has
96 HDR cases and 576 fixed-exposure SDR/EDR display rows: changed-pixel maximum0,
HDR maximum0 and display-step maximum0 on this fixture, not a universal exactness
claim. Existing Class2 tolerance remains display<=1/255, HDR<=1%+1e-4 with exact
alpha/depth/stencil. Broader owner-scene comparison/heat-map/motion acceptance
remains pending. Initial JUnit output clips at1024bytes; complete full-suite raw
CTest output supplies these metrics without a new GPU/performance rerun.

Full ordinary suite:872 registered,34 manual/combined excluded,838 selected:
825 pass/12 fail/1 CoreAudio skip, exit8. Twelve failure names and all117 failed
assertion signatures exactly match retained70141 standard-suite evidence; no new
failure is observed. This is not a green full suite or waiver of baseline defects.
Harness51 files, strict source3678 files/0blocking, and diff checks pass. No Python
production tools changed. No private performance replay/rounds were run.

App ARM64/source/OpenHTJ2K/static imports and ad-hoc deep signature checks pass.
Executable SHA256 `a81d5c73864680119fd8ee5d685399217a410b0c7de3ae86ba52cd77d3b6ef0d`,
ARM64 UUID `5C33CBA4-62A0-339B-8492-BCB2250AB451`. Built/test/app metallib SHA256
`53aeb9514a6f02fa94317863b20a246aa9d7c97f521fc163b14a46fe1f789d76` matches. No
separate dSYM or notarization claim. Exact70141 app is preserved by APFS clone
under private followup-shadow-lamps/retained-70141 before rebuilding the bundle.

New run starts22:49:18UTC, PID11584/watcher11585, normal profile with remembered
login (no credential/camera/environment action). Runtime startup proves actual
OpenHTJ2K0.27.0 pixel decoder; independent lsof proves viewer owns the watched log.
Explicit Global set/get confirms overlap/latejoin/depth-reject/shadowless ON and
interpolation/probe-walk OFF before the selected recording. Persist0 source
controls remain default OFF. Watcher captures from byte zero continuously and
stays live. Startup/caps/inventory/content/HTTP warnings are source-reviewed and
retained; no ERROR/FATAL or shadow encode failure observed at the checkpoint.
Live failure/cancellation/width-denial counters remain0. Runtime lamp certificate
admission counts have not been independently observed in this external-only run;
actual shader selection is qualified by the native fixture, not inferred from
menu state. New live recording, owner acceptance and performance remain pending.

Private evidence/protocol/receipts:
`/Users/dekstroza/.codex/private/alchemy/issue-141-club-cpu-20261217/followup-shadow-lamps/`.
Next: owner signals settled same club/fullscreen Spatial75/EDR/High2 view; capture
one bounded5s Metal System Trace+Thread Activity with exact scheduler/kernel
stacks and GPU execution, then qualify/export/reduce beside the prior trace.
No Frame Profiles during timing (they disable overlap). No code push/PR/merge or
release; branch remains local and PPD855/856 await owner evidence.


## Combined70157 club timeline — completed

Owner signals settled club view; one5s Metal System Trace+Thread Activity capture
completes at22:52:53–22:52:59UTC, native TOC5.958084s/time-limit end. Finalization
107.5s stays within120s. Final trace284815396B, peak apparent native raw8.585GB;
all bounded exports pass (120s/1GiB, small state32MiB). MainTID9255688 covers
0..5.958083868s without scheduler gaps/overlaps; GPU10298targetActive rows span
0.375089291..5.923852958s. Independent2064/2065command joins and10293zero-error
native latency matches validate units/endpoints; one left-edge command stays
unmatched. CEF/unknown rows are retained separately, not silently app-owned.

Common0.5–5.5s exact wall: main Running4.378708s/87.57%, Blocked580.005ms, versus
4.185074s/83.70% and783.974ms before. Shadow joins486.294→275.772ms; final-invocation
355.423→0. All89 remaining joins are endCapture serial/fallback drains; exact view
admission/decline reason is not established by call stacks. Shadow-join time with
no exported viewer/CEF GPU execution412.680→113.730ms. Main Running with no viewer
GPU work remains1.471s, larger than residual join starvation. CPU preparation,
especially shadow culling/sorting/packet capture, is the next grounded boundary.

Do not label all waiting as shadows: one261.673ms IOGPU removeResourceFromList
CPU lock occurs during particle vertex-buffer deallocation/rebuild, and19.206ms
uses an application resource-planning mutex. The earlier capture had one264ms
resource-list add CPU lock. These isolated instrumented spikes do not prove
steady per-frame savings or GPU-completion waiting. Exact same-TID syscall spans
attribute all steady Blocked wall; full-tail unmatched time remains unknown.

The selected waiting/kernel profile has948 main Running-tagged stack snapshots,
879 on scheduler Interrupted profiling boundaries and69 on Running. Counts locate
on-core contexts, not duration or busy-time shares; shadow contexts385 include
sorting140/capture134/endCapture100/other11. Nonuniform sample weights, neighboring
samples and waker identity are not substituted for blocked-wall attribution.

Native present-bearing CPU submission cohort93periods/5.240601s gives56.351ms
mean versus60.514ms earlier; this is instrumented production cadence, not display
FPS, ordinary-play performance or input latency. GPU union39.155→35.187ms/period,
lighting fragment13.012→11.027ms, shadow vertex8.619→8.807ms, haze4.553→4.224ms,
exposure2.296→2.282ms; engine unions overlap. Changes are encouraging, not causal
A/B proof: common settings/projection match, camera differs0.739m/3.505degrees,
and a live crowd is observed about an hour later. No new same-login OFF/ON/OFF
or live per-lamp PSO/depth admission witness was taken. Native fixture selection
proof remains distinct from this timeline's requested Global controls.

GPU Active union62.595% and Maximum state98.6994% of represented state time do
not establish whole-device occupancy/MHz;0.666s has no represented pstate. GPU
budget reciprocity is conditional, not a fixed FPS ceiling. No exposure or further
rendering change is selected from these observations. Next optional diagnostic
is existing per-view shadow admission evidence and source attribution of the
remaining preparation, not more workers or guessed quality reductions.

Normal viewer Quit22:57:15; viewer/watcher/owned exporters absent. Complete
935816-byte log equals byte-zero watcher copy,235WARN/0ERROR/FATAL;87admission
rows have failed/canceled/width-denials0. Content/HTTP/cleanup warnings stay
reviewed/unresolved. Watcher end_reason=process_absent is distinct from actual
Goodbye/statusstopped. Initial offline unknown-PID/parser and analysis schema/
syntax errors remain private; native capture was not repeated for them.

Completed private report for another reviewer:
`/Users/dekstroza/.codex/private/alchemy/issue-141-club-cpu-20261217/followup-shadow-lamps/REPORT.md`.
Raw run/system-01 contains separate CPU/GPU reports, exact syscall/command joins,
cohorts, scripts and bounded export receipts. Both proposals are implemented and
measured locally. Owner visual acceptance and publication remain pending; new
controls stay default OFF. No push, PR, merge or release occurred.


## Authorized remaining shadow preparation / serial path work

Owner directs tackling the remaining CPU shadow preparation and serial fallbacks,
then another grouped recording, and requests70157 for a separate quick test.
Quick run starts23:10:06UTC, PID18709/watcher18710, source665b390812, exact qualified
app; continuous byte-zero log review and actual OpenHTJ2K0.27.0 startup confirmed.
No capture/GPU tests or agent camera/environment action during this owner test.
Controls are under owner control (read-only snapshot includes interpolation and
probe walkON); an initial overlap set/get raced an unknown override, so further
writes stopped. Do not treat this quick session as a matched CPU comparison or
reset the owner's settings. Wait for owner to finish/close before native checks.

Reuse141/PPD855 and the full local candidate at a27b5ea842. Exclusive temporary
helper branches/worktrees: issue-141-shadow-serial owns pipeline serial encode /
lazy temporal cameras / opt-in admission evidence and native shadow-task tests;
issue-141-shadow-camera owns bridge camera work and source-extracted semantic
fixture; issue-141-source-lookup owns only private working-set table/owner compares
and tests. Root owns integration, CMake/build and subsequent direct batch output
construction after the first pipeline writer hands off. No concurrent pipeline
writers; no new worker slots, weakened budgets, visibility/quality change or
per-frame cache. All are Class1 CPU work/order changes; shader math stays70157.

Source confirms serial renderSpotShadow can encode into its already-owned open
batch without submission. Its FIFO dependency is before commit, so delaying only
that join can overlap serial CPU encoding. The exact existing denial/map reason
still needs actual per-view evidence; previous call stacks do not provide it.
New numeric fields/row use the existing bounded CPU diagnostic stream only when
explicitly enabled, with no per-draw clocks or unconditional formatted logs.

Other bounded work removals: unused transformed bridge cameras in non-WORLD views;
lazy allocation-free temporal guard cameras; direct construction of final small-
family shadow batches; private identity lookup flat table and direct weak/shared
owner comparison. Do not suppress per-view culling, LRU touches, dirty geometry
rebuilds or publication pins: source/producer/lease semantics require those.
No saving is promised from sample counts. One combined canonical qualification
and owner-prepared recording follows; no private performance benchmark rounds,
push/PR/merge/release or new capture is authorized before the owner-ready boundary.


Working-set validation also reproduces pre-existing PPD857 under an injected
allocation failure and an exact same-owner/same-serial reentrant rescue during
clear. Preserve source/failed receipt in private source-lookup/; the flat lookup
work does not repair it. Normal/current owner, owner-alias/ABA and newer-publication
reentrant cases remain required passing tests. This is not a new viewer symptom
or a waiver/closure of that fault corner.

## Owner promotion decision — 17 December2026

After the70157 quick test, the owner explicitly requests main merge, GitHub push
and release of the five performance experiments/fixes. This promotes the tested
70157 stack: existing Certified Probe Walk (already main), Shadow View Overlap,
Late Shadow Join, Lamp Depth Rejection and Unshadowed Projector Shader, with their
current switches/defaults and the measured CPU foundation. Native application,
shader, test and tool source is exactly665b390812; only retained documentation and
acceptance state differ. Owner approval is scoped to this tested stack, not a
claim of whole-product release qualification or causal FPS improvement.

Newer unbuilt CPU preparation work is preserved separately and tracked by
[Issue142](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/142). It is not in
this promotion. Preparation branches/local source remain intact for continuation.
The canonical21 focused/API/GPU and app gates pass; the full838run's12baseline
failures/1skip remain explicit. No raw captures/private evidence are uploaded.
Owner separately authorizes public release dispatch after the expected-head main
merge; actual remote PR/run receipts must be recorded before claiming completion.
