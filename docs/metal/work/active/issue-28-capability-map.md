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
