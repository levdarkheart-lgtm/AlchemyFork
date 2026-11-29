# Issue #6 — Deferred selection-node reclamation

[GitHub #6](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/6) · PPD-649.
Application source `45cc38fbe0911245e7986fa4294c7bfdf68156bb` includes the
initial adaptation `6ee197107a` of
[Second Life fba3e9b0d04e](https://github.com/secondlife/viewer/commit/fba3e9b0d04e5f57b0df964bd22948d0ef17f5a1)
from integration base `748fd4c0b2` and shared register checkpoint `b61996b812`.

The selection owner moves a detached node to its retirement list using
`std::list::splice`. Cleanup and full destruction drain that list. Removal
drops the active map entry and primary-object association before retirement.
The caller audit included selection-center updates, which can trigger cleanup
inside deselection. The audited paths finish using the node before that
boundary. PPD-651 tracks the separate dead-object cleanup fallback.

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
