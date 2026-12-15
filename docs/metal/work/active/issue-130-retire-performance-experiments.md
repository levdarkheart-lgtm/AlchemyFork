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


## Combined qualification — 15 December 2026

Integrated core `781fe534ac17244b48035b696c185b2575667be1` removes about1700
lines across31files. Root newview cleanup and three exclusive helper commits
are integrated. Helper worktrees were verified clean and removed; commits and
review/evidence receipts remain preserved. Three independent reviews find no
missing consumers or interface/resource/preset blocker.19 MSL source checks
retain Full blur bodies/tap order and all unaffected shader regions; scalar
projector bodies and208/336/240-byte uniform contracts stay unchanged.

Actual command `tools/metal/build.sh build --target alchemy-bin almetal_tests
almetal_light_map_normal_tests alrender_tests alnative_graphics_preferences_tests
algraphics_preset_roundtrip_tests newview_tests` passes421steps on M1Max.
Offline builtin MSL compilation also passes with the canonical Metal3.1/math flags.
Twelve focused CTests pass with `MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1`:
8native groups total5392233assertions/40cases cover Full light-map normals,
BASE response, scalar main/projector/cookie/shadow/classic transactions, probe
candidates/fusion, exposure transitions/water and HDR finite controls. Retained
18 signed-infinity SH negative assertions pass. CPU resourceplan3584/34 and
lighting retry/cancellation1741/5 pass; preferences1107 and presets333checks pass.
Full raw CTest output is retained privately; no API/GPU validation error or
warning appears. No performance or live-scene colour measurement was requested.

Portable suite287 tests passes with one existing skip. Its initial invocation
inherited the review build channel and failed the default-channel fixture; the
complete rerun with build-only environment overrides removed passes, with no
product/test-code repair. Initial failure remains private. Harness51files,
strict owned-GL audit and complete-diff checks pass. Production search finds
zero retired native/shader symbols; saved names remain only in startup
tombstones and absence assertions. Old presets/Includes cannot revive them.

App70020 embeds781fe534ac;346 ARM64 slices, deep/strict ad-hoc signature and
executable UUID checks pass. Executable SHA256
`a97dccb52ab9aedf1e22220779b7c4ddf00374a0941cf5714cf37b5ece760baf`;
builtin metallib `0f5bc2baaa0acff13009ba1ad895489402143d109ad0d55acac056e4691dbde2`.
Supported pinned OpenHTJ2K bootstrap/provenance is retained; no new viewer login
or runtime decoder observation is claimed. No Developer ID/notarization or
whole-product release-gate claim. Prior independent HDR-negative/function-constant
fixture failures remain recorded under issue127; those owners/tests were not
changed here. Source-qualified receipts and all raw evidence remain private.

Owner explicitly authorizes this retirement/main merge and final GitHub release.
After merge, dispatch Alpha18 against the exact merged SHA with publish=true,
record its actual run/inputs, then reconcile accepted main into the local
interpolation working branch. Do not push unaccepted interpolation repairs.
