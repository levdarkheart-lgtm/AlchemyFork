---
name: viewer-diagnostics
description: Triage Rezium Viewer session logs and macOS crash reports using retained evidence, source and known issues. Use for startup, warnings, crashes or lifecycle diagnosis; do not collect performance traces by default.
---

# Bounded diagnostic triage

**Owner requirement, 2026-12-03:** every viewer run includes continuous log watch
from startup through Quit/crash. For an existing session, verify its exact
PID/executable/log, scan existing contents, then follow new entries. Review
warning families, renderer failure counters and lifecycle during the run; retain
private raw evidence and report monitoring gaps. Classify expected messages only
from actual caller/context proof, never blanket-ignore timeouts or severities.
See [the maintained log-watch contract](../../../docs/DIAGNOSTICS.md).


Inputs: symptom/question, app/build identity, session times/profile and available
logs/crash reports. Prerequisites: Python3 and read access to retained evidence;
macOS is needed only to discover current process/report locations. Read
[diagnostics](../../../docs/DIAGNOSTICS.md) for paths and interpretation.

- Verify that the log belongs to the specified executable/source and session.
  Isolated runs use their receipt's `viewer.log` or `profile/logs/Alchemy.log`;
  ordinary sessions derive paths from startup output and open files. Find crash
  reports under the current user's DiagnosticReports and correlate time, process,
  binary UUID and dSYM. Names and a coincident timestamp alone are insufficient.
- Reuse retained logs/receipts first. `python3 tools/metal/viewer_logs.py "$LOG"
  --output "$RESULT"` gives a bounded severity/lifecycle census with no raw log
  text/path in the default result. It analyzes a tail, reports omitted bytes and
  hashes that analyzed tail. `--include-examples` produces only preliminary
  redaction; inspect every example manually before sharing. Keep originals private.
- Trace significant warnings/failures to their actual producer and lifecycle.
  Search [current issues](../../../docs/ISSUES.md) and retained PPD history. Record
  confirmed defects before a repair; separate causal proof from plausible
  attribution and inherited/noisy messages. A decoder name mention is not proof
  of the actual sole pixel decoder; inspect complete runtime/build provenance.
- For native diagnostic JSONL use `quiet_diagnostic_summary.py --help` and the
  retained schema/coverage record. That script reduces evidence; it is not a
  profiler. Request a new bounded `metal-capture` only if the question needs it.

Success: concise symptom, exact scope/identity, relevant source/PPD links, observed
failure/lifecycle, confirmed cause versus hypotheses, and one specific next action.
Disclose missing/rotated/truncated logs, unmatched UUIDs and unavailable metrics.
Failure: preserve receipt and explain what evidence cannot answer; never turn an
empty search or a successful build into a runtime pass.

Cleanup: read-only by default. Keep raw logs/crashes/account data private; publish
only reviewed redacted summaries with hashes/provenance references. Do not purge
logs, reset caches/settings or terminate a viewer merely to simplify diagnosis.
