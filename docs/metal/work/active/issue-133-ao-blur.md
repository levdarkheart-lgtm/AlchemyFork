# Issue133 — automatic bounded AO blur

Owner-approved production promotion; the original experiment plan below is retained
as history and is superseded by the acceptance/qualification records.

## Original experiment plan

Baseline: origin/main e73f046e4cc66c7f758cfef659d0b28d0fad3193.
Issue: https://github.com/levdarkheart-lgtm/ReziumViewer/issues/133

Class 1: retain the reference by default, require byte-identical RG8 on
both axes, including R, sky and screen edges. Optional bool constant 10
selects masked positive weights with unconditional AO reads and one-fold
mirror selection. Host certifies bounded reach plus checker origin and
rounding margin; small targets, extreme/nonfinite constants fall back.
Only the ordinary main view is initially eligible. Probe, hero, mirror
and snapshot routes preserve their reference. No per-frame PSO creation.

Before code, retained full-resolution two-blur unions were 6.5358/6.7373 ms.
The later Spatial 75% Home stage medians were roughly 2.7/2.5 ms, with
overlapping interval caveats. These are whole-stage ceilings, not predicted
savings. No new performance evidence exists yet.

Owned production files: builtin MSL, world renderer/header, main-view scene
assembly, settings and menu. A separate fixture branch owns its new test
and CMake wiring. Shared production edits are serialized.

Pending: independent frozen-reference GPU RG8 equivalence (H and V), both
Z directions/normal formats, sky/edges/discontinuities, rejected weights
and unsupported footprints; canonical build/verification; API/GPU validation.
Then owner live OFF/ON/OFF, four Frame Profiles per arm, same view/settings,
other experiment OFF, actual selected pipeline/extent proven on first ON.
Report each blur stage median/range and frame interval, no private timing
harness rounds. No speedup claim, owner acceptance or publication yet.

## Owner acceptance and always-on promotion — 16 December 2026

The owner explicitly accepts this AO change, requests removal of the user switch,
and authorizes main merge plus GitHub main push. This supersedes the original
pending/default-off plan above. Existing issue133 is reused; shadow134 is excluded.
Promotion begins from unchanged current origin/main e73f046e4c and retains its
accepted interpolation/UI/pool/shader-array lineage.

The qualified experiment passes196 exact-RG8 scenarios (60 specialized,136 safe
reference selections;16,086 assertions/2cases) with Metal API/Shader Validation.
Owner live70117 Medium samples give horizontal medians2.946→1.555ms and vertical
2.673→1.523ms. Combined stage medians fall about2.54ms; these are per-stage elapsed
samples with overlap/EDR limits, not additive frame savings or a demonstrated FPS
increase. Other arms and failures remain in the private/full trial history.

Cleanup removes settings/menu/cachedcontrol, FC diagnostic metadata, preceding-loop
samples and related temporary profile-test changes. Internal ordinary-main view
qualification automatically selects the existing precompiled bounded PSO when its
unchanged guard admits the footprint. Unsupported views/valid unusual footprints
and legacy libraries preserve the reference; invalid scenes still fail validation.
Retain extent cap65536, finite1e6 bounds, positive centerweight and reach+1<extent.
No per-frame pipeline compilation/allocation/lock is introduced.

Focused regression adds actual renderer selection proof through existing physical
FrameProfile fragment identities: eligible main view chooses the optimized shader
on both axes with exact bytes; excluded view and too-wide footprint choose reference.
The separately frozen196-case fixture remains unchanged. New canonical build,
app and affected GPU checks are pending before publication. No release is requested.


## Final production qualification — 16 December 2026

Cleaned source `e230e8bb7c18d74d573e3486f3ba5a27f5bd4519`, app26.4.0.70116,
passes canonical Release build (`AL_METAL_MODE=tests`, own AO build tree, six jobs,
shared pinned dependency bootstrap) for alchemy-bin, almetal_tests,
almetal_ao_blur_equivalence_tests and almetal_light_map_normal_tests.

Executed on the physical M1 Max:

- AO exact fixture:196 scenarios,60 optimized/136 reference,16,086 assertions in
  two cases, both plain and Metal API/Shader Validation runs; all RG8 bytes match.
- Actual automatic-selection/normal-contract fixture:2,040 assertions in three
  cases with API/Shader Validation; both axes use the optimized PSO only for
  admitted main views, and reference for excluded/wide footprints, with exact bytes.
- Full SSAO rendered contract:9,779 assertions in one case with API/Shader Validation.
- No error, warning or failure row in these executed test logs. Doctor, harness,
  strict owned-GL source gate and diff whitespace check pass.
- ARM64 verification, deep/strict ad-hoc signature, owned imports, embedded source
  and OpenHTJ2K provenance checks pass. No Developer ID/notarization or release.

Executable SHA256 ad753fec9bb81ef750ac0f8999ec22e5c05693d25ba589437c27a655f80f1e98.
Production/test/app metallibs all match
586128a72fec71017d1d7305d1ce8e08b033e3c18ea226833d6fdb94b646d1fa.
The verification tag is a local validation label only, not a created release.
No new viewer run or new FPS study is claimed; the owner's existing70126 remains
untouched. Two independent source reviews found no blocker. Local raw receipts
remain private. Documentation-only commits after e230 preserve application/test
inputs; final prospective main diff is checked before the authorized merge.


## Authorized main integration

[PR135](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/135) merged by expected
head d810546ba8238012552f715c7889fcf42b4a936a as squash eb06d3a985a74890a468b6174389e3d221412f29.
Before merge: current base e73f046e4c unchanged, prospective merge5de15257db3b
application/tools tree equals qualified e230e8bb7c, no conflicts, documentation CI
passes. Branch summary reports protected=false and no enforced required checks;
repository rulesets empty. Admin protection endpoint is403 for the integration,
so that endpoint itself is not claimed inspected. Optional hosted native CI is
queued at merge, not passed or bypassed. All required local native/GPU checks pass.
Issue133 closes through PR135. Local main fast-forwards and merged application/test
inputs equal the qualified source. No private evidence, release or unrelated
experiment is published. Later commits here are receipt-only documentation.
