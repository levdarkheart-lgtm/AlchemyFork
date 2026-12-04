# Issue 46 — HUD report crash research and verified local workaround

The unchanged viewer successfully generated **two consecutive 30-second Metal
HUD reports at Home** with capture and API-validation layers absent. HUD,
Insights and encoder GPU timing remained enabled. Both HTML files were saved and
listed by the HUD menu. The viewer then quit normally; kernel absence was
verified before offline analysis. This establishes a usable local report workflow,
not a renderer repair or proof that both earlier crashes share a cause.

Owner priority is crash diagnosis first, with the [Home lighting candidate](issue-46-home-frame-encoding-20261202.md)
tracked separately in [Task 2](../work/active/issue-46-task-2-render-passes.md).
[Task 4](../work/active/issue-46-task-4-hud-report-crash.md) owns this investigation.

## Public reports and Apple guidance

A [first-hand public report with a native reproducer](https://github.com/athei/mtld3d/issues/1083)
closely matches PPD-738's completion-queue/HUD texture-download stack. Its author
reports failure with Metal capture or API-validation device wrappers and success
without them, attributing it to a HUD wrapper mismatch. That is an independent
diagnosis on other hardware/OS, not Apple confirmation. No filed Apple Feedback
identifier is visible.

The bounded official-domain search found no matching Apple acknowledgment,
crash-specific workaround or listed fix. Checked public Xcode 27/27.1/27.2/27.3
beta and macOS 27/27.2/27.3 beta release notes and exact HUD stack/error searches.
This does not establish that no private Apple report exists. The Xcode 27 resolved
Hardware Memory Tagging plus GPU-capture launch crash is a different condition;
it is not evidence that an upgrade fixes this directly launched M1 session.

Apple documents [HUD report generation](https://developer.apple.com/documentation/xcode/generating-performance-reports-with-metal-performance-hud)
and [optional encoder timing](https://developer.apple.com/documentation/xcode/monitoring-your-metal-apps-graphics-performance).
Reports begin after a three-second delay. Frame encoding and Frame timing describe
the last report frame; other sections provide aggregate data, including a separate
since-launch shader table. Encoder timing uses
counter sample buffers, so the viewer's own stage-counter diagnostic stayed unarmed.
These are documented operating requirements, rather than an Apple crash remedy.

## Controlled local test

Host: M1 Max, 64 GiB, macOS 27.2.1 (26B131), Xcode 27.2 (27B52). Exact baseline
app **26.4.0.69791**, executable SHA256
`aa7ad6c053469f7e7a1465090f9a05176eb32e539794d8fe81ff5615396786e7`,
UUID `8FCFF4A0-5A05-3A4E-80E1-6D7A8A763CF0`, embedded source
`2521868948c34ceeabc6aee32a29540ba9f5ecf0`. Its entire application source tree
`d87cd79c3fd57c951e01a85609e3a82e40ba0e39` equals latest main
`e05edc92b665ff324b98b33909491c35ae307173`. No renderer, shader or selector change.
Prior qualification includes doctor, app/signature/ARM64 checks; runtime confirms
OpenHTJ2K 0.27.0 as the sole texture pixel decoder in this new session.

Normal saved profile and cache, direct Home login, no post-login navigation. Native
fullscreen is verified by **Exit Full Screen**, drawable 3456×2168; actively applied
Midday/daylight, Spatial input 2592×1626. No camera position or population recording.
The actual similar-attachment warning remains visible before collection.

| Condition | Failing retry, PID 34235 | Successful control, PID 38137 |
| --- | --- | --- |
| App/source, Home/fullscreen/Midday | Same qualified baseline | Same qualified baseline |
| HUD / Insights / encoder timing | Enabled | Enabled |
| Viewer stage counters / family split | Unarmed / absent | Unarmed / absent |
| `MTL_CAPTURE_ENABLED` | `1` | Absent |
| `MTL_DEBUG_LAYER`, shader validation | Removed from inherited launch environment | Absent; saved debug gates also checked |
| Requested report duration | 30 seconds | 30 seconds, twice |
| Result | PPD-741 crash; no saved report located | Both HTML reports saved; normal shutdown |

The control removes inherited `ALCHEMY_METAL_*` diagnostics and
`MTL_CAPTURE_ENABLED`, `MTL_DEBUG_LAYER`, `MTL_SHADER_VALIDATION` before launching
the exact executable directly, outside Xcode. It sets only HUD=1, Insights=1,
encoder timing=1 and HUD logging=0. `ALCHEMY_METAL_POST_FAMILY_ENCODERS` is absent.
Normal profile isolation/preset overrides are absent.

Checking environment alone is insufficient: `llappviewer.cpp:3294–3305` enables
Metal API validation when `DebugSession`, `RenderDebugMetalSession` or legacy
`RenderDebugGLSession` is true. All three are unsaved/default false here; no
preference change was needed. The new startup log contains no validation request.
A process `vmmap` check finds HUD/metrics interposition and no GPUToolsCapture
image, consistent with the missing **GPU Frame Capture Enabled** HUD label.
This is not a debugger inspection of every device's Objective-C class.

| Report | Menu selection UTC, before → returned | Saved HTML bytes | SHA256 |
| --- | --- | ---: | --- |
| 1 | 14:10:48.465 → 14:10:51.866 | 1,699,686 | `8aca327c8451d6cc9711224e6076cd7067a4c474ff35d3585fa2fb236f9c285e` |
| 2 | 14:12:00.600 → 14:12:04.398 | 1,689,864 | `2121e78f9228f9ae7d562ef5024bcc2ddb35a60225b361cc417b3fd43521aaf1` |

Report 1 records 612 frames / 30.00 seconds, range 3737–4349. Its last-frame
tables say frame 4350; preserve that reporter numbering discrepancy. The file
contains Performance insights, Frame encoding, Frame timing, labeled command
buffers/encoders and Shader compilation. The similar-attachment insight remains
present: the workaround makes the diagnostic usable; it does not remove that
rendering pattern. Top-labeled occurrence counts exceed this interval's frame
count and are not treated as independently qualified per-interval work counts.

Report 2 records 599 frames / 30.00 seconds, range 5202–5801; its Frame timing
table says 5803. The first report's raw Frame encoding section also lists three
main-lighting chains and 1,433 nested encoder tables, including image-upload
entries. These are literal entries inside that section, rather than embedded
scene imagery or another section. Despite Apple's documented last-frame scope,
the complete encoding listing cannot be equated confidently to Frame timing4350
or counted as that frame's work. Its reset/lifetime scope remains unqualified.

The named main chain itself is concrete: **depth-classified base-light → sky →
in-place point-light → in-place projector-light**, all color0=`0xeec` in this
report. Base/sky share depth/stencil=`0x376`; point/projector do not attach it.
Those are report-local identities, not portable texture IDs. This supports the
four-pass pattern already proved by the separate complete-display capture and
source map. The last-frame timing rows have rounded CPU values of
0.02/0.01/0.01/0.02ms; they do not justify a millisecond CPU saving claim.
Dependencies and merge safety remain established through that existing capture,
not through color similarity alone. The saved reports contain render-target and
Game Mode insights, without a high-CPU-encoding/MTL4 insight in this collection.

Normal Quit was requested at 14:13:28.223 UTC; kernel absence is verified at
14:13:39.810 UTC. This is an absence observation, not an exact exit timestamp or
collected process exit code. The complete 1,412,479-byte viewer log has 103
warnings and no ERROR/FATAL severity tokens. No new crash was observed.

## Interpretation of the two crashes

**PPD-738:** its exact original executable/IPS join establishes a CPU read fault
at 0x20 in AGX render-pass setup through `HUDUIDownloadTexture` on the Metal
completion queue, with no viewer frames. The public reproduction is a strong
signature/configuration match. Both local wrapper-free reports succeeded, which
supports the published workaround on this machine. It does not prove the internal
HUD object mismatch without inspecting that failing snapshot.

**PPD-741:** the later failure binds a shadow pipeline on the main thread through
viewer/GPUToolsCapture/AGX frames. It has a different signature and remains open.
It did not recur in this control, but one session with two reports does not prove
its root cause or long-term resolution. The exact baseline binary installs a
SIGSEGV handler with a clear-and-reraise branch, so its zero-code EXC_CRASH/FAR0
metadata does not establish a null dereference or preserve an original fault
address. Handler execution in that incident is not proven.

The test changes capture/validation configuration together; it does not isolate
the independent effect of each variable or prove invalid application resource
usage absent. Source review finds consistent application device/queue/layer
ownership, without a confirmed viewer unwrap or invalid pipeline. No speculative
resource, shadow or framebuffer change follows from these stacks.

## Working diagnostic route and next action

1. Generate HUD reports in a fresh launch with capture/API/shader-validation
   overrides absent and all saved debug-session requests false. Keep normal
   profile/fullscreen/Midday and HUD/Insights; encoder timing can remain on when
   application stage-counter buffers are unused.
2. Save the actual HTML report, verify collection metadata and inspect its
   named passes. Do not retry an identical failing configuration in a loop.
3. Use a separate capture-enabled fresh launch for a required GPU frame capture
   or API-validation test. Existing complete Home frame evidence remains usable.
4. If the wrapper-free workflow crashes, preserve the original first fault under
   a debugger and compare exact device/pipeline/resource identities. That fallback
   is prepared but was unnecessary in this successful control.

Usable report collection is locally qualified. PPD-738/741 remain investigating
pending stronger attribution/owner acceptance; no Apple acknowledgment, renderer
fix, FPS gain or whole-viewer stability claim. The separate Home four-pass
lighting candidate is next, using the existing source/dependency evidence and
these saved report tables rather than a new broad measurement round.

Private evidence is under `artifacts/metal/issue-46-hud-crash-20261202/`:
`home-no-capture-01/` retains launch/login/UI/wrapper/monitor/report hashes,
HTML files, logs and closure; `apple-known-issues/`, `crash-analysis/` and
`source-audit/` retain research, exact-binary signal analysis and source review.
Raw HTML includes a scene snapshot and is not uploaded; neither are raw crashes,
captures, profile data, scene destinations or credentials. Sanitized findings only.

Documentation validation: `python3 tools/metal/issue_index.py` exits0,
590 unresolved records/statuses unchanged. The first harness run rejects WORK's
181-line length; condensing the active summary to the180-line limit resolves it.
`python3 tools/metal/validate_harness.py` then exits0 (51 required files).
`git diff --check` passes. No rebuild/tool-source test is needed for these
documentation-only changes; prior exact-app qualification remains source-pinned.
