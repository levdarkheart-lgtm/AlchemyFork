# Issue107 — ordinary opaque probe traversal

[Issue107](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/107) follows the
owner's authorization to try the probe-path optimization and compare it through
Develop → Render Tests → Frame Profile. This is a bounded enhancement; no defect
or FPS saving is invented from the existence of a generic path.

## Baseline and retained work

New checkout `codex/issue-107-opaque-probes` was created from fetched
`origin/main` d5a564a46b6f9604bdc114f63d571c3d58ae8a1e, then fast-forwarded to
Issue106's b20ec86d7a68660f1367c0a8b86c2d041a8bc195. This preserves accepted104
and in-flight106 in both experiment arms, plus the retained diagnosis. Those
checkouts/apps remain unchanged. No main merge or code publication is authorized.

The original main69883 completed Xcode diagnosis identifies base-probe evaluation
as the largest base-shader hotspot. The owner-triggered native profiles compare
earlier69878 with69894: combined fragment median25.859→25.124ms, with adverse and
variable other stages. Packaged shaders/profile implementation are identical.
This compares complete builds, not a single repair or matched sustained FPS.
Private raw evidence and a qualified comparison are retained under the main
checkout's ignored `artifacts/metal/issue-106-live-comparison-20261212/`.

## Selected experiment

The ordinary prepared entry calls generic probe traversal even for an exact
published packet certified as all automatic spheres. Existing accepted opaque
specialization is selected on the SSR-tile path. Add an optional ordinary prepared
companion only for the ordinary main owner and certified packet. Explicitly retain
generic tap arithmetic (`AutomaticTapMath=false`), accepted order/caps/weights,
packed SH, parallax and all actual probe contributions. Preserve the existing
SSR/probe-tile, hero, water, forward and uncertified/missing-PSO paths.

A local nonpersistent/default-OFF `RenderMetalAutomaticOpaqueProbeSpheres`
control is exposed next to Frame Profile. The scene flag is latched with the
existing exact main-view diagnostic predicate. A distinct companion fragment
name attests effective selection in the profile; requested state is separately
recorded in context. This selector/menu and any experiment-only paths require
cleanup before a final publication decision. The owner has authorized preparing
the experiment, not accepting or publishing it.

## Evidence and qualification plan

- First use private captured-input controls to distinguish traversal versus tap
  sensitivity. The reusable typed frozen fixture is an older2592×1626 captured
  workload, adapted to ordinary SSR-OFF lighting; it is not the current3456×2168
  owner frame. Diagnostic ablations deliberately change output and cannot qualify
  a production candidate. Preserve originals and compiler/intervention limits.
- Require exact stored native HDR/depth/stencil and applicable attachment parity
  for ordinary prepared OFF/ON using identical masks/resources, real signed SH
  and radiance, positive independent contribution controls and restored OFF.
  Exercise material/depth modes, caps/neighbors/order, certificate/mixed/manual
  fallback and actual PSO identity. Preserve PPD355's129-pixel water failure and
  Issue101's discarded37-HDR-pixel one-ULP variant. No shared tap-math rewrite.
- Canonical doctor/bootstrap/configure/build and targeted GPU checks, app/source/
  OpenHTJ2K/signature/strict graphics/doc gates. Use provenance-checked shared
  public dependencies; the distinct PFFFT410 uncached-bootstrap blocker remains.
- Owner-assisted same-session alternating OFF/ON Frame Profiles and separate
  capture-free delivery windows. Profile stage elapsed intervals overlap and
  exclude ordinary probes/blits; keep them separate from FPS and shader samples.

Root owns tracked shader/renderer/header/settings/menu/profile/test/ledger edits
and the one canonical build. Independent agents provide read-only source/tests/
measurement review and private frozen-input work; physical GPU work is serialized
against builds and viewer profiling. No performance/owner acceptance is claimed.

## First offline screen

Canonical doctor/bootstrap/configure pass on M1 Max;169 provenance-checked
dependency packages restore from the normal vcpkg cache, including PFFFT.
This does not qualify its unavailable uncached archive. Initial documentation
checks found recovery-file line budgets exceeded; content-preserving compaction
restores the limits and the51-file harness passes. Independent host/control/PSO
and shader/test reviews find no remaining source-level blocker. The radiance
positive control was corrected from fade/weight slot2 to radiance-scale slot1
before any native test run.

Private adapter retains the older2592×1626 captured inputs and adapts the pass
to ordinary SSR-OFF lighting without modifying the originals. Original034fa,
current generic and new traversal paths have exact raw HDR/depth/stencil/lightmap
parity on both20/40-probe retained workloads. Two deliberately image-changing
ablation controls retain finite nonempty changed HDR and restored reference.
One packaged input has75samples per A/B/A phase: original/restored about10.26ms,
walk-kept/taps-stubbed6.430ms, helper-stubbed0.5725ms, and candidate7.296ms.
Three candidate screens report−28.82/−28.90/−29.01% relative to bracket controls.
Compiler interventions are not additive helper self-times. This is isolated
older-input screening, not current-owner-frame replay or viewerFPS. Nominal
thermal state/AC are observed; GPU clock/state is not sampled. Eight subprocesses
exit0 in18.44s; raw scripts/libraries/CSV/hash receipts remain private under
`artifacts/metal/issue-107-opaque-probes-20261212/offline/`. Current-library generic
was checked for exact output but not yet timed separately; a same-library control
will distinguish variant benefit from library/compiler drift. Canonical native
tests/app build and live owner measurement remain pending.

The first canonical build stops at the new late-neighbor fixture: CPU
`ref_neighbor` is a flat4096-int array, while MSL exposes int4 vectors. Three
invalid two-dimensional subscripts are corrected to flat offsets0/63 before any
new native test executes. Original failed `build.log` is retained; no preceding
executable supplies evidence for the failed source. Same-library private A/B/A
then removes the compiler/library-arm confound: generic10.264ms, candidate7.303ms,
restored generic10.264ms, with exact HDR/depth/stencil/lightmap. This remains an
isolated older-input screen. Canonical build resumes in a separate log.

## Qualified local review69898

The resumed canonical build succeeds. A final test-only identity guard requires
nonempty counter results and a known BASE fragment in every comparison arm,
including fallback. Clean source **189eeb65a52f71e1322c5e646530780f8aa2ca30**
rebuilds successfully and embeds in **26.4.0.69898**, channel
`Alchemy Native Probe Review`. No production changes follow1f39ff0e7a.

With `MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1`, canonical `build.sh test`
passes9selected CTests, **36cases/17,586,943assertions**, in99.21s:
candidate lighting (3cases/5,048,307assertions), candidate transparency,
main lighting renderpass, base fastpath, tile sampling, probe fusion,
shader reload, stage timing and manual Frame Profile. New controls cover actual
selected PSO identity, prepared OFF/ON/restored equality, material/HDR/depth
modes, warm/default/mixed/manual/uncertified/view fallback, accepted cap,
late64th neighbor, reordered walks, and independent diffuse/radiance responses.
No selected test skips. Broader Python peers are unavailable in this configure
because its Python lacksllsd; no broad CPU/release qualification is claimed.

Static review verification passes346ARM64 files, embedded source, owned native
imports, music/voice/OpenHTdecoder/OpenJPEGencoder markers, OpenHT source/archive
receipt/license and strict **ad-hoc** signature. UUID
`EFD1FE07-3C23-3BC6-AEC2-E65BB4FA0147`; no adjacent dSYM. Executable SHA256
`345595980c3cf008c6f61820686a5107724cfa4e2ed9f62af3367c7ad1668612`.
Built/packaged source-recording-OFF metallibs match SHA256
`c3550027d1c273c209526477a4178f992eaa7afc9371f601c91e9dab51f794a8`.
Strict owned-graphics audit,51-file harness, settings/menu XML and whitespace
checks pass. No DeveloperID/notarization or foreign-process API claim.

The actual packaged library differs from the private compiler output, so its
frozen qualification is repeated before launch. All5strict old034fa/actual
generic/new/restored checks across both retained fixtures pass rawHDR/depth/
stencil/lightmap. Actual same-library75-sample A/B/A medians are
**10.2625→7.29675→10.2791ms**, with3round differences−28.94to−28.99%.
Six subprocesses exit0 in9.107s; exact library hash is verified before every run
and afterward. These supersede the private-library figures for this candidate;
older fixture/direct-shader/unknown-frequency/isolated-command/FPS limits remain.

Commands use the canonical tests profile, channel above and provenance-checked
shared `AL_METAL_DEPS_DIR`. Actual command/log receipts are private under
`artifacts/metal/issue-107-opaque-probes-20261212/`: doctor/bootstrap/configure,
failed firstbuild, successful resumed/final builds,9CTestverbose output, source
audit/harness, static verifier and actual-packaged frozen suite. Failure receipts
are preserved. No new dependency repair, code push/PR, main merge or release.

## Owner-assisted comparison boundary

Review69898 is opened at23:21:24UTC as PID12536 using the normalAlchemyNext
profile, no graphics/profile overrides, and an explicit private session logfile.
Exact kernel executable and opened log match. Runtime23:21:25 confirms
OpenHTJ2K0.27.0 pixel decoding and version69898. Canonical watcher starts
23:21:43.154 and retro-scans byte0; startup's approximately19s live-monitoring
gap is explicit. The owner controls login/camera/settings and will report ready.
No current owner-scene output comparison, FrameProfileA/B or sustainedFPS has
yet run. Keep the experiment OFF for the control; actual new fragment identity
must appear in ON profiles before interpreting an effect. Session/log review
continues until normalQuit/crash; owner live acceptance remains pending.


## Settled live result and owner acceptance

The owner manually collects four OFF and four ON native Frame Profiles in the
same PID12536/review69898 session. All four OFF profiles are complete:154/154
prepared/measured passes, no rejected/pending/unavailable rows. Bound pipeline
identity is generic in every OFF main pass and the new traversal entry in every
ON main pass. Three ON profiles are wholly complete (38/38 each); the first ON
profile is50/51 because one auxiliary hero/view2 opaque post-deferred counter is
unavailable. Its main lighting row is complete, but exclude that profile from
the primary complete-profile summary; retain the partial receipt.

Main combined base/sky/point/projector fragment-stage medians are
**24.4971ms OFF (four profiles) →18.8835ms ON (three complete profiles)**,
5.6136ms/22.92% lower. All four valid ON main rows have median18.8359ms.
These mixed-encoder stage intervals overlap other GPU work and are not an
isolated base-shader self-time or an additive whole-frame budget.

Separate Apple always-on `metalperftrace collect --last 30s --json` delivery
windows, outside the profile intervals, retain574presented/0skipped OFF and
642presented/0skipped ON over29.99457s each. Delivery is
**19.1368→21.4039FPS (+11.85%)**; weighted mean on-glass interval
**52.2573→46.7028ms (−5.5545ms/10.63%)**. Interval standard deviation rises
2.4253→4.1927ms; raw frame p50/p95/p99 are unavailable because the export
contains one-second aggregates. Both windows identify the same PID/layer and
last-known3456×2168 native Standard scene. ON configuration metadata ends1.984s
early; the actual session log contains no intervening resize/scale change.
Camera/environment were owner-held, not all matrices exported. No restored live
OFF window is collected: the owner sees the improvement and stops further checks.
This is one settled scene/session, not broad release performance qualification.

The owner confirms “I see by fps that it's better” and explicitly approves
“These fixes ... merged to main and pushed.” This accepts the cumulative104/106/
107 candidate and supplies scoped publication and main-merge authorization.
The running viewer remains ON, unchanged. No further live measurements are
requested. Private profile copies/manifests, Apple traces/exports/audits and
actual-log watch are retained under the ignored live-01 evidence directory.
Startup's19s live-watch gap and asset-delivery warnings remain explicit; no
ERROR/FATAL or native lighting preparation/encoding failure is observed through
the accepted measurement interval. Quit is not yet observed.

## Production cleanup for authorized integration

Remove the local experiment setting, menu item and requested-arm context field.
The existing exact ordinary-main owner predicate now directly permits traversal;
retain the internal default-false scene eligibility field for other callers.
Actual packet certification, prepared masks, optional PSO and all generic
fallbacks remain authoritative. This implements the accepted ON behavior without
widening its eligible view/material/probe scope. The shader/library and all
meaningful output/selection regression tests are unchanged. Final affected
build/check results and guarded merge identities will be recorded below.


## Cleaned candidate qualification and integration

Cleanup source **c21ebb901dca733843467e55c0a051c54a36c7df** builds through canonical
`tools/metal/build.sh configure`/`build` as **26.4.0.69899**, distinct channel
`Alchemy Native Probe Final`, preserving the owner-used Review bundle. Canonical
doctor passes. The7affected CTests pass under `MTL_DEBUG_LAYER=1` and
`MTL_SHADER_VALIDATION=1`: **31cases/5,083,762assertions**, no skips/failures,
88.68seconds. Exact selection: candidate_lighting, main_lighting_renderpass,
base_lighting_fastpath, zero_lighting, frame_profile, light_screen_rect_native
and pipeline_local_light_values_native. Earlier9-suite shader qualification
remains retained; unchanged suites are not gratuitously repeated. No extra live
capture, owner login or new FPS measurement is performed.

Final static verification passes346ARM64 files, embeddedc21source, owned imports,
OpenHTreceipt/license/features and strict ad-hoc signature. Executable SHA256
`8a1787400af27cfa0e4361c4fb6544097d89c8f053cad1b21307a52d839c7446`, UUID
`CEF3A347-93BF-3E35-909E-C831CAA1B15D`; no adjacent dSYM. Packaged/built metallib
SHA256 remains exactly `c3550027d1c273c209526477a4178f992eaa7afc9371f601c91e9dab51f794a8`,
identical to measured69898. Strict graphics audit,51-file harness, settings/menu
XML and diff whitespace pass. Actual private logs/receipts are in `final/`.
This is local native qualification with cached dependencies; no uncached PFFFT,
DeveloperID/notarization or whole-product/release claim is made.

Owner-session shutdown is normal: userQuit23:42:43, Goodbye23:42:47 and kernel
absence23:42:48. Full5,974,831-byte actual log exactly matches watcher raw bytes,
SHA256 `1d08a6c2e0f89b72916af16b8ad7b3e1f05fa61ca8b3d1d87c8e559863d1e68b`.
230warnings/0ERROR-FATAL; actual preparation/encoding/completion-failure fields
remain zero. The watcher's critical INFO stats-packet classification crosses
unrelated Native/Render preferences and `failed_resends:0` in one long message;
it is a verified regex false positive, not a native execution failure. Preserve
that raw entry and shutdown/asset/EventPoll warning classifications. The last
periodic completion sample has two pending commands; normalQuit alone does not
supply per-command retirement proof. No viewer is left running.

Owner approval covers104/106/107 main/push, not a release. PR105 merges accepted
104 at6347940e6f; PR108 merges106 ateea7777db4. Docs CI passed for both;105native
CI failed at the recorded PFFFT bootstrap and108native was pending at merge.
No protected required checks or matching rules exist; none was bypassed.
Reconciliation commitb7537a7edc merges those remote commits into107 with an
identical whole source tree to cleanedc21. Subsequent record updates change
only documentation. The probe PR will close107 after an expected-head guarded
merge; main and origin identities must then be verified equal.

For this accepted change, exact stored-output controls qualify removal of
redundant automatic-probe traversal work (Class1 under the owner's newly supplied
rules). It does not introduce a blanket numerical tolerance. Future Class2/3
experiments require their explicit off-default reference switch, certification,
same-frame HDR/display comparison, heatmap, A/B/A and owner five-view gate.
The already accepted104/106/107 scopes are not retroactively reopened.


## Main integration receipt

PR109 merges expected head **6e8fee0737b175b6cc5f5c4a23426550475da03e** into
main at **c06cc1b9ed629f9228cdb7fef54818f8c96b8bcd**. Base was exactly
`eea7777db4826914698cf6c5b7f810c3a5453b40`; GitHub reports merge success.
Immediately beforehand, head/base/mergeability and checks were re-read. Both109
CI jobs were still running, not passed; the repository has no required branch
protection or matching rules. No bypass or dependency repair is performed.
Local main fast-forwards to the identical remote SHA. Its complete `indra/`
tree equals qualified cleanupc21 exactly; following receipt updates are docs only.
Issues104/106/107 are closed by their scoped PRs. Owner-approved source is now
on main and pushed. No further profiling or live default flip is required for
these accepted Class1 repairs; future Class2/3 requirements remain distinct.


## Owner's next-experiment acceptance rules

The owner supplies the following renderer policy drafted with Claude, after
accepting104/106/107. Declare the class before starting a new renderer change.
These future gates do not reopen the accepted exact-output work above.

1. **Class1 — removes work only.** Work proven to contribute nothing may be
   culled/skipped; stored HDR colour and depth must be byte-identical.
2. **Class2 — same mathematics with changed order/storage boundaries.** With
   identical exposure, every display RGB channel differs by at most1/255 SDR
   encoded value. Every raw stored linear HDR RGB channel must satisfy the
   declared1% plus a small absolute near-black allowance. Proposed initial
   experiment formula: `abs(candidate-reference) <= .01*abs(reference)+.0001`.
   The1e-4floor is a proposed allowance in the actual linear HDR target units,
   not a denominator or universal1%relative bound. Report changed-pixel count,
   per-channel maxima and zero violating pixels; reject nonfinite/invalid values
   before error arithmetic. Keep depth/stencil/alpha/coverage exact. Larger
   differences require explanation and repair, not an automatic waiver. The
   reported44-blend simulation motivates a test; it is not actual-view proof.
3. **Class3 — deliberate quality trade.** Provide a graphics setting whose full
   option is the unchanged current path. Owner chooses the default visually.
   Report mean,99.9thpercentile and maximum display-step differences, plus exact
   unchanged pixels outside the change's intended coverage.

For everyClass2/3change, retain a default-OFF runtime switch and the current
reference/fallback. An explicit applicability certificate admits only qualified
HDR/depth/reconstruction/view/snapshot modes; all other modes take the current
route. Compare both paths using the same frame's frozen inputs, full-resolution
HDR and accepted post chain, with maxima/counts and a heatmap. Share exposure,
history/dither/frame inputs without advancing or publishing history twice; only
the selected production result publishes. Existing SceneMonitor compares different
RGB8 frames and is not this same-input HDR oracle. The1/255 rule is an SDR code
budget; qualify a separate EDR transform/headroom metric or fall back under EDR.

Timing requires OFF/ON/OFF in one session/view, four complete native Frame Profiles
per arm, medians/ranges for every stage and a timing-independent workload count.
Disable dual-evaluation/heatmap work during timing; include producer/upload/
allocation/retirement costs and capture-free delivery, without summing overlap.
Canonical build, focused mode-matrix tests and Metal API/GPU validation remain;
add no per-frame allocations. Keep one renderer experiment per branch and push
it for Claude review **before** an owner build: this is the owner's explicit
scoped exception to the usual pre-acceptance local-only rule for that new
experiment. It does not authorize unrelated pushes or default-branch integration.
The owner checks five reference views both ways; default activation follows only
that acceptance, and the old path remains one more cycle. Scope the cycle and
reference-view receipts in the selected experiment's ledger.

The next architectural hypothesis considered is **Class2GPU-built bounded-point
tile lists plus one FP32 point accumulation/store per pixel**, preserving all
light equations, original order/pass ceilings/rectangle membership/inside groups
and projectors. This differs from rejectedIssue58's CPU-bin/ordered-RTZ model;
its no-go result and closed issue remain intact. Historical points are only2.70ms
of shader allocation, versus8.57ms projectors; no major FPS gain is promised.
First establish current opportunity and actual-output error/complete-cost gates;
do not start a tile-size sweep or assume the synthetic tolerance holds. No new
point-light implementation, runtime comparator, default flip or owner build is
claimed in this receipt. SSAO arithmetic remains a separately measured target.
