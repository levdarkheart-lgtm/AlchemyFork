# Porting knowledge and historical evidence

Use [current architecture](../../doc/ARCHITECTURE.md), [building](../../doc/BUILD.md),
[testing](../../doc/TESTING.md) and [AGENTS](../../AGENTS.md) for new work. The records
below retain engineering knowledge and actual results. Their dated “next action”,
permission, profile, build and task statements apply to the recorded work only.
They do not authorize resuming experiments or publishing new scope.

The preserved pre-transition native baseline is
`7f5668579b31c97e573bf9f12f522954b1da53f5`; the
[transition record](TRANSITION.md) owns milestone tags and source-ref promotion.
[HISTORY_IDENTITIES.json](HISTORY_IDENTITIES.json) enumerates the baseline's
versioned Markdown/CSV/JSON evidence with SHA256 identities. It records original
bytes before current-document replacements, rather than asserting that mutable
current files still have those hashes. Raw private recordings are excluded.

## Superseded entry points

| Historical material | Current replacement |
| --- | --- |
| [Port-era AGENTS](archive/port-agents.md), [whole-port startup directive](archive/port-start-codex.md) | [AGENTS](../../AGENTS.md), selected task/issue |
| [Upstream CLAUDE](archive/upstream-claude.md) | [Canonical policy pointer](../../CLAUDE.md) |
| [Upstream architecture](archive/upstream-architecture.md), [port replacement map](archive/port-architecture.md) | [Current native architecture](../../doc/ARCHITECTURE.md) |
| [Upstream test guide](archive/upstream-testing.md), including Linux/GL sanitizer and fuzz procedures | [Native testing](../../doc/TESTING.md) |
| [Upstream build guide](../archive/upstream-build-20261129.md) | [Native building](../../doc/BUILD.md) |
| [Port operating model](archive/port-operating-model.md) | [Task-scoped operating model](../metal/OPERATING_MODEL.md) |
| [State archive index](../metal/state/archive/INDEX.md) | [Observed CURRENT](../metal/state/CURRENT.md) |
| [Work archive index](../metal/work/archive/INDEX.md), dated `work/active/` investigations | [Maintenance work](WORK.md), [issue index](../ISSUES.md) |

Existing evidence stays in place to preserve PPD/source links. The directory name
`work/active/` reflects its original organization; only the current maintenance
ledger and issue disposition assign active work. Keep retained reports intact
when a later result supersedes them and add a scoped dated correction where needed.

## Find an engineering decision

| Question | Starting evidence and limits |
| --- | --- |
| Resource/generation/completion ownership | [Apple-first architecture audit](../metal/research/apple-first-architecture-audit-2026-11-14.md), [whole-engine integration](../metal/research/apple-first-whole-engine-integration-2026-11-14.md); verify selected owners in current architecture |
| Frame/history transaction and reconstruction | [MetalFX Temporal integration](../metal/research/metalfx-temporal-20261125.md), [native Aurora contract](../metal/research/aurora-native-temporal-20261126.md), [native isolation](../metal/research/temporal-palm-native-isolation-20261126.md) |
| Shader layout/constants and runtime compilation | [Native lighting raster tiles](../metal/research/native-lighting-raster-tiles-20261118.md), Aurora reflection/PPD-614 and runtime dialect/PPD-629 in the [register](../metal/POST_PORT_DEFECTS.md) |
| Accepted water, glass and foliage boundaries | [Water history](../metal/research/temporal-water-history-20261126.md), [glass qualification](../metal/research/aurora-temporal-glass-20261126.md), [retained foliage failures](../metal/research/temporal-foliage-69507-review.md) |
| Decoder selection and CPU interpretation | [OpenHTJ2K profile](../metal/research/openhtj2k-profile-2026-11-12.md), [decoder queue forensics](../metal/research/decoder-queue-wait-forensics-2026-11-12.md); historical OpenHT decoder policy is superseded by Issue157 pnj2k promotion; old worker counts are workload-specific |
| Scheduling and ownership maintenance | [Scheduling source assessment](../metal/research/scheduling-source-assessment-20261121.md), [production maintenance](../metal/research/production-maintenance-20261122.md), selected issue ledgers |
| Build/package source identity | [Native Aurora build receipts](../metal/research/aurora-native-temporal-20261126.md), [water candidate identities](../metal/research/temporal-water-history-20261126.md), release ledgers; current [release guide](../RELEASING.md) owns procedure |
| Performance interpretation | [PPD-567 measurements](../metal/research/ppd567-performance-20261122.md), [coupled pipeline investigation](../metal/research/performance-investigation-20261122.md), [PERFORMANCE](../metal/PERFORMANCE.md) |
| Register acceptance gaps | [Truth audit](../metal/research/register-truth-audit-20261122.md); its 74 missing-proof actions were not 74 newly confirmed source bugs |
| Upstream feature/source lineage | [Upstream landing inventory](../metal/research/upstream-landing-inventory-2026-11-13.md) and `upstream-*-validation-*` reports; adapt through the current upstream-intake skill |

## Unsuccessful and rejected work remains evidence

- [Indexed draw joining](../metal/state/archive/CURRENT-indexed-draw-joining-live-2026-11-10.md)
  passed component checks but was slower in the retained live comparison. The
  rejection is not changed by removing dormant code.
- [Parallel shadow encoding](../metal/state/archive/CURRENT-parallel-shadow-encoding-2026-11-10.md)
  was rejected and the recorded baseline restored; an architectural possibility
  is not evidence of a production gain.
- [Probe address-space variant](../metal/state/archive/CURRENT-probe-address-space-rejection-2026-11-10.md)
  passed parity but was slower on dense work. Its tested source/conditions matter.
- [Seven-wide SH representations](../metal/research/home-producer-sh-qualification-20261117.md)
  had no useful net consumer gain and added producer work; smaller storage did
  not establish lower hardware traffic or FPS.
- [PPD-567](../metal/research/ppd567-performance-20261122.md) removed redundant
  CPU work but retained mixed cadence and adverse Club p95. Home FPS was not fixed.
- [Aurora native-port parity](../metal/research/aurora-native-temporal-20261126.md)
  was exact across the retained fixture population, while area and stop-settling
  quality bounds still failed. Scene-specific later glass/water acceptance does
  not retroactively pass all foliage/quality bounds.
- [Water 69527 and withheld 69530](../metal/research/temporal-water-history-20261126.md)
  retain blinking/receiver-validity failures. Owner-accepted 69531 has its own
  exact identities and scene-specific result; unmeasured GPU cost stays unmeasured.

Private Home diagnostic/replay/capture branches are inventoried in the transition
record and [local tools inventory](LOCAL_TOOLS.md). Branch-only tools are not
capabilities installed in the maintained viewer. Do not copy private recordings or
account data into this archive. Use sanitized provenance and exact source/hash
references when an old record needs an unavailable artifact.

## Additional superseded instructions

- [Port dependency inventory](archive/port-dependencies.md): old OpenJPEG/preset
  advice is superseded by [current dependency policy](../metal/DEPENDENCIES.md).
- [Standing port backlog](archive/port-backlog.md): historical workstream list,
  replaced by selected [maintenance work](WORK.md) and [issues](../ISSUES.md).
- REPO_FACTS and REFERENCES retain explicit historical banners; INSTRUMENTATION
  routes current collection through DIAGNOSTICS and the selected capture skill.

[Private/uncommitted evidence provenance](LOCAL_EVIDENCE.md) retains a sanitized
Home causal disposition and exact report hash; original raw records stay private.
