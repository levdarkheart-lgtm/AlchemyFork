# Issue139 — resource-use bookkeeping and shadow CPU observations

Owner selects Steps A then B from the supplied shadow CPU brief, 17 December
2026. Start from origin/mainb7dfca2d53 (owner-approved probe PR138); branch
`codex/issue-139-shadow-cpu`. Code commits remain local. No shadow branch push,
PR, merge, release, quality change or Step C is authorized.

## Grounding and scope

The supplied resource-plan files match current accepted source. The hash lookup
and first-use node allocation are real native CPU bookkeeping work. Supplied
traces attribute3.3–3.6ms/frame to useLocked and4.7–5.2ms to all resource-use
recording; those traced workloads include instrumentation overhead. Removing all
useLocked cost would be an upper bound, not an achievable prediction. The supplied
serial-view replay predicts about1.5ms main-thread saving, not measured live FPS.
A CPU improvement need not improve GPU-bound Home FPS.

Step A is Class1 CPU bookkeeping only: preserve validation, native resource use,
generation/read epochs, cancellation, command admission and completion leases.
The reviewed patch changes only the resource-plan owners. Uses become append-only
vector records with a mutex-protected last-command/generation/index hint and a
lazy hash fallback for interleaved open commands. Root adaptation also retires
the fallback index outside the lock and updates obsolete comments. Focused tests
cover interleaving, vector growth, generation changes and terminal lease behavior.
Root owns production h/cpp; a separate helper owns only the focused CPU test file.

The bench submits each view before the next, so its hot result does not qualify
fallback-heavy concurrent uncommitted commands. The first execution gate is the
complete ordinary canonical suite (manual/combined_pending remain explicit
separate populations), plus affected native and focused correctness checks.
No performance estimate is acceptance evidence.

Step B followed completion and triage of that run. Existing shadow overlap is
nonpersistent/defaultOFF and requires1024 final native batches. Do not lower the
gate or regroup projector jobs. Real FrameProfile/StageTimingWindow and shadow
readback diagnostics force serial execution; the live OFF/ON/OFF comparison must
use CPU-only observations that leave overlap eligible. Fixed per-view counters
must distinguish the shared sun union cull, per-cascade bucket/sort, per-projector
cull/sort, capture/admission, worker encoding and main join/settlement. Retained
projector hits skip capture/encoding, contrary to the brief's blanket redraw claim.
All worker input/command ownership and owner-side publication/settlement remain.
No per-draw clocks or formatted hot-path strings; observations opt in explicitly.

## Identity and evidence

Private snapshot/evidence root:
`.codex/private/alchemy/issue-139-shadow-cpu-20261217` in the owner's home.
Original brief, patch, bench stream and code are hashed before application.
The external report lives in the separate Claude AlchemyFork checkout; it is not
present under the native main checkout's reports directory. The source delta was
reviewed against native main rather than assuming that report checkout is main.

Doctor passes on Apple M1 Max/64GB/nativeARM64; existing Swift deprecated property
warnings are retained. Own canonical build tree:
`build-Darwin-ninja-os-arm64-issue139`, tests mode/Release, channel
Alchemy Shadow CPU Review, provenance-checked shared decoder/template inputs.
No build cache or objects are copied from another source worktree.

## Step A results

Commit a2bad50f4499a7a5531f5086480c30f117d1a1b1 builds native macOS ARM64
review70128. Focused CPU and ASan/UBSan each pass15cases/1546assertions. Physical
resource-plan tests pass16cases/2997assertions with Metal API/GPU validation.
Strict source audit passes3673files/0blocking; canonical Python tooling passes
289tests with1skip. An initial system-Python invocation lacked yaml; its failed
environment receipt is retained separately from the successful canonical venv run.

The full standard suite ran832 of866registered tests:819passed,12failed and
1CoreAudio skip, exit8. Exactly34manual/combined_pending entries were excluded by
the documented wrapper; they are not claimed passing. All eight native failure
signatures reproduce exactly on the clean pre-A build (115matched failed
assertions, no unmatched). Sky-layer and SIMD failures also reproduce before A.
Baking/quiet-controller empty-filter registrations are byte-identical by source
comparison; their baseline executables were absent, so those two were not rerun.

Three native failures initially reject missing validation environment. Repeating
with the required flags runs the actual cases: pressure has3zero-presented-time
assertions, surface has1callback timeout and Spatial HDR has2640precision
assertions. All2644 reproduce exactly on pre-A with the same flags. Resource
owner tests pass in that same envelope. PPD610/800/847/848 retain independent
quality/fixture debt. The full suite remains failed; no gate is relabeled green,
no assertion relaxed, no unrelated rendering or fixture repair included.

## Step B implementation

Existing overlap defaultsOFF/nonpersistent and1024final-native-batch threshold
are unchanged. A Develop → Rendering checkbox exposes that existing control.
CPU observations activate only with the existing explicit diagnostic telemetry
sink, not routine warning diagnostics, shadow readback or Frame Profile.

Four fixed accounting slots hold six views each with monotonically unique tokens.
There are no accounting allocations, clocks, logs or resource leases. A pending
worker carries its original token/map; final joins update that view, not current
scratch. Nested/same-address reuse cannot overwrite an unflushed record. Normal
finish and canceled early exits join before once-only flush. Capacity/drop counters
make missing diagnostic invocations visible. Default-disabled paths read no new
clocks and allocate no new objects. Existing optional jobs grow slightly with new
numeric fields, and their actual sizeof(Job) remains charged to the CPU budget.

Coarse main cull/capture/serial-encode/finalize stages record wall and checked
CLOCK_THREAD_CPUTIME_ID durations only when opted in. Worker encode CPU and pure
join wall/CPU return via Outcome; existing encode wall reads are reused. Unknown
CPU-clock reads stay invalid, not measured0. The union sun cull is recorded once.
Projector cull includes key/needsDraw work, with retained hits explicit; all-far
clears, unbuilt, serial, worker, failed and canceled states remain distinct.
Capture stops before endMetalSpotShadowCapture joins a previous worker. Owner
finalization excludes measured serial encode or pure join; invocation owner time
excludes subsequent telemetry emission, which whole-frame timing must include.

Pure accounting normal and ASan/UBSan checks pass6cases/134assertions. The final
canonical build70130/source eb904dc62feea90b43761988c1655aaab4ced921 passes all six
focused suites with Metal API/GPU validation:41cases/15855assertions across CPU
accounting, resource-plan native, shadow capture, encoding context, task and world
diagnostics. The initial new task fixture reused an existing diagnostic filename;
the writer correctly rejected it under O_EXCL. A test-only correction gives each
new session a unique file and exposes its error before the fatal assertion. The
failed receipt is retained; no production contract or assertion was relaxed.

Final app checks pass346ARM64 slices, exact built/test/app metallib equality,
source/OpenHTJ2K receipt and owned-import gates, deep strict ad-hoc signature,
51-file harness and strict source audit. The synthetic local alpha tag used by
verify_release is only a static verifier input; no tag or release was published.
Executable SHA256 is
dd97ba3e434d044aa23dea0f37e1d9b37bc128950e7b988facbf333ef53e344f;
metallib is6248df7251016bcb1670f8e6d0f44280040c207166d5f0f965e8d33fecb39c1a.
The app remains in build-Darwin-ninja-os-arm64-issue139/newview/Release; a private
Start Shadow CPU Review.command starts that exact hash with normal profile,
temporary overlap/interpolation/validation OFF controls and CPU-only recording.
It copies no credentials and starts the byte-zero watcher for its exact PID/log.
The two completed helper worktrees were removed after integration; their local
branches/commits remain. The root review worktree and accepted prior app remain.

### CPU metric schema

Every emitted row keeps the original FrameTag and its accounting token, so two
invocations in the same frame can be joined without relying on row adjacency.
Durations are nanoseconds. Views
0–3 are sun cascades;4–5 projectors. All data is fixed numeric, no private pointers.

- cpu_shadow_invocation: token, owner wall, owner CPU, union-cull wall,
  union-cull CPU, validity mask (owner bit0, union bit1), partial/canceled,
  captured overlap-request flag.
- cpu_shadow_accounting: begun, finished, flushed, capacity/duplicate/invalid-key/
  exhausted declines, token (cumulative per capture owner).
- cpu_shadow_view_counts: view, flags, final native batches, logical source batches,
  overlap denial, CPU-valid mask, partial/canceled, token.
- cpu_shadow_view_wall_ns / cpu_shadow_view_busy_ns: view, cull, capture, serial
  encode, worker encode, pure join wait, owner finalize, token.

Flags bits0–8: observed, retained, clear-only, serial, worker, encoded, submitted,
failed, canceled. CPU-valid bits0–5 follow the six duration fields. Denial0means
no denial recorded (inspect flags);1disabled,2borrowed/other view,3readback
instrumentation,4GPU-stage timing,5below1024,6worker decline,7budget,8native group,
9adoption,10unavailable context/packet. Only independently observed submission
sets submitted; borrowed parent work can be encoded but not submitted here.

Actual Frame Profile suppresses overlap. Use CPU-only telemetry and native
presented/whole-frame measures for the club comparison. No performance conclusion
comes from the control value alone.

## Owner-operated busy-club comparison, 17 December

Build70130 runs fullscreen3456x2168, Spatial75%, EDR, High2, interpolationOFF and
certified probe walkOFF. The owner selected one view and operated the overlap
checkbox. Three35-second arms contain528/584/576complete20-row main invocations;
one boundary crossing is excluded per arm. Every selected group is complete,
with no failed/canceled view or accounting decline. All arms contain Step A,
so this toggle comparison does not isolate its estimated resource-plan saving.

| Median (range), ms unless FPS | OFF1 | ON | OFF2 |
|---|---:|---:|---:|
| Main shadow owner wall |36.02 (25.36–54.41)|30.49 (24.22–41.44)|31.77 (19.96–56.65)|
| Main shadow owner CPU |35.94 (25.36–54.29)|24.58 (18.41–35.32)|31.70 (19.95–56.60)|
| Existing displayed FPS, sampled1Hz |15 (13–16)|17 (15–18)|16 (13–20)|

ON actually encodes/submits sun1 and both projectors on the worker in all584
retained invocations. The other views remain serial below the unchanged1024
native-batch gate. Against the closer OFF2 control, observed main CPU falls7.11ms
but owner wall only1.29ms. Worker encoding itself is not cheaper. The three
worker-CPU medians are2.00/3.87/2.48ms; pure join-wall medians1.35/1.95/2.50ms
consume only about0.007/0.007/0.006ms of main CPU. The final projector wait covers
nearly its whole encoding duration, limiting wall-time benefit. This is measured
CPU offload with a smaller elapsed-time benefit, not a firm FPS percentage claim.

Workloads drift despite the same view: sun1 native batches2062/1556/1515,
projector0=3830/3073/2838 and projector1=2652/2110/2071. ON processes more batches
than OFF2 in these views. Camera physical fields match exactly across OFF1/ON
and each arm start; OFF2 ends with a2.4mm translation and unchanged axes. Shared
union cull is unobserved, not measured0. Private JSON retains all six views' stage
median/ranges, validity, counts, flags and denials. FPS is the existing rounded
rolling native-presented display sampled1Hz, not an event-count estimate.

Private evidence is under issue-139-shadow-cpu-20261217/club-20261217T184120Z,
including comparison.md, shadow-cpu-summary-final.json, arms.json and review.md.
Telemetry footer declares322contention drops globally,0full/budget/I/O loss;
loss cannot be assigned per arm and complete groups do not prove zero lost whole
invocations. Sequence ordering/gaps are not verified loss counts. All184824
created/committed commands complete,0abandoned/pending at cutoff. Exact viewer
and watcher exited, normal Goodbye18:49:14. Startup-to-Quit raw review is byte
complete:289warnings,0ERROR/FATAL. Asset/material/texture/network and animation
failures, plus unresolved UI warning families, remain explicit in private review.

Overlap remains nonpersistent/defaultOFF. No Step C, filter, threshold, job
regrouping, shadow push/PR/merge/release is included. Step A's full-suite baseline
failures and the live workload/coverage limits above remain unresolved evidence.


## Owner publication acceptance — 17 December2026

The owner completes the combined70157 quick test and explicitly requests main
merge, GitHub push and release of its performance stack. This includes the139
resource bookkeeping/counters/overlap foundation qualified with141. Source is
pinned to665b390812; Step C and later untested CPU preparation are excluded.
[Issue141](issue-141-club-cpu.md) retains exact qualification and limits;
[Issue142](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/142) tracks later
shadow preparation. Defaults/reference/cancellation/completion contracts remain.
