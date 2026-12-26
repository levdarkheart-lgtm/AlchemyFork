# Rezium Viewer issues and known limitations

Report problems in [ReziumViewer](https://github.com/levdarkheart-lgtm/ReziumViewer/issues).
Include the build shown in **Help → About Rezium Viewer** and follow the
[reporting guide](../CONTRIBUTING.md#report-a-problem). Older entries use
the names of the builds that were actually tested.

- [Issue164 — PPD815 cache bounds repair](metal/work/active/issue-164-cache-bounds.md): merged/pushed via [PR165](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/165)/92075282a0; local/main synchronized and guard verified in origin/main. PPD815 closed per owner instruction after exact old crash/128corrective checks/native70271 qualification. No fresh owner live test or new release claimed.

- [Issue161 — six upstream correctness repairs](metal/work/active/issue-161-upstream-six.md): merged via [PR162](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/162)/8af53cf14c after owner authorization. Qualified70264/code inputs unchanged; [Alpha28 run50926548227](https://github.com/levdarkheart-lgtm/ReziumViewer/actions/runs/50926548227) is in progress from immutable8af53cf14c/publish=true. PPD865–870 retain live-feature limits.

- [Issue157 — PNJ production promotion and cache follow-up](metal/work/active/issue-157-scene-revisit.md): owner authorizes requiredPNJ, main/push/release. Cleaned source build/11focused native tests and310tooling tests(1skip) pass; app/source/PNJ/notice/SDK/signature gates pass; guarded publication pending. Home decode-call wall45.7% lower/wait82.8% lower; no resolved whole-load improvement, decoded-image backlog remains. PPD864 stays open/unfixed.

- [Issue155 — group/conference IM translation](metal/work/active/issue-155-group-im-translation.md): local70220/source62dbd6af1c extends per-chat controls and promotion continuity; six focused native/CPU and app gates pass, real conversation acceptance pending; PPD862/863 ready for owner.

- [Issue153 — all Spatial interpolation scales](metal/work/active/issue-153-spatial-interpolation.md): owner-accepted70210; [PR154](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/154) records main promotion. Qualified50/67/75 support preserves effective-mode, fallback and history guards; experimental/defaultOFF.

- [Issue67 supported-mode controls](metal/work/active/issue-67-supported-interpolation.md): native-resolution freeze repair, Advanced Graphics checkbox disabled when unsupported, safe presentation transitions. Includes owner-directed issue145 SSR production cleanup; local qualification pending.

- [Issue67 — SDK27 release compatibility investigation](metal/work/active/issue-67-sdk27-investigation.md): local release/CI Xcode27.2 pin and packaged SDK>=27 gate; runtime26.0 retained. Same-code SDK27.2 control proves generated presentation; growing callback deficit and net benefit remain open. No hosted build/publication yet.

- [Issue145 — default-off four-ray SSR review](metal/work/active/issue-145-ssr-grain.md): local70187/sourceb74ec01698 is open with the reference path active. Four focused and four existing API/GPU checks, CPU/tooling/app gates pass; owner floor/pan/stop review pending. Preserve accepted PPD628; no in-world gain or publication claim.
- [Issue146 — Destinations zoom state](metal/work/active/issue-146-media-zoom.md): queued/recreated browser zoom repair is included in local70187. Optimized/sanitizer23-check controls and canonical CPU test pass; owner hover-flicker verification pending.
- [Issue142 — production CPU preparation and performance defaults](metal/work/active/issue-142-shadow-preparation.md): owner accepts70173 and authorizes merge/push/release, five optimized defaults ON and removal of their Rendering controls. Temporary admission operands/stream removed; reference guards and existing diagnostics retained. Cleaned70176/1163fae49b passes canonical build/29focused CPU/API+GPU/app/default/menu/preset and tooling checks; earlier full840 baseline limits retained. Owner authorizes scoped main/release promotion; no precise FPS claim.
- [Issue141 — accepted70157 performance stack](metal/work/active/issue-141-club-cpu.md): owner completes quick test and explicitly approves main merge/push/release. Application/tools exactly665b390812;21focused/API+GPU/app gates pass, full838 retains12baseline failures/1skip. Later CPU preparation remains local under [Issue142](metal/work/active/issue-142-shadow-preparation.md).
- [Issue139 — shadow CPU review](metal/work/active/issue-139-shadow-cpu.md): local Step A resource bookkeeping and full suite first, then opt-in per-view CPU observations/defaultOFF overlap build; no Step C or code publication.
- [Issue137 — certified direct probe walk](metal/work/active/issue-137-probe-direct-walk.md): local default-OFF review build70122 passes canonical build, CPU and focused Metal API/GPU/render/cache checks; autonomous Home OFF/ON/OFF shows about15% sampled presentedFPS gain and5.25–6.06ms less lighting work. Actual activation and matching camera/settings are verified; broad visual/mode checks remain limited. Owner now explicitly authorizes scoped PR/main merge and push, retaining defaultOFF.
- [Issue133 — automatic bounded AO blur](metal/work/active/issue-133-ao-blur.md): owner accepted exact-output stage improvement and authorized removal of the toggle, main merge and GitHub push; final production build/app/affected GPU checks passed; merged through PR135/eb06d3a985; issue133 closed.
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

## Issues75–82 — owner accepted

The owner accepts candidate69811 and authorizes scoped push/PR/default-main
merge. [Batch ledger](metal/work/active/issues-75-82-review.md) retains exact
source, checks, coverage limits and publication authority. Linked #75–82 issues
and their PR record the resulting main SHA. Separate issue83, parked43, renderer
research and unresolved content delivery remain outside this acceptance.

## Session complete; issue 43 parked open — 2026-12-01

The owner accepts the implemented [issue 26](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/26)
underwater reconstruction feature and non-Temporal 69783 scene rendering. The
owner explicitly authorizes pushing the existing issue branch, merging its source
and closing issue 26 as implemented. [PR 44](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/44)
merged approved head f3a13e4b1c into main 857d8541a28981b6954991fa6da2e1a0bad8b75f.
Issue 26 is closed/completed at 19:27:30 UTC. The pushed issue branch is retained.
Hosted CI was queued/in progress at merge; no protected-branch rules or required
gates applied, and no hosted CI pass is claimed. The [issue 26 ledger](metal/work/active/issue-26-underwater-temporal.md)
retains the source-pinned tests, owner decision and previous failed attempts.

[Issue 43](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/43) remains open
as parked backlog for PPD-733 waterline artifacts and underwater Temporal/Aurora
flicker. PPD-733 is deferred; no automatic resumption or owner action is pending. Its [short follow-up ledger](metal/work/active/issue-43-underwater-temporal-flicker.md)
retains actual evidence and reference-only proof criteria. The owner will return
explicitly if work is wanted. PPD-731/732/734/735/736 are owner-dismissed without a
fix claim, retaining the existing corrected M1 fixture proof and preserving
failed owner history. PPD-737 is narrowly verified and unchanged. Publishing
the implementation does not claim that residual flicker is repaired or establish
measured quality or performance improvements.

The owner declares this session complete, discards Xcode Insights and earlier
tooling follow-ups, and leaves CI to run automatically without agent monitoring.
No new issue, fix, investigation or future task is assigned. Implementation and
publication receipts are already in main 2521868948c34ceeabc6aee32a29540ba9f5ecf0
through PRs 44/45; do not remerge. Other repository issues remain untouched.

## Owner-verified shutdown repair — 2026-11-30

[#23](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/23) records the
background-running recurrence on macOS27.2.1. PPD-653/687 are verified on local
Shutdown Review69675/source1ef9e0e83a: owner confirms prompt normal close, with
all recorded processes absent. A duplicate shutdown was reviving an unloaded
tab and restarting a12-second timeout. [Task evidence](metal/work/active/issue-23-viewer-background-exit.md)
retains failed69672, the live trace and remaining normal4–5second cleanup.

Owner explicitly authorizes issue-branch publication, issue23 closure and merge
into main on2026-11-30. The GitHub PR/issue timeline records execution; runtime
source and acceptance remain pinned to the candidate above.
PPD-684/685 retain separate component-proof/review limits; PPD-686 preserves the
private classifier correction. The dated tracker snapshot below is historical.

## Tracker reconciliation — observed 2026-11-29

[Read-only tracker snapshot](maintenance/tracker-snapshot.json) contains all 20
issues returned by state-filtered GitHub searches. Final open work is #1 intake
coordination and #14 separate shadow experiment. Issue #20 closed externally
with the approved native CEF integration at045df56bc3.
The following map links the retained per-issue source evidence.

| Tracker | State | PPD records | Evidence/scope |
| --- | --- | --- | --- |
| [#1](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/1) | open | See issue scope | Upstream intake 2026-11-28: autonomous implementation queue and owner-review build |
| [#2](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/2) | closed | PPD-645 | [issue-2-link-trust.md](metal/work/active/issue-2-link-trust.md) |
| [#3](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/3) | closed | PPD-018, PPD-646 | [issue-3-xfer-cache-names.md](metal/work/active/issue-3-xfer-cache-names.md) |
| [#4](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/4) | closed | PPD-647 | [issue-4-chat-template-cache.md](metal/work/active/issue-4-chat-template-cache.md) |
| [#5](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/5) | closed | PPD-648 | [issue-5-world-view-scale.md](metal/work/active/issue-5-world-view-scale.md) |
| [#6](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/6) | closed | PPD-649, PPD-651 | [issue-6-selection-lifetime.md](metal/work/active/issue-6-selection-lifetime.md) |
| [#7](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/7) | closed | PPD-650 | [issue-7-floater-registry.md](metal/work/active/issue-7-floater-registry.md) |
| [#8](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/8) | closed | PPD-643 | [issue-8-viewerasset-region.md](metal/work/active/issue-8-viewerasset-region.md) |
| [#9](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/9) | closed | PPD-637 | [issue-9-gltf-material-retry.md](metal/work/active/issue-9-gltf-material-retry.md) |
| [#10](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/10) | closed | PPD-644 | [issue-10-async-ui-sounds.md](metal/work/active/issue-10-async-ui-sounds.md) |
| [#11](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/11) | closed | PPD-629, PPD-638, PPD-639, PPD-652, PPD-653 | [issue-11-cache-recovery.md](metal/work/active/issue-11-cache-recovery.md) |
| [#12](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/12) | closed | PPD-640, PPD-641, PPD-654 | [issue-12-gltf-overrides.md](metal/work/active/issue-12-gltf-overrides.md) |
| [#13](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/13) | closed | PPD-475, PPD-629, PPD-642 | [issue-13-cache-visibility.md](metal/work/active/issue-13-cache-visibility.md) |
| [#14](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/14) | open | See issue scope | Evaluate upstream shadow-bias and filter corrections in an isolated native-Metal prototype |
| [#15](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/15) | closed | PPD-607, PPD-632 | [issue-15-lens-dirt.md](metal/work/active/issue-15-lens-dirt.md) |
| [#16](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/16) | closed | PPD-633 | [issue-16-dof-resolution.md](metal/work/active/issue-16-dof-resolution.md) |
| [#17](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/17) | closed | PPD-634 | [issue-17-temporal-exposure.md](metal/work/active/issue-17-temporal-exposure.md) |
| [#18](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/18) | closed | PPD-635 | [issue-18-flare-visibility.md](metal/work/active/issue-18-flare-visibility.md) |
| [#19](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/19) | closed | PPD-636 | [issue-19-reconstruction-controls.md](metal/work/active/issue-19-reconstruction-controls.md) |
| [#20](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/20) | closed | PPD-656, PPD-657 | Fix macOS accelerated CEF frame lifetime and browser texture sizing |

## Actionable differences

- #11 is closed. PPD-652's world-entry cache guard and PPD-653's prompt
  media-helper shutdown are verified, owner-accepted and included in the pushed
  authoritative baseline [`fa12e198ba`](https://github.com/levdarkheart-lgtm/ReziumViewer/commit/fa12e198ba992ebfbbf43f8577f51e214c0a61f6).
  The owner confirmed world entry on 69654 and prompt exit on combined 69660.
  Preserve the [cache/helper history](metal/work/active/issue-11-cache-recovery.md)
  and [combined-candidate evidence](metal/work/active/ppd652-live-parent-crash-20261129.md)
  with their original source and package identities.
- #12 is closed. PPD-654's transport-terminator repair preserves authored tile
  scale and glass blending; it is verified, owner-accepted and included in the
  same pushed `fa12e198ba` baseline. The owner confirmed the floor and fence on
  69619 and again on combined 69660. Retain the [material repair history](metal/work/active/issue-12-gltf-overrides.md)
  and its distinct 69619 identity alongside the combined-candidate evidence.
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
