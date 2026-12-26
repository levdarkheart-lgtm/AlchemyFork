# Issue28 — capability-map reconciliation

- Issue: [#28](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/28).
- Branch codex/issue-28-capability-map, main base7fa2aaf558790bd7a742ee00a28356fa7f87ba05.
- Owner explicitly selects this source-confirmed log finding and requests issue/
  main-based branch before implementation. Root owns llviewerregion.cpp/.h and
  canonical register/state/ledger. Independent agent owns actual-body CPU fixture
  and test-only CMake in its own main-based worktree. One canonical build owner.
- New fix remains local until owner confirmation; standing2026-11-30 workflow
  then authorizes scoped issue update/push/PR. Main merge remains separate.

## Source and retained reproduction

PPD-689 initial log has3duplicate107/106maps, all preserving primary. Primary
stores SimulatorFeatures; debug tracker excludes it, compares only cardinality,
and wholesale larger-map copy can drop it. No live drop/403cause is proved.
Debug setter independently changes ViewerAsset cache before map acceptance, so
map and asset getter can disagree. Shared tracker spans HTTP suspension and each
completion clears it, including its comparison Seed entry. Handle-only duplicate
lookup can accept old-generation data. New Seed clears map but not cache/readiness.

Original1eb44 and upstream develop retain this inherited behavior. History:
cfd35b8b22 filtered then-special comparison caps;9927963ac9 added SH-3895 recovery
from more-complete subsequent grants;3a8b1bf1e4 later stored SimulatorFeatures in
primary without updating the debug domain. None supports treating omitted same-
Seed entries as revocation. A new Seed remains the replacement boundary.

## Chosen implementation contract

Supplement same-Seed grants using actual normalized names/URLs. Update present
changed entries, preserve omitted working grants. ViewerAsset override applies
before comparison; map/cache stay coherent. Stop collecting into shared debug
state; route changes through capability-specific live setters, skip redundant
service resets/requests and repeat readiness notifications.

Bind primary/duplicate HTTP replies to unique owner/Seed epoch and issue sequence.
A reply older than an already accepted reply cannot overwrite it; an older valid
reply may still supply data while a later request is merely pending. Revalidate
world/owner/Seed/order after HTTP and around yielding setter boundaries. First
accepted valid grant owns readiness; later duplicate grants do not re-emit it.
New Seed clears active endpoints/cache/readiness together. Preserve existing
retry and service semantics; no unrelated networking rewrite or renderer change.

## Validation plan

Actual-production-body CPU fixture with realLLSD/LLUUID/Boost signal, controlled
HTTP suspension and service sideeffect counters. Cover changed equal-size keys/
URLs, smaller/larger/unchanged grants, SimulatorFeatures, ViewerAssetoverride,
initial/duplicate ordering, malformed/failure responses, owner replacement,
reseed and callbacks that change owner/Seed. Require meaningful old red/fixed
green and sanitizers, then canonical doctor/build/app verification. Deliver exact
candidate for owner login/travel and logs. Do not infer resolution from tests alone.

## Separate source follow-ups

702: SimulatorFeatures GET and queued global-settings work lack generation binding;
setter dispatch tests do not prove these independent continuation consumers.
703: mesh capability endpoint cache is keyed only by region name, not new grant.
704: URL classification multimap scan exceeds its equal-range; logging-only impact.
708: LLAgent readiness subscriber reuses its region after SimulatorFeatures launch.
710: interest-list POST/DELETE logging reuses its region after yielding HTTP launch.
All are registered before repair, with no live-loss/403attribution. Keep scope
explicit rather than hiding a large ownership rewrite in grant comparison.

## Other active work and lineage

Shadow issue25/PR27 exacthead45a63f2f16 remains CI-gated, with merge explicitly
authorized. A read-only agent monitors it while this issue progresses. This main
base does not yet include that accepted shader fix or local selector693. Preserve
those owner acceptances; integrate approved current main before preparing a review
app so it does not silently regress accepted behavior. Do not import unrelated
experiment implementation into this repair. Ledger25/IDs688–701 are copied as
already allocated bookkeeping, not claimed code in this main-based tree.

Underwater enhancement26 and workflow skill29 are separate. Raw logs/URLs/account
and capture data remain ignored/private. No viewer startup or new recording yet.


## First implementation and controlled production-body results

The working implementation is local in llviewerregion.cpp/.h. Shared debug tracker
and its unused public debug accessors are removed. Primary/duplicate responses use
one local-grant applier with per-owner/Seed epoch and accepted request order;
omissions retain working endpoints. Idempotent setters normalize ViewerAsset,
protect event-poll attachment across constructor yield, and guard ready callbacks.
New Seed resets endpoint/cache/readiness consistently. Added count/sequence logs
contain no capability URLs. Separate702–704consumers remain explicitly unresolved.

Independent private ARM64 ASan/UBSan run reports140checks/19scenarios green against
the actual working method bodies, realLLSD/LLUUID and realBoost signal, using
controlled HTTP/launch/lifetime hooks. Historical7fa has15assertion-failing
scenarios,2genuineASanheap-use-after-free scenarios (705/706),1passing rejected-
context scenario, and1new-helper case unavailable on the historical API rather
than falsely called a behavioral red. Final fixture integration/native build are
not yet run; exact receipts/body hashes are retained by the test agent.

## Resumed work — 2026-11-30

Prior interrupted implementation/test commits are preserved. Current production
checkpoint4b25d2867b adds malformed-value prevalidation and a production signal
combiner that stops readiness subscribers between owner/Seed invalidations.
Independent read-only review finds no in-scope blocker; consumer continuation710
is registered separately. Native build clone remains dedicated to this workflow.
Main96fb319ae0 now contains qualified PR27; locally merge it before building the
review candidate. Resolve documentation conflicts by retaining both histories.
The first merged harness attempt failed the160-line CURRENT limit; the recovery
snapshot is condensed while original history remains in Git/task ledgers.

## Source-pinned resumed qualification

Application/test source: `af6298332977f94596c7e29225e264786fb962e6`.
It includes local4b25 malformed/combiner guards, af629 test extensions and main
`96fb319ae03a5b9d69f3458d8091fa8da9751f9e` via merge569c8261e5.
PR27 native46444774588/docs46444774535 pass and merge96fb preserves exactly the
accepted shader/fixture; no selector693 or underwater26 implementation is imported.
Original main7fa baseline and earlier implementation/test commits remain retained.

Actual-body generated fixture uses production coroutine/setter/helper/combiner
bodies, real LLSD/LLUUID/Boost signals and controlled HTTP/world/service boundaries.
Independent agent's current ASan/UBSan compile/run exits0:310checks/29scenarios.
Pre-reviewc909 controls: malformed primary36/54failed, malformed duplicate63/65,
newer malformed order3/4, inter-slot reseed3/7, replacement1/6 and destruction
ASan heap-use-after-free/SIGABRT. Explicit empty strings and expired/disconnected
slots pass in that control, preserving supported behavior rather than fabricating
red results. This does not execute the independent continuation consumers702/708/
710 or mesh703. Prior original7fa controls and their distinctions remain above.

Private receipts: `/private/tmp/issue28-seed-contract-resumed-20261130/`, including
`green-source.json` exact body hashes, compile command/log, `green-run-macos.log`
and `review-control-summary.json` with each failure. First green run requested
LeakSanitizer and aborts because this host does not support it; corrected run uses
ASan/UBSan with leak detection disabled. No leak-sanitizer coverage is claimed.

Resumed commands in issue worktree:

- `tools/metal/doctor.sh`:0, M1Max/unified64GiB, macOS27.2.1/Xcode26.6; receipt
  `/tmp/alchemy-issue28-doctor-resume.log`.
- `python3 tools/metal/validate_harness.py`:0/51required files after the retained
  CURRENT length failure was corrected. `git diff --check`:0.
- `python3 -m unittest discover -s tools/metal/tests -v`:1,264tests/1skip because
  the host interpreter lacks PyYAML. Existing build venv running the same command
  passes0/267tests/1optional private-input skip. Both logs remain under ignored
  `artifacts/metal/issue-28-tools-{resume,qualified}.log`.

Dedicated incremental build clone:
`/var/folders/ds/8jjw6_7x0kzd98p2w2z16r3w0000gn/T/alchemy-clean-viewer-5c769640f8-re_y7brj/source`.
It is clean/detached at full af629 source; it is not claimed as a fresh build.
Same-source CMake cache/dependencies remain within their original checkout.
`source .venv/bin/activate`; consistent environment:
`AL_METAL_MODE=tests AL_METAL_BUILD_DIR=build-clean-viewer
AL_METAL_CHANNEL='Alchemy Capability Review'`.
`tools/metal/build.sh configure`:0,830registered tests, actual OpenHTJ2K0.27 sole
pixel decoder receipt accepted. `AL_METAL_JOBS=3 tools/metal/build.sh build` is in
progress, with logs under ignored `artifacts/metal/issue-28-resumed/` in that clone.
Full application/CPU test/static package qualification and owner login/travel
remain pending until recorded below. No new runtime or publication occurred.

## URI compatibility correction — PPD-711

Final independent input-type review confirms that LLSD URI is a supported textual
URL scalar: historical asString preserves it and the official capability format
shows URI values. Validator4b25 accepted only strings. Registered711 before the
local14edd correction to accept strings/URIs; other scalar/container types remain
rejected before mutation. No current live server URI usage or incident is claimed.

Testdfadc17047 adds full initial/duplicate URI service and asset-override cases,
with normalized string/URI equivalence and one-shot side-effect assertions.
Current standalone ASan/UBSan compile0/run0 now passes330checks/31scenarios.
Both new URI scenarios fail the prior af629 helper: validation rejects the valid
first response and requests an unscripted retry, causing the fixture's explicit
unexpected-HTTP failure. These are input compatibility controls, not two observed
live login failures. Receipt prefix `uri-{green,control}` under the same private
seed-contract directory retains exact generated body hashes/commands/results.

Final application/test source is `dfadc17047c0d56f7baec333638056f357780dde`.
The ongoing af629 native build remains the earlier source attempt; advance the
clean build clone to this full commit and rebuild before delivery. No later docs-
only commit is to be mislabeled as the embedded application revision.

## Native app and startup qualification in progress

Both canonical builds pass: original af629262steps and final dfadc16steps.
Final CTest newview/seed_capability_grant_contract passes330checks/31scenarios,
0.11s total. Native generated fixture bytes equal the standalone URI green input.
Strict owned-source audit passes3659files/925informational/0blocking/0scan errors;
this remains source policy proof, not foreign-runtime graphics attribution.

Staged app root is
`~/Alchemy-candidates/issue-28-capabilities-26.4.0.69692-dfadc17047/`.
Version26.4.0.69692, binary SHA256
`ef0447478b892562b39aabbef871d95f6a4fa022948fdbc7d1bc9b70fbb49326`.
ARM64/source/import/OpenHTJ2K/archive receipt/license and deep strict signature
checks pass. Ad-hoc/not notarized; Gatekeeper rejects3. The alpha1 verifier input
is only a format label, not a created tag or release. Symbol generation is ongoing.

Owned isolated startup dry-run/launch0 uses its new private profile and explicit
viewer.log. Actual process79187 logs OpenHTJ2K0.27.0 and AppleM1Max native Metal.
Preflight1 refuses a second textual viewer match because dsymutil79174's arguments
contain the viewer path; kernel executable inspection proves it is Xcode's symbol
tool. PPD712 records this separate tooling defect; wait for its normal completion
and rerun the unchanged gate before UI binding. No account login, travel, UI
observation or closure is claimed yet. Owner scene acceptance remains pending.

## Final local candidate — ready for owner, 2026-11-30

Exact source `dfadc17047c0d56f7baec333638056f357780dde`, version26.4.0.69692,
app `~/Alchemy-candidates/issue-28-capabilities-26.4.0.69692-dfadc17047/Alchemy Capability Review.app`.
Executable hash ef0447478b892562b39aabbef871d95f6a4fa022948fdbc7d1bc9b70fbb49326;
UUID E6C3F5B2-814F-3E39-A486-2806E1269B91 equals generated dSYM. Builtin metallib
b849a3cb9003d4f325155f7d770899050d4bce4d96b452fbb6027630225d1047 exactly equals
accepted issue25 artifact. `DELIVERY.json`, commands.json and complete static,
identity/symbol/gatekeeper/startup/closure receipts are in that private candidate
root. This is a staged local app, not an uploaded release/package or fresh build.

Final canonical configure/build/CTest all exit0, final330checks/31scenarios;
native-generated fixture SHA2567f536ce71b83e0ae0671a208b3893a713566e4d602fe7dd7dc76ca01739cafdd
matches standalone sanitized input. verify_app0 checks346ARM64 components;
verify_release0 proves embedded full source/import/decoder receipt/license;
codesign verify/deep/strict0 and ad-hoc identity0; spctl3/not notarized retained.
dsymutil0, binary/dSYM dwarfdump0 match. Exact argument lists and exit statuses
are retained in commands.json. Documentation-only branch commits do not change
the embedded dfadc application source. No additional GPU suites were rerun for
this non-rendering repair; qualified merged PR27 proof remains separate.

After dsymutil completion, unchanged cua_preflight exits0 with exact79187/
26.4.0.69692/hash/private-profile/log proof. CUA binds the exact staged app and
visually observes its empty-account login screen. No login, travel or settings
change occurs. Command-Q is sent but the12-second CLI check still finds the main
and6CEF processes; this is an attempted keyboard action, not proof that the app
accepted normal Quit or a diagnosed shutdown regression. No post-Quit AX call is
made. The session helper validates receipt ownership and bounded SIGTERM close
exits0; final CLI census proves all7candidate processes absent. Both closure
receipts retain this distinction. Ordinary owner Quit remains unqualified here.
No account/profile/capture data are published; the isolated profile is retained.

PPD689/705/706/707/709/711 are ready_for_owner, not closed. Separate702–704/708/
710/712 remain actionable. Owner next step: use this exact candidate for normal
login, travel between regions/return, asset loading and ordinary exit. New fix
and all commits remain local; no issue update, push, PR, tag or merge is performed
for issue28. Original root checkout and unrelated worktrees are preserved.

## Owner test failure — PPD-713, 2026-11-30

Owner opens exact69692/dfadc; PID79942/start18:41:53 uses the ordinary profile's
open Alchemy.log. Runtime binary hash matches ef0447478b89. At18:42:38 and18:43:07
authentication succeeds and WORLD_INIT begins. Each attempt emits5Malformed Seed
capability value messages, never accepts a grant, and fails capability acquisition
at18:42:41/18:43:10. Screenshot18:42:49 confirms generic connection alert. This is
a failed candidate login, so no travel/return qualification has occurred.

Private snapshot/provenance under candidate root `owner-login-20261130/` preserves
raw logs; public notes omit URLs/account/region identifiers. New PPD713 precedes
repair;689 owner verification is failed. Source rules out world-registration
order: addRegion returns before setSeedCapability; whole-map type validation is
actually reached. Exact rejected key/type remains unknown in current logging.
Correction will normalize mixed response maps to usable URL entries, preserving
omitted/malformed working endpoints rather than coercing empty URLs or rejecting
all valid capabilities. Non-map/error/failed HTTP and invalid-only replies remain
rejected, with focused ordering/readiness tests. No owner process is touched.

## Mixed-map correction qualification

Source432461b934 filters nontext entries as omissions while preserving valid URL
entries; all-invalid nonempty responses still fail before accepted-order mutation.
Empty responses retain original readiness semantics. b07628ee7f adds only counts/
content-type diagnostics for invalid-only responses. Unsupported accepted entries
log static requested names (unknown names become unrequested) and numeric types;
no capability values or arbitrary keys are logged. Independent source review finds
no blocker in this contract. Exact live offending type remains pending the retry.

Separate PPD714 retains adapter wire-shape provenance: HttpCoroLLSDHandler wraps
successful non-map bodies under content. Direct post-adapter fixture shapes do not
prove every malformed wire body is rejected. No adapter fix or wire-level success
is claimed by this bounded correction.

## Replacement candidate prepared for owner retry

Final replacement app source `0854c745a60a4f0daf111c9b2e280214ac5725ba`, version
26.4.0.69697, staged separately under
`~/Alchemy-candidates/issue-28-capabilities-26.4.0.69697-0854c745a6/`.
Same-source doctor/configure/full incremental16step build and registered native
CTest pass0. Actual-body sanitized test708checks/35scenarios includes mixed
primary/no retry, all9unsupported value types across each special/cache endpoint,
invalid-only retry/order preservation, newer mixed ordering and empty readiness.
Failed dfadc mixed controls remain under private
`/private/tmp/issue28-mixed-grant-tests-20261130/`: mixed primary unexpected retry,
mixed duplicate126/324failed and mixed-newer3/5failed; invalid-only and empty
preservation controls pass as intended. Final source/body hashes and compile/run
commands retain b076 production bodies used by native0854 candidate.

Staged app ARM64/source/import/OpenHTJ2K receipt/license/strict ad-hoc signature
checks pass0; Gatekeeper3 remains expected/not notarized. Generated native fixture
bytes equal the final standalone708check input. Candidate DELIVERY.json and
commands.json own full artifact identities; symbol generation is in progress.
Owner is asked to quit failed69692 and open exact69697 for login/away/home. A
bounded read-only private watcher waits for the exact new binary path/hash,
then reads only that PID's open log, emitting selected capability/startup/teleport
markers with opaque local region labels. No automatic login, settings changes,
viewer termination, network replays or performance trace is used. Owner retry
and actual offending entry name/type remain pending;713 is not closed.

## Replacement owner login succeeds — 2026-11-30

Exact runtimePID91841/source0854 opens ordinary log; authentication/world init
follow. At18:52:07 sequence1 accepts112supplied/111usable/1nonURL/110ordinary
active entries. The omitted item is unrequested and LLSDtype9/map; its arbitrary
key/value is not logged. This directly confirms mixed-map input behind713;
failed69692 rejected the whole response. At18:52:15 STATE_STARTED is observed.
No capability value, private region handle or account data is published here.
Away/home travel and owner acceptance remain pending at this checkpoint.

Private watcher initially exits1 due positional/keyword kind collision at the
first seed marker (PPD715). Initial full raw snapshot precedes the exception;
a direct read and post-error snapshot confirm application success. Original
watcher/events are preserved, request_kind is corrected and the complete log is
replayed. Reduced timing must not be mistaken for actual event time; raw log
stamps remain authoritative. No viewer code or owner session is touched.

## Owner-confirmed local result — 2026-11-30

Owner confirms “Yes, back Home and loading normally” on exact69697/source0854.
RuntimePID91841/hash3cc9fa8849fe05518586f98b61a5e006308d4afc06c9933ebf6f27482b31b92c
and its ordinary-profile open log are joined to the staged app. Actual OpenHTJ2K
0.27.0/M1Max Metal are logged. Final private snapshot1484987bytes SHA256
b274a6ade0d294c90ddcc2ef99ce899ad2e68c4b1429510c39c2af937c2230bb retains the
completed test window. No account data, URLs or raw region handles enter this note.

Observed login STATE_STARTED18:52:15. Three explicit teleport starts at18:53:16,
18:54:06 and18:54:23 finish18:53:19/18:54:09/18:54:24; initial login movement is a
separate18:52:08 finish. The earlier two-teleport checkpoint preceded the final
additional travel. Owner confirms their Home arrival and normal loading. Across
9opaque region labels:16requests,13accepted grants,13omitted unrequested type9/
map entries,0seed validation/HTTP/retry failures. Three unaccepted requests are
older overlapped initial requests; no completion/discard marker exists, so do not
claim all three were observed stale-reply rejections.

Four supplemental sequence2 replies are accepted after an accepted sequence1:
one main-region pair stays active110, three neighbor pairs stay active106.
Other sequence2 replies precede recorded initial acceptance. This actually
exercises repeated grant reconciliation and a valid older reply while a newer
request is pending. Count domains differ: active ordinary map includes Seed and
excludes two special services; usable counts textual entries including unchanged
setters. Stable counts do not directly prove every key/URL/cache value or service
restart count. Those properties remain supported by actual-body708checks/source.
No asset403cause, all-feature acceptance or FPS gain is claimed.

The corrected private reducer's request/accept/omission counts exactly match the
retained raw snapshot, and failed source/events remain preserved (715). Read-only
watcher is deliberately stopped after confirmation, exit143/SIGTERM; only its own
Python PID is targeted. Owner viewer91841 remains running and untouched. No normal
Quit acceptance is added; no more login/travel collection is required for this
reported incident. Separate component/continuation proofs retain their own limits.

All replacement static/bundle checks and symbol generation finish0. UUID
219A883C-94A9-3CC0-A49D-A623E71AC759 matches dSYM; libraryb849a3cb9003 retains the
accepted shadow shader. DELIVERY.json merges final owner/runtime and symbol
results after the independent symbol task completes. Verify-only alpha1 label
created no tag. PPD689 and713 are verified with owner confirmation;709 is aligned
to the corrected input contract and retains focused source-review scope. Other
registered follow-ups remain separate, not blockers to this accepted incident.
All issue28 work remains local pending explicit push approval; no GitHub comment,
push, PR, main merge, release or private-evidence upload is performed.

## Publication and merge authorization — 2026-11-30

Owner reports logout and viewer closed. Independent CLI census of the exact69697
bundle confirms0candidate processes. The owner explicitly approves issue28 branch
push, merge to main and issue closure; subsequent steering says not to wait for CI
and then handle issue29. This is an explicit exception to waiting for hosted CI for
these merges; pending jobs are not passed. Current main96fb is unchanged, branch
protection endpoint reports unprotected and applied branch rules are empty. No
permission/protection/settings changes are made.

Final independent scope/privacy review finds viewer tree byte-identical to owner-
tested0854 and no private capture/account files. It discovers CI omission716:
new seed executable is registered but selected native build/CTest omit it. Fix is
limited to native-pr compile targets/CPU regex and existing workflow-selection
unit coverage. Old workflow fails the new assertion; fixed267tests/1optional skip,
actionlint1.7.12 and51file harness pass. It changes no viewer behavior or accepted
application identity. Exact local logs retain both states. Publication/main merge
will use the reviewed final head with expected-head guard; required remote checks
are not bypassed and release/tag publication remains unauthorized.

## Remote publication completed

Approved branch4eed560a79a0002fb7b38ca53401daf3bb67af80 is pushed normally.
PR30 merges with expected-head guard as
`693c4f490dd6c755eaae5ea1b927a2a464370a17`; issue28 auto-closes completed at
19:03:45Z. Actual merge tree3ff8f1bc3df5defe192d6980f41ec618ae3aafa5 equals reviewed
head/prospective local merge. Viewer tree remains byte-identical to owner0854.
Main base96fb was unchanged at merge. Owner directs not to await hosted CI; pending
checks are not counted as passed. Main has no branch protection/applied rules;
no protection/admin permission is altered. No force push, release, private capture
or credential upload. Follow-up29 integrates this exact main and records the
publication/owner-closed runtime state without rewriting accepted viewer source.
