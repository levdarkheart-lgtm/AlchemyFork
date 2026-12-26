# Issue #11 — Refused object-cache recovery

[GitHub #11](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/11) · PPD-638.
Review branch `codex/issue-11-cache-recovery`, based on
`ed653715e5a983314798ba85880b5d713821c1a3` from `codex/apple-silicon-metal`.
This concerns missing objects and cache convergence. There is no FPS claim.

## Source and upstream mapping

Reference Alchemy `a2d4a9eb028e831c89da1ee96021d12342dd1f04`.

| Upstream | Behavior carried into this fork |
| --- | --- |
| `2b58c46722ff` | Dead cached reconstruction returns no object. A refusal clears its active, waiting and force-visible memberships and requests fresh bytes. An explicit retry state admits a same-CRC replacement, blocks a second refusal at that CRC and permits changed CRCs. Refused bytes cannot be saved. |
| `a7bbc5498f51` | Cached and network creation already register UUID and simulator-local identity. The region now uses that authoritative live lookup for both, replacing the parallel local-ID roster. |
| `eaba76f692c7`, `e17cf9d6389e` | A refused parent retains its children. A matching live replacement can make them eligible, while kills, reparenting and UUID replacement detach the old membership. Queued children retain their relationship until handoff, so a transient admission list cannot revive retired bytes. |
| `cae0778c826c`, `784edf3531ab` | A revived child reestablishes membership. INACTIVE, IN_QUEUE, WAITING and refused parents without a live replacement hold children. ACTIVE parents and verified matching live replacements admit them. |
| `79388d5ed2c1` | Truncated parameters, texture entries or animation still refuse the packed update. The volume parser no longer flushes the region. |

The fork keeps the actual CRC and separates payload replacement from retry
eligibility. A compressed full update checks UUID before applying same-CRC
suppression. An explicitly killed/replaced generation requires fresh bytes,
including for descendants. Where a parent has never been seen, packed child
data names a simulator-local ID only. Known UUID replacement and kill events
retire that relationship before a different object can use the slot.
The drawable accepts a cached octree entry only for its exact UUID. A normal
same-UUID network handoff preserves descendant entries and retires the superseded parent bytes. Retirement preserves
material overrides explicitly tagged with the incoming UUID. Existing native
drawable teardown and material publication remain the owners of their resources.

## Verification

The pre-fix `ed653715e5` control fails 32 of 53 checks in
`indra/newview/tests/vocache_recovery_contract_test.py --revision ed653715e5`.
The candidate passes all 53 with ASan and UBSan. This compiles the relevant
production object-list, cache and region method bodies, including the
truncated-volume branch, with controlled simulator, packet and drawable
boundaries. Cases include same-CRC fresh bytes, bounded refusal, changed data,
children through all four parent states, child handoff/reparent/kill, pending
admission after refusal, late probes after slot reuse, UUID-scoped octree
attachment, overrides already tagged with the new UUID and cache teardown.
It does not run a simulator or real drawable construction.

The compiled cache suite adds actual disk persistence checks with invalid-entry
removal disabled and exercises packed-byte replacement, refusal bounds and
parent membership. Review on a live region where objects previously went missing
remains pending. No owner account was used.

Nine of ten focused Release CTest suites pass on the M1 Max with Metal API and
shader validation enabled. The cache suite passes 23 cases and 4,083 assertions.
The passed suites also cover compressed parsing, live-ID claims, native buffer
generation ownership, Temporal motion/history, cache admission and issue #9
material fetch. The buffer-publication suite reproduces PPD-629: both the
pre-fix 69560 build and 69565 pass 36 cases and fail the same 16 while compiling
the builtin shader with the SDK-default dialect. Both builds ship the same
offline metallib.

Release `tools/metal/build.sh build`, the 346-slice ARM64 inspection,
deep strict ad-hoc signature verification, strict GL source audit and the
documentation harness pass. The executable links the OpenHTJ2K decoder.
The viewer was not launched for this offline review.

- Build 69565, application source `2b1c737c2e7d8f2287caa8ce5c67ca50be019ece`.
- Executable SHA-256 `9e8226add8536b62bb22d5951d21404f70fb1d63b22af4ef6eeec8bf96d6d6d5`.
- Builtin metallib SHA-256 `e8dbb23be140015875b36164f7c5e6ede8f2c7b0d39e80d6920c6bdc8196ef0b`.
- Local evidence: `artifacts/metal/issue-11-cache-recovery`.

## PPD-639 review follow-up

The review of `8e876db47a` identified an additional refusal path. In a
multi-block compressed message, a UUID-only temporary update could supply a
new UUID and keep the preceding block's local ID and PCode after the failed
reads. Retirement could then invalidate the preceding cached parent, its
children and their overrides before parsing the malformed payload.

`LLViewerObjectList::processObjectUpdate` now keeps identity fields local to
each block. A compressed full update requires successful UUID, local-ID and
PCode reads, a non-null UUID, a nonzero local ID and a viewer-supported PCode
before either cache dispatch. Compressed terse updates likewise require a
successful nonzero local-ID read before lookup and cache mutation.

The extended `newview/vocache_recovery_contract` runs the production
`processObjectUpdate` dispatch, object creation and data-packer identity reads
with controlled simulator and drawable inputs. The two-block cases verify
that UUID-only truncation, a null UUID, a zero local ID and an unsupported
PCode preserve the preceding cached parent, child and overrides. A valid
temporary replacement still retires them. The ASan/UBSan fixture passes all
67 checks. Running the same fixture against `8e876db47a` fails seven checks,
all in the added malformed-identity cases. Live region verification remains
pending.

- Release build 69567, application source `9a4765de4be198a38e582050390f03207702eb30`.
- Executable SHA-256 `de6bb252a96fde331aae600fcbaf20ef1517fe315184a1b9d5aa9d8fee333655`.
- Builtin metallib SHA-256 `e8dbb23be140015875b36164f7c5e6ede8f2c7b0d39e80d6920c6bdc8196ef0b`.
- The Release build, all 346 ARM64 slice checks, deep strict ad-hoc signature
  verification and the six affected data-packer, object, cache and material
  CTest suites pass. Local receipts are under
  `artifacts/metal/issue-11-cache-recovery/header-review`.

## Integration

On 2026-11-29 the owner approved `29229932239178be0906d207e7b94ad1a031b68f`
for integration into `codex/apple-silicon-metal`. The branch fast-forwarded
from `ed653715e5` to the approved head. The integrated source passed the
same 67 production-dispatch checks under ASan and UBSan. The signed Release
69567 evidence remains the basis for acceptance. Live region recovery remains
unverified.

## World-entry cache assertion and prompt helper exit

PPD-652 protects cached-child admission from rebinding a live parent into the
cache octree. In the reproduced crash, the parent's existing group can belong
to a render drawable. Only inactive parents with cache-tree membership are
eligible to be rebinned. The production-method ASan/UBSan fixture passes
102 checks. The owner confirmed world entry on build 69654.

PPD-653 makes the Darwin CEF daemon end its warm grace after its viewer exits.
The viewer's rendezvous identity includes a per-launch token. Live viewers
retain warm reuse between tabs. IPC tests on the combined review build measured
about 25 ms and 24 ms for active- and zero-tab helper exit after owner exit,
compared with about 10 seconds on the control. The real Chromium host exited
in about 0.83 seconds, with all five observed children gone at the subsequent
bounded check. The owner confirmed that quit worked in build 69660.

The approved 2026-11-29 integration keeps all three fixes from 69660 and the
existing issue #20 accelerated CEF fixes. The entire integrated `indra` tree
at `1216d8f79572b87d9ca6944a57f94dc8e96cc37c` matches the owner-accepted
application source `9a52b7d209a2adae3620a8edf53f79906b3ea6f4`.

The integrated source was rebuilt as ARM64 Release 69621. All six focused
CTests passed for cache admission and recovery, material overrides and
glTF, the helper handshake, and the macOS IOSurface snapshot. The built
app passed the 346 ARM64-slice, strict ad-hoc signature and OpenHTJ2K checks.
The actual bundled daemon also passed independent viewer ownership and
warm tab reuse. In the real Chromium fixture the host exited about 0.64
seconds after its owner, with its observed helpers gone by the fixture
check. No owner viewer was used for these integration checks.
