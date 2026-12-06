# Issues 75–82 — Focused upstream implementation review

Status: implementation started; local review scope, no owner acceptance or publication.

Owner requests work on issues #75–#82. Parent [#74](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/74) records the source intake and exclusions. Start from fetched origin/main `985b21e751137411656837959a3af9ec63f6c948`, unchanged from the reviewed baseline. The unrelated dirty historical checkout and issue56 findings branch are preserved. PPD-782 is already allocated on that retained branch; this batch uses PPD-783 through PPD-790 without reusing it.

Root integration branch: `codex/issues-75-82-review`, isolated worktree `Alchemy-issues-75-82-review`. Each child has its own main-based branch/worktree. Root exclusively owns this ledger, CURRENT, WORK, central PPD/index and canonical combined build. Voice changes serialize `llimview.cpp` across76/81. Other owned source/test paths are disjoint. No work on issue83, parked43, shadow14 or Apple roadmap57 is implied.

| Issue | Defect | Scope | Initial state |
| --- | --- | --- | --- |
| [#75](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/75) | PPD-783 | WebRTC provisioning failures bypass retry and shutdown transitions | source confirmed; implementation pending |
| [#76](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/76) | PPD-784 | Voice channel replies and session-map changes outlive their owners | source confirmed; implementation pending |
| [#77](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/77) | PPD-785 | Convex-hull Positions decoding lacks an aggregate byte bound | source confirmed; implementation pending |
| [#78](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/78) | PPD-786 | glTF material helper indexes textures and images without upper bounds | source confirmed; implementation pending |
| [#79](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/79) | PPD-787 | Outgoing region kills can remove a still-seated crossing vehicle | source confirmed; implementation pending |
| [#80](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/80) | PPD-788 | Focus-sensitive Inventory queries restore a minimized floater | source confirmed; implementation pending |
| [#81](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/81) | PPD-789 | Rejected conferences can be accepted by the invitation handler | source confirmed; implementation pending |
| [#82](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/82) | PPD-790 | Simulator ping RTT includes local message-processing time | source confirmed; implementation pending |

## Required proof and handoff

Keep exact upstream attribution and adaptation per child. Use existing test frameworks, meaningful old-behavior controls and native checks. Preserve native audio drain/device lifetime, IM policy, inventory/RLVa behavior, sender cache invalidation and accepted material overrides. OpenHTJ2K stays the sole pixel decoder. Root serializes doctor/configure/build/tests/app verification; no agent launches a viewer or mutates a shared build directory. Every authorized later viewer run uses the consistent launcher/profile and continuous actual-log review.

Local candidate preparation is authorized. Owner acceptance remains required before scoped fix publication; main merges and releases remain separately authorized. Build/tests do not establish live voice, vehicle crossing or UI acceptance. Record actual unexecuted live checks rather than inventing participants or scripted success.

