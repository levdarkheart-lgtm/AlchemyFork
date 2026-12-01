# Issue 43 — remaining underwater Temporal/Aurora flicker

Issue: https://github.com/levdarkheart-lgtm/AlchemyFork/issues/43
Status: open. PPD-733 remains investigating; owner verification is pending.

The owner accepts the implemented issue 26 feature and non-Temporal 69783 scene
rendering and authorizes publishing/merging that source and closing issue 26 as
implemented. That decision does not accept a remaining-flicker fix. Keep this
issue open through the issue 26 PR and closure. Publication execution is pending.

Retain source 3867e6feea647eed0003bdf77f5b436e3392b0d3, indra
d87cd79c3fd57c951e01a85609e3a82e40ba0e39 and shader 175d as the accepted baseline.
[Full evidence](issue-26-underwater-temporal.md#existing-trace-cli-export-succeeds-bounded-pixel-conclusion)
and [PPD-733 history](../../POST_PORT_DEFECTS.md#ppd-733--underwater-water-level-rezz-zone-object-breaks-up-across-render-modes)
retain failed candidates, reverts, runtime/source joins and private export paths.

Existing-trace PNGs show local source variation dominated by water, with a smaller
atmosphere contribution. Coverage and reactive masks agree without interior
rejection stripes in the contact domain. Native MetalFX/composite PNGs are frozen
across the selected phases, but event/history freshness is unqualified. RGB8 code
values and the conditional masked geometry control do not qualify native HDR,
exposure normalization or the owner-visible flicker mechanism. Water animation
and jitter aliasing are not classified as normal versus defective by these data.

Next obtain native HDR input and event/history-qualified output, then prove actual
atmosphere D32 reconstruction/water-side classification and the water contribution
at the same pixels before behavioral repair. Preserve accepted non-Temporal
controls and PPD-737's narrow numerical-fog acceptance. No speculative fix,
performance claim, new capture or broader owner approval follows from this ledger.
