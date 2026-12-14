# Issue125 — animated-texture Temporal instability

Issue: https://github.com/levdarkheart-lgtm/AlchemyFork/issues/125

Base: origin/main `dd766e9deb78b293d6740262fe630a3f4025cc70`.
Branch: `codex/issue-125-temporal-uv`, isolated managed worktree.
Root owns this investigation, motion owner and eventual shader edits. Separate
agent work on frame interpolation belongs to issue67 and another worktree.
The owner warns another session is active: do not replace its files/app/session.

## Selected scope — 14 December 2026

Review the supplied proposal against the two owner recordings and actual source;
implement only a producer-attributed bounded repair if established. No speculative
A/B/C bundle. Preserve the accepted PPD619 static-glass behavior and PPD610 failed
foliage/mip/rejection history. No main merge, release or private-evidence upload is
authorized. The independent issue123 sharpening proposal remains unmerged; its
app/source and worktree are retained, not treated as accepted main behavior.

The existing owner viewer is review69952, source1993fbf46b, executable SHA256
5663c99dd49756e64ca4030bfc7ac62d40d6b44ad79aa554ebf1d7bd8cbaba98.
Its motion-owner/history files agree with main; optional resolve sharpening is a
separate downstream change. Its live strength in the supplied clips is not
established; capture and record that control and use an explicit zero-strength
Temporal control before attributing amplification to the base reconstruction.
Do not rebuild its running bundle. Runtime actual
pixel decoding is OpenHTJ2K0.27.0; OpenJPEG is header/encoding support.

## Recording review

Both originals are cropped878x1184 H.264/BT.709 recordings; effective graphics
mode and exact material are absent from their visible UI. The labels Spatial75
and Temporal75 are owner-supplied. Existing session log entries independently
report submitted MetalFX Temporal during the19:36 recording interval; that does
not supply the missing draw/mask/material identity or a complete matched gate.
Independent native-cadence analysis of1.5–4.5seconds agrees with localized pool
instability while pavement/trunk remain almost static:

| Crop | Spatial phase peak | Temporal phase peak | Spatial MAD8 | Temporal MAD8 |
| --- | ---: | ---: | ---: | ---: |
| Lower pool | .495 | .083 | 1.87 | 5.18 |
| Upper pool | .496 | .073 | 2.10 | 8.48 |
| Pavement | .947 | .976 | .17 | .11 |
| Palm trunk | .963 | .976 | .15 | .11 |

The proposal's .45/.07 are plausible phase-correlation response values, not
ordinary pixel correlation. Lower-pool Pearson is.979/.892. Estimated offsets
are crop-dependent and do not prove physical surface motion. Clip cadence is
not viewer FPS. No Aurora or deliberate camera-pan/stop control is supplied.
Lossy compression, differing cadence and animation phase remain limits.

## Source review: grounded lead, corrections required

- Changed draw texture matrices force reactive1 both in
  `almetaltemporalworldhistory.cpp` and `almetalworld_motion.inl`. They do not
  alone invalidate the previous geometric pose. Current-frame sampling is jittered.
- Forward is not synonymous with final reactive1. The native fragment resolver
  preserves zero-contribution underlying state and qualified full/coherent partial
  layers. Animated UV disables the trustworthy layer qualification. Preserve this
  accepted static-glass contract.
- Apple's reactive-mask contract documents1 ignoring history and intermediate
  proportional influence. It does not prescribe a universal cap or guarantee
  retained history when independent disocclusion/invalid-input rules reject it.
- ProposalA adds a current-screen UV-Jacobian displacement to geometric motion.
  The missing texel correspondence belongs in previous projected space. The
  simple addition is not exact under camera/object changes or finite perspective
  displacement. Small affine matrix deltas cannot alone distinguish continuous
  translation from atlas flips; explicit producer animation semantics are needed.
- Aurora does not use the described graded opacity mask. Its autogen path
  thresholds tone-mapped opaque/final contrast into0 or.9, with an independent
  unsafe composition signal that can reach1. A universal.9 cap is not its cause.
- Opaque/final difference is contrast times opacity for simple blending, not
  opacity or temporal change. Multiple layers, matching colors and post-opaque
  effects confound it. A blanket cap could retain incorrect history. Aurora's
  preserved opaque target is currently allocated only for that mode; extending
  it adds real work and lifetime obligations.
- Temporal75 bias is approximately-1.415; Spatial75 already uses-.415 without
  accumulation. Zero bias is a separate detail/blur trade. Color and motion-alpha
  replay must agree, and bias participates in material history tokens, so naive
  validity-dependent switching can keep invalidating history.
- PPD610 includes BLEND grass as well as MASK palms/leaves. Keep its known failures
  separate; do not describe the whole retained complaint as opaque/reactive0.

If selected after attribution, opacity/mip changes are Class3 with reference and
default-Off controls. An exact continuous-UV correspondence candidate must first
declare its supported material/animation contract and preserve hard rejection for
invalid poses, camera cuts, depth/disocclusion, unsupported transforms and water.
No FPS invariance or gain is assumed. Correlation alone can reward smearing or
frozen animation; correct flow, trails and movement-stop checks remain necessary.

## Bounded mathematical alternative, not a selected repair

Independent source/mathematical review confirms a previous-space solve on a
single nondegenerate UV triangle: recover homogeneous previous clip as an affine
function of UV, shift all four clip components to the corresponding previous
texel, then perspective-divide. Derivative-basis coefficients must not simply be
added to geometric screen motion. This still needs current/previous effective UV
transforms, coherent derivatives and proof that transport stays within the same
triangle or continuous chart, plus finite/positive-W/conditioning bounds.

Existing input.texcoord is already current-transformed sampling UV, including
PBR transforms; it is not raw base UV. Legacy BLEND's adapter also does not copy
those UV coordinates into its zero-initialized motion varying. Any implementation
must qualify each actual material caller, continuous animation semantics and map
transform relationships. Matrix differences alone cannot identify atlas flips.
Partial transparency still combines multiple motion fields, so this solve cannot
by itself justify history for a moving translucent layer over static background.
No code or synthetic pass substitutes for the missing actual pool attribution.

## Actual-frame boundary and capture-enabled launch

Existing owner PID22935 is verified by kernel executable, SHA and its open log.
A new byte-zero scan/follow watcher starts after session startup; earlier live
coverage is not claimed. Raw logs remain private. HTTP/material/texture failures
are retained unresolved; none is inferred to explain the pool.

The current process is not exposed by `gpucapture list`; `boundaries --pid22935`
returns invalidPID while the process remains alive. The owned capture helper
requires MTL_CAPTURE_ENABLED=1 at process launch. CUA observes the Home pool and
then reports noWindowsAvailable; no mode, environment, avatar or camera change is
performed. Do not treat this as proof of a viewer crash or capture permission cause.

A private launcher is prepared for the same verified69952 app with capture enabled
and existing LEAP observation. It refuses to compete with the running viewer,
queues no automatic login/pose/mode commands and starts a continuous log watcher.
The owner closed the original viewer normally; its watcher recorded the Quit
marker, process exit and no fatal indication. The same verified69952 executable
was reopened with capture enabled as PID37218. Its actual private log is open,
OpenHTJ2K0.27.0 is confirmed and the byte-zero startup watcher is following it.
`gpucapture list` now exposes that exact process and its CAMetalLayer boundary.
The owner logged in at Home, prepared the pool and selected Temporal75. Three
actual-frame captures completed; normal Quit and process exit were verified after
restoring Temporal75/sharpening60. No behavioral source edit, native build or GPU
repair test has begun in this task.

Next: inspect one or two CAMetalLayer drawables with a240-second finish deadline
and at most one retry. Join the pool to actual color/motion draws, blend family,
current/previous matrix evidence, effective mip bias and reactive pixels; trace
those through reconstruction/final display. Use the matched working control and
preserve all original failures. Only then select a narrow correction/experiment.

Private originals/derivatives/metrics/capture launcher/log receipt live under the
owned animated-pool-20261214 evidence directory. PPD838 was already reserved by
issue123, so its existing record is retained by reference before allocating839;
this imports no sharpening implementation or acceptance into this branch.

## Producer-contract follow-up

Read-only source review finds ON/LOOP/SMOOTH/grid/rate/phase semantics in the
authoritative texture-animation producer. LLDrawInfo, native batches and committed
history receive only its evaluated matrix. SMOOTH includes atlas row changes;
LOOP need not wrap by one texture period. A future narrow translation certificate
would need source/face generation, authoritative phase/branch, effective transform
and last-successfully-submitted predecessor. Existing motion varyings cannot
prove transported texel containment within the same triangle or affine chart.
These facts constrain a possible repair; they do not identify the pool producer.
The private producer-contract review preserves exact source references.

## Actual pool attribution — completed 14 December 2026

Same review69952/source1993fbf46b and executable hash above. Captured builtin
library is3,184,496bytes, SHA2568d23ed3a6e12c80b0c356ff018d1dc9e0da39a340e530e935be7dc17dc522d82,
byte-identical to the app's almetal_builtin.metallib. Sole OpenHTJ2K decoding and
actual private log binding were verified. The startup-to-Quit watcher retained
material/texture/HTTP failures without claiming they explain the pool; it reports
normal Quit/process exit and no fatal indication. No other viewer was launched.

| Control | Requested layer iterations | Collector wall seconds | Saved bytes |
| --- | ---: | ---: | ---: |
| Temporal75, sharpening60 | 2 | 17.14 | 12,943,651,571 |
| Temporal75, sharpening0 | 1 | 15.56 | 12,453,152,406 |
| Spatial75 | 1 | 15.94 | 12,634,693,122 |

All collectors returned0 within240-second deadlines. These wall times are capture
costs, not rendering benchmarks. Effective input2592x1626/output3456x2168 is75%
per dimension. Actual final drawable isRGBA16Float with automatic display output
selected; this does not assert constant macOS EDR headroom. Camera, avatar and
environment were not changed. Spatial executes MetalFX Spatial with a preceding
FXAA encoder. Temporal executes MetalFX Temporal, with the captured mask joined
through the actual native reactiveMaskTexture setter to reconstruction.

The pool is an object, as the owner confirms, not native Linden water. In the
unsharpened trace, color cb9/re14/draw91 is the PBR-alpha pipeline:64triangles,
source-alpha/one-minus-source-alpha RGB blending, read-only reverse-Z depth.
The before/after attachment shows the empty tiled pool becoming the water illusion.
Motion cb9/re19/draw1072 uses the identical vertex/index resources and192indices.
At raw input pixel800,600, reactive changes0 atdraw1071 to255 atdraw1072; the
final mask covers the pool. This attribution is independent of native-water
rejection. Bound PBR alpha factor is approximately.749 and geometric current and
previous MVPs are byte-identical. Motion extent_bias is-1.4150375/reactive1, with
coverage0x78e: qualified current coverage exists, trustworthy-history bit32 absent.
Color's actual sampling bias matches motion replay exactly.

Both real worlds in the sharpening60 trace retain identical pool geometry hash
01c0e494857d14871b4b4990fdb1b1f939ae81b335b49473151efef32915d4fc.
Their texture matrices scale each axis by1/8; translation jumps from(0,1/8) to
(7/8,0). The unsharpened capture selects another1/8 cell. These are discrete
atlas-style selections, not evidence of a continuous flowing-UV correspondence.
The exact network animation flags/rate were not captured and are not inferred.
Spatial's matched geometry uses bias-.4150375 and its ordinary FXAA route.

## Decision from actual evidence

The history-rejection lead is grounded. ProposalA is not an exact repair for this
pool: jumping to a different authored atlas frame does not establish movement of
last frame's texels; inverse UV translation can leave the prior surface chart.
The translucent foreground also combines with a stationary background. Do not
turn that jump into geometric motion or silently grant history. ProposalB's
blanket cap/opaque-final contrast remains unjustified and can retain wrong history.

A smaller proposalC variant is technically feasible as Class3/default-Off:
remove only Temporal's extra-1 bias for a stable, producer-qualified matrix-driven
PBR-alpha route, sharing the bias across color, motion-alpha and history tokens.
It must not depend on frame-to-frame validity or matrix-change results. This is
a detail/filtering trade, not an exact motion repair or a demonstrated solution.
CPU estimates from the actual mesh put much of the normal-map footprint in
magnification; sampler LOD/benefit is not measured, so a large gain is not promised.
No A/B/C behavior was implemented or owner acceptance claimed. Any next renderer
candidate needs an explicitly selected quality contract and matched live check;
current reference, static glass and water safeguards remain intact.

Private attribution JSON, bound constants/maps/geometry, native API joins,
before/after PNGs and previews remain with the capture receipt. Diagnostic PNG
previews are reduced; motion/reactive previews flip native GL-row storage for
viewing. Numeric mask checks use original PNG samples. No display/HDR equality
certificate or whole-application performance conclusion is derived from previews.
The first unanchored gpudebug session disappeared after useful exports; exact
cause is unproved. One anchored retry completed the remaining fetches, and all
owned replay sessions were terminated; no session remains. No per-draw profiling
was requested. Issue67's independent experiment remains on its separate branch.

## Owner-selected Class3 experiment — implementation in progress

The owner explicitly selects the narrower stationary animated-translucency
proposal after the actual capture: exact previous geometry/material validity,
texture matrix as the sole changed content signal, and foreground/background
representably identical zero motion. This supersedes the earlier decision to
stop at review. It does not approve the original fake-UV-motion or opaque/final
contrast bundle. This is a Class3 quality trade with current path retained.

The local candidate now adds default-Off RenderMetalAnimatedAlphaStabilization
and tunable RenderMetalAnimatedAlphaReactivity (default90%, clamp0–99%). Ordinary
main MetalFX Temporal75, linear HDR input and reverse-Z qualify initially;
Aurora, other scales, independent views, snapshots, mirrors and impostors keep
the reference policy. A copied per-capture batch marks the stable matrix-driven
rigid PBR standard-alpha route. It removes only Temporal's extra-1 bias across
all held phases; color, alpha replay and exact material-history tokens share
that effective bias. The predicate never depends on prior validity.

A separate matrix_only_reactive reason is produced only after exact material
and source/geometry identity match. The new shader permission additionally
requires valid stationary geometry, partial finite alpha, zero represented
underlying motion, finite underlying depth/reactivity and no native water in
front. The experimental mask is max(underlying_reactive,alpha*R); existing zero
contribution, static-glass, full-alpha and hard rejection rules remain. It is
cross-fading authored atlas content, not proving texture motion. Switch/strength
changes settle prior work and invalidate both reconstruction and pose histories.

The current owner review's optional Temporal sharpening is retained unchanged
by locally merging issue123 into this experiment branch. This is pending review
lineage, not a main merge or an assertion of issue123 owner acceptance. The
separate interpolation experiment is not imported. The shader/resource change
adds no render targets, queues or explicit per-frame heap allocations; runtime
allocation/quality certificates are not yet established.

Core and focused CPU/GPU regression cases are committed locally. Tests include
matrix-only provenance, held phases/abandonment, hard material/topology/source
edits, stationary opacity/R, zero/full-alpha and moving/reset/water exclusions.
The low-level GPU fixture has its existing67% dimensions and does not by itself
certify the owner75% view. Combined filtering may change nonuniform-alpha coverage;
reactive-only byte comparisons hold sampling fixed. No test/build pass or visual
repair is claimed until execution. Same-frame final-color comparison/heatmap,
full Class3 image metrics, owner reference views, live Spatial75/off/on/pan-stop
and any performance claim remain pending. The default must not flip on this work.

Doctor passed on the actual M1 Max/macOS27.2.1/Xcode27.2. The first configure
correctly rejected uninitialized worktree submodules; pinned vcpkg/Dullahan were
then initialized. Canonical configuration and fresh Release app/native/CPU-test
build use the qualified shared public dependency cache, six workers and a new
issue125 build tree. No qualified running app bundle is overwritten. Final
source-pinned rebuild/verify_app and affected tests are still required.
