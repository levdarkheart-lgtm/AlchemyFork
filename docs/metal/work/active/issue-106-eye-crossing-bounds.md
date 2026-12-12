# Issue106 — conservative eye-crossing light coverage

[Issue106](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/106) continues
the measured light-coverage sequence after the owner accepts Issue104 as
“resolved, onto the next one”. PPD-835 records this separate fallback before repair.

## Source and ownership

- New `codex/issue-106-eye-crossing-bounds` checkout starts from fetched
  `origin/main` d5a564a46b, then fast-forwards accepted Issue104 through
  `f4d4af11695494ed336d576a64fee12b6bf63224`. [PR105](https://github.com/levdarkheart-lgtm/AlchemyFork/pull/105)
  carries Issue104 toward main; merge authorization remains separate.
- The accepted Issue104 application/build and original main checkout remain
  untouched. One separate issue106 checkout/build owns the next change.
- Root owns tracked source/tests/shared ledgers and canonical build. Independent
  read-only agents check geometry, saved input sizing and cross-view shadow semantics.
- Host remains ARM64 M1 Max/64GB, macOS27.2.1. Canonical doctor, shared-provenance
  OpenHT bootstrap and fresh tests configure pass; application build pending.

## Bounded repair and qualification

The accepted helper retains a full viewport when any radius-cube corner crosses
the eye plane. A private CPU geometry prototype over saved main69883 constants
estimates seven narrower camera-outside projector rectangles: 22.0380 → 17.7886
summed viewport equivalents after Issue104, a 19.3% area reduction. Remaining
crossing point records belong to the existing camera-inside batch. Twelve crossing
projector cubes contain the eye and stay full. These are sizing hypotheses until
the production helper and conservative coverage controls reproduce them.

Keep camera-inside/uncertain/fullscreen fallback, existing positive-W bounds,
behind-eye rejection, no-far admission, selected light order/pass ceilings,
reflected-cookie coverage and lighting/shadow shader equations. Qualify exact
stored HDR/depth output with physical Metal tests across material/depth modes.
Captured constants with authored receivers are not actual owner-frame pixel parity.
Use matched complete native/live measurements for any speedup claim.

## First implementation and actual-helper CPU qualification

The new path specializes a certified canonical perspective W=-kZ. An expanded
cube's most-forward face gives finite extrema; its W=0 horizon numerator signs
give the signed infinite limits. Uncertain signs widen bounds. Clamp before
rounding/casting, retain storage orientation and one-pixel padding, and decline
empty/offscreen bounds instead of omitting lights. Positive-W legacy calculations
and camera-inside batching are unchanged; no positive-W cutoff or far plane is added.

Both callers pass Issue104's existing once-per-view certificate of the actual
bound inverse. An independent review caught the initial finite-singular-matrix
gap; this certificate closes it without per-light inversion. The first helper
was not built or run on GPU before correction. Shadow and cookie math stay intact.

The compiled actual-header CPU qualification reproduces42/42 baseline rectangles
and preserves Issue104's exact five omissions. Seven projector rectangles narrow;
the other32 remaining records retain old values. Projector area22.0380→17.8181
viewport equivalents (19.15% less); points remain3.04968. The earlier19.3% sizing
used larger full view-cone face clipping, which is not selected. Uncertified calls
preserve all44 old outputs. Fourteen conservative controls and3.49million seeded
volume/sphere/horizon witnesses find no misses, including visible positive W below
1e-4 and values down to approximately1.05e-37. Witness sampling is not a proof.

Private evidence: `artifacts/metal/issue-106-eye-crossing-bounds-20261212/captured-input-check/`;
`qualification.json` pins compiler/input/binary/header identities. Tested helper
SHA-256 `a71e6d8de1979a8fec77dad2277c0f238a5ba8d42bf21b6a8a93672fd9bbaa5c`.
Captured projection remains reconstructed from actual inverse bytes, not a separately
exported CPU matrix. No GPU or FPS result follows from these CPU checks.

Focused native regressions add side-offset positive lighting across both material
families, depth conventions and HDR modes, shadowed projector output controls,
and a legacy reflected cookie outside direct coverage with a zero-environment
negative control. Physical GPU execution, canonical build/application verification
and owner acceptance remain pending. No push, merge or FPS result for Issue106.

## Separate shadow-slot lead requested by owner

The claim that a behind-eye projector can retain a shadow slot is source-grounded.
Issue104 rejects lighting draws at `renderMetalWorldProjectorLights`; the earlier
`updateDeferredLightTraversalState` still uses broad AABB/priority selection and
`generateSunShadow` keeps current slots through fade/hysteresis. An occupied slot
still performs ordinary-view caster cull/sort/cache-key work. A GPU map redraw is
conditional on caching disabled, invalid slice or changed cache inputs, not merely
slot occupancy. Probe faces reuse retained main-view spot maps, so main-camera
invisibility alone does not establish that the map has no consumer.

The three captured behind-eye projectors all have shadow channel zero; the two
shadowed projectors are different draws. No residual shadow-map GPU cost is
attributed to those repaired draws. This remains a separate source-grounded lead:
prove slot/view/cache/caster/consumer relationships before changing map refresh,
slot replacement or fades. Issue106 changes none of those owners.
