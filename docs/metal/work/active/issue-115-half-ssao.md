# Issue115 — half-resolution SSAO, crude live gate

Owner selects this Class3 quality trade before projector batching. PR114 is
closed unmerged;113 remains retired. Fetched origin/main d87ea8e62d includes the
accepted104/106/107 renderer and merged PFFFT bootstrap repair111. Local main9c3e
is an ancestor; its accepted renderer is preserved. Isolated branch
codex/issue-115-half-ssao owns this prototype only.

## Opportunity stated before code

Retained113 owner OFF/restored profiles prove non-overlapping H/V fragment
interval unions of6.5358/6.7373ms. Ideal quarter-pixel scaling gives gross blur-only
saving4.90/5.05ms, above the owner's3ms cutoff. AO generation is additional
unisolated opportunity; a separate full-size sun-shadow producer adds cost.
These are optimistic stage bounds, not a whole-frame/FPS prediction. Historical
unshadowed projector allocation is6.24ms after removing now-culled behind-eye
cases, before tighter bounds; reassess before step2. Exposure meter2.09–2.30ms
cannot reach3ms even if eliminated, so step3 is skipped under the owner's rule.

## Authorized crude prototype

One nonpersistent default-OFF switch: Half-resolution SSAO (Performance
Experiment). OFF retains full-size combined RG8 production/filtering. ON retains
full-size sun visibility and separately generates/filters AO at ceil(W/2)xceil(H/2).
BASE reads full sun R point and reduced AO G bilinear. No depth-aware upsample or
graphics quality option before the live gate; no point lights/tiles/projectors.
Native main Standard HDR-lighting only; EDR display allowed. Other views/modes
retain Full. Root owns newview callers/UI/profile context/tests/docs/build;
agent half_ssao_review exclusively owns world.h/cpp and builtinMSL.

Raw AO retains full G-buffer radius/noise units and normalized source UVs.
Half-grid blur depth/packed-normal reads map to full source texels without
interpolation; blur axis deltas preserve displayed radius. Separate targets use
the existing command, pool leases and success/cancel retirement. No new history
or submission owner. Original control blur avoids per-tap half-grid overhead.

## Live decision boundary

No private performance harness rounds before live. Canonical compile/static and
minimal focused correctness checks precede owner normal-profile EDR fullscreen
OFF/ON/OFF, four complete Frame Profiles each and separate frame-interval windows.
The first ON profile must show actual half target extents, full shadow extents
and two selected half blur fragments; requested switch state alone is insufficient.
Profile effective dimensions are recorded after display from successful main
producer descriptors and carry their producer frame.

Report one table: light-map+blurs (including added full-shadow work), combined
lighting and frame interval, medians OFF/ON/OFF with actual coverage/limits.
Do not sum overlapping GPU intervals. Continue to depth-aware upsample/graphics
option/retained Full only if light-map+blurs drops>=4ms. Otherwise retire crude
prototype before the next selected change. Projector batching then has its own
opportunity check and>=2.5ms combined-lighting continuation gate. No main/default/
release approval, private-evidence publication or scene/camera automation.

## Current evidence

Doctor and public bootstrap pass on nativearm64 macOS27.2.1. Configuration is
running; no viewer build, correctness pass, live activation or gain is claimed.
Private evidence: artifacts/metal/issue-115-half-ssao-20261213. Previous113 source
and failed/no-gain evidence remain separately preserved; do not cherry-pick them.
