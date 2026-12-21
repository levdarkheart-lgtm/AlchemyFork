---
name: metal-capture
description: Inspect actual Alchemy GPU frames or bounded CPU/GPU recordings for a specific rendering or frame-pacing question. Use for failing draws/attachments, command ownership, coverage or replay evidence, not for every routine bugfix.
---

# Capture for a question

**Owner requirement, 2026-12-03:** every viewer run includes continuous log watch
from startup through Quit/crash. For an existing session, verify its exact
PID/executable/log, scan existing contents, then follow new entries. Review
warning families, renderer failure counters and lifecycle during the run; retain
private raw evidence and report monitoring gaps. Classify expected messages only
from actual caller/context proof, never blanket-ignore timeouts or severities.
See [the maintained log-watch contract](../../../docs/DIAGNOSTICS.md).


Follow the [owner's Apple-guided method](../../../docs/DIAGNOSTICS.md#owner-diagnostic-method--2026-12-02):
warning/finding → Apple guidance → relevant live CPU/GPU evidence → completed
Xcode replay/profile and Insights → actual pass/dependency/resource/source cause.
Once the required live captures are saved, normally quit the authorized test
viewer and verify exit before offline analysis. Keep it only for a selected live
diagnostic or owner direction. Use existing captures first; no arbitrary byte
abort supersedes the owner's available-storage direction. Continue the active
issue after an intermediate diagnostic rather than treating it as cancellation.

Inputs: diagnostic question, exact app/PID/executable hash/source, actual decoder,
settings/reconstruction path, scene/camera and existing recordings. Prerequisites:
Apple Silicon, Xcode Instruments/Metal tooling for collection; Python requirements
for selected offline analyzers. Read [diagnostics](../../../docs/DIAGNOSTICS.md) and
only the relevant [instrumentation](../../../docs/metal/INSTRUMENTATION.md) section.

1. Examine retained coverage first and decide what observation would answer the
   question. CPU samples locate running work; thread states show waits; Overview
   measures coarse live GPU families; bounded Metal System Trace diagnoses command
   overlap; a complete-display `.gputrace` locates resources/pipelines. Counter
   replay changes overlap and is not live FPS evidence.
2. Verify `viewer-session` identity, sole production PNJ2K pixel decoding and effective
   settings. Define duration, raw/export byte ceilings, startup/finalization/export
   deadlines and one retry boundary before collecting. Suspend builds/tests during
   measured comparisons. Respect owner login/camera/recording scope.
3. `python3 tools/metal/quiet_capture.py preflight` checks installed template/tools;
   `record --help` describes the bounded attach-only Overview recorder. Pass actual
   `--pid --executable --exe-sha256 --source-sha --output --seconds`, explicit caps
   and timeouts. It does not launch/login/set controls. `tools/metal/capture.sh`
   lists available tools; it is **not a recorder**. Detailed trace intervals are
   normally 2–5seconds; do not substitute unrestricted multiminute tracing.
4. Inspect actual exported first/last timestamps, gaps, dropped/truncated streams,
   process identity and native joins; requested seconds and saved bytes do not
   prove coverage. Preserve failed-capture receipts separately and state whether
   any useful evidence survives. Do not wait indefinitely on finalization/import.
5. Reduce using `quiet_diagnostic_summary.py`, `trace_submissions.py`,
   or `perf_compare.py` according to the actual format.
   Distinguish CPU work, blocked wall time, GPU command envelopes, measured GPU
   activity, replay results, presentation and completed new-world cadence. Report
   missing joins and collector perturbation. Use `gpu-validation` for a requested
   comparative performance/qualification claim.

## Actual-frame evidence for a rendered defect

Apply the [visual attribution gate](../visual-regression/SKILL.md) to unexplained
owner rendering reports. Preserve the authorized live session and first inspect
existing captures. Collect a failing GPU frame and a matched good control when
available; join the visible region to the actual frame, view, pass and draw.
A System Trace timeline locates submissions but cannot identify corrupted pixels.

Inspect the relevant draw's bound pipeline/shader variant and actually loaded
library identity, material/alpha mode, source geometry/transforms, viewport and
attachment dimensions/formats/generations, and depth/stencil/coverage state. Follow
the affected region through input/output attachments to the earliest incorrect
producer. Compare the reported working and failing modes on that path, including
the actual sampled resources; a matching source SHA or final-image difference
alone does not prove which shader or producer executed. Follow intermediate
irregularities through the actual color/composition boundaries: a matching depth
mask or predicate witness can prove an independent instability while leaving the
displayed artifact unexplained. Use same-pixel inputs/outputs for depth rejection;
neighboring depths alone do not prove the rejected fragment's depth. Keep raw resources and
captures private and record only the evidence needed for the question.

If the needed frame cannot be captured, inspect the installed capture tooling,
actual build/capture support and attach/permission constraints. Retain the exact
failed attempt and useful surviving evidence. Prepare the smallest bounded remedy
within existing authorization, such as a capture-capable candidate or scoped
producer observation, with a specific observation and stop condition. Do not
silently relaunch the owner's viewer, change the scene, or replace GPU frame
evidence with unrelated replay or timeline data. An alternative observation must
still link the actual failing draw's relevant input/output attachments to the
observed working and failing controls before supporting attribution.

Success: the stated question is answered with source-pinned coverage and honest
limits, or a specific bounded failure establishes which missing observation is
needed. Stop when the question is answered; do not automatically tune the renderer
or start a new investigation. A GPU envelope union is not hardware occupancy.

Cleanup: stop/finalize only the workflow's recorder, preserve failures and raw
private traces, restore temporary diagnostics/settings/shader changes and verify
hashes/values. Close only the session owned by this workflow if closure is in
scope. Raw captures, coordinates and account data stay out of Git and public uploads.
