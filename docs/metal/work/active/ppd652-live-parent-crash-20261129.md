# Historical repair verification; authoritative baseline nowfa12

The owner has merged/pushed all approved viewer repairs at
`fa12e198ba992ebfbbf43f8577f51e214c0a61f6`. Its viewer tree exactly equals the
69660 source tested below. Current transition work starts fromfa12 and carries
its viewer files unchanged. Original controls, failures and acceptance are retained.

# PPD-652 repeated live-parent cache-tree crash — 2026-11-29

## Report and exact identity

The owner reports the viewer exits and crashes. Two macOS reports record main-
thread SIGABRT at 18:21:21.967Z and 18:21:42.816Z. Both are Alchemy Native Review
26.4.0.69640, executable UUID 05EF56B2-181E-3847-8F93-15EE163F60A1, matching the
preserved 9fae866a9e package/dSYM. The first process had been open about 59 minutes;
the next failed about 16 seconds after launch. The first process age does not
establish world-session duration: both logs show world entry shortly before
the fatal update. An initial progress message overstated this as an observed
ongoing-session failure; log correlation corrects that claim. These are not
69650 crash reports.
The 69650 source retains the same affected code, so changing to that package alone
would not repair this failure.

Both reports identify the actual caller chain:
`processObjectUpdate -> cacheFullUpdate -> decodeBoundingInfo -> addToVOCacheTree`
followed by logging's fatal-error callback and abort. Matching current/rotated
application logs end with `ASSERT (!entry->getGroup())` at llviewerregion.cpp:1579.
The current session explicitly identifies sole pixel decoding as OpenHTJ2K 0.27.0;
OpenJPEG is parsing/encoding support, not an alternative decoder.

This is the same defect as PPD-652, not a new ID. The new stack evidence resolves
the caller gap in its original report. Original failures/repair/owner boundaries
remain recorded. The transition preserved the unapproved local repair separately;
its build and login-screen tests did not reach this world-object update path.

## Retained source and reference contract

Existing narrow repair: e221b57ff2ca3333582b4eea37b1843f953ac2ae, only
`LLViewerRegion::decodeBoundingInfo` in llviewerregion.cpp. Relevant expanded
production-method regression fixture: 1b5b2c9a1facdb7a00a8d4fb9e5963e79f3a8d77.
These are separate from other local CEF/quit/material repairs.

The fork's pre-c49da51275 path rebins parent cache bounds only in its INACTIVE
branch. Original Alchemy a2d4a9eb028e831c89da1ee96021d12342dd1f04 instead routes
an ACTIVE parent through MADE/visible admission and returns before cache rebin.
Its other parent states are not a universal INACTIVE predicate. Current addChild
updates cached parent bounds only while INACTIVE, supporting the narrow repair.
A cache entry can share an octree entry with a live drawable. A non-null group
therefore does not establish object-cache ownership. Only an INACTIVE parent
with IN_VO_TREE may be removed/reinserted in that cache. Child attachment and
visible admission remain under the existing owners. Independent source review
checks this mapping before repair. No graphics backend or unrelated repair is added.

## Available verification / next action

Registration commit 21f80c3dc4 precedes the narrow source and fixture integration
(69aa720f7d and 06c5e29f7d). Candidate source is
`06c5e29f7d3c49fc1e90b723ac4be52afb17b582`. Matching original 69640 dSYM resolves
both crash reports to addToVOCacheTree at 1579 and the optimized caller location
in decodeBoundingInfo at 2968, in the parent-rebin/admission block. The reports do
not directly capture parent flags or group type; the controlled production-method
fixture establishes the invalid render-group route and tests the repair.

| Executed command | Source | Actual result | Private receipt |
| --- | --- | --- | --- |
| `python3 indra/newview/tests/vocache_recovery_contract_test.py --revision f1b77a20b324ba01582ab3d9febd72659801ea4a` | Failing transition control | exit 1; four failures/102 checks including the reported cache-group assertion | `failing-control.log` / `.json` |
| `python3 indra/newview/tests/vocache_recovery_contract_test.py` | Candidate 06c5e29f7d | exit 0; zero failures/102 checks | `repaired-contract.log` / `.json` |
| `python3 tools/metal/validate_harness.py` | Candidate 06c5e29f7d | exit 0; 51 required files | `harness.log` |
| `python3 -m unittest discover -s tools/metal/tests -v` (pinned task venv) | Candidate 06c5e29f7d | exit 0; 245 tests, one optional private-input skip | `python-tools.log` |

Both production-method runs compile with actual clang++ AddressSanitizer and
UndefinedBehaviorSanitizer flags; the repaired run emits no sanitizer failure.
Simulator/transport/drawable boundaries remain controlled stand-ins, not a live
world retest. Source lineage/reference review is independent and read-only.
Build agent exclusively owns the existing fresh public-dependency build tree;
new native build, six focused CTests, verification/package and isolated login-only
smoke are in progress. Owner world retest remains required. Do not reset the owner's cache or
settings. Keep the published transition f1b77a20b3 unchanged for external review.
No push of the repair, main/tag promotion or release publication is authorized.

Raw reports/logs are private under ignored
`artifacts/metal/ppd652-live-parent-crash-20261129`, with names/byte hashes in
retention.json. No raw account/session content is committed.


## Smoke preflight mismatch — PPD-676

The exact69654 app reaches isolated STATE_LOGIN_WAIT with native M1Max Metal
and actual OpenHTJ2K0.27.0. Before GUI binding, the shared preflight exits 1:
launch-smoke intentionally uses RUN/viewer.log, but the preflight hardcodes
PROFILE/logs/Alchemy.log. This is a tooling mismatch, not a candidate crash.
The failure is retained. An explicit selected-log option must preserve actual
PID-open-file ownership, startup self-path marker, profile isolation and expected
channel/version/hash checks. No symlink, bypass or package mutation is used.


## Owner result and complete local-repair audit

The owner confirms that69654 now loads the world, verifying PPD-652 for this
reported entry failure. They also report that the tile repair is missing and
explicitly require prompt background-helper exit in the next candidate.

The complete shipping source delta from7f to owner-accepted69619/b71799cfed has
exactly three repairs: PPD-652(e221b57ff2), PPD-653(f9f09adbb1), and
PPD-654(227abdcb71+b71799cfed). The later local review head17aa80522b adds only
material regressionc8eace08b8 and documentation/acceptance records. No fourth
runtime repair exists in this inspected lineage. The cache fixture1b5b2c9a1f
is already present. Approved045 CEF changes are retained independently; files
must not be replaced wholesale from the older local branch.

The combined candidate must include all three repaired behaviors plus both
regression fixtures. PPD-653/654 were reopened before integration, retaining
prior failures, tests and69619 owner acceptance. The owner's current69654 session
is unowned by this workflow and must remain untouched. No new repair push, main/
tag promotion or release publication is authorized.


## Post-Quit observation correction — PPD-677

The isolated69654 smoke91907 definitely reached login wait and ended through
normal Quit/Goodbye. A later same-app94280 had unknown launch origin; the smoke
queried app accessibility after Quit, which can reopen an exited application.
The original PPD-653 evidence already records such a relaunch. Do not claim
94280 was owner-launched, or infer blanket ordinary-profile non-modification
from the verified isolated91907 run. Candidate receipts retain this correction.
Future cleanup uses CLI process/log checks after Quit, with no app AX/state call
once exit may have happened. This cannot stand in for the real CEF daemon exit
test, whose separate ten-second grace repair remains required.


## Combined source identity and omission check

Clean application/build source is 9a52b7d209a2adae3620a8edf53f79906b3ea6f4.
Its full indra tree is f2a6e493bdff89fe3d337a53dee0278e386578f5. Using a private
Git index, apply the entire 7f→b717 indra delta and c8eace08b8 fixture onto 045.
The expected tree equals this candidate byte-for-byte. This checks every prior
local runtime repair and regression fixture while preserving every approved 045
CEF change; no working-tree file is substituted to create the proof. It is scoped
to the audited owner-tested lineage, not all unreviewed local experiments.
`combined-source-union.json` retains all exact refs, patch hashes and tree identities.

Production integration: PPD-653 original f9f09adbb1→6d95cf847e;
PPD-654 original 227abdcb71→feb47f6527 and b71799cfed→81ffd43f1a;
fixture c8eace08b8→9a52b7d209. Cache source/fixture were already integrated.
A fresh combined ASan/UBSan cache run passes 102/102; 51-file harness and 248 Python
tests/one optional skip pass. Combined native/material/real-helper and package
verification are in progress. The current review build version is 26.4.0.69660;
this is not yet owner visual/shutdown acceptance or push approval.


## Combined validation observed so far

On exact source 9a52b7d209, physical doctor/configure and native build pass
(130 Ninja steps, 132 seconds). All 15 focused CTests pass in 60.89 seconds, with no
source-internal skips reported. Actual Metal API/GPU validation is logged.
Coverage includes cache admission/recovery, material dispatch/primitive/sampling/
publication, Temporal history/glass, selection lifetime, CEF snapshot and shutdown
handshake. Existing shader identities are retained; this is not owner scene or
representative performance acceptance.

The material control uses identical ARM64 Release ASan/UBSan fixture, production
libraries and compiler/link flags, changing only applyOverrideMessage to the
pre-repair 266cdd body. Both compile/link successfully. Control exits 1 with three
framed-update/BLEND-alpha-UV/snapshot failures; restored 9a52 exits 0, preserving
malformed-suffix and embedded-NUL rejection. The green generated TU is byte-
identical to the canonical target. Raw control provenance and source-body hashes
are retained under the combined delivery's material-red-control directory.

Actual packaged 69654 helper baseline control passes with exits 10.025/10.010s.
Candidate IPC/Chromium exit timing and final package/login/normal-Quit checks are
pending; no background-exit success is inferred from handshake fixtures alone.


## Final combined delivery and owner acceptance

Combined69660 source9a52/treef2a6 passes all15focused CTests with no skips,
material control3expected failures versus repaired0, source/import/sole OpenHTJ2K,
346ARM64/signature/checksum and matching dSYM checks. Archive SHA256 is
6ac92ab858c017664935c66ad74e6ecbff4113136db1686cf390e9632abda317;
executable SHA256 isf544f172a4717a09c4c140d08f8bb3f10bffc9511516909a1c9421d638f14efb.
Symbols UUID894BCE84-0B3C-35C9-A56E-010F5D6E77F9 matches the extracted app.
Ad-hoc/hardened runtime is verified; no TeamID/notarization, Gatekeeper rejects3.

Actual shipped-helper active/zero-tab exits are0.025054/0.023530s against old
10.025249/10.010170s. Warm reuse and independent owners pass. Real Chromium
host exits0.825764s; all five recorded children are reaped during the subsequent
bounded5s check, not measured at that exact host timestamp. Login-screen and
normal Quit pass on exact app/decoder identity, with no ERROR/FATAL and no
post-Quit AX/state call. CLI18:52:59 confirms owned12809 and same-app helpers
absent after Goodbye18:52:45Z. Original69654 profile/launch-origin caveats remain.

The owner confirms “Tiles/glass and exit both fixed” on69660, following the
previous successful world entry. PPD-652/653/654 are verified for those reported
symptoms. The owner then explicitly directs carry-forward; combined source is
integrated into the maintenance transition rather than left on a separate repair
branch. Prior explicit review-branch publication permission plus this accepted
carry-forward direction covers updating that same remote branch only. Main,
tags, CI settings and releases are excluded. No full-product qualification claimed.

Durable delivery directory:combined-review-9a52b7d209-20261129 under the owner's
Alchemy-candidates. DELIVERY.json links exact app, archive, source/provenance,
commands, all failure/control receipts, real helper lifecycle and symbols.
Private crash originals remain under ignored artifacts with hashes; no raw
account/session recordings are published. An intermediate CURRENT rewrite failed
its mandatory recovery/invariant checks; those sections were restored and the
same harness passes without weakening validation.
