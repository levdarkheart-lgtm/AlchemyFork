# Issue157 — scene revisits, texture cache and decoder comparison

## Scope and source — 21 December 2026

Owner reports that returning Home after hours and several teleports can feel
slower than initial login. Investigate existing cache/fetch/decode/publication
owners and the actual long-running viewer before proposing changes. Owner then
adds an independent performance/compatibility comparison of
[pnj2k](https://github.com/AlchemyViewer/pnj2k). No viewer decoder replacement,
cache clearing, restart, personal-setting change or source publication is implied.

[Issue157](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/157) was opened
before substantive investigation. Isolated branch codex/issue-157-scene-revisit
starts origin/main1cbad870fd33588c139da10cbcb08aab41db7549. Main and other worktrees
are preserved. Root owns documentation/integration; separate read-only agents
audit fetch/cache, decode scheduling and residency. Their component controls and
codec build/benchmark paths are private and exclusive; no viewer build tree is used.

Existing owner viewer is Group Translation Review70220/source62dbd6af1c, PID46201,
running since07:52:48UTC on M1Max/64GB/macOS27.3. Its indra/tools product source
matches1cbad870fd. Kernel executable hash is retained privately. The actual open
Alchemy.log was verified before a full retrospective scan and continuous watcher
attachment at11:48:57UTC. Monitoring before attachment is not claimed. Preserve
the process and its active log watch through its eventual normal Quit/crash.

## Investigation result

[Sanitized source/log report](../../research/issue-157-scene-revisit-20261221.md)
separates observed queues, HTTP failures, inherited retention policy, reproduced
cache accounting and evidence gaps. PPD864 registers the demonstrated stale
lazy-purge debit before any repair. No production behavior has changed.

The actual-source component control preserves14 methods unchanged, including
normal doWrite, updateEntry, victim collection, purge and removal. Positive
control passes15checks; same-UUID/same-index growth between selection and removal
passes23checks and fails exactly the accounting invariant. ASan/UBSan report no
errors. Filesystem/UUID/locking/logging interfaces are documented adapters over
real private synthetic files, not a full viewer or service-thread test. An
initial fixture-glue compile failure and unavailable old llfile_test target are
retained, not hidden. This demonstrates the component defect, not that it caused
the owner's subjective loading difference. A later collection rebuilds totals;
monotonic whole-session accounting drift is not established.

## Independent pnj2k test boundary

Upstream main79ea20a8f5e14b0086538a2f9615972b3724b388 is inspected under the
upstream-intake workflow: native ARM64 Rust codec, workspace0.3.0/CABI7,
MIT OR Apache-2.0. Upstream's reported comparisons are not measurements against
our OpenHTJ2K/M1Max. Keep the product's sole OpenHTJ2K pixel route intact while
testing a private standalone candidate. Match input bytes, reduction, caller
concurrency and U8 output; distinguish default and floating-point9/7 behavior,
partial-input compatibility, pixel differences and whole-viewer loading benefit.
No alternate decoder or fallback is configured in the application.

## Evidence and concrete next actions

Private root: ~/.codex/private/alchemy/issue-157-scene-revisit-20261221.
It retains exact app/log identity, full intake snapshot/hash, private region map,
numeric extraction with sample endpoints, log-watch receipts, source audits,
read-only cache metadata and cache-purge-control receipts/source/binaries/logs.
Raw logs, names, locations, asset identifiers and decoded pixels stay private.

Next: evaluate a local pnj2k viewer trial after progressive/bake/lifetime/cache
compatibility checks; the completed standalone comparison below shows worthwhile
CPU throughput. A bounded PPD864 repair can be evaluated independently of codec
replacement. Read-recency is an intentional inherited approximate policy;
changing it needs an explicit retention contract and representative IO evidence.
Do not treat decoder speed alone as end-to-end revisit improvement. Preserve
generation/cancellation/retirement contracts and add no per-frame instrumentation.

At this checkpoint no viewer source edit, native viewer build, restart, owner
repair acceptance, push, PR, main merge or release is claimed or authorized for157.

## Documentation checkpoint

`python3 tools/metal/issue_index.py` updates the retained PPD index.
`python3 tools/metal/validate_harness.py` passes51required files; `git diff --check`
passes. The first harness run failed only the CURRENT160/WORK180physical-line
recovery limits after adding this task. Reflowing existing prose without semantic
changes resolves them; both the failed and passing logs remain private. No
native application or shipping tool is changed, so no viewer rebuild or full
native suite is claimed for this documentation checkpoint.

## Standalone pnj2k result

Pinned79ea20a8f5 source builds cleanly on ARM64. Bounded read-only extraction
supplies96complete/24naturalpartial cached textures and18public compatibility
streams; all138private copies pass hash/size/manifest checks. Nine correctness
commands cover552requests per codec, matching layouts with no failures.
Complete reversible output is exact; complete lossy maximum byte difference1.
Partial previews differ by up to51 and remain a real integration boundary.

Root-controlled serial OpenHT/PNJdefault/PNJfloat/OpenHT arms use1warmup/3measured
rounds,1or4outer workers, one codec caller per image and identical preloaded
inputs. All16commands exit0 without decode failures. Full96and mixed384request
batches improve44–47% in wall time, about1.8–1.9times throughput. The report
retains before/after medians, control drift, configurations and limits. The
running viewer is preserved; these are CPU batch measurements, not isolated
scene-load or FPS results. No comparative decode runs overlap builds/each other.

Private pnj2k/ retains upstream source, MIT/Apache notices, build receipts/hashes,
adapters, correctness dumps/comparisons, corpus stability receipts and all timing
commands/rounds/thermal boundary text. Root independently checks all9correctness
exits,552request layouts and reversible exactness, plus all16timing results.
No shipping source, settings, decoder default or GPU code changes. No product
build, owner acceptance, push or release. PPD864 is registered and remains unfixed.

Final documentation harness again passes51required files and diff checks pass.
The first investigation checkpoint is local288b299eaf; the decoder result is
retained in a second scoped local documentation commit. Issue157 contains only
sanitized findings. Continuous watcher54302 remains attached to owner46201;
future Quit/crash and later log content require continued review, not inferred
success. No owner action is required to preserve this already-running session.

## Owner-authorized local viewer trial — 21 December 2026

Owner now says "Hook it up so I can test the viewer when I come home". This
explicitly authorizes the local PNJ decoder trial as an exception to the normal
OpenHT-only product policy; it does not authorize replacing main's default,
automatic decoder fallback, unrelated PPD864 repair, push or release. Main is
still1cbad870fd. The original issue157 worktree directory had been removed before
this turn; its branch/commits and private evidence survived. The same branch is
restored at73e8106cd3, rather than recreating or losing the investigation.

Core changes e119da02ba and pinned-dependency9fed8520ca are integrated from
exclusive worktrees; tests67c6e4cd7d/a77418dea2/9d633159c0/8a4e65aabb cover startup
selection, data/channel/lifetime behavior and negative provenance controls.
Root owns shared CMake/newview/settings/cache/packaging. Selection is frozen
before cache/workers, no per-frame setting reads, no automatic fallback. Normal
build option is OFF and defaults to OpenHT; opting into the named PNJ review
build supplies its initial ON install default. Advanced Graphics has a restart
checkbox to compare the two; active requests never switch backend.

PNJ uses forced-floating-point, one caller per image and current byte/discard,
comment, bottom-up channel and error contracts. A narrow integer-plane path
preserves8channel and non8bit U8cast behavior without another pixel decoder.
Existing generation/cancellation/completion owners are unchanged. Private early
actual-source image binary passes642assertions/7cases, including5component bake
auxiliary channels,8channel and12bit data, prefix/refinement and4concurrent lanes.
It reuses old common test-support/dependency objects, so is not canonical build
qualification. Thirteen actual CMake gate tests pass; canonical checks follow.

Cache review rejected filename-only namespacing before a viewer build: raw
records use shared compressed-header slot numbers, so an inactive decoder's
file could refer to a reassigned slot. PNJ records now include the UUID and reject
stale slot identities. Before PNJ can mutate the shared index, legacy raw previews
are moved to a uniquely named backup; return to a legacy viewer regenerates
derived previews. Compressed cache data and normal preferences are retained.
Startup fails closed if that preservation cannot be performed. No cache purge or
automatic restoration of potentially stale preview slots is introduced.

M1Max/macOS27.3/Xcode27.3 doctor passes. A new source-owned tests build uses an
APFS clone of the accepted212record installed public vcpkg package cache only;
no old CMake cache or app objects are copied. Source inputs/installed status match;
this is package-cache reuse, not fresh bootstrap evidence. PNJ is rebuilt with
explicit deployment26.0, pinned source79ea20a8f5 and ARM64 Release staticlib hash
1fbc78a92734301907e910107b599e513d6c7a507a4d007b427df2aea4d8245e.
Canonical configure succeeds; it reports874registered tests, Python-peer tests
disabled because this Python lacks llsd/yaml, and an unused VCPKG_INSTALL_OPTIONS
warning because installation is intentionally OFF. These are coverage/config
limits, not passing tests. Root prepares a new named app without replacing any
accepted executable. Public PNJ/Rust/runtime notices are packaged conditionally.

New private evidence root: ~/.codex/private/alchemy/issue-157-pnj-viewer-20261221.

## Combined qualification checkpoint

Canonical llimage/PNJ targets compile. Seven ordinary CTests pass in3.36s:
existing image/layout/scheduler/OpenHT groups, the new PNJ642assertion/7case
group and the stray-case checks. The new decoder tests use actual LLImageJ2C,
not an adapter-only substitute. They preserve byte-prefix/refinement behavior,
orientation, primary/auxiliary bake data, signed/unsigned12bit and8channel output,
malformed/resource-limit failures and concurrent independent requests.

Private actual-source fast-cache control passes42checks underASan/UBSan, real
private files and documented image/filesystem adapters; disabling UUID comparison
fails the intended reused-slot assertion. Final candidate source is re-extracted
after dimension/product guards. The PNJ slot is1056bytes versus legacy1040,
retaining the same1024pixel-byte capacity and16x16RGBA preview size. Earlier
draft's reduced1008byte capacity and constructor/namespace freeze gap were
review findings corrected before final package qualification. Backup/fail-closed,
readonly, corrupted headers and adjacent-slot isolation are covered. This is
not a full service-thread/GPU test; PPD864 remains independent and unfixed.

The first broad tooling run used global Python, failing to import the YAML-based
workflow test; its303test/1error/1skip result is retained. Using the existing
documented main.venv passes308tests with1skip, including all13new provenance
gate methods. No global package install or interpreter configuration changes.
Strict owned graphics audit passes3678files/0blocking/925informational rows;
this is a lexical boundary check, not runtime GPU proof. Canonical full viewer
build and source/package/startup checks are still running at this checkpoint.

The old owner session is absent at intake. Its previous watcher ended at12:44:36
with process_absent, no safeQuit or fatal marker; a normal Quit is not inferred.
No owner viewer was closed by this task. New review startup will get its own
exact identity and continuous log watch.

## Review70235 ready for owner — sourceca6b166e379e

Canonical final configure selects the existing documented venv:879tests register
and Python-peer/LLcompiler prerequisites are enabled. This corrects the earlier
global-Python coverage gap; it does not claim all879tests were run. Both canonical
viewer builds finish exit0. Final candidate source is
ca6b166e379efdedf763974dc73737a16265176d; only handoff documentation changes after
that executable. Seven image CTests/1660assertions pass, tooling308/1skip passes,
normal-OFF actual core compilation has no PNJ includes/PCH and no PNJ undefined
symbols, and the final42check cache control passes ASan/UBSan with a meaningful
UUID-disabled failing control. No full native suite or in-world load/FPS study.

Local70235 app is copied by APFS clone to
/Users/dekstroza/Applications/Alchemy PNJ2K Texture Review 70235.app, outside the
worktree. Executable SHA256aef0d44e636c8a353676aec532a3ff6528d7b444edf18b2d660f841d2c859e09.
ARM64 inspection passes346MachO files. Source/SDK>=27/owned imports/required
OpenHT reference receipt and compiled features pass verify_release's local
26.4.0.70235-alpha1 format check; no such release/tag is created. PNJ CAPI defined
symbols and exact packaged PNJ/Rust notices are independently checked. Deep
strict ad-hoc signature passes on source and copied app; no DeveloperID or
notarization claim. Binary/metallib hashes and MachO UUID are in review-app.json.

Isolated startup PID98578 used private profile/cache/session settings only.
Logs confirm selected pnj2k0.3.0floating-point and actual JPEG2000 pixels decoded
through PNJ, plus native opaque startup/login-frame presentation. No ERROR/FATAL.
Fresh-profile optional settings, empty cache directories/first header writes,
missing CA/favorites and an invalid default proxy setting are retained; source
shows proxy resets toNone, bundled120certificates load, and image publication
continues. These are isolated first-run/configuration warnings, not asserted
PNJ decoder failures or a whole-product clean-log pass. Owned SIGTERM helper
closes the smoke normally, kernel exit is verified and watcher records safeQuit.

Mac is locked; the CUA attempt cannot observe the UI. No unlock bypass or repeated
clicking is attempted. Normal-profile exact-binary session PID98741 is then
started with only a temporary AutoLoginFALSE guard and a private logfile. No
profile/cache/graphics override. Watcher98743 continuously reviews from startup.
Actual openFD proves normal AlchemyNext PNJ raw cache and selected logfile.
Selected engine and actual pixel decoder both announcePNJ; legacy preview
backup succeeds; no ERROR/FATAL through initial handoff. Remaining normal warnings
are missing optional crash settings, unknown prior-duration log time for this
new logfile and channel classified asTest. Visual login readiness/fullscreen,
in-world appearance, partial preview acceptance and net loading benefit await
owner. User logs in on return; do not auto-login or start another viewer.

Compare at Preferences→Graphics→Advanced→pnj2k texture decoding: untick and
restart for OpenHT. The setting is restart-only. The first legacy return rebuilds
derived previews, so a warm-up matters for a later matched timing test. Ordinary
compressed-cache budget/eviction policy still applies; no full compressed-cache
purge was added. Backups preserve original preview bytes and remain private;
cleanup is a later acceptance boundary. PNJ partial reconstruction may differ
from OpenHT by more than1 before full bytes arrive, as the earlier report shows.

No push, PR, main merge or release. PPD864 remains open/unfixed. Next action is
owner Home/teleport/bake/preview testing in this exact70235 candidate; read its
ongoing normal-watch before new captures or changes.

## Owner-authorized autonomous Home measurement

Owner then authorizes logging in at Home and measuring improvement, explicitly
asking not to get stuck with UI. [Live report](../../research/issue-157-home-pnj-20261221.md)
records actual remembered-login warm-up and OpenHT→PNJ→OpenHT runs on the same
70235 binary. Startup/login/environment calls use supported viewer APIs, never
credentials or OS input. Home is verified privately without recording pose or
avatar counts. Each session has continuous log watch and safeQuit; raw caches
are preserved/moved between measured runs, compressed data retained. The measured
PNJ raw cache is restored afterward. No renderer/upload/source change.

Fixed arrival90 cohorts show8.68/4.90/9.36ms mean admitted decode-call wall,
1,339/271/1,808ms wait and11,303/11,533/11,382completed calls. PNJ is45.7% lower
per-call wall and82.8% lower wait than the reference midpoint. Raw work differs,
reference drift7.9%; this is approximate confirmation of the earlier identical
corpus result, not a claim of equal assets or CPU-usage reduction. First sampled
quiet tail is34/33/35seconds: no resolved total loading-tail improvement. All
arms have10texture403 outcomes, no observed decode/error/fatal markers and no
sampled memory/thermal/ahead clamp. Downstream publication pacing is plausible
but the specific quota/denial cause is unproved; none is changed.

The Mac remains locked. All arms are maximized1728x958logical, selectedSpatial75,
autoEDR,High2,far160,FIOFF; nativefullscreen/effective reconstruction/displayed
FPS and activeMidday readback are not verified. Thus no visible completion or
FPS gain is claimed. Private evidence: issue-157-home-20261221. Ready session
PID2708/watcher2710 restores PNJ normal-profile login, AutoLoginFALSE guard;
read ready-run.json/ready-watch before continuing. Owner partial-preview visual
acceptance and unlocked/fullscreen performance remain. PPD864 stays open.

## Owner-authorized production promotion — 21 December 2026

Owner explicitly directs: "Merge it and make it default and push to GitHub and
kick off release." This supersedes the earlier OpenHT-only/trial-only boundary
for the PNJ promotion, not for unrelated cache repair. PNJ becomes the required
sole production pixel decoder; OpenJPEG header/encoding stays separate. OpenHT
is retained only as an independent CPU-test reference. Remove trial selectors,
settings, UI and optional build paths rather than retaining a dormant experiment.
The qualified PNJ floating-point helper and one-thread-per-request behavior stay
unchanged. Keep the existing PNJ preview suffix, 1056-byte UUID-tagged slots,
1024-byte pixel capacity and legacy-preview preservation before shared slot edits.
PPD864 remains open and is not repaired or closed by this decoder promotion.

The Home tail does not contradict the component gain. At +18 seconds in the PNJ
arm, decode waiting/active are both sampled zero while 928MiB raw publication
work is queued. This is a sampled idle period, not final decode completion;
additional arrivals/refinements continue. At +23 seconds creation has996pending.
The remaining creation/upload/publication owners have frame, byte, completion
and main-thread wall budgets, but the normal logs do not reveal which bound
limits this run. The16-upload quota is a source fact, not a proved runtime cause.
First sampledquiet34/33/35s comes from roughly10s publication sampling and cannot
resolve a small tail improvement or visible completion. Do not promise end-to-end
load/FPS benefit or modify upload quotas from this evidence alone.

Integration includes required pinnedPNJ0.3.0/ABI7 and Rust1.100.1 receipts, full
PNJ/Rust notices, ordinary build/CI/release wiring and active product policy.
Fresh dependency rebuild42.01s produces exactly the accepted archive SHA256
1fbc78a92734301907e910107b599e513d6c7a507a4d007b427df2aea4d8245e.
Private actual-source cache re-extraction passes27production-only ASan/UBSan
checks; disabling only UUID identity comparison fails at stale-slot rejection.
Production core helper is byte-identical to the qualified trial. Independent
native core checks pass669assertions/9cases; canonical combined build/testing,
package verification, final merge-diff review and publication remain pending.
Doctor passes on M1Max/macOS27.3/Xcode27.3; its two deprecated Swift device-property
warnings are retained. The owner-ready70235 app/PID2708 and watcher2710 are
preserved; Mac remains locked and no new visual/fullscreen acceptance is claimed.

### Cleaned-candidate validation

Canonical tests-mode configure and full default build pass on c5b6c1c6d4/
review70242;11ordinary affected CTests pass2165assertions/68cases, including image
worker lifetime, codestream layout/scheduler, PNJ compatibility and voice-linked
codec failure/recovery. Configuration registers879tests; only the11affected tests are executed here.
No renderer/shader function changed, so no new physical GPU or in-world visual
qualification is claimed. The qualified Home trial's exact PNJ helper is retained.

Final tooling runs310tests successfully with1skip. An initial run retained one
attribution-label assertion error, fixed before the complete successful rerun.
Real actionlint1.7.12 and ShellCheck0.12.0 pass all workflows and the three native
setup scripts. Strict owned-graphics audit scans3678files,0blocking/925informational.
Full prospective merge-diff review removes trial controls and diagnostics.
Verbatim Rust COPYRIGHT-library HTML contains indentation on blank lines; the
single bundled third-party notice has a whitespace attribute to preserve those
original bytes. Owned-source whitespace checks remain active. Pinned PNJ/Rust
notice verification still requires exact content hashes.

Product/default changes and required checks are owner-authorized for publication;
PPD864 remains separately unresolved under this issue, not silently closed by the
PR. No upload quota, scene scheduling, renderer or low-latency frame-loop work is
added. Private production evidence: issue-157-production-20261221; captures, raw
logs, personal settings and cache contents remain private.

The cleaned review70242/sourcec5b6c1c6d4 app passes346ARM64 MachO slices,
strict deep ad-hoc codesign and the actual release verifier with its mandatory
PNJ receipt: both decode entry points/engine marker present, OpenHT decoder
symbols absent, full PNJ/Rust notices exact, embedded source correct, compiled
SDK27.3/minOS26.0. Local alpha26 format is a verifier input, not a published tag.
Final documentation/notice/CI-only commits preserve runtime source; canonical
incremental reconfigure/build will refresh the final embedded identity before
pushing. Existing70235 owner-ready viewer is not overwritten or restarted.

## Loading-tail cause follow-up — 21 December 2026

After PNJ promotion, owner clarifies that the requested analysis must explain why
the queue drains slowly, rather than only identify a backlog. Continue Issue157
locally from main632ce6150e on codex/issue-157-upload-tail. No further production
behavior/default/quota change or publication is authorized by this investigation.
The PNJ promotion/release remains separate and unchanged.

Read-only source/saved-log review confirms current queued logical input bytes,
not a cumulative/RAM counter;996images/295MiB remain with decoder sampled idle at
+23s. All three arms have decoder idle and queuedbytes0 by+28s. The quoted33–35s
is phase of the10s create-count sampler, not precise load/visible completion.
The native asynchronous path clears that FIFO before GPU/publication completion;
its zero synchronous-finalized counter is expected, not failure evidence.

All arms post approximately486–505uploads/s during the busy10s interval, close to
16posts/frame at roughly30real frames/s. This fits the source count quota, but
normal logs lack actual denial causes/creation wall exits. Main scheduling gives
2–5ms/frame shared among fastcache/fetch/create with a33% creation floor;32inflight/
64MiB,32MiB/frame, one upload worker and the1ms main reply queue are independent
possible bounds. New pertexture demand/raw-result consumption also waits behind
mNeedsCreateTexture until publication, so decode may idle between refinement
cohorts. Do not assign dominance from these source limits alone.

A temporary local-only fixed-memory counter probe will record actual outer-frame
admission and denial reasons, elapsed creation exits and worker progress in one
bounded Home arrival. It changes no limits, uses no per-frame file writes and
outputs only private numeric evidence at Quit. Disabled normal/release app and
current production main stay untouched. Root owns integration/build/session and
agent owns exclusive probe paths in its isolated worktree. Current ready70235
PID2708/watch2710 remains preserved until the owned diagnostic session is ready.

### Actual cause measured

[Upload-tail result](../../research/issue-157-upload-tail-cause-20261221.md): local
probe74015e7800/build70250 runs at Home with unchanged policy. All756backlogged
outer frames have admission refusal:691alreadyuse16slots (91.4%); remaining65
cannot fit the next texture under32MiB/frame (8.6%). Inflight refusals coincide
with those frame constraints. Zero elapsed-creation exits, no memory denial,
12,436admitted=retired.5,645numeric records/finalsummary have no overflow and
source/executable/runtime PNJ identity is verified. This is an actual branch
measurement, not the former source-only capacity estimate. Prior33–35s is
publication sampling phase; saved queuedbytes are0by+28s inallarms.

Canonical native build,6,301admission assertions/62cases, privateASan/UBSan
recorder/owner controls and app/source/PNJ/signature gates pass. Initial mistyped
requested SHA is retained as a failed verification, then exactGitSHA passes.
Normal95s diagnostic quits safely; original previews/preferences and original
70235login viewer restored as PID62017/watch62018, no probe env. No ERROR/FATAL.
Main632ce6150e/PNJ release stays unchanged; no probe/code publication or policy
change. Further quota tuning needs separate bounded load/latency comparison.

## Owner-authorized 16/32 experiment — 21 December 2026

Owner asks why work stopped after recommending a doubled allowance. Continue
locally on codex/issue-157-upload-allowance from5c53c53462. Test16(default) versus
32uploads per outerframe with identical32MiB/frame,32inflight/64MiB, memory and
lease/retirement bounds. Startup-only local environment selection, gated by the
existing private recorder, avoids per-frame settings lookups. No new UI or
production default change; no push/main/release authorization for this experiment.

Use the same qualified PNJ executable for16/32/16 Home arms, explicit count each
launch and actual CSV limit as activationproof. Preserve cold derived previews
while each viewer is closed; keep compressed cache and normal savedprofile.
Runtime sampler records actual outer-frame pacing and queue stages. Locked/
maximized setup cannot prove displayedFPS, visiblecompletion or controlfeel;
report those limits instead of treating loopcadence as physicalpresentation.

Root owns integration/canonicalbuild/normalprofile sessions; exclusive agent
implements only singletonstartup policy selection in alnativeframebudget.cpp.
Separate read-only agents prepare reducer/protocol; only one buildtree owner.
Preserve original70235loginPID62017/watch62018 until the comparison is ready;
restore original app/preferences/previews after all captures. No camera/avatars
or private destination/account data is published. This is a bounded comparison,
not a new broad GPU profile campaign.

### 16/32/16 comparison completed

[Result](../../research/issue-157-upload-allowance-20261221.md): same70253/source
7ea692a157/SHA37d2ba8e runs effective16/32/16 with all byte/inflight safeguards
unchanged. Bulk FIFO quiet27.89/20.03/28.38s:32is8.1s/28.8% sooner, with close
workload (+0.44%posts/+1.58%input versuscontrolmidpoint). But active-FIFO mean
interval33.79/37.60/34.29ms; p9550.81/58.19/51.04ms; slow>50ms5.77/10/5.77%.
Matched post/byte-progress checks retain the cadence difference; earlier quality
convergence alone cannot dismiss it. Settled penalty is much smaller0.63ms/1.6%.
This is a faster-loading candidate with a temporary cadence tradeoff, not a
production free win. Keep16normaldefault;32andrecorderremainlocal/unpushed.

All uploads retire:12,366/12,457/12,449. All arms Home/PNJ/settings/safeQuit pass,
0ERROR/FATAL/noCSVoverflow; native budget6,301assertions/62cases, privateASan11,
reducer10checks,346ARM64/source/signature/strictsource gates pass. Initial private
normal-exit wrapper fault is retained and corrected without repeating A16.
Locked/maximized setup does not prove displayedFPS/visiblecompletion/controlfeel.
Qualified app copied to Applications as Upload Allowance Review70253 (default16;
32requires explicitstartupenv). Original70235loginPID75453/watch75454, original
PNJ previews and storedFI1 restored; diagnostics absent. Main632ce6150e unchanged.

## Owner priority clarification and 64 test — 21 December 2026

Owner explains that scene usability/loading speed takes precedence over temporary
frame-interval cost while the scene is incomplete, and explicitly instructs not
to change defaults. Preserve the32measurement and its costs; do not reject it
solely for the temporary cadence tradeoff or silently promote a new default.
Owner now asks how64instead32 loads. Continue a local same-executable32/64/32
comparison; default stays16, with unchanged32MiB/frame,32inflight/64MiB, memory,
lease and retirement protections.64perframe is distinct from64concurrent uploads:
credits may retire within an outerframe, so measure rather than infer no effect.

Use the bounded95s Home protocol and private numeric recorder, cold derived
previews each closed arm, compressed cache retained, no pose/avatar counting.
Prioritize queue-drain progress and report pacing separately, not as an automatic
veto. No production settings, new default, push/merge/release is authorized.
Root owns integration/build/sessions; agent edits only the startup whitelist.
The original70235loginPID75453/watch75454 is retained until candidate readiness,
then restored with preferences/previews after the owned test sessions.

### 32/64/32 completed

[Result](../../research/issue-157-upload-64-20261221.md): exact app70257/source
ea6e1c2d5e/SHAdfb4cce6 uses32/64/32 with unchanged32MiB/frame,32inflight/64MiB.
First6kposts13.51/10.23/13.78s and2GiB11.56/8.36/11.66s support faster early
logical loading at64 (~25–28% sooner versus controlmidpoint).64is actually
exercised in74ordinaryframes between+1.14and+8.58s, reaching64;2,155admissions
are above32/frame while concurrent bound stays32. BulkFIFO20.69/20.34/25.97s,
with Csettledmean18.8%above A: no reliable finaltail/settledFPS claim. No new
capture is needed to answer the bounded earlyprogress question.

All three actualPNJ/Home/settings, finalretirement, normalQuit and CSV guards
pass;0ERROR/FATAL/nooverflow. One Bshutdown TextureFetch delete-list warning is
retained with sourcecontext; shared HTTP403/missingmaterial warnings continue.
Canonical build/6,301assertions/62cases,13private actual-owner ASanstartupcases
plus freeze/retirement controls,19reducer checks,346ARM64/source/PNJ/signature
and strictsource audit pass. No shader/physicaldisplay/visiblecompletion claim.

Original70235login app restored PID83436/watch83439, exact originalSHA/source
verified, no recorder/countenv, actualPNJ and0ERROR/FATAL. OriginalPNJpreviews
and storedFI1restored; no settingwrite required. Previous16/32/16evidence is
unchanged. Branch codex/issue-157-upload-64 is local/unpushed; main632ce6150e and
default16are unchanged per ownerinstruction. Future policy implementation or
publication needs a scoped ownerdecision and removal of privateprobes. PPD864
remains independent/open/unfixed.

## Owner-authorized Debug Setting — 21 December 2026

Owner requests a real Debug Setting with default32 after the bounded32/64/32
comparison. New local branch codex/issue-157-upload-debug-setting starts from
currentorigin/main632ce6150e. All measured branches/evidence remain preserved;
only sanitized investigation records are carried forward. The new production
diff excludes the temporary recorder, environment selector and per-frame probe.

Expose persistent S32 RenderMetalTextureUploadsPerFrame, default32/range1–64.
Apply loaded configuration before startup workers and subsequent changes through
an existing control signal; no per-frame LLSD/settings read. Signed normalization
precedes conversion. A narrow setter uses the existing budget mutex and changes
only the per-frame count limit, never current usage, bytes, live credits or drain.
Raising can use remaining allowance immediately; lowering cannot revoke work or
refill the current frame. Byte/inflight/memory/generation/retirement safeguards
remain untouched. This is a supported advanced tuning control, not a new Rendering
menu experiment. Root exclusively owns the budget/settings/startup integration;
agents review contracts read-only. Focused native CPU tests, canonical build,
app verification and actual setting-change smoke precede the owner handoff.
No push/main merge/release is requested by this message.

### Debug Setting candidate verified

[Setting report](../../research/issue-157-upload-setting-20261221.md): source
fb26627e07/app70250 provides persistent RenderMetalTextureUploadsPerFrame,
default32/range1–64. Both count-policy guards and source/runtime callback review
pass; no frame/admission/completion code gains settings reads or diagnostics.
The temporary recorder/environment selector is absent from the product diff.
Invalid temporary CLI normalization preserves the saved layer.

Canonical build and budget CTest pass6,714assertions/65cases. Actual isolated
login-screen32→64→16→1→64→32 and saved16/temporary0→1 checks pass with setter
logs, PNJ identity and normal process exits. Both watcher final classifications
fail on fast-Quit identity loss; preserve the failed private aggregates. Exact
byte-zero log copies through Goodbye, live PID/FD identity and parent exit0/
kernel absence independently qualify the narrow setting checks/full log retention.
Warnings remain retained, not blanket accepted. No new world/FPS/GPU claim.

346ARM64/source/PNJ/SDK27.3/minOS26/signature, strict source audit and harness/
diff checks pass. Shader bundle equals prior70257. Copy retained as Upload Budget
Review70250 in Applications. Original70235 login PID8275/watch8277 restored,
actual PNJ/noERROR/FATAL/no world login; normal profile/cache unchanged.
Candidate remains local on codex/issue-157-upload-debug-setting; no source push,
main merge or release authorization. PPD864 remains separate/open/unfixed.

## Owner-approved main promotion and Alpha27

Owner explicitly directs main merge, GitHub push and release after the review
viewer launch. This supplies scoped acceptance/publication authorization for
the persistent32-default Debug Setting. [PR160](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/160)
tracks the clean promotion; the product tree remains identical to qualified
fb26627e07/application70250. An independent complete product-diff review finds
no blocking issue, no probe/environment selector and no new hot-path work.

The normal-profile owner session PID10948 starts with actual budget32 before
world entry, actual PNJ pixel decode and native failed/canceled counters0 in
the reviewed interval. It later exits with Goodbye/noERROR/FATAL; the watcher
retains its final identity-unavailable classification. No manual64 trial,
new measured gain or clean-warning claim is inferred from this session.
Shared texture/material403s, event-poll and UI warnings remain separate.

Required local checks remain valid because only documentation changes after
the qualified product source; rerun the documentation harness/diff checks.
Immediately before merge verify expected PR head, current base, prospective
tree and actual required checks/rules. Alpha27 is the next available published
number after successful Alpha26. Dispatch tag-release.yaml from main with the
immutable merged SHA, matching version/tag, Alchemy Native Preview and publish
true. The unchanged workflow pins Xcode27.2; local SDK27.3 interpolation behavior
is not released by changing that pin. Preserve actual merge/dispatch receipts
privately and in Issue157; kickoff is distinct from hosted package/publication
success. PPD864 is not repaired or closed by this scoped promotion.
