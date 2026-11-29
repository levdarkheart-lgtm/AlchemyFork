# Issues and known limitations

Start with the selected GitHub issue and its PPD record, rather than reading the
entire chronological register. The [PPD register](metal/POST_PORT_DEFECTS.md) owns
evidence, original failures and owner acceptance; it is retained under its stable
path for compatibility. A closed GitHub issue does not close a related PPD record
or authorize publication.

## Find open work

[open-defects.json](maintenance/open-defects.json) is a generated index of every
unresolved record, including the next concrete proof/action. Regenerate it after
register updates with `python3 tools/metal/issue_index.py`; the harness rejects a
stale index. These are retained proof boundaries, not a count of current proven
viewer bugs. Status `ready_for_owner` means local proof exists and owner acceptance
remains distinct. `deferred` retains the recorded decision.

```sh
python3 tools/metal/issue_index.py --list --search water
python3 tools/metal/issue_index.py --list --status open
python3 tools/metal/validate_harness.py
```

The generated index is the current unresolved snapshot; its states are checked
against the register by the harness.
The full feature/release [qualification](metal/VALIDATION.md) remains separately
scoped; this transition does not turn historic failed measurements into success.

## Tracker reconciliation — observed 2026-11-29

[Read-only tracker snapshot](maintenance/tracker-snapshot.json) contains all 20
issues returned by state-filtered GitHub searches. Final open work is #1 intake
coordination and #14 separate shadow experiment. Issue #20 closed externally
with the approved native CEF integration at045df56bc3.
The following map links the retained per-issue source evidence.

| Tracker | State | PPD records | Evidence/scope |
| --- | --- | --- | --- |
| [#1](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/1) | open | See issue scope | Upstream intake 2026-11-28: autonomous implementation queue and owner-review build |
| [#2](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/2) | closed | PPD-645 | [issue-2-link-trust.md](metal/work/active/issue-2-link-trust.md) |
| [#3](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/3) | closed | PPD-018, PPD-646 | [issue-3-xfer-cache-names.md](metal/work/active/issue-3-xfer-cache-names.md) |
| [#4](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/4) | closed | PPD-647 | [issue-4-chat-template-cache.md](metal/work/active/issue-4-chat-template-cache.md) |
| [#5](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/5) | closed | PPD-648 | [issue-5-world-view-scale.md](metal/work/active/issue-5-world-view-scale.md) |
| [#6](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/6) | closed | PPD-649, PPD-651 | [issue-6-selection-lifetime.md](metal/work/active/issue-6-selection-lifetime.md) |
| [#7](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/7) | closed | PPD-650 | [issue-7-floater-registry.md](metal/work/active/issue-7-floater-registry.md) |
| [#8](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/8) | closed | PPD-643 | [issue-8-viewerasset-region.md](metal/work/active/issue-8-viewerasset-region.md) |
| [#9](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/9) | closed | PPD-637 | [issue-9-gltf-material-retry.md](metal/work/active/issue-9-gltf-material-retry.md) |
| [#10](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/10) | closed | PPD-644 | [issue-10-async-ui-sounds.md](metal/work/active/issue-10-async-ui-sounds.md) |
| [#11](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/11) | closed | PPD-629, PPD-638, PPD-639 | [issue-11-cache-recovery.md](metal/work/active/issue-11-cache-recovery.md) |
| [#12](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/12) | closed | PPD-640, PPD-641 | [issue-12-gltf-overrides.md](metal/work/active/issue-12-gltf-overrides.md) |
| [#13](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/13) | closed | PPD-475, PPD-629, PPD-642 | [issue-13-cache-visibility.md](metal/work/active/issue-13-cache-visibility.md) |
| [#14](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/14) | open | See issue scope | Evaluate upstream shadow-bias and filter corrections in an isolated native-Metal prototype |
| [#15](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/15) | closed | PPD-607, PPD-632 | [issue-15-lens-dirt.md](metal/work/active/issue-15-lens-dirt.md) |
| [#16](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/16) | closed | PPD-633 | [issue-16-dof-resolution.md](metal/work/active/issue-16-dof-resolution.md) |
| [#17](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/17) | closed | PPD-634 | [issue-17-temporal-exposure.md](metal/work/active/issue-17-temporal-exposure.md) |
| [#18](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/18) | closed | PPD-635 | [issue-18-flare-visibility.md](metal/work/active/issue-18-flare-visibility.md) |
| [#19](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/19) | closed | PPD-636 | [issue-19-reconstruction-controls.md](metal/work/active/issue-19-reconstruction-controls.md) |
| [#20](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/20) | closed | PPD-656, PPD-657 | Fix macOS accelerated CEF frame lifetime and browser texture sizing |

## Actionable differences

- #11 is closed for the accepted cache recovery integration. PPD-652 later
  reproduced a world-entry crash and PPD-653 retains a helper-exit report. Their
  local fixes and owner checks belong to another preserved task, outside this
  transition baseline. Link those reports in a focused follow-up rather than
  treating the original closed issue as acceptance of later repairs.
- #12 is closed for integrated glTF overrides. PPD-654's later transport-terminator
  repair is owner-accepted locally and still lacks publication approval. Preserve
  its exact 69619 identity; do not import the unpushed renderer fix here.
- #20 explicitly covers PPD-656/657 and is now integrated at045df56bc3 after owner
  approval. PPD-655 help text is corrected in the same source; accelerated paint
  remains opt-in. Retained component/loopback proof does not establish in-world
  performance or broad owner scene acceptance. The new CEF ledger is linked from
  the register.
- PPD-658 and PPD-659 are transition tooling repairs with local verification in
  [TRANSITION.md](maintenance/TRANSITION.md). They are not viewer rendering fixes.
- Most older PPDs have no GitHub counterpart. Their specific missing proof/actions
  remain searchable in the generated index. Select and triage the relevant ID
  when scheduling maintenance; do not bulk-close or create hundreds of speculative
  tracker bugs from retained qualification gaps.

No GitHub issues were changed, closed or commented on by this transition. The
reconciliation map and focused follow-up scopes are prepared for owner review
with the source branch.

## Initial code-quality maintenance

[Selected inherited-finding triage](maintenance/QUALITY_TRIAGE.md) separates the
9tool findings from confirmed viewer defects. PPD-668 is the source-confirmed
Darwin short-width sysctl conversion issue selected for a future focused task;
its current-M1 symptom is unproved. No rendering/runtime cleanup is bundled here.

PPD-673 separately tracks missing key/width context in the unsupported-sysctl
warning; no real occurrence or startup-cause attribution is established.
