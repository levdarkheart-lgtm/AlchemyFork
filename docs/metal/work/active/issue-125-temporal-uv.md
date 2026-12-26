# Issue125 — animated-texture Temporal instability

Issue: https://github.com/levdarkheart-lgtm/ReziumViewer/issues/125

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

## Candidate69965 — local validation and owner trial

Final canonical Release configure/build at260ef3af72 completes successfully
after the initial build. This revision fixes a source-review activation blocker:
the stable filtering policy is stamped after final PBR alpha decoration, rather
than before the wrapper assigns those flags. The executable is26.4.0.69965,
SHA25652adf857483c96b379745f3f49c43dcc5fe155b9a399d12c17be4fde66f73bfc.
It remains a local issue125 branch; neither main nor issue67 is modified.

| Actual check | Result |
| --- | --- |
| Canonical configure with explicit CMAKE_BUILD_TYPE=Release; build targets alchemy-bin, almetal_tests, llrender_tests | Pass |
| almetal_tests '[#almetal_temporal_history_test]~[.]' |26cases/2,363assertions pass |
| llrender_tests '[#alpipeline_buffer_publication_metal_test]~[.]' |52cases/9,228assertions pass |
| almetal_tests '[animated-alpha]' with MTL_DEBUG_LAYER=1 and MTL_SHADER_VALIDATION=1 |5cases/50,873assertions pass |
| almetal_tests '[#almetal_temporal_glass_test]~[.]' with both validation layers |11cases/119,226assertions pass; includes the new cases |
| tools/metal/verify_app.sh exact app |346Mach-O files, all ARM64 |
| codesign --verify --deep --strict exact app | Pass |
| python3 tools/metal/audit_gl.py --mode strict at final code revision | Pass; source audit only |

Private bounded receipts retain argv, deadlines, source and test-binary hashes.
The normal AlchemyNext candidate launch has an actual-PID/log binding and byte0
continuous watch. Startup confirms sole OpenHTJ2K0.27.0 pixel decoding. Saved
Temporal75/sharpening60 are read back; the new switch initially reads Off/R90.
No agent camera/avatar/environment change is made; the owner prepares the pool.
Startup asset/material/HTTP families remain visible and unresolved; no fatal or
GPU fault is seen during this live interval. The owner quits normally; the full
4,816,370byte log and watcher raw copy have identical hashes through stopped.
The watcher ends on process_identity_unavailable at exit; a separate kernel
check confirms PID2407 absent. This is retained explicitly, with no missing log
bytes. Experimental controls are restored to initial Off/R90 before Quit.

Two count1 actual CAMetalLayer captures complete at the same owner-prepared
view, switch Off then On/R90. Each collector exits0;16.99/17.38seconds are
collection overhead, not frame timing. Input remains2592x1626. On replay joins
pool motion cb19/re19/draw1048 to192indices/64triangles, exact stationary MVPs,
1/8 texture scale and mask bit0x1000. Actual effective bias is-0.4150375 instead
of Temporal's-1.4150375; alpha0.7490196 and R0.9 produce stored R8code172 over
585,276pixels of the pool. Of these,579,095 are255 in the preceding Off capture;
edge/occlusion/jitter differences prevent treating these sequential frames as a
same-frame image certificate. The grey region is visually the pool in the mask
export. CLI sessions109/112 terminate normally. This proves activation, not
displayed image quality or MetalFX's internal history weight.

Owner reports little/no improvement at R90 and R25, but **clear improvement at
R0**. At R0 only this qualified layer's reactive contribution is removed; hard
background/water/motion rules and MetalFX's own rejection still apply. The owner
then clarifies that the settled quality is acceptable, but movement looks broken
and takes1–2seconds to settle after stopping. This accepts the stationary
appearance only. A third count1 capture at R0 completes0 in16.98seconds after
the owner's camera test. Pool motion cb9/re19/draw1049 has the active shader
permission/R0 and sampled pool-interior mask codes are0. It is not a matched
final-color comparison. No default, full repair, performance or publication
decision is inferred from this promising stationary result.

## Coherent-motion follow-up — implemented, not yet validated

The owner asks whether camera-motion breakup is fixable. Independent source
review identifies two deliberate stationary-only restrictions: CPU bit1024 is
required to publish4096, and the shader requires literal zero foreground and
background motion. The follow-up replaces only these restrictions with the
existing static-glass exact RG16 same_motion comparison. It retains valid prior
pose, exact tracked material/source identity, matrix-only reactivity, finite
partial opacity, actual motion/depth, hard underlying rejection, reset/cut and
native-water safeguards. Bit32 is not granted to UV-changing content and no
motion vector is invented. This remains the same default-Off Class3 experiment.

Pure camera rotation has depth-independent reprojection and can qualify where
the represented vectors agree. Translation/orbit can introduce depth parallax;
those pixels must still reject. Quantization boundaries may also fail closed.
This is a grounded narrow trial, not a promise to eliminate all moving breakup.
New fixtures apply actual shared camera rotation to draw and camera-history
matrices, compare original color/depth/motion bytes at fixed sampling, classify
mask permission against a real zero-alpha background control, preserve uncovered
pixels and test camera stop. Existing tiny translation/foreground/background
movement, invalid/material/reset/water exclusions remain. Source changes and
tests are uncompiled at this checkpoint; live motion benefit remains pending.

## Moving-mask failure, native conversion proof and correction

The first actual rotation run atfdf09d6920 fails4,912/41,800checks. Matching
stored foreground/background vectors still produce full rejection. A symmetric
nearest-half comparison fails identically; it is not claimed as a repair.
Diagnostic counters prove valid matrix-only previous pose. A tiny native
fixture capture proves the actual uploaded4096permission/R0, reverse-Z1,
reset0/water-reject0 and runtime builtin hash7dfbcd4c9e7d. An initial capture
attempt with validation layers rejects native start(code1); a separate
capture-only launch succeeds. All failed outputs and the temporary diagnostic
patch remain private. These are source/test diagnostics, not owner FPS samples.

A temporary per-fragment gate mask returns119 atpixel26,16: valid pose, finite
partial opacity/reactivity/inputs, no water and safe background all pass; only
motion equality fails. Same-fragment R32/RG16 exports then show raw current
motion.x0.7449417114257812 storing as0.74462890625, matching fetched background;
a language nearest-half conversion gives0.7451171875 instead. This directly
demonstrates toward-zero target storage on this M1Max, not a generic promise
that every Metal target/GPU rounds this way. [Apple MSL§1.6.7](https://developer.apple.com/metal/Metal-Shading-Language-Specification.pdf#page=18)
documents native hardware texture-write rounding as the compiler default; the canonical3.1
offline/runtime flags remain unchanged.

The correction constructs target-format toward-zero codes only for the new
permission. Integer equality preserves subnormal distinctions; only signed-zero
encodings canonicalize. It changes no published motion/depth/color bytes or
reference glass rule. The viewer certificate now explicitly requires AppleM1Max;
other hardware retains the reference until its native conversion is qualified.
There is no tolerance, fabricated motion or broad fast-math/compiler change.
Temporary shader output substitutions and capture/dump hooks are removed.

With API/GPU validation, actual rotation cases now pass41,808assertions and the
whole glass file passes174,842assertions/12cases. This includes tiny1e-6camera
translation with distinct half-subnormal motion, existing parallax/material/
reset/water guards, exact fixed-sampling color/depth/motion identity and stop.
A read-only integerIEEEcross-check of the conversion algorithm covers253,946
finite endpoints/adjacent midpoint cases, both signs and subnormal boundaries.
Final source-pinned app packaging remains next; owner moving-camera image quality,
full same-frame final-output certificate and performance remain unverified.

## Owner pan result and separate parallax-history quality test

Candidate69968/source05ef69b87d completes canonical Release build and the exact
packaged CPU/Metal/API/GPU/app/signature/strict-audit checks. Owner still reports
little change during a real pan: the pool jiggles and settles in about2seconds.
The strict candidate and verified app are preserved before further changes.
The actual session was watched from startup through normal Quit; OpenHTJ2K0.27.0
was confirmed, controls restored to Off/R90 and process exit verified. The AX
read confirms69968/fullscreen; ScreenCaptureKit image acquisition failed, so it
does not supply a displayed-image certificate.

A one-frame owner-pan trace retains the actual active4096/R0/+1bias route. At
the pool draw,586,697pixels change from underlying reactive0 to255, with native
water coverage0. Captured view matrices include real camera translation. This
explains why strict foreground/background motion equality can reject camera
parallax; it does not prove a separate raw-vector reason for every pixel. The
17.681second capture overhead is not a frame-time measurement.

Class3 proposed continuation: separate default-Off parallax-history option,
dependent on the parent stabilization setting and the same narrow producer/view
certificate. It may keep history despite different foreground/background motion;
this deliberately risks ghosting/smearing of the background and independently
moving qualified objects. It keeps finite/valid source/material/history, native
water, partial-alpha and underlying-reactivity guards, and changes no published
color/depth/motion at fixed sampling. Held atlas phases use effective reactivity0
only in the new option. Strict mode remains exactly available as the reference.

Implementation is on codex/issue-125-pool-parallax-history derived from preserved
05ef69b87d, in the existing exclusively owned125worktree to reuse its canonical
build tree. This is dependent issue125continuation, not a fresh main baseline.
No new default, owner moving-quality acceptance, push or release is authorized.
Prepare and validate the concrete option before offering its explicit trade to
the owner; do not silently enable it under the earlier matching-motion contract.

## Parallax-history candidate69969, sourceaca0b0da08

The separate parent-dependent setting/menu is implemented locally. Bit8192 is
granted only beneath qualified4096; it relaxes only layer-motion equality.
Finite/valid source/material/history, native-water and underlying-reactivity
guards remain. Only this option admits safe held atlas phases with effectiveR0;
strict mode remains unchanged. Configuration changes settle the prior frame and
reset both histories. No new target/resource allocation or color/depth/motion
write is introduced. Full per-frame allocation instrumentation remains pending.

Canonical Release configure/build passes. CPU history2363assertions/26cases and
publication9228/52pass. The exact final native glass suite passes323,093assertions
in15cases with Metal API/GPU validation. It covers camera/pane/background
translation, held phases/yaw, parent dependency, invalid/reset/material/filter/
native-water/overlap/finite-strength gates, zero/fullalpha, strict subnormal
rejection and fixed-sampling C/D/M identity. The test log also retains
“Context leak detected, CoreAnalytics returned false”; no cause or clean-log
claim is inferred from that external diagnostic.346ARM64slices,0invalid, strict
source audit, deep/strict signing, XML, harness51and diff checks pass.

Build69969 binarySHA3c8a0fa7b46b567abb4310442b3a35e36f80954df89204002dd2374613ba403a
and builtinSHAff7eb11e36111bfb2377fab998d49d522d5940420f5d3d6c81db373ea4c5620c
are recorded privately. Independent source/test review finds no blocking issue.
An initial private launcher has an argument-count error before world loading;
its failed startup/watch is preserved. Corrected repeated--setpairs select only
unsaved Temporal75/parentOn/R0/parallaxOn. This is a launcher correction, not a
renderer repair or failed world-load test.

Owner explicitly chooses the separate quality trade, then reports:
“Breakup reduced, no obvious lingering trails.” Actual source-pinned run logs
confirm mode7/R0/parallaxOn, OpenHTJ2K0.27.0 and the actual logfile writer. CUA
observes69969 logged in at the pool with both menu checks visible; no agent
camera/avatar/environment input. Startup-through-normal-Quit watch matches the
actual log byte-for-byte; no critical families/crash indication. Warnings remain
retained and are not blanket dismissed. Owner acceptance is limited to this
pool pan/stop improvement; five reference views, same-frame displayed-error
certificate/heatmap, broad modes and a shipping default remain pending. A
bounded same-session live off/on/off timing check follows; no FPS benefit is
claimed from either the image report or native tests.

The bounded live timing run completes12resolved Frame Profiles: four per
Off/On/Off arm, only the child setting changes, same session/saved pool view.
No agent camera/avatar/environment input. Individual stage medians/ranges are
retained privately for every captured encoder; unavailable counter samples are
reported rather than zeroed (one encoder each inOff1andOff2, noneOn).

| Metric, ms | Off1 | On | Off2 |
|---|---:|---:|---:|
| Motion/rejection fragment,4profiles median[range] | 4.025[4.017–4.032] | 4.137[3.962–4.204] | 4.683[4.000–5.251] |
| Frame period,199recent samples median[range] | 70.74[66.85–99.68] | 69.11[66.50–79.16] | 69.15[66.78–101.27] |

No reliable FPS gain or penalty is established: On is inside Off drift/ranges.
These are physical stage elapsed intervals, not additive busy time. The native
profile does not expose a complete per-pipeline MetalFX reconstruction cost.
Foreground/presentation state was not separately attested during this unattended
timing run, so absolute frame periods do not certify owner FPS. Allocation and
latency measurement, full displayed-error/mode/reference qualification remain
open. Both the accepted one-view quality run and timing run quit normally;
startup-to-Quit watched bytes match actual logs. Existing persisted task controls
are unchanged, including the owner's Spatial4/interpolationOn settings. The
new option remains defaultOff in source; no publication/default flip is inferred.

## Owner integration decision — 2026-12-15

Owner explicitly requests interpolation retained/defaultOff, the reviewed pool
fixes enabled by default with menu Off controls, and push plus merge to main.
This supersedes the earlier default/publication boundary for this named scope.
Pool defaults and controller fallbacks become On/On/R0; independent views,
unsupported modes and hardware still retain their existing reference behavior.
Both menu controls remain. The temporary per-frame batch-count scan/five-second
activation log is removed before publication; it supplied trial evidence and is
not needed in the supported default path. No rendered input/history policy is
changed by that diagnostic cleanup. Earlier source-pinned evidence remains.

The optional issue123 sharpening lineage already included in the owner-reviewed
pool baseline is preserved. Integration with separately owned issue67 will be
validated as one combined candidate before publication. Owner acceptance remains
the recorded pool view; broader image/mode/reference/allocation/latency limits
are retained rather than claimed passed. No release publication is requested.

The combined integration branch is codex/pool-interpolation-integration. It
merges issue67fdc5e36d43 into pool990565e912 while retaining issue123644ccd2588
lineage. Shared conflicts preserve both test groups/menu controls/configurations
and move all three pool fields into encodeRealMotion(), alongside the original
sky/water/pose inputs. Independent reviews of both sides find no blocking issue.
Combined native checks, source-pinned smoke, remote PR/CI and exact-head merge
are next; source default interpolation remainsOff, poolOn/On/R0.

The first combined build stops at source-derived reconstruction fixture generation:
its water-motion extraction still searches the old include after shared helper
factoring. PPD840 records this before repair. The generator now reads the actual
encodeRealMotion() owner when present, preserving old-revision comparisons and
verbatim/hashed source blocks; a scope alias adapts the fixture without changing
production expressions or assertions. Combined-current and pinnedmaindd766e9
controls both pass7cases/994ASan/UBSan checks. The first failure remains private.
Canonical-venv portable tests pass286with1explicit retained-fixture skip; initial
system-Python missingPyYAML run is retained separately, no source workaround.

Publication and combined validation are tracked in [PR126](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/126). The native source candidate isd683068476; later handoff-only documentation is required to remain code-tree-equivalent. Final source-pinned build/test receipts remain private and the PR records actual check outcomes before exact-head merge. No raw captures are uploaded.

The owner also requests the next separate issue/branch for an Apple GPU local-array/scalarization audit after this integration. Do not mix that investigation into this PR. The normal profile now explicitly saves only the four authorized preferences: interpolationOff, pool parentOn/parallaxOn/R0. All other preference values compare semantically identical; the original file and scoped receipt are private.

The combined1262-step native build passes and all seven focused native GPU
suites pass with API/GPU validation. App346ARM64/signing/strict-source checks
pass. Initial CPU CTest selection runs budget/publication/reconstruction but
reports the two preferences/preset executablesNotRun because they were not
built in that explicit target list; this is retained as a coverage failure,
not a passing result. Their named targets are added to the follow-up build.
The water fixture's CMake generation dependency now also names the moved state
include, preventing stale extraction on future incremental builds.


## Always-on MetalFX Temporal promotion — 15 December 2026

Owner explicitly requests both accepted pool fixes always on for every MetalFX
Temporal scale, excluding Aurora, with scoped issue/PR/push/main merge/closure.
This reuses issue125 and its actual-frame/failed-attempt history; it supersedes
the previous product On/Off controls. It does not claim new live-view, five-view,
all-hardware or complete-image certificates. Interpolation remains local/unaccepted.

Branch `codex/issue-125-temporal-production` starts at main
`fabd00e8b4c1406779d6194d793ea8192b02427f` after PR128/issue127 shader promotion.
Both accepted behaviors are automatic only after ordinary successful MetalFX
Temporal admission (50/67/75%): animated-material filtering without the extra
minus-one mip bias and zero-reactivity parallax/atlas history. Existing rigid PBR
producer, material/source/geometry, pose/history/reset, finite-input, native-water
and blend guards remain. Aurora, Spatial and independent views stay outside this
policy. The accepted parallax route does not rely on the M1-specific strict RG16
same-motion comparator; that helper and its strict reference tests remain.

Remove three saved controls, two menu entries and configuration-toggle tracking;
retire persisted names at startup. No new allocations or shader algorithm are
introduced. Remove the 75%/M1 device restriction and low-level reverse-Z predicate;
actual mode/depth fixture coverage is required before promotion. Preserve issue123
Temporal sharpening and the existing default-Off interpolation experiment.

Canonical app/test build, affected mode/depth/history GPU/CPU, preference retirement,
ARM64/source/signature, strict audit and harness qualification are pending. Private
evidence stays under production-promotions-20261215. No new owner login is needed
for this already authorized promotion; broader quality limits remain recorded.


### Production qualification receipt

Core source `6c01c53c433169ada4b99f31b617b8e57a4c6728` passes canonical
`tools/metal/build.sh build --target alchemy-bin almetal_tests alrender_tests
alnative_graphics_preferences_tests algraphics_preset_roundtrip_tests`. Eight
affected CTests pass with Metal API/GPU validation: Aurora317388assertions/3cases;
glass515297/16 (including the new three-scale/two-depth/both-PBR-family matrix);
Temporal sharpening27659593/4; motion53014/17; history2382/27; resourceplan3584/34;
preferences1107checks; presetroundtrip375checks. Existing15 glass cases remain
unchanged below the fixture extension. Actual input/depth/motion, R0 changed/held
parallax rejection and finite reconstructed output are exercised, with reset,
invalid-history and half-subnormal controls. Source review confirms all three
MetalFX Temporal modes, Aurora exclusion and preservation of hard guards.

Harness51 files, strict owned-GL audit and diff checks pass. Review app70013 embeds
6c01c53c43;346 ARM64 slices, deep/strict ad-hoc signature and UUID checks pass.
ExecutableSHA256 `3673906f6df16feb6d26f1e63c6898c54caa3d753ab5c0937ff5560b72e46353`;
builtin remains byte-identical to the qualified shader promotion:
`883e2b1559dd2d62e05e7b1f815579275a22fc6c58092a289359e3c185ae43ce`.
Supported pinned OpenHTJ2K provenance is retained from the same canonical dependency
bootstrap. No new viewer session, runtime decoder observation, live quality/FPS
comparison, other-GPU certificate or notarization is claimed. Owner acceptance
remains the actual69969 pool result plus explicit always-on/main/release decision.
The later receipt commit changes documentation only; no further configure/build
is used to relabel this qualified app. Next: retire all three experiments.
