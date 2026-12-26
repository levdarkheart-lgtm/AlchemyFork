# Issue106 — conservative eye-crossing light coverage

[Issue106](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/106) continues
the measured light-coverage sequence after the owner accepts Issue104 as
“resolved, onto the next one”. PPD-835 records this separate fallback before repair.

## Source and ownership

- New `codex/issue-106-eye-crossing-bounds` checkout starts from fetched
  `origin/main` d5a564a46b, then fast-forwards accepted Issue104 through
  `f4d4af11695494ed336d576a64fee12b6bf63224`. [PR105](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/105)
  carries Issue104 toward main; merge authorization remains separate.
- The accepted Issue104 application/build and original main checkout remain
  untouched. One separate issue106 checkout/build owns the next change.
- Root owns tracked source/tests/shared ledgers and canonical build. Independent
  read-only agents check geometry, saved input sizing and cross-view shadow semantics.
- Host remains ARM64 M1 Max/64GB, macOS27.2.1. Canonical doctor, shared-provenance
  OpenHT bootstrap, fresh tests configure/build, native tests and app checks pass.

## Bounded repair and qualification

The accepted helper retains a full viewport when any radius-cube corner crosses
the eye plane. A private CPU geometry prototype over saved main69883 constants
estimates seven narrower camera-outside projector rectangles: 22.0380 → 17.7886
summed viewport equivalents after Issue104, a 19.3% area reduction. Remaining
crossing point records belong to the existing camera-inside batch. Twelve crossing
projector cubes contain the eye and stay full. These are sizing hypotheses until
the production helper and conservative coverage controls reproduce them.

Keep camera-inside/uncertain/fullscreen fallback, existing positive-W bounds,
behind-eye rejection, no-far admission, selected light order/pass ceilings,
reflected-cookie coverage and lighting/shadow shader equations. Qualify exact
stored HDR/depth output with physical Metal tests across material/depth modes.
Captured constants with authored receivers are not actual owner-frame pixel parity.
Use matched complete native/live measurements for any speedup claim.

## First implementation and actual-helper CPU qualification

The new path specializes a certified canonical perspective W=-kZ. An expanded
cube's most-forward face gives finite extrema; its W=0 horizon numerator signs
give the signed infinite limits. Uncertain signs widen bounds. Clamp before
rounding/casting, retain storage orientation and one-pixel padding, and decline
empty/offscreen bounds instead of omitting lights. Positive-W legacy calculations
and camera-inside batching are unchanged; no positive-W cutoff or far plane is added.

Both callers pass Issue104's existing once-per-view certificate of the actual
bound inverse. An independent review caught the initial finite-singular-matrix
gap; this certificate closes it without per-light inversion. The first helper
was not built or run on GPU before correction. Shadow and cookie math stay intact.

The compiled actual-header CPU qualification reproduces42/42 baseline rectangles
and preserves Issue104's exact five omissions. Seven projector rectangles narrow;
the other32 remaining records retain old values. Projector area22.0380→17.8181
viewport equivalents (19.15% less); points remain3.04968. The earlier19.3% sizing
used larger full view-cone face clipping, which is not selected. Uncertified calls
preserve all44 old outputs. Fourteen conservative controls and3.49million seeded
volume/sphere/horizon witnesses find no misses, including visible positive W below
1e-4 and values down to approximately1.05e-37. Witness sampling is not a proof.

Private evidence: `artifacts/metal/issue-106-eye-crossing-bounds-20261212/captured-input-check/`;
`qualification.json` pins compiler/input/binary/header identities. Tested helper
SHA-256 `a71e6d8de1979a8fec77dad2277c0f238a5ba8d42bf21b6a8a93672fd9bbaa5c`.
Captured projection remains reconstructed from actual inverse bytes, not a separately
exported CPU matrix. No GPU or FPS result follows from these CPU checks.

Focused native regressions add side-offset positive lighting across both material
families, depth conventions and HDR modes, shadowed projector output controls,
and a legacy reflected cookie outside direct coverage with a zero-environment
negative control. All four focused suites pass25cases/12629assertions with API and
GPU Validation enabled. Owner acceptance remains pending; no push, merge or FPS
result for Issue106.

## Canonical build, application and native tests

Canonical full build exits0 at `9b7400990f`. The actual point-gather certificate
regression is committed as `0d46a8ec888b09f9c260ccf843ba91df32480e20`; a final
incremental build exits0 and refreshes the clean embedded source to that commit.
No production changes occur between those commits. Build69894 is
`build-Darwin-ninja-os-arm64-tests/newview/Release/Alchemy Native Review.app`.

Commands use `AL_METAL_DEPS_DIR` set to the main checkout's provenance-checked
`.cache/alchemy-deps`, `AL_METAL_MODE=tests` and
`AL_METAL_CHANNEL='Alchemy Native Review'` in the issue checkout:

```sh
tools/metal/doctor.sh
tools/metal/build.sh bootstrap
tools/metal/build.sh configure
AL_METAL_JOBS=6 tools/metal/build.sh build --target llrender_tests almetal_tests alchemy-bin
MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1 tools/metal/build.sh test \
  -R '^(llrender_tests/(allight_screen_rect_native_test|alpipeline_local_light_values_native)|almetal_tests/(almetal_main_lighting_renderpass_test|almetal_zero_lighting_test))$' \
  --parallel 1 -V
python3 tools/metal/audit_gl.py --mode strict
tools/metal/verify_app.sh '<candidate>'
codesign --verify --deep --strict --verbose=2 '<candidate>'
```

All commands pass. Tests: main lighting8cases/6126assertions, zero lighting3/641,
light bounds8/5761, actual gather6/101. New crossing bounds retain exact positive
point/projector output across PBR/legacy, forward/reverse depth and SDR/HDR. The
shadowed control changes output versus unshadowed, then matches bounded/full
exactly; reflected-cookie output is positive outside direct coverage, while the
zero-environment control is zero. Borrowed depth storage remains unchanged.
These color-only accumulation APIs do not bind depth/stencil; existing combined
main-lighting depth/stencil/cookie/shadow/cancellation controls pass separately.

Static app checks reuse the repository's existing release verification functions
for source, owned imports, compiled feature markers and OpenHTJ2K receipt/license
without inventing a release tag. All346 Mach-O files are ARM64; strict signature
verification passes and identity is **ad-hoc**, not Developer ID/notarization.
Main and owned media-host imports pass; native Metal, music, voice, OpenHT decoder
and OpenJPEG encoder compiled markers are retained. The selected engine marker
is `OpenHTJ2K 0.27.0 decode;`; no viewer is launched, so this does not establish
runtime decoder execution or a session-log result.

Executable SHA-256 `e320c96646dd5c759a472025751f9d691ee2d07434310bc49bc6079c41e761ef`,
ARM64 UUID `69BB2B12-F613-3EFE-A32A-D210D499E1B2`; no dSYM is generated. Packaged
metallib SHA-256 `034fa7316a42e26a6a011b9cc5142747d1ef989eabd1ab1c4b080fe92f11d9cd`
matches accepted Issue104's shader library byte-for-byte. Shader-source recording
is OFF in both builds. Build diagnostics retain duplicate-library linker warnings,
attribution notices and doctor's two macOS27 inventory deprecations, with no build
failure. Receipts/logs remain under the private issue106 evidence root.

## Captured-constant GPU qualification and retained failed controls

The first private run at0d46a8ec888b exits42:194016 assertions pass and one
positive-control assertion fails in the legacy Z=-10 cell. Earlier four explicit
zero controls retain exact HDR/depth and real encoded scissor area16128→6864;
the authored point control changes HDR. The selected captured-light baseline
nevertheless equals the finite seed, so the run is **failed**, not pixel-parity
acceptance. Raw stdout/stderr/telemetry and `run-1797111593823479000.json` remain
private under `captured-gpu-check/`.

The revised fixture retains constants and the eight original zero-control inputs;
its two positive cells use a smaller finite normal-half seed RGB1/1024,1/512,1/256
and alpha.75. Actual GPU G-buffer/HDR readbacks confirm receiver Z=-10.0000002235
and173legacy/209PBR RGB channels increase above that seed. Four individual captured
projector controls are also positive and match bounded/full output. This supports
finite storage/accumulation precision as the earlier fixture's cause; the exact
old-run instruction rounding is unproved because that run lacks raw exports.
An initial CPU estimate of extra albedo darkening was corrected by actual readback;
it is not a renderer defect or selected product change.

Two revised native runs pass462022assertions but their original strict receipt
check fails on one diagnostic contention drop each. All28 requested area metrics
are present and correct;214/214 commands complete. These partial receipts remain
`run-1797112119804723000.json` and `run-1797112249998850000.json`, together with
their stdout/stderr/telemetry and the exact prior private source/binaries.

The final bounded private capture changes only the collector's supported polling
interval1→100ms (ring8192), retaining every native/positivity/equality/zero-drop
gate. No production, constants, shaders or quality changes accompany it.

```sh
MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1 python3 <private-root>/captured-gpu-check/run-private.py
```

Final `run-1797112518340975000.json` passes: native exit0,462022assertions/1case,
10receiver cells, two combined and four individual captured positive cells, two
authored point controls, exact raw finite HDR/depth, all28 actual encoder area
records and zero drops/I/O errors. Seven draws/21vertices remain seven/21; in this
authored48x48 seven-light subset, encoded area falls16128→6864pixels. These are
CPU scissor metrics emitted by the actual encoder, not hardware fragment/quad
invocations. The full saved-resolution CPU result remains19.15% less summed
remaining projector area; do not substitute the subset percentage or infer FPS.

Private binary SHA-256 `b6948cd8c079698729bc9cb4c092d579da960202cf87c5132cf0262b33952a09`;
frozen constants SHA-256 `84a61630b1d90d91b1fbf7ab4e653acb6bbbe5d0d19ca6f2caa7035f81ab06bb`.
The private app uses the canonical byte-identical built-in metallib. It reuses
committed native fixture/production helpers with authored materials/receivers and
a white cookie. This is not actual owner-frame pixel parity, complete main-pass
replay, all-view qualification or a speedup measurement. Counter/validation
overhead and initialization duration cannot be reported as viewer/GPU FPS.

The local candidate is ready for owner review. Matched live output/cost, owner
acceptance and publication remain pending. No viewer run, push or merge is made
for Issue106. [Issue104 PR105](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/105)
remains separate: its documentation CI passes, but native CI fails during
Bootstrap/configure before viewer compilation; see the dependency block below.
No merge is claimed. Next: review69894 in the owner's matched scene/settings and
collect comparable complete-frame cost before a performance conclusion.

## Separate dependency bootstrap block — PPD-836

[PR105 native CI](https://github.com/levdarkheart-lgtm/ReziumViewer/actions/runs/49025851276/job/150798032681)
fails at21:44:57UTC in Bootstrap/configure, dependency164/169
`pffft:arm64-osx-alchemy-release@1.0.0`. The pinned
[Bitbucket archive](https://bitbucket.com/jpommier/pffft/get/v1.0.0.tar.gz) returns
HTTP410; vcpkg reports “Not a transient network error, won't retry”, BUILD_FAILED
and installation failure. Viewer/Metal compilation, CPU tests and static analysis
are skipped. Ninja was installed successfully; later unset-tool/compiler messages
follow the configure abort and are not an established primary cause.

The selected vcpkg submodule's `ports/pffft/portfile.cmake` pins that source/ref
and SHA512. Local canonical builds pass with existing dependency caches; this does
not prove an uncached bootstrap can retrieve the unavailable archive. The missing
prerequisite is a retrievable, provenance-verified pinned PFFFT source archive or
an independently qualified port adaptation. This external dependency block is
recorded before repair, separate from the accepted Issue104 renderer and local
Issue106 qualification. No dependency, fallback decoder, CI rerun or main change
is made in this task.

## Separate shadow-slot lead requested by owner

The claim that a behind-eye projector can retain a shadow slot is source-grounded.
Issue104 rejects lighting draws at `renderMetalWorldProjectorLights`; the earlier
`updateDeferredLightTraversalState` still uses broad AABB/priority selection and
`generateSunShadow` keeps current slots through fade/hysteresis. An occupied slot
still performs ordinary-view caster cull/sort/cache-key work. A GPU map redraw is
conditional on caching disabled, invalid slice or changed cache inputs, not merely
slot occupancy. Probe faces reuse retained main-view spot maps, so main-camera
invisibility alone does not establish that the map has no consumer.

The three captured behind-eye projectors all have shadow channel zero; the two
shadowed projectors are different draws. No residual shadow-map GPU cost is
attributed to those repaired draws. This remains a separate source-grounded lead:
prove slot/view/cache/caster/consumer relationships before changing map refresh,
slot replacement or fades. Issue106 changes none of those owners.


## Owner acceptance and authorized integration

On12December2026 the owner explicitly approves the cumulative104/106/107 fixes,
main merge and push. PR108 merges expectedb20ec86d7a at eea7777db4826914698cf6c5b7f810c3a5453b40. Docs CI passes; native CI is still running at merge, not a pass. The later69898 session includes this unchanged production helper; its measured probe delta is not independent106 FPS attribution.
No branch protection or matching rules requires these checks; none is bypassed.
Historical pending/rejection/failure text above records its earlier boundary;
this acceptance supersedes only the named repair scope. PPD836 remains open.
