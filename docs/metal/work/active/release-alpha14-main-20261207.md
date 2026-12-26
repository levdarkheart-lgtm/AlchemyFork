# Alpha14 — owner-requested GitHub release dispatch

Status: dispatched; not monitored. The owner explicitly requests a GitHub release
and says no need to watch. No build/publication success is claimed.

## Verified preflight and scope

Clean main300db7337d6adcbd8e30084a8f9745d4d467513d contains the accepted HDR
repair/closed92 and preceding accepted maintenance. Exact remote main matches.
Matching CLI actorlevdarkheart-lgtm/connectorID233551245 was verified; no global
auth switch. Latest published release is26.4.0.69797-alpha13; five preceding
release runs are completed, with no pending dispatch. Noalpha14remote tag exists.
Current workflow matches hosted main byte-for-byte, is workflow_dispatch only,
and accepts source_ref/alpha_number/release_tag/channel/publish. UseAlpha14,
Alchemy Native Preview and publish=true, pinned to the metadata commit's fullSHA.
GitHub connector has no dispatch action; use the verified-account GitHub CLI.

PPD727 recurs: source notes still sayAlpha11 and carry obsolete Aurora/status
claims. Register before repair, reuse the stable ID/history, refresh only notes
and maintenance evidence. Preserve actual supported modes/defaults, signing,
OpenHT-only decode and validation limits. No renderer/tool/dependency/workflow
implementation change is selected. Production indra/tools/workflow trees must
match approved300db7337d; no redundant native build or viewer run for this
metadata-only change. Run harness/diff and metadata/source checks, commit/push
notes and derive release revision from the immutable resulting source.

Then perform one manual dispatch with exact source/tag/channel/publish inputs,
verify its created run identity once, and stop without polling job progress or
publication. Raw logs/captures/profiles/credentials remain local. The workflow
itself validates/builds/packages and publishes only its source-pinned assets.

## Dispatch accepted

Metadata commit/source01c991f393bd549c7b466180ad1d10c89161b611 is pushed to
main with exact remote SHA verified. Production indra/tools/workflow trees match
approved300db7337d byte-for-byte; the unchanged harness and diff checks pass.
Git commit count69839 and VIEWER_VERSION26.4.0 produce26.4.0.69839-alpha14.
Noalpha14tag exists at the pre-dispatch check. The original source candidate and
all native qualification limits remain unchanged; no new local build is claimed.

At2026-12-07T22:47:39Z, verified-owner CLI executes one workflow dispatch:
`gh workflow run tag-release.yaml --repo levdarkheart-lgtm/ReziumViewer --ref main -f source_ref=01c991f393bd549c7b466180ad1d10c89161b611 -f alpha_number=14 -f release_tag=26.4.0.69839-alpha14 -f 'channel=Alchemy Native Preview' -F publish=true`
Exit0 returns [run47937808112](https://github.com/levdarkheart-lgtm/ReziumViewer/actions/runs/47937808112).
One immediate run-identity listing is empty during indexing; do not redispatch or
poll. The CLI's accepted dispatch/run URL and exact inputs are retained privately
underartifacts/metal/release-alpha14-20261207/dispatch.json. This verifies dispatch,
not execution completion, package success, tag creation or public publication.
No job/log/artifact/publication monitoring follows, per owner direction. The final
receipt commit is documentation-only; the running release remains pinned to01c991.
