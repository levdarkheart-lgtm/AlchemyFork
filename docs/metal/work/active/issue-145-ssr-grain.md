# Issue145 — angle-dependent SSR peppering

## Production promotion — owner clarification, 19 December 2026

The owner explicitly requires accepted evenly distributed four-ray sampling as
the implementation whenever eligible SSR runs. Earlier default-OFF/menu
descriptions below retain history and are superseded. The issue67/145 combined
[review ledger](issue-67-supported-interpolation.md) records removal of the
setting/menu, startup retirement of old saved controls and automatic main-view
certificate. MSL is unchanged; SSR overall enable and required material/view/
ray-count exclusions remain. No new FPS claim or broad quality closure follows.


Tracking: https://github.com/levdarkheart-lgtm/ReziumViewer/issues/145

Owner reports18December2026 fine terrace/pool-floor peppering, much stronger
at shallow camera angles than looking down; SSR-off removes it. Four owner
screenshots are retained privately with SHA256 receipts. The flower-pot/dog pair
shows the same floor material. This is a new residual/broader-angle quality
investigation linked to PPD628, not an automatic reversal of that accepted fix.

Baseline: origin/main490208a262e4ba33825415d33b4f5eea1e2885f6, clean main and
isolated codex/issue-145-ssr-grain. Owner's screenshots were taken while the
76331/source73f588fcbb preserved70173 app was running; exact shader blob matches
main5359aa2e70b131f172127b98ab1e8bd3651a9992. Accepted142/137defaults, four-ray SSR
floor and execution optimizations are preserved. No new rendering implementation,
ray budget, camera/avatar/environment change, capture or profile launch performed.

## Existing actual-view evidence

PPD628 already traced this terrace's opaque PBR grain into HDR before
reconstruction; prior median roughness~0.20075. SSR-off removes it in both Aurora
and Spatial75%. Minimum-four sampling reduced final high-pass RMS by53.2–53.4%,
with exact phase-matched GBuffer/depth and residual grain retained. Owner accepted
69527 and later69872execution changes. Those acceptance/cost limits remain.

## Current source findings

- SSR is calculated in the viewer on its GPU; the simulator is not rendering
  these reflections. Current surface data and the viewer's colour/depth history
  feed the local sampler.
- almetal_builtin.metal7553 multiplies SSR by an explicit view-angle fade. For a
  front-facing plane it is zero at NdotV>=0.709 and full at NdotV<=0.345, before
  further PBR Fresnel. Normal variations also vary this factor per pixel. This
  is consistent with the down/shallow screenshot difference, not yet a current
  bound-material/per-pixel attribution.
- The current rough ray set uses per-screen-UV/ray-index sine-hash offsets; the
  seed is not varied per frame. Hit confidence is hits/totalSamples times fades.
  With4rays this has5hit-count levels before fades; SSR/probe radiance mix is
  consumed at the same pixel without an SSR-specific denoising pass.
- SSR history is a paired raw scene colour/depth copy, not temporally accumulated
  reflection radiance. Fused/reference and memoryless paths call the same SSR
  policy; the latter's RGBA32F radiance/confidence resolve is same-pixel.
- Four-ray floor remains intact: clamp(ceil(cap*roughness),min(4,cap),cap). At the
  prior~.20075roughness, caps4/8/16 all give4actual rays,32gives7,64gives13. A cap
  change cannot be described as a literal ray-count test. No budget change made.

Live read-only settings after the owner's toggles: SSRoff, iterations25,
step0.1, glossy cap4, Standard0, SDR0, interpolationoff, AA3, ProbeDirectWalkon.
These are current observations, not proof of screenshot-time controls. Owner
subsequently closed the viewer and requested a start link; the newly qualified
70176 app link was provided. Do not silently relaunch or move the scene.

## Other viewers and next evidence

Read-only original Alchemy, Firestorm, official viewer and full Aurora Viewer
source comparison is underway, pinned revisions/URLs to be retained. Distinguish
full Aurora SSR from the FSR-based Aurora reconstruction imported by this viewer.
No actual matched other-viewer image comparison is claimed.

Current normal app was launched without MTL_CAPTURE_ENABLED; native GPU trace
document capture checks this at process launch. No LEAP op exists for raw SSR/
GBuffer export; snapshots use a separate path. Existing source/archived actual
frames are reusable for earlier attribution. Before a behavioral repair, verify
current floor roughness/normal and raw SSR confidence/radiance against its final
pepper pattern in a matched SSR-on/off frame. A controlled capture-capable restart
is needed for that new frame, only when coordinated with the owner. No broad
SystemTrace/per-draw-counter session is selected for this visual question.

Private evidence:
`/Users/dekstroza/.codex/private/alchemy/issue-145-ssr-grain-20261218/`.
Owner acceptance/new-code push approval pending; no rendering code changed.

## Completed pinned source comparison

- Firestorm installed7.2.5.81788/tag4ac201fdc56127de27de34567286885f4e75d194 and
  master7f76b842f6c9dd4cd756d773d5b9b1ab7af89714 share the relevantSSR policy.
  OfficialSLdevelop6ecec6386d172cf074d7b5ee7cf7ce41a4f3f7d7 has byte-identical
  SSR/probe/base-light shaders to currentFirestorm. BothdefaultSSRoff and all
  Macqualitylevels off; installedFSprofilehasnoSSRoverride. This is a plausible
  explanation for rememberedFSappearance, not a matchedruntimecomparison.
- FS/official retain randomized4ray sampling and the sameexplicitanglefade, with
  no dedicatedSSRdenoiser in the inspected route; scenehistory is raw colour/depth.
  OriginalAlchemydevelop822c6b407d3a3cb4a4a628c60029cf246baac548 still reduces
  lowroughness budget4 to1ray, and uses different centered independent coefficients.
  Nativeacceptedfour-rayfloorremainsanimprovementoverthatpolicy.
- FullAuroraViewer main4ddee3ddcd272b526312c2816fabed76081296ff defaultSSRoffinclHigh.
  OrdinarySSRusesone deterministic mirror ray/48steps, excludesroughness>0.5 and
  scalesby(1-2roughness)^2/Fresnel/confidence. No regularSSRdenoiser/history route.
  This avoids stochastic rough-ray noise through a different approximation.
  Separate optionalRT uses GGXhistory/moments/denoising and is defaultoff.
  OurAurora upscalermode imports neitherreflectionimplementation.

ExactsourceURLs, scopedfindings andlimitations are retained in the privateREPORT.
No actual matched other-viewer images, current GPU materials or new rendering
performance/quality acceptance are claimed. No behavioural implementation selected.

## Owner-requested latest viewer link

Ownerclosed70173, thenrequestedstartlink. Exactqualified70176app waslinked and
owneropenedPID98150/source1163fae49b. Actualbinaryhash/writerFD/OpenHTdecoder
areverified; existingnormal-profilelogscannedfrombytezero,watcher98323continues.
NoLEAPinthismanualsession. Earliercontinuousreviewbeforewatchattachment isnot
claimed. Keepowneruse/camera/settings unchanged; no actor relaunch/capture.

Source-onlyinvestigation/docs validation: harness51anddiffcheckspass. No native
build/test/GPUrecordingwasneededforunchangedrenderer. PPD858remainsinvestigating;
all local evidence preserved, owneracceptance/new-codepublication notgranted.


## Follow-up and session lifecycle

The owner asked to continue after receiving the launch link. Rechecked the accepted
PPD628 evidence and current production sampler: the four-ray allocation remains;
its earlier measured reduction explicitly retained residual grain. Source comparison
is complete, without a new native build, renderer change or matched runtime test.

The linked 70176 session subsequently exited normally. Its watcher retained the
safe-quit marker at 2026-12-18T15:34:32Z and no fatal/crash indication. There were
179 warning rows, including fetch/material failures and other review families;
no blanket clean-log or SSR causal attribution is made. Private FINAL/REPORT
receipts now record the exit rather than claiming the watcher still runs.

A bounded follow-up worth evaluating is a more evenly distributed rough-ray set at
the existing ray count, retaining the current reference. Deterministic sampling is
not a guarantee against grain, banding or motion instability. Changing only hit
confidence biases the probe/reflection balance, and a perfect mirror ray changes
roughness semantics. None is selected or implemented as a verified repair here.


## Owner Firestorm comparison with SSR ON

The owner supplied the same Home area at roughly the same time in Firestorm and
native Alchemy, reporting native exposure1 / tone-map mix.75, and explicitly
confirmed Firestorm SSR ON. Default-OFF presets do not explain this pair. Native
is visibly brighter across foliage/furniture as well as the grainy terrace.
Exact camera/extents and Firestorm transfer controls are not all matched, so this
is not an isolated SSR or normalized FPS comparison. Both originals are retained
privately with DisplayP3 metadata and SHA256 receipts.

Exposure1 and mix.75 have direct Firestorm counterparts and the ACES Hill curve
matches. Active automatic exposure and EDR output are not proven for the images;
native startup explicitly reported auto-adjust OFF. SDR clamp-order differences
have the opposite sign to the brighter-native hypothesis for equal nonnegative
HDR inputs. Separate pre-transfer SSR variance from broader illumination/transfer
before attributing the full discrepancy. No rendering changes have been made.

Owner manually reopened qualified70176 as PID99055. Exact binaryhash/writerFD and
OpenHTJ2K were verified; existing contents scanned and new continuous watcher99384
attached. Coverage before attachment is not continuous review. No UI, camera,
environment, profile or process changes were made by this workflow.


## Authorized four-ray quality experiment

Owner explicitly requests evenly distributed four-ray SSR, default off, retaining
the current path, then a built/running review viewer. Class3 quality experiment;
no exact-image or performance improvement is promised. Reuse PPD628 actual terrace
SSR/HDR attribution for this bounded follow-up; current broader-angle magnitude
remains unqualified. The later Firestorm screenshot pair is out of this scope by
owner direction.

RenderMetalSSRStratifiedFourRays is nonpersistent/default false and exposed as
Develop > Rendering > Evenly Distributed Four-Ray SSR (Experiment). Only ordinary
main-view opaque PBR with exactly four effective rays qualifies. Shared shader
helpers default ineligible; water, legacy, transparency, mirror rays, other sample
counts and snapshot/probe/hero/HUD views retain the reference. All reconstruction
modes consume the same SSR producer. No new pass, texture, CPU readback, per-frame
allocation or timing diagnostics is introduced.

The candidate uses one normal-anchored orthonormal basis and four points
(+/-1/sqrt(3), +/-1/sqrt(3)). Coefficient centroid/covariance match the original
uniform square before normalization; replacing its distribution with one ring is
a deliberate quality difference. A guarded least-aligned-axis fallback handles
near-parallel normal/ray basis construction. Angle fade, roughness spread, hit
confidence, probe fallback, traversal and existing four-ray allocation are retained.
Fixed orientation can cause structured aliasing or multiple reflected edges;
identical ray count does not guarantee identical cost.

Validation selected: accepted-library vs candidate OFF exact HDR control; ON
finite/deterministic/actually changed PBR output, excluded counts/mirror exact;
forward/reverse depth; memoryless vs fused full-lighting depth/stencil/history
parity with OFF/ON; focused existing SSR/material/water suites; canonical native
build, application identity/decoder/signature checks. Owner stationary/pan/stop
quality acceptance remains separate. Current70176 is still owner-running; new
issue145 build tree/app will not overwrite it. Ask for normal closure only when
the qualified candidate is ready to launch.


## Local combined review build

Issue146's separately committed narrow media-zoom repair is included only on
codex/issue-145-ssr-review-build for the owner's combined review. Independent
issue145 and issue146 source branches remain separate; no push is authorized.
The reviewed media change stores pre-plugin zoom requests and retains the latest
request across browser recreation. Its source-extracted optimized and sanitizer
CPU fixtures pass23/23, while unchanged main fails10/23. This is a proved state
repair; Destinations hover-flicker attribution/acceptance is still pending.

The initial fresh issue145 build was explicitly stopped after partial compilation;
its log is retained, not counted as a passing build. The review build reuses only
the existing issue141 build in its original physical checkout, switched from clean
693e960 production lineage to the exact issue145 source, then combined with the
media fix. Canonical configuration restores VCPKG_MANIFEST_INSTALL=ON, uses the
receipt-checked shared public dependencies, and stages the distinct Alchemy SSR
Sampling Review app. No CMake cache or owned objects were copied to another
worktree. The accepted70176 app's hashes are retained for before/after proof.


## Qualified owner review70187

Actual application source b74ec01698bf158c931c388a7a22cc666fcade23, combined local
review branch codex/issue-145-ssr-review-build. Independent SSR branch ends63f056;
media product commit5ebe6bd remains separate. Canonical incremental Release build
passes, staged as Alchemy SSR Sampling Review26.4.0.70187; accepted70176binary,
metallib and Info.plist hashes remain unchanged and its deep signature verifies.

Four focused API+GPU cases pass3,529,328assertions, with no skips: candidate ON
execution/repeat/restored OFF and excluded counts/legacy, frozen accepted-library
OFF raw-half equality, memoryless/fused depth/stencil/history parity across both
depth directions and finite/infinite histories, and real-water18phase isolation.
Initial run retained8failed route-expectation assertions because the expanded
fixture wrongly expected bounded traversal for forward depth; production explicitly
certifies only infinite reverse-Z. Corrected only that expectation, retaining HDR
and depth gates, then all four cases pass. Four existing SSR coordinate/isolation,
reflection-policy and water-normal suites pass under API+GPU validation. Three
CPU CTests (native graphics preferences, preset roundtrip, media zoom) pass.
289Python checks pass with1skip; harness51/diff/strict owned-graphics audit pass.
Media generator rejects missing methods without partial output.

All346Mach-O slices are ARM64; embedded source, OpenHT receipt/compiled identity,
owned imports and ad-hoc deep signature verify. Static package helper received a
format-only alpha1 label; no tag/release exists or was created. Initial alpha0
argument rejection is retained separately and is not an application failure.
No broad full-suite, live FPS, fresh actual terrace GPU capture or owner quality
acceptance is claimed. Authored constant-material raw-HDR residual-gradient metric
is about39-40% lower versus the unchanged128budget comparison; that is neither a
physical oracle nor the owner's scene result, and luminance bias is retained.

Owner closed the preceding70176 session normally. Qualified70187 was launched
with the normal profile, explicit private logfile and no autologin/preset/graphics
overrides. PID23712/watcher23713, actual writerFD and OpenHTJ2K0.27 verified;
login screen and version observed via CUA. Startup has no ERROR/FATAL; warnings
remain visible and raw logs/private census are retained. The nonpersistent
experiment starts OFF. Owner should compare the noisy floor stationary, pan and
stop, then check Destinations hover. No source was pushed and both issues/PPDs
remain pending owner verification. Private REPORT/FINAL and receipts retain exact
commands, failures, hashes and current session. Unused fresh-build objects are
removed after preserving its canceled-build log/cache; source/evidence remain.


## Owner follow-up and matched timing

Owner confirms Destinations fixed; SSR looks better provisionally and requests
cost measurement. Same-session owner OFF/ON/OFF, four resolved Frame Profiles per
arm, no rejected/unavailable encoder results, matching recorded context3456x2168.
Main combined-lighting fragment-stage medians14.7251/12.0459/14.8093ms, ranges
14.6628-15.1030 /11.8378-12.3863 /13.3763-15.1823ms. ON saves2.6792-2.7634ms
(18.19-18.66%) in that stage; OFF median drift0.0842ms. Same bound main pipeline
identities; uniform arm state is owner-confirmed, not independently read back.

SSR is inside this encoder: do not double-count the saving or label it isolated
SSR/shader-active time. Frame Profiles have no undisturbed display-frame interval
and exclude ordinary post-display probes; no whole-frame/FPS gain is inferred.
All195recorded stage rows, medians/ranges, raw hashes and limits are private under
timing-comparison/. No builds/tests or new viewer instrumentation ran during the
arms. Owner may move/use viewer after all12saved; experiment is OFF after final
control and remains defaultOFF/local. Full motion/other-view quality is pending.

## Owner-authorized integration and release

After the matched timing result, the owner explicitly requests both the SSR
experiment and Destinations repair merged to main, pushed and released on GitHub.
Retain RenderMetalSSRStratifiedFourRays with Value0/Persist0, its Rendering menu
entry and the existing reference path. This is acceptance of the optional
experiment; broader residual SSR quality/motion and a default flip remain open
under PPD858/Issue145. Destinations is owner-verified and merged separately through
[PR147](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/147), main8a53faedec.

Integrate that base into this review branch. Resolve only register/index/media
ledger conflicts, retaining source-pinned failures and acceptance. Application,
test and tooling source must remain byte-identical to owner-testedb74ec01698;
repeat harness/diff and default/control checks for the documentation integration.
No rebuild or replacement of the running70187app is needed. Release dispatch
will pin the final merged immutable main source and keep raw evidence private.

[PR148](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/148) contains only
SSR product changes against the already merged media base. Root and independent
review confirm the final application/test/tooling source equals acceptedb74ec01698;
no temporary production diagnostics are present. Release notes are refreshed for
Alpha22, including the default-OFF control and bounded timing result. Alpha21
published successfully from490208; Alpha22 is the next unused number. Final
merge SHA and workflow dispatch receipt will be retained on Issue145 and privately.
