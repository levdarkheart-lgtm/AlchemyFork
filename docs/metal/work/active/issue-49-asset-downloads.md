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
