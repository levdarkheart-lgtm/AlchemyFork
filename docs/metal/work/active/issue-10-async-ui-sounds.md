# Issue #10 — Asynchronous decoded sound reads and notification residency

[GitHub #10](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/10) and
PPD-644. Review branch `codex/issue-10-async-ui-sounds` starts at
`7d0a05a05d041908722292e13980a57a04ee51d7` on `codex/apple-silicon-metal`.

## Upstream adaptation

The behavior reference is the Second Life sound series
[`7cf392c34cba`](https://github.com/secondlife/viewer/commit/7cf392c34cba385ee368934ae0f57174c721e963),
[`33c6024432da`](https://github.com/secondlife/viewer/commit/33c6024432da503418d309043829efb7897ffd85)
and [`9a5b7942a9ea`](https://github.com/secondlife/viewer/commit/9a5b7942a9ea4bd701321362c8947e1dd3fff8db).
The fork retains its 140-buffer ordinary pool sized for 120 channels. A separate
UUID-keyed collection holds the sounds selected by the notification settings.
When settings change, superseded pins are released once the channel stops
using them. Inventory previews and world sounds use ordinary eviction.

The General WorkQueue reads owned decoded-WAV bytes. The viewer-thread reply
validates the load and engine incarnation before creating a backend buffer.
Requests are coalesced by asset and bounded independently of the ordinary
buffer pool. Playback waits for a ready buffer, and queue loss or transient
buffer scarcity permits retry. FAudio is the active Apple effects backend.
Its mixer retains the existing PCM owner. The same byte interface is implemented
for OpenAL and FMOD, and CoreAudio owns the existing media stream path.

## Focused verification

- The ASan/UBSan audio and WAV fixtures passed 561 assertions in 11 cases.
  They cover owner-thread upload, pending reads, rejected queue posts, stop and
  replacement, queued and synchronized playback, pressure, bounded pins and
  parser validation. A cold-load control linked against the old implementation
  failed four targeted assertions because playback and upload ran in submission.
- In the gated fixture, cold submission took 16 µs, readiness arrived after
  25.932 ms with a deliberate 20 ms delay, and 20 hot play–stop cycles averaged 1 µs.
  These are host fixture observations. The selected pin set has 23 setting
  keys, deduplicated by UUID. Up to eight outstanding reads are allowed per
  engine, each capped by the existing decoded-WAV size limit of 15,876,000 bytes.
- ARM64 OpenAL Soft 1.25.2 compiled with FAudio disabled and passed its audio
  readiness and WAV suites. Native CoreAudio streaming passed all 271 assertions
  in 14 cases in both FAudio and OpenAL builds with the loopback fixture enabled. The proprietary FMOD SDK is
  unavailable on this host. The FMOD memory adapter remains source-reviewed.
- Live listening and notification hitch measurement remain pending. Local
  receipts are under `artifacts/metal/issue-10-async-ui-sounds`.

## ARM64 review build

The active FAudio Release application and both selected sound-loading/WAV
CTest suites passed on Apple M1 Max with macOS 27.2.1 and Xcode 26.6. The
strict GL source audit and documentation harness passed.

- Build 26.4.0.69579, Alchemy Async UI Sounds Review, embeds source
  `604f5fd5fe282352b5f19c2811fc095fba3cbb18`.
- Executable SHA-256 `4912ddf27a6ac1c45c9dbb47e2e7e23069eec06ab1df993a91385c8a463ccee6`.
- Builtin metallib SHA-256 `e8dbb23be140015875b36164f7c5e6ede8f2c7b0d39e80d6920c6bdc8196ef0b`.
- The executable links OpenHTJ2K 0.27.0. All 346 Mach-O slices are arm64.
  The app passed deep, strict verification of its ad-hoc signature.

## Integration

The owner approved `f2644ad36265ae0f01bfc57e82c28ebcc162f930` on 2026-11-29. The approved
change joined `codex/apple-silicon-metal` through a merge. Live verification remains pending.
The OSS FAudio sound-loading and WAV suites passed again with the verified
review executable. All approved audio paths match the merged source.
