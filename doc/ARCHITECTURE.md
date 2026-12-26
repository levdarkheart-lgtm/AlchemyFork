# Rezium Viewer architecture

This guide maps Rezium Viewer’s native Metal renderer and macOS application code.
The transition audit inspected native baseline
`7f5668579b31c97e573bf9f12f522954b1da53f5`. Verify source at the commit under
review before changing a contract; dates and class names in historical reports
are not evidence that a retired implementation remains active.

## Platform and application owners

`indra/CMakeLists.txt` rejects non-Darwin, non-ARM64 and multi-architecture builds,
requires the SDL native window, and excludes the dependency's OpenGL example.
`indra/cmake/AlchemyTarget.cmake` sets the runtime floor to macOS 26.0.
[Building](BUILD.md) documents the separate toolchain requirements.

| Owner | Source and responsibility |
| --- | --- |
| Viewer lifecycle and scene | `indra/newview/llappviewer.cpp`, `llviewerdisplay.cpp`, `pipeline.cpp`: initialization, simulation, capture orchestration, frame publication and shutdown |
| Window, input, presentation | `indra/llwindow/llwindowsdl.cpp`, `llsdl_macos.mm`; SDL3/Cocoa input and one attached `CAMetalLayer`, with `ALMetalDevice`, `ALMetalFrameScheduler`, `ALMetalSurface` |
| Native GPU backend | `indra/almetal/`: device, commands, resources, target pools, pipelines, world/UI rendering, capture and reconstruction |
| Existing render-facing interfaces | `indra/llrender/`: texture/geometry/font/immediate interfaces adapted to native owners; names such as `LLImageGL`, `gGL` and `LLGLSLShader` do not establish OpenGL execution |
| Render policy | `indra/alrender/`: value-based resource inputs/plans, water field/height policy and other shared render semantics; actual native GPU allocation/commands live in native owners |
| UI and user features | `indra/llui/`, `newview/`, `llappearance/`, `llcharacter/`, `llinventory/`, `llprimitive/`; preserve widgets, XUI, avatar/content behavior and editing |
| Network, assets and CPU workers | `llcommon/`, `llcorehttp/`, `llmessage/`, `llfilesystem/`, `llimage/`: explicit request identity, cancellation, main-thread adoption and bounded ownership |
| Texture codec | `indra/llimagej2coj/llimagej2coj.cpp`: pinned PNJ2K floating-point pixel decode; OpenJPEG main-header parsing and encoding only |
| Media, audio and voice | `llplugin/`, `media_plugins/`, `llaudio/`, `llwebrtc/`; foreign CEF/media libraries and subprocesses have separate package/runtime qualification |
| Language tools | `indra/alscript/`: LSL/SLua analysis and studio support; `indra/lscript/` is the test-only Linden compiler/VM reference |

Rezium Viewer retains the networking, inventory, simulation, UI and media
systems inherited from Alchemy. Metal handles application-owned rendering.
Third-party notices remain in `indra/almetal/THIRD_PARTY_NOTICES.txt` and the
vcpkg dependency source records.

## App identity and profile compatibility

`indra/newview/CMakeLists.txt` sets the Mac bundle and executable names from
the configured channel. `indra/cmake/ViewerInstall.cmake` derives the app
identifier and installs `rezium.icns`. The default `Rezium Viewer` preview
uses its own URL schemes. Only an explicit release channel registers the
standard Second Life URL and document handlers.

`LLAppViewer` retains the `AlchemyNext` application directory and the existing
startup markers. The new bundle identity therefore preserves access to the
same preferences and saved logins. See [diagnostics](../docs/DIAGNOSTICS.md)
for log locations and profile overrides.

## Resource and completion ownership

Start at `almetaldevice.h`, `almetalresource.h`, `almetalframe.h`,
`almetalresourceplan.h` and `almetalworldresources.h` under `indra/almetal/`.
`ALMetalFrameScheduler::submit` commits a command and registers completion.
Submission success is distinct from GPU completion; failed commands are complete
for resource lifetime but retain a visible failure result.

Native generation leases and pool leases protect backing storage through every
encoded consumer, command abandonment and GPU completion. An Objective-C/native
resource retain alone does not protect a pooled allocation from reuse. Trace
acquire, encode, commit/cancel and completion retirement together before changing
ownership. Preserve the single upload/submission owner and bounded memory.

`ALMetalWorldGBufferRenderer` in `almetalworld.h/.cpp` owns world rendering and
explicit command batches. Its exactly-once settlement notification means native
commit succeeded or the batch was canceled; it does not mean the GPU finished.
Frame admission may wait for required older submitted work, never its own
unsubmitted work. `ALMetalShadowEncodingContext` owns the matching shadow encode
transaction. See the submission-owner, borrowed-target, completion, generation
lease and admission tests beside these owners.

## Frame and history transactions

`LLPipeline::applyRenderInputs` latches settings/resource policy before rendering;
callers consume the selected inputs rather than inventing an independent pass
configuration. `pipeline.cpp` and its native temporal include coordinate required
world work, post processing and presentation. Read their actual order for the
view being changed; main, shadow, probe, independent snapshot and UI redraw are
different transactions.

`ALMetalTemporalWorldHistory` (`almetaltemporalworldhistory.h/.cpp`) stores copied
previous main-world transforms and deformation poses. `beginFrame` and `stage`
create pending state. Only a successfully submitted required main world commits
history and jitter phase; preparation, cancellation, UI redraws, retained
presentation, probes and independent captures do not advance it. Pending reset
and origin/descriptor changes follow this same transaction. History is bounded
and does not retain simulation pointers or introduce a second GPU queue/wait.

SSR, reflection-probe and exposure histories have their own typed validity and
publication boundaries. Do not substitute one history's dimensions, generation,
receiver validity or completion state for another. The accepted water repair
specifically preserves receiver validity and has a scene-scoped owner result;
its failed predecessors remain evidence.

## Reconstruction inputs and displayed output

`ALRenderResourceInputs::MainResolutionMode` in
`indra/alrender/alrenderresourceinputs.h` defines saved choices 0–8:

| Choice | Current source policy |
| --- | --- |
| 0 | Native output resolution; default |
| 1 | Half-size linear reconstruction |
| 2–4 | MetalFX Spatial at 1/2, 2/3, 3/4 input scale |
| 5–7 | MetalFX Temporal at 1/2, 2/3, 3/4 input scale |
| 8 | Experimental native Aurora at 2/3 input scale, sharpening OFF |

These are rendering methods within the native backend. Requested settings are
not proof that a method executed. Capability/format/preflight failures can select
an effective linear/native path; log the actual method, reason and input/output
extents. Main reconstruction does not lower output-sized shadows or native UI.

`almetalspatialscaler.*`, `almetaltemporalscaler.*` and `almetalaurora.*` encode
on the existing command. Spatial consumes perceptually encoded post-display RGB.
Temporal/Aurora use HDR main-world inputs before tone mapping, copied jitter,
device depth, screen displacement and confidence/reactivity with explicit validity.
The Aurora adapter uses real opaque and final HDR plus glow. Verify storage/clip
Y, reverse-Z, depth extent, motion units and exposure conventions in source/tests.
Late failure after encode requires abandoning the enclosing transaction; choose
fallback before encoding when preparation permits it.

Optional reconstruction remains subject to retained quality bounds. PPD-610
foliage/settling failures were not erased by exact native-port parity; PPD-619
glass and PPD-624/630 water retain their own scoped acceptance histories. The
ordinary viewer snapshot path is independent and does not represent displayed
Temporal/Aurora output; use macOS screenshots/recordings for that comparison.
The [visual-regression skill](../.agents/skills/visual-regression/SKILL.md) preserves
stationary, motion and movement–stop cases separately.

## Native browser frame ingress

Approved issue20 integrates helper-owned IOSurface snapshots before the CEF
callback returns. The helper waits for its producer copy; the viewer retains
received storage through its own Metal copy completion without a viewer-side
wait. Per-browser bounded receive slots, send-right validation and retirement
reject stale frames. Odd content extents copy into the used rectangle of padded
media backing, with unused padding cleared. CPU paint retains its prior path.
Accelerated paint stays off by default. [The source-pinned CEF ledger](../docs/metal/work/active/issue-20-cef-accelerated-paint.md)
records actual loopback/Metal proof and unmeasured in-world/performance limits.

## Shader and decoder contracts

`indra/almetal/CMakeLists.txt` builds the packaged builtin MSL library using the
recorded compiler/options, including Metal 3.1. `almetalpipeline.*` and
`almetalpipelinecache.*` bind explicit shader functions, constants, vertex layouts
and attachment state. Generated Aurora reflection lives under
`tools/metal/aurora-native/`; source lineage and notices accompany the native shaders.
Missing fragment functions must fail validation, not silently produce a vertex-only
clear. Offline compilation and runtime source reload use distinct entry points;
PPD-629 retains the runtime dialect issue. Do not infer runtime reload success from
an offline metallib build.

PNJ2K 0.3.0 / C ABI 7 is the sole production texture pixel decoder. The canonical
build requires its pinned source, ARM64 floating-point archive, Rust 1.100.1 inputs
and matching provenance receipt. `getEngineInfo()` and the runtime
`JPEG2000 pixel decoder` log identify actual decode, separately from OpenJPEG
header/encoding support. Neither the source SHA nor an installed archive alone
proves the running viewer's decoder identity. OpenHTJ2K is retained only as a
test/benchmark reference, never a production runtime choice or decode fallback.

## Evidence and limits

[Testing](TESTING.md), [diagnostics](../docs/DIAGNOSTICS.md) and
[code quality](../docs/QUALITY.md) define separate checks. Static no-GL source
inspection does not prove process runtime behavior or foreign media behavior.
A compiler/fixture pass does not establish scene acceptance. A smaller CPU cost,
GPU command envelope, replay draw time or reconstruction component time does not
establish live world-production cadence or whole-viewer FPS.

Use the [issue index](../docs/ISSUES.md) for actionable work and the
[register](../docs/metal/POST_PORT_DEFECTS.md) for original evidence and acceptance.
[Archived architecture](../docs/maintenance/archive/port-architecture.md),
[upstream architecture](../docs/maintenance/archive/upstream-architecture.md) and the
[decision/evidence index](../docs/maintenance/ARCHIVE.md) retain porting knowledge.
Old GL ownership and transient-pool descriptions are historical; verify selected
native owners and live consumers before removing or replacing anything.
