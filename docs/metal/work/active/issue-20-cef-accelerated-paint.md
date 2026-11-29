# Issue #20 — macOS accelerated CEF frame lifetime and sizing

[GitHub issue #20](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/20)
covers the two findings registered locally as PPD-656 and PPD-657. The
isolated review branch starts from Apple-first source
`7f5668579b31c97e573bf9f12f522954b1da53f5`. Accelerated paint stays off by default.

## Original behavior and the native boundary

The Quantum source `16b7005d3de9b2094d1683ad79a8bdda7d63c47c` forwards
CEF's macOS IOSurface through a Mach port and later imports it for the
vertically flipped viewer copy. Its GL blit accepts source and destination
regions of different dimensions. In the fork, the native copy requires
matching texture dimensions. The ordinary CPU-painted path continues to
use padded allocation and the valid-content extent to sample the frame.

CEF 154's `OnAcceleratedPaint` contract requires copying pooled frame
contents into client-owned storage before returning. Passing only the
handle does not extend CEF's content lease. The helper must snapshot those
pixels within the callback and keep the delivered snapshot stable. The
viewer must preserve the existing texture publication, orientation, and
browser coordinate contracts while admitting the actual accelerated extent.
