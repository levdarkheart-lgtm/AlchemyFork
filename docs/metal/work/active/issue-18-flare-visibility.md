# Issue #18 lens-flare visibility coordinates

## Source baseline

- Integration base `f545f449af1fa64f4a4add1354be7ea6fc8253c1` on `codex/apple-silicon-metal`.
- Review branch `codex/issue-18-flare-visibility`.
- [GitHub #18](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/18) and PPD-635 are the scope and disposition records.

## Coordinate contract

At `1eb44bbd`, `generateLensFlareState` and `colorCorrect` use the same projected sun/moon UV because the original HDR and depth use an unjittered projection. The original visibility edge fade, angular footprint, history filter and disabled/hold/active-body lifecycle carry forward.

The native state still reads sharp, pre-reconstruction HDR and completed world depth. The native modern-sky shader reconstructs a ray from `texcoord * 2 - 1` on both axes using the actual jittered inverse projection. The separate sky-body vertex route negates clip Y before Metal viewport conversion. In either case a source UV for a direction is `0.5 + 0.5 * clip.xy / clip.w` in the shader's stored-image convention. `alMetalApplyTemporalJitter` adds `(2*jitter/extent) * clip.w` to clip XY. The visibility coordinate therefore adds `jitter/extent` to both axes using the actual HDR/depth extent. The final flare anchor and its edge fade stay unjittered.

The viewer supplies the raster offset only when the current world actually uses the jittered camera. Native, Spatial and early Linear fallback use a zero offset. A failed already-jittered world retains the existing transaction cancellation policy.
