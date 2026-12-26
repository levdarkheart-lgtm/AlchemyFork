# Issue #8 — ViewerAsset capability ownership

[GitHub #8](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/8) and
PPD-643. Review branch `codex/issue-8-viewerasset-region` starts at
`7d0a05a05d041908722292e13980a57a04ee51d7` on `codex/apple-silicon-metal`.

## Upstream adaptation

The behavior reference is [Second Life 841a177141d7](https://github.com/secondlife/viewer/commit/841a177141d76abaa178a5c16b2c061497e97650).
Select the endpoint from the current agent region immediately before dispatch.
A capability or region-change signal wakes the same wait, which shares one
deadline across all crossings. The no-capability result uses the existing error
and fan-out. The request still uses AP_ASSET and the original URL construction.

Pending subscribers own a common request identity. The coroutine observes that
identity and the storage lifetime across suspensions. Scoped connections release
the waits on completion, timeout or cancellation. A younger subscriber can keep
the current request alive when the original subscriber leaves. Retiring the last
subscriber prevents an obsolete result from settling a replacement request with
the same asset ID and type. This also keeps teardown safe when storage is
replaced before an already queued coroutine runs.

## Focused verification

The ASan/UBSan fixture executes the production queue, coroutine and subscriber
settlement bodies with controlled region, clock and HTTP dependencies. All 83
checks passed. A ready B endpoint is selected after leaving A, including when
A reports capabilities later. Initial region arrival, repeated crossings sharing
one deadline, cancellation, teardown, a younger remaining subscriber and a
later request after cancellation are covered. The retained baseline misses the
wake and current-endpoint assertions. The full baseline fixture did not finish.

Live verification remains a teleport or region crossing with an outstanding
asset request. Local receipts are under `artifacts/metal/issue-8-viewerasset-region`.

## ARM64 review build

All four selected Release suites passed on Apple M1 Max with macOS 27.2.1
and Xcode 26.6. They cover ViewerAsset region ownership, event coroutines,
asset admission and glTF material fetch. The strict GL source audit and
documentation harness passed.

- Build 26.4.0.69579, Alchemy ViewerAsset Region Review, embeds source
  `bc216cc876354acf7f65ecadf2a5ef9bf68ff32e`.
- Executable SHA-256 `4162855d22a19530c495910487f0cb14eca3875da2eae54da9d6b4081137303b`.
- Builtin metallib SHA-256 `e8dbb23be140015875b36164f7c5e6ede8f2c7b0d39e80d6920c6bdc8196ef0b`.
- The executable links OpenHTJ2K 0.27.0. All 346 Mach-O slices are arm64.
  The app passed deep, strict verification of its ad-hoc signature.

## Integration

The owner approved `2bde5c3362aedd5620c9e7ed4710399e3d3a17a9` on 2026-11-29. The approved
change joined `codex/apple-silicon-metal` through a fast-forward. Live verification remains pending.
The merged source passed all 83 ViewerAsset sanitizer checks. The four
source-pinned Release suites passed again.
