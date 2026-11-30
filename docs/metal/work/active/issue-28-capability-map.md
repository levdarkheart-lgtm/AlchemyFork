# Issue28 — capability-map reconciliation

- Issue: [#28](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/28).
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
