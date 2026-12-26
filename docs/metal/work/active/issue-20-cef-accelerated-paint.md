# Issue #20 — macOS accelerated CEF frame lifetime and sizing

[GitHub issue #20](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/20)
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

## Repair

- A cached Metal device and queue in the CEF helper copy each BGRA frame into
  a separate helper-owned IOSurface. The helper waits for that copy to complete
  before returning the original surface to CEF. The existing Mach handoff
  transfers the completed snapshot with its bounded send timeout.
- The viewer registers a browser's receive slot before requesting accelerated
  paint. An unavailable endpoint leaves CPU paint selected. One pending frame
  is held per active browser. Closing a browser drops its slot and any late
  frames. The submitted Metal copy retains its own imported frame through
  completion without a viewer-side wait.
- The viewer admits snapshots that match the current negotiated content
  size. It reverses rows into the used rectangle of the existing padded
  destination and clears the unused area to the browser's opaque background
  color. The media storage, UV ratios and input coordinates keep their
  existing padded convention. The ordinary CPU path is unchanged.

The helper now allocates and GPU-copies one snapshot per delivered paint,
including a callback-scoped wait. The viewer may clear destination padding.
The actual cost and end-to-end in-world behavior remain separate review
questions.

## Focused evidence

On M1 Max / macOS 27.2.1 / Xcode 26.6, the helper fixture verified two
distinct 7 × 5 copies after immediate overwrite of the source. The same
fixture failed when the snapshot was replaced with a retained alias to the
producer's surface. The test also rejects invalid dimensions and formats.

A private loopback HTML fixture ran the actual bundled Chromium framework
and candidate helper with the production Mach receiver. Both accelerated
and CPU paint delivered the intended colors at 301 × 193 and after resize
to 417 × 231. The raw accelerated BGRA rows matched the CPU content after
flipping. A held snapshot retained the same pixels while the page changed.
A second 333 × 177 tab kept painting after the first was unregistered and
closed. Late ports for the retired first tab delivered no frame. The short
control run also retained sampled surfaces and did not by itself reproduce
a CEF recycle event. The owned-copy fixture provides that counterexample.
The loopback receiver fixture and the rendered Metal destination fixture
verify different boundaries. No in-world account was used.

With Metal API and shader validation enabled, the rendered destination test
passed 154 assertions. It copied 5 × 7 and then 7 × 5 into the same 8 × 8
backing, checked every texel for orientation, retained detail and freshly
cleared padding, and rejected an undersized backing. The original exact-size
IOSurface test and the rest of the Metal GPU suite passed. The helper
snapshot and shutdown-handshake CTests also passed.

The implementation keeps the original Mach send timeout. An immediate
queue-full drop could otherwise lose the final paint of a static page under
brief backpressure. The receive slot accepts only a send right, matching
the release operation used on replacement and teardown.

## Review checkpoint

ARM64 Release 26.4.0.69613 was rebuilt from application source
`8ce1c8ec1778a5cb7f947b22ade713683b791c70`. The official build wrapper
completed on the preceding implementation checkpoint, followed by an
incremental Release viewer, helper and focused test rebuild at the exact
application source. The normal app verification passed for all 346 Mach-O
slices and the deep ad-hoc signature. The builtin metallib is unchanged.

| Bundle component | SHA-256 |
| --- | --- |
| Viewer executable | `2db0203e01c51ce2b71ec17568a9812d530942da0b95ed86a388cc01d0e9a0f0` |
| CEF helper | `9f876431587c94f510ea3abf59f2a8e7b3c0e451be068999a784209001333c1b` |
| Builtin metallib | `e8dbb23be140015875b36164f7c5e6ede8f2c7b0d39e80d6920c6bdc8196ef0b` |

The loopback test passed again with that exact bundled helper hash and final
receiver source. The packaged setting remains 0. Strict GL source audit and
the documentation harness passed.

The final Release test pass included `almetal_tests/almetal_gpu_test`,
`media_plugin_cef/mac_surface_snapshot` and
`llplugin/shutdown_handshake_contract`. Two extra llrender groups
(`alpipeline_buffer_publication_metal_test` and
`alimage_native_coverage_test`) fail the same 19 assertions on the review
build and on the exact starting branch. Their runtime builtin shader compile
hits the open PPD-629 dialect issue. Two of the matched coverage failures
also report a false native scale-down result. Their failing source locations
and expressions match the baseline. No unrelated test or shader was changed.

Local validation receipts are under
`artifacts/metal/issue-20-cef-accelerated-paint`. The owner approved review head
`8b492ebea9bbdcdcc908bdbb9e1efde949991ea8` on 2026-11-29 for integration
into `codex/apple-silicon-metal` and closure of issue #20. This integrates
the frame lifetime and texture sizing fixes. Accelerated paint is opt-in.
Performance and in-world assessment remain separate.
