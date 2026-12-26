# Issue25 — hair-shadow receiver-normal correction

- Issue: [#25](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/25).
- Branch: codex/fix-hair-shadow-flicker-20261130, base
  7fa2aaf558790bd7a742ee00a28356fa7f87ba05 (current origin/main).
- Owner explicitly authorizes isolation, issue/fix documentation, publication and
  merge into main on2026-11-30. No private capture or release upload is authorized.
- PPD-698/699 are owner-verified for the reported flickering;700retains test setup.

## Scope and invariant

The main directional-shadow/SSAO light-map always unpacked blue as a geometric
normal. Legacy receivers store alpha/environment data there; only PBR stores
packed geometry. Use decoded shading normal for legacy, and keep the existing
PBR marker/decoder, matching original1eb44 getGeoNorm and native projector.
The change is shared by ordinary and fused probe light-map paths. Hair casting,
filter/bias/depth behavior and reconstruction policy remain as main defines them.

Only3indra paths differ from main: almetal_builtin.metal (+8/−2), almetal test
CMake registration (+14), and227line light_map_normal_contract test. Final shader,
CMake and fixture exactly match acceptedb6a2157df5/Review69693. All backend/API,
alrender, dependencies and test harness needed by the fixture already exist on
main. Selector693, its UI/eligibility/presentation tests and all other experimental
production changes are excluded. No new graphics backend or package dependency.

## Existing exact validation and owner acceptance

Apple M1Max/64GiB, ARM64, macOS27.2.1/26B131, Xcode26.6/17F113.
Original source0eb8b1af15/69685 reproduces the owner's forehead/cheek patches in
Standard andSpatial75. Shadows off or hair removal clears the symptom.

Test-onlyfa7dea62ec old shader:1036failed/766passed checks out of1802; PBR control
case passes. Metadata0.5 changes968directional and1024AO pixels in both formats.
Correctedb6a2157df5:1802checks/2cases pass with identical fixture executable SHA
512538570660cf9f450792e01b9d4b01fcd8821952bddf251db6f5e187bdf99a. Both use
explicit offlineMetal3.1 and API/GPU validation. Twelve additional affected native
suites pass, including water, avatar, lighting, shadow and library ownership.

Failed preparation128, runtime dialect629 and incomplete-height700 attempts are
retained privately and in their records; only valid red3/green qualify the change.
Fixture covers forward-Z/orthographic authored receivers and PBR controls, not
this actual hair asset or its material identity. No FPS claim.

Owner opens exact69693/sourceb6a2157df5f24cea033da0e2aef0bd8f32011dce and reports
no more weird artifact flickering. PID30426 starts14:29:55Z, main SHA
475c2fc6ae82fd15e15ef0f86edb81fc268b5252106a146eda7baddf19e69150; actual
OpenHTJ2K0.27.0/M1Max verified. Screenshot14:31:09 has hair/shadows enabled,
ActiveSpatial75 and2592x1626→3456x2168; actual requested4/effective2 agrees.
Single still image is not a flicker measurement; explicit owner report supplies
the functional acceptance. Full app build/346ARM64/source/import/decoder receipt/
license/signature and matched main/helper symbols pass on that candidate.

## Isolated main-based validation

Source027bdb7a4495e12f14ee3b79980f4e1be5a69410 is independently qualified on
M1Max: doctor/configure/build0; all13selected suites pass with Metal API/GPU
validation. Initial run has12pass/one300.24s water timeout while the owner viewer
runs. After owner normal Quit/CLI bundle absence, unchanged water suite and300s
limit pass22583776assertions/11cases in61.18s. PPD-701 and private receipts retain
both results; this does not prove a resource cause or FPS gain. No checks relaxed.

Actual main-based Alchemy Shadow Review69681 app verifies346ARM64, embedded027,
native owned imports, OpenHTJ2K receipt/license/features and deep strict signature.
Main SHA1ff6ad9e05e95de97dc6f32e816a8e1726bbc54cb48cfb29a76214d78642f9c8,
UUIDED39C167-626F-30FA-BC52-93387F6EEB82. Its builtin metallib SHA
b849a3cb9003d4f325155f7d770899050d4bce4d96b452fbb6027630225d1047 equals the
owner-accepted69693library bytes. This integration app is not launched/staged or
claimed as a fresh owner test/dSYM delivery. Source tree retains the exact accepted
shader while deliberately excluding selector693. Raw receipts remain ignored.

Documentation-only receipt commits preserve the qualified027indra tree; local
harness/index/diff checks pass. Final hosted status and main merge belong to the
[PR27 timeline](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/27), not an
inferred result from these local checks. Issue25 is updated with exact validation.

## Retained experiment allocations

Main previously ended at687; the local experiment allocated688–700. The register
requires ordered contiguous IDs. Compact records688–697 therefore reserve their
real names and observation identities, with full original histories retained on
local performance checkpointab9d575f4cad27f9574e0d85191007ade782497c.
This preserves IDs without publishing unrelated implementations or private audits.
In particular693was owner-verified on the experiment source but its implementation
is absent on this main-based branch; the main record remains open for separate
publication. Other retained records do not claim new main repairs or acceptance.
698/699and final fixture700 are the selected correction. Later701retains the
isolated validation timeout/quiet rerun; future ID is702.

## Separate enhancement

[Underwater temporal support #26](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/26)
tracks feasibility/possible implementation, inputs/history and visual tests at
owner request. The current underwater guard remains in this shadow-only change.

## Publication and next action

Owner-approved branch is published through
[PR27](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/27), closing25on merge.
The GitHub timeline records its exact head, final hosted jobs and actual merge;
local native qualification above is source027and remains separately identified.
Preserve qualified shader/fixture, original failures and owner acceptance. Leave
selector experiments and enhancement26 separate. No force push or release upload.

Initial isolated qualification: doctor/configure/full3target build exit0 at
source027bdb7a4495e12f14ee3b79980f4e1be5a69410. Alchemy Shadow Review69681
main SHA1ff6ad9e05e95de97dc6f32e816a8e1726bbc54cb48cfb29a76214d78642f9c8,
UUIDED39C167-626F-30FA-BC52-93387F6EEB82. Built app verify_app, embedded source/
ownedimports/compiled decoder receipt/license and strict signature all exit0.
Its actual builtin library SHA b849a3cb9003d4f325155f7d770899050d4bce4d96b452fbb6027630225d1047
exactly matches accepted69693. It is not launched/staged or claimed owner-tested.

The new receiver test passes1802checks. Water suite exceeds300seconds (300.24)
with owner69693/PID30426 still running, while other suites continue. PPD-701
retains this failed attempt and partial valid comparison output; no asserted
source regression or measured contention cause. Request normal owner Quit, then
rerun this failed case with unmodified inputs/checks. Do not qualify the13suite
set from a timeout or relax assertions. No shipping/harness fix is introduced.
