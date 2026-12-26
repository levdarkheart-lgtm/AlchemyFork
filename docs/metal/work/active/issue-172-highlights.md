# Issue172 — Basic Highlights response

Issue: https://github.com/levdarkheart-lgtm/ReziumViewer/issues/172. PPD874.
Isolated codex/issue-172-highlights, fetched main
 ee1586cc0da7b6923556e6504ec311fee95cb066. Existing accepted main behavior is
preserved. PPD872/873 and their exact initial ledgers are carried unchanged from
19d6794feb as registration lineage, without coat or Tab production changes.

Owner wants a balanced scene, no longer exact Firestorm parity. They report the
Basic Highlights control appears ineffective from minus1 to plus1. Screenshots
show master and Basic enabled. The current native source UI binding and CPU pack
read RenderColorGradeHighlights, clamp[-1,1] and multiply by0.3. The display-grade
shader adds (1-color)*scaled_amount*highlight_mask after tone mapping; this is
zero at white and changes sign above1. This source equation is a concrete lead,
not actual failing-draw attribution or proof the live setting did not bind.

Current owner viewer is release Alpha29/build70289/source3c152964d2, executable
SHA256 6b0f940ba9378a612b99c08fe5b079b9e1cbf2faefacd88ae959dbc2490395b1,
PID97557, normal profile and sole PNJ2K0.3.0. Actual log writer FD was verified.
Read-only watch attached21:33UTC after reading bytezero; startup live monitoring
was missed. It continues through owner actions; no agent launches/quits/restarts
or changes owner settings. Renderer no-error census is not a clean-content claim:
material/texture request failures and region/voice warnings remain inspected.

Capture correction: the rejected21:26 scene preceded the owner's physical HDR
switch; it was SDR display output despite internal HDR/bloom. Earlier original
PNGs are8-bit with cICP[12,13,0,1] and no gain map. Owner22:00:27 HEIC is10-bit
DisplayP3, ISO HDR gain map BaseHeadroom0/AlternateHeadroom3.321928(log2), ImageIO
HDR contentHeadroom9.999999 vs SDR1. The source image and gain map remain private.
The local image tool does not support original HEIC; an ImageIO SDR preview is
not a visual HDR judgment. HDR pixel/optical brightness is not inferred from PNG.
Last public display transition before that HEIC was22:00:07 activeH16; next is
22:00:30 suppressedH1. This correlation does not establish screenshot tool cause.

Next: actual failing pass/settings/constants and applicable control using existing
capture support, then focused GPU white/near-white/extended response. Current
process was launched without MTL_CAPTURE_ENABLED=1; supported capture requires
that launch-time condition. Prepare it for the next owner-coordinated ordinary
run, without another long Quit test or automatic relaunch. The visual-regression
skill requires actual failing-frame/pass evidence before changing the reported
rendered behavior; synthetic cases can prove separate defects but cannot close
this incident. No renderer behavior, look preset or native HDR rendition changed.

Owned scope: this ledger, PPD874, issue metadata and later qualified grading
control/tests if supported by actual evidence. Serialize shared shaders/pipeline.
Keep failed controls, other grading sections, supported tone maps, quality paths,
alpha and neutral/default output. Owner review remains separate; no source push,
PR, default merge, release or private-evidence upload is authorized.

## Owner capture clarification

Owner opens original HEIC in Preview on the same display and confirms it is much
closer to the viewer. Owner explicitly says ordinary screenshots look completely
burned white/overexposed while HDR capture is closer. The agent withdraws the
physical-HDR overexposure judgment made from SDR PNGs. Do not adjust the viewer
to compensate for that capture rendition. Whether the live HDR scene itself is
still unbalanced is a pending clarification; the live Highlights observation is
separate. No repeated capture, runtime/settings change or artistic preset applied.
Registration ff255a43a9 passes index/51-file harness/diff checks. Current source
is unchanged from main at all application and tool paths.

## Clarified live report and bounded GPU control

Owner clarifies the live HDR avatar looks somewhat overexposed in direct sun;
PNG conversion exaggerates it. This is precisely why they tried Highlights, which
appears unchanged at both extremes in the live view. This clarification preserves
the actual incident; capture-format correction does not dismiss it.

A regression is prepared in the existing EDR grading fixture. It executes the
actual display renderer, packer and loaded shader with a neutral ramp, endpoint
Highlights values(-0.3/+0.3 after the production UI scaling), headroom1/16 and
untoned/default ACES0.7. It checks lower white, adjustment direction above white,
near-black stability, finite/opaque output and master bypass. This is an
independent control-contract test, not the owner's actual avatar/draw evidence.
No production shader or renderer change. Build/execution results follow; expected
old-source failures are not a pass or a repair. Tab review app70293/source4abc9a1b0a
and its qualified branch/symbols stay preserved before build-tree reuse.

## Executed GPU result — control defect reproduced, incident still open

Root-owned canonical build switches to codex/issue-172-gpu-control at41be46a0a6,
with the qualified Tab branch c06e90597e and private70293 app/symbols preserved.
No current owner viewer action. Canonical configure and almetal_tests build exit0.
`MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1 tools/metal/build.sh test -R edr_grading -V`
executes almetal_tests/almetal_edr_grading_test on M1Max, with both validation layers
confirmed in actual output. CTest exits8:12cases,11pass/1newfailure,9629assertions/
30failures. No skipped test entries or inspected Metal validation error messages.
This is the retained old-production-shader failing control, not a passing suite.

White/untoned control remains1.0 at slider -1/0/+1. At actual HDR headroom16,
ACES mix0.7, neutral grey scene input4 produces display-linear3.509765625;
Highlights-1 produces4.515625 and+1 produces2.603515625. Thus negative adjustment
increases this bright result, contrary to its UI recovery promise. Near-black,
master bypass, finite/range/alpha assertions pass. The other11 existing cases pass.
No shader behavior is changed. Real avatar material, exposure, grade flags and
live bound Highlights still require actual failing-frame observation; this
fixture establishes the independent control-contract defect, not whole-scene
attribution or repair. Source/loaded executable hashes, outputs and failures stay
private under issue-172-highlights-20261222/gpu-control.

Owner clarified live direct-sun avatar looks somewhat overexposed and the
Highlights endpoints appear ineffective. Capture-format explanation is partial;
it does not dismiss this report. Source UI/master/Basic/CPU/native pack trace is
consistent, with no control-name mismatch found. A pending owner question asks
whether to preserve the running session or normally quit and launch qualified
Tab70293 with capture enabled/normal profile. Elapsed time is not approval; no
termination, launch, quality/profile edit, source push or publication occurred.

## Owner-selected independent shader correction

Owner now says keep Tab on its branch and investigate this shader defect. Tab
remains on codex/issue-171-review-build/c06e90597e with qualified70293/private
symbols intact; it is not integrated into this source. Treat this local scope as
the independently GPU-reproduced Highlights contract, not a claim that the actual
avatar material/exposure or live UI binding has been captured. Earlier Tab-app
switch question is superseded by this focused scope; current owner viewer stays
running. No push/merge/release or session mutation is implied.

Bounded correction: keep existing endpoint scale0.3, tonal mask, operator order,
SDR/EDR rendition, exposure and other controls; apply Highlights as a color gain
instead of a pull toward white. Negative dims white/extended highlights, positive
boosts them, and zero retains the original path. Gain is common to display-RGB
components, avoiding the old additive bleaching. Existing combined-operator CPU
oracle is updated only at this explicitly corrected operator; thresholds and
other expectations are unchanged. Tooltip describes dim/boost rather than
promising recovery of clipped detail. Regression adds intermediate-strength
monotonicity, colored SDR ratios, H1/SDR and just-above-H1 continuity, and finite
extreme HDR response. Actual shader/compiler/API/GPU and app validation follows;
owner appearance acceptance and incident attribution remain separate.

## Qualified local Highlights review — owner acceptance pending

Application source36898ad418af2202fe96df47d440347a978c13b1, local70296, channel
Alchemy Highlights Review. Mirrored correction b12715baf1 is on primary
codex/issue-172-highlights; product bytes match the source-pinned root candidate.
Tab remains separate at codex/issue-171-review-build/c06e90597e and private70293;
this candidate uses the original main row behavior and contains no Tab repair.

- Doctor exits0 on M1Max/macOS27.3/Xcode27.3; its capability tool emits two
  documented SDK deprecation warnings. Canonical configure/almetal_tests/full
  native build exit0; the corrected built-in Metal library compiles.
- `MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1 tools/metal/build.sh test -R edr_grading -V`
  passes14cases/11734assertions, including the original failing response,
  intermediate strengths/chroma, master bypass, H1 continuity and extreme values.
- Same validation environment, canonical selection of postchain_parity plus
  edr_output/reconstruction/quality passes4/4 CTest entries in160.17s. CPU
  `tools/metal/build.sh test -R '^newview_tests/algradehistory_test$'` passes.
- Named private app copy:346ARM64/0invalid; exact source/PNJ receipt/compiled
  SDK27.3/deployment26.0/imports verify; deep strict codesign passes, ad-hoc only.
  Gatekeeper assessment exits3/rejected; no security policy changes. Strict GL
  source audit passes3678files/0blocking/0scan errors, not a foreign API claim.
- Canonical symbols target exits0:346binaries/8debug files. Matching main/dSYM
  UUID6BE56B01-971B-37F9-BC52-9C02EC1E92E2; executableSHA
  8b72c4b3431df9eb0789341999aa9faafd018254216ebfd2c05537555928d5c6;
  packaged/test metallib equal d983d7df9ff717ac6c8fafaa6063092918aea9ed2b0e009db52f17dfebd35d50.
  Source/app/shader/dSYM hashes and static-only verifier receipt stay private.
  The verifier's alpha1 syntax does not create a tag or release.

## Retained broader-fixture failures and bounded old-library control

Direct actual GPU case `almetal: world display post owns the real post target
formats` with API/GPU1 exits42:1828/1830assertions pass; two unchanged assertions at
almetal_gpu_test.mm28612/28614 expect HDR-float display sampling to be rejected.
All corrected combined-grading expectations pass. Do not report this case as
passing. Actual renderDisplaySample has accepted rgba16_float since49810d07fd3
(7December); the reject assertions date to81f0450b3cf(26October). The CPU owner
is byte-identical between qualified old4abc9a1b0a and this candidate.

A separate private copy of the headless test app with the qualified old d2a94b89
Metal library and the current corrected oracle preserves an independent control;
it never modifies the qualified viewer apps or owner process. Initial API/GPU1
attempt stalls in highShadowPipeline/Metal compiler PSO creation before reaching
the target assertions. One-second sample retained; own PID75981/kernel path/UID
guarded before SIGTERM at336s, exit-15. It is not a baseline pass/reproduction.
One bounded retry(API1/GPU0) completes in80.26s, exit42:1824/1830pass, four expected
old-Highlights-oracle mismatches plus the identical two HDR-sample assertions.
This reproduces the unrelated two failures with the old production library;
it is not a complete old-source test suite or GPU1 result. No production sampling
change, weakened assertion or source cache workaround is introduced. Resolve
these baseline fixture expectations before claiming an entirely green broader
suite/publication qualification; no whole-product test pass is claimed here.

No new viewer run, captures, settings/preset edits or performance result. Existing
Alpha29 owner PID97557 continues with actual-log watch; startup live-watch gap,
asset/region/animation/voice/UI callback/selection warning families remain retained.
Owner checks live Highlights0 then negative value in the next chosen session;
actual avatar cause/UI binding and appearance acceptance remain unproved. PPD874
ready_for_owner for the independently corrected shader contract. No source push,
PR, default merge, release or private-evidence publication. Main remains ee1586cc0d.

Tab qualification metadata is synchronized from c06e90597e for continuity,
including its source-pinned local app and owner-pending status. This copies only
PPD873 and its task ledger; no Tab product/test change is integrated. It prevents
a later pickup from repeating already-completed Tab checks.

## Owner acceptance and scoped main promotion authorization

Owner states: "the highlights slider is fixed, merge to main and push to github".
This accepts the offered70296/source36898ad418 repair and authorizes scoped source
publication/default-branch merge. Tab remains on its separate local branch; no
release or private-evidence publication requested. Broader fixture's two baseline
assertion failures were disclosed in the handoff and remain unresolved; acceptance
does not turn them into passes or certify the full suite. Required CI will be
checked independently; do not bypass it or broaden this into unrelated repairs.

Read-only identity establishes current owner-launched83539 at23:38:02UTC, exact
review executable SHA8b72c4b3/source36898ad418, normal AlchemyNext profile and actual
writer FD. Startup log identifies pnj2k0.3.0 floating-point as sole pixel decoder.
New watcher83840 attaches23:44:15UTC and scans bytezero before following; startup
live monitoring was missed while the owner launched/tested between turns. Logs
retain asset/material failures, mirror warming, UI parser/dummy-control warnings
and normal render eligibility notices; no whole-session clean claim. No agent
launch, Quit, UI/profile change or shader reload performed.

Cleanup review: product diff is only the native Highlights expression and tooltip;
tests are meaningful response/chroma/continuity/extreme regressions and the
explicit corrected operator oracle. No temporary logging, instrumentation,
experimental selector, helper, setting or capture asset is shipping. PPD872/873
and their task ledgers preserve registration/in-flight lineage only; no coat/Tab
product or Tab test changes. All indra/tools product inputs equal accepted36898
(the primary mirrored commit is b12715baf1); subsequent changes are documentation.

Fetched origin/main remains ee1586cc0da7b6923556e6504ec311fee95cb066. GitHub branch
metadata reports protected=false and no required status contexts; repository
rulesets(including parents) is empty. Direct protection read through the plugin
returns403, retained as an access limit rather than evidence of protection.
Final PR head/base, prospective merge tree and CI will be checked immediately
before the owner-authorized merge. No tag/release workflow dispatch is authorized.

## Approved main promotion completed

[PR173](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/173) merged exact
head9465c6a7092679e9842f9093553911d7306a5974 into unchanged baseee1586cc0da as
3d1fc282774cf8d797189e6967f470d7bb5abfe0. The expected-head guard was used.
Prospective2ce00d438633 and final merge trees equal the reviewed head tree
(d64d03e2d7552ad251cfd24ce6d45d7e159ac37a). Final cleanup diff contains only the
accepted Highlights product correction, tooltip, meaningful regressions and
retained registration/qualification metadata; no temporary helpers ship.
Immediately before merge GitHub reports unprotected main, empty required status
contexts and no repository/parent rulesets. Documentation/tooling run51202248061
passes on exact head; optional native run51202248112 remains queued at merge.
No pending check is called passed. Existing local physical/native qualification
is retained without repeating owner tests. Issue172 closes via the PR. Canonical
main fast-forwards to the GitHub merge; product/tools diff against accepted36898
is empty and the original main Tab owner remains unchanged. Tab70293/c06e90597e
stays on its branch. This receipt update changes documentation only; no release.

## Separate moon/exposure observation

Owner supplies HDR HEIC23:44:47 and identifies moon above/behind. A small SDR
thumbnail is used only to inspect directional shadows, never physical HDR
brightness. Source uses the authored Sun/Moon color for direct moonlight;
getMoonlightColor returns getSunlightColor, and getLitLightColors supplies the
native lit-geometry atmosphere owner. Moon Brightness separately scales the
visible moon disc. These are control semantics, not proof of actual-frame light
selection, meter output or a new moon shader defect.

Owner then supplies23:55:41 and23:56:35 HEICs and explicitly reports that the live
scene looks about correct as moonlight with Darkest scene EV set to0. The main
exposure owner reads AlchemyExposureMinEV; the histogram resolver clamps target
EV and publishes exp2(-EV), with temporal adaptation. Therefore after settling,
a minimum of0 prevents automatic gain above1 while still allowing bright-scene
reduction; -2 allows up to4x and -3 up to8x. It does not dim authored moonlight or
override manual exposure/grading. The owner's observation supports excessive
night brightening as a balance lead under Issue149; the actual former metered EV
and per-draw moon contribution remain unmeasured. No global preset/default,
shared environment, current profile, code or viewer-session action is changed.
