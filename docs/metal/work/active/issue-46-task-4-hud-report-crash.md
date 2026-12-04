# Issue46, Task4 — HUD performance-report crash

Status: **usable local workaround verified; crash attribution remains open**.
Owner explicitly prioritizes finding why report generation crashes and making
the report usable. Home-only normal profile, native
fullscreen and Midday; no exact camera/spot/avatar gates. The Home lighting candidate
is separately queued in [Task2](issue-46-task-2-render-passes.md).

Reuse PPD738/741 and [Home crash/capture evidence](../../research/issue-46-home-hud-report-20261202.md).
First check public Apple issues/release notes and first-hand independent reproductions,
then choose a controlled local reproduction or workaround. Preserve both distinct
crash signatures and all failures. No renderer change from a stack alone.

- [x] Search public reports and Apple release notes.
- [x] Verify the capture/API-validation wrapper workaround locally at Home.
- [x] Qualify a usable report-generation workflow with actual saved reports and
  document remaining attribution separately.
- Conditional fallback: if a wrapper-free session fails, stop at the original
  fault under a debugger and inspect exact device/pipeline/resource identities.
  This was unnecessary in the successful control; do not launch it automatically.

[Published findings](../../research/issue-46-hud-crash-workaround-20261202.md):
unchanged69791/source252/main-equivalent e05, PID38137, M1Max/macOS27.2.1.
HUD/Insights/encoder timing on, capture/API/shader-validation overrides absent,
saved debug-session gates false, viewer counters unarmed. Two30sHTML reports
complete at Home/fullscreen/Midday, then normal Quit/kernel absence. Actual
similar-attachment insight remains present; this is a diagnostic-workflow remedy.

Public native reproduction1083 closely matches738; no matching Apple public
acknowledgment/Feedback ID/fix found. PPD738 remains investigating; different
741shadow-pipeline crash did not recur but is not proved identical or repaired.
No renderer change or new general profiling round. Next selected implementation
is separately tracked Home Task2; preserve all report/trace scope qualifications.

No raw crashes/captures, credentials or scene destinations are uploaded. Push
sanitized findings continuously; proposed production fixes remain local pending
owner verification and authorization.
