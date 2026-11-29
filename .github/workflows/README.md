# Maintained workflows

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

Repository-level Actions may remain disabled from the port-era budget policy.
Enable only the reviewed workflows after promotion/approval, inspect actual job
results, and then consider branch protection. Do not re-enable the former upstream
scheduled/release workflows on old `main`. No workflow here automatically releases
on push, tag push or a timer. See the transition report for observed hosted runs;
local syntax/test results are not hosted CI success.
