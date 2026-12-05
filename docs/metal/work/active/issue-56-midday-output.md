# Issue56 — Ordinary Midday brightness and terrace grain

Status: investigating; no renderer repair selected.

[Issue56](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/56) tracks the
owner-reported regular-Midday brightness concern (PPD-081) and recurrence of
terrace grain (PPD-628) as separate symptoms. Main baseline is
`985b21e751137411656837959a3af9ec63f6c948`; local branch is
`codex/issue-56-midday-output`. Root owns source/docs and all live actions;
parallel agents performed only read-only reference audits and artifact-only
reader preparation. Original dirty historical worktrees are preserved.

Examined app source8817e3b21454121d752daa47e4761351c60908b9 is runtime-equivalent
to this main. Version26.4.0.69797/executable1718f7941f2ac11786eef1f5a34830e4ad7276daeb799551e4c08be432c8b20e,
UUID21009B9A-DE98-309E-B3E2-ABB570B58205. Initial run231525/PID25252 used the
normal profile and saved login with active byte0 log watch. Both that run and
the later capture-enabled28508 run are now normally closed. Actual pixel decoder
is OpenHTJ2K0.27.0. Observed fullscreen drawable3456x2168 and active Spatial75
world2592x1626. No diagnostic encoder splitting/capture flags or graphics
launch overrides. Do not monitor the separately dispatched Alpha13 release.

## Initial observations before focused capture

- Owner screenshots show excessive-looking bright paving/water and dense fine
  paving grain. Exposure1,ACESmix.7,HDR/SSR/SSAO and SMAAUltra are shown.
- Owner confirms regular Midday, not Legacy. Qualified read-only LLDB routing
  read verifies the known ordinary-Midday local sky; explicit detach succeeds.
  This is routing evidence, not proof of the pixel cause.
- Owner reports SSAO off/on does not visibly change this view. This does not
  establish SSR, reconstruction or any other cause.
- Current log snapshot has0ERROR/FATAL. First HDR presentation is nonclassic,
  exposure1/ACES/mix1; the log only refreshes on preview/HDR/classic changes,
  so it cannot contradict later UI.7 without a fresh scalar observation.
- Common display-post,ACES and sRGB functions exactly match Nov13 audited
  source10b1ab3e72; original1eb44bb also applies static×adapted exposure once,
  then tone maps and converts linear→sRGB once. Static1 is not actual adapted
  multiplier. No doubled exposure/gamma or current clipping is established.
- Accepted PPD628 minimum-four rough-SSR sample arithmetic is still present
  unchanged from0a94aa6fe2/69527. Its floor respects the current configured cap
  (source default4); current cap was unknown at this initial phase and is
  subsequently measured as4 in the captured draw. The accepted test retained
  residual grain despite approximately53% reduction and owner acceptance.
- Issue47 shader retirement does not remove SSR/PBR/post code. No new source
  behavior, exposure workaround, brightness attribution or FPS claim.

Raw supplied images, exact process/log receipts and reader qualification remain
private under the retained candidate run and issue47 artifacts. No account data,
precise locations or raw captures are committed.

## Remaining bounded work

Current sky scalars, owner SSR control and captured sample cap are resolved below.
Inspect the actual floating-point adaptation value/input/output, and use captured
SSR material/history inputs to select a bounded sampling/filtering diagnostic
before any behavioral repair. Retain regular Midday and supported
reconstruction settings. Do not restart broad performance baselines or silently
replace the owner profile. Source changes require their affected native gates;
none have been made here.

## Focused capture — 2026-12-04

Owner's SSAO toggle has no reported visible effect. Owner then confirms SSR-off
cleans the paving and supplies SSR-on/off images. This establishes current SSR
contribution without a numerical matched-pixel comparison or common brightness
attribution. PPD628 is reopened; original acceptance remains historical.

Read-only stopped-memory scalar reads at25252 and28508 both verify regular
Midday with canAutoAdjust=false,gamma1,probeAmbiance1,skyTonemapMix1. Explicit
detach succeeds. This differs from the earlier screenshot's configured.7, but
current saved control was not independently queried and intervening owner
changes are unknown; no UI propagation defect is inferred.

Normal capture-off PID25252 is alive when gpucapture boundaries rejects it as
invalidPID (exit1; helperexit2). Owner explicitly approves one capture-enabled
restart. Existing Python wrapper gains only optional `--capture`; ordinary
launcher behavior is retained. Exact same app starts28508/run232958 with normal
profile, HUD, byte0 watch and captureenabled. Effective active scale remains75;
AA now reportsFXAA, reflecting current owner profile rather than assuming the
olderSMAA screenshot. Home terrace is visibly in view; current known ordinary
Midday routing is reverified. No camera or avatar counts are recorded.

Apple gpucapture boundary3/CAMetalLayer completes1/1displayframes in15.122s,
exit0,10611343651bytes. Storage guard5281GiB follows actual5281.9GiB free;
no arbitrary small trace-size abort. Viewer is gracefully quit before replay,
per standing owner method; byte0watch observes normalQuit in both sessions.
Both retained logs have0ERROR/FATAL in the closing scan. Doctor exits0 for M1Max,
64GiB/Xcode27.2/macOS27.2.1, with existing Swift deprecation warnings. App source
and executable remain unchanged; no new native build is needed for collection.

Apple gpudebug session207 reaches ready:23commandbuffers,76encoders,10274draws,
10dispatches. Main draw`commands/cb18/re3/draw0` uses the actual prepared base-
light geometry-candidates shader. Its inlineSSRbuffer3 is256bytes: screen2592x1626,
trace iterations25/step.1/bias.015/depthreject.001; cap4/adaptiveStep1.6;
reverseZ1/historyActive1. SSR color/depth bindings10/11 both2592x1626.

Peppering is visibly present in exported main base-light color before MetalFX
and final post; original PNG is retained, with a vertical-flipped derived crop
for inspection because the exported row orientation is inverted. The record
establishes the current producer stage plus actual sample budget, not every
ray's hit/miss nor a specific repair. Prior minimum-four arithmetic remains
intact. Inherited four-ray hit coverage and no separate SSR denoiser are leads;
a silent default quality/cost increase is not selected.

Actual display-post draw`commands/cb19/re20/draw0` uses dynamic-exposure/bloom
shader,464B inlinebuffer0: staticExposure1,scalarAdapted1,mix1,ACES1,HDRflag1
(no legacy/bypass). Dynamic texture1 is`@tex356`,1x1RGBA16Float; it replaces the
scalar adaptation, so scalar1 is NOT actual total exposure. CLI export with a
.ktx suffix returns an RGB8PNG (magic/metadata verified), not preserved half-float
data; its saturated red pixel does not yield an exact exposure multiplier/EV.
That value remains unknown and needs raw-float/pixel-inspector evidence.

First export fails because destination directory does not exist; correction
creates it and the same session exports both constants, exposure preview, base
light and final world color. Session207 later expires after its120s idle lifetime;
no such-session query confirms closure. Raw trace/exports remain local/ignored.
No profiler, shader patch, performance claim or source behavior change. Next work
is actual float exposure and a bounded SSR sampling/filtering diagnostic tied to
the captured material/history; do not infer a regression from cleanup alone.

## Documentation checkpoint

Initial harness check fails on CURRENT length and stale compact issue index;
regenerating the index and compacting CURRENT to160lines corrects both.
`python3 tools/metal/validate_harness.py` then exits0 (51requiredfiles), and
`git diff --check` exits0. No application/tool source changes or native tests
are part of this findings-only checkpoint. Publication covers sanitized findings
under the owner's standing instruction to keep investigation results on GitHub;
it grants no approval for a future renderer repair or main merge.

## Original exposure and combined-lighting audit — 2026-12-05

Owner explicitly requests fresh comparison against original auto exposure,
including whether the accepted combined-lighting path changes its input.
Reference 67611 maps to source f66dedb2615be7981a5c30327c8fb5fe333bebde;
its relevant exposure/pipeline blobs match 1eb44bb. Final upstream 408fd6c014
is also inspected because its later depth/stencil sky provenance is the native
PPD-070 contract. The historical external 67611 executable is no longer present;
this is fresh source comparison, not a fresh original-viewer runtime comparison.

Actual Xcode raw KTX export resolves the previously unknown adaptation. Verified
KTX1 / 1×1 / RGBA16F bytes decode to **(3.703125,-1.888671875,-1.8935546875,1)**:
multiplier, adaptedEV, targetEV, validity. File SHA256 is
`71363c63ba9a89320d95c2da374f95e46222f6b81cc7e5df8db36c9fb31c3d0c`.
The display applies static 1 times this dynamic multiplier once before ACES;
the result is about +1.89 stops. Adaptation is close to target, and targetEV is
inside the actual [−2,+2] range. This establishes brightening, not an incorrect
exposure algorithm or incorrect scene input.

The actual 48-byte history constants are exported independently through Apple CLI:
key log2(.18), min EV −2, max EV +2, dt .327639 s, trim 10–95%, rates 3/1, sky weight .25,
center weight mode 1. Compensation is 0 within float rounding. Source comparison
finds matching meter weighting, 64-bin [−16,+12] histogram, trimmed geometric
mean, exposure key, adaptation rates/history and post order for ordinary finite
inputs. Native 32-byte meter / 48-byte history layouts agree with their consumers. The tiny
GLSL .41666 versus exact1/2.4 sRGB exponent difference is insufficient to explain
the measured gain; no double application or gamma-gain repair is selected.

Both original and native meter the completed HDR scene after forward
alpha/water/haze and before DOF/bloom/tone mapping/AA. Combined base→sky→point→
projector uses the same helpers/fragments and additive factors as separate
lighting, then carries the same target into the load-preserving forward
continuation and common meter. Active probe constants are copied into owned
storage and pointers rebound; no combined-only pre-exposure, duplicate lighting
or stale pre-lighting meter copy was found. The relevant producer bodies are
unchanged from accepted PR #48 through 8817/main 985. Existing exact-output fixtures
use legacy environment inputs and an empty downstream continuation, so they do
not establish live active-probe+alpha/water→meter parity. That gap remains
explicit rather than treating source agreement as visual closure.

The 128×72 RGBA16F meter and previous 1×1 exposure bindings are identified. Their
raw export is pending: Xcode's native Save/Export is disabled on repeated attempts
including a graceful application restart and alternate writable destinations.
The console is observed unlocked; no filesystem-permission cause or Apple defect
is established. CLI `fetch ?` confirms textures export PNG only. Saved PNG
previews are not raw floating-point data. The independent original-equation
evaluator passes four hand-equation CPU controls but has not yet evaluated the
actual raw meter/prior. Raw capture remains intact; no extra viewer run is needed.

## Actual SSR inputs and bounded experiment preparation — 2026-12-05

Three Xcode raw KTX inputs are retained: material RGBA8, normal RGBA16UNORM and
packed RG11B10Float history color, all 2592×1626. Exact 336-byte BASE and 256-byte SSR constants
are exported. Current/history inverse projections match exactly; all decoded
history values are finite. The paving interior has median roughness .20560,
95th percentile .24092 and metallic .4; cap 4 therefore supplies four rays there.
Fine authored normal/roughness detail is present, but it does not establish the
pepper source. Individual hit/miss outcomes remain unmeasured.

An artifact-only runner invokes the pinned production SSR helper against actual
captured textures, keeping current and history transforms distinct. Its native
CPU build/import checks and diagnostic MSL compilation/linking exit0. It has not
run on the GPU: raw current/history depth exports remain missing. Candidate
sampling patterns are hypotheses, not a selected shipping change; comparisons
must preserve the mean and cost as well as measure noise on actual inputs.

CLI session 222 is explicitly terminated after inline-buffer export; a later PNG preview
fetch uses oneshot cleanup. Xcode replay is stopped before independent native
checks. Viewer stays closed. No renderer source, default quality change, new
capture, FPS gain or defect closure is claimed. Private raw resources, audit
notes and failed export attempts remain under the issue56 artifact directory.

## Focused combined/exposure qualification — 2026-12-05

The private extension of the existing main-lighting fixture now exercises 20
active radiance/SH probes, both generic and certified prepared opaque selection,
and a real simple-alpha forward continuation. Serial and combined arms own
independent resources. Completed HDR,depth,stencil,every 128×72 meter texel,
initial adaptation and second-frame history agree exactly. Dark-probe and
alpha-enabled/disabled controls establish that the authored inputs affect the
outputs; the bounded candidate mask check inspects only active probe entries.

Final corrected run04 passes 494,074 assertions / 1 case in .738 s, exit 0, with
`MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1`. The executable prints and asserts
the selected bundled library SHA256
`26c5f7732e335bed9a70249869169c789fef92840c641198d0523aba860d6e82`,
exactly the captured app's library. Source/executable/native-library/selected-
library hashes and compile/link/run commands/exits are retained in its final
manifest. This is native serial-versus-combined integration evidence, not an
original-GL runtime comparison, water/haze coverage or live Home parity.

Failed run 01 rejects the private alpha descriptor before rendering because its
double-sided choice violates the existing batch contract. The fixture is
corrected to established culling/UV rules. Run 02 passes but source-loads its
shader library; it is retained separately from run 03's exact-library pass.
Run 04 narrows a positive-control bound check to the 19 active non-fallback probe
entries and passes again. All original attempts remain private. Production and
tracked test source remain unchanged; the reviewed test extension is retained
as an artifact patch rather than dormant application instrumentation.

The ordinary native display caller executes environment.update before rendering;
its unconditional settings update calls the virtual current VOSky.applySpecial,
which sets the same sky later consumed by display-post. This path does not rely
on retired shader binding. Selected-only parsing of the normal profile after
Quit confirms RenderTonemapMix=1, matching captured post mix 1. The earlier UI .7
history is unresolved, but no current control-propagation mismatch is observed.

## Export workaround limits and remaining action — 2026-12-05

CPU-only direct bundle inspection validates the full byte payload of all three
known command-point KTX exports against texture snapshot files at offset 256.
Resource labels,allocation IDs,object pointers and snapshot filenames are joined
before recovering initial meter/current-depth/SSR-depth data. The previous 1×1
initial exposure is recovered through the exact index filename and compressed
store entry rather than a guessed numerical match. This is private bundle
forensics, not a documented Apple raw-export API.

These recovered files remain explicitly marked INITIAL. Known payload matches
do not establish the command timing of every new resource. The initial meter's
independent original histogram target rounds to −1.8974609375, exactly matching
the retained initial exposure's target channel. Current captured target is
−1.8935546875; the four-half-step difference prevents silently substituting
initial meter contents for current compute input. No synthetic prior texture,
current-dispatch parity or shader defect follows. CLI PNG previews are proven
rescaled per resource and cannot replace these floating-point inputs.

Xcode is left at a prepared raw current-meter save dialog for an optional owner
check of its disabled Export button. CPU/source work continues without another
viewer capture. PPD-782 retains this diagnostic obstruction, with actual depth
timing and exact current meter/prior still open. No SSR candidate has run or been
selected; production-helper library preparation is complete. Further GPU work
must avoid competing with the retained Xcode replay/manual check.

## Firestorm and external Aurora Viewer comparison — 2026-12-05

Owner requests comparison of how both viewers implement SSR and whether their
approaches can inform the terrace investigation. The
[source-pinned report](../../research/issue-56-cross-viewer-ssr-20261205.md)
records release/development identities, selected consumers, defaults, source
links and limits. This is separate from the retained Aurora temporal upscaler.
Root owns documentation; agents read independent reference sources and write
only ignored artifacts. No external viewer, new capture or GPU run is used.

Firestorm's released/current opaque PBR SSR gate requires approximately
roughness <= 0.1. Our captured paving interior has median roughness 0.205598;
applying that policy to all 318,463 existing interior pixels admits none.
Native admits all. Aurora's ordinary SSR also admits all under its 0.5 gate,
but its roughness-only fade averages 0.334790 versus native 0.666598. These are
CPU policy projections on our inputs, not external image or total-energy
measurements. Firestorm and Aurora both default SSR off in the examined
settings/presets, so default-looking images are not enabled-SSR controls.

Neither selected ordinary path provides a dedicated SSR denoiser to transplant.
Firestorm uses four randomized rays where eligible and previous completed scene
history. Aurora ordinary SSR uses one deterministic mirror-direction ray, 48 march
steps and a current opaque scene copy; its separate ray-traced path must not be
conflated with ordinary SSR. Source alone does not establish pepper-free output.

Aurora also accounts for sampled-normal-length variance before widening shading
roughness; native PBR has derivative-only filtering. Its open PR5745 instead
proposes separating widened shading roughness from reflection roughness while
addressing a different polished-rim/TAA sparkle report. This is an unmerged
proposal, not a validated cure for our tiles. Inspect actual material mip inputs
and producer/consumer semantics before selecting such a change.

The wider native coverage already exists in original Alchemy references and is
not an established Metal regression. Any narrower-coverage/fade trial must be
identified as a reflection-policy change. Continue bounded estimator/hit-input
work with mean/detail checks; do not silently omit supported rough reflections,
copy a different ray distribution or begin a larger denoiser from this audit.
No renderer repair, FPS gain or defect closure is claimed. Findings publication
follows the owner's standing instruction to keep investigation results on GitHub.
