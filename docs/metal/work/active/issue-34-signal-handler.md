# Issue34 — PPD691 signal-handler ownership

Issue: https://github.com/levdarkheart-lgtm/ReziumViewer/issues/34
Branch: codex/issue-34-signal-handler, isolated sibling worktree.
Base: current main88560ae254de6feae9b756490f35ff953f00fa5c.

## Scope and accepted lineage

Owner explicitly accepts issue38 sharpening, clean branch push, main merge and
closure, then requests return to signal691. PR39 merged approved9fea40f743 as
main88560ae254; issue38 is verified closed/completed. Merged indra tree
c0186775378f041ed0f7bbd6ca1c1bb0b1a0c476 exactly equals owner-accepted69723/
sourcec349670b80. Final full-diff cleanup has no added temporary debug/tracing
hooks.14native/267tool(1optional skip)/4translation and bundle gates retained.
Hosted documentation/native PR checks were in progress at authorized merge;
no required checks or repository rulesets were configured, no hosted pass claimed.
Alpha11 remains earlier immutable94b3 source; no new release/tag operation.

Resume691 under existing issue34, preserve311/697/312/610 and unrelated warnings.
Owner authorizes investigation/fix preparation, not publication of a new signal
repair before acceptance. Keep proposed production changes local. No shipping
investigation code or speculative signal suppression. Preserve graceful exit,
crash handling, process launch, media/voice and child ownership/reaping. PPD718
unchecked sigaction failure is source-confirmed and distinct from live691cause.

## Known facts and remaining proof

Current restoreErrorTrap reinstalls default_unix_signal_handler per frame and
warns on a different old function pointer. LLProcess sets SIGPIPE=SIG_IGN for
child pipes; BoostAsio may own SIGCHLD. Prior bounded startup entry traces name
these installers, but do not prove successful returns or displaced actions.
The previous global-return/disposition tracer failed3optimized concurrent
controls and never ran on the viewer; preserve that failure.

Owner69723 log: CEF helper launch and LLProcess detach/destructor immediately
precede one handler warning at23:49:02UTC, before login. This is a strong child
startup correlation, not yet exact SIGPIPE-versus-SIGCHLD attribution.
Private owner-session/signal-correlation.json and immutable health snapshot
retain sequence/source identity. No GPU/crash attribution or harmlessness claim.

## Current preparation

Root owns docs/register/integration, exact app identity and sole live capture.
Independent debugger agent owns only ignored artifacts/metal/issue-34-signal-
handler/debugger controls/helper. Use fixed pre/postcall addresses within the
restoration function, per-thread/callsite pairing, actual signed return checks
and old-action reads only after success. All-stop bounded controller must preserve
unrelated stops and explicit detach. Qualify actual ARM64O0/O3 matching/changed/
failed and concurrent controls before viewer use. No expressions changing policy.
Independent read-only source reviewer checks production ownership and tests.

Owner confirms logged out/closed; CLI sees no viewer/helper processes. Exact
accepted69723 app and matching dSYM may be reused because merged indra is exact;
record binary sourcec349 versus main88560 without relabelling the executable.
Fresh debugger launch will use normal profile, private log and no account/login
arguments. No login or world travel is needed for startup warning attribution.
Build/signature/settings/cache remain unchanged during causal capture.

Setup correction: initial relative worktree path nested under the completed38
worktree. Detected before source edits/viewer launch, moved with git worktree
move to the intended absolute sibling, verified clean88560 branch. The first
read using the expected path failed before correction; no worktree was discarded.

Next: qualify fixed-callsite return capture, run one fresh startup, join exact
success/displaced signal to warning, then implement the narrow demonstrated
ownership repair and actual regression tests. No owner acceptance inferred.

## Qualification failures retained before live capture

Automated fixed-callsite controller source logic looked plausible, but actual
LLDB CLI async-event pilots failed repeated failed-call stops and concurrent
stops, including LLDB crash. Darwin rejects keep-stopped detach. These prototypes
remain unqualified and never control the viewer. Selected smaller method is an
ordinary module-qualified pre-call breakpoint and native thread step-inst-over
this-thread, with read-only helper verifying exact process/thread/BL+4/step stop
and successful return before reading old_action. O0/O3 match/mismatch/failure/
concurrent controls are being qualified; mixed unrelated stops must fail closed.

Permanent actual-body/real-process fixture initially compiles after fixing local
macro syntax and historical-header warning flags; initial failed commands stay.
Its baseline-03normal has17cases/281checks/40failures, Sentry bypass5checks pass.
Root then found its llcommon/Boost link paths point at an unpinned historical
original-root build. PPD730 records that provenance defect before correction;
these consumer results are not authoritative candidate proof. Rerun against
sourcec349 canonical libraries and later the actual registered candidate targets.
The first730register insertion was out of order; harness rejected it. Moved the
intact new record after729 and reran the metadata gate before any live capture.

## Successful live ownership capture before repair

Frozen read-only one_shot helper SHA
bafb0f60b8374a1ab5d0fa592ed59774434dec54368ed29d0dae0c75ba4dfc91 qualifies8/8
actualARM64O0/O3 match/mismatch/failure/concurrent controls,4host safety guards
and actual optimized unrelated-stop rejection, with independent review. Failed
automated and standalone controllers remain unselected. Helper never resumes,
steps, writes inferior memory or detaches. Ordinary CLI performs control.

Actual accepted69723/sourcec349 PID31436 started00:17:52UTC. Module-qualified
SIGPIPEBL+252/return+256 and SIGCHLDBL+428/return+432 are inside the exact
optimized restoreErrorTrap. CLI was explicitly switched synchronous before
capture. All selected pre/post receipts verify process/thread/PC/StopID/step
completion and read old_action only after signed return0. Initial pre-CEF
SIGPIPE restoration matches old/new viewer handler. A separate read-only
signal() entry stop records LLProcess::launch at691 with signum13/handler1.

The next restoration succeeds and displaces actual SIGPIPE SIG_IGN(1),mask0,
flags2 with viewer callback0x10244a004/mask0/SA_SIGINFO0x40. Same invocation's
SIGCHLD restoration succeeds and displaces SIG_DFL(0),mask0,flags0. Thus the
viewer is undoing legitimate child-process policy. CHLD is default here; do not
claim this captured value is Boost's active handler. Both source comparisons
produce changed-handler counts. Earlier normal owner run records the warning
immediately after CEF launch. The debugger-perturbed startup snapshot itself
has no retained generic warning; keep this logging/one-to-one join limit rather
than invent a captured message. Actual runtime policy replacements are proven.

Root inspects qualified true receipts before disabling breakpoints and explicit
normal detach. LLDB exits0; CLI confirms samePID/start/executable still running
with exact private log at LOGIN_WAIT/OpenHTJ2K0.27. No login, settings/cache
reset, signing change, shader alteration or shipping capture hook. All raw
addresses/stacks/CLI transcript and receipt hashes remain private under ignored
artifacts/metal/issue-34-signal-handler/viewer/startup-1. Known-owned PID receives
graceful SIGTERM after capture, before building repair; not owner UI-Quit proof.

PPD730 corrected baseline-04 pins clean canonicalc349 llcommon tree
ace698d732e7eabb34857646cb2f669eee7013f4 (equals main88560), archive SHA
bc95ff88bbec89281edc6205ac5318646fb66b7d5475155171171242b2f6a9b8 and86linked
archive/3Boost header hashes. Actual baseline remains red40/281checks/17cases;
Sentry5checks pass. These replace mixed-source01–03 as process-consumer proof.

Next repair: preserve SIGPIPE/SIGCHLD dispositions in the per-frame restorer;
retain startup, fatal/watchdog/graceful handlers and Sentry bypass. Guard every
sigaction return before old_action access (718), continuing remaining attempts.
New failure reporting is permanent syscall error handling, not investigation
logging. Qualify actual registered targets/canonical build and plain startup.

## Local repair and pre-build checks

Local restoreErrorTrap leaves SIGPIPE/SIGCHLD with child-process owners, removes
the obsolete shader attribution comment, preserves all other existing handlers
and Sentry bypass, and checks each sigaction return before old_act access.
Failed installation reports the actual permanent syscall error and continues
remaining handlers; no counters, trace flags or capture hooks added.
Root green-01 uses corrected pinned candidate dependencies and exact new body
ac04f7f6e12dd1e055f7623d1b75d13af4afc3f84e05a4cc460a10ea8be81fd8:281checks/
17cases normal and5checks/1case Sentry pass under ASan/UBSan. New registered
CMake targets execute the same generated actual body with real LLProcess/Boost.
No actual kernel failure718 is observed; injected-failure assertions qualify guard.

Owned causal viewer closes gracefully after SIGTERM:1main-loop exit/1Goodbye,
CLI main PID absent. Root's extra poll of the already-exited LLDB session failed
as unknown session; it performed no process operation. Native detach receipt and
actual continued PID proof precede the owned shutdown. No world login or UI-Quit
acceptance is claimed for this causal startup. Canonical full build is next.

Independent final source review finds no ownership/cleanup blocker. It suggests
saving errno immediately after a failed sigaction, before logger callsite/stream
work can affect it. Applied this narrow failure-reporting hardening locally;
canonical candidate must include the final body. First19c build/symbol receipts
remain preliminary and are not relabelled as the hardened source.

## Final candidate and owner acceptance

Sourcee56229506d7f24818245ba3553086d71594726bf, display version26.4.0.69730.
Canonical doctor/configure/full optimized Release build all exit0.4affected CTests
pass with0skips: llcommon Python LEAP/process suites and normal/Sentry actual
restoration targets. Final normal281checks/17cases, Sentry5checks/1case pass
ASan/UBSan; actual app compiles-O3/-DNDEBUG without sanitizers. Full commands,
source/exits and native output are private under build-final.19c/69729 remains a
qualified preliminary stage, not relabelled as the final saved-errno source.

Private delivery: /Users/dekstroza/Alchemy-candidates/issue-34-signal-handler-26.4.0.69730-e56229506d.
Exact app Alchemy Signal Handler Review.app, binarySHA256
923db3206f86cfdb727faee374103a0fd4d3f543b13257d92cca8d1faf582892, matchingUUID
7C476A01-458D-31A0-A522-B1C441C692E0. All7bundle/symbol/source/signature commands exit0;346ARM64
files, sole OpenHTJ2K0.27 pixel decoder/runtime and unchanged builtinmetallib
b849a3cb9003d4f325155f7d770899050d4bce4d96b452fbb6027630225d1047 verified.
Ad-hoc hardened signature, not DeveloperID/notarized; no release/tag created.

Plain exact-binary launch PID53979/startTue Dec1 00:34:56 2026 uses ordinary
AlchemyNext profile/no resets or diagnostic environment. It launches CEF, reaches
LOGIN_WAIT and then STATE_STARTED without a workflow login command. Exact
process/executable/hash/private log and OpenHT/M1Max verified. Current immutable
owner-accepted snapshot has0handler-takeover/installation warnings and0ERROR/
FATAL entries. Earlier owner baseline's single warning remains retained. No
all-time absence, full media/voice or UI-Quit qualification is invented.

Owner answers “Yes, looks normal” for this build's startup/usual behavior.
PPD691/718/730 are owner-verified. Standing issue workflow authorizes clean scoped
branch push/PR after this acceptance; a new main merge is not requested. No new
trace helpers, flags, capture files, temporary debugging or abandoned controllers
are in the shipping diff. Only permanent syscall-failure reporting is added,
with reason recorded above. Preserve meaningful actual-owner regressions.
Issue34 remains open for311/697. Public PR/branch identities follow execution;
final evidence commit preserves the accepted e562 indra tree.

## Public branch/PR handoff

Accepted clean branch is pushed: codex/issue-34-signal-handler.
PR40 https://github.com/levdarkheart-lgtm/ReziumViewer/pull/40 opened against
main88560 with initial head0c4d6bbe92d12c2ade5113622c09988a935fd9cf. Final
evidence-only publication receipt preserves accepted e562 indra tree
f59e6d46aa0e77654957b9dd68b1f321f12b58c6. No new signal main merge is authorized
or performed; next boundary is main-merge direction for this concrete PR.
Issue34 stays open for311/697; its timeline distinguishes accepted signal repair
from main publication. Viewer69730/PID53979 remains running after owner normal
behavior confirmation. No debugger/capture process remains. No hosted-CI pass
is claimed or awaited; exact required merge checks will be rechecked at merge.

## Authorized main integration and umbrella closure

Owner explicitly requests PR40 merge and issue closure. This supplies the missing
main-merge authority; no further permission or owner test is needed. Independent
final full-diff review finds clean production code and exact accepted e562 indra
treef59e6d46aa0e77654957b9dd68b1f321f12b58c6. Only bookkeeping changes follow.

Issue34 was an umbrella with unresolved311/697. Before closing it, duplicate
search found no separate open issue for either report. Created actionable open
followups [41](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/41) for311
and [42](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/42) for697 and
related719, retaining original PPD IDs/evidence/limits. These remain open; closing
34 is not a claim that malformed skin inputs or early sound handling are fixed.
No new investigation or code change for those followups is started here.

Verified owner actor levdarkheart-lgtm, no repository rulesets/main protection.
At old80a head documentation CI passed, native CI was queued; final-head status
will be retained separately and pending is not pass. Verify final head/base/
prospective tree immediately before expected-head-guarded merge. Actual public
merge and issue closure are recorded after execution; no release/tag operation.
