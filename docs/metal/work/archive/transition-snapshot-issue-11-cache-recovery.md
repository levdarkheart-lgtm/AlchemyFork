> Historical evidence from another task, captured 2026-11-29 at `ced0199e1638bbbd444a2a5952a71db80483bfea`.
> Described local repairs are not integrated by this maintenance transition.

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

## Build 69609 world-load assertion — PPD-652

Two live starts ended on `LLViewerRegion::addToVOCacheTree()` after login,
during initial scene loading. The installed executable matches the 69609 DMG.
The retained app logs identify the fatal assertion and contain no caller stack.

The parent refresh added by `c49da51275` treats every group on a cached child's
parent as cache membership. A live parent's shared octree entry can instead
belong to its drawable's render group, with `IN_VO_TREE` clear. In that case
cache removal does nothing and cache insertion asserts. Refresh now requires
an inactive parent with actual cache membership. Attaching and admitting the
child still run through the existing route.

The expanded recovery fixture exercises actual region insertion, removal and
child decode with separate cache and drawable group stand-ins. The 69609 control
hits the reported assertion and fails four of 102 checks. Build 69611 source
passes all 102 with ASan/UBSan. Six focused Release CTests pass, including cache
admission, recovery, split-face materials and selection lifetime. The exact app
reached the fullscreen login screen with AutoLogin off in a disposable profile
and closed normally. The reported live login still needs owner verification.

- Application source `e221b57ff2ca3333582b4eea37b1843f953ac2ae`, ARM64 Release 26.4.0.69611.
- Executable SHA-256 `74b3b517a07575871db8689202d4332c206728dd1f327ac4dc09657114902b2d`.
- Builtin metallib SHA-256 `e8dbb23be140015875b36164f7c5e6ede8f2c7b0d39e80d6920c6bdc8196ef0b`.
- Local receipts: `artifacts/metal/cache-linkset-tree-ownership-69609` and
  `artifacts/metal/cache-linkset-tree-ownership`. The branch is local.

## macOS background notification (PPD-653)

The owner observed the banner after an isolated login smoke ended. RunningBoard
records the tested main process exiting at 14:35:10 UTC. In the separate normal
Quit check, process `91643` exited cleanly at sample 45.647 seconds. Its daemon
`91660` was reparented and that daemon and the remaining Chromium helpers were
gone by sample 56.075, about 10.4 seconds later. The shared media daemon's
existing zero-tab grace period is 10 seconds. This accounts for real temporary
background activity. The system records did not identify the specific process
that triggered the banner. No related processes remained in the final survey.

Local receipt: `artifacts/metal/cache-linkset-tree-ownership-69609/normal-quit-processes.log`.
The post-Quit accessibility observation briefly reopened the same application
as process `92088` with the normal profile. It remained at the login screen and
was closed after identification. That process rewrote its usual global
settings files on clean exit. Those process rows are separate from the timed
first daemon. No shutdown-policy change is included in this candidate.

The verified 69611 DMG and checksum were synced to iCloud Desktop by
14:39:56 UTC. The owner can retest the affected world load with that package.

### Prompt macOS helper exit in build 69615

[Apple documents](https://support.apple.com/en-ie/125671) the notification and
Dock status as new in macOS 27. A clean exit of installed upstream Quantum
26.5.1.45122247509 also left its own CEF helpers briefly visible. The Dock
record identifies Quantum as the app force-quit during the owner's report.
That record does not establish the cause of the upstream main-process stall.

The viewer already allocates one CEF daemon per viewer instance. On Darwin
the daemon now observes its direct parent exiting, stops accepting new tabs
and runs the existing CEF shutdown as soon as its remaining tabs unload.
A per-launch rendezvous identifier prevents a retiring daemon from touching
a later viewer's files after PID reuse. A viewer that stays open keeps the
existing warm idle period and can reuse its daemon.

On the exact bundled helper, two-tab and zero-tab owner exit took 10.036 and
10.025 seconds on the old build, versus 21 and 25 ms on 69615 without a
Chromium browser. The test covers independent owners, surviving sibling tabs,
and reconnection to the same helper after a 2.25-second idle gap. With actual
Chromium loaded on a local document in a private profile, the corrected daemon
and five recorded Chromium descendants were gone after 0.59 seconds on normal
owner exit and 1.76 seconds on a forced owner exit. Both remove their own
rendezvous. Deliberately hung Chromium teardown was outside these tests.
The private runtime fixture and exact receipts are under
`artifacts/metal/cef-owner-exit-ppd653`.

ARM64 Release 26.4.0.69615 source `f9f09adbb1c0e4fdb3e8af7f18d5501532fa5fd7`.
Executable SHA-256 `d2159110a83554a3a7cfe6e99381978f19d176387be162b82de2f3f6eaa5e09d`.
Bundled CEF host SHA-256 `04a3b601ec5374c2756596d7dbef8b6136f246204a5ee46f266037a5b5e65851`.
Builtin metallib SHA-256 `e8dbb23be140015875b36164f7c5e6ede8f2c7b0d39e80d6920c6bdc8196ef0b`.
The mounted package matches those three files, passes deep strict ad-hoc
signatures and contains 346 ARM64 Mach-O files. Four focused CTests pass
after building the previously absent handshake test target. The code is
held locally pending owner review and push approval.
