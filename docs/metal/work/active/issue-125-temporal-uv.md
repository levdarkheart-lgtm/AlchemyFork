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
The session is at login readiness; owner login/settling is pending. No behavioral
source edit, native build or GPU repair test has begun in this task.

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
