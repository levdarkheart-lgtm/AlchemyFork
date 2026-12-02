# Issue 46, Task 5 — Main base-lighting GPU execution cost

Status: diagnostic copy prepared; no new capture or source-profile result yet. This is the next component after the owner-requested [lighting-pass checkpoint](../../research/issue-46-home-lighting-checkpoint-20261202.json). The owner keeps the current candidate and supplies a Club HUD observation while this preparation proceeds; preserve that live session.

## Specific question

The existing instrumented Home timeline identifies70complete main-lighting chains with a median **16.961104ms Fragment-active base interval**, the largest named GPU context in that reduction. The actual captured main draw uses `almetal_world_base_light_geometry_fragment`. Determine which source region and hardware limiter account for that work, before proposing a shader change. This is a Home-derived priority; the Club component ranking has not been measured by the supplied HUD snapshot.

Use Apple's supported M1 Shader editor/counters to separate memory, arithmetic and control-flow costs. Attribute probe sampling, reconstruction, SSR/history and other branches only where actual bindings/constants and completed profiler output support it. Preserve quality and regional/night environments; Midday is a repeatability condition. Existing context intervals overlap and are not additive frame budgets. CPU shadow/resource-preparation remains a separate branch; do not infer CPU time by subtracting GPU from frame interval.

## Prepared metadata-bearing diagnostic copy

PPD742 records why the earlier capture cannot open shader source. The existing source-recording build option is now enabled in the local diagnostic build cache, with **AL_BUILD_TESTS=ON preserved**. Tracked renderer/shader sources remain unchanged at main e05edc92b665ff324b98b33909491c35ae307173, indra tree d87cd79c3fd57c951e01a85609e3a82e40ba0e39.

Executed canonical commands:

- `tools/metal/doctor.sh`: exit0,1.537s.
- `tools/metal/build.sh configure -DAL_BUILD_TESTS=ON -DAL_METAL_RECORD_SHADER_SOURCES=ON`: exit0,6.373s, Release/native arm64/channelAlchemy GPU Audit.
- `tools/metal/build.sh build --target almetal_builtin_metallib`: exit0,3.121s.

The actual compiler-options stamp retains Metal3.1/fast-math/invariance/macOS26.0 and adds `-gline-tables-only -frecord-sources`; optimization was not disabled. The deployment target is not a claimed explanation or fix for the older Xcode stall.

A separate clone of exact69791 receives only the newly compiled same-source built-in metallib and an ad-hoc re-sign. The application executable was **not relinked**. Its pre-sign bytes match the checkpoint; re-signing changes its full-file hash. This is a diagnostic shader overlay, not a new fully linked viewer or a performance comparison.

| Artifact | SHA256 |
| --- | --- |
| Original retained built-in library | 175d552758a470db07a7a68e8d4bbdb435de428b16e91f4033cda0558d2a29f9 |
| Diagnostic source-recording library | 41f54d5bb64689cddd416a0e6e92eb950b165a809580462162b60f16c32a065a |
| Unchanged built-in shader source | 17bbed935d17142d88e54cc37a497befa55d1451a65ec2ead5d0ce3f4c5578ab |
| Diagnostic signed executable | 022cf16a44297c76404227e6b4f8683b1e49b94da3a885c24d9c2520fc39c5e0 |

Clone, library debug-map inspection, signing, deep/strict signature verification and `tools/metal/verify_app.sh <diagnostic-app>` exit0. Slice inspection finds346ARM64/0invalid; UUID remains8FCFF4A0-5A05-3A4E-80E1-6D7A8A763CF0. The debug-map command alone lists no object/source entries even for this source-recording library; it is **not** proof that Xcode source access or profiling works. Those checks remain open. No GPU correctness suite was rerun for this metadata-only preparation, and no new rendering/FPS result is claimed.

Private exact app/logs/commands are retained under `artifacts/metal/issue-46-main-base-shader-20261202/{preparation,diagnostic}` in the source worktree. The original owner app/launcher is untouched. No viewer launch, teleport, graphics/environment/camera change, new capture or profile occurred.

## Next executable boundary

Before a diagnostic launch, preserve the current device's owned PSO archive: the library hash changes the cache namespace and existing writable cache policy prunes older archives. This concerns pipeline cache, not texture pixel decoding or a new saved profile. Use the normal saved profile, sole OpenHTJ2K decoder, explicit main-lighting selector1, native fullscreen and actively applied Midday. Do not interrupt or teleport the owner's current Club view during preparation.

Owner reports occasional Club warning recurrence possibly associated with focus moving away/hidden viewer. Treat that as unconfirmed and record actual foreground/visibility state in future targeted evidence. Obtain only the representative metadata-bearing frame needed for this named draw, verify the packaged library actually loaded and Xcode can open its source, then close the viewer before offline profiling. Capture/API layers and HUD-report collection remain separate launches under the qualified crash workaround. No broad scene rerun is assigned.

Keep PPD742 investigating until source access and the supported M1 profile actually complete. Retain the deferred740stall rather than repeating an unbounded attempt. A useful result is a ranked source-region/limiter diagnosis, a specific small candidate if justified and a component measurement plan. Source inspection alone does not supply timing weights. Runtime shader compilation/cache Task3 remains separate from this GPU execution-cost question.

## Focus/insight interpretation update

Owner confirms sustained foreground Club use shows no warning; occasional recurrence accompanies switching to Codex/hidden fullscreen viewer and reduced render rate, which recovers on return. Source deliberately background-yields (BackgroundYieldTime default40ms), while hidden/minimized/inactive rendering has separate early returns. Actual live flags/setting were not queried. Apple evaluates insights over a default5-second/half-frames window and retains the overlay by default10seconds, so warning appearance can lag relevant frames. Retain the preceding window and focus/visibility transitions in any future targeted collection. Treat this as a separate background-state observation, preserving the candidate checkpoint; do not require another broad or paired Club run.
