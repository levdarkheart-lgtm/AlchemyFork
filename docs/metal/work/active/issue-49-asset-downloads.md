# Issue49 — HTTP403/404 asset delivery

[Issue49](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/49), PPD774.
Base main47937802ee6a1d4c1ee5f79d49afb010a2ccd381; branch
codex/issue-49-asset-downloads, isolated from paused Issue47 and older worktrees.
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

Next: combine the audits into the earliest demonstrated failing boundary. If the
saved log lacks decisive response details, specify the missing fact before a
focused live check; use normal profile, fullscreen and log watch for any new run.
No code repair, build, client-cause proof or owner acceptance is claimed yet.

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
bodies remain private in issue-49-public-cdn-probes-20261204. No new code yet.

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
