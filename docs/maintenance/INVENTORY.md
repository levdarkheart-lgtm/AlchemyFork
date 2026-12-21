# Knowledge and tooling inventory

Audited for the maintenance transition on 2026-11-29 from native baseline
`7f5668579b31c97e573bf9f12f522954b1da53f5`. This is a routing inventory;
[TRANSITION](TRANSITION.md) records worktrees, accepted identities and actual
verification. [LOCAL_TOOLS](LOCAL_TOOLS.md) inventories project-related helpers
and skills observed on this Mac without committing private raw contents.

| Assets inspected | Intended home/classification | Disposition |
| --- | --- | --- |
| README, CONTRIBUTING, root AGENTS/CLAUDE | Current documentation | Fork/platform/download/task/review entry points; CLAUDE points to AGENTS |
| `doc/BUILD.md`, `doc/TESTING.md`, `doc/ARCHITECTURE.md` | Current documentation | Reused as canonical guides; old platform/rendering descriptions archived |
| `docs/RELEASING.md`, `DIAGNOSTICS.md`, `QUALITY.md`, `ISSUES.md` | Current documentation | Release, operational evidence, analysis and compact issue navigation |
| `docs/metal/PRODUCT.md`, `APPLE_SILICON.md`, `VALIDATION.md`, `PERFORMANCE.md`, `INSTRUMENTATION.md`, `DEPENDENCIES.md` | Retained constraints/protocols | Enduring invariants/qualification remain; dated observations require current-source verification |
| `docs/metal/POST_PORT_DEFECTS.md` | Current acceptance/evidence register | Stable PPDs, original evidence, owner decisions and failed/reverted histories retained |
| `docs/metal/state/CURRENT.md`, `docs/maintenance/WORK.md` | Current state/task ledger | Compact observations and task-scoped next work; no whole-port startup assignment |
| `docs/metal/work/active/metal-port.md`, `START_CODEX.md`, `ARCHITECTURE.md` | Superseded entry points | Pointers to maintained replacements and preserved history |
| `docs/metal/research/`, `work/active/` dated ledgers, `work/archive/`, `state/archive/` | Historical evidence | Indexed in [ARCHIVE](ARCHIVE.md), preserved in place; old next-actions are not new instructions |
| `docs/metal/REPO_FACTS.md`, `REFERENCES.md`, `decisions/` | Historical source map/decision provenance | Useful leads; canonical current architecture and live source determine behavior |
| Feature matrix, scenarios, release invariant JSON | Retained qualification assets | Preserve unknowns and open gates; runtime/owner proof remains distinct from source checks |
| Existing continuity, metal-port, original-reference, gpu-validation skills | Reusable skills | Scoped to maintenance task triggers, current canonical guides and actual tool dependencies |
| Viewer-session, diagnostics, capture, visual review, build/package, upstream intake procedures | Reusable skills/scripts | Shared under `.agents/skills/`; deterministic behavior belongs under `tools/metal/` |
| `tools/metal/build.sh`, `build_pnj2k.sh`, doctor, app/release verification | Reusable scripts | Canonical native PNJ2K build/provenance path; public pinned dependency bootstrap shared with CI; OpenHTJ2K helper retained for tests/benchmarks only |
| `tools/metal/quiet_capture.py`, `capture.sh`, settings, diagnostic/trace/perf helpers | Reusable scripts with bounded claims | CLI contracts determine capability; `capture.sh` tool listing is not recording proof |
| Texture decode and Aurora evaluation/native tools, media fixtures | Reusable focused tooling + historical evidence | Preserve lineage, synthetic fixtures and exact quality limits; do not infer normal-frame behavior from component timing |
| `tools/metal/validate_harness.py`, `tools/metal/tests/` | Maintained validation | Current structure/references/commands plus retained evidence/PPD integrity |
| CMake presets/generator, vcpkg manifest/registry/triplets | Current configuration | Native canonical preset maintained; dependency source pins/provenance and generator ownership retained |
| Manual release workflow | Current CI | Explicit source/version/channel and package-only validation separate from publication |
| Harness/workflow lint + native/quality CI | Current CI | Report actual jobs/coverage; hardware and owner acceptance remain separate |
| Uncalled upstream setup-build/python-tools actions | Superseded material | Replaced native setup; original definitions remain in Git history |
| `.github` issue/PR templates | Current contribution instructions | Fork destinations, source identity and scoped validation; no blanket all-tests claim |
| `.pre-commit-config.yaml`, `.clang-format`, `.editorconfig`, `.gersemirc` | Reusable style/source checks | Retain existing checks; raw-GL guard remains meaningful, not a runtime proof |
| `doc/testplans/`, Lightbox/external editor docs | Feature-specific reference documentation | Retained; use current feature source/presets and relevant issue before following dated UI steps |
| `scripts/` upstream migration/packaging helpers, `doc/VCPKG-R2.md` | Mixed reusable/historical tooling | Trace live consumers first; private R2 acceleration is optional, not a clean-clone prerequisite |
| `vcpkg/` submodule's own AGENTS/CLAUDE/CI/docs | Third-party dependency instructions | Apply only inside that dependency; do not imply product Windows/Linux/GL support |
| Personal launchers/settings, Instruments templates, recordings, credentials | Private local assets | Inventory provenance only; generalize proven helpers, preserve originals and account data privately |

## Instruction/configuration audit

At the accepted tracked source, root AGENTS.md and CLAUDE.md are the project agent
entry points; the shared `.agents/skills/` contain the scoped procedures. No tracked
repository `.codex/` machine configuration exists. Personal Codex configuration,
provider connections, GUI/window state and credentials stay outside the repository.
The generated/checked-out dependency tree can carry its own instructions.

The transition does not remove renderer behavior, revive a disabled experiment,
renumber PPDs or convert owner-review gaps to success. Known unresolved work is
[linked from ISSUES](../ISSUES.md). Historical content that retains a private path,
old PID or preset is provenance; current skills must discover current inputs.

## Specific decisions still required

| Item | Concrete decision/evidence needed |
| --- | --- |
| Remote promotion and tags | Owner reviews exact candidate/tag targets and approves the history-preserving operation in TRANSITION |
| Publication | Owner explicitly selects release source/version/channel and publication behavior |
| Login-dependent visual/feature acceptance | Owner-attended relevant scenes; fixtures/login smoke alone do not supply it |
| Quality dashboard | External SonarQube Cloud organization/project/token setup as documented in QUALITY; local analysis remains usable |
| Private evidence unavailable to new contributor | Owner supplies a sanitized receipt or explicitly authorizes access to the needed artifact; do not infer its content |

[ARCHIVE](ARCHIVE.md) indexes preserved engineering decisions, rejected approaches
and original evidence identities. [LOCAL_TOOLS](LOCAL_TOOLS.md) supplies the concrete
Mac asset inventory and which generalized procedures were actually exercised.

Late active-instruction audit (PPD-671) found the retained DEPENDENCIES JPEG2000
claim/bare preset and BACKLOG standing mission contradicted maintained policy.
Original bodies remain indexed in the archive; active files now route to the
canonical public bootstrap, current sole production decoder policy and selected
task. REPO_FACTS/REFERENCES are explicitly historical and INSTRUMENTATION points to current
bounded collection. No hardware contract or failed research conclusion is removed.

The previously untracked Home causal report is retained privately with a
[sanitized disposition and report identity](LOCAL_EVIDENCE.md), so useful failed/
negative conclusions remain discoverable without committing account-specific data.
