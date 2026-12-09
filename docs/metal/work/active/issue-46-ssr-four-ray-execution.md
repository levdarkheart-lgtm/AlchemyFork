# Issue #46 — Four-ray SSR execution qualification

The owner selected the accepted four-ray sampling policy as the quality reference. PPD-628 records the accepted terrace appearance. Build 69846 from `cae842da4f` remains reduced-allocation experimental evidence on the separate original-allocation branch. This comparison uses the current renderer at main `2fd91a38f6f0c0ef6a901807ca0b26589a8736c6` and reuses the execution mechanisms from D. The accepted 69871 control source `bb0afef5922ce8f860e4d6e419c6cff38a8ab39b` matches current main across the entire `indra/` tree.

| Arm | Scope | Native review source and build |
| --- | --- | --- |
| A | Fused accepted four-ray lighting | `bb0afef5922ce8f860e4d6e419c6cff38a8ab39b`, 69871 |
| B | Memoryless same-pixel SSR separation in the combined lighting render pass | `43bd17b8270adf0fce36919dc291e5f2578c2b79`, 69845 |
| C | B plus the conservative uncached 8×8 history-depth bound | `1b13a6cc6284d774032256310334ea1a4a5d2633`, 69872 |

[Renderer ownership and complete encoder](../../../../indra/almetal/almetalworld.cpp#L26668) select attachments and compatible base, sky, point and projector pipelines together. [History eligibility](../../../../indra/almetal/almetalworld.cpp#L1624) uses the stored projection. [The bound kernel and trace](../../../../indra/almetal/shaders/almetal_builtin.metal#L7053) exclude provably impossible coarse depth tests at existing sample points. [The shared allocation](../../../../indra/almetal/shaders/almetal_builtin.metal#L7295) keeps the configured budget, accepted four-ray floor and ray schedule. [Opaque split producers](../../../../indra/almetal/shaders/almetal_builtin.metal#L14362) use the exact same-pixel reflection and confidence. The unbounded split covers unsupported stored projections and the fused path covers incompatible attachments. The exact raw history remains the source for publication and independently owned consumers, including water and transparent materials.

## Correctness

The exact extracted A, B and C metallibs produced byte-identical HDR, depth and stencil on the frozen ordinary and prepared 69871 inputs and on all 31 ordered camera/history states at 21 Hz. The ordinary replay includes the complete archived 39-draw lighting sequence. The prepared capture contains the selected base draw. The ordered comparison exercises successive native history ownership and invalidation under the same ordered inputs for all three libraries. The ordinary complete HDR SHA-256 begins `e3d918dfd9bfa6ce`, the prepared selected HDR begins `20c0a824098a018f`, and the ordered aggregate HDR begins `5fc544bad79dd0c4`. Matched full frames and terrace crops are under `quality/packaged-parity/previews-glossy` in the private evidence root.

C passed 20 native Metal test cases and 12,225,110 assertions with API and Shader Validation, including terrace quality, water, history and lighting selection and fallback. B passed two native cases and 10,634,531 assertions after the test enabled the existing optional draw census at `425cad67a7`. The initial disabled-census assertions and their test-only correction are retained. The renderer packaged for B is identical under the corrected fixture. The canonical Release builds and extracted apps passed ARM64, source, executable UUID, metallib, OpenHTJ2K and signature checks. C's strict source gate passed. Build 69872 has a distinct local revision so it can be identified separately from experimental 69846.

## Exact packaged GPU timings

These are M1 Max elapsed GPU command medians at matched Maximum performance state, including setup and dependencies, SSR and base resolve, sky, 12 point draws and 25 projector draws. Each eligible sample spent at least 90% of the labeled GPU interval at Maximum. Savings are against the mean of the original and restored control medians.

| Ordinary 69871 bracket | Original | Candidate | Restored | Saving | Retained samples per phase |
| --- | ---: | ---: | ---: | ---: | --- |
| A / B / A | 23.404 ms | 21.387 ms | 23.403 ms | 2.017 ms | 119 / 107 / 120 of 120 |
| A / C / A | 23.398 ms | 19.803 ms | 23.410 ms | 3.601 ms | 113 / 120 / 85 of 120 |
| B / C / B | 21.370 ms | 19.872 ms | 21.356 ms | 1.492 ms | 59 / 78 / 76 of 78 |

Four independent A/B/A brackets saved 1.981–2.052 ms. Three fully matched A/C/A brackets saved 3.600–3.612 ms. The fourth restoration had insufficient Maximum-state samples. Three direct B/C/B brackets saved 1.488–1.508 ms. Maximum absolute eligible restoration drift was 0.036 ms. All 720 and 234 submitted command labels join the 28.258 s and 9.837 s retained recordings. C's median bound construction took 0.118 ms of GPU activity. The observed 0.127–0.135 ms from builder end to the first fragment interval is also charged inside elapsed work.

The memoryless color attachment reports zero device backing bytes. At 2592 × 1626, the 324 × 204 R32 bound reports 393,216 allocated bytes, 264,384 logical output bytes and at most 26,438,400 logical input bytes during preparation including the halo. These counts describe the allocation and logical operations. Physical traffic counters were unavailable.

## Live Home

Normal saved-pose logins gave different actual position and view hashes across builds. The first stock-only capture was excluded from the comparison. The replacement bracket uses the viewer's built-in temporary Follow camera with one fixed Home pose. The position, view and projection are checked in the exact watched process before collection, after the profiler-off window and after the detailed trace. All runs use macOS fullscreen at 3456 × 2168, MetalFX Spatial 75%, HDR, and the saved environment. The Follow camera is released before normal Quit.

| Run | Eligible profiler-off frames / time | Mean frame interval | Delivered FPS | Complete lighting GPU elapsed | GPU active union |
| --- | ---: | ---: | ---: | ---: | ---: |
| A before | 651 / 34.987 s | 53.814 ms | 18.607 | 37.853 ms | 29.548 ms |
| C | 691 / 34.986 s | 50.609 ms | 19.751 | 36.220 ms | 28.114 ms |
| A restored | 676 / 36.010 s | 53.273 ms | 18.772 | 38.686 ms | 29.516 ms |

Each 36 s lookback window starts about 52 s after in-world startup. One roughly one-second bin in each of A before and C included a single frame outside Spatial and was excluded by the same mode rule. C's two separate window means were 50.209 and 51.038 ms, both below the four stock window means of 52.526–54.459 ms. C improved by 2.935 ms and 1.061 delivered FPS against the mean of both controls at this view. The camera, projection, render settings, drawable and scaling ratio were equal at all gates. Natural scene and environmental motion continued in all sessions.

The separate Metal System Traces retained 5.672, 5.662 and 5.659 s. The table shows medians of 83, 89 and 88 complete lighting commands with at least 90% of observed GPU activity at Maximum state. Elapsed spans run from first to last GPU activity in the command. Active union measures the merged active intervals. C saved 2.050 ms elapsed and 1.418 ms active against the mean of the controls. The live trace retained 93 Maximum-state bound builders with 0.190 ms median active time, included in the lighting command. History publication active medians were 0.149 ms in all three sessions. A / C / restored A quit normally with byte-exact continuously watched logs.

## Selection

Select C for local owner review. Its complete lighting savings repeat against both controls in the frozen replay and the matched Home bracket. The measured 3.601 ms frozen saving is below the previous 5 ms goal. The live result shows lower complete GPU cost and faster delivery at this view. B is retained as a comparison branch and package. Its incremental benefit was smaller in the complete replay and it was outside the live comparison of the strongest candidate.

On 2026-12-09 the owner accepted build 69872 and explicitly authorized pushing the qualified renderer, merging it into main and closing issue #46. The publication branch retains the exact renderer source and tests from `1b13a6cc6284d774032256310334ea1a4a5d2633`.

## Reproduction and evidence

Private evidence root is `~/.codex/private/alchemy/issue-46-ssr-four-ray-execution`. See `harness/README.md` and `harness/time-packaged.sh <stock-app> <split-app> <bounded-app> <output> yes` for the native replay and xctrace runs. Timing joins are `packaged-max/from-{A,B}/ordinary/matched-state.json` and `packaged-max/input-hashes.txt`. Run `quality/qualify-four-ray.sh <stock-metallib> <split-metallib> <bounded-metallib> <output>` to repeat frozen and ordered-frame validation. Exact shader and output receipts are `quality/packaged-source-policy.json` and `quality/packaged-parity/receipt.json`. Native build, package and validation logs are under `build`. The live capture wrapper `live/follow-camera/collect-verified.sh <session> <reference-camera-receipt> 36` keeps profiler-off Metal Performance Trace cadence separate from a short Metal System Trace. `live/final-verified.json` joins the matched `follow-A1`, `follow-C` and `follow-A2` sessions and `live/final-visible-configuration.json` preserves their drawable and scaling details. Captures, session logs and native view receipts remain private.

C's archive is `~/Alchemy-candidates/issue-46-ssr-four-ray-C/Alchemy_Four_Ray_Review_26_4_0_69872_arm64.tar.xz`. Archive SHA-256 is `22a8dfc308922ba37fd70c885855358d6a5b139da64f16ee627a1d6d9b1451cf` and metallib SHA-256 is `1c1397b816bf1de763f2c9621cc9b35cb7165dbcbfc9f55f53c51bb17aec3ed9`. The native build is local and ad-hoc signed. Issue #97 and production main remain at their prior state.
