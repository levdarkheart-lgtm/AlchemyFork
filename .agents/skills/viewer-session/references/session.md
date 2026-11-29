# Session and visual gate reference

`tools/metal/viewer_session.py` consolidates the machine-local `alchemy_qa.py`
workflow and LEAP probe. Its identity, typed preset, location and freshness checks
are retained. Repository additions provide isolated profiles, sibling-viewer
refusal, owned closure, a login-screen mode and process-start identity. See
[local tooling provenance](../../../../docs/maintenance/LOCAL_TOOLS.md).

For login-screen work:

```bash
python3 tools/metal/viewer_session.py identity --binary "$APP"
python3 tools/metal/viewer_session.py launch-smoke --binary "$APP" \
  --expected-sha256 "$HASH" --run-dir "$RUN" --dry-run
python3 tools/metal/viewer_session.py launch-smoke --binary "$APP" \
  --expected-sha256 "$HASH" --run-dir "$RUN"
python3 tools/metal/viewer_session.py status --run-dir "$RUN"
```

APP and RUN must be deliberate absolute paths; HASH is the executable SHA256.
Fresh profiles do not contain remembered credentials. No automatic login is
attempted. Observe the exact PID's login screen/window dimensions separately.
`status` proves process identity, not startup completion. `close --run-dir "$RUN"`
is bounded SIGTERM only for the owned process; prefer normal UI Quit when possible.

For a region/settings comparison, create a private JSON configuration based on:

```json
{
  "version": 1,
  "viewers": {
    "reference": {"path": "/absolute/accepted.app"},
    "candidate": {"path": "/absolute/candidate.app"}
  },
  "target": {"slurl": "secondlife://TEST-REGION/128/128/30"},
  "graphics": {
    "preset": "/absolute/graphics.xml",
    "assert_keys": ["RenderFarClip", "RenderMetalMainResolutionMode"]
  },
  "login_mode": "manual",
  "evidence_max_age_seconds": 45
}
```

Replace all paths and region with the intended test inputs; the coordinates are
schema examples, not a required regression location. Optionally pin each viewer's
`sha256`, add `graphics.looks_preset`, and set `leap_python` to an absolute Python
interpreter with `llsd` installed. Use a dedicated venv and keep local config out
of Git. Never put credentials into settings, argv or observation files. Typed
`viewers.<role>.settings` are supported for nonsecret diagnostic controls and
become mandatory live assertions. Conflicting graphics/Looks values block launch.

```bash
python3 tools/metal/viewer_session.py launch --config "$CONFIG" \
  --viewer reference --run-dir "$RUN" --dry-run
python3 tools/metal/viewer_session.py launch --config "$CONFIG" \
  --viewer reference --run-dir "$RUN"
```

`--binary "$APP"` deliberately overrides that role. Reference and candidate must
be distinct explicit builds. Each launch uses a new isolated profile; it does not
copy owner account state. Login/teleport remain attended as required by the task.

The optional LEAP observer queries `LLAgent.getID/getPosition` and live
`LLViewerControl.get` values. It does not expose a region name. Establish the
actual region through a fresh, visually read top-bar screenshot:

```bash
python3 tools/metal/viewer_session.py observe --run-dir "$RUN" \
  --region "$ACTUAL_REGION" --region-screenshot "$PROOF_PNG"
python3 tools/metal/viewer_session.py verify --run-dir "$RUN" \
  --observed "$RUN/observed.json"
python3 tools/metal/viewer_session.py gate --run-dir "$RUN"
```

Alternatively, after independent first-run region verification, pin
`target.global_position` to its actually observed global `[x,y,z]`; future runs
can use bare `observe`. Do not fill in expected coordinates as observations.
Without LEAP, `verify --observed` accepts independently collected JSON with
`source: viewer-runtime` or `ui-inspected`, actual PID, `observed_at_utc`,
`logged_in: true`, `region`, local `position`, global position when configured,
and `graphics` values. UI proof additionally needs `region_proof_path` and its
`region_proof_sha256`. Human inspection is part of the trust boundary.

`verify`/`gate` require fresh runtime observations and unchanged executable,
config, profiles and session settings. Repeat immediately before every capture.
They do not establish effective GPU execution, camera, drawable/window extent,
EEP, image quality or output equality. Missing LEAP compatibility/readiness is a
specific blocker, never permission to treat config XML as runtime evidence.

Every run directory is private and includes intent/failure `attempt.json`, stdout,
logs, isolated profile and (after successful launch) `run.json`. LEAP observations,
location screenshots and logs may contain sensitive session details. Keep raw
files private and retain hashes/reviewed summaries. Normal profiles are unchanged;
if reusing an owner session manually, record and restore every workflow change.
