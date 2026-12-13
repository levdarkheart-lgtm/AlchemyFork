# Issue117 — crude-first unshadowed projector batching

[Issue117](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/117) is the
owner's second ordered screen. Class2: shared pixel setup and one fullscreen draw
for up to16unshadowed projectors, radius rejection first per light and cookie
arrays. No point-light/tile batching, shadow-map policy or unrelated probe work.

## Baseline and opportunity before code

New isolated codex/issue-117-projector-batching starts at fetched origin/main
d87ea8e62dd83db60fc43d79047c97c9dbdf234f. It includes accepted104/106/107 and the
merged PFFFT source repair111. Local main9c3e is an ancestor; only PFFFT port files
differ, with no omitted accepted renderer changes. Half115/PR116 remains preserved
on its separate branch, defaultFull/unmerged. The careful Half run has no
demonstrated FPS gain versus the older baseline and a changed probe shader path;
its ambiguity is not a new selected probe optimization. This screen uses Full
SSAO from the accepted renderer as an independent reference.

Before code, the owner was told the retained unshadowed-projector replay
allocation is about6.24ms after excluding now-culled behind-eye draws. It
predates tighter bounds and is not an exclusive current live stage cost.
Eliminating that historical allocation is an optimistic ceiling above the3ms
opportunity cutoff; current batching savings are unknown and may be much less.
Exposure's2.09–2.30ms ceiling remains below3ms and that step stays skipped.

## Crude scope and ownership

One nonpersistent default-OFF control RenderMetalBatchUnshadowedProjectors in
Develop/Render Tests. Root admits ordinary main HDR/Standard/nonclassic only;
auxiliary/snapshot/scaled views keep the original route. Shadowed lights and
points remain unchanged. Batch only consecutive compatible unshadowed groups,
up to16, retaining each light's original screen_rect mask and scalar order at
fallback boundaries. Radius rejection precedes per-light cookie work.

Cookie contents cannot be cached solely by resource identity/generation:
ALMetalTexture::upload does not itself issue a resource generation. The crude
path therefore refreshes compatible cookie mips before the render encoder into
completion-owned reusable array storage. Copy costs stay visible in frame
interval; they are not presumed free. The pool is bounded, avoids overwriting
in-flight readers and has no new steady-state allocations after warmup. Size,
format/mip, pool/capability or optional-PSO failures use the original route.

Root owns newview callers/UI/profile context, docs/CMake/build and all execution.
Agent projector_batch_native exclusively owns world.h/cpp and builtinMSL; agent
projector_batch_tests owns main_lighting_renderpass_test.mm. One root build owner;
no author GPU/performance/launch work. Host doctor and pinned public bootstrap
pass. Configuration is preparation only; final source pin/build/tests are pending.

Native implementation and two focused correctness cases are authored. They cover
17-light splitting, actual shader/draw reduction, eight HDR material/Z/normal
cells, same-identity cookie refresh, shadowed/SDR/non-main fallback, exact borrowed
stores and repeated cancellation beyond the eight-entry pool. These cases are
unexecuted at the source-review checkpoint; 1x1 cookies do not certify all mip
chains/layouts or full-scene display error. Harness, XML/unique setting keys,
strict GL source audit and diff whitespace checks pass. No cost harness ran.

## Gates

No private performance harness rounds before owner live. Minimal necessary
canonical compiler/API/GPU correctness precedes the normal saved-profile,
owner-prepared Midday EDR fullscreen comparison. Record effective mode/dimensions,
actual batch shader binding, current main-frame counters, encoded batch/scalar
draws and cookie-copy counts. Preserve actual BASE probe shader identity in both
arms; a different probe route is a comparison limit rather than a projector win.

Continue only if combined lighting drops>=2.5ms in the live comparison. Report one
table of stage medians and separately measured frame interval. Retain all drift,
missing counters and adverse observations. The owner declined restored OFF in
the preceding SSAO run; do not silently relabel those old data as this control.

The original path remains reference/fallback. Class2 qualification before any
acceptance requires unchanged exposure, display differences<=1step/channel and
stored HDR<=1%+1e-4 near black, maxima/changed-pixel counts/heatmap, relevant mode
matrix, clean validation and owner checks. Crude GPU pairs must be finite and
preserve depth/stencil/source inputs. No colour/default/main/release acceptance
is inferred from compilation or stage timing. Push for review before the owner
app follows the owner's declared renderer-review rule; no main merge is approved.

Private evidence: artifacts/metal/issue-117-projector-batching-20261213. Actual
native implementation, correctness execution, owner build/live activation and
performance are pending. No new saving or finished optimization is claimed.

## Initial correctness failure and bounded correction

Source db5bc4f3fc built canonically (review69909) and passed static package
identity checks. The first API/GPU-validated main-lighting CTest failed26 of86371
assertions: eight draw-count checks had an unarmed test collector; eighteen HDR
colour checks exceeded the unchanged1%+1e-4 budget, worst about1.13%. Both logs
and failed source remain retained; this app was never used for owner timing.

A minimal untimed image discriminator on the same inputs found one-contribution
array/scalar output exact and increasing positive error over2/4/8/16 sequential
lights. The batch now uses existing native framebuffer fetch, starts from the
incoming tile HDR value and explicitly truncates each sum to FP16, matching the
observed M1 Max scalar blend recurrence. Its PSO disables fixed-function blending
to avoid adding the incoming value twice; alpha is carried through. The corrected
2/4/8/16 images and the one-contribution control are byte-exact in RGB; all86393
assertions in that diagnostic case pass with both validation layers enabled.
The temporary discriminator is removed from shipping tests; raw source/logs remain
private. The draw collector now scopes enablement and restores its previous state.

This is the same projector batch experiment, not a new performance round. Final
clean-candidate build, full selected CTest and static verification are pending;
no owner performance or full-scene colour acceptance is inferred. A non-HDR
lighting scene uses scalar fallback; SDR display with an HDR scene is distinct.

## Clean candidate ready for owner live check

Code source a03f9b431c8ce595d01bc524a6030800d6151a1e, review26.4.0.69910,
channel Alchemy Native Projector Batch Review. Draft[PR118](https://github.com/levdarkheart-lgtm/AlchemyFork/pull/118)
is pushed for review and unmerged. Follow-up receipt-only commits do not change
this qualified executable or shader source.

Canonical configure/build with AL_METAL_MODE=tests, channel above, six jobs and
the shared pinned public dependency root passes. Actual commands:

```sh
tools/metal/doctor.sh
tools/metal/build.sh bootstrap
tools/metal/build.sh configure
tools/metal/build.sh build --target alchemy-bin almetal_tests
MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1 tools/metal/build.sh test -V -R '^almetal_tests/almetal_main_lighting_renderpass_test$'
python3 tools/metal/validate_harness.py
python3 tools/metal/audit_gl.py --mode strict
```

Final selected CTest passes10cases/86371assertions in7.04s; both API and GPU
validation explicitly report Enabled, with no validation failure. The temporary
image discriminator is absent from this candidate. No separate CPU-only suite
was selected; the changed scene preparation/lifetime/cancellation is exercised
by those actual Metal cases. Python-peer/Linden compiler checks are unavailable
in this Python3.14 environment without llsd; no broad C++ suite is claimed.

Static review helper reuses canonical verify_app.sh and existing release-helper
import/receipt predicates without a release tag assertion.346Mach-O slices are
ARM64-only; strict deep ad-hoc signature, embedded source, owned direct imports,
sole compiled OpenHT decoder marker/provenance and packaged/built metallib match
pass. No Developer ID/notarization or foreign-subprocess runtime API claim. No
adjacent application dSYM; no symbolication claim.

- Executable SHA256 e67fd92f97a6bd00ea68ac66d2452fcedd797517f76809d4381c65774c60b80f
- UUID8EF03A1A-244A-3057-B894-B6EE11E7F9B7
- Metallib SHA25656b8a7d071d70418e3cece4a123bffc0a9885cfc621ee0eaf4b20f53e4b3edac

The exact app is launched directly with its normal saved profile, no injected
graphics/profile settings, and a private explicit logfile. Canonical byte-zero
watch starts immediately (4.8ms spawn delay); actual startup identity/decoder/
writer binding is verified separately in private receipts. Owner controls login,
Midday environment, fullscreen, camera and graphics. No live profile or stage
performance result yet. Next: four OFF main profiles and quiet delivery, then
first ON actual shader/counter proof before the remaining profiles. Continue
only at the owner's2.5ms combined-lighting gate and retain copy overhead in frame
interval. Full-scene Class2/display certificate, other GPUs, HDR extremes, mips/
mixed layouts/pool pressure and owner acceptance remain open.
