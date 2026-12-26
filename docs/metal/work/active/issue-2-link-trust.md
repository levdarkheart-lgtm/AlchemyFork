# Issue #2 — Official-host and notification trust

[GitHub #2](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/2) · PPD-645.
Integration base `748fd4c0b2` and shared defect checkpoint `b61996b812`.
Application source `e3af0940e4243893d115c164dcc31f77de2d1873`.

- [Second Life f382906653e2](https://github.com/secondlife/viewer/commit/f382906653e2e4f126d8939ddd3428808b125216)
  maps to the existing `ALRegex` test of the parsed host. Domain labels use
  literal dots, the host end is anchored and ASCII host matching is
  case-insensitive. SDL already performs the required scheme-prefix check.
- [Second Life 4beff889286c0](https://github.com/secondlife/viewer/commit/4beff889286c05b4b05f12fefeb4d189f2c0fc03)
  maps to the standalone active agent handler and a shared toast trust decision.
  Trusted viewer actions retain the dispatcher route. Script-authored messages
  inherit trust only from an object in the current avatar's attachment hierarchy.
  The normal notification panel and both script-textbox widgets set the trust
  flag before they format content. `LoadWebPage` text stays untrusted.

The controlled fixture passed 54 checks against the Release URI parser,
regex and LLSD libraries. It exercises the production browser selection,
agent policy, dispatcher and toast classification with controlled inputs.
The fixture statically checks the three widget bindings and their ordering.
Its action handler records calls in memory. All five changed viewer
translation units passed ARM64 Release compilation checks. Local receipts
are under `artifacts/metal/issue-2-link-trust`. Live UI review is pending.
