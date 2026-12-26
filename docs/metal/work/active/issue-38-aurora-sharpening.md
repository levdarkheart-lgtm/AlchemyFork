# Issue38 — configurable Aurora Temporal sharpening

Issue: https://github.com/levdarkheart-lgtm/ReziumViewer/issues/38
Base: current main94b3b07c893d53ef5521d7ed748ccd6bed6782c0.
Branch: codex/issue-38-aurora-sharpening, isolated sibling worktree.

## Owner request and authorization

Implement a0–100% Aurora Temporal sharpening slider, default80%,0% genuinely
bypassing RCAS, like original Aurora. Build an exact candidate for owner testing.
Owner explicitly requests separate public issue and pushed work branch with
progress updates; this permits that scoped pre-acceptance branch publication.
It does not authorize main merge, closing an untested enhancement or another
release. Clean production code and meaningful regressions only; no investigation
instrumentation. Existing311/691/697 remain open; no unrelated MetalFX change.

Alpha11 release is already dispatched separately: run46533574263, source94b3,
tag26.4.0.69718-alpha11, publish=true. This feature branch cannot affect it.

## Upstream mapping and initial source observations

Pinned Aurora ee458fbf1d95e98c5b3a55c0027a523bb28d7e7f viewer setting defaults
fsr_sharpness80;0 maps to None,positivepercent to normalized Some. Actual renderer
calls RCAS only when FSR is active and sharpening is Some. Rust rcas_scale maps
positive normalized strength to exp2(2*strength-2);Some(0) is not Off.
The existing native translated accumulate library already contains fs_rcas, but
the host creates/runs only accumulation and unsharpened output. The current native
u.rcas=.25 is unused and does not enable the pass. Existing Aurora frame/encode
interface can carry per-frame normalized sharpness, avoiding an unrelated graphics
configuration framework or new renderer backend.

RCAS remains within the ordered main-world graph before glow-alpha resolve and
native UI. Preserve temporal history/commit/cancellation, effective exposure,
transparency reactivity, depth/motion, output-alpha and supported-mode behavior.
Original capture/quality notes remain historical; no new FPS or quality acceptance
is inferred from enabling a post-filter. Slider affects effective Aurora only;
separate saved normal CAS preference and fallback behavior remain intact.

## Ownership and validation plan

Root owns main pipeline integration, shared build/CMake, register/state/ledger,
GitHub progress and the sole canonical build/delivery. Independent renderer agent
owns Aurora header/host and affected native RCAS correctness tests. Independent
UI agent owns settings/preferences/status/preset wiring and meaningful existing
preference regressions. Independent read-only research checks public MetalFX
sharpness controls; that question does not authorize new MetalFX filters.

Check actual0/80/100 rendered output, upstream mapping,0-pass bypass, positive
pass execution, glow/depth/history preservation and live strength changes. Cover
preset/cancel/reopen and effective/fallback UI state; retain normal CAS/MetalFX
behavior. Run canonical doctor/build, affected native API/GPU tests, app/source/
OpenHT/signature verification, harness and tests appropriate to any tool changes.
Stage a new source-pinned candidate and preserve prior apps/settings/cache.
Owner world acceptance remains pending; issue/branch progress stays explicit.

## Independent regression review

PPD728 records an initial invalid-sharpness test using empty textures: it could
fail for a different input guard. Correct with valid prepared input/output state
and specific rejection before native qualification; do not treat the initial
draft as a passing control. Implementation has the finite/range guard already.
MetalFX research confirms no public strength knob in selected classic scaler APIs;
adding one would mean another filter, so this issue remains Aurora-only.

## Integrated implementation before canonical build

Renderer agentd38d9b5e integrated as7301af569f: ALMetalAuroraFrame.sharpness is
normalized0–1/default0.8; invalid strengths reject before encoding. The exact
translated fs_rcas pipeline runs only for positive strength, reads current
unsharpened internal history, writes output, then existing depth/glow resolve
continues. Positive scaleexp2(2*s−2) matches the upstream mapping. No new history
key/reset, frame resource owner or diagnostics counter is introduced.

UI agent0ef623bbc integrated as876ff7da98: persistent S32 RenderAuroraSharpness,
0–100 integer slider/default80, active-Aurora availability and pending/fallback
reasons. Normal CAS/AA behavior remains. Preset whitelist and real save/cancel/
disk reopen coverage retain missing-key merge semantics and saved normal controls.
Agent proofs:622preference/592reconstruction/189preset checks under ASan/UBSan;
XML and source checks pass. Initial wrong local include path was corrected, with
failed receipts retained. Root adds the3 generator input dependencies.

Root wires the saved percent via clamped integer/100.f into the per-frame input,
removes the stale one-time OFF claim, and updates existing host provenance to
optional RCAS without changing upstream WGSL, generated MSL or embedded strings.
Four translation/provenance tests pass. Historical native parity/cost controls now
explicitly select0; no new80% performance claim follows from old OFF metrics.

Independent review finds no production graph/ownership blocker. New actual-GPU
regression source covers0/80/100, live changes without reset, bit-equal unsharpened
histories, scalar RCAS output oracle, dynamic exposure, flatblack/white, depth and
glow-alpha preservation, plus positive-pass abandonment/recovery. PPD728 initial
weak invalid-input control is corrected to valid inputs and sharpness-specific
failure; native execution is still required. Renderer AppleClang syntax checks
pass; initial test-only integer aliases were corrected with failed receipts retained.

## Separate release/MetalFX questions

Owner asks if live release log arm64-osx-dbg means a Debug viewer. Source confirms
canonical build/package explicitly select Release, targetdependency triplet sets
VCPKG_BUILD_TYPE=release and normal Release flags include-O3/-DNDEBUG. At check,
hosted run46533574263 was still configuring dependencies before viewer compilation.
Default host-support dependencies may build debug/release variants; the live job
archive returns404 until available, so exact dependency/hosted compile commands
are not asserted from that single line. No release optimization change is made.

MetalFX Spatial/Temporal public APIs and installed SDK expose no sharpness-strength
property. A similar slider would require an added filter of ours; changing the
existing bypass could sharpen Spatial's low-resolution input, not an output RCAS
stage. Keep that separate. Apple internal RCAS implementation is not documented;
do not call our normal CAS bypass proof of a named internal RCAS algorithm.

## First native qualification and retained failures

Integrated sourcea3f2069b4f868d660408f7a1062132f54b44c1a3 passes canonical
doctor/configure/full Release build (all exit0),267tool tests/1optional skip,
4translation checks and strict source audit3659files/0blocking/0scan errors.
Actual pipeline/preferences/Aurora host compile commands use-O3/-DNDEBUG,no-O0.
Private artifacts/metal/issue-38-integration retains exact commands/source/exits.

MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1: new Aurora native suite passes;
3preference/preset/reconstruction suites pass. The11-suite broader selection
passes9 and fails2. Water has22583775/22583776assertions passing; PPD729
records presented RMS .00448754397666826>.003 under newly implicit80%.
Historical water quality controls were Off. Set their frame explicitly0, preserving
every threshold and historical population; exact rerun still required. Positive
sharpening increases detail/noise and is not qualified by the old Off RMS gate.
SSR feedback remains pre-Aurora; output RCAS does not feed that retained packet.

The other failure is the existing PPD610 MetalFX foliage quality fixture:
54/70785assertions fail across5cases. It uses MetalFX, not Aurora, and its source/
thresholds remain unchanged. Preserve the failure; do not claim whole-quality
acceptance or expand this enhancement into the retained foliage investigation.
Other9broader temporal/glass/visibility/presentation/scaler/motion/history/spatial/
SSR-coordinate suites pass. Independent final27-file source review finds no
production cleanup or scope blocker.

An initial private a3 staging attempt generated symbols and passed346ARM64 checks
but supplied CFBundleVersion26.4.0d69722 as the release-check tag instead of the
display version26.4.0.69722; the verifier correctly rejected that helper invocation.
Retain its failed receipt; use CFBundleShortVersionString for the final candidate.
This staging mistake did not change bundle bytes or viewer optimization. No owner
candidate was launched or delivered from that incomplete stage.

## Qualified owner-test candidate

Sourcec349670b80f846ff695363738a1e64717ac6f187, display version26.4.0.69723.
Canonical doctor/configure/full Release rebuild all exit0.14affected CTests pass
(no skips) with MTL_DEBUG_LAYER=1 and MTL_SHADER_VALIDATION=1: Aurora inputs,
water, glass, SSR coordinates, visibility, presentation, orchestration, scaler,
motion, history, Spatial presentation and3preference/reconstruction/preset suites.
Water explicit-Off control passes22583776assertions/11cases, RMS .00294699<.003,
mean .267644, spatial contrast .0107991. New Aurora passes317388assertions/3cases.
Keep first80water failure and existing PPD610 MetalFX foliage failure; neither
threshold is relaxed and no all-mode/whole-product quality pass is claimed.

New private delivery directory:
/Users/dekstroza/Alchemy-candidates/issue-38-aurora-sharpening-26.4.0.69723-c349670b80.
Exact app is Alchemy Aurora Sharpening Review.app; matching symbols retained.
DELIVERY.json and command logs record346ARM64 slices/0invalid, source/version/
OpenHT archive/import verification, strict deep signature and matching UUID
04FA062E-7ED4-3F7B-B4A5-CEE88E02CC60, all7commands exit0. Ad-hoc hardened runtime,
not DeveloperID/notarized. Binary SHA256
bcc80666903c917ec49a17fdcf7be269e0d3c3e06ea1d0413159407bc692c3b9.
Built-in metallib remainsb849a3cb9003d4f325155f7d770899050d4bce4d96b452fbb6027630225d1047.

Exact candidate launched at login using ordinary AlchemyNext profile, no account
arguments, settings/cache resets, warning instrumentation or Metal validation
environment. PID27528/start2026-11-30 23:49:00 verified against exact executable,
binary hash and open private logfile. Runtime reports OpenHTJ2K0.27.0 pixel decoder,
M1Max Metal and LOGIN_WAIT; no account/world login or rendered scene accepted.
Owner-session startup-verification.json retains observed gates privately.

Owner next step: use Advanced Graphics → Aurora sharpening (%) while effective
Aurora Temporal is active; compare0,80,100 live, retaining preferred resolution/
Looks.80is default and0skips RCAS. Inspect detail/noise/halos while stationary and
moving; automated correctness is not a new performance or visual-quality claim.
Public issue stays open; pushed issue38 progress branch only. No main merge or
feature release. Final evidence-only commit leaves qualified indra tree unchanged.

Final evidence update initially made WORK181lines; harness rejected the180-line
recovery limit. Condensed the new summary to180lines without dropping evidence,
then reran the gate before publication.

## Owner world observation and session log review

Owner reports “otherwise it looks ok to me” and asks for log health. The exact
69723/PID27528/sourcec349 session reached STATE_STARTED at23:49:54UTC; Aurora67
submissions are observed from23:52:01. Review through23:54:44UTC:0ERROR/FATAL,
latest main completion7544submitted/7543completed/0failed and logical main
admission13034committed/completed/0failed. No Metal/Aurora failure warning is
observed;2test-channel naming warnings contain Aurora only as the channel name.
No system/process low-memory flag. This is session evidence, not all-mode or
performance qualification; exact live slider positions and logout are not proven.

192structured warnings include15texture403s,27material fetch failures/6exhausted
retry notices,8HTTPtimeouts and55unsupported-animation-joint notices. Record the
asset/network symptoms (existing463/466 categories) without claiming root cause
or harmlessness; these
do not establish an RCAS failure or recurrence of the repaired637retry logic.
Known691signal-handler notice occurs once. No311nonfinite-skin or697earlycallback
warning observed in this snapshot; both remain open. Stderr repeats known312:
2grayICC/RGB-PNG warnings and1interlace warning, without input/emitter attribution.

Private health-review.json and immutable health-review-viewer.log retain
1,351,213bytes/4375lines, SHA256
5de33bdf15be3b3e4fa9c93fdfeccd9c0167e9599301050cc7459b16e25e957d.
Owner feedback is a positive visual observation, not an instruction to merge.
No main merge, new renderer diagnosis hooks, setting changes or asset probes.

## Owner acceptance and authorized production integration

2026-12-01: Owner explicitly accepts tested issue38 Aurora sharpening and requests
removal of any added debugging/tracing, clean branch push, main merge and issue
closure, then return to PPD691. No repeated permission or owner test is needed.
Acceptance applies to the requested0–100% control/default80/true0off in69723,
sourcec349670b80f846ff695363738a1e64717ac6f187; native tests prove exact0/80/100
behavior. Live log does not independently record each selected slider position.

Full proposed diff against current-main94b3 is reviewed before integration. No
new investigation/tracing/logging/capture hooks, debug settings or dormant
experiments were added to production. Existing renderer guards/diagnostics stay
unchanged; the existing once-only submission message only loses its stale OFF
wording. GPU encoder names identify production passes. Regression tests cover
real output/history and actual preference ownership; provenance/historical-Off
controls remain necessary. Private launch/log helpers are outside Git/shipping.
Qualified indra treec0186775378f041ed0f7bbd6ca1c1bb0b1a0c476 remains unchanged.
14native suites,267tool tests/1optional skip,4translation checks and source/app/
decoder/signature/symbol gates retain exact candidate identities and limitations.
No cleanup-induced behavior change requires rebuilding an identical viewer tree.

PPD728/729 are owner-verified;691/311/697 and separate610 remain unresolved.
Final evidence-only head is prepared for PR/main integration; actual public merge
identity is recorded after execution. Hosted checks are observed separately;
pending does not count as passing, and repository protection must be respected.
No release/tag operation is authorized by this feature integration.

## Public completion

PR39 merged approved head9fea40f743e0a2dc7781f1cdd82d42296eea4a30 into main
as88560ae254de6feae9b756490f35ff953f00fa5c; issue38 is closed/completed. Remote
main indra tree exactly equals qualifiedc349/owner69723. Expected-head guard,
unchanged main94b3 base, prospective exact-head tree and no protection/rulesets
were verified immediately before merge. Hosted PR checks were in progress, not
claimed passing. No release/tag or new viewer change occurred. Resume signal691
in the [separate task](issue-34-signal-handler.md), preserving this acceptance.
