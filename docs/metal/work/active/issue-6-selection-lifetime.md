# Issue #6 — Deferred selection-node reclamation

[GitHub #6](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/6) · PPD-649.
Application source `45cc38fbe0911245e7986fa4294c7bfdf68156bb` includes the
initial adaptation `6ee197107a` of
[Second Life fba3e9b0d04e](https://github.com/secondlife/viewer/commit/fba3e9b0d04e5f57b0df964bd22948d0ef17f5a1)
from integration base `748fd4c0b2` and shared register checkpoint `b61996b812`.

The selection owner moves a detached node to its retirement list using
`std::list::splice`. Cleanup and full destruction drain that list. Removal
drops the active map entry and primary-object association before retirement.
The caller audit included selection-center updates, which can trigger cleanup
inside deselection. The audited paths finish using the node before that
boundary. The automatic cleanup path is covered separately by PPD-651 below.

The ASan/UBSan fixture executes production selection methods and counts
destruction. The integration-base control fails 38 of 56 checks. The candidate
passes all 56, covering repeated removal, reselection, object and last-face
deselection, highlights, normal cleanup, full deletion and destruction. The
actual ARM64 Release selection translation unit compiled. Local receipts are
under `artifacts/metal/issue-6-selection-lifetime`.

Follow-up review reproduced five failures on the first published checkpoint
`cab7fdf4e5`: explicitly removing an already-dead object could leave its
index or primary association behind when `getObject()` cleared the pointer.
Removal now finds the exact index association by node identity if necessary
and clears it before retirement. The single-object manager holds ownership
through deselection and observer updates. The final candidate passed all
73 ASan/UBSan checks and a new ARM64 Release selection-object compile.
The fixture verifies unrelated live and primary entries survive deletion.
Receipts: `dead-retirement-baseline.log`, `dead-retirement-candidate.log`,
and `release-dead-retirement.log`.

## Automatic dead-node cleanup — PPD-651

The review finding is grounded. `getObjectCount()` calls `cleanupNodes()`.
On review head `6cfafbac8a`, cleanup could delete an active dead node after
`getObject()` cleared its object, leaving the object key indexed and a dead
primary still selected. This path predates the deferred-removal fix.

Follow-up source `da572588f9336a47a7c616232560ed5e75a40045` collects invalid
active nodes, removes their exact index entries and clears dead primary state
before reclamation. The index is scanned only when there are invalid nodes.
The removed object keys stay strongly owned until the list and index are
coherent. Explicit removal keeps its existing deferred reclamation boundary.

The same production-method fixture has 4 failures in 91 checks on
`6cfafbac8a` and passes all 91 with ASan and UBSan on the follow-up. It
exercises automatic count and manager cleanup, adjacent dead nodes including
one already cleared by a reader, indexed and unindexed dead primary objects,
surviving live entries and list order, and repeated cleanup. The baseline
asserts key absence without dereferencing stale nodes. The production
`llselectmgr.cpp` object compiles with ARM64 Release flags.

Local receipts are `automatic-cleanup-baseline.log`,
`automatic-cleanup-candidate.log`, `release-automatic-cleanup-qa.log` and
`ctest-automatic-cleanup.log` under
`artifacts/metal/issue-6-selection-lifetime`. The fixture verifies the
selection methods with controlled object stubs. The registered Release CTest
passed on the combined QA snapshot `f0d8df7850`. Live review remains pending.
