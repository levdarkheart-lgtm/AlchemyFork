---
name: metal-capture
description: Answer a specific Metal or frame-pacing question with bounded live recording or retained offline traces. Use when GPU/CPU timing, command ownership, coverage or replay evidence is needed, not for every routine bugfix.
---

# Capture for a question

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
2. Verify `viewer-session` identity, sole OpenHTJ2K pixel decoding and effective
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

Success: the stated question is answered with source-pinned coverage and honest
limits, or a specific bounded failure establishes which missing observation is
needed. Stop when the question is answered; do not automatically tune the renderer
or start a new investigation. A GPU envelope union is not hardware occupancy.

Cleanup: stop/finalize only the workflow's recorder, preserve failures and raw
private traces, restore temporary diagnostics/settings/shader changes and verify
hashes/values. Close only the session owned by this workflow if closure is in
scope. Raw captures, coordinates and account data stay out of Git and public uploads.
