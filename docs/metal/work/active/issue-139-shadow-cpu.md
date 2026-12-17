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

Step B is deferred until that run completes. Existing shadow overlap is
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

Pure accounting normal and ASan/UBSan checks pass6cases/134assertions. New actual
shadow-task gate/CPU/query/pixel/retirement checks are prepared for execution in
the canonical combined build. No Step C, filter, job regrouping or scheduling
change is included. Review build/focused native checks and owner busy-club
OFF/ON/OFF remain pending; there is no139live performance claim.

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
presented/whole-frame measures for the club comparison, keeping camera/settings
and scene settled across OFF/ON/OFF. No performance conclusion from the control
value alone. A diagnostic launcher and source-pinned local app will be prepared.
