# Issue #9 glTF material asset recovery

[GitHub #9](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/9) and
PPD-637 track the port from Alchemy
`7263c2dc0343e76f42c1f3d2e819787c7f328ad4` onto the Metal branch at
`8e3e70619cf3215def7c2f658ce09e39550482a6`.
Review branch `codex/issue-9-gltf-material-retry`.

The original fetch callback reports success even when worker decoding returns
false. The material list only fetches on insertion. Upstream retries a failed
asset after 5, 30 and 120 seconds while it has consumers. This port retains
the fork's owned decode handoff, main-thread material mutation and
`notifyRenderDataChanged()` route. Once validated, current-request recovery
will wake the waiting face and preview owners. The existing native
previous-pose/material equality remains the rendering contract.

## Implementation

- Imported Alchemy's `ALGLTFMaterialRetry` policy and focused schedule test.
  The existing material-list update drains ordered due deadlines. A pending
  deadline owns no material reference. A list-only material can age out, or
  re-enter the queue on a new lookup. The cache sweep resumes at its first
  unvisited key so a fixed-size sweep cannot permanently miss an entry.
- Asset storage callbacks carry a request serial. Worker jobs return owned
  parsed data and a read/decode classification. Each reply resolves its
  serial against the current UUID slot on the main thread. Removing or
  replacing a slot cancels its retained callbacks and deadlines. A stale
  decode cannot publish into the replacement or evict its cache file.
- Missing or partial reads and queue refusal report failure. A complete
  cache read rejected by material decoding is evicted on current-request
  settlement, allowing the retry to fetch fresh bytes. A valid glTF document
  without a material entry also fails decoding.
- A changed authored material is published through
  `LLGLTFMaterial::operator=` and `notifyRenderDataChanged()` before
  dependent face callbacks run. Equivalent authored data retains its
  publication revision. Render callbacks rebuild on their first notification
  and on a later published revision, while generic callbacks still observe
  every attempt. Face callbacks confirm the face still owns the expected
  base. Copies retain fetched and baked bindings with independent lifecycle
  state.
- A face may use the fallback between attempts. Overrides can apply to that
  fallback during a retry, so an equivalent successful asset need not trigger
  a redundant rebuild just to reconcile a deferred override. Material
  previews defer while the asset is in flight or waiting for a retry and
  resume through the existing preview lookup after settlement.

## Verification

The deterministic `newview/gltf_material_fetch` fixture executes the
production fetch, decode, settlement, and callback methods with real LLSD,
TinyGLTF, reference counting, and native material publication. It controls
asset storage, disk-read outcomes, frame time, and queue delivery. ASan and
UBSan are enabled. The fixture covers a failed decode and fresh-cache
recovery, partial reads, deadline and exhaustion behavior, queue refusal,
the initial-fetch override gate, stale UUID completions, callback reentry
and cancellation, per-face copy/assignment, and changed versus equivalent
native material publication. Its test-only always-success control fails the
first assertion that rejects a falsely loaded asset.

Nine focused Release CTest suites pass, including the upstream schedule
cases, the actual-method fixture, warning diagnostics, glTF material
parsing, baked proxies and native dependency topology. Three Metal suites
run with `MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1`, covering material
sources, sampling and temporal history. The existing `[material-semantics]`
subset passes 606 assertions in seven cases. Equivalent render
republication retains the previous pose, and changed material inputs
reject the previous pose.

`tools/metal/doctor.sh`, Release `tools/metal/build.sh build`,
`tools/metal/verify_app.sh`, deep strict ad-hoc signature verification,
the strict GL source audit and the documentation harness pass. The app
contains 346 ARM64-only slices. The exact build reached the full-screen
login screen with auto-login off and OpenHTJ2K 0.27.0 active. It closed,
and original preferences and restorable metadata were verified. Recovery
was exercised with deterministic inputs and native offscreen tests.
A live network recovery and in-world preview check remain unverified.

## Review identity

- Alchemy Metal Material Retry Review `26.4.0.69560`.
- Application source `07d01fd0c0ad91a2086000ebac2b3ae9117505eb`.
- Executable SHA-256 `923b7245542a55f51046f56148dd6660859ad3b520a2966eb7c2412d230b0f67`.
- Built-in metallib SHA-256 `e8dbb23be140015875b36164f7c5e6ede8f2c7b0d39e80d6920c6bdc8196ef0b`.
- Private logs and the failing control receipt are under
  `artifacts/metal/issue-9-gltf-material-retry`.
- The application source precedes the focused test and documentation commit.
  The review branch was published at `867e576879`.

The owner approved that head on 2026-11-29. The correction is integrated into
`codex/apple-silicon-metal` on the basis of the retained 69560 verification.
