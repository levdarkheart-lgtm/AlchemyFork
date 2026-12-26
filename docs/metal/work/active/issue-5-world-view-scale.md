# Issue #5 — Scaled world-view coordinates

[GitHub #5](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/5) · PPD-648.
The source starts from integration `748fd4c0b2` with the shared defect
registration `b61996b812`. Application source `cfe8613b0a21fec3855f84cb33f79765b5485517`
adapts [Alchemy 00bd8f56c99b](https://github.com/AlchemyViewer/Alchemy/commit/00bd8f56c99baffb86ad4ecc48d718b5982b1528).

Raw viewport changes still update native resource inputs, camera height and
aspect. Scaled bounds update independently using the display scale. The
existing signal receives the previous and new scaled rectangles and retains
its raw-resize notification. Display scale is independent of reconstruction
scale. The existing signal consumers position the stand/flight controls and
hide-beacon UI.

All 16 ASan/UBSan production-method checks passed on Apple Silicon. The
integration-base control fails five checks for the scale-only update,
notification and corresponding rays. The candidate covers center and
off-center picking, native/Spatial/Temporal/Aurora sizing, raw resize and
a repeated no-op. The actual ARM64 Release viewer-window translation unit
compiled. Existing resource-plan, picking-policy and cinematic mouselook
suites passed. Local logs are under `artifacts/metal/issue-5-world-view-scale`.
In-world picking and live fullscreen/Retina verification remain pending.
