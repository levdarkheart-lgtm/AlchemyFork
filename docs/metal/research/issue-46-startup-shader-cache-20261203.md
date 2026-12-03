# Issue 46 — Stop purging native shader archives during mirror startup

A normal startup was clearing the viewer's native pipeline archives from an
inherited mirror workaround. The local candidate removes that automatic purge
while retaining the mirror reset, deferred program rebuild and session latch.
**The exact candidate preserves its archives through a warm startup and publishes
a ready mirror.** Owner visual review remains pending; no FPS or compilation-time
improvement is claimed.

## Actual cause and scope

A breakpoint in qualified control source
`736eb169d68528bdfdeb31f374d51e2bdc86ff7f` catches this main-thread stack:

```
LLShaderMgr::clearShaderCache()          llshadermgr.cpp:65
LLHeroProbeManager::update()            llheroprobemanager.cpp:98
display()                              llviewerdisplay.cpp:1911
LLAppViewer::doFrame()                  llappviewer.cpp:1675
```

Live controls show both `RenderShaderCacheEnabled` and
`AlchemyRenderMirrorShaderReload` enabled. The latter defaults true and runs once
after PRECACHE when mirror resources are planned. Clearing invalidates native
archive writers and removes cache files. It does not publish mirror radiance or
replace active pipelines. Reset and deferred Programs reconciliation perform
those separate renderer operations.

There is also legitimate compatibility pruning: cache keys include application
build version, library, device, OS and validation configuration. Older files
missing after a different build do not alone prove wasted compilation. The
breakpoint and purge log establish this separate automatic purge directly.

Original history (`ae7658de24`, `841f722be8`, `e564ebf8e9`) leaves the reset/rebuild
requirement unresolved; native readiness/publication work preserved it. Therefore
remove only the disk-purge call. Original patch `8f70cf5a96`, integrated locally as
`ae0276a964116d39f617a83ed3453a620c89266a`, changes two files: that one executable
call plus comments and the setting description. Guard, default, reset, Programs
request and latch are unchanged. Explicit user purges, native cache invalidation,
compatibility pruning, shaders and rendering settings are unchanged. Independent
source/history reviews accept this scope. PPD760 was registered before repair.

## Exact applications

Both have shader library SHA256
`b918e697a6ca4c288278973840e2a6e63002e64ce715ea7c34804f3e718719c0`.
Version alone is insufficient to identify an executable.

| Role | Source | Version | Executable SHA256 |
| --- | --- | --- | --- |
| Control / selected755 source after756 cleanup | `736eb169d6` | 26.4.0.69824 | `b2b1e357247c38c690c0a85e89485eda3339cb67cc99b86f6854dc14464350fd` |
| Cache candidate | `ae0276a964` | 26.4.0.69825 | `8d00496235442caee974b52ecd20e79685389047295e9d234118c2d386e9668f` |

Control UUID is `5489082F-D59E-35AF-BBD0-D6A6828FCCE0`; candidate UUID is
`A3157A05-FC96-3D93-A746-71DECEDB82D8`. Canonical control build passes in632.902s;
candidate app and four test targets build in124.102s. Both strict signatures and
346 ARM64/zero-invalid slice checks pass. Proposed source stays local.

## Native checks

Exact frozen test binaries and production library are retained with hashes.
No capture or HUD is active in these tests.

| Check | Assertions | Cases |
| --- | ---: | ---: |
| Archive disk hits, misses, persistence, purge ownership | 5,905 | 6 |
| Instrumented pipeline archive bypass and pending output | 882 | 1 |
| Shader reload and actual native mirror output | 319,369 | 10 |
| Mirror publication and probe readiness source bodies | 632 | 11 |
| Hero capture-readiness boundary | 116 | 5 |
| Render-input reconciliation and resource planning | 3,776 | 51 |
| **Total passed** | **330,680** | **84** |

Disk-hit tests use Metal API validation with shader validation unset. The actual
recreated-device receipt reports render_hits=1, compute_hits=1, misses=0. The
instrumented case runs separately with shader validation enabled, where persistence
bypass is expected. Other native rendering checks use API/shader validation.
Do not confuse native test hits with a measured viewer cache-hit rate.

Apple documents [archive creation and descriptor reuse](https://developer.apple.com/documentation/metal/creating-binary-archives-from-device-built-pipeline-state-objects)
and [fail-on-archive-miss validation](https://developer.apple.com/documentation/metal/mtlpipelineoption/failonbinaryarchivemiss).
The existing implementation and tests already provide these mechanisms; this
repair adds no compiler API migration or new cache framework.

## Focused normal-profile runtime

The control and both candidate starts use the saved normal profile, actual
OpenHTJ2K0.27.0, Home, native fullscreen, active Midday and75%Spatial
2592×1626→3456×2168. Main lighting, shader cache and the retained mirror workaround
are live-enabled. HUD/encoder timing remain on; capture, validation, stage counters
and family-split diagnostics are off. No camera position or avatar count is recorded.

| Start | Archives before launch | After startup, before Quit | After normal Quit | Purge log |
| --- | ---: | ---: | ---: | --- |
| Control | 10 | 0 | 2 | Present; actual mirror caller captured |
| Candidate, first start/new version | 10 | 0 | 2 | Absent |
| Same candidate, warm start | 2 | **2** | 2 | Absent |

The first candidate's zero after startup is consistent with a new compatibility
version and shutdown-only persistence. The decisive retention check is the exact
same candidate's warm start: both first-run archives retain identical names,
sizes, modification timestamps, inode identities and SHA256 values through
startup and mirror publication. This proves file retention, not a live hit rate
or compiler-work reduction. Files may legitimately gain pipelines at later flush.

A private, exact-UUID/static-layout-qualified LLDB reader observes selected
scalars without target getters, expressions, JIT or aggregate spatial reads.
Both candidate starts show:

- Fixed local/current Midday identity verified; debugger explicitly detaches and
  the process resumes.
- Startup latch and resources initialized, reset false.
- Radiance capture complete and ready, published owner present, heroProbeCount1.
- Resource epoch2 equals published epoch2.

These are actual initialization/publication observations, not mirror-pixel
parity or full parameter-equivalence proof. The native output tests are separate.
Normal Home world/UI/worn-HUD rendering is visibly observed in both starts;
owner review of visible mirrors and broader scenes/environments remains pending.

Normal Goodbyes are01:51:55Z control,02:01:09Z first candidate and02:04:24Z warm
candidate. Kernel absence and zero ERROR/FATAL lines are verified after each.
No viewer remains running for offline work. Restore only missing backed-up older
archives after the warm check; do not overwrite current files. No raw capture,
account information or private scene data is uploaded.

## Review checkpoint

Keep69825 and its hash-guarded normal-profile launcher under the private
`issue-46-mirror-cache-20261203` candidate folder. Earlier apps and the rejected756
research app remain intact. Private logs, native receipts, cache manifests,
breakpoint stack and reader evidence remain under ignored `artifacts/metal/`.
PPD760 is ready for owner review, not closed or approved for source publication.
The broader shader-stall question and issue46 remain open. No broad baseline
rerun, universal warning removal, isolated GPU saving or FPS gain is established.


## Actual viewer archive probes — separate private diagnostic

A final focused follow-up reads the existing cache statistics once, immediately
before the normal shutdown flush. Private diagnostic source
`c459d796a176136a4f228326dbd7b3eda5a3a9f9` adds19lines in `llviewerwindow.cpp`
(including an include); it makes no rendering, settings, per-frame counter or
resource changes. Independent ownership review confirms this is the same device
cache configured for main rendering and that it survives renderer cleanup.
The cache's existing mutex protects the read. The69825review app is untouched.

Diagnostic69826 exe SHA256 is
`7fa53da8891fe181657679c48f9704f46ac91122183893ee5bfff6ecf1bc9784`,
UUID `263459F5-D8FF-33C3-A7F3-4BF4D474D362`, with the sameb918 library.
Canonical build40.822s, strict signature and346ARM64 checks pass. Two focused
normal Home/fullscreen/active-Midday/75%Spatial starts use the exact same app;
OpenHTJ2K0.27.0, cache/workaround enabled and ready published mirror/epoch2 are
verified. Both quit normally without ERROR/FATAL, at02:21:56Z and02:25:25Z.

| Existing helper counter at shutdown, before flush | Cold | Warm |
| --- | ---: | ---: |
| Disk archives loaded | 0 | 2 |
| Render archive hits | 1,742 | 2,090 |
| Compute archive hits | 30 | 45 |
| Archive misses | 363 | **0** |
| Total counted archive probes | 2,135 | 2,135 |
| Archive errors / shader-validation bypasses | 0 / 0 | 0 / 0 |
| Current cache generation | 1 | 1 |

Enabled=1/read_only=0 in both. The warm run's loaded_from_disk flag is true.
The logged render/compute keys match actual files; cold post-Quit, warm
post-startup and warm post-Quit manifests match exactly. Both pre-flush
serialization counts are0; the snapshot excludes the save immediately following.

A hit increments only after successful native
`MTLPipelineOptionFailOnBinaryArchiveMiss` creation. Thus **every one of the2,135
counted warm helper probes hit an archive**, supplying actual viewer reuse
evidence beyond file retention. Cold hits include reuse accumulated in that
process without a disk archive. Counters accumulate through the helper lifetime;
they are not unique PSOs, startup-only events, frames, draws or compiler calls.
Equal totals do not prove identical probe sets. MetalFX/internal system-cache
activity is outside this helper. Misses may still benefit from Metal's system
cache; do not turn363→0 into363avoided compilations or a timing/FPS claim.
These observations belong to the separate69826diagnostic, not telemetry emitted
by the retained69825review app.

Raw logs, reproducible reducer, identities and all manifests remain private in
`artifacts/metal/issue-46-mirror-cache-live-stats-20261203`. Independent reduction
accepts these counts, keys and inference limits. After collection, restore source
exactly toae0276 and rebuild without the diagnostic (39.554s/exit0). The restored
executable has no diagnostic marker; the retained review app hash remains8d004962…9668f.
No viewer remains active, and only missing older backed-up archives are restored,
without overwriting current files. No shutdown diagnostic is selected for shipping.


The restored build-tree app also passes strict signature/346ARM64 checks. It is
69825/sourceae0276 with new relink SHA256
`d5afa9a0f6009c4a9dcb8ceab1e34007ecca0ad236e984462507c1dc5b03ea91`,
UUID `E842C7B2-D2A1-38DB-B1EC-C5FD3BED167A`. This is not substituted for the
retained/live-qualified8d004962…69825review app. No fresh world result is attributed
to the restored relink. Exact source and diagnostic-marker absence are verified.
