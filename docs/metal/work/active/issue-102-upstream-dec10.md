# Issue #102 — Selected upstream viewer fixes

- [Tracker](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/102)
- Baseline `935d2e71358f389d3a9fd18e9cdf64a8809c002a`
- Integration branch `codex/issue-102-upstream-dec10`
- Apple M1 Max, ARM64 macOS 27.2.1
- Owner requests a local candidate and an autonomous saved-profile check. Use fullscreen only. Leave the login camera, loaded environment and graphics settings as received. Owner review and integration are separate.

## Reference and scope

| Work | Reference | Native adaptation |
|---|---|---|
| Remote avatar reload | [Second Life #6652](https://github.com/secondlife/viewer/pull/6652) and original Alchemy `c678b7ff65` | Keep Alchemy's existing Appearance → Refresh Textures action. Replay a cached remote appearance without resetting animations, gather actual baked, legacy and attachment material textures, rebuild attachments and request the simulator appearance. Preserve the existing self-avatar branch. Use the fetched-texture list and native backing owner for reload; leave active fetch, decoded raw, fast-cache and upload work with their current owners. Deduplicate UUIDs and settle both texture-list aliases before eviction. |
| Mesh asset section ranges and complete reads | [Second Life #6863](https://github.com/secondlife/viewer/commit/46646702a9a41ce8cd3289677eb9cfafee4a1ffe) | PPD-826. Review native mesh and cache validation independently from accepted mesh face checks. |
| Empty mesh decomposition | [Second Life #6902](https://github.com/secondlife/viewer/commit/3acba9b80b36f3b85e873b95a071c42341b4e918) | PPD-827. Preserve native physics and request completion behavior. |
| Local mesh creation | [Alchemy #714](https://github.com/AlchemyViewer/Alchemy/pull/714) | PPD-828. Install geometry and scale before drawable creation reaches LOD selection. |
| 360 Capture close | [Second Life #6906](https://github.com/secondlife/viewer/commit/477f45be8c7d9ed129074ebdc330647bd2e613f6) | PPD-829. Restore the saved interest list during ordinary closure. Preserve app-exit handling. |
| Compressed material responses | [Second Life p#795](https://github.com/secondlife/viewer/commit/a4235241346352c226e120d2d6c8c283871eaf4d) | PPD-830. Apply 1 MiB to bounded material batches and updates. Preserve the 256 MiB ceiling for the full regional list, generic LLSD and navmesh. |
| PBR preview bloom | [Alchemy #720](https://github.com/AlchemyViewer/Alchemy/pull/720) | PPD-831. The native preview's alpha is coverage. Disable the preview's alpha-glow term while retaining RGB bloom, cross-filtering and halation. |

## Qualification

- Doctor passes on Apple Silicon. The first Release configure detects an uninitialized Dullahan submodule. Initializing the pinned Dullahan gitlink and repeating the build configuration succeeds. OpenHTJ2K 0.27.0 is selected for pixel decoding.
- The source-extracted texture aux fixture passes 35 cases and 122 checks under ASan/UBSan. It covers shared UUID aliases, a busy or detached fetch worker, a read-only cache, callback and aux-demand preservation, restored HTTP eligibility, and fast-cache/upload/placeholder exclusions.
- The initial compile caught a non-const implicit atomic access in the reload guard. The repaired build uses `CurrentValue()`. The first CTest selection left the cache-write fixture unbuilt. Adding its target and repeating the checks gave 16 of 16 passes.
- The final native Release source is `54d23c1857453e27f18830d4880ff00c731b8a03`. Review build `26.4.0.69874` embeds this source. The channel and SHA identify this candidate separately from earlier builds with the same revision number. The archive digest is `6365d3fca71d6b15b14f3c16b6106eceb62ccada3522daa06d28278fd869fddf`. The app passes 346 ARM64 slice checks, deep ad-hoc signing verification, and source, imports and decoder checks.
- Final Release checks pass 16 focused CTests. The native PBR preview test passes 239 assertions with `MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1`. The coverage/bloom comparison is byte-exact and the RGB bloom, streak and halation checks pass.
- The first fullscreen saved-profile run rejected a full regional material list. The simulator sent 132,454 compressed bytes that expanded past 1 MiB. The native adaptation removes that cap from the bulk route. The existing LLSD test confirms a payload above 1 MiB is accepted by the general path and rejected by the bounded path.
- The private local evidence root is `~/Alchemy-candidates/issue-102-upstream-20261210/`. `build-review.sh` records configure, build, CTest, preview GPU, package and verification commands. `qualified/` contains the final candidate and source and checksum receipts. The prior candidate and first live log are retained for the regression record.
- The final packaged viewer reaches `STATE_STARTED` with the saved profile and native fullscreen. The login camera, loaded environment and graphics settings were left as loaded. OpenHTJ2K 0.27.0 is observed live. The final session has zero ERROR/FATAL records and no material decompression warning.
- Both sessions produce a `Goodbye!` marker and the exact viewer PID exits. The watcher could not classify the final process identity after exit on either run. Each archived log matches the complete application log byte for byte. The final log has 2,330 lines and 70 warnings.
- The live session establishes in-world startup. No eligible remote avatar was visible in the login view. Live recovery of another avatar, local mesh rez/upload and the 360 Capture close behavior remain owner checks.

## Main integration

On December 10 the owner authorized merging and pushing the reviewed batch to `main`. Merge `e88ef140f30e8a0a280e35955af059d9f85bf2cb` has the exact tested `indra` tree `29433b13ddc5215c53ce19294927090597ec513c` from package source `54d23c1857`. The local evidence and outstanding in-world checks remain in this record and issue #102.
