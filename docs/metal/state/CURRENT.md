# Current maintenance state

**Native baseline:** `fa12e198ba992ebfbbf43f8577f51e214c0a61f6`

## Observed baseline

The owner-pushed fa12e198ba is authoritative. This transition integration starts
at that commit and merges the existing maintenance work without changing any
viewer files. The complete indra tree is f2a6e493bdff89fe3d337a53dee0278e386578f5,
byte-identical to pushed fa12 and the owner-tested 69660 application source 9a52b7d209.

All three accepted local repairs are included in fa12: PPD-652 cache crash,
PPD-653 prompt helper exit and PPD-654 authored tile/material overrides, with
their regression fixtures and approved045 CEF behavior. Native acceptance records
are retained verbatim. Earlier transition f1 omitted the local repair chain;
that was an integration error, not a revoked owner acceptance.

## Validation

- Owner confirms 69654 world load, then 69660 “Tiles/glass and exit both fixed”.
- Existing 69660 proof: 15 focused CTests/no skips, actual Metal API/GPU validation,
  cache ASan/UBSan 102/102 and material red/green with three expected control
  failures versus restored 0. These tested viewer files exactly equal fa12.
- Actual helper exits 0.025054/0.023530s versus 10.025249/10.010170s in the old
  control. Chromium host exits 0.825764s; five children are reaped in the next
  bounded 5s check, without claiming that as an exact last-child timestamp.
- Existing 69660 package/source/decoder/346ARM64/checksum/signature and matching
  dSYM proof is preserved. Ad-hoc/no notarization; Gatekeeper rejects 3. It remains
  package source 9a52, not a newly built fa12/transition executable.
- Transition helper PPD-676 supports the launcher's explicit log while retaining
  process/profile/hash/version/open-file gates; 248 Python tests/one optional skip.
  PPD-677 uses CLI-only checks after Quit to avoid accidental app relaunch.
- Final transition checks and publication receipt identify the actual integrated
  commit. No new viewer behavior, scene result or benchmark is invented here.

[Baseline provenance](../../maintenance/baseline.json),
[transition evidence](../../maintenance/TRANSITION.md) and
[repair/test history](../work/active/ppd652-live-parent-crash-20261129.md)
retain exact identities, original failures and owner decisions.

## Next actions

Publish the updated existing transition review branch as previously authorized,
with fa12 as an ancestor and zero viewer/submodule diff from that pushed baseline.
Main, annotated tags, CI settings and release publication remain separate and
unchanged. Keep all earlier milestone tags immutable; preserve fa12 under a new
local annotated milestone. Future work follows the selected issue.

Scoped checks/owner acceptance do not establish whole-product feature parity,
prolonged stability, representative performance, strict no-GL runtime qualification
or independent build/review evidence. The retained
[release gates](../VALIDATION.md) remain open.
