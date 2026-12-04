# Issue 46 — Current use of Apple GPU tiles

**Yes, the renderer already uses Apple GPU tiles.** Hardware tiling, tile-local intermediates and custom tile kernels are separate mechanisms. The early small-tile experiment does not control whether M1 uses its tiled architecture.

## What runs today

| Mechanism | Observed current use |
| --- | --- |
| Hardware tile-based deferred rendering | Ordinary Metal render passes use the Apple GPU's hardware tiling. Leaving tile dimensions automatic lets Metal choose them. |
| Probe light-map and base lighting within one pass | Saved Home frame cb3/re0 contains the two actual tile light-map/base fragment draws and an RG8 Memoryless/Clear/DontCare intermediate. Framebuffer reads consume it within the same pass. |
| Temporary shadow depth | Saved Home frame shows memoryless depth-test attachments while persistent R32Float color retains the sampled shadow result. |
| Main lighting pass checkpoint | Selected candidate captures combine base, sky, point and projector draws in one render encoder. This removes three encoder boundaries and creates more opportunity for tile-local reuse. Physical traffic/speed savings remain unmeasured. |
| Early16×16 tile-size diagnostic | RenderMetalSmallLightingTiles is nonpersistent/defaultoff; the new live Home receipt explicitly reads0. Automatic hardware tiling remains active. |
| Explicit custom tile-compute kernels | A bounded renderer source search finds no MTLTileRenderPipelineDescriptor, dispatchThreadsPerTile or user-defined imageblock struct. The active probe technique uses ordinary fragment functions and attachment framebuffer reads. |

Source is latest main e05edc92b665ff324b98b33909491c35ae307173, indra tree d87cd79c3fd57c951e01a85609e3a82e40ba0e39; the69791app source252186 has the identical tree. Relevant implementation: almetalworld.cpp6463/26519/26529 (eligible probe fusion),9383–9419(memoryless shadow depth); shader13659–13681/14265–14294(tile light-map/base framebuffer data); pipeline.cpp18221/18464(selection),18325–18331(tile-size request); almetalresource.mm3294–3303(explicit16×16onlywhenrequested).

Probe fusion is an automatic conditional production path on the supported device when its input/dependency contracts allow it. It is not the old default-off tile-size experiment. Main SSAO/blurred light maps and other externally consumed data still use persistent intermediates. Not every rendering stage fits one tile-local pass.

## Why it matters for performance

Apple [architecture guidance](https://developer.apple.com/documentation/metal/tailor-your-apps-for-apple-gpus-and-tile-based-deferred-rendering) explains that fast on-chip tile storage can avoid repeated external-memory transfers. [Memoryless storage](https://developer.apple.com/documentation/metal/mtlstoragemode/memoryless) is specifically for temporary attachment data within a render pass. Apple's [M1 guidance](https://developer.apple.com/videos/play/wwdc2021/10153/) distinguishes ordinary pixel-local fragment work from optional tile kernels and operations that require separately materialized data.

Keeping compatible work in one pass can reduce memory traffic without adding a custom tile kernel. Required copies, filtering and sampling dependencies still need their data. More explicit tile programming or a smaller tile size is not an automatic speedup; available tile memory and the measured limiter matter.

The next [base-lighting shader investigation](../work/active/issue-46-task-5-main-base-cost.md) identifies whether its expensive GPU work is dominated by memory, arithmetic or another cause. It does not reactivate an old tile experiment from the side question.

## Evidence and bounds

The existing saved frame proves selected probe/shadow mechanisms; source alone is not being used as runtime proof. New metadata-enabled Home PID66716 also reads RenderMetalSmallLightingTiles0 and main selectortrue. One frame capture completes0 (one requested/completed layer drawable),11GB retained privately, followed by normal UI Quit/kernel absence before Xcode replay. Exact source/target identities and settings are in Task5 receipts.

No new tile implementation, selected custom tile kernel, measured physical tile dimensions, tile occupancy, bandwidth saving or FPS gain is claimed. Private source/capture audit and nine Apple primary references are retained under issue-46-main-base-shader-20261202/tile-audit. Raw scene/account data are not published.
