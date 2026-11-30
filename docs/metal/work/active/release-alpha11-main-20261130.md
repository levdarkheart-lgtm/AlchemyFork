# Owner-requested Alpha11 release from main

On2026-11-30 the owner requests: trigger a release of main on GitHub, then move
to other work. This explicitly authorizes the manual workflow's publish=true;
no extra approval is needed. It requests dispatch, not waiting hours for a hosted
build. Record the actual queued/running run and do not claim publication success
until the workflow completes its own package gates.

## Preflight

Main starts at dc4dd338885ee0c0a04854aaa34ca322387b3f12, clean locally and verified
remotely. Connected GitHub and CLI actors are levdarkheart-lgtm. Latest existing
release/tag is26.4.0.69671-alpha10; choose the next unused alpha11. Complete remote
tag inventory is inspected; no existing tag/release is moved or overwritten.
Channel is the workflow default Alchemy Native Preview. Pin source to the exact
post-preparation main SHA and pass its actual source-derived version/revision.

Read docs/RELEASING.md and tag-release.yaml. Workflow validates immutable source,
version, OpenHTJ2K-only decode, native ARM64 package, imports, signature, ZIP and
checksums before creating/publishing a prerelease. It never advances existing tags.
Hosted packaging does not execute C++/GPU regression suites; local13native suites
and owner69733 acceptance remain at their actual qualified source, not a new
hosted viewer run. No private captures/profile/credentials are included.

The connector can read releases/main but offers no workflow-dispatch action;
its tags URL also returns INVALID_ARGUMENT. Use verified-owner GitHub CLI for
remote tag inspection and one manual dispatch. The tag response parser initially
expected JSON and failed; no mutation occurred. CLI fallback and preflight fix
that read-only tooling limitation; no global auth switch or credential exposure.

Independent review finds PPD727: publish notes still identify Alpha9/build69531.
Refresh this release metadata on main before dispatch, retaining mode/signing/
quality limits. No renderer, tool, dependency or workflow implementation change
is needed. No native rerun is required for a notes/register/state-only update;
run the documentation harness and verify unchanged indra/tools trees.

## Prepared metadata and separate Aurora question

Release notes now identify Alpha11, current accepted fixes, actual experimental
mode/sharpening state, owner/native qualification limits and ad-hoc signing.
PPD727 records the stale-notes defect and repair before dispatch. Only notes,
register/index and maintenance evidence change; indra/tools/workflow trees must
match previously authorized main dc4dd33888 exactly.

Owner separately asks whether Aurora Temporal sharpening is off. Source review
confirms its graph never schedules RCAS, and effective temporal presentation
bypasses separate viewer CAS. Saved sharpness remains unchanged and may apply
in Standard/linear/fallback; selected-mode labels alone do not prove active
reconstruction. No sharpening configuration/code change is requested or made.
