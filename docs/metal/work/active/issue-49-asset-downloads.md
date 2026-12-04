# Issue49 — HTTP403/404 asset delivery

[Issue49](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/49), PPD774.
Base main47937802ee6a1d4c1ee5f79d49afb010a2ccd381. Published findings branch
codex/issue-49-asset-downloads is separate from local source branch
codex/issue-49-local-repair, isolated from paused Issue47 and older worktrees.
Status: doing. Owner authorizes investigation; new code fixes remain local until
owner acceptance. Publish sanitized findings as work proceeds.

## Evidence and question

Accepted69844/source177a normal-profile owner travel logs61material callback
failures/15assets/allHTTP403 and11retry exhaustions;49texture403/two404 completion
warnings. Complete09:41–09:59log5,495,961B/SHA
`d1aee0fdfc5f9da6b2e05f138dea1caba3a6d345808f56dfefaf3f755b00cefd`
is retained privately with request correlation and complete watcher coverage.
The viewer is logged out. No replay of expired capabilities, cache reset, new
capture or broad scene recording is a prerequisite.

Establish whether the failures arise from denied/missing/invalid assets, service
responses, wrong request formation, stale capability ownership or client recovery.
Status codes alone do not prove a client defect, rendering regression or FPS cost.
Do not fix this by hiding warnings or loosening validation.

## Ownership and execution

Root owns canonical metadata/integration and any later shared implementation.
Read-only audits independently trace saved request routes, material/ViewerAsset
contracts, and texture request/negative-cache handling. Original behavior pins
include Alchemy7263c2dc0343e76f42c1f3d2e819787c7f328ad4 and ViewerAsset
841a177141d76abaa178a5c16b2c061497e97650. Reuse accepted PPD637/#9 and
PPD643/#8 lifecycle tests. Any confirmed new defect is registered before repair.

Next: qualify the local PPD775/776 repair and prepare an identifiable review app.
For other failures, establish the requested asset type and producer before a
focused live check; use normal profile, fullscreen and log watch for any new run.
No live recovery, whole-session failure reduction or owner acceptance is claimed.

## Narrow source-confirmed repair candidate — PPD775

Two appearance-service aux bake404s are incorrectly retried through publicCDN
texture_id. CAN_WRITE for server bakes bypasses the intended NOT_WRITE404
bailout, and default-cap region-refresh logic clears an explicit bake URL whose
mLastRegionId was never set. Preserve the URL-backed request's provenance while
retaining default texture capability refresh and existing failure policies.
Actual-source failing controls and focused state-machine tests precede selection.
HTTP semaphore ownership is part of the retry boundary and must be checked;
register any additional confirmed defect before repairing it.

Other findings remain distinct: inherited terrain code intentionally probes both
asset types; known default textures account for18material callback failures.
Direct public-CDN differential GET returns403/AccessDenied for a terrain texture
requested as material,403 for the recorded blank material and one repeated failed
texture, and206 for the correct-type terrain texture control at the SAMEplainHTTP
host/root. This excludes blanketplainHTTP/host failure for these probes; it does
not identify the denial cause or provide logged-success evidence. HTTPS attempts
are URLError/unqualified and no TLS validation is bypassed. Allraw URLs/error
bodies remain private in issue-49-public-cdn-probes-20261204. These probes alone
do not establish a general client routing or retry defect.

## Request classification checkpoint

- Four built-in legacy terrain texture IDs account for18of61material callbacks.
  Terrain dual-type probing and texture-first selection are byte-identical to
  original Alchemy7263. Unknown swatch IDs must still support both types; do not
  treat fallback pixels as an authoritative type declaration. Four further
  callbacks use the transparent-texture constant, but its caller is not proved.
- Blank material is a genuine non-null PBR asset contract in original/current
  code; its four403callbacks are not blanket-exempted. No wrong type/query was
  found in generic glTF/ViewerAsset construction. Existing current-capability
  selection, request generation and5/30/120s retry contracts are retained.
-49publicCDN403texture attempts cover48IDs. Two are proven secondary effects of
  the aux bake404reroute (PPD775); consuming type/owner proof is missing for the
  remaining47attempts/46IDs, which may include additional terrain type probes.
- The two original404URLs are appearance-service aux2/aux3 bake paths, not the
  publicCDN query route. HTTP403/404 is insufficient to identify content absence,
  permission policy or client fault without the request's producer and source.
- All65timeout coroutine URLs match simulator EventPoll start URLs. They are
  not assetCDN timeout evidence; per-request hold duration remains unproved, so
  avoid claiming every timeout was an expected no-event completion.
-34full-response/range notices occur only on successful callbacks, separate from
  the failed texture IDs. Their cached600-byte metadata is not body length and
  they do not establish decode corruption.448ViewerAsset successes are actual
  nonempty HTTP/cache-write completions, but their IDs/authority are not logged.

The official upstream [403recovery proposal6329](https://github.com/secondlife/viewer/pull/6329)
remains open at0626d1b964bfeb377bb7b28e986a0637429108da. It addresses a separate
potential recovery gap; its token-expiry hypothesis is not proved for this
session's public root/query URLs. It is not blindly imported, and no broad403
retry or renderer change is selected. Earlier proposal fixes and remaining
stalled-worker concerns are retained in the private source audit.

Root's fresh doctor/bootstrap pass. Initial default dependency configure starts
rebuilding public packages and is deliberately stopped (143), not called a code
failure. A copy-on-write reuse of the already-qualified public dependency tree
is selected after exact manifest/triplet/status comparison. No old CMake cache
or viewer/application objects are copied; canonical configure/build follow.

## Local implementation and regression proof

Local source243dc58b4dd9870a2dad646bdf8333fae877597c follows test-first0209671c48.
The production diff is seven insertions/two deletions in lltexturefetch.cpp:
exclude explicit SERVER_BAKE/MAP_TILE routes from404/503 capability refresh and
release HTTP admission before each legitimate retry to INIT. DEFAULT and legacy
HOST_BAKE behavior, partial data handling, map404 and terminal403 policies remain.
PPD776 is retained admission during restart, not a proved permanent slot leak.

Both old-source control and fixed actual-source fixture execute75cases.
The final control has72failed assertions/755total:30routing and42semaphore
failures. The fixed candidate has0/728; differing totals follow conditional
continuations on erroneous old INIT paths, not removed cases. ASan/UBSan are on.
Root independently passes75cases/728assertions and the existing fetch-result
contract22cases/244checks. Two independent source reviews accept the bounded
change and extraction. This is component state-machine proof, not a live-service
or FPS result. Author controls/preparation failures remain privately retained.

Fresh canonical configure passes in7.933s using qualified public dependencies.
An initial baseline app build is deliberately stopped (143/85.913s) to integrate
the completed repair before the final source-pinned build; it is not a code
failure. Final243dc58 build is running with six jobs and the viewer closed.
Receipts/logs are under private issue-49-build-qualification-20261204.

## Additional bounded content classification

Exact-path cache checks of48failed texture IDs find one existing543-byte
LLSD/Binary GLTF2.0 wrapper containing a valid glTF2.0 material. The other47
have no current LLDiskCache blob and remain unclassified; absence is not proof
that they are textures. The material's cached image references overlap none of
the48IDs. File birth predates this session and READ refreshes last_write_time;
its modification time is not proof of a new network download. No cache index,
raw IDs, profile data or asset contents are published. Private aggregate receipt
issue-49-cache-type-audit-20261204/cache-type-audit.json SHA
`b97232a6102b85571ad73156d13b40f1dd06323488dde5591bd329b6c79f2c6c`.
This material is separate from both bake reroutes; its consuming owner remains
unjoined, so this is not proof of terrain provenance or complete needed pixels.

No additional repair is justified yet for PPD774. The next evidence boundary is
one concrete genuine-demand failure joined to its producer/required asset type
and effective service route/response reason. Existing failure diagnostics give
worker/cache/retry context but lack this producer join. Do not select general403
retry, cache purge, local blank-material synthesis or warning suppression from
unclassified status codes. This can be a focused check rather than a new broad
scene/profile exercise.
