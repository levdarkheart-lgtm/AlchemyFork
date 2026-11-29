---
name: original-viewer-reference
description: Trace original or upstream Alchemy behavior for inherited semantics, upstream parity questions and specific upstream adaptations. Ordinary native renderer, history and resource fixes use the accepted native implementation and current contracts as their baseline.
---

# Original Viewer Reference

Treat the accepted native viewer and its current contracts as the maintenance
baseline. Use this skill when the task asks about inherited semantics, parity
with upstream or adaptation of a specific upstream change. Consult the original
viewer for that question, never as a backend to retain.

Ordinary native renderer, frame/history and resource-lifetime fixes start from
the accepted native implementation, its ownership contracts and focused native
regression evidence. They do not require an original-viewer investigation merely
because they touch rendering. Existing owner-specified reference comparisons and
product qualification gates still apply. Use `metal-port` for implementation and
`gpu-validation` or `visual-regression` when the selected task needs them.

## Mandatory pre-fix gate

Record the reported regression or discovered defect in
`docs/metal/POST_PORT_DEFECTS.md`, or update its existing PPD ID, before a fix.
Keep source proof separate from attribution to an owner-reported incident.
Preserve failed retests and reverts; close only under the register's evidence
and owner-confirmation rules.

For an inherited-semantics, parity or upstream-adaptation task, identify and
inspect the source path and revision that define the question before editing its
adaptation. Pin a specific upstream change and its before/after contract for
intake; use the fork revision before backend removal when tracing historical GL
semantics. Find the lineage with `git log -S`, `git log -G`, `git blame` and
`git show <revision>:<path>`. Discover the actual upstream/default ref and use it
when it is the applicable source of truth. When the question needs an upstream visual/settings
comparison, observe the exact original executable under the same account-independent
location, window, graphics preset and environmental state when practical.

Trace enough of the call graph to understand:

- who owns and updates the state or resource;
- ordering, lifetime, synchronization and reset behavior;
- completeness, fallback, warm-up and failure semantics;
- shader math, color space, alpha, depth and texture expectations;
- which visible result or failure the original contract produces.

Record a concise mapping before implementation: the reference revision/path,
the original invariant, the Metal ownership boundary, API-semantic differences,
and the inherited behavior that must remain unchanged. For that upstream question,
do not infer the original contract only from current native code.

If the mechanism is native-only, record that no original equivalent applies and
use the accepted native producer/consumer contracts. Trace a neighboring original
boundary only when it helps answer the inherited-semantics question; do not invent
an upstream requirement for a new native mechanism.

## Implement the behavior, not OpenGL

Preserve the inherited feature and lifecycle semantics relevant to the selected
adaptation with direct Metal resources and synchronization. Do not copy API
mechanics that are not valid in Metal, and never reintroduce GL, a translation layer, or an in-product
fallback. Reject a workaround that merely hides the symptom by changing probe
selection, pass ordering, presentation ownership, quality behavior or failure
policy. If a deliberate semantic change is necessary, state it explicitly and
tie it to a product requirement or user decision.

Use observed evidence to distinguish the earliest incorrect producer from a
downstream symptom. Add narrowly scoped diagnostics when the original and Metal
paths diverge but the failing invariant is not yet observable.

## Validate and hand off

Build and test the native change. Compare against the original when establishing
upstream parity or validating the selected adaptation; otherwise the accepted
native implementation remains the comparison baseline. For visual work, use the
exact-build and fail-closed gates from `visual-regression`; for GPU/resource behavior, use
`gpu-validation`. Record the source revisions, commands, settings, observations
and any intentional remaining differences in the active ledger and
`docs/metal/state/CURRENT.md` at a substantial handoff.

Inputs/prerequisites: selected inherited-semantics/parity/adaptation question,
accessible source history and exact reference identity when runtime comparison is
needed. Success is the relevant original invariant mapped to its native owner
plus focused proof, or a documented native-only contract where no original
equivalent applies. Cleanup preserves history/private evidence and restores any
temporary reference session/settings; no automatic live collection is required.
