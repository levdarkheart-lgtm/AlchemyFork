# Issue #9 glTF material asset recovery

[GitHub #9](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/9) and
PPD-637 track the port from Alchemy
`7263c2dc0343e76f42c1f3d2e819787c7f328ad4` onto the Metal branch at
`8e3e70619cf3215def7c2f658ce09e39550482a6`.
Review branch `codex/issue-9-gltf-material-retry`.

The original fetch callback reports success even when worker decoding returns
false. The material list only fetches on insertion. Upstream retries a failed
asset after 5, 30 and 120 seconds while it has consumers. This port retains
the fork's owned decode handoff, main-thread material mutation and
`notifyRenderDataChanged()` route. Once validated, current-request recovery
will wake the waiting face and preview owners. The existing native
previous-pose/material equality remains the rendering contract.
