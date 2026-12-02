# Issue 46 — Xcode M1 shader-profiler troubleshooting brief

This note can be shared with another AI or developer. It contains no account, credentials, scene URL or private capture. The actual capture and process samples stay local.

## Update — selected-pass profiling succeeds

In a fresh Xcode session, the existing main-base capture replays as exactly **one command buffer, one render encoder and one draw**, with the actual base geometry fragment and its13texture inputs/constants/depth. Medium/Overlapping profiling completes and displays **17.62ms**, source-line weights and activity pie charts. The same optimized source-recording library and macOS26deployment target are used; no tool/OS upgrade or renderer fix is needed for this successful test. This establishes a usable targeted profiling route, not the exact cause of the earlier full-workload failure. A fresh process and smaller command stream both changed.

The automatic selected capture predates the owner's settled-scene cue and is used here as a profiler/workflow test. A separate complete frame was captured immediately after that cue. Do not call the selected result a settled-scene baseline or a whole-frame/FPS result. Export with Embed performance data checked completes as main-base-profiled-loading.gputrace,3,886,603,885bytes. UI Stop returnsFinished; Xcode then quits normally and process absence is verified. The prepared tiny control was compiled but never executed and is now unnecessary for this successful route.

## Owner-requested retry — live inner attribution succeeds

A fresh new-session retry in Xcode75286 completes **18.09ms**. After processing,
the live shader editor's **Call Stack** and source gutter work: SSR91.07%,
trace87.71%, linear-depth58.30%; probe helper3.52%. Shader instruction costs
include59.325%WaitMemory and18.688%Sample; allocated/high registers214.
These are nested shader costs, not additive frame fractions or live FPS.
The depth consumer's wait attribution does not prove expensive matrix arithmetic.
[Exact live observations/procedure](issue-46-live-ssr-attribution-20261202.md)
retains source lines, tables and the loading-only qualification. No target/tool/
OS/renderer change is required for this directly observed live success.

The preceding replay-plus-Load saved data path crashes Xcode74805 in Apple
shader-profile sample processing (PPD744), with invalid/likely double-free.
The supported offline route can still expose counters; live inspection before
save/reload is the successful local handling route. It is not an Apple-published
fix or a guarantee against recurrence. Export of the successful retry completes3,878,088,475bytes with embedded performance data;
the successful live session remains open for inspection.

## Exact setup

- Apple M1 Max/64GB RAM; macOS27.2.1(26B131); Xcode27.2(27B52).
- Native ARM64 Metal viewer, existing pre–Metal4 command-buffer/encoder APIs. C++ Release executable69791 is unchanged before ad-hoc re-signing; source252186/code-identical main e05edc92.
- Optimized built-in shaders compile with `-std=metal3.1 -ffast-math -fpreserve-invariance -mmacosx-version-min=26.0 -gline-tables-only -frecord-sources`.
- The new source-recording library is41f54d5bb64689cddd416a0e6e92eb950b165a809580462162b60f16c32a065a. Exact same shader source17bbed935d17142d88e54cc37a497befa55d1451a65ec2ead5d0ce3f4c5578ab.
- One complete CAMetalLayer frame captured with Apple gpucapture. Capture enabled at launch; API validation, shader validation and HUD encoder timing disabled. No HUD report runs concurrently.
- Viewer is normally quit; process absence verified before Xcode replay.
- Capture10,990,230,557bytes:25command buffers,57render encoders,9compute encoders,15blit encoders,12,553draws,9dispatches. These are captured-workload counts, not a measured live frame cost.

## Exact Xcode procedure and failure

1. Open the saved gputrace and replay with Profile after replay unchecked. Same physical GPU/OS as capture.
2. Replay succeeds. Select the main base-lighting draw, API78501, in Alchemy main base-sky-point-projector encoder.
3. Bound pipeline is Alchemy HDR world base-light geometry pipeline. Fragment `almetal_world_base_light_geometry_fragment` opens correctly from MTLLibrary1/almetal_builtin.metal, line14235. Earlier missing-source failure is solved for this new capture.
4. Open assistant Performance view and click Profile: performance stateMedium, executionOverlapping. Profiling starts17:18:54.644UTC.
5. It reaches83%, then85%, with Collecting performance data / Profiling GPU trace: Running in background. No completed counter/source-line weights appear.
6. Two one-second samples show shader-profile streaming waits: collectGPUShaderTimelineData→StreamShaderProfilingData, coordinator semaphore/condition waits, PollAndDrain in GTMMappedBuffer::Allocate and paired PostProcessRawData in Deallocate. No compiler stacks sampled. High CPU did not prove useful progress; system reported73%memory free.
7. A previous Club trace remained at the same85%stage for over7hours. This new attempt is stopped after several minutes instead of waiting indefinitely.
8. Xcode Stop GPU Workload returns Finished running. Capture-close/accessibility calls then time out. A later Xcode main-thread sample is mostly its ordinary event loop; that does not prove a global Xcode application hang. The owned replay worker remains active after Stop; SIGTERM does not remove it within5s, scoped SIGKILL verifies absence. Unrelated idle replay services and Xcode remain preserved.

Question for another reviewer: what documented issue/workaround applies to this M1 shader-data streaming failure? Can a smaller selected-pass workload, corrected deployment target, supported profiling configuration or compatible tool version restore legacy M1 source-line profiling? Please distinguish a confirmed fix from a testable hypothesis.

## Internet findings so far

No exact public Apple report, acknowledged Feedback ID or verified fix was found for this85%/GTMMappedBuffer signature. Current Xcode27.2/27.3beta and macOS27.2/27.3beta release notes do not advertise a matching fix. This is a bounded search result, not proof no private report exists. Do not prescribe an update as an established cure.

Apple [Inspecting shaders](https://developer.apple.com/documentation/xcode/inspecting-shaders) documents source-line metrics on Apple4+ and recommends temporarily matching the deployment target to the profiling OS. Our26.0target on27.2.1 is a concrete compatibility variable to test, not an established cause of the stall. Installed gpudebug profile run requiresM3/A17+; it is not the documented M1 substitute. New shader-cost flamegraphs are also a different hardware path.

Apple [profiling configuration](https://developer.apple.com/documentation/xcode/optimizing-gpu-performance) supports Overlapping and Serial execution. Serial changes scheduling and is not live frame behavior. Shader editor Generate is another profiling entrypoint; neither that button nor counter filters are documented selected-draw collection bypasses.

A [firsthand recent report](https://github.com/pragyaangaur/VIctory-macOS/issues/221) on Xcode27.2/macOS27.2.1 describes a different M3Max/D3DMetal workload hitting the full-profiling command-count limit and receiving a lite result. This supports investigating capture breadth as a lead; our trace has not displayed that size-limit warning, and the report is not an exact reproduction or fix. An [Apple forum M2Ultra report](https://developer.apple.com/forums/thread/812342) concerns Metal4profiling crashes and says earlier Metal APIs work; our pre–Metal4M1 streaming wait is different. Do not conflate them.

## Controlled recovery path

The profiler remains required. The actual selected viewer pass now completes profiling and live inner attribution, so the prepared tiny standalone control is not needed for this successful route and was never executed. Investigate the observed SSR hotspot next; keep the full-workload and saved-import failures separate.

The existing main-base capture mode can later bound real shader work. It intentionally bypasses the selected frame's merged main-lighting batch, so it is suitable only for inner-shader attribution after verifying the actual pipeline/inputs. The normal complete-display trace remains the source of ordinary pass/dependency evidence. Deployment-target27 and Serial execution are controlled diagnostic variables, not fixes already proved. No production renderer/default change follows from this tooling work.

## Saved GUI attribution qualification

The embedded profile reopens with a saved17.11ms value, separately from the live17.62ms observation. It retains1CB/1render/1draw and attributes99.98%to the fragment entry point. The saved source-only view displays: **Per line performance data is not available due to missing debug info or deployment target is lower than device OS version.** At that observation, no reliable inner-helper breakdown had been read. The later owner-requested fresh live retry independently establishes actual inner-helper/line attribution; this saved-view warning remains a limitation of that saved session. This banner is disjunctive and does not by itself isolate the cause. The replay-plus-load-saved-data check subsequently crashes Xcode in shader-profiler sample processing; it cannot resolve the banner cause (PPD744).

Actual scoped draw counters include4,230,144fragment invocations,33.07sampler calls/invocation,17,087,710,000FS ALU instructions,14.33%FS occupancy,49.50%texture-cache miss rate,2.78GiB FS device reads and8.51GiB FS last-level-cache reads. LLC limiter/utilization67.63%andMMU24.77%are reported. These are diagnostic signals, not additive frame-time fractions or proof of a particular helper/cache cause; Xcode says No potential bottlenecks detected. Allocated-register columns are unavailable. All refer to the early selected/tool-validation draw.

A separate same-source optimized shader library is compiled with deploymenttarget27.2 and source/line flags, SHA86cab585df4a7a4384c0fe17f517e2b50a88f7b6743a5292473b5bf336c38e64. Source hash remains17bbed93. This is a prepared diagnostic variable, not a verified per-line remedy. The application/C++configuration was restored26.0 afterward; no shipping target or library changed.

## CLI compatibility retest

The saved export contains one embedded profiling session. Installed gpudebug session142 lists it, but `profile load` returns `success:false`: **profiling data was recorded on a device older than Apple M3 / A17 Pro**. Thus this installed CLI restricts legacy embedded loads as well as profile run, even though its manual does not state that load restriction. No CLI source weights/counters are obtained. The successful M1 data remain usable through Xcode's legacy GUI; use that route rather than repeating an unsupported CLI load. Session142cleanup/absence is retained separately.

The existing selected capture is one-shot and has no manual-ready/rearm hook. Its automatic frame626 is not a settled-scene capture. The owner-cue complete frame stays separate. A future owner-cue selected capture needs a deliberately implemented ready trigger; a timed20second warmup cannot establish owner readiness. A local opt-in ready-marker implementation is now integrated as aca00c8602 and in build/test qualification (PPD743). No source fix is pushed; no shipping renderer/default change follows.


## Capture finalization crash and fresh-process route

Controlled first-fault debugging of69793/aca catches745 inside Apple capture
residency-resource serialization at stopCapture: GTTraceStream_deviceObject reads
address0x8 from a null private stream input. The original viewer failure is
separate from the debugger's later explicit cleanup kill. Two ordinary-CLI→native
selected runs fail; a fresh native-selected-only run9829 completes stopframe984,
normal Quit0, exact1draw Xcode replay and fresh live31.40ms Medium/Overlapping
profile. SSR78.42% remains the largest named source region. Use separate fresh
processes operationally; causality and a resource-level fix remain unproved.
[Full evidence and limits](../work/active/issue-46-task-5-main-base-cost.md#fresh-selected-only-capture-and-live-profile).
No exact public Apple signature/fix/workaround found. No renderer residency change,
shipping target update or private upload is required for this successful route.
