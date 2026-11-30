# Issue 23 — viewer remains in background after exit

- State: doing; candidate ready for attended owner retest.
- Tracker: https://github.com/levdarkheart-lgtm/AlchemyFork/issues/23
- Defects: PPD-653 recurrence; PPD-684/685 source repairs; PPD-686 diagnostic label.
- Base: main `09e84e3d4cf7363d5903145bdf47ed96b5b69c81`.
- Runtime source: `b0abdf394e459512004e6436d0c03deeb50891a0`.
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

Independent source and evidence reviews find no blocking issue. These repairs
are local; owner acceptance for the original full-session incident remains open.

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

## Candidate identity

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

## Exact next action

Start the corrected private watcher at
`artifacts/metal/issue-23-shutdown-20261130/owner-fixed-01/watch_shutdown.py`, then
have the owner open the exact candidate above. Before requesting normal Quit,
confirm its PID/start/path/hash, open normal log and actual decoder. Record all
child lifetimes through absence. If a tail persists, identify its actual pending
tab/lifecycle; component improvement alone cannot close PPD-653. Owner acceptance
and explicit push approval remain pending.
