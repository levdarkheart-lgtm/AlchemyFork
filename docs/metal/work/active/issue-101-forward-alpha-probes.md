# Issue #101 — High-shadow forward PBR alpha

The owner selected accepted main `5809c28c40a64d5541f2a596888d51a8e457d357`
and packaged build 69874 as the reference on 2026-12-09. The separate 69875
experiment is a completed negative result on local branch
`codex/issue-101-frame-delivery` at `655bd1211d`. Its captures and
implementation remain private. Capture-off timing supersedes the earlier
submission-starvation hypothesis.

## Measured target

The completed 69874 Xcode capture reports 254 allocated registers for the
29-draw high-shadow forward PBR alpha group and 4.47 ms of sampled cost
within a 42.58 ms full-frame replay. That shader aggregate and the
enclosing atmosphere encoder counters cover different scopes. Apple compiler
remarks for the harvested high-shadow binary show four spill sites and four
reload sites. The mixed atmosphere encoder reports 13.77% fragment occupancy,
33.88% fragment ALU limiter, 8.37% texture-read limiter, 17.05% texture-cache
misses and 25.06 GiB/s in Xcode's fragment device-memory bandwidth field.
These counts and rates cannot be assigned to individual alpha draws.

The actual package capture supplied 21 identifiable high-shadow PBR
alpha draws across water haze and atmospheric haze. All point at the same
frozen 49,216-byte forward-probe packet. Its 20 reachable probes, including
the default, pass the existing automatic-sphere certificate. A separate
hero probe remains a box and uses the existing hero evaluator. The draw
census did not exercise the water-contact wrapper.

Independent shader interventions on the 21-draw frozen workload show a
2.844 ms median bracket sensitivity to probe evaluation, 1.349 ms to
directional filtering, 1.058 ms to forward SSR, 0.181 ms to local lighting
and 0.166 ms to the IBL/sun BRDF proxy. Each intervention changes the
compiled shader. The figures indicate relative headroom and cannot be
summed or treated as helper self-times. High directional shadow filtering
uses a 6×6 Gaussian comparison footprint per evaluated cascade. The
existing filter, receiver derivatives and cascade behavior remain intact.

## Candidate

Local source `169e69b7ba719c160e6a6e08c5f9e649aef0e617` uses the
certificate from the exact published forward probe packet to select a
companion to the already selected High-shadow standard forward PBR PSO.
Its ordinary and contact fragments share the same shading helper. It
specializes the existing evaluator's traversal and automatic accumulation,
retaining the stock tap arithmetic, sample order and probe math. Holes in
the certification or pipeline availability take the existing generic route.
The separate hero evaluator, shadow filter, forward SSR, opaque four-ray
SSR and two-pass SSAO use their existing paths. The implementation adds
generation-local pipeline state only. The first certified draw of a
descriptor can create that PSO synchronously. The settled live windows do
not measure cold first-use latency. Additional per-frame resource traffic,
publication work and synchronization from this change are zero.

A first variant also changed the probe-tap arithmetic context and altered
37 HDR pixels by at most one FP16 ULP under Shader Validation. It was
discarded. The candidate matched frozen HDR, depth and stencil byte for
byte with the retained comparison inputs under Release and GPU validation.
The 21 captured draws use common capture-start attachments in every arm.
The targeted native fixture separately exercises real underwater contact
output and mixed or uncertified probe fallback.

## Frozen work

Each of the 225 timed commands joined the Metal System Trace in Maximum
GPU state at Nominal thermals. Across three brackets, command elapsed
medians over 75 samples per arm were 4.428 ms stock, 3.890 ms candidate
and 4.478 ms restored. The pooled saving was 0.563 ms. Individual bracket
savings were 0.759, 0.572 and 0.588 ms. Restoration drift was 0.614 ms in
the first bracket and within 0.054 ms in the others. The command covers the
selected alpha work only, with a matching attachment reset before it.

## First live bracket

The watched saved-login Home runs used the default camera and loaded
environment. Fullscreen was the sole setup change. Effective rendering
used MetalFX Spatial 75%, a 2592×1626 scene, a 3456×2168 HDR drawable and
VSync. Each 28-second HUD delivery window finished before its separate
five-second xctrace recording. All apps used OpenHTJ2K 0.27.0, quit
normally and produced byte-identical watcher copies of the viewer log.

| Metric | 69874 before | 69876 | 69874 restored |
| --- | ---: | ---: | ---: |
| Settled HUD intervals | 694 | 621 | 593 |
| Mean interval, ms | 39.897 | 44.566 | 45.244 |
| FPS from HUD intervals | 25.065 | 22.438 | 22.102 |
| Median / p95, ms | 41.67 / 45.83 | 41.67 / 50.00 | 41.67 / 50.00 |
| Complete post commands | 110 | 110 | 109 |
| Complete post elapsed median, ms | 43.589 | 42.883 | 41.679 |
| Complete post GPU activity median, ms | 11.821 | 11.480 | 11.662 |
| Atmospheric fragment activity median, ms | 5.602 | 5.243 | 5.577 |
| Water-haze fragment activity median, ms | 0.094 | 0.090 | 0.091 |

First-to-last command elapsed includes overlapping work. The activity
union excludes intervals without recorded work from that command. Candidate
post activity was 0.261 ms lower than the two-control mean and atmospheric
fragment activity was 0.346 ms lower. The complete elapsed result fell
between controls. The first stock run encoded 6–7% fewer shadow batches
per view, and its delivery was faster than both later arms. An offline log
search may have used one CPU core for about ten seconds near the restored
collection. The trace timings do not establish an effect from that overlap.

The steady traces show no idle interval without committed or executing
viewer work. The peak in-flight count stayed two main groups and six main
commands. The candidate's median wait for terminal post fell to 10.692 ms
from 11.102 and 11.074 ms. Core Animation lifetime signposts give UI commit
to lifetime end p50/p95 of 78.911/82.803, 77.285/82.094 and 78.296/82.282 ms.
Physical scanout could not be tied to the same viewer drawable IDs.
Thermals were Nominal and the live traces supplied no steady GPU
performance-state coverage.

## Warmed live repeat and packaged parity

The second watched Home bracket confirmed High shadow quality, the same
saved rendering settings and four glossy SSR rays. Its stock-before
watcher ended with a process identity lookup failure during shutdown.
The PID was independently absent, the cleanup marker and no-crash
receipt were intact, and the watched log matched the actual log byte
for byte. The other arms retired normally.

| Metric | 69874 before | 69876 | 69874 restored |
| --- | ---: | ---: | ---: |
| Settled HUD intervals | 598 | 590 | 600 |
| Mean interval, ms | 44.706 | 45.192 | 45.800 |
| FPS from HUD intervals | 22.369 | 22.128 | 21.834 |
| Median / p95, ms | 41.67 / 50.00 | 41.67 / 50.00 | 45.83 / 50.00 |
| Complete post commands | 108 | 109 | 108 |
| Complete post elapsed median, ms | 42.899 | 41.922 | 42.960 |
| Complete post GPU activity median, ms | 11.824 | 11.533 | 11.927 |
| Atmospheric fragment activity median, ms | 5.559 | 5.160 | 5.611 |
| Water-haze fragment activity median, ms | 0.092 | 0.093 | 0.092 |

Candidate complete post activity fell by 0.261 and 0.342 ms relative to
the bracket control means. Complete elapsed increased by 0.249 ms in
the first bracket and fell by 1.008 ms in the warmed repeat. The
localized atmosphere improvement held in both, while delivery
remained inside stock drift. No empty-queue gap was observed and
peak backlog stayed at two main groups and six commands. Repeat
UI commit to Core Animation lifetime end p50/p95 measured
79.006/84.004, 78.350/82.138 and 78.935/84.456 ms. The GPU-end tail
was within the repeat controls. These are Core Animation timestamps.

The packaged 69874 and 69876 Metal libraries match the selected
capture attachments in Release and under Metal API and Shader
Validation. The separate production-host native fixture verifies
both Bool 3 and Bool 9 on certified ordinary and genuine underwater
High-shadow contact draws, and the generic fallback for mixed or
uncertified inputs. It matches all 33 stored HDR, depth and stencil
attachments byte for byte across the three arms. The existing suite
passed 27 cases and 10,918,797 assertions with API and Shader
Validation, including contact fog, probes, SSR, lighting and reload.

## Xcode attribution and spill gate

A fresh Xcode 27.2 replay connected after restarting the stale replay
service. The optimized source-enabled, 42-draw document completed
Medium/Overlapping profiling and exported both the encoder counters
and embedded data. This is a separate diagnostic from the approved app
and the state-joined GPU timing.

For the matched 192-index atmosphere draw, Xcode sampled inclusive
stock/candidate costs of 31.60%/26.54% for base probes, 31.73%/33.14%
for SSR, 14.58%/16.54% for the principal directional-shadow call
(11.58%/12.94% Gaussian PCF), 4.96%/5.07% for the principal local-light
call, and 0.92%/1.07% for IBL or 0.06%/0.07% for the individual direct
BRDF call. Inlined source contexts overlap and the figures apply to
the selected fragment, with separate totals in each arm.

| Selected diagnostic metric | Generic | 69876 specialization |
| --- | ---: | ---: |
| Fragment allocated/high registers | 254/254 | 254/254 |
| Xcode spill storage, bytes | 176 | 48 |
| Compiler static spill/reload sites | 4/4 | 12/15 |
| Static instructions | 6,211 | 5,911 |
| Atmospheric fragment occupancy | 11.93% | 11.71% |
| Atmospheric fragment ALU instructions | 6.668 billion | 5.920 billion |
| Atmospheric fragment texture-read limiter | 8.69% | 10.23% |
| Atmospheric fragment texture-cache miss rate | 16.02% | 15.96% |
| Atmospheric fragment device reads | 254.4 MB | 229.4 MB |
| Atmospheric fragment device-memory bandwidth | 12.54 GiB/s | 9.57 GiB/s |

Both atmospheric rows report 2,423,744 fragment invocations and about
105.47 million texture samples. The water-haze counter pass gives
inconsistent invocation counts for identical geometry. Registers and
spill storage describe the compiled shader. The archive does not give
dynamic bytes transferred by spills or exact shader-local wait share.
Pipeline Statistics displays both substantial ALU and wait activity.
Medium reported 3.944/5.361 ms in the atmosphere and 0.359/0.617 ms in
the two identical attachment resets. This counter pass has material
timing variation and remains separate from the Maximum-state A/B/A
qualification.

On seeing the spill report, the owner required zero reported spill
storage before retaining an implementation. Build 69876 remains
experimental under that gate. The profile's smaller allocation still
emits spill and reload instructions. A standalone packaged replay
constructed the additional PSO in roughly 210 ms once. That diagnostic
is separate from actual viewer first-use latency, which was unmeasured.

## Exact single-slot implementation

The modern-lighting specialization and its combination with fixed slot
selection changed 36 HDR pixels by one FP16 ULP in both the optimized
and validation programs. Their outputs were identical to each other.
They stopped at the exact-output gate.

Isolating slot selection from the modern-lighting change matched all
captured attachments in both modes. The renderer already validates
`pbr_slot_count == texture_count`. When this value is one, the stock
fragment's clamp always selects slot zero. Constant specialization
removes dynamic material and texture-array indexing. Scene certification,
probe order, tap arithmetic, shadow derivatives, forward SSR, BRDF,
sampling, and blend behavior retain the existing definitions.

The Xcode source-enabled and packaged ordinary fragments each report 250
allocated/high registers and zero spill bytes. The separately compiled
water-contact entry point reports 254 registers and 32 spill bytes. Its
capture substituted the real contact function on the frozen calls, whose
contact planes are zero. That measures the compiled shader and does not
replace the authored underwater output test.

Build 69878 is pinned to single source commit
`207366b5a98b247b53b1fedf21c8a9496f409bdd`. It prebuilds one optional
companion for the qualified HDR, unrigged, standard blend with coverage
writes disabled during the existing renderer creation. Renderer reload
creates it for the new library. The runtime binds it only for High
shadow, the exact certified automatic-sphere packet and one material
slot. Contact, custom, indexed, diagnostic and unavailable variants use
their stock pipelines. No pipeline compilation occurs at first draw
for the new companion. There is one extra pipeline per renderer instance
and no new per-frame storage, resource publication or queue dependency.

69878's Metal library is byte-identical to the 69877 packaged library
profiled in Xcode. The common SHA-256 is
`034fa7316a42e26a6a011b9cc5142747d1ef989eabd1ab1c4b080fe92f11d9cd`.
69877 was the earlier contact screen. The final package uses OpenHTJ2K
0.27.0, passes the native ARM64 and signature checks and retains accepted
SSAO and four-ray SSR.

The 21-draw frozen A/B/A single-slot replay measured 5.585, 4.534 and
5.480 ms median at recorded Maximum GPU state and Nominal thermals.
All 225 command API intervals were covered. Savings were 1.154, 1.183
and 0.631 ms in the three brackets, with a pooled 0.998 ms. The strict
223-sample trace comparison supports the direction. Two early vertex
events disagreed with the API start and were removed from the trace-stage
cohort. Two separate late fixture-reset events were omitted from reset
analysis. Saved timings include only the selected replay scope.

The separate Medium Xcode package replay reports, for the selected
atmospheric encoder, 11.88% fragment occupancy, 5.864 billion fragment
ALU instructions, 10.72% fragment texture-read limiter, 16.09% cache
misses and 9.22 GiB/s in its fragment device-memory bandwidth field.
It covers approximately 2.424 million fragment invocations and 105.47
million samples. In the corresponding generic selected diagnostic
those values were 11.93%, 6.668 billion, 8.69%, 16.02% and 12.54 GiB/s.
The hardware profile uses a different collection from the timed replay
and does not establish an occupancy increase or exact shader-local wait
time. These are encoder counters.

## Build 69878 validation and reproduction

Canonical doctor, Release configure/build/package, signature, ARM64
inspection, packaged shader comparison and OpenHTJ2K verification
completed. The package pins the renderer source SHA above. The strict
source scan passed with zero blocking findings. The local harness check
validated all required files.

The actual packaged shaders match HDR, depth and stencil byte for byte
in Release and with Metal API and Shader Validation on the selected
draws. The production-host fixture records ordinary High-shadow,
single-slot use of Bool 3+9. Certified two-slot batches keep Bool 3,
and changing their selected slot visibly changes HDR while retaining
depth and stencil. True underwater contact retains Bool 3 and the
original contact wrapper. All 45 attachments match across 69874,
69878 and restored 69874. The candidate's existing native suite passed
27 test cases and 10,918,797 assertions with API and Shader Validation.

Reproduce the measurements from the private evidence root. Use fresh
directories for new runs and copy the timeline helpers into them.

```sh
./measure-zero-spill-alpha.sh
./launch-qualification.sh baseline-zero
./launch-qualification.sh candidate-zero "$HOME/Alchemy-candidates/forward-alpha-69878"
./launch-qualification.sh restored-zero
python3 audit-session.py baseline-zero candidate-zero restored-zero
```

## Build 69878 live qualification

The matching package runs used saved-login Home, default camera, the
loaded environment and graphics settings, and fullscreen. The
read-only receipts confirm High shadow quality, four glossy SSR rays,
VSync, and the same 2592×1626 to 3456×2168 HDR Spatial rendering.
The 28-second HUD windows preceded the separate trace windows.

| Metric | 69874 before | 69878 | 69874 restored |
| --- | ---: | ---: | ---: |
| Settled HUD intervals | 626 | 675 | 676 |
| Mean interval, ms | 42.414 | 40.699 | 40.676 |
| FPS from HUD intervals | 23.577 | 24.570 | 24.585 |
| Median / p95, ms | 41.67 / 50.00 | 41.67 / 45.83 | 41.67 / 45.83 |
| Complete post commands | 99 | 106 | 108 |
| Complete post elapsed median, ms | 37.319 | 40.551 | 43.232 |
| Complete post GPU activity median, ms | 12.110 | 11.180 | 11.833 |
| Atmospheric fragment activity median, ms | 5.772 | 5.137 | 5.720 |
| Water-haze fragment activity median, ms | 0.0956 | 0.0879 | 0.0960 |

The complete post GPU activity saving is 0.791 ms against the mean
of the stock control medians, with 0.609 ms in atmospheric fragment
activity. First-to-last post elapsed and presented delivery remain
inside stock variation. Post is terminal for every joined older
main group, 100/107/109, and peak backlog is two main groups and
six commands throughout. Only the before and candidate traces
retain steady Maximum-state coverage. Their Maximum-state post
activity is 12.120 and 11.226 ms over 82 and 98 commands. The
frozen Maximum-state replay supplies the matched-state A/B/A
comparison.

Before, candidate and restored main-thread running time measured
4,077.8, 4,006.8 and 3,644.8 ms during their trace interiors. Blocked
time measured 378.0, 441.4 and 805.3 ms. Device idle was 253.873,
104.392 and 20.676 ms, of which 134.812, 37.894 and 0.000 ms had
neither known committed nor executing viewer work. The queue
regimes differ across controls. The early stock backtraces contain
raw PCs, so named wait attribution in that trace is unavailable.
The independent scheduler joins found 25/100, 42/107 and 70/109
waits. Candidate and restored symbolized terminal post waits
measured 9.693 and 10.761 ms median.

UI commit to Core Animation lifetime end gave medians/p95 of
48.401/81.955, 72.477/82.162 and 79.057/83.343 ms across 97/92/82
same-surface joins. Last GPU work to lifetime end was
4.729/9.679, 4.522/9.813 and 4.633/8.636 ms. The candidate's
commit-side measures sit inside stock variation. The shorter
GPU-end interval shows a small tail increase in this single bracket.
Physical scanout could not be tied to individual viewer requests.

Main-world asynchronous pipeline readiness reported 0.091, 1.494 and
0.160 s. These are entire renderer builds, comparing a new candidate
shader/cache identity with warmed stock. They leave the incremental
startup cost of the companion unisolated.

Retain 69878 for local owner review. The optimized ordinary pipeline
passes the zero-spill and exact-output gates and reduces verified
GPU work inside the terminal command. This comparison does not
establish a gain in frame delivery or complete post elapsed.
The source-pinned package stays local. Builds 69875, 69876 and the
69877 contact screen remain private evidence.

## Owner acceptance and integration

On 2026-12-09 the owner accepted build 69878 and authorized merge and
push to the fork's main after a focused startup regression check.
The accepted render change is the ordinary certified single-slot
automatic-sphere pipeline from `207366b5a9`. Water-contact and other
generic draws continue to select the stock paths. Build 69875 and
the spilling contact specialization remain private experiments.

The release evidence records **1.00 ms saved in the selected frozen
replay** and **0.79 ms saved in complete live opaque/optical-post GPU
activity**. Live frame delivery matched restored stock. A repeatable
FPS improvement was unestablished.

The focused warm startup check relaunched the exact 69874, 69878 and
restored 69874 packages sequentially with the normal profile and cache.
The pre-login check held the remembered login form, polled the native
log every 25 ms and left the loaded settings alone.

| Launch-to-marker, seconds | 69874 before | 69878 | 69874 restored |
| --- | ---: | ---: | ---: |
| Complete native startup UI coverage | 1.359 | 1.287 | 1.237 |
| Login form ready | 1.418 | 1.341 | 1.294 |
| Main renderer adopted | 1.359 | 1.341 | 1.237 |
| Whole asynchronous renderer worker | 0.070 | 0.126 | 0.101 |

The first native drawable queued in the same logged second as native
coverage in each arm. The candidate's three readiness markers were
inside the stock bracket. These log observations are separate from
physical scanout, cold startup and incremental PSO creation cost.
All three verified OpenHTJ2K 0.27.0, quit normally and retained
byte-identical log-watch copies. Raw evidence stays in the private
`startup-qualification/` directory.

The final focused Metal API and Shader Validation rerun passed 13
cases and 287,086 assertions covering shader constants, shader reload,
contact fog and probe HDR publication. The 69878 app signature and
source receipt were verified again. The package receipt records 346
ARM64 Mach-O slices.

The complete integration diff retains the qualified renderer and
documentation only. The fork had no matching open PR at integration
review.

## Evidence

Private evidence is under
`~/.codex/private/alchemy/forward-alpha-probes-69874-20261209/`.
`manifest.json` pins the archived draws and packet. `proxy-diagnostics.log`
contains the independent attribution interventions.
`selected-timing/state-joined.json` contains bracket and GPU-state receipts.
`baseline/`, `candidate/` and `restored/` retain the live collection.
`xcode-pair/pair.gputrace` contains a separate optimized source-enabled
replay for hardware diagnostics. The local native package and source receipt
are under `~/Alchemy-candidates/forward-alpha-69876/`.

`package-69878/` records source and build checks. The review package is
`~/Alchemy-candidates/forward-alpha-69878/`. Read the measured A/B/A
timings in `zero-spill/slot-timing/state-joined.json`, exact native
parity and routing in `frozen-native-parity-69878/receipt.json` and
the assembled GPU verification in
`xcode-pair/SINGLE_SLOT_RAW_RECEIPT.md`.

Live timing and caveats are also in
`forward-live-summary-baseline-zero-candidate-zero-restored-zero.json`.
