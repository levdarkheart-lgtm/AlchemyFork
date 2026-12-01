# Issue34 — PPD691 signal-handler ownership

Issue: https://github.com/levdarkheart-lgtm/AlchemyFork/issues/34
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
