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
