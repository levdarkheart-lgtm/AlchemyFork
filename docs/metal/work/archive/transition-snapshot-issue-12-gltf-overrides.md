> Historical evidence from another task, captured 2026-11-29 at `ced0199e1638bbbd444a2a5952a71db80483bfea`.
> Described local repairs are not integrated by this maintenance transition.

# Issue #12 — glTF override recovery and cache identity

[GitHub #12](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/12) · PPD-640.
Review branch `codex/issue-12-gltf-overrides` starts at
`5918ddb33d2bd9ee7656d3f5119911fdb95a7261`, after approved issues #9 and #11.

## Upstream mapping

The reference is Alchemy `a2d4a9eb028e831c89da1ee96021d12342dd1f04`.

| Source | Behavior in this fork |
| --- | --- |
| [#689](https://github.com/AlchemyViewer/Alchemy/pull/689), `a50badbfb4d7`, `18e309dee9da`, `b762dfe48d` | Validate a complete incoming face snapshot before any mutation. A later base-material completion reconciles the affected face through the existing setter. A local edit temporarily holds that face until the simulator supplies a new snapshot. An empty snapshot removes earlier overrides even when base material arrives later. |
| [#693](https://github.com/AlchemyViewer/Alchemy/pull/693), `7e4144d21e28` | Store packed objects and UUID-bound overrides in one framed region file. The existing #9 retry path supplies the completion and fallback semantics. |
| [#696](https://github.com/AlchemyViewer/Alchemy/pull/696), `912171ef0c7e`, `7cd514e3e5`, `e8733eb911` and the later edit/preview fixes | Unnamed extra mesh faces inherit the last simulator-counted material and override. Explicit faces retain precedence. Lookup leaves the simulator block intact. Apply grouped edits and activate a local-only preview's block without an echo. Give each editable face its own override value before mutation. |
| [#706](https://github.com/AlchemyViewer/Alchemy/pull/706), `3b66a57e4458`, `09e500c031dc`, with `90799cdb9e82` | Keep overrides with retained entries for their actual UUID. A different UUID retires old data and its dependent children even when the CRC matches. Apply the version 22 transition. |

The final #706 kill rule supersedes the intermediate `1809691101ed` rule.
The upstream inspector counters and Refresh Textures action are separate from
PPD-640. Material publication still goes through the existing face setter and
native semantic comparison. Inherited binding updates the effective faces
directly when the outgoing parameter block is still waiting for its simulator
echo. That avoids recursively replacing the block.

An interest-list kill clears render admission while retaining bytes, UUIDs
and dormant linkset associations. A matching probe can readmit the retained
object. A proven UUID replacement discards obsolete bytes and overrides,
including dormant descendants. An unchecked message header cannot reach
retirement. A snapshot arriving before verified local identity waits for a
named update or confirmed cached probe. Only a confirmed UUID matching an
eligible packed entry can persist.

## Cache format

Version 22 causes a one-time region object-cache refill when upgrading from
v20 or v21. The new record pairs each region's object section with a count
and length-framed LLSD override section. Readers stage the entire file before
publication. Missing, truncated, trailing or otherwise invalid framing
rejects the pair. Individual well-framed entries with the wrong object
identity are discarded. The upstream allowance for up to 16 unreadable but
well-framed override records is retained and logged. Limits include 512 MiB
per file, 10,000 bytes per packed object, depth 16 for persisted LLSD and at
most 45 material faces.

## Controlled results

- The ASan/UBSan production region fixture passes 82 checks. Against
  `5918ddb33d`, six of the 80 checks available on the old API fail. They
  cover interest exit, same-CRC re-entry, terse takeover, UUID isolation
  and authoritative clearing. A retained parent must anchor dormant children
  by UUID. The earlier integration checkpoint `9d48f770a9` fails the
  uncached-parent kill and reuse case. The final candidate passes it.
- The ASan/UBSan split-face fixture passes all 14 checks. The exact integration
  base fails six, including already-loaded material arrival and first-edit
  follower propagation.
- An isolated Release run of the cache suite passed all 33 cases and 4,228
  assertions. A private control with only the disk UUID association guards
  removed failed five assertions in the reused-slot case.
- The material dispatch fixture passes with real fetch and retry method bodies.
  Removing the equal-array-length guard makes malformed input reach mutation.
  The copy-on-edit case passes nine assertions and fails three when linked
  against the prior texture-entry implementation.

The production-path sanitizer fixtures control transport and drawable inputs.
Actual relog, interest exit and visual review in-world remain for owner review.

## Release verification

All 18 focused CTest suites passed on Apple M1 Max. They cover compressed
parsing, UUID claims, orphans, mesh decode, glTF and baked materials, retries,
cache persistence and admission, and the split-face fixture. The five Metal
suites ran with API and shader validation enabled and cover material source
publication, sampling, resource ownership, Temporal motion and history.
The strict GL source audit and documentation harness pass.

- Build 69571 uses application source `4fb770d5bb3bd438dc1566aa57c28d3cfc1a5926`.
- Executable SHA-256 `f304d637e81b116cd8a85dc026089b91580b189cfdfd599659731917ac795c61`.
- Builtin metallib SHA-256 `e8dbb23be140015875b36164f7c5e6ede8f2c7b0d39e80d6920c6bdc8196ef0b`.
- Release build, 346 ARM64 checks and deep strict ad-hoc signature verification
  pass. The executable links the OpenHTJ2K decoder. Local receipts are under
  `artifacts/metal/issue-12-gltf-overrides`.

## PPD-641 review follow-up

The review of `633e9f9e36` found that effective split-face lookup collapsed
an omitted face and a face explicitly named with a null UUID. Both read as
null from the raw lookup. Packed face/UUID pairs preserve the distinction.

A shared presence lookup now preserves the explicit clear when applying a
network block and when editing the counted face. Unnamed followers still
inherit its material. The block comparison checks face presence too, so moving
an explicit null to another face causes the network update to rebind.

- The actual binary-packer round trip fails three assertions on the reviewed
  source. One covers inherited PBR on the cleared face and two cover equality
  after moving the null entry.
- The ASan/UBSan viewer fixture runs production pack/unpack and binding methods
  with controlled transport and render inputs. It passes all 18 checks.
  The same fixture against `633e9f9e36` fails the two new assertions for
  applying a packed clear and preserving it through a counted-face edit.
- The corrected primitive suite passes 643 assertions in 23 cases. All 10
  focused suites pass, including the material-source, sampling and Temporal
  history suites with Metal API and shader validation.
- Release build 69573 uses application source
  `8e9c3406d09a4a5705dff99db003b7d00d2ce565`. The ARM64 inspection and deep
  strict ad-hoc signature verification pass for all 346 Mach-O files.
- Executable SHA-256 `1a9d27f13e782085ec9df44c327128d45f2e097778092f04eecaea7d1441ecf0`.
- Builtin metallib SHA-256 `e8dbb23be140015875b36164f7c5e6ede8f2c7b0d39e80d6920c6bdc8196ef0b`.
- Local receipts are under `artifacts/metal/issue-12-gltf-overrides/explicit-null-review`.

## Integration

On 2026-11-29 the owner approved `80d459d479988ef9e4cc260cceedbfab68a74322`
for integration into `codex/apple-silicon-metal`. The branch fast-forwarded
from `5918ddb33d` to the approved head. The integrated source passed the 82
region cache and 18 split-face ASan/UBSan checks. The signed Release 69573
evidence remains the basis for acceptance. Live relog, interest transitions
and appearance remain unverified.

## PPD-654 streamed texture scale and transparency

The owner compared both viewers after clearing cache and reported the floor
pattern repeating differently and the glass fence turning gray and opaque.
The 69611 session's throttled malformed-override warning reached 7,100.
No invalid-face or invalid-array warnings were recorded in that session.
The exact live floor and fence payloads were not captured.

The counted GenericStreamingMessage field preserves all the received bytes.
The template string builder includes the terminal NUL in that count. The
original material handler accepts a complete notation value before the
terminator. The strict end-of-payload check added by #12 treated that byte as
LLSD, dropping the override before face validation or publication. A streamed
glTF override can carry both the authored texture scale and the base-color
alpha and alpha mode. Losing those values can independently change the tile
repeat and leave glass on its opaque base material.

The fix recognizes one terminal transport NUL before checking the complete
LLSD map. It rejects embedded or duplicate NULs and trailing garbage.
The existing map, face-array and per-face validation and snapshot ownership
remain in place. The renderer and builtin shader library are unchanged.

| Production parser in the ARM64 Release ASan/UBSan dispatch fixture | Result |
| --- | --- |
| 69611, e221b57ff2 | Rejects a valid framed update. The object's snapshot never receives BLEND, alpha 0.375 or the authored 2 × 0.5 texture scale. |
| 69619, b71799cfed | Publishes the same values and preserves the snapshot through face reset. Rejects malformed suffixes and embedded NULs. |

Build 26.4.0.69619 uses application source
`b71799cfed87accd3ed7dc30aa69de6b2e377f54`. The regression is `c8eace08b8`.
The release executable SHA-256 is
`f14ac5bda950ced769f0c4c6f1067ce8657629ec99923008208f95036a6c7b67`.
The builtin metallib SHA-256 is
`e8dbb23be140015875b36164f7c5e6ede8f2c7b0d39e80d6920c6bdc8196ef0b`.
The bundled CEF helper SHA-256 is
`04a3b601ec5374c2756596d7dbef8b6136f246204a5ee46f266037a5b5e65851`,
matching the 69615 quit-fix candidate.

Receipts are in ignored local directory
`artifacts/metal/ppd654-streamed-material-overrides`. The owner retest is the
original floor and fence view on 69619. The fixture confirms the transport
regression and restoration of authored material inputs.

The M1 Max Release build completed via `cmake -S indra -B build-issues-2-7`
and `cmake --build build-issues-2-7 --config Release --target alchemy-bin`
in the isolated validation checkout. All 10 focused CTests passed, including
override dispatch, split faces, material publication and sampling, Temporal
glass, cache admission and recovery, selection retirement and helper shutdown.
Metal API and shader validation were enabled. The strict GL source audit and
harness validator passed. The DMG was verified and mounted read-only. Its
executable, metallib and CEF helper match the built bundle. All 346 Mach-O
slices are ARM64 and deep strict ad-hoc signature verification passed. The
review app is not notarized.

The 69619 material-fix DMG and SHA-256 file completed iCloud Desktop upload.
The DMG SHA-256 is
`235648243f8ba1524717efee53888043e21a7fa24f5b5e1404ad90047b53d129`.

### Owner acceptance and running-log check

On 2026-11-29 the owner confirmed that the tile repetition and opaque glass
are fixed. The running installed app was verified as build 26.4.0.69619
with the release executable hash above. PPD-654 is verified for the
reported view. The owner has not approved publication.

The existing session log from 15:21:58 to 15:26:03 GMT shows entry into the
world and zero override-parser or override-face/array rejections. It has no
application error-level or fatal entries and no logged Metal command failures.
Unrelated asset delivery warnings include HTTP 403s for 26 textures that
were marked missing, 27 failed fetch callbacks across 10 material assets
(one exhausted its retries), and 24 HTTP timeouts. These messages do not
identify why access or delivery failed. A mirror face warm-up retried while
the ordinary world remained available. The separate Chromium helper log
contains three error entries from its signature and on-device GPU checks.
The viewer remained open during this read-only check.
