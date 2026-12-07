# Owner transition/environment log audit — candidate69821

Read-only audit requested after owner location changes and sunset/regional/
sunrise testing. Source49810d07fd34c35152374feac76fad7a25fc840f, exact executable
SHA256e5941ce6df1b31b64e4933a53e864df68644d5fa81065f319e0c0d7c8aed1fc0.
Active normal-profile run20261207T094415Z/PID12618 uses the established wrapper;
its log watcher12619 was attached from startup. No viewer, environment, graphics,
profile or renderer changes were made for this audit. No camera/pose/population
study or new GPU recording. Viewer remains under the owner's control.

## Fixed cutoff and healthy paths

Snapshot through2026-12-07T09:56:42Z contains14,611lines/4,723,299bytes,
The exact digest is retained in private renderer-audit.json.12,502INFO/388WARNING,0ERROR/FATAL. This is
an active-session cutoff, not a shutdown or final-session qualification.
148main-admission samples retain failed0/canceled0;294scheduler samples have no
failed submissions. Main shadow capture failure count is0. HDR stays active
with75%Spatial; a logged SDR→HDR switch succeeds with output epoch changes.
All128display exactness-withheld INFO rows are outside main-display ownership,
not proof of a failed main exposure/tonemap path. No new command/device,
allocation/upload failure or HDR-format error is observed. No final shutdown
UI-rejection or archive-save result is available while the viewer runs.

Source-cache estimated peak is1,302,861,630bytes against3,478,924,288budget;
last estimate1,226,762,786. These are source-cache estimates, not physical RSS.
The old source-budget-pressure problem is not reproduced by those samples.
Private stderr has known PNG/HUD duplicate-metric/AppKit-menu warnings and no
observed Metal command failure; normal launch does not arm Metal validation.

## Follow-ups

1. **PPD805: probe terrain-shadow capture drops complete views for missing
   geometry.** Three probe shadow captures are recorded failed, first reported
   at09:51:03; cumulative count stays3 through cutoff. Detailed preflight says
   missing_buffer=3, map1/directional1; all preceding face/patch/surface/region
   pointers exist. Source pipeline.cpp14912 and
   pipeline_shadow_terrain_preflight_native.inl return missing_buffer, mark the
   capture incomplete and clear its earlier batches. This is CPU capture
   incompleteness, not an observed GPU error or failed main frame. Original
   1eb44bbd1bdc76d0100c75699bad1fb337e8cb45 terrain renderShadow→drawLoop→
   LLFace::renderIndexed skips only a null-buffer face. Investigate that
   readiness handling with focused actual-body tests; do not weaken height,
   vertex-publication or other invalid-input guards. Visible impact and HDR/
   environment causality remain unproved. Related historical PPD125/241 are
   retained; the shadow-specific null-buffer path is newly isolated here.
2. **PPD774/#49: content delivery remains unresolved.**39texture HTTP warning
   rows comprise37HTTP403 and2HTTP404; callbacks exclude map-tile warnings.
  72generic material-failure rows and9exhausted-retry rows across8distinct
   material assets remain. The material callback's generic-1 status alone does
   not identify an HTTP cause. Recurring IDs privately overlap the earlier
   Home run. These row counts overlap layers/retries and are not distinct
   downloads or a matched rate comparison. Trace one recurring material and
   one non-map403/404 route before selecting a client repair; no HDR attribution.
3. **Poll responses/timeouts need context.**3malformed poll responses violate
   the expected map/events-array/id structure.73policy timeout warnings and
  73separate known-poll endpoint INFO reports do not establish benign expiry,
   duration, one-to-one pairing or recovery. No forced-disconnect warning by
   cutoff. Keep this lead distinct from renderer errors.

Two mirror-radiance warming warnings at09:44:34/09:45:42 prove temporarily
unadvertised publication attempts; later recovery is not explicitly logged.
They precede the newly recorded terrain-shadow failure and are not attributed
to it. No media/bridge warning recurs by cutoff. The startup duration-stat
warning follows a fresh per-run log path and does not establish a prior crash;
LeapCommand notation falls back to its valid scalar launcher string.

Private owner-audit/renderer-audit.json, fixed byte snapshots and refreshed
owner-network-audit.json/.md retain cutoffs, caller evidence and source hashes.
No raw destinations, capabilities, credentials or asset identities are copied.
No code repair, build, push or merge is performed. Next renderer follow-up is
PPD805; asset and poll leads remain separately actionable using saved evidence.
