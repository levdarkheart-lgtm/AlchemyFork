# Issue 121 — stalled remote avatar attachments

- [Tracker](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/121)
- Existing symptom record: PPD-466. Separate delivery failures remain PPD-774.
- Baseline: `d84804ada08dabf7e4d92f148ed113805a7763d8`, fetched `origin/main` on 2026-12-13.
- Branch: `codex/issue-121-avatar-attachments`.
- Owner requests a repair of missing mesh bodies, heads, hair and clothes that remain absent after more than ten minutes in a busy club. Owner reports 86 avatars.

## Evidence and bounds

The affected downloaded Alpha16 is `26.4.0.69928`, embedded source
`90c50b0621cfaf377fae5a37376ae2c5f36dd454`. Its application sources match the
selected main baseline. Exact executable, session, decoder, screenshots and full
logs are retained privately; raw avatars, asset IDs, capability URLs and locations
must not be published.

The existing-session log was scanned from byte zero and followed live after
attachment at 20:15:41 UTC. Startup was therefore retrospective. OpenHTJ2K 0.27.0
was the actual pixel decoder. The owner session ended normally at 20:32:19 UTC;
the exact PID was absent at 20:32:20. The watcher retained 22,690 lines, including
610 warnings. No startup-through-attachment live coverage is claimed.

Some remote avatar departure messages near the screenshots report `loading
attachments`: base bakes were downloaded but expected and actual attachment
counts differed. The existence timers are avatar ages, not proof of continuous
time in that state. Those UUIDs have not been joined to pictured avatars.
Texture/material failures are real, but do not prove missing mesh downloads.
Native failure counters do not cover geometry skipped before native admission.
Mesh quiescence is a progress timer, not proof that every waiter drained.

A read-only debugger attempt attached successfully but could not resolve typed
globals in the release. Although detach reported success, the process remained
stopped. The owner reported the freeze; a targeted SIGCONT resumed the exact PID
and the owner confirmed recovery. Preserve this failed diagnostic and interruption.
Do not attach again to the owner session.

## Next selected step

The temporary diagnostic candidate and six owner runs below establish missing
attachment roots and linked child definitions before mesh admission. The owner
confirms existing Reset Interest Lists recovers incomplete avatars across the club.
PPD837 records the selected bounded recovery-liveness repair before implementation:
detect persistent missing advertised roots independently of cloud visibility and
coalesce a rate-limited InterestList reset for the affected region. Production
code is local at `efdae994c4cea24a087bed9f66508459acb38219`; cleaned-candidate
build/app qualification and owner verification remain pending.
No cache clearing, graphics changes, teleport or automatic camera movement.

Root owns shared documents, settings, build and integration. Exclusive diagnostic
edits: avatar owner `llvoavatar.cpp/.h`; mesh owner `llmeshrepository.cpp/.h`.
Independent review checks actual state coverage and locking. Remove temporary
diagnostic code before any production fix is proposed for publication.

## Completion criteria

1. Establish an affected avatar/object/asset join and the first failed transition.
2. Register any independently discovered defect before its behavioral repair.
3. Implement the smallest justified repair, preserving accepted native behavior.
4. Run canonical build/app checks and focused meaningful regression checks.
5. Owner verifies the formerly missing attachments recover in the club. Build or
   log quietness alone is insufficient. New diagnostic run and repair are pending.

## Checks so far

`tools/metal/doctor.sh` passes on M1 Max/ARM64/macOS 27.2.1/Xcode 27.2.
It emits two SDK deprecation warnings for the existing Apple Silicon capability
probe (`isLowPower`, `isRemovable`). No diagnostic build or repair check is yet
complete. Proposed code remains local; no push, PR, merge or release authorization
is inferred from the repair request.

The first full diagnostic compile rejected assignment of a copied header queue:
`HeaderRequest` has const volume parameters and is copy-constructible, not
copy-assignable. Construct a bounded queue copy and swap that copy into the local
snapshot instead. Preserve the failed build log. The initial three-job build was
intentionally interrupted after the owner viewer exited and resumed with six
jobs in the same canonical build tree. Final compilation and live evidence remain
pending; neither interruption nor the failed compile is a pass.


## Diagnostic candidate 69931 — ready and running

The corrected source is `e91c3ce1921718c4ff15f2dafe0be60ee7030b44` (local only).
Canonical bootstrap/configure and final `AL_METAL_JOBS=6 tools/metal/build.sh build`
pass. App verification passes 346 ARM64 slices, exact embedded source, owned
imports/features, the pinned OpenHTJ2K receipt and deep strict ad-hoc signature.
Final strict source audit has zero blocking findings; harness validates 51 required
files and settings XML/diff checks pass. No broad CPU or Metal correctness suite
was run for this read-only diagnostic; no behavioral repair or performance result
is claimed.

The first static provenance invocation rejected the validation-only label
`alpha0`; its failed receipt is preserved. Repeating with syntactically valid
`26.4.0.69931-alpha1` passes. This is a local verifier input, not a created tag,
release, upload or publication.

Executable SHA256 `39292ca3f0b0887a54f39b89a144abb3c3979353f11992d78257b4a8c95c05ce`.
Built-in metallib SHA256
`c91fd109e06f62ff13381d0b40769c1cbfc58633cf0c067da1c52beb3071fc7c`.
The separately named Attachment Review app retains the normal AlchemyNext profile.
It is launched directly with only the nonpersistent diagnostic override and a
private dedicated logfile. Capture support is enabled, with no recording started.
The actual startup log confirms OpenHTJ2K 0.27.0 and the override; kernel open-file
identity confirms the intended binary, private log and normal profile/cache.

The owner logs in at Home, then drives to the club. No agent camera, avatar,
environment, graphics or cache changes were made. Continuous exact-PID log review
is active. The first remote snapshot begins at 21:06:45 UTC with 600-second,
128-avatar, 64-object and 15-second cadence bounds. Mesh queue and region cache
records are observed. Root and read-only parallel analysts are joining actual
objects and missing data; owner symptom confirmation and cause remain pending.
Server-reported attachment point 0 is server-pending; do not label it viewer loss.
[Protocol explanation](https://community.secondlife.com/forums/topic/508149-did-the-avatarappearance-message-get-some-new-data-fields/).


## First diagnostic result and receipt-history follow-up

The owner reproduces the visible failure and identifies seven affected avatars
privately. For the first five joined targets the final complete expected-root
coverage is 121 reported / five actual / 116 absent from the live object list.
The first target retains the same 28 absent UUIDs across 39 samples spanning
9 minutes 32 seconds. Points are nonzero; these are not server-pending point-0
entries. The target is also absent at high render priority, below the configured
16-avatar impostor limit. Present meshes finish loading; no persistent mesh queue
failure is joined to this incident. This locates the problem before mesh/drawable
admission, without proving receipt or a specific client/server cause.

The 600-second collection ends at 21:16:45 UTC with 105 admitted avatars and no
collector abort or avatar-budget event. The owner quits at 21:28:59. The launcher
records viewer exit 0 and a Goodbye marker. The watcher ends with
`process_identity_unavailable` / exit 2 during final process departure; do not
claim successful final kernel-identity classification. Its complete raw archive
matches the final application log byte for byte (270,553 lines / 210,890,106 bytes).
The first diagnostic app is retained separately before staging its successor.

No packet-ring loss mechanism is demonstrated: both sessions' sampled cumulative
queue drops remain zero, with no overflow warning. An inherited priority predicate
issue is separate and not selected for repair. Ordinary cache discard preserves
UUID bytes; however, healthy attachments can bypass that cache, so cache absence
alone is not a network-loss proof. Noninteractive system capture is unavailable:
BPF is root-only and `sudo -n -l` requires a password. No security change or elevated
capture was attempted.

The next temporary observer captures immutable UDP template payloads independently
of the existing message-log UI and without enabling HTTP payload copies. Scope is
**incoming dequeued, before template parsing** and **outgoing attempted before
socket send**, not a kernel/wire trace. Earlier socket/impairment/queue drops and
synthetic packets remain outside it. Binary records use `ALAVUDP1`, little-endian
scalars and a 36-byte per-packet header, with explicit 600-second / 200,000-packet /
256-MiB ceilings, private exclusive-create mode 0600, partial/write-failure notices
and a skipped-other-thread count. Only the setup/main thread writes/closes its
file; other callers are counted and skipped. Cleanup unsets the observer before
closing. Callback failure disables observation only.

Bounded object-ingestion rows record packet ID/host, UUID/local ID, cache handoff,
creation, decode rejection and removal. The observer never moves a borrowed data
packer cursor or changes fetching/decoding/admission. All temporary methods,
settings and fixture adapters must be removed before the eventual production fix
is proposed for publication.

Changed object files compile with the canonical wrapper. The first cache fixture
compile lacked the diagnostic's S64 alias; preserve that failure. After the narrow
no-op observation adapter/type alias, the actual-source cache recovery fixture
passes 102 checks under ASan/UBSan with zero failures. Independent source reviews
find no observation-induced renderer/ACK/HTTP behavior change. Full source-pinned
successor build, app checks and second owner arrival remain next. No repair is
claimed or pushed.

## Ingress candidate 69933 and cache control

Local source `743fa4a43788ab4f8e5086186c25f038e5b75be0` builds successfully with
the canonical six-job wrapper. App/source/import/OpenHTJ2K/ARM64/signature checks
pass; strict graphics audit has zero blocking findings, harness passes and the
actual-source cache fixture passes 102 ASan/UBSan checks. The private packet parser
passes 15 controls. No behavioral repair is included or claimed.

The second owner run captures 61,211 complete UDP records / 36,762,238 bytes over
600 seconds, with matching runtime totals, no observer failures or parser errors.
Incoming scope begins after dequeue and before template parsing, not at the wire
or kernel socket. Four currently present owner targets report 91 expected roots,
two actual and 89 absent. None of those 89 missing root UUIDs appears in any
incoming full/compressed update in this interval. Both present roots and all 47
expected roots of three healthy controls have raw delivery evidence. Three earlier
owner UUIDs are unobserved in this run; no current state is inferred for them.

Object-ingestion rows reach their separate 200,000-event ceiling after 41.487
seconds; full-interval ingestion coverage is not claimed. Raw capture and avatar
snapshots continue independently. Reliable ACK observations show no ACK for an
unobserved incoming packet; cumulative user-space queue drops remain zero. These
bounds do not exclude kernel loss or establish simulator fault. Actual AgentUpdate
Far is 112 throughout, with no sustained invalid camera state. Meshes that have
objects make progress; this is before missing-object mesh fetch/admission.

The owner enters and leaves Edit Shape without changing anything: raw customize
animation start/stop spans 48.81 seconds and no remote missing roots arrive. The
later Refresh Textures action affects some existing clothing but leaves head and
lower body absent. It targets the privately identified third avatar, not the
tooltip's different avatar, and occurs after capture; no packet-level result is
claimed for that action. The owner quits normally at 22:01:41 UTC, viewer and
continuous watcher both exit zero with Goodbye retained.

Warm-cache handshake Flags=5 has the empty-cache bit clear. Next control uses the
same 69933 binary and normal profile with temporary `ObjectCacheEnabled=false`.
No cache files are deleted; disabled LLVOCache skips both disk reads and writes.
An after-Quit manifest retains 18 files / 56,470,047 bytes before this control.
The owner drives directly to the same club, preserving normal settings.
Actual Flags=6 confirms empty-cache activation against the same region and CacheID,
but also clears the send-all-cacheable bit: LLWorld couples this switch to
`sVOCacheCullingEnabled`. This control changes cache delivery/culling together;
it is not a pure disk-read comparison. Through early settled samples three current
targets retain 24/0, 24/1 and 25/1 expected/present counts. Two missing UUID sets are
identical; the third changes one absent root. The fourth baseline avatar is not
observed and is excluded. The owner still sees the symptom and reports more
affected avatars. Capture continues; no repair or final cache attribution is made.

The cache-bypass run ends normally at 22:16:20 UTC, viewer and continuous watcher
exit zero. Its completed raw file contains 55,594 records / 31,443,038 bytes,
600-second budget completion, no skipped threads/oversize/observer failure and a
successful close. Before/after manifests confirm all 18 object-cache files retain
the same paths, sizes, mtimes and SHA256 hashes. The temporary override is omitted
on the next launch; disk-cache defaults were not saved false.

Before a later owner-assisted action, 50 matched avatars with the same 1,077
expected root UUIDs, sampled at the same 120–150-second maturity window, have
10 incomplete / 208 absent roots in the warm baseline versus 18 / 384 in the
bypass. Other scene/transport variation remains uncontrolled; this single pair
does not attribute worsening to a particular flag. The bypass is not a repair.

The owner asks one affected resident to refresh/rebake in that resident's viewer;
the resident later tells the owner that she used rebake. The exact menu/hotkey is
unavailable; do not infer it. At 22:09:31 the target
has two of 24 expected roots. By 22:09:46 it has all 24, with the same expected
UUID set and 46 observed mesh objects loaded. All 22 newly present roots first
arrive in reliable full ObjectUpdates in a roughly 215-ms cached-frame-clock
interval. No new AvatarAppearance, local GenericMessage request, pause/resume or
throttle change accompanies this transition. This is a demonstrated missing-input
recovery before mesh/renderer admission, not proof of the remote command or the
cause of initial suppression. Keep the earlier separate prim arrival distinct.

Source review finds an inherited liveness gap: `idleUpdateLoadingEffect` stops
calling the loading/120-second appearance-retry logic after `mFullyLoaded` becomes
true, including avatars whose missing attachments timed out. The existing remote
Refresh Textures action sends `avatartexturesrequest(target UUID)`, whereas a
resident's own rebake/attachment refresh is a different action. Before selecting
retry behavior, run that existing targeted remote action with normal caching and
join the request, reply and attachment arrivals. Same binary 69933 is reopened for
this focused control, without changing scene settings or deleting any cache.

## Roots are not complete linksets

The restored normal-cache run ends normally at 22:29:47 UTC, viewer and continuous
watcher exit zero. Its 600-second raw file contains 53,264 records / 27,055,130
bytes, no parser/write/skip failures. The owner's targeted Refresh Textures actions
send captured `avatartexturesrequest` messages. The two targets' missing roots
arrive in full ObjectUpdates about 345 and 391 ms after their respective requests.
Both reach 24/24 roots, but the owner explicitly reports both still missing parts.
For the better-instrumented target, only one linked child is present, compared
with 129 after the resident's successful rebake. All 128 missing historical child
UUIDs are absent from this run's incoming full/compressed updates. Correct the
earlier root-count recovery interpretation: this is partial, not visual repair.

Current same-binary normal-cache run starts at 22:30:08 UTC, PID 13875. Its raw
observer closes at 22:40:37 after 61,095 records / 35,488,440 bytes, zero write,
skip or parser failures. Avatar snapshots end separately at 22:40:41. Two captured
pure Message Builder appearance requests recover the missing roots but still
leave the same 128 historical children absent. This separates the server appearance
query from skeleton/texture-reload side effects. An initial UI attempt did not
produce a captured send; preserve the distinction between an attempted click and
the two actual outgoing messages.

Later the owner sends one full-object root query and five further verified root
queries, one at a time. A floating garment appears after the initial query and
additional hair/head/upper clothing appears during the five-query sequence. The
owner reports a change after query two and still-missing parts after query five.
All these full-object queries occur after the packet and avatar-state budgets;
ordinary session log coverage continues, but there is no qualified packet/state
certificate for their responses or non-responses. Do not call them measured
negative tests or complete recovery. Message Builder also uses an unreliable send;
production cache-miss requests use reliable delivery. The protocol asks for a full
object by known local ID and does not promise that requesting a root returns its
entire linkset. Appearance messages advertise roots, not child local IDs/counts.

The current warm disk-cache scan finds none of those 128 missing child UUIDs or
their historical local IDs in 168,324 parsed entries across 17 region files, with
no framing errors. This describes the later cache bytes; the earlier manifest is
not a backup of overwritten files and does not establish their former contents.

Through 23:00:22 UTC the current full session log has 488,941 lines, 243 warnings
and no ERROR/FATAL. All 706 inspected native completion samples report zero failed
commands. The viewer remains open and continuous watch continues; no final Quit
coverage is claimed. Texture/material/animation retrieval failures remain real
but have no join to the absent child definitions.

The owner identifies the December 10 texture-refresh intake as a possible cause.
Native commits `3fe6722dd2` and `416fa62c54`, merged in Issue 102, expand refresh of
existing attachment textures and preserve the same simulator appearance request.
They do not supply unknown child definitions or remove attachment objects. The
owner also reports Firestorm's Edit Shape wait/close workaround. Source review
of official Firestorm master `28caf6247d2086ee2f39b711f68b871b663d0347` finds self
appearance/camera/thumbnail work, not an explicit nearby-avatar or interest-list
reset. This is not the owner's executable identity. The native earlier 48.81-second
Edit Shape control produced no missing root arrivals. No general workaround parity
or cause attribution follows from the source comparison.

## Owner-confirmed interest-list recovery

The owner invokes Develop → World → Reset Interest Lists. Actual source calls
InterestList HTTP DELETE for alive, capability-ready regions without changing
graphics settings or clearing disk caches. An INFO Generic DEL submission appears
at 23:10:55 UTC. Before a second same-endpoint submission at 23:14:04, CUA observes
both specifically tested avatars with bodies, heads and clothing. The owner then
confirms the other previously incomplete avatars across the club filled in too.
Root did not click Reset Interest Lists. This is positive evidence for the existing
manual recovery mechanism; it is not acceptance of an automatic repair.

The attempted 120-second existing DEBUG-log window reconfigures at 23:10:46, but
emits no ObjectUpdate/ORPHANS/360Capture rows. Actual Release build defines
`LL_DISABLE_DEBUG_LOGGING=1`, overriding llerror.h's historical all-build comment;
those statements compile to false. Therefore exact HTTP completion and descendant
arrivals remain unmeasured, not negative. The temporary selected logcontrol.xml is
restored byte-identically at 23:12:43 and strict deep app signature verification
passes before and after. Ordinary startup-to-current session watch remains active.

PPD837 is registered before code. Its scope is recovery liveness after persistent
known root absence; original simulator/transport causation stays unproved under
PPD466. A production-only integration branch from freshly fetched main d848 is
prepared in an attached temporary owner worktree. The accepted Issue102/49 lineage
is retained. Root-only child loss with all roots already present has no complete
expected-child detector and must remain a stated limit, rather than fabricated
completion. Temporary packet/avatar instrumentation will not enter the proposed
production diff. No push, PR, merge or release is authorized by manual recovery.

## Local production candidate and closed diagnostic session

The diagnostic viewer exits normally: QUITTING at 23:28:07 UTC, Goodbye at
23:28:13, independent kernel PID absence and launcher exit zero. The watcher exits
two with `process_identity_unavailable`, after recording Goodbye; preserve that
terminal identity limit. Its copied log is byte-identical to the complete actual
log: 368,701,976 bytes / 508,511 lines, SHA256
`1718b2f9dae4b02fda4533acade58ce3f05e0a8c960618da18d780f27bfba797`.
Full census has 393 warnings, no ERROR/FATAL and 1,192 native completion samples
with failed zero. Late legacy bump-map mip-generation warnings are separately
retained; no runtime texture extent or causal join to missing definitions exists.

Local production commit `efdae994c4cea24a087bed9f66508459acb38219` starts from
fresh main d848, preserving accepted native/Issue102/49 behavior. It checks a
recently displayed, eligible remote avatar every five seconds, independently of
`mFullyLoaded`. A nonzero advertised root that remains absent for 30 seconds can
request recovery from that avatar's live region. Known roots with unseen children
alone do not satisfy this detector; keep that limitation explicit.

The region coalesces requests, permits one in flight, at most two automatic
attempts per region lifetime, at least 120 seconds apart and at least 60 seconds
apart across region owners. The budget survives Seed churn. Intentional mute,
friends-only, render-disable and nonnormal appearance policies suppress the check;
360 mode defers automatic resets. Manual reset suppresses redundant automatic
work. HTTP retries are zero with a 30-second option; actual lower-level policy
still governs transport scheduling. Cancellation and exact Seed/capability/attempt
identity prevent stale completion from changing a replacement region. No raw
region pointer crosses suspension; coroutine Stop still propagates.

The actual production method fixture passes 48 checks under ASan/UBSan, including
86-avatar coalescing, healthy/pending/hidden controls, cooldown/budget, replacement,
cancellation, failures and zero steady-poll allocations. An incorrect visibility
clock control fails as intended. Independent review corrects intermediate
visibility-clock/constructor-age and retirement/access-control gaps before build.
Seed fixture generation, Python syntax and diff checks pass; canonical native
compile and both CPU targets remain pending. The final CI selection includes the
new fixture. This is not a live automatic-recovery acceptance result.

The temporary implementation worktree is removed after its clean committed
handoff. The original issue worktree now checks out the production branch; its
existing canonical build tree still belongs to the same source path. The full
diagnostic lineage remains on the local diagnostic branch. No temporary raw
observer, avatar/mesh census, diagnostic setting or fixture adapter is present in
the proposed production diff against main. The old diagnostic app is unchanged.

## Native build and prerequisite repair

Canonical M1 Max doctor and strict owned-source graphics audit pass (3,659 files,
zero blocking findings). Initial configuration cannot run its cached documented
main `.venv/bin/python3`, because that environment is absent. Initial portable
tool tests also lack pinned PyYAML. Preserve both failed logs. Restoring the
documented main `.venv` from `tools/metal/build-requirements.txt` installs the
exact pinned CMake4.4.4/Ninja1.13.2/llsd1.2.4/numpy2.4.3/PyYAML6.0.3; no global
Python installation or build-system alternative is introduced.

Canonical configure then succeeds with tests enabled in this worktree's existing
build tree, shared accepted dependency receipt and new channel
`Alchemy Native Attachment Recovery`. Source23f6744a3b builds `alchemy-bin`,
`avatar_attachment_recovery_test` and `seed_capability_grant_contract_test`.
Both selected CTests pass: 48 recovery checks plus 708 capability-grant checks.
The source-pinned diagnostic69933 executable remains byte-identical after this
new named app build. Native code matches the independent review's recorded hashes.

The portable suite initially rejects the newly added CI target because its strict
expected-target list was not yet updated. The correction retains exact target and
test-selection checks, adding only the new recovery fixture to both expected
populations. The complete portable suite then passes 287 tests with one explicit
skip. Preserve both prior failures; final metadata rebuild and independent app,
source/import/decoder and signature verification remain next. Owner automatic
trigger and healthy no-reset validation remain pending; nothing is pushed.

## Accepted review and authorized main/release integration

Final review69932 embeds `55eac366f4a7c047bca26433c56d5d831a8db929`, executable
SHA256 `50ffdd2868ed06c3c2b631bbdcdf95fa6e48e7a122214d50ec2c2dcafb2c3b6f`.
Final canonical configure/build and both CTests pass; app verification checks
346 ARM64 slices, exact source/import/feature/OpenHT receipt and strict deep
ad-hoc signature. These are local review checks, not a published release result.

Normal-profile production run starts at 23:48:44 UTC and reaches STATE_STARTED
at 23:49:11. Actual OpenHTJ2K0.27.0 pixel decoder is verified at startup. Automatic
recovery activates at 23:49:40 and 23:51:42; both attempts report Easy_28 after
30 seconds. No manual Generic DEL starts occur. The owner first reports still
incomplete, then says "fixed all" and "loaded" after the second activation.
Earlier visually successful manual resets also eventually exhaust five retries
with the same timeout. Neither run certifies a2xx acknowledgement, exact server
execution or new-child counts. Preserve those limits rather than changing the
transport from a timeout guess. The initial delivery cause stays open under466.

The production run quits normally at 23:57:34, viewer and continuous watcher both
exit zero and both kernel PIDs are absent. Actual/copied logs match byte-for-byte:
2,780,185 bytes /8,337lines, SHA256
`ba6cdc3432b2351732a78fa9515ce48629723208ec8044c853cb6541a28b4ffe`.
Full census286warnings, zeroERROR/FATAL; all172native completion samples failed0.
Live healthy-arrival/no-reset and present-root/child-only recovery are not claimed;
healthy conditions are covered by the actual-source fixture.

On 14December the owner explicitly requests main merge, GitHub push and release
dispatch for this accepted scope. Main remains d848 before integration; its
protection/API rules report no applied rules or required status checks. Actor and
origin match levdarkheart-lgtm/ReziumViewer. Prepare the scoped PR, verify expected
head and prospective source equivalence, merge, synchronize local main, then
dispatch Alpha17 against the immutable merged source. [Release ledger](release-alpha17-main-20261214.md)
will retain the actual merge/run identities. Publication is authorized, not yet
observed by this preparation entry. No private captures or account data are uploaded.


## Main promotion and release dispatch

Owner-authorized [PR122](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/122)
merges expected7f1e98c1ee as12467fd890fba47a84e1238fd83319f0159b882d. Main's
prospective tree equals the reviewed branch; its application/test/workflow inputs
are identical to owner-qualified55eac366f4. No branch protection or applied rules
require hosted checks. Documentation/tooling and actionlint pass; optional native
CI is pending. Local main is fast-forward synchronized. Issue121 closes through
the merged PR; PPD466 initial-cause/child-only limits remain retained.

Alpha17 publish=true is dispatched once against immutable12467fd890, standard
Alchemy Native Preview channel, generated tag26.4.0.69934-alpha17. [Run49182765112](https://github.com/levdarkheart-lgtm/ReziumViewer/actions/runs/49182765112)
is in progress; package verification and publication remain pending. The [release
ledger](release-alpha17-main-20261214.md) records exact inputs. This subsequent
metadata-only record does not change the qualified application code or release source.
