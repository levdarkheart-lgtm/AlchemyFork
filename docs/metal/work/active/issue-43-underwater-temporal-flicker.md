# Issue 43 — remaining underwater Temporal/Aurora flicker

Issue: https://github.com/levdarkheart-lgtm/ReziumViewer/issues/43
Status: open, parked backlog by owner direction. PPD-733 is deferred.
**No active assignment or automatic resumption. The owner will return explicitly.**

The owner accepts the implemented issue 26 feature and non-Temporal 69783 scene
rendering and authorizes publishing/merging that source and closing issue 26 as
implemented. [PR 44](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/44) is merged at main
857d8541a28981b6954991fa6da2e1a0bad8b75f; issue 26 closed/completed at
19:27:30 UTC on 2026-12-01 while issue 43 remains open. This does not accept a
remaining-flicker fix. Hosted CI was queued/in progress at merge, not a claimed
pass; the pushed issue branch is retained.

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

Reference criteria only if the owner explicitly resumes: native HDR input and
event/history-qualified output, actual atmosphere D32 reconstruction/water-side
classification and water contribution at the same pixels before behavioral repair.
These are retained proof boundaries, not an active next task or request. Accepted
non-Temporal controls and PPD-737's narrow acceptance remain intact. The owner
discards Xcode Insights and earlier tooling follow-ups; CI is automatic, with no
agent monitoring. This session is complete and no remerge or new source work is needed.

Final owner direction, 2026-12-01: keep this GitHub issue open and parked; the owner
will return explicitly. Do not resume automatically or create associated tooling,
Insights or CI follow-up tasks. Other repository issues are unaffected.

The [parked-backlog closeout comment](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/43#issuecomment-7324313451)
records the owner direction; issue 43 remains open. No additional implementation merge is wanted.
