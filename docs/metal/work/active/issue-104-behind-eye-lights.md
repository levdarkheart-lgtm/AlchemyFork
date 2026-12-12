# Issue 104 — conservative behind-eye light rejection

[Issue 104](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/104) implements
the first owner-selected performance repair from PPD-833. The owner authorizes
starting on 12 December 2026 after the completed Main69883 profile and independent
review. This scope removes proven noncontributing lights; wider eye-crossing
bounds, shader changes and probe/SSAO/alpha work remain separate.

## Source and ownership

- Fetched `origin/main`: `d5a564a46b6f9604bdc114f63d571c3d58ae8a1e`.
- Created `codex/issue-104-behind-eye-lights` from that ref, then fast-forwarded
  the three local diagnosis-only commits through `1ea4183d1f`. The `indra` and
  `tools/metal` trees match fetched main. Accepted renderer lineage is preserved.
- One issue checkout under `.codex/worktrees/issue-104-behind-eye-lights/Alchemy`;
  the original main checkout, accepted application and private recordings remain.
- Root owns production helper/gather changes, tests, build and shared ledgers.
  Independent agents review geometry contracts and existing validation inputs.

## Established failure and invariant

The saved Main69883 main-view inputs establish two one-light point draws and
three projector draws with spheres entirely behind the eye. Their shader radius
tests reject every valid receiver; the current producer nevertheless retains
fullscreen rectangles. The actual projection, constants and draw identities are
retained in the [diagnosis](main-69883-profile-20261212.md).

Reject only under a conservative proof matching the actual native perspective
and receiver reconstruction. Preserve uncertain/nonfinite/nonperspective inputs,
eye-crossing and camera-inside lights, selected-prefix ordering, fixed additive
pass ceilings, deliberate no-far-clip admission and reflected-cookie semantics.
No lighting equation, shader, synchronization or resource lifetime is selected
for change.

## Acceptance and current boundary

- Reproduce the five captured cases before repair and qualify retained boundary,
  invalid-input, projection and view cases through the production helper.
- Prove affected native HDR/depth output remains unchanged with focused physical
  GPU controls. Distinguish authored fixtures from actual captured-frame parity.
- Run canonical doctor/configure/build, affected native tests, application and
  source/decoder/signature checks, strict owned-graphics audit and docs harness.
- A performance claim requires matched complete native/live measurements, separate
  from overlap-aware shader allocations and contradictory isolated counters.
- Owner scene acceptance, implementation publication and merge remain pending.

Doctor passes on M1 Max/64GB, macOS27.2.1, Xcode27.2/27B52. It emits two macOS27
deprecation warnings for its inventory's `isLowPower`/`isRemovable` fields; no
application run or speedup is established by that check. Implementation and
remaining validation are in progress.

## First local implementation and saved-input check

Production change `6b57837e96` computes the exact bound inverse once per view.
Only finite canonical perspective-W and inverse receiver-Z sign proofs enable
the new guard. A sphere's nearest Z must exceed a scale-aware 32-epsilon margin.
Failed certification keeps the prior admission. The rectangle helper and shaders
are unchanged. Both gather loops retain their original selection/pass policies.
`2bbaa87a64` adds PBR and legacy material coverage to the authored GPU regression.
Independent production review finds no blocking issue.

The private compiled CPU harness invokes the actual candidate helper with all
44 retained light records across 43 light draws. It rejects exactly draws
5/6/27/30/32, retains 39 records, and reproduces all 42 available camera-outside
rectangles. Uncertified, uncertain inverse, nonfinite inverse and orthographic
controls retain prior admission. Receipt source is `2bbaa87a64`; production helper
SHA-256 is `54f80275e465edac3522f8fce13a1e22c44f2ba78c5cbe071157783cae02171e`.

Evidence stays private under `artifacts/metal/issue-104-behind-eye-lights-20261212/`,
including `captured-input-check/receipt.json`, exact compiler/runner commands,
inputs and classification. Actual inverse and light bytes are captured; the
projection is reconstructed by exact rational inversion rounded to float32,
rather than separately exported from the CPU. The 42 matching rectangles are
its control. This check is CPU classification, not actual owner-pixel parity,
GPU correctness, all-view qualification or a speedup measurement.

Canonical public bootstrap/configure pass using the provenance-checked shared
dependency directory and a fresh issue-owned tests build tree. The application,
llrender and almetal targets are building. Strict owned-graphics source audit and
the 51-file documentation harness pass. Physical GPU tests, completed build/app
verification, owner acceptance and matched performance remain pending.
