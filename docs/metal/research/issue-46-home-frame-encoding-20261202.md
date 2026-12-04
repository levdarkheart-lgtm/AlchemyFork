# Issue46 — Complete Home frame encoding and attachments, 2026-12-02

Source252 / renderer-equivalent clean main e05. One completed display frame. The trace status and enumeration agree: **24 command buffers, 65 unique encoders = 50 render + 5 compute + 10 blit; 7298 draws, 5 dispatches and 10 blit operations**. Every command buffer was explicitly listed with `list --all`, including cb20's encoders20–24 omitted by the default 20-row page. Paths are unique keys; navigation/list repeats are not counted. Depth/stencil columns can describe the same physical allocation and must not be added as two allocations.

Each attachment below comes from actual gpudebug info. Mip/slice selections are unavailable in that interface; array length and texture mip count are resource descriptors only. JSON retains dimensions, format, storage, allocation/resource identity and all actions. The table uses C=Clear, L=Load, D=DontCare, S=Store.

| Encoder | Label | Operations | Actual attachments: texture, dimensions/format, load/store |
| --- | --- | ---: | --- |
| cb0/re0 | Alchemy direct spot-shadow encoder | 0 | color0 @tex2367 528x528 R32Float C/S; depth @tex2368 528x528 Depth32Float C/D |
| cb1/re0 | Alchemy direct spot-shadow encoder (2) | 0 | color0 @tex2367 528x528 R32Float C/S; depth @tex2368 528x528 Depth32Float C/D |
| cb2/re0 | Alchemy world simple G-buffer encoder | 401 | color0 @tex40 256x256 RGBA8Unorm_sRGB C/S; color1 @tex41 256x256 RGBA8Unorm C/S; color2 @tex42 256x256 RGBA16Unorm C/S; color3 @tex43 256x256 RG11B10Float C/S; depth @tex44 256x256 Depth32Float_Stencil8 C/S; stencil @tex44 256x256 Depth32Float_Stencil8 C/S |
| cb3/re0 | Alchemy world depth-classified base-light encoder | 2 | color0 @tex388 256x256 RGBA16Float C/S; color1 @tex10222 256x256 RG8Unorm C/D; depth @tex44 256x256 Depth32Float_Stencil8 L/S; stencil @tex44 256x256 Depth32Float_Stencil8 L/S |
| cb4/re0 | Alchemy ray sky composite (4) | 1 | color0 @tex388 256x256 RGBA16Float L/S; depth @tex44 256x256 Depth32Float_Stencil8 L/S; stencil @tex44 256x256 Depth32Float_Stencil8 L/S |
| cb5/re0 | Alchemy world in-place local-point-light encoder | 2 | color0 @tex388 256x256 RGBA16Float L/S |
| cb6/re0 | Alchemy world opaque post-deferred encoder | 0 | color0 @tex388 256x256 RGBA16Float L/S; depth @tex44 256x256 Depth32Float_Stencil8 L/S; stencil @tex44 256x256 Depth32Float_Stencil8 C/S |
| cb6/re1 | Alchemy world above-water surface encoder | 3 | color0 @tex388 256x256 RGBA16Float L/S; depth @tex44 256x256 Depth32Float_Stencil8 L/S; stencil @tex44 256x256 Depth32Float_Stencil8 L/S |
| cb6/be2 | MTLBlitCommandEncoder 1 | 1 | No render attachments |
| cb6/re3 | Alchemy world atmospheric-haze encoder | 1 | color0 @tex388 256x256 RGBA16Float L/S; depth @tex44 256x256 Depth32Float_Stencil8 L/S; stencil @tex44 256x256 Depth32Float_Stencil8 L/S |
| cb7/ce0 | Alchemy reflection-probe horizontal Gaussian (2) | 1 | No render attachments |
| cb7/ce1 | Alchemy reflection-probe vertical Gaussian (2) | 1 | No render attachments |
| cb7/ce2 | Alchemy reflection-probe downsample | 1 | No render attachments |
| cb7/be3 | MTLBlitCommandEncoder 2 | 1 | No render attachments |
| cb8/re0 | Alchemy direct spot-shadow encoder (3) | 183 | color0 @tex2146 3472x2176 R32Float C/S; depth @tex10223 3472x2176 Depth32Float C/D |
| cb9/re0 | Alchemy direct spot-shadow encoder (4) | 1062 | color0 @tex2146 3472x2176 R32Float C/S; depth @tex10223 3472x2176 Depth32Float C/D |
| cb10/re0 | Alchemy direct spot-shadow encoder (5) | 1304 | color0 @tex2146 3472x2176 R32Float C/S; depth @tex10223 3472x2176 Depth32Float C/D |
| cb11/re0 | Alchemy direct spot-shadow encoder (6) | 1927 | color0 @tex2146 3472x2176 R32Float C/S; depth @tex10223 3472x2176 Depth32Float C/D |
| cb12/re0 | Alchemy direct spot-shadow encoder (7) | 276 | color0 @tex296 2048x2048 R32Float C/S; depth @tex10224 2048x2048 Depth32Float C/D |
| cb13/re0 | Alchemy direct spot-shadow encoder (8) | 339 | color0 @tex296 2048x2048 R32Float C/S; depth @tex10224 2048x2048 Depth32Float C/D |
| cb14/re0 | Alchemy legacy bump-map generation (2) | 1 | color0 @tex10225 1024x1024 RGBA8Unorm D/S |
| cb14/be1 | MTLBlitCommandEncoder 3 | 1 | No render attachments |
| cb15/re0 | Alchemy legacy bump-map generation (4) | 1 | color0 @tex10226 1024x1024 RGBA8Unorm D/S |
| cb15/be1 | MTLBlitCommandEncoder 4 | 1 | No render attachments |
| cb16/re0 | Alchemy legacy bump-map generation (6) | 1 | color0 @tex10227 1024x1024 RGBA8Unorm D/S |
| cb16/be1 | MTLBlitCommandEncoder 5 | 1 | No render attachments |
| cb17/re0 | Alchemy world simple G-buffer encoder (2) | 1247 | color0 @tex2140 2592x1626 RGBA8Unorm_sRGB C/S; color1 @tex2141 2592x1626 RGBA8Unorm C/S; color2 @tex2142 2592x1626 RGBA16Unorm C/S; color3 @tex2143 2592x1626 RG11B10Float C/S; depth @tex2144 2592x1626 Depth32Float_Stencil8 C/S; stencil @tex2144 2592x1626 Depth32Float_Stencil8 C/S |
| cb18/re0 | Alchemy render-target clear (2) | 0 | color0 @tex2145 2592x1626 RGBA16Float C/S |
| cb19/re0 | Alchemy world light-map encoder | 1 | color0 @tex2147 2592x1626 RG8Unorm C/S |
| cb19/re1 | Alchemy world horizontal SSAO blur encoder | 1 | color0 @tex2148 2592x1626 RG8Unorm C/S |
| cb19/re2 | Alchemy world vertical SSAO blur encoder | 1 | color0 @tex2149 2592x1626 RG8Unorm C/S |
| cb19/re3 | Alchemy world depth-classified base-light encoder (2) | 1 | color0 @tex2150 2592x1626 RGBA16Float C/S; depth @tex2144 2592x1626 Depth32Float_Stencil8 L/S; stencil @tex2144 2592x1626 Depth32Float_Stencil8 L/S |
| cb19/re4 | Alchemy ray sky composite (5) | 1 | color0 @tex2150 2592x1626 RGBA16Float L/S; depth @tex2144 2592x1626 Depth32Float_Stencil8 L/S; stencil @tex2144 2592x1626 Depth32Float_Stencil8 L/S |
| cb19/re5 | Alchemy world in-place local-point-light encoder (2) | 14 | color0 @tex2150 2592x1626 RGBA16Float L/S |
| cb19/re6 | Alchemy world in-place projector-light encoder | 54 | color0 @tex2150 2592x1626 RGBA16Float L/S |
| cb20/re0 | Alchemy world opaque post-deferred encoder (2) | 21 | color0 @tex2150 2592x1626 RGBA16Float L/S; depth @tex2144 2592x1626 Depth32Float_Stencil8 L/S; stencil @tex2144 2592x1626 Depth32Float_Stencil8 C/S |
| cb20/be1 | MTLBlitCommandEncoder 6 | 1 | No render attachments |
| cb20/re2 | Alchemy world water-haze encoder | 4 | color0 @tex2150 2592x1626 RGBA16Float L/S; depth @tex2144 2592x1626 Depth32Float_Stencil8 L/S; stencil @tex2144 2592x1626 Depth32Float_Stencil8 L/S |
| cb20/be3 | MTLBlitCommandEncoder 7 | 1 | No render attachments |
| cb20/be4 | MTLBlitCommandEncoder 8 | 1 | No render attachments |
| cb20/re5 | Alchemy world above-water surface encoder (2) | 3 | color0 @tex2150 2592x1626 RGBA16Float L/S; depth @tex2144 2592x1626 Depth32Float_Stencil8 L/S; stencil @tex2144 2592x1626 Depth32Float_Stencil8 L/S |
| cb20/be6 | MTLBlitCommandEncoder 9 | 1 | No render attachments |
| cb20/re7 | Alchemy world atmospheric-haze encoder (2) | 171 | color0 @tex2150 2592x1626 RGBA16Float L/S; depth @tex2144 2592x1626 Depth32Float_Stencil8 L/S; stencil @tex2144 2592x1626 Depth32Float_Stencil8 L/S |
| cb20/re8 | Alchemy exposure water provenance encoder | 1 | color0 @tex10230 2592x1626 RGBA8Unorm C/S; depth @tex2144 2592x1626 Depth32Float_Stencil8 L/S; stencil @tex2144 2592x1626 Depth32Float_Stencil8 L/S |
| cb20/ce9 | Alchemy world exposure-meter encoder | 1 | No render attachments |
| cb20/ce10 | Alchemy world exposure-history encoder | 1 | No render attachments |
| cb20/re11 | Alchemy world bloom extract encoder | 1 | color0 @tex10231 2592x1626 RG11B10Float C/S |
| cb20/re12 | Alchemy world bloom downsample encoder | 1 | color0 @tex10232 1296x813 RG11B10Float C/S |
| cb20/re13 | Alchemy world bloom downsample encoder (2) | 1 | color0 @tex10233 648x406 RG11B10Float C/S |
| cb20/re14 | Alchemy world bloom downsample encoder (3) | 1 | color0 @tex10234 324x203 RG11B10Float C/S |
| cb20/re15 | Alchemy world bloom downsample encoder (4) | 1 | color0 @tex10235 162x101 RG11B10Float C/S |
| cb20/re16 | Alchemy world bloom upsample encoder | 1 | color0 @tex10234 324x203 RG11B10Float L/S |
| cb20/re17 | Alchemy world bloom upsample encoder (2) | 1 | color0 @tex10233 648x406 RG11B10Float L/S |
| cb20/re18 | Alchemy world bloom upsample encoder (3) | 1 | color0 @tex10232 1296x813 RG11B10Float L/S |
| cb20/re19 | Alchemy world bloom upsample encoder (4) | 1 | color0 @tex10231 2592x1626 RG11B10Float L/S |
| cb20/re20 | Alchemy world display-post encoder | 1 | color0 @tex10236 2592x1626 RGB10A2Unorm D/S |
| cb20/re21 | Alchemy world SMAA edge encoder | 1 | color0 @tex10237 2592x1626 RGBA8Unorm C/S; depth @tex10238 2592x1626 Depth32Float_Stencil8 D/D; stencil @tex10238 2592x1626 Depth32Float_Stencil8 C/S |
| cb20/re22 | Alchemy world SMAA weight encoder | 1 | color0 @tex10239 2592x1626 RGBA8Unorm C/S; depth @tex10238 2592x1626 Depth32Float_Stencil8 D/D; stencil @tex10238 2592x1626 Depth32Float_Stencil8 L/S |
| cb20/re23 | Alchemy world SMAA neighborhood encoder | 1 | color0 @tex10240 2592x1626 RGB10A2Unorm D/S |
| cb20/re24 | Alchemy world final-presentation encoder | 1 | color0 @tex10242 3456x2168 BGRA8Unorm C/S |
| cb21/re0 | Alchemy native SSR scene-history encoder | 1 | color0 @tex2154 2592x1626 RG11B10Float C/S; color1 @tex2155 2592x1626 R32Float C/S |
| cb22/re0 | World color/depth scale | 1 | color0 @tex2156 3456x2168 BGRA8Unorm C/S; depth @tex2157 3456x2168 Depth32Float_Stencil8 C/S; stencil @tex2157 3456x2168 Depth32Float_Stencil8 C/S |
| cb23/be0 | MTLBlitCommandEncoder 10 | 1 | No render attachments |
| cb23/re1 | Alchemy production UI encoder | 257 | color0 @tex10243 3456x2168 BGRA8Unorm C/S; depth @tex2158 3456x2168 Depth32Float_Stencil8 L/S; stencil @tex2158 3456x2168 Depth32Float_Stencil8 L/S |
| cb23/re2 | Alchemy fused world/UI drawable presentation encoder | 1 | color0 @tex2173 3456x2168 BGRA8Unorm C/S |

The raw source is `all-command-buffer-children.jsonl`, `all-encoder-overviews.jsonl` and `all-attachments-and-copies.jsonl`. `encoder-attachment-index.json` is the full normalized index. `attachment-query-map.json` records exact commands; `inspect_cli.py` uses session101 with45-second caller deadlines and600-second idle keepalive. Session101 is terminated successfully after inspection.
