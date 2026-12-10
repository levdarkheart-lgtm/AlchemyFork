# Issue #102 — Selected upstream viewer fixes

- [Tracker](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/102)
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
| Compressed material responses | [Second Life p#795](https://github.com/secondlife/viewer/commit/a4235241346352c226e120d2d6c8c283871eaf4d) | PPD-830. Apply the 1 MiB material ceiling. Preserve the generic LLSD and navmesh ceilings. |
| PBR preview bloom | [Alchemy #720](https://github.com/AlchemyViewer/Alchemy/pull/720) | PPD-831. The native preview's alpha is coverage. Disable the preview's alpha-glow term while retaining RGB bloom, cross-filtering and halation. |

## Qualification

- Doctor passes on Apple Silicon. The first Release configure detects an uninitialized Dullahan submodule. Initializing the pinned Dullahan gitlink and repeating the build configuration succeeds. OpenHTJ2K 0.27.0 is selected for pixel decoding.
- The source-extracted texture aux fixture passes 35 cases and 122 checks under ASan/UBSan. It covers shared UUID aliases, a busy or detached fetch worker, a read-only cache, callback and aux-demand preservation, restored HTTP eligibility, and fast-cache/upload/placeholder exclusions.
- Complete build, package identity, focused GPU/UI/CPU suites and saved-profile checks are pending.
