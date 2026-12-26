# Issue 104 — conservative behind-eye light rejection

[Issue 104](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/104) implements
the first owner-selected performance repair from PPD-833. The owner authorizes
starting on 12 December 2026 after the completed Main69883 profile and independent
review. This scope removes proven noncontributing lights; wider eye-crossing
bounds, shader changes and probe/SSAO/alpha work remain separate.

## Source and ownership

- Fetched `origin/main`: `d5a564a46b6f9604bdc114f63d571c3d58ae8a1e`.
- Created `codex/issue-104-behind-eye-lights` from that ref, then fast-forwarded
  the three local diagnosis-only commits through `1ea4183d1f`. Before this repair,
  the `indra` and `tools/metal` trees matched fetched main. Accepted lineage is preserved.
- One issue checkout under `.codex/worktrees/issue-104-behind-eye-lights/Alchemy`;
  the original main checkout, accepted application and private recordings remain.
- Root owns production helper/gather changes, tests, build and shared ledgers.
  Independent agents review geometry contracts and existing validation inputs.

## Established failure and invariant

The saved Main69883 main-view inputs establish two one-light point draws and
three projector draws with spheres entirely behind the eye. Their shader radius
tests reject every valid receiver; the current producer nevertheless retains
fullscreen rectangles. The actual projection, constants and draw identities are
retained in the [diagnosis](main-69883-profile-20261212.md).

Reject only under a conservative proof matching the actual native perspective
and receiver reconstruction. Preserve uncertain/nonfinite/nonperspective inputs,
eye-crossing and camera-inside lights, selected-prefix ordering, fixed additive
pass ceilings, deliberate no-far-clip admission and reflected-cookie semantics.
No lighting equation, shader, synchronization or resource lifetime is selected
for change.

## Acceptance and current boundary

- Reproduce the five captured cases before repair and qualify retained boundary,
  invalid-input, projection and view cases through the production helper.
- Prove affected native HDR/depth output remains unchanged with focused physical
  GPU controls. Distinguish authored fixtures from actual captured-frame parity.
- Run canonical doctor/configure/build, affected native tests, application and
  source/decoder/signature checks, strict owned-graphics audit and docs harness.
- A performance claim requires matched complete native/live measurements, separate
  from overlap-aware shader allocations and contradictory isolated counters.
- The owner accepts this repair on 12 December 2026; merge needs separate
  authorization. Earlier same-day authorization covered remote issue-branch review.

Doctor passes on M1 Max/64GB, macOS27.2.1, Xcode27.2/27B52. It emits two macOS27
deprecation warnings for its inventory's `isLowPower`/`isRemovable` fields; no
application run or speedup is established by that check. Implementation and
remaining validation are in progress.

## First local implementation and saved-input check

Production change `6b57837e96` computes the exact bound inverse once per view.
Only finite canonical perspective-W and inverse receiver-Z sign proofs enable
the new guard. A sphere's nearest Z must exceed a scale-aware 32-epsilon margin.
Failed certification keeps the prior admission. The rectangle helper and shaders
are unchanged. Both gather loops retain their original selection/pass policies.
`2bbaa87a64` adds PBR and legacy material coverage to the authored GPU regression.
Independent production review finds no blocking issue.

The private compiled CPU harness invokes the actual candidate helper with all
44 retained light records across 43 light draws. It rejects exactly draws
5/6/27/30/32, retains 39 records, and reproduces all 42 available camera-outside
rectangles. Uncertified, uncertain inverse, nonfinite inverse and orthographic
controls retain prior admission. Receipt source is `2bbaa87a64`; production helper
SHA-256 is `54f80275e465edac3522f8fce13a1e22c44f2ba78c5cbe071157783cae02171e`.

Evidence stays private under `artifacts/metal/issue-104-behind-eye-lights-20261212/`,
including `captured-input-check/receipt.json`, exact compiler/runner commands,
inputs and classification. Actual inverse and light bytes are captured; the
projection is reconstructed by exact rational inversion rounded to float32,
rather than separately exported from the CPU. The 42 matching rectangles are
its control. This check is CPU classification, not actual owner-pixel parity,
GPU correctness, all-view qualification or a speedup measurement.

## Canonical build and native validation

Canonical public bootstrap/configure/build pass using the provenance-checked
shared dependency directory and a fresh issue-owned tests build tree. The first
build passes at `6b57837e96`; an incremental rebuild refreshes tests and embedded
source to clean `3076397c6be2fe55b7ae0da0a6f0a65e83215215` (build 69889).
Production helper/gathers are unchanged between those commits; no shader changes.

Commands run from the issue checkout, with `AL_METAL_DEPS_DIR` set to the main
checkout's `.cache/alchemy-deps`, `AL_METAL_MODE=tests` and
`AL_METAL_CHANNEL='Alchemy Native Review'`:

```sh
tools/metal/doctor.sh
tools/metal/build.sh bootstrap
tools/metal/build.sh configure
AL_METAL_JOBS=6 tools/metal/build.sh build --target llrender_tests almetal_tests alchemy-bin
MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1 tools/metal/build.sh test \
  -R '^(llrender_tests/(allight_screen_rect_native_test|alpipeline_local_light_values_native)|almetal_tests/(almetal_main_lighting_renderpass_test|almetal_zero_lighting_test))$' \
  --parallel 1 -V
python3 tools/metal/audit_gl.py --mode strict
```

All commands exit 0. Four focused CTests pass: main lighting 8 cases/6126
assertions, zero lighting 3/641, light screen bounds 5/1961 and actual point
gather 5/91: **21 cases/8819 assertions**. The three GPU suites explicitly report
Metal API and GPU Validation enabled, without validation errors. The new authored
regression covers PBR/legacy × forward/reverse depth × SDR/HDR × zero/finite HDR
seed. Old fullscreen point/projector submissions preserve raw half-float color
and receiver depth exactly when omitted. Tangent/crossing/uncertain/no-far and
selected-prefix/order/pass-ceiling CPU controls pass.

The new fixture's accumulation APIs do not bind depth/stencil; its depth check
proves preservation of the borrowed attachment, not the combined attachment
implementation. The existing main-lighting suite separately passes combined
point/projector, cookie/shadow, raw depth/stencil, cancellation and pending-view
controls. Neither fixture establishes actual owner-frame pixel parity or FPS.
Strict owned-graphics audit also passes. Build diagnostics retain duplicate
static-library linker warnings and attribution notices; no compile failure.

## Review application

Candidate remains in the issue-owned build directory:
`build-Darwin-ninja-os-arm64-tests/newview/Release/Alchemy Native Review.app`.
It is version `26.4.0.69889`, bundle `org.alchemyviewer.viewer.native-review`,
embedded source `3076397c6b`, with the accepted application untouched.

- `tools/metal/verify_app.sh <candidate>`: 346 Mach-O files, all ARM64.
- `codesign --verify --deep --strict --verbose=2 <candidate>`: exit 0;
  `codesign -dvv` identifies an **ad-hoc** signature, not Developer ID/notarization.
- Static checks reuse `verify_release.py`'s source/import/receipt/license routines
  without inventing a release tag. Main and owned media-host imports pass; native
  Metal, CoreAudio music, WebRTC voice, OpenHT decoder and OpenJPEG encoder symbols
  are present. Selected engine marker is `OpenHTJ2K 0.27.0 decode;`.
- OpenHT archive provenance/hash and packaged license pass. Runtime decoder
  execution is untested because no viewer has been launched in this repair turn.
- Executable SHA-256: `d5eb170c161c03d3bf4b2452f8f5b17057bba164c58f79e5a356cbd59760a5be`;
  ARM64 UUID `4C301A16-C815-345A-A900-FA0D2D3C17D9`. No dSYM was generated by this build.
- Packaged built-in metallib SHA-256:
  `034fa7316a42e26a6a011b9cc5142747d1ef989eabd1ab1c4b080fe92f11d9cd`.
  Shader-source recording is OFF; the older capture build had it ON. Do not infer
  binary equality with that capture or matched performance from this build alone.

Full receipts are private in `app-verification.json`, `build.log`,
`build-final.log`, `tests.log` and `audit-gl.log` under the issue evidence root.

## Captured constants on physical GPU

The private `captured-gpu-check/CapturedBehindEye.app` directly includes the
canonical test fixture and production CPU helpers, substitutes one private test
object in the canonical Release link, and loads a copied/hash-matched canonical
built-in metallib. It executes the exact two point and three projector records,
bound inverse, legacy exponent 368, additive bound 184 and relative draw order.
Eight authored receiver cells cover PBR/legacy at four depths. A finite nonzero
HDR seed and actual depth/material readbacks prevent empty-input equivalence.

```sh
MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1 \
  <private-root>/captured-gpu-check/CapturedBehindEye.app/Contents/MacOS/llrender_tests \
  '[captured-issue104]' --reporter console --durations yes
```

Exit 0: **314096 assertions/1 case**, all eight cells report actual encoded draws
5 → 0 with byte-identical finite RGBA16Float and depth32 storage. Both material
families' front-light positive controls alter HDR. Metal API and GPU Validation
are explicitly enabled, with no validation errors. The test restores its temporary
command-counter timing option. No viewer/settings/capture are changed.

Private `run-validation-receipt.json` pins source `3076397c6b`, binary/library/input/
compile/link/log hashes and the exact command. Binary SHA-256 is
`6302988a250b3e7b348e4abc59d7964d81f486a08ecefe0588ac18b5825edb54`.
Preparation's first private compile failed because dependency-output flags lacked
`-MD`; the corrected compile/link pass and original failed receipt are retained.
This is captured-constant GPU qualification with authored receivers/cookies,
not actual owner-scene pixel parity, complete main-pass replay, or FPS evidence.

Independent final source/test review finds no blocker. The owner subsequently
accepts the repair; matched live output/cost remain unmeasured. Next: retain the
accepted change, publish its acceptance record and prepare the scoped PR. Merge
requires its separate authorization; no FPS gain is inferred from acceptance.

## Remote review authorization — 12 December 2026

The owner explicitly requests: “push the changes to remote branch so other ai
can review them”. This authorizes a normal push of the scoped issue branch before
owner runtime acceptance; it does not establish that acceptance or authorize merge.
The complete proposed publication diff is reviewed: production repair, regression
tests and sanitized diagnosis/validation documents only. Raw captures, private
harnesses, resource dumps, logs and application binaries remain local. The remote
target is `origin/codex/issue-104-behind-eye-lights`; Issue104 retains the resulting
remote-head receipt and review links after verification.

## Owner acceptance — 12 December 2026

After the branch is pushed for external review, the owner says “resolved, onto
the next one”. This accepts the bounded Issue104/PPD-833 repair, whose qualified
production/test source remains `3076397c6b` in review69889; published branch head
at acceptance is `fb33628d61`. PPD-833 becomes verified by the retained corrective
checks plus this owner confirmation. This does not invent a witnessed live run,
matched FPS result, or authorization to merge to main. The standing issue workflow
covers the acceptance update and draft PR; the next optimization preserves this
accepted lineage even while main integration is pending.


## Owner acceptance and authorized integration

On12December2026 the owner explicitly approves the cumulative104/106/107 fixes,
main merge and push. PR105 merges the expectedf4d4af1169 head at6347940e6fba720927330f12dd8a54dd289e35e4. Docs CI passes; native CI fails during the retained PFFFT bootstrap, before compilation.
No branch protection or matching rules requires these checks; none is bypassed.
Historical pending/rejection/failure text above records its earlier boundary;
this acceptance supersedes only the named repair scope. PPD836 remains open.
