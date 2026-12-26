# Issue #7 — Floater registration lifetime

[GitHub #7](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/7) · PPD-650.
Application source `7258507fca3aaf07980802f577f36cd0cea499d5` adapts
[Second Life 02edbb4a55a5](https://github.com/secondlife/viewer/commit/02edbb4a55a5c7e29dc2461ba52a840f1c7d90b6)
from integration `748fd4c0b2` and shared defect checkpoint `b61996b812`.

Explicit teardown and destruction unregister the precise pointer using
existing registry group and list lookup. Repeated removal is harmless. Keyed
lookup, intentional keyed destruction and the established LLMortician
deletion boundary are preserved. IM sessions can update their key when a
new session ID arrives. Registered instance names still identify the list.

The production LLUI floater suite passed 50 assertions in seven cases after
rebuilding and linking the actual ARM64 Release floater and registry objects.
The integration-base control fails four assertions in the three added
lifecycle cases. Tests exercise shared and changed keys, an actual deferred
deletion followed by replacement, intentional keyed destruction, normal
lookup and absent registrations. Local receipts are under
`artifacts/metal/issue-7-floater-registry`.
