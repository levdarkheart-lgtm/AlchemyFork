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

Doctor, public bootstrap, canonical tests-mode configure and final-source build
pass on nativearm64 macOS27.2.1. Built source6d57c5a33e; build targets alchemy-bin,
almetal_light_map_normal_tests and newview_tests. Focused canonical CTest selection
passes: three GPU correctness cases/6170 assertions with Metal API/GPU validation
enabled, plus five CPU retry/reset cases/1741 assertions. The empty stray-case
selection also passes. No validation diagnostic was emitted. Harness metadata,
strict owned-GL source audit and diff checks pass. This is narrow correctness
coverage, not a quality certificate or performance result. Python-peer/compiler
tests were unavailable at configuration because Python3.14 lacks llsd.

Static review verification passes: app26.4.0.69910, embedded source6d57c5a33e,
346ARM64-only slices, strict ad-hoc signature, owned imports, OpenHT receipt and
exact built/packaged metallib. No adjacent app dSYM; no symbolication/release claim.
Normal-profile exact-binary launch and byte-zero log watch are active; startup
confirms OpenHTJ2K0.27.0 pixel decoder. Initial watch delay0.148s is retro-scanned.
The owner drives login/fullscreen/scene; prepared settings/camera are untouched.

No private performance rounds ran. Owner live OFF/ON/OFF is pending; no activation,
live saving, default change or acceptance is claimed. Private evidence:
artifacts/metal/issue-115-half-ssao-20261213. Previous113 source and failed/no-gain
evidence remain separately preserved. PR116 remains draft; PR114 closed unmerged.
