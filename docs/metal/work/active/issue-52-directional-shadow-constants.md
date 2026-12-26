# Issue52 — nonfinite directional-shadow constants

## Owner accepted; main merge authorized

The owner explicitly requests “Merge to main” after the qualified69800 handoff.
This accepts the reported repair and authorizes source publication and main merge.
The clean application remains exactbc5; no further implementation or runtime
collection is needed. Publication review proves HEADb639 and qualifiedbc5 share
indra tree04f3706415c19402a0c374aead6a3ba6347f07fc. Latest main remains
7ab17fe8c02b4c118243cd568221f09384a5e74c with no base delta.
Only five source/build files change; independent cleanup review finds no temporary
diagnostic/control or issue47 retirement leakage. Completed canonical,2990producer
assertion/native-validation and Midday/Shared/Quit evidence remain applicable.
Subsequent source changes are acceptance/documentation only. PPD781 is verified
by that corrective evidence plus explicit owner acceptance, without inventing a
separate owner-performed test. Earlier pending-owner statements below are history.

[Issue52](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/52) retains the
publication/expected-head PR merge receipt and resulting main SHA. Hosted CI
status is reported separately from successful local qualification; no required
branch checks/rulesets are configured at publication. No release is authorized.

Issue: https://github.com/levdarkheart-lgtm/ReziumViewer/issues/52
Register: PPD781. Owner requests investigation and repair on2026-12-04.
Exact latest-main starting point: `7ab17fe8c02b4c118243cd568221f09384a5e74c`,
including the owner-accepted issue51 cache recovery merged via PR53.
Branch: codex/issue-52-directional-shadow-constants. Root exclusively owns
pipeline.cpp, integration, canonical register/state and the build/GPU slot.
Parallel readers own source/timeline audits and an artifact-only diagnostic patch.
No issue47 retirement source is merged into this baseline.

## Observed failure and scope

The completed eb70/69807 warm Club run150807 reports18230impostor-alpha
rejections,587base-light failures naming nonfinite directional constants, and
16deferred impostor publications. Probe census records587output-admission
failures (stage5/PASS_SIMPLE21/directional map1), while main-shadow failures
remain0. Shared selection completed by15:09:24; warnings start15:10:44, after a
read-only debugger inspection detached15:10:42.872. Warnings stop15:11:27 near
Midday restoration, with fixed Midday independently verified15:11:33.273.
The first invalid scalar and producer, debugger interaction and any regression
origin remain unproved. Original warnings are actual pre-encoding rejections,
so no bad GPU draw/attachment exists to capture until its CPU input is admitted.
Do not weaken the guards or select a graphics-quality workaround.

The full private closed log is4926810B/22435lines/SHA256
020399604e1f02372a687967cde21c7ab961b4df1d359e9b5149792e65b786a2.
The byte-zero watcher retains every byte through normal Quit. Source pipeline.cpp,
almetalworld.cpp and builtin shaders at eb70 match the previous qualified6eda
renderer; cache recovery causation is not established. Separate archive recovery
passes and is not clean-regional rendering evidence.

## Original/native ownership contract before repair

Original revision `1eb44bbd1bdc76d0100c75699bad1fb337e8cb45` pipeline.cpp
generateSunShadow produces mSunShadowMatrix/mSunClipPlanes and packDeferredUBO
copies those values for shading. Native current main retains the same split and
perspective-fit calculations, plus prior accepted finite orthographic padding.
packDeferredConstants copies into mNativeShadowData; impostor bridges add no
shadow floating-point math. Native validation rejects nonfinite matrices, clip,
resolution and parameters before encoding. It also examines unused/unbuilt
directional matrices; that is a consumer-coverage distinction, not a proved cause.

Possible singular perspective inputs include fovx0 (1/tan becomes infinite) or
ynear==yfar after a large virtual-origin subtraction. These are source hypotheses.
The split-power hypothesis is weak with default exponents(3,3,2); do not clamp
without actual evidence. Follow the first bad producer rather than sanitizing the
consumer, changing cascade/probe selection, dropping shadows or changing daylight.

## Bounded diagnosis and acceptance

Add temporary failure-only producer/pack diagnostics, capped by site, naming
first nonfinite group/index and actual fit branch/scalars with frame/pack/cube
context. Add bounded actual environment-routing proof using public C++ accessors,
so the first Shared reproduction needs no debugger pause. Preserve every render
calculation/guard. Run the established Python launcher with normal saved profile,
byte-zero log watch, fullscreen, actively applied Midday; then focus on Shared
environment in the affected Club. No camera/avatar-count capture or broad
performance recording is requested. Close viewer before offline heavy work.

Once the first producer is established, make a small ownership/math repair, add
meaningful actual-code failing/passing coverage, and run canonical build/app and
affected native checks. Remove temporary diagnostics before the final clean
candidate; verify Midday plus Shared at runtime and retain complete log-close
evidence. Deliver a source-pinned candidate with matching symbols and the same
Python normal-profile/autologin launcher. Owner acceptance/publication remains
pending for this new repair. Native AA, GTAO and general performance work remain
separate.

## Actual first producer reproduced without a debugger

Temporary diagnostic sourcebd67f733d3caa3f714fc29f6ed14cf80ad2b8f67 builds0/33.835s
after canonical doctor0/0.415s and configure0/5.252s. verify_app0/26.845s finds
346ARM64 files; deep/strict signature exits0. Executable SHA256
48d33b4ce258542ff7926cf33e81327d827ff1e8c87a68054c9dc78e176c0c3f,
UUID9B25BBBC-1D5C-3693-9359-B3E00EC9A6F1, natural version26.4.0.69796.
No render calculation or guard changed.

Normal-profile Python/autologin Club run20261204T173123Z/PID79731 includes
continuous byte-zero log watch and actual OpenHTJ2K0.27.0 startup evidence.
Native fullscreen3456x2168/GameModeOn is observed; live controls show shadow2,
mainLighting1, Spatial75%/mode4,2592x1626→3456x2168. Public environment getters
prove fixed Midday17:31:41 then settled Shared/ENV_PARCEL17:32:07.
No debugger attaches, process pause or target-memory read occurs.

At17:33:16/frame1971, probe pack1/cube capture/cascade1of2 has a finite saved
view and successful inverse. Its perspective fit produces fovx=0, fx=+inf,
then light_projection[0]=-inf. Packed sun_matrix[16]=+inf follows in the same
frame. Clip values are(0.324805,16,12.8,19.2), ynear11.7011/yfar39.7622,
fovz0.8/fz0.916826, fit error0.00000521339 below cutoff5, FOV cutoff0.8.
Thus the accepted fovx<=cutoff condition admits zero before1/tan(fovx).
This is the actual first incorrect producer; neither a bad camera inverse nor
unused cascade validation causes this occurrence. The existing original finite
ortho box is min(-2.5,-28.6747,-7.85869),max(-1.5,-0.613701,27.6361),
near_z28.6586/near_free0.028. It provides the existing conservative fit for this
singular perspective case without dropping the map, shadowing or environment.

The completed run has540base-light nonfinite failures,19600impostor-alpha
rejections and16deferred publications. Fixed Midday restored17:33:56 is proved
by both main/probe getters; no matching warning follows before normal Quit.
The final log5093561B/23546lines/SHA256
bd077e4c5441871e9601763146eab75eddf0fd882b642e05f492313fabadce5b
has2914INFO/20320WARNING/0ERROR-FATAL. Watcher ends process_absent, raw bytes
match exactly and kernel independently confirms PID absent. Private evidence
and original diagnostic executable are retained under
artifacts/metal/issue-52-directional-shadow-20261204/.

Selected bounded repair: make the existing projection construction a small
private producer helper, shared verbatim with CPU regression coverage. Select
the existing orthographic fit when a zero/invalid perspective angle or nonfinite
perspective matrix cannot represent the receiver extent. Decide before modifying
the perspective view origin; preserve valid projection coefficients/depth
conventions, all shadow guards and scene/environment selection. Remove temporary
logging before delivering the clean owner candidate. Implementation follows.

## Repaired producer and focused native/runtime validation

Sourceed215c47be052d45dc806a67cd9b68844cff02a2 builds0/42.841s after
doctor0/0.608s/configure0/5.511s. Four affected CTests pass in58.901s with
Metal API and shader validation both1: actual projection producer, existing
render matrices, shadow gather and prepared avatar/probe transparency.
App346ARM640/30.612s and deep/strict signature0/0.506s pass. Version69798,
exe SHA256dde059d67aa3f8d6b678f3d4798661ae691d3bd2212df6a26d70d79cdda74a58,
UUID09151F52-0B3F-3EED-B5A2-58DD5F34AB83. Independent helper/caller review
confirms projection selection happens before view inversion/translation, preserves
ordinary coefficients/reverseZ/NaN-vertical-angle floor and keeps the original
orthographic view/bounds on fallback. No guard is changed.

Normal-profile Python Club run20261204T174311Z/PID91163 proves fullscreen
3456x2168/GameModeOn, real OpenHT, same Spatial75/shadow2/mainLighting1 and
actual fixed Midday followed by settled Shared/ENV_PARCEL17:43:50. Without
a debugger, the same cascade1 probe zero-angle fit recurs17:45:14 and17:45:25
(four bounded observations, ynear11.7011/yfar39.7622). Every returned matrix is
finite. The17:45:26 census records main/probe failed_views0, every CPU failure
bucket0 and end_incomplete0. There are0base-light nonfinite,0impostor-alpha
rejections and0deferred publications throughout. This exercises the actual repair,
rather than inferring it from a quiet different scene. Fixed Midday restored
17:45:32 is proved; normal Quit and independent kernel absence follow.

Complete byte0 raw log829282B/3022lines/SHA256
28db7a1b9125b43f11fa89e7169ffbdfaf7cb30d8cb95052f8d01420d1a58eb6
has2597INFO/171WARNING/0ERROR-FATAL; watcher ends process_absent and raw bytes
match. Remaining inventory/asset/skinning warning families do not imply a globally
clean log or expand this shadow repair. No FPS/whole-product claim is made.

Temporary first-nonfinite/environment/repaired-fit diagnostics are now removed
from the final source. The projection helper remains identical to this exercised
repair; meaningful CPU tests retain the observed bounds, forward/reverse
containment/depth, ordinary projection bits, invalid coefficients and the original
vertical-angle floor. The original-admitting-zero helper is retained only as a
private red control; it is not a shipping toggle/path. Final clean qualification
and retained owner candidate follow.

The private original-projection control compiles0/1.524s and links0/0.265s using
the actual canonical test-TU flags/libraries, replacing only this test object in
a separate executable. Source provenance checks the original cutoff and all six
coefficient/row expressions; the original finite-output behavior is restored.
The same four regression cases return42:775assertions/36failures,2cases fail
(actual zero-angle matrix and invalid-coefficient geometry), while ordinary
perspective and vertical-floor cases pass. Link map proves the private object
replaces the canonical one, and canonical test executable SHA is unchanged.
Final cleaned green uses the same test body (only private include paths differ).
Initial metadata queries found the Release target under build-Release.ninja and
actual /usr/bin/c++ driver; both discovery errors are retained and caused no build
or canonical-output mutation.

## Clean candidate69800 — ready for owner

Final application source`bc5e5c590391c8d0c6a3e1727f58c3b631c59751` has no new
diagnostic flag, environment logger, first-bad scanner or shipping red-control
path. Only five source/build files change from main7ab17: pipeline fitting block,
its private helper, real producer tests and their two build entries. Independent
prospective-diff review passes. The helper is identical to exercised ed215.

Canonical doctor0/0.501s, configure0/5.429s, build0/34.707s pass. Four focused
API/shader-validation CTests pass0/14.991s: projection2990assertions/4cases,
render matrices127/3, native shadow gather34626/1, probe/avatar transparency
1829148/13. The private old-control test body equals this final test body except
two include paths; its36failures/775completed assertions versus2990green
assertions are retained. verify_app0/28.304s finds346ARM64 files, signature
0/0.488s and strict graphics-source audit0/23.609s pass.

Retained application26.4.0.69800/executable SHA256
1e4fa881c4394112bc462aa00fe541de72bd1f1b476650b204ddb3b8c1879cd2,
UUID5C04A41F-1F04-3D56-BDE5-B6117BD3F90C, is under the private local
Alchemy-candidates/issue-52-shadow-projection-bc5e5c5903-20261204 directory.
Matching dSYM generation exits0/154.592s; copied DWARF1759286440B/SHA256
5732f612582f4dc960654410a116c5a00d82338543791a51838dc34d01d6c1d7
and executable hashes match. DELIVERY.json and the established Python
launch.py/session-ready.py route preserve normal saved profile/autologin, HUD,
Home default, Midday request and byte-zero log watch. No numeric-version pin or
functional renderer/capture override is used. App ad-hoc signed/not notarized.

Final retained-app Club run20261204T175357Z/PID3248 confirms native fullscreen
3456x2168/GameModeOn, actual OpenHTJ2K0.27.0, Spatial75%/mode4, shadow2 and
mainLighting1. A metadata-only reader repin reverses byte-identically, retains
six source/layout dependencies and passes24host/no-process/wrongUUID fixtures
offline before use. Actual read-only Midday, Shared/ENV_PARCEL and restored-Midday
reads return verified with explicit detach (4.780/4.305/4.206s); no target code
executes or writes. The earlier causal reproduction and matched repair witness
used no debugger, so these final verification pauses do not establish the cause.
Shared night rendering is observed; main/probe census has0failed views/output
failures/incomplete passes. Entire final log has0nonfinite base-light failures,
0impostor-alpha rejections,0deferred publications and0archive/pipeline-cache
warnings. Other asset/inventory/skinning/motion families remain; this is not a
globally clean-log or FPS claim.

Normal Quit ends17:57:29 with Goodbye then status:stopped. Final log1071395B/
3738lines/SHA256a2ec3826237f424335726586ca8f70664fd6b57e19e412f1f64b225fd7ef2cc9
has3231INFO/224WARNING/0ERROR-FATAL. The watcher ends process_identity_unavailable
at normal exit; retain that actual outcome. Exact entire watched/raw byte equality
and independent kernel absence establish complete collection with no missing tail.
The close collector initially expected only process_absent, then Goodbye as last
line; both overly narrow collection assertions were corrected against actual
exit evidence, without changing viewer or watcher source. Viewer stays closed.

PPD781 is ready_for_owner, not closed or accepted. Source remains local until
owner review through the consistent Python launcher; findings are published to
issue52. Issue51 is separately merged/closed through PR53/main7ab17. Hosted53
documentation passes; native CI is still in progress at this handoff. No release
was dispatched. Pending47retirement and separate AA/GTAO work are not included.
