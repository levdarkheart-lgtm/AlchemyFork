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
