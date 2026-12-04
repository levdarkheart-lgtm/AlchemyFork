# Issue52 — nonfinite directional-shadow constants

Issue: https://github.com/levdarkheart-lgtm/AlchemyFork/issues/52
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
