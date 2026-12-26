# Contributing to Rezium Viewer

The `ReziumViewer` repository contains Rezium Viewer, an independent Second Life
viewer derived from open-source Alchemy. We support native Metal rendering on
Apple silicon Macs. Start with
[building](doc/BUILD.md), [testing](doc/TESTING.md) and [architecture](doc/ARCHITECTURE.md).
The [issue index](docs/ISSUES.md) links current work and retained PPD records.

## Report a problem

Report [Rezium Viewer issues](https://github.com/levdarkheart-lgtm/ReziumViewer/issues).
Find the exact build in **Help → About Rezium Viewer**. Include that version,
source revision if known, Apple chip, macOS version, effective rendering mode,
expected and actual behavior, and the shortest steps that reproduce the problem.
Include sanitized logs or images when they answer the question; follow
[diagnostics](docs/DIAGNOSTICS.md) to avoid exposing account, region or session data.
Link an existing PPD ID when relevant. A report may be useful even when its cause
or upstream origin is unknown.

Rezium Viewer and upstream Alchemy are independent of Linden Lab.
A confirmed inherited issue can also be reported to the [Linden Lab tracker](https://feedback.secondlife.com/bug-reports)
or [upstream Alchemy](https://github.com/AlchemyViewer/Alchemy/issues), with its
source lineage and comparison evidence. Reporting here does not require first
installing an unrelated viewer or disclosing private session information.

## Prepare a change

Use a focused branch from `main`, the maintained native viewer base. Clone with
the command in [BUILD](doc/BUILD.md), then record/select the reviewed source SHA.
The public `codex/maintenance-transition-20261129` branch remains a historical
reference; the [transition record](docs/maintenance/TRANSITION.md) preserves source
history.
Preserve others' work and use independent worktrees for disjoint changes. Coordinate
shared rendering files and avoid simultaneous builds in one build directory.

Keep existing style and supported behavior. Do not bundle a broad formatting or
modernization pass with a fix. Format changed CMake with the repository's gersemi
configuration. Retain meaningful tests and dependency/license notices. Use the
[upstream-intake skill](.agents/skills/upstream-intake/SKILL.md) for inherited changes.

For a newly discovered defect, append a stable PPD record before repair; preserve
the original symptom, source reference, failures and owner acceptance history.
Distinguish confirmed causes from hypotheses. Do not close an unresolved item
because documentation, compilation or a fixture passes.

## Validate and review

Choose checks according to [doc/TESTING.md](doc/TESTING.md), then record exact commands,
exit status, source identity and limitations. Use [code quality](docs/QUALITY.md)
for selected analysis; renderer validation remains separate. A visual change needs
appropriate displayed-output evidence. Label owner review separately from fixtures.
Unrelated hardware tests may be unavailable; state the missing proof explicitly.

A PR description should explain the concrete problem and resulting behavior, link
issues/PPDs, and list relevant validation and remaining acceptance. Avoid claims
that all tests or all scenes passed when only focused checks ran.

Proposed fixes remain local until the owner tests, agrees they work and explicitly
approves pushing. No build/test outcome grants push, default-branch merge or release
permission. Keep review packages source-pinned; follow [releasing](docs/RELEASING.md)
for the separate explicit publication operation. Never publish credentials or raw
private captures. Upstream acknowledgements and [LGPL licensing](LICENSE) remain.
