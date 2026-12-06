# Issue 58: conservative point-light clustering prototype

## Scope and baseline

[Roadmap 57](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/57) contains
16 separate items. This investigation starts its first P1 item,
[issue 58](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/58), from main
`7101b076afacf38242df26d15cb73d31b70e45ab`, including accepted PR 84.
The application source tree is `a5ebc5c8ea4b54663aab2410ec212b191d51efcb`.
No production renderer, shader, preference or build wiring has changed.
**Decision: reject this CPU-bin / programmable-blend prototype.** It passes the
isolated image oracle but loses complete lighting-owner and GPU cost in every
active comparison cell. The accepted ordinary route remains selected.

The prototype bins only ordinary bounded point lights in stable original order.
It decodes material inputs once per covered pixel, evaluates the original light
equations, and preserves each old draw's scale, radiance clamp and FP16 store.
Tile overlap is conservative; an additional exact half-open rectangle check
preserves each original scissor. Inside-camera lights retain ordinary groups of
at most 16. Projectors, base/sky order, light selection, budgets and persistent
G-buffer attachments are retained contracts.

The accepted main pass already combines base, sky, points and projectors.
This is not another pass-fusion or memoryless-G-buffer implementation. Historical
#46 Home active intervals put points below base and projectors; those intervals
are neither current isolated costs nor an additive frame-time budget. No largest
bottleneck or FPS gain is inferred from that evidence or the HUD label suffixes.

## Executed correctness gates

All native work below ran on the physical Apple M1 Max with Xcode 27.2 and
macOS 27.2.1. No viewer was launched or scene recording repeated.

| Gate | Actual result | Limit |
| --- | --- | --- |
| Host doctor | Exit 0; ARM64, unified memory, Apple 7 | Not application validation |
| Stable conservative CPU bins | 41,868 checks pass with ASan/UBSan | Private reference; not completion-owned GPU publication |
| Initial hardware blend oracle | Ordinary half casts fail 46/69 cases; pre-half-source model fails 31/69 | PPD-793 records these failures before repair controls |
| Local explicit conversion | 71 cases / 9,940 raw half components match exactly under production Fast+preserveInvariance and Safe controls | Finite fixture on this device/compiler |
| Actual point shader | 60 cases / 4,768,232 RGBA half components match the frozen accepted shader exactly | Private standalone consumer; not production transaction/lifetime proof |
| Recompiled original control | Same 60 cases have zero differences from the frozen library | Prevents attributing a compiler/library change to clustering |

The blend model that passed is
`RTZ16(float32(existing half destination + full-float fragment source))`
after **each original bounded draw**. Ordinary `half` conversion rounds
differently; pre-rounding the source also fails a finite positive discriminator.
The candidate uses a local integer conversion. Global math flags and image
tolerances are unchanged; a macOS 27-only global rounding option was diagnostic
only. This is observed behavior, not a universal Metal blending guarantee.

The actual-point test uses the accepted library's real 512×512 RG16Float BRDF
kernel, shader-readable D32FloatS8 depth, both RGB10A2Unorm and RGBA16Unorm normals,
and the unchanged full-screen vertex shader. Coverage includes legacy/PBR,
HDR/classic scaling, forward/reverse Z, sky rejection, odd edges, zero/one/many
lights through 257 overlaps, bounded plus 17 inside lights, bright finite clamps,
subnormal initial color and whole-ordinary fallback on a forced byte-budget
decline. Both 1024×576 positive mixed-material planes match exactly. Candidate
draws actually execute in 54 cases; 54 cases change RGB from the initial color.
Fifty cases demonstrate both candidate execution and positive lighting; four
candidate draws intentionally exercise sky rejection. Nonzero destination alpha
is preserved. API and Shader Validation are enabled
and commands complete without runtime error. Depth/stencil is initialized in a
separate pass and sampled by these point passes; it is not also attached to the
accumulation pass. This does not prove carried main-pass depth/stencil, base/sky
prefix fetching or visibility-query behavior.

The CPU builder checks range/index/count arithmetic, bounded allocation and
stable membership against an independent pixel-enumeration oracle. Unknown
coverage includes the light. The private rectangle-only record is 16 bytes;
the production light record is 48 bytes and must be accessed with its real type.
Physical allocation failure and production resource cancellation are not proved
by the CPU reference.

## Executed cost gate and rejection

Matched 1024×576 mixed-material cells use 20 warm-up samples per arm followed by
300 measured samples per arm per cell: 30 alternating ABBA/BAAB blocks, five
samples per slot. All 3,000 measured samples are retained; none was filtered.
API/Shader Validation is off for cost, with the effective PSO state checked.
Each active candidate sample actually dispatches the candidate; no fallback is
timed as candidate. The host cost fixture compiles for macOS 26.0.

All values below are medians in milliseconds, ordinary → candidate. These are
**isolated lighting-owner samples, not viewer frames or FPS**.

| Workload | Owner wall time | Calling-thread CPU | Whole command GPU |
| --- | ---: | ---: | ---: |
| One sparse bounded light | 0.47590 → 0.54329 (+14.2%) | 0.03604 → 0.06356 | 0.04435 → 0.05952 |
| Four sparse bounded lights | 0.45760 → 0.50310 (+9.9%) | 0.03304 → 0.06017 | 0.03790 → 0.05279 |
| 64 overlapping bounded lights | 4.82485 → 6.62477 (+37.3%) | 0.04269 → 1.00058 | 4.34175 → 5.16281 |
| 14 overlapping bounded + 17 inside lights | 2.14465 → 2.62267 (+22.3%) | 0.03673 → 0.26362 | 1.68800 → 1.91252 |
| 17 inside lights, unchanged control | 1.19225 → 1.19265 (~0%) | 0.03429 → 0.03437 | 0.75075 → 0.75073 |

All four active cells lose owner wall, calling-thread CPU and GPU time in every
one of their 30 paired blocks. Their owner-wall p95 values also worsen. The
inside-only control uses the same ordinary two-group route in both arms and
has mixed block signs with near-zero median wall/GPU differences. Independent
review recomputes these results and verifies CSV/JSON sample identity and order.

Encoding alone improves for 64 lights: 0.01604 → 0.00800 ms. It does not pay for
the candidate's 0.74613 ms median bin build, 0.22210 ms allocation/upload, or its
slower GPU execution. Phase medians are separate summaries, not an additive
accounting identity. No isolated draw-count/encoding improvement is selected as
a viewer optimization.

The wall and actual `CLOCK_THREAD_CPUTIME_ID` intervals start before rectangle
adaptation, bin construction and allocation. They include shared light/bin
buffer allocation/upload, fresh output-target allocation, clear, command/encoder
creation, all lighting, commit, completion wait and scope/autorelease-pool
retirement. GPU values are actual whole-command start/end intervals. Immutable
input G-buffer/BRDF generation, light gathering and PSO compilation are setup
outside both arms. Other driver threads' CPU consumption is not counted by the
calling-thread clock. One command is in flight; this does not reproduce the
production ResourcePlan, asynchronous retirement, presentation or frame pacing.

The fixed 8×8 tiles use an 8 MiB logical new CPU payload budget. The 64-overlap
cell produces 2,433,024 bytes of range/index payload, then copies it into equally
sized native buffers. That budget is not total RSS or in-flight GPU residency.
The same untested 64-light configuration at 2592×1626 would exceed this budget;
it must not be presented as an active candidate result. Because every active
cell already loses CPU and GPU cost, further resolution/scene/tile-size sweeps
and production integration are unjustified for this prototype.

There is no exclusive shipping wiring to remove. A future different clustered
design needs new evidence; this result does not reject all clustering. It would
still need exact main-pass prefix/depth/stencil/query and projector continuation
proof, completion-owned publication, cancellation/pending-frame/reload tests,
and whole-frame cost before selection. No fresh viewer campaign, default change,
quality reduction or cross-device performance claim follows from this work.

## Verification boundary

The host doctor, private CPU sanitizer/native Metal fixtures, documentation
harness and strict owned-graphics lexical audit pass. Canonical
`tools/metal/build.sh build --target almetal` also exits 0 against the retained
owned review build at `bcf3e62c8387ac944ea6533434bef80c49b4d142`; Ninja reports no
work. Its application source tree equals baseline `7101b076af` exactly. Rechecking
the accepted frozen app with `verify_app.sh` passes 346 ARM64 Mach-O files.
These are unchanged-baseline checks, not a fresh issue-58 app build or runtime
qualification. No new application candidate or owner visual acceptance exists.

## Evidence identity

Private raw results, sources, commands and failure receipts are retained under
`artifacts/metal/issue-58-20261206/` in this worktree. The accepted builtin library
SHA256 is `26c5f7732e335bed9a70249869169c789fef92840c641198d0523aba860d6e82`;
the unchanged builtin source SHA256 is
`091ed20d445cd5c850b57e3abc8007c6084969946d8625f244d94ccf12e8f5ed`.
The final production-matched blend report SHA256 is
`3423690a2fcdb4fc6f2c6b7570ebc364306b85e0035938042ca07670446cec2b`.
Independent review verifies its raw totals, changed pixels, bindings, command
completion and validation. Initial failures and the corrected private output
directory collision remain documented; no SDK getter defect was established.
The actual-point result SHA256 is
`882540ac671fd8156c711fce3e6bd7dd69266d24fb1fb5013259d4e9b5fd38f2`;
its generated candidate-only shader SHA256 is
`836a4a8859a07a7597d9ecdd174e17e81b0e41f91d0852f01f0a2046772c399a`.
Its host fixture has default host deployment 27; the shader is compiled with
Metal 3.1, Fast math and preserveInvariance. Runtime observation on macOS 27 does
not establish deployment-floor or other-device validation.
The cost fixture source SHA256 is
`e6c2b6919a7dd898b465062ce555693edf58360f3e01cf509c4c1676b56eee92`;
its executable SHA256 is
`f26efa375d7ab93dba234ef101ce036ab777e2a4df0824cbe32cc15aadeefb13`.
The raw cost report SHA256 is
`a20d263ebae6dea21e0b6d435174f8d963b67227f7b54e2ae7c815e48544e541`;
the 3,000-row sample CSV SHA256 is
`d3a21c8120aed63720aa3b080671c03526d6b03ea6a467269e35b1040fa98a98`.
Exact commands, failed host-compile attempts, metadata and scope boundaries are
retained in point-native/cost-commands.json, cost-identity.json and cost-report.md.

See the [work ledger](../work/active/issue-58-clustered-point-lighting.md) and
[PPD-793](../POST_PORT_DEFECTS.md#ppd-793--private-clustered-light-blend-models-differ-from-actual-rgba16float-blending).
On 2026-12-06 the owner accepted this no-go result ("Ok rejected") and selected
the separate HDR/EDR item from main. Publication covers this report and its
history only; it does not authorize a main merge, release or private raw-data
upload. The accepted report is pushed in
[PR 85](https://github.com/levdarkheart-lgtm/AlchemyFork/pull/85); issue 58 remains
open pending review/merge. Issues 43/56 and the other roadmap children are
separate; roadmap 57 remains open. No merge or release was performed.
