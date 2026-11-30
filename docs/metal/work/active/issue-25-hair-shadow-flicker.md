# Issue25 — hair-shadow receiver-normal correction

- Issue: [#25](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/25).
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

Pending on this branch: doctor, native wrapper build, focused1802checks and the
12affected suites with API/GPU validation, app verification and documentation
harness. The isolated app is not the entire69693binary: selector changes are
intentionally excluded. Record actual isolated SHA/results before main merge.
Raw evidence stays under ignored artifacts/metal, with no public logs/images.

## Retained experiment allocations

Main previously ended at687; the local experiment allocated688–700. The register
requires ordered contiguous IDs. Compact records688–697 therefore reserve their
real names and observation identities, with full original histories retained on
local performance checkpointab9d575f4cad27f9574e0d85191007ade782497c.
This preserves IDs without publishing unrelated implementations or private audits.
In particular693was owner-verified on the experiment source but its implementation
is absent on this main-based branch; the main record remains open for separate
publication. Other retained records do not claim new main repairs or acceptance.
698/699and final fixture700 are the selected correction. Future ID is701.

## Separate enhancement

[Underwater temporal support #26](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/26)
tracks feasibility/possible implementation, inputs/history and visual tests at
owner request. The current underwater guard remains in this shadow-only change.

## Publication and next action

Publish only this branch; open a PR closing25; verify exact PR head/required checks,
then perform the owner-authorized merge into main. Preserve the experiment branch
and the owner-started viewer. No force push, unrelated merge or release publication.
