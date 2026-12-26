# Rezium Viewer workflows

The current native workflow source is this directory. See
[release and CI instructions](../../docs/RELEASING.md) and
[the build guide](../../doc/BUILD.md).

- `metal-harness.yml`: manual or pull-request documentation/tooling checks on Ubuntu.
- `native-pr.yml`: manual or source-changing PR native ARM64 compilation, selected
  CPU tests and selected C++ analysis. Metal compilation is included; GPU execution
  and owner visual/performance acceptance are separate.
- `lint-workflows.yaml`: manual or workflow-changing PR actionlint.
- `tag-release.yaml`: manual only; package review artifacts by default, publication
  only with an explicit `publish=true` input and owner authorization.

Shared native prerequisite lists and `tools/metal/build.sh` keep local and CI
configuration aligned. The unused upstream cross-platform/private-registry setup
composites were retired during the transition and remain in Git history before
this change. They are not a supported way to build this fork.

The owner-approved main promotion makes `main` the maintained native base.
Maintained documentation/tooling, actionlint and native PR jobs are active and
qualified in [PR21](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/21).
The manual package workflow defaults to `main`, while an exact reviewed SHA
remains the package qualification input. Artifact-only run46308174280 succeeded
with `publish=false`; tags and releases still require explicit publication approval.

PR filters cover main, the native reference branch and `codex/maintenance-*`
review branches. The native path filter includes the exact root `vcpkg` gitlink,
and ordinary CPU tests exclude manual and `combined_pending` suites. Native
LLVM provisioning must match the committed exact analyzer baseline before build/
scan work; it does not auto-refresh that baseline. See
[QUALITY](../../docs/QUALITY.md) for the limited analysis scope.

Initial disabled/unregistered workflow observations remain historical evidence in
[REVIEW_CORRECTIONS](../../docs/maintenance/REVIEW_CORRECTIONS.md). Former upstream
scheduled/release definitions stay retired; no maintained workflow automatically
releases on push, tag or timer. Branch-protection changes require their own owner
approval and must use actual check behavior, including native path filtering.
