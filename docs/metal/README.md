# Rezium Viewer engineering records

Rezium Viewer uses native Metal on Apple silicon. Start with
[README](../../README.md) and [AGENTS](../../AGENTS.md), then the selected task or
[issue](../ISSUES.md). This directory retains product constraints, qualification
protocols and source-pinned evidence; it is not a standing assignment to implement
the whole port.

Earlier records refer to this fork as Alchemy Metal or identify a particular
Alchemy build channel. Keep those names with their original results. For an
upstream comparison, record the exact revision of Alchemy Viewer separately.

## Current navigation

| Subject | Current home |
| --- | --- |
| Building, testing, architecture | [Build](../../doc/BUILD.md), [tests](../../doc/TESTING.md), [architecture](../../doc/ARCHITECTURE.md) |
| Contribution and review | [CONTRIBUTING](../../CONTRIBUTING.md), [operating model](OPERATING_MODEL.md) |
| Diagnostics and releases | [Diagnostics](../DIAGNOSTICS.md), [releasing](../RELEASING.md) |
| Selected task and observed state | [Maintenance work](../maintenance/WORK.md), [CURRENT](state/CURRENT.md) |
| Current work and acceptance | [Issue index](../ISSUES.md), [PPD register](POST_PORT_DEFECTS.md) |
| Enduring product direction | [PRODUCT](PRODUCT.md), [APPLE_SILICON](APPLE_SILICON.md) |
| Qualification and measurements | [VALIDATION](VALIDATION.md), [PERFORMANCE](PERFORMANCE.md), [INSTRUMENTATION](INSTRUMENTATION.md) |
| Dependencies and provenance | [DEPENDENCIES](DEPENDENCIES.md), [build guide](../../doc/BUILD.md) |
| Historical knowledge | [Archive index](../maintenance/ARCHIVE.md), [asset inventory](../maintenance/INVENTORY.md) |

Read only relevant evidence. Dated plans, research, `REPO_FACTS.md` and archived
ledgers describe their recorded source, not a guarantee about today's selected
implementation. Preserve stable PPD IDs, failed/reverted history and scene-scoped
owner acceptance. Do not infer feature completion or publication approval from tests.

Raw private captures remain outside versioned evidence. Retain sanitized receipts,
identity hashes and provenance references without uploading credentials, account
information or private recordings. Run `python3 tools/metal/validate_harness.py`
after changing shared documentation, register structure or evidence references.
