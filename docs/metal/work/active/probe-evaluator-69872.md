# Opaque reflection-probe evaluator

Local review branch `codex/probe-evaluator-69872` starts from accepted main
`ab9843d898f2fb2b79ac5d0d61b98ef364f89d37`. Build 69874 packages renderer source
`46e16f60845bd1605a60f592c69ec511777b0005` and retains two-pass SSAO and
the accepted four-ray SSR from PR #98. Its opaque resolve specializes only
packets certified as using automatic spheres. Mixed or uncertified packets
use the generic pipeline.

The source-enabled ordinary profile attributed 70.75% of sampled shader cost
to probe evaluation, with 46.23% in accepted taps and 20.21% nested in SH.
The current packaged frame and both older retained inputs contain only
automatic probe spheres. The opaque-only specialization must preserve existing
probe order, caps, weights, SH coefficients, parallax and gloss. Mixed packs
keep their generic binding. New resources or publication stages require
measured benefit. Prior expanded SH storage and half-layout transfer failed
their complete cost comparison.

## Issue 99 owner acceptance

The owner selected the packed-SH 69874 package for integration subject to
ordinary review and validation on 2026-12-09.
[Issue 99](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/99) tracks
the exact accepted renderer delta. The irradiance atlas remains private
research. Independent source review found no blocking issue in certification,
pipeline selection, fallback or shader reload. The reviewed package passed
signature and ARM64 verification, and the packaged Metal library matches the
qualified library byte for byte. The strict OpenGL source gate passed.

## Measured 69874 qualification

The signed Release app uses OpenHTJ2K 0.27.0 and the archived package shaders
match the replay library byte for byte. Frozen ordinary, prepared and actual
69872 reconstructed lighting produced exact matched HDR, depth, stencil and
available RG8 attachments. Full ordinary and current packaged lighting
saved 3.436 and 5.557 ms at Maximum GPU state. Prepared producer plus resolve
saved 3.136 ms. The current-package replay includes the actual 38 tail draws.
Two shadowed projectors use the same capture-start atlas in all arms, so
replay HDR parity is an equal-input comparison.

At saved-login Home with the default camera and loaded settings, fullscreen
was the sole setup change. Complete live lighting GPU elapsed measured
34.192 / 28.376 / 33.758 ms for before, candidate and restored stock.
The loaded VSync setting stayed enabled. Metal HUD lookbacks retained
559 / 559 / 553 presents. Settled per-frame HUD logs supplied the interval
percentiles from independent windows of 554 / 530 / 531 intervals.

| Presented metric | 69872 before | 69874 | 69872 restored |
| --- | ---: | ---: | ---: |
| Mean interval, lookback | 50.037 ms | 50.119 ms | 50.678 ms |
| Counted presents per second, lookback | 19.994 | 20.007 | 19.778 |
| Median interval, settled HUD | 50.00 ms | 50.00 ms | 50.00 ms |
| p95 interval, settled HUD | 62.50 ms | 62.50 ms | 62.50 ms |

The complete lighting saving did not produce a repeatable frame-delivery
gain. Opaque/optical post remained the terminal GPU command at every joined
main-render-group completion. Actual matched CPU admission waits dropped
from 30/89 to 13/88 and returned to 31/88 on restored stock. Device idle
rose from 3.66% to 9.90% and returned to 5.92%. In the candidate, about
286 ms of device idle began during viewer command encoding with no committed
viewer work in flight. The terminal GPU-end-to-completion median measured
0.159 / 0.150 / 0.151 ms. These joins do not extend to drawable presentation
and do not establish another GPU stage as the sole presentation limit.
Build 69874 is the exact-output reference for the expanded architecture study.

Private evidence: `~/.codex/private/alchemy/probe-evaluator-69872-20261209/`.
Review package: `~/Alchemy-candidates/probe-evaluator-69874/`.

## Expanded irradiance architecture

Reviewed pinned Alchemy, Linden Lab, Firestorm, Aurora and Filament
implementations. A private signed cubemap bake from current packed SH adds
a single filtered directional lookup to replace the analytic diffuse tap.
It preserves the original parallax, weights, glossy and legacy lobes,
ambient clamp and blend. The native frozen prototype clears depth, stencil,
alpha, background and available RG8 controls. At 32×32 RGBA16Float, its
relative luminance error stays below 1% at every geometry pixel of the
three retained frames. The signed interpolation is still approximate.
The complete packaged lighting tests, including one atlas layer refresh,
save 0.622 ms (16×16, 1,605,632 allocated bytes) and 0.662 ms (32×32,
6,389,760 allocated bytes), with 75 Maximum-state readings in each phase.
Both sizes and command boundaries remain in private evidence.

The extra approximation, allocation and production publication ownership
are open for the atlas. Build 69874 remains the local review candidate
using packed SH. Existing viewer source retains only the exact
automatic-sphere optimization. The private architecture report also
records the Filament pre-scaling and Aurora ordered traversal feasibility.

The automatic-sphere Release package passed 18 native Metal cases and
10,647,795 assertions with API and Shader Validation. A separate
owner-ready `gpucapture` run retained one fullscreen 69874 frame. Xcode
replayed it and verified the bounded tracer and prepared automatic-sphere
resolve, with both SSAO stages present. The private FP32 pre-scaling
replay changed 276 geometry pixels and slowed both native elapsed screen
brackets by about 0.22–0.24 ms before publication. It remains research only.

## Selected Xcode hardware counters

The owner-completed 43-draw replay and matched diagnostic profiles show
228 registers for the 69872 prepared resolve, 186 for 69874 packed SH and
184 for the private 32×32 atlas, with zero spill bytes in each. The bounded
tracer remains at 96 registers. Combined-encoder occupancy measures
19.23%, 21.50–21.52%, and 22.48–22.58% respectively. The atlas reduces
texture sample calls by 13.1% and adds 10–13% fragment device-memory read
volume. These are encoder counters. Xcode's reported time changed even on
unchanged passes, and some runs emitted invalid ALU and invocation values.
Timing conclusions use the existing state-joined native measurements.

The embedded 69874 selected profile, original Xcode exports, and exclusions
are retained in the private evidence under `selected-lighting-xcode.md`.
Exact packed SH remains the 69874 local review candidate. The directional
prototype remains private, without renderer integration.

The earlier one-window full-frame counter collection waited in the
shader-data stream. The owner later completed the 69874 packaged-frame
profile. Xcode reports 42.583 ms of Maximum / Overlapping replay cost,
including 24.035 ms for the full light-map and deferred-light chain.
The actual prepared automatic-sphere draw allocates 186 registers, and
its bounded four-ray producer allocates 96. The combined main encoder
reports 21.79% fragment occupancy. Matched native and live results remain
the basis for the performance comparison. The raw counters and embedded
trace are retained in the private evidence under `live/owner-recapture/`,
indexed by `full-frame-xcode.md`. Xcode's trace window was closed after export.
