# Issue46 — Spotlight-shadow CPU work

Owner explicitly continues after the report checkpoint. Root owns canonical docs,
resource/pipeline integration and all build/GPU/runtime work. Independent test
and direct-shadow source worktrees have exclusive files. Keep69804 and prior
review apps intact; no source push approval is implied. Findings continue to push.

## PPD752 — Cached native buffer ownership

Current462171 has immutable native device/buffer ownership, already trusted by
buffer transfers, but binding/draw methods repeat the native device property call.
Add an accessor and meaningful same-device-facade/foreign-registry/pixel checks.
Freeze a fixture-only baseline before switching actual production checks; record
CPU thread time and encoding wall time around real encoder binds/indexed draws.
Setup/readback/commit/wait stay distinct. Benchmark cached rebinds and alternating
handles, retain all fixed observations/control drift/adverse results. No getter-
only loop or FPS extrapolation. Source review confirms same-handle cache exists.

## PPD753 — Adjacent direct opaque constants

Independent source experiment at462171 reuses immediately previous equal80-byte
constants only within direct static opaque runs, retaining every draw and current
merge conditions. Exercise equal and unique transforms plus run/visibility and
indirect boundaries. Preserve exact output and memory/completion ownership. Do
not integrate before separate native correctness/cost qualification. An added
comparison can lose on unique inputs; retain that result.

Both experiments derive from retained source/correlated profile evidence, not
current69804critical-path proof. Normal current-source CPU attribution remains
unknown; no broad three-scene baseline is assigned. Proposed fixes stay local.
