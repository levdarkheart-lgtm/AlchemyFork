# Texture upload count Debug Setting

The owner authorizes a persistent Debug Setting with default32 after the
[16/32](issue-157-upload-allowance-20261221.md) and
[32/64](issue-157-upload-64-20261221.md) Home comparisons. This supersedes the
earlier instruction to leave the candidate default unchanged; it does not
authorize pushing, merging or releasing this new scope.

`RenderMetalTextureUploadsPerFrame` is an S32 control available through
Advanced → Debug Settings. It defaults to32, accepts1–64 and applies immediately
to subsequent upload admissions.16 retains the old count allowance;64 retains
the measured higher-count option. There is no new Rendering-menu checkbox.
Out-of-range values are bounded before unsigned conversion, and the control
shows its effective value. A temporary command-line override stays temporary;
normal Debug Settings changes persist through the existing control mechanism.

The loaded value is applied after configuration and before startup workers.
An existing control-change signal updates only the budget's count ceiling under
its existing mutex. It never resets current-frame usage, revokes credits, changes
byte/inflight/memory bounds or modifies drain. Raising can use the remaining
difference in this frame; lowering cannot erase work already admitted.
No settings lookup, new mutex, telemetry or logging is added to frame/admission/
completion paths. The selected value is logged only at startup or on change.

## Source and actual checks

The branch `codex/issue-157-upload-debug-setting` starts from current
origin/main632ce6150eecfa49333382cacfa606947a42423d. Measured branches and reports
are preserved, but the new product diff excludes the entire temporary recorder,
environment selector and texture-list probe. The Debug Setting is an explicitly
requested production tuning control, not retained experiment instrumentation.

Review app26.4.0.70250 embeds source
fb26627e07a536bec283f486c405c5d5e92a6371. Executable SHA256 is
244182608e0c5ee17d6322242d9ebaa6e12888db72fc46b2a3d608e16b846f40.
The built-in metallib is byte-identical to the earlier70257 comparison app.

- `tools/metal/doctor.sh` and canonical tests-profile configure/build of
  `alchemy-bin llcommon_tests` pass. A final configure/build refreshes provenance
  after the reviewed temporary-override correction.
- `tools/metal/build.sh test -V -R '^llcommon_tests/alnativeframebudget_test$'`
  passes6,714assertions/65cases: default/bounds, live raise/lower without refill,
  duplicate/stale frame protection, retained credit retirement and independent
  frame-byte/inflight-count/inflight-byte bounds.
- Two isolated login-screen checks verify actual PNJ, loaded default32,
  live32→64→16→1→64→32 readback and matching budget-setter log markers. A separate
  startup-only CLI0 becomes1 while the isolated saved16 survives normal Quit.
  No account login, scene load, camera calls or normal-profile edits occur.
- Both processes exit0 with kernel absence and complete byte-zero logs through
  Goodbye; raw watcher copies equal the entire emitted logs. Their watcher final
  classifications fail with `process_identity_unavailable` during the fast Quit.
  Preserve both failed automated aggregates: independent PID/FD/hash/exit/log
  receipts qualify only the named setting checks and complete log retention;
  they do not turn those watcher outcomes into passes. Fourteen warnings per
  isolated start/early Quit remain retained, not declared warning-free.
- `verify_app.sh` checks346ARM64 files; source/PNJ/SDK27.3/minOS26/notices and deep
  strict ad-hoc signature checks pass. Strict source audit scans3,678files with
  0blocking/925informational findings. Harness and diff checks pass.

No new FPS, visible-completion, GPU or interpolation claim is made. The local
build uses SDK27.3; its separate interpolation regression is outside this scope
and release CI retains the accepted SDK27.2 pin. No new in-world run is needed
for this control wiring; the earlier measured limits remain source-pinned.

Private evidence: issue-157-upload-setting-20261221. A durable signed review copy
is `/Users/dekstroza/Applications/Alchemy Upload Budget Review 70250.app`.
The original70235 normal-profile login viewer is restored as PID8275/watch8277,
with actual PNJ, no diagnostic environment and no world entry; its profile/cache
were untouched by the isolated checks. Main remains unchanged, and PPD864 stays
open/unfixed. Owner review of this new candidate precedes publication.

## Owner acceptance and publication authorization

After the review viewer launch, the owner explicitly requests main merge,
GitHub push and release. [PR160](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/160)
promotes this accepted scope. The actual owner session confirms default32 and
PNJ before world entry and later logs Goodbye with noERROR/FATAL; no manual64
comparison or additional loading-speed result is inferred. An independent
product-diff review approves the unchanged qualified source and cleanup.

This authorization supersedes the earlier local-only restriction for the Debug
Setting. Alpha27 uses the PR's immutable merge source and unchanged Xcode27.2
release workflow. Actual merge/run receipts are retained in Issue157; package
success is not inferred from dispatch. The separate PPD864 defect remains open.
