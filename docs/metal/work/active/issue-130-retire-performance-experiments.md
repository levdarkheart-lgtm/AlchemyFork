# Issue130 — retire three performance experiments

Owner decision15December2026, including the later explicit Half SSAO correction:
remove Half SSAO, Coarse Exposure Meter and Unshadowed Projector Batching.
Scoped branch/push/PR/main merge/closure and the following GitHub release are
explicitly authorized. This supersedes earlier retention; no proved useful
performance gain is being claimed.

Branch `codex/issue-130-retire-performance-experiments` starts at main
`6ccbea2223c5dd70749f1eab8ec4dca8aa7a36ef` after pool PR129. Preserve always-on
shader-array and automatic MetalFX Temporal pool behavior. Unaccepted interpolation
repairs remain on their local checkpoint, excluded from this production work.

Remove exclusive saved settings/menu/Full-Half UI and preset plumbing, runtime
admission/profile fields, native resources/cookie arrays/PSOs/paths, Half AO
upsampling/batch shader entries and dead exclusive fixture coverage. Retire old
saved names through the existing startup tombstones. Keep the supported SSAO
enable checkbox and existing full-quality routes: combined full-size AO/sun map
and both original blurs; full exposure meter with depth/normal/water/history;
scalar projectors with cookies/shadows. Preserve shared resource/format/ABI,
cancellation, probe fusion and unrelated point-light/culling work.

Original evidence/failed attempts stay in [Half SSAO115](issue-115-half-ssao.md),
[projector117](issue-117-projector-batching.md) and [combined119](issue-119-combined-experiments.md).
Private captures and frozen old experiment verifiers remain historical evidence,
not qualification tools for the retired implementation. No raw evidence upload.

Implementation is split into exclusive native owner, shader and test worktrees
from the same main, with root owning newview integration. Root alone owns the
canonical build tree and physical GPU checks. Helper worktrees are temporary and
will be removed after clean committed integration; checkpoint/history remains.

Qualification pending: combined canonical ARM64 viewer/tests build; full light-map,
BASE/probe/main-lighting/exposure GPU checks with API/GPU validation; graphics
preferences/preset/lighting-settlement CPU tests; stale production-reference search;
app source/signature/decoder provenance; harness, portable and strict owned-boundary
checks. Existing independent negative-fixture failures from issue127 remain
recorded; no new FPS or live-scene colour certificate is inferred.
