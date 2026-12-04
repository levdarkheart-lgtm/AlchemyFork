# Issue 46 — A validity check prevented completed target reuse

PPD-763 identifies a command-ownership classification defect in the selected
renderer. It explains a concrete avoidable allocation mechanism. Attribution of
the entire observed Home turnover and live CPU/GPU benefit remain pending.

## Cause and narrow repair

`ALMetalWorldFrameData::prepareProbeCandidates()` checked whether a command
handle was nonnull through `nativeHandle()`. That accessor intentionally marks
the command's resource plan opaque, because handing a raw command to an external
consumer can introduce untracked resource use. This call only checked validity.

Consequently, a helper that returned without GPU work, prepared through typed
encoders, or reused a completed mask could still prevent a later completed
render target from being reused. The pool conservatively refuses generation
reuse for opaque uncommitted commands; preserving that guard is correct.

The one-line repair uses the existing public metadata accessor `nativeIdentity()`.
It neither declares unknown work nor clears an existing opaque mark. Typed
compute encoders still declare the packet/mask buffers. Real raw-handle escapes,
resource lifetimes, budgets, shaders, probe selection and failure behavior remain
unchanged. No header/API change or cache-policy increase is introduced.

Original reference `1eb44` reuses compatible free transient targets while
preserving shared-depth ownership and consumer order. The native candidate helper
was introduced by `e17e7059265`; no original OpenGL opaque-command classification
exists. Native generation/retirement safeguards are additional contracts and
remain intact. Independent source/test review accepts the scope.

## Actual production-path regression

Control `d892298c7e729c29c36bab24bbaebe2d8ae1e527` adds the fixture to selected
`ae0276` without the source repair. Candidate
`55422359c555cdc3d3a6bffe2b12fc591f75b802` adds only the query change/comment.
Both use the exact same fixture and shader library
`b918e697a6ca4c288278973840e2a6e63002e64ce715ea7c34804f3e718719c0`.

The fixture uses the real probe helper, command resource plan and render-target
pool. Each arm first returns an actual GPU-used, completed RGBA8 target to the
pool, then calls the helper and requests that exact compatible target again.

| Actual helper path | Old: extra target texture | Repaired: extra target texture |
| --- | ---: | ---: |
| All-full CPU-only decline | 1 | 0 |
| Typed compute preparation | 1 | 0 |
| Completed mask-cache hit | 1 | 0 |
| Explicit external raw-command escape | 1 | 1 |

For managed paths the repaired result preserves the native backing and logical
resource identity with an advanced generation. The explicit-escape arm still
refuses reuse. Every arm verifies completed commands and actual green pixels;
prepared/reused paths also verify all 120 mask words. A later intentional raw
readback remains opaque and occurs after the reuse check.

Under Metal API and GPU/shader validation, the control fails exactly 21 ownership,
reuse, backing/identity/generation/allocation assertions across the three managed
arms; its other 652 assertions pass. The repaired binary passes all 673 assertions
in the same case. This is a real failing control, not a source-text assertion.

## Integration checks

Canonical builds pass: control 10.154 seconds, repaired 18.043 seconds. The
repaired frozen test app additionally passes:

- 2,354,789 assertions in 43 cases spanning candidate publication, candidate
  geometry, candidate lighting/transparency and main-lighting render passes.
- 25 assertions in the existing exact-descriptor/byte-bound target-pool case.

All runs use API and GPU/shader validation. The separate 673-assertion case is
also included in the broader selection; do not sum overlapping case coverage.
The shader library is unchanged. Frozen binaries, commands, hashes, stdout and
receipts stay private under ignored `artifacts/metal/issue-46-resource-cache-20261203`.

## Runtime follow-up

The previous owner session quits normally at 16:03:13 UTC, with no ERROR/FATAL
entries. An interim watcher scanned its initial contents then followed to all
8,779,757 final bytes; post-exit review finds zero trailing unread bytes. Owner
explicitly authorizes autonomous testing. Keep retained 69825 unchanged.

Next build and verify a separately staged candidate, start its continuous log
watch, then inspect Home in native fullscreen and actively applied Midday. Use
existing acquisition/reuse/eviction and lighting-acceptance counters to determine
whether the observed turnover changes. No exact camera or avatar counts, broad
scene baseline, isolated FPS benefit or complete turnover repair is claimed here.
Source remains local for owner review.


## Live result — separately staged 69827

The app is source554223/version26.4.0.69827, executable SHA256
`e30edd46bcc664c0968e53484da88d55021b0a5de37e9af16ef1da0ea47497bf`, UUID
`32DFC248-2CDF-316B-B26E-7353974AE734`. Canonical build36.355s, strict signature
0.451s and verify_app25.472s pass; all346Mach-O slices are ARM64. The packaged
shader remains exactb918. PPD762 is not included; source admission and both cache
policies matchae0276 byte-for-byte.

Normal saved-profile autologin starts PID24430 at Home with continuous log watch.
Actual OpenHTJ2K0.27.0, native fullscreen (Exit Full Screen menu), active75%Spatial
and2592×1626→3456×2168 are observed. Midday is actively applied after fullscreen.
An exact-UUID/static-layout-qualified reader confirms local/current fixed Midday
at16:22:50UTC without target getters/code; LLDB explicitly detaches and resumes.
Mirror resources/radiance are ready with matching published epoch2; these scalars
are not mirror-pixel proof. Visible Home water/foliage/avatar/worn UI render.

The owner moves, teleports away and returns to add coverage. No camera, coordinate
or avatar-count measurements are recorded. The similar-attachments warning still
appears; allocation repair does not close the separate render-pass investigation.
Independent reduction deterministically picks the first two consecutive complete
numeric groups after16:23:02, excluding setup/debugger phases:

| Counter |16:23:13|16:23:24|Difference|
| --- | ---: | ---: | ---: |
| Main-lighting encoded acceptances |4,080|4,200|120|
| Main pool acquisitions |81,631|84,031|2,400|
| Accepted reuses |81,587|83,987|2,400|
| Evictions |0|0|0|

This is **20acquisitions /20reuses /0evictions per encoded acceptance**, versus
20/7/13 in the earlier69825log's611-second window. They are different dynamic
workloads/history, not a paired timing benchmark. The current window establishes
live reuse activation; the actual native failing control proves the corrected
mechanism. The44earlier non-reuse acquisitions are startup/history, not ongoing
interval misses. Main lighting, completion, candidate, source and shadow execution
failure counters are zero at both endpoints. Source-cache byte pressure remains
separate. No live FPS or CPU/GPU-time improvement is established. The independent
private frozen-cut hash, reducer and every numeric group remain retained.

## Continuous monitoring and final exit

The initial watcher mislabels zero-valued main-lighting INFO counters as critical.
PPD766 retains that real finding and failed regression; the narrow fix parses
known numeric failure fields without weakening ERROR/FATAL, natural failure
messages or unknown warnings. The corrected watcher finishes a fresh full scan
before the previous watcher is stopped; no viewer signal or monitoring gap.
PPD761/764/765 preserve initial/final-rotation/provenance corrections and failures.
Final20focused and287tooling tests pass, with one skip and independent review.

Normal Quit completes16:29:47UTC; kernel absence and watcher outcome
normal_quit_observed are verified. Corrected raw copy equals the entire final
2,317,409byte log exactly, SHA256
`389714d71385228ac347844a988a64b448d98f1c4fd14400de343f1005b7795f`.
Final census:184WARNING, zeroERROR/FATAL, no critical families. Timeout context,
material/texture fetch failures and inherited UI warnings remain visible; absence
of critical entries is not universal correctness proof. All raw data stay private.

Retain69827 and its hash-guarded launcher in the private target-reuse folder.
Both69827 and the earlier69825launcher automatically attach the corrected watcher
and require initial-scan readiness. Both physical app binaries remain unchanged
by monitoring updates. The viewer is closed for offline work. Proposed renderer
and tool changes stay local pending owner review and explicit push approval;
sanitized findings publication is independent of source publication.
