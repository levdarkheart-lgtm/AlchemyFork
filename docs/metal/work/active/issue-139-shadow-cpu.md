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

Pending: focused tests, committed Step A identity, full canonical build/suite,
Step B implementation and focused checks, identifiable local owner review app.
No club or Home runtime result is claimed for139.
