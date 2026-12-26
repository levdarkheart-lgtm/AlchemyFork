# Issue 23 — viewer remains in background after exit

- State: complete for the reported shutdown incident; owner-verified on 69675.
- Tracker: https://github.com/levdarkheart-lgtm/ReziumViewer/issues/23
- Defects: PPD-653 recurrence; PPD-684/685 source repairs; PPD-686 diagnostic label.
- Base: main `09e84e3d4cf7363d5903145bdf47ed96b5b69c81`.
- Current runtime source: `1ef9e0e83a1464bf37b38ea02d055d60c7b3bf55`; failed 69672 source b0abdf394e retained below.
- Branch: `codex/issue-23-viewer-background-exit`.
- Worktree: `/Users/dekstroza/Programming/AI/Secondlife/Alchemy-issue-23`.
- Host: Apple M1 Max / 64 GiB, ARM64, macOS 27.2.1 build 26B131, Xcode 26.6.

## Observed incident and attribution limits

The owner launched the normal installed Clean Review 69659, logged in, and quit
normally. CLI kernel path, start time, executable SHA256 and open log identify
main PID 22086. Runtime confirms OpenHTJ2K 0.27.0 as the actual pixel decoder.
The main process is last present at 08:56:59.198817Z and first absent at
08:56:59.752725Z. Final CEF host 22097 and Chromium survivors are last present at
08:57:15.333272Z and first absent at 08:57:15.881031Z. The approximately 16 s
helper tail is real lifetime, with sampled bounds of 15.58–16.68 s. The owner's
08:57:12 screenshot shows the Dock label; they subsequently report full exit.
No exit status is available for this owner-launched main process.

Two bounded sample sets during the tail show the media host predominantly in the
slplugin_daemon.cpp sleep loop, before shared CefShutdown. The host has PPID 1.
Most renderers retire roughly 0.55 s apart; one renderer and three utility children
persist with the host. A surviving renderer does not identify the pending tab.
The exact live pending tab subtype and macOS contribution remain unproved.
The existing Dullahan OnBeforeClose work includes ten 50 ms waits per browser;
this separate cost remains unchanged. No post-Quit app accessibility call occurs.

Prior PPD-653 fixed an observed 10 s empty-daemon grace period and was accepted on
69660. Its repair remains in main. Previous no-browser qualification stopped
before load_plugin, missing the distinct loaded-plugin/no-browser state.

## Local repairs

- **PPD-684:** A loaded CEF plugin can receive cleanup without having received
  media/init. Dullahan requestExit then has no browser/callback and sends no
  goodbye, leaving the child to wait 12 s. The plugin now acknowledges this
  cleanup immediately. Initialized browser close remains callback-driven;
  cleanup/goodbye are idempotent. Destruction releases a shared runtime hold
  only after successful browser initialization, preserving live siblings.
- **PPD-685:** Shutdown before a plugin instance exists now runs existing socket
  cleanup/DONE immediately, preserving the loaded-plugin goodbye and timeout
  paths. Independent local commit d27e4c364b integrates as 000a5e53bc.
- **PPD-686:** The private watcher mislabeled media_plugin_cef as main_detected.
  Correct kernel paths/PIDs preserve the original interpretation. The next-run
  classifier excludes that name and passes six representative names; original
  script/events are retained. No application change is attributed to this label.

Independent source and evidence reviews find no blocking issue. At that pre-retest checkpoint these repairs were local and full-session owner
acceptance remained open; the successful69675 result below supersedes it.

## Verification

| Check | Observed result / receipt |
| --- | --- |
| Doctor / installed app | Exit 0; installed 69659 has 346 ARM64 components |
| PPD-684 actual production-body ASan/UBSan | Original compiles 0, fails 12/22 checks; repaired 22/22 pass |
| PPD-685 actual production-body ASan/UBSan | Original compiles 0, fails 66/311 checks; integrated 23 cases / 311 checks pass |
| Fresh helper and selected targets | Canonical build 0, 298 Ninja steps; all three focused CTests pass in 0.32 s |
| Python tools | Qualified interpreter: 267 tests, one optional skip, exit 0 |
| Harness / whitespace | 51 required files pass; git diff --check 0 |
| Owned-GL source policy | 3,659 files, zero blocking/scan errors; not runtime/foreign graphics proof |
| Complete candidate | Canonical same-source incremental configure/build 0, 38 steps |
| Final app static checks | Source/import/sole OpenHTJ2K receipt/licenses, 346 ARM64 components, strict deep codesign pass |
| Symbols | Main/helper dSYM UUIDs match; DWARF hashes in DELIVERY.json |
| Isolated startup | Exact PID 43578/hash/profile/log; STATE_LOGIN_WAIT, actual OpenHTJ2K and M1 Max Metal |
| Isolated closure | Receipt-guarded SIGTERM; all seven recorded processes absent via CLI |

The complete candidate is built in the original clean-build checkout/cache after
checking it clean at 5c769640f8 and transitioning a new local branch to exact
b0abdf394e. Unchanged application objects are reused; this is not fresh-object
whole-viewer proof. Accepted delivered and installed apps remain unchanged.
The separate fresh task helper/test build succeeds. Redundant fresh full-app
compilation is intentionally interrupted with SIGINT/exit 130 at 651/1401 steps
after the complete incremental app succeeds. No compiler defect is inferred.

## Actual helper protocol controls

| Case | Prototype / control | Final complete-app helper |
| --- | --- | --- |
| Loaded plugin, no browser | Installed control 12.046749 s; repaired prototype 0.047975 s | 0.050084 s after owner exit |
| Real local-data Chromium document | Host 0.673510 s; five recorded children subsequently absent | Covered by mixed real-browser case below |
| Empty peer beside live browser | Cleanup 0.033335 s; survivor navigates; host 0.716789 s | Cleanup 0.033480 s; survivor navigates; host 2.154588 s; recorded children absent |
| Warm reuse / independent owners | 2.25 s warm gap; same-daemon reopen; active/zero-tab exits 0.022071/0.025133 s | Not separately repeated |

The slower final mixed duration is retained. Single synthetic controls use local
content and CPU paint; they do not prove a fixed arbitrary-browser shutdown bound,
forced-owner-loss behavior, hung CEF recovery, every transient descendant, account
functionality or the owner's normal-Quit result. Child absence checks are bounded
subsequent observations, not exact last-child timestamps. No browser control or
owner capture overlaps compilation; isolated SIGTERM is not normal UI acceptance.

The prototype protocol-only app clone contains the accepted original main and a
new helper, and its main is never launched. The final candidate is separately
built in full and uses its own helper hash. Both scopes remain explicit.

## Historical 69672 candidate identity (failed attended retest)

App: `/Users/dekstroza/Alchemy-candidates/issue-23-shutdown-26.4.0.69672-b0abdf394e/Alchemy Shutdown Review.app`.
The adjacent DELIVERY.json records source, hashes, symbols, checks and limits.

| Component | Identity |
| --- | --- |
| Version / source | 26.4.0.69672 / b0abdf394e459512004e6436d0c03deeb50891a0 |
| Main SHA256 | 588a89d0ee19b4e18e64247da4f02182c93f6ae37c2a8902e0c1e7a740ab0e90 |
| Main UUID | 65FDDDFD-4AB1-3A2B-BA79-F811C7CC1EB6 |
| Helper SHA256 | 4cc9cd9afd3abc91b83fb5c2dd3aec1809ce9dca51fc7483b19c6926a3454cac |
| Helper UUID | B9BC5C0C-F567-391F-9D88-072A97C61837 |
| Built-in Metal SHA256 | e8dbb23be140015875b36164f7c5e6ede8f2c7b0d39e80d6920c6bdc8196ef0b |

Signatures are ad-hoc; Gatekeeper assessment rejects with exit 3. No notarization,
Git tag, release, push, PR, merge or upload is claimed. The alpha1 string used by
verify_release is local validation metadata. Runtime source is b0abdf394e;
subsequent issue-documentation commits do not alter that executable source.

## Retained failures and evidence

Initial register extension omitted the next-ID marker update and failed the
harness; correcting the marker restores the 51-file pass without dropping history.
The first handoff CURRENT rewrite exceeds the 160-line recovery limit; its failed
harness result is retained in local documentation commit b1f58468a1. A shorter
current-state section is restored and the harness rerun before handoff.
Global Python first fails for missing PyYAML (264 tests, one import error, one
optional skip). The existing qualified build virtualenv passes all 267 tests with
one optional skip. Neither failure is hidden by deleting tests. Configure's global
interpreter lacks yaml/llsd-dependent peer/compiler support; selected shutdown and
snapshot targets are enabled and pass. The deliberate fresh-build interruption
above remains distinct from a compiler failure.

Private evidence: `artifacts/metal/issue-23-shutdown-20261130/` in this worktree.
COMMANDS.md, source-and-validation.json, events/process JSONL, original/final logs,
owner screenshot, samples, red/green receipts, final-provenance.json and final
candidate/closure records retain exact scope. Original installed main b8045ddfda08
and helper 623c8b9e5653 are rehashed unchanged. No normal profile/cache reset occurs.
Other worktrees and pre-existing dirty older-checkout notes remain intact.

## Completed investigation action (history)

Use a private source-b0abdf394e diagnostic copy with payload-free per-tab shutdown
state logs to prove/exclude PPD-687 in the actual owner session. An independent
worktree prepares deterministic red/green idempotent shutdown repair; root owns
integration only after source review and runtime attribution. Preserve the failed
69672 result and successful but independent PPD-684/685 controls. No push approval.

## Attended 69672 retest — failed

Owner opens exact source/hash 69672, logs in (STATE_STARTED), then quits normally.
Main43967 is absent by09:30:25.409Z; CEF43979/Chromium persist until09:30:41.069Z.
Owner again reports Running in Background and then full exit. This is approximately
the same tail as the baseline. PPD684/685 are real isolated defects but are not
established as this incident's cause. New host samples and exact timeline are in
owner-fixed-01. Stop the watcher after absence; add targeted per-tab diagnostic
logging at cleanup/goodbye/timeout before another controlled repeat. The broad
incident remains open; no closure/push approval or whole-session improvement.

## Targeted state-trace session prepared

Private diagnostic copy is based on b0abdf394e plus four recorded payload-free
trace edits in the original isolated build clone. state-trace/source.json and
instrumented.patch retain every dirty input/hash; this is not a new fix candidate.
Canonical full app rebuild and deep signature/346 ARM64 checks pass. Owner normal
profile is reused without reset; explicit log is state-trace/owner-01/viewer.log.
Workflow starts exact diagnostic PID57035; helper57261 already emits numeric
states/pointers, proving trace environment inheritance. Actual OpenHTJ2K0.27.0
and startup STATE_LOGIN_WAIT are observed. Await owner login before normal Quit.
CLI watcher tool session74381 uses the explicit diagnostic log; no AX calls.

Independent isolated source repair b921dea8aa enforces parent/child shutdown
idempotence and passes extracted-body ASan/UBSan 29 cases / 452 checks, against
63 failures on the previous production bodies. It is not integrated or live
qualified yet. Tests/builds are suspended during this owner state-trace capture.

## Live root cause proved (PPD-687)

Diagnostic owner trace records child 0x13401304740 / wrapper 0x134016ad500:
first shutdown RUNNING→SHUTDOWNREQ, then goodbye at1796031589.066613,
UNLOADING→UNLOADED, plugin-userdata deletion at1589.067259. A second shutdown
arrives at1589.067331 in UNLOADED and regresses9→7. Next cleanup rearms the timer
at1592.780722 while wrapper userdata is null. Timeout1604.784677 follows exactly
12.003955s later. This is live causal state/handler evidence, not inference from
process duration. All processes eventually close. The owner reports no background
label on the directly launched diagnostic app; CLI still records the tail, so
that UI report is not treated as absence of helper lifetime. Ordinary launch-path
retest of the non-diagnostic monotonic fix is next. Original reports are retained.

## Corrected 69675 candidate

Integrated source1ef9e0e83a contains monotonic parent/child shutdown from agent
b921dea8aa. Old actual bodies fail63of452checks; repaired29cases/452checks pass
underASan/UBSan. Fresh selected helper build0, three focused CTests0 (0.22s),
qualified Python267tests/1optional skip0. Complete canonical incremental app build
passes in12steps. The clone is clean at exact1ef; all four private trace edits
are restored before advancing. New app/main/helper contain no trace environment
marker. Main/helper dSYM UUIDs match. Static source/import/OpenHTJ2K/346ARM64/deep
signature gates pass. The initial abbreviated-SHA fetch fails128 and leads to a
base-b0 rebuild; that log is kept as ppd687-build-before-advance.log. Full-SHA
advance is then verified before ppd687-full-build.log and the actual new delivery.

App: `/Users/dekstroza/Alchemy-candidates/issue-23-shutdown-26.4.0.69675-1ef9e0e83a/Alchemy Shutdown Review.app`.
Main SHA256093625416e53aa6b4b03df7a895335934a69f576ab94e4d0d7396b98bccc8674,
UUIDC5E83ADB-5F49-3874-B10D-11B21277FB02. Helper SHA256
534e7c601def18f5a6b2a18fc594e5ea29f51d61d7f37c695dd30d360a527f8b,
UUIDEC1D0A73-3451-3E47-B36C-EF42466C08D8. Metal library remains e8dbb23be140.
DELIVERY.json retains full identities and limits. No private tracing is shipped.

Actual final helper repeated-shutdown control closes its real browser tab in
0.540605s; host exits1.199958s after the synthetic owner, with five recorded
children gone. Two pending shutdown requests and an attempted late post-goodbye
request are sent. The final write can meet an already closed socket; do not claim
that this control alone proves exact late-state coverage. The extracted actual
bodies and live diagnostic trace provide that independent proof. Owner ordinary
launch/login/Quit of this exact69675 remains required; the earlier no-label
observation on a directly launched diagnostic copy is not a successful process
closure result. Keep the ordinary-app watcher separate from that explicit-log run.

New69675 isolated startup reaches STATE_LOGIN_WAIT with actual OpenHTJ2K0.27.0.
Receipt-guarded SIGTERM closes its main and all recorded children using CLI-only
checks; no account login or normal owner Quit is inferred. Full main/helper
symbols, hashes and source/static/protocol checks are in its DELIVERY.json. The
production app/helper binary scan excludes the private trace marker. Existing
69659/69672 and diagnostic apps/evidence remain separately preserved. All builds,
tests and symbol generation finish before the ordinary attended retest.

## Owner-verified result — 2026-11-30

Ordinary69675 mainPID77037/kernel path/hash093625416e53/UUIDC5E83ADB, actual
OpenHTJ2K0.27.0 and STATE_STARTED are verified before owner normal Quit. The owner
reports **Closed promptly**. Main exit is bounded by10:25:34.401130–35.018174Z;
final host77050/group exit is38.967503–39.518457Z. All later polls remain empty,
through10:28:54Z, and the watcher is stopped. No sampler starts in this retest.
Helper-after-main sampled range is3.949329–5.117327s, compared with original
15.580547–16.682214s and failed69672 15.089591–16.235126s. Independent audit agrees.

The erroneous additional12-second wait is removed; normal browser cleanup remains.
This is one owner-accepted normal session, not a repeated controlled benchmark or
all-browser/forced-owner-loss qualification. PPD-653/687 are verified with owner
confirmation. Separate684/685 component proofs are retained without assigning them
this incident's cause or silently expanding owner edge-case acceptance. PPD686's
private workflow history remains. No product release gate is closed by this task.

Exact comparisons, zero-sampling scope and outcome are in owner-fixed-02/result.json.
The candidate's DELIVERY.json records owner acceptance and the successful test.
The GitHub issue remains open while proposed fixes are local; no push/PR/merge/tag,
release, upload or remote issue closure is performed. No further runtime collection
is required. Preserve this source-pinned candidate and explicit owner push boundary.

## Owner publication and integration authorization — 2026-11-30

After the successful69675 normal exit and final local handoff, the owner explicitly
requests pushing this issue branch, closing issue23 and merging into main. This
is approval for the full scoped fix/test/documentation branch; no additional
runtime edge coverage or release/tag/private-capture publication is inferred.
The previous local-only/no-push statements retain their historical checkpoint
scope. GitHub's branch, PR merge and issue state are the execution record.

Remote main is rechecked at09e84e3d4c, still the original base, with no source
conflict or unrelated changes to integrate. Publication-only metadata refresh
changes no runtime/build inputs from owner-tested source1ef9e0e83a. Final branch
scope/private-artifact/production-trace audit finds no code blockers.
