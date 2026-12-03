# Issue 46 — UI binding candidate rejected after live census

The proposed UI binding shortcut passes native correctness tests and makes a
continuous repeated-font-bind fixture much cheaper. **It does not avoid any
nonempty bind flush in the observed Home or Club sessions.** Keep the app and
research, but remove this candidate and its exclusive fixture from the selected
production source. PPD756 remains an open source pattern, not a verified fix.
The earlier selected PPD752 buffer-owner and PPD755 texture-owner changes remain.

## What the component test established

Production candidate `bb9cef97ef68a8786f4327341712b4d3eb9ddbda` checks the existing
image publication identity/revisions, ready view, logical slot and full sampler
before skipping a repeated authoritative UI image bind. Force binds, ineligible
sRGB-linear views, raw binds and publication changes retain the old path.

Identical frozen native fixtures pass 3,636 control and 3,128 candidate assertions
in five cases under Metal API/shader validation. The differing assertion counts
reflect fewer per-record ownership checks. In the eligible continuous case,
128 records/backings become one, while all 768 list vertices survive. Actual
counted draws change 129→2 including the setup seed, with 774 inputs in both.
The capacity case preserves 2,400 inputs. Changed-image and ineligible sRGB
controls retain their original counts and pixels.

Four fixed A1/B1/B2/A2 component runs give mean-of-run-median preparation CPU
1.201083→0.030250 ms per 128 binds, retaining 8.55% control drift and adverse
end/submit/wait results. The empty-queue control gets **0.000750 ms slower per
128 binds**. These are bounded component results, not viewer FPS or GPU time.
[Full qualification and failed fixture history](../work/active/issue-46-shadow-cpu.md)
retains PPD757 capacity-oracle strengthening and PPD758 eligibility correction.

The clean 26.4.0.69823 app passes canonical build, strict signature and 346 ARM64
slice checks. A normal-profile Home session verifies OpenHTJ2K0.27.0, native
fullscreen, active 75% Spatial at 2592×1626→3456×2168, main lighting enabled,
visible world/UI/worn HUDs and normal Quit without ERROR/FATAL. Its exact source,
exe SHA256 `2125cfb4bd18e46afd65328070bca884dad03154b41869536e6cfac605f34322`
and UUID `4056071B-C75B-3607-91D8-445B980AAF49` remain in the private delivery.
This app is retained as research, not selected as a demonstrated live improvement.

## Focused live census

A separate private diagnostic branch `e6b03e16fd14a90ab8c1855d7c6e84e7d6d6c37c`
changes only `llrender.cpp`: main-thread scalar counters partition admitted image
binds into fast/slow and empty/nonempty queue cases. It logs once per 60 actual
authoritative capture-end calls. It adds no renderer settings, encoders,
attachments or resource leases. Independent source review accepts the partition;
3,128 native assertions/five cases and app/signature/346 ARM64 checks pass.

Diagnostic app 26.4.0.69824 has exe SHA256
`de15e1cebbd01ccb3e10a955a67aa4d3bf5a4005bfe901a9b97eabdc70c2c745`,
UUID `86811F83-467B-371E-A52D-012B6036D50B` and the same production shader
library SHA256 `b918e697a6ca4c288278973840e2a6e63002e64ce715ea7c34804f3e718719c0`.
Normal-profile login, Home followed by Club interior, OpenHTJ2K0.27.0,
native fullscreen and active 75% Spatial are observed. No camera position or
avatar count is recorded, and no broad three-scene baseline is repeated.

The private static-only LLDB reader is requalified for each executable's UUID,
actual debug layouts and data symbols. Both scene reads verify ENV_LOCAL,
current=local, no day cycle and fixed sky asset identity equal to loaded
KNOWN_SKY_MIDDAY. Explicit detach and process resumption are verified. No target
code is executed by the reader. This establishes selected fixed-sky identity,
not full parameter equivalence or rendering correctness. PPD759 retains the
initial dynamic-value policy gap and correction. Debugger/setup/transition
windows are excluded from the selected census; all raw windows remain retained.

| Selected observation | Home | Club interior |
| --- | ---: | ---: |
| Complete counter windows | 10 | 16 |
| Authoritative capture-end calls | 600 | 960 |
| Admitted image-bind calls | 1,456 | 269,410 |
| Fast return, empty queue | 737 | 176,965 |
| Fast return, nonempty queue | **0** | **0** |
| Slow path, empty queue | 719 | 71,738 |
| Slow path, nonempty queue | 0 | 20,707 |

All 97 retained windows, including setup, transitions and debugger intervals,
contain 834,900 admitted binds and **zero nonempty fast returns**. Counter
conservation holds in every window. End calls are not presented frames or GPU
completions. Window wall spans are not latency, and repeated pending-vertex
observations would not represent unique saved geometry. No live FPS, CPU-time
saving or call-rate estimate is derived from these counters.

The viewer quits normally at 01:32:30Z; kernel absence and zero ERROR/FATAL lines
are verified before offline analysis. Restore only missing backed-up PSO archive
files; do not overwrite existing cache entries. Raw logs, commands, identities,
analysis code and all rows remain private under
`artifacts/metal/issue-46-ui-bind-live-census-20261203` and the retained diagnostic
app's run directory. Neither app nor raw capture is published.

## Why the fixture did not establish the proposed live benefit

Of 32 font-buffer-creation sample observations in the retained Club CPU profile,
only four pass through the guarded bind. Eighteen originate at `endList()` and
ten at matrix-pop boundaries. Those required boundaries survive this shortcut.
Cached text replay calls `drawMetalUIBuffer()` directly and bypasses the bind.
Real generation also has atlas, glyph-batch, pass/list and transform boundaries
absent from the continuous-reassertion fixture. These are statistical stack
observations, not counts of allocations per frame.

The zero count does not prove universal nonuse or invalidate the conditional
native result. It does mean that a live font-allocation improvement is unproved
in both observed scenes, while the component empty-queue case adds work. Reject
the current remedy rather than extending it speculatively. Preserve source
history, native proofs and clean 69823 app for inspection; keep diagnostic
counters out of the selected production source. Cleanup `736eb169d6` restores
the entire `indra` tree to qualified PPD755 source `bbe28d5`; its canonical app
build passes (632.902 seconds), with strict signature and 346 ARM64 checks. The
retained cleanup app is also version69824, but has distinct exe SHA256
`b2b1e357247c38c690c0a85e89485eda3339cb67cc99b86f6854dc14464350fd`
and UUID `5489082F-D59E-35AF-BBD0-D6A6828FCCE0`; version alone cannot identify it.
Normal Home/fullscreen/active-Midday rendering and Quit are verified. No further variant or capture
is assigned to this experiment.

Separate read-only reviews also find no justified shadow-culling or material
cache edit from the retained samples: union culling and depth-only alpha-sort
skips already exist; material publication has source, sealed-source and exact
live-buffer reuse. Inclusive samples do not prove redundant traversals or a
missing cache. No ownership retention policy is changed on that basis.
