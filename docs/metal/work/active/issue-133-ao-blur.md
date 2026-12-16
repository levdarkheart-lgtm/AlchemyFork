# Issue 133 — branchless AO blur experiment

Baseline: origin/main e73f046e4cc66c7f758cfef659d0b28d0fad3193.
Issue: https://github.com/levdarkheart-lgtm/AlchemyFork/issues/133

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
