---
name: visual-regression
description: Attribute unexplained Rezium Viewer rendering defects and compare displayed output against an accepted exact-build reference with matched scene, camera, settings and reconstruction path. Use for stationary, motion and movement-stop regressions; owner acceptance remains separate from fixtures.
---

# Displayed output comparison

**Owner requirement, 2026-12-03:** every viewer run includes continuous log watch
from startup through Quit/crash. For an existing session, verify its exact
PID/executable/log, scan existing contents, then follow new entries. Review
warning families, renderer failure counters and lifecycle during the run; retain
private raw evidence and report monitoring gaps. Classify expected messages only
from actual caller/context proof, never blanket-ignore timeouts or severities.
See [the maintained log-watch contract](../../../docs/DIAGNOSTICS.md).


Inputs: accepted reference and candidate executable/source hashes, selected scene
and PPD, graphics/Looks profile, camera, display/drawable dimensions and the quality
question. Prerequisites: `viewer-session`, macOS screenshot/recording capability,
private output directory; optional LEAP requires an interpreter with `llsd`.
Use [session reference](../viewer-session/references/session.md) for executable,
profile and live settings gates. No in-world login is implied by an offline task.

- Establish exact identity for each build; default reference is the accepted native
  viewer. Consult original upstream only when resolving its behavioral contract.
- Match actual effective controls, environment/EEP, camera, drawable/window size,
  display scale and streamed scene state. A preset label or file is intent only.
  Verify actual reconstruction/fallback execution and output extent through runtime
  diagnostics/status. `RenderMetalMainResolutionMode` intent alone cannot prove MetalFX or
  Aurora executed. Preserve native UI and output-sized shadow expectations.
- Before each scene capture run the helper's `observe`, `verify`, `gate` with fresh
  live observations. It checks exposed settings/position, not GPU execution or
  camera/dimensions. Add independently inspected proof for those missing inputs.
  LEAP lacks a region name; require real UI region proof or independently established
  global coordinates. Stop comparisons when any required input is uncertain.
- Use macOS window screenshots/recordings for displayed-output quality. Viewer
  snapshots can take a separate high-resolution path and omit reconstruction;
  label snapshot tests separately. Confirm the captured window belongs to the PID.
- Review stationary quality, continuous motion, and movement-stop settling as
  distinct cases. Preserve foliage/alpha coverage, accepted glass69520 and water
  receiver-validity69531 cases and their actual scene-specific acceptance bounds.
  See the [archive index](../../../docs/maintenance/ARCHIVE.md), water/glass reports
  and current PPDs; do not reopen rejected shader variants as accepted defaults.
- Compare pixels/recordings only after the scene gate. ImageMagick/ffmpeg may help
  crop, align and preview, but automated image scores and fixture replay are not
  owner visual acceptance or whole-viewer FPS. Keep adverse pairs and failed gates.

## Attribute the reported rendering defect before repair

For an unexplained owner-reported rendering defect, establish evidence from the
actual failing frame/pass before changing behavior. Obtain a matched known-good
control when available, including Native/Standard when the owner reports it works.
Use [metal-capture](../metal-capture/SKILL.md) to inspect the actual GPU draw and
attachments and locate the earliest incorrect producer. A screenshot or command
timeline alone does not establish which material/pass caused the pixels.

Compare the observed object/material, alpha/depth/stencil path and effective
mode/control matrix with the proposed mechanism. Source analysis and synthetic
counterexamples can establish independent defects; they do not establish this
incident's cause until those inputs and observed failure agree. A Native/Standard
result that conflicts with the owner's working control stops attribution. Resolve
the mismatch rather than changing the control or calling an unrelated reproducer
the reported defect.

An irregular intermediate mask or unstable shader predicate is not, by itself,
the cause of the displayed defect. Trace its contribution through subsequent
color, depth and composition passes to the final artifact, and establish why it
violates the rendering contract. Preserve an independently proved instability
without treating its repair as an incident fix when the visible defect persists.

Retain an established actual-frame diagnosis and reuse it when the same incident
and path remain applicable; another capture is not required for every follow-up
edit. This gate does not require GPU capture for unrelated source/ownership fixes
or ordinary UI layout edits. Diagnostic inspection and bounded instrumentation
may establish the missing evidence before behavioral repair. If capture is
unavailable, inspect the real tool/build/session constraints and prepare a bounded
remedy through `metal-capture`; do not substitute a guessed rendering change.

If an attempted fix breaks a previously working control, withdraw or locally
revert that attempt within the authorized scope. Preserve the candidate, failed
retest and PPD history, then return to actual-frame attribution. Passing fixtures
cannot override the adverse owner result. Preserve existing authorization and
the owner's current session; this gate grants no new login, relaunch, settings
change or publication permission.

Success: both identities, actual path/settings/camera/dimensions, observed stationary/
motion/stop result, private evidence references and separate automated versus owner
review status. If streaming, login or path proof blocks comparison, report that
specific limit and continue offline checks; do not fabricate a matched scene.

Cleanup: restore temporary settings/camera/window state as agreed and verify it;
close only owned sessions. Retain original private images/video and redacted
provenance; do not commit account names, coordinates or unreviewed captures.
