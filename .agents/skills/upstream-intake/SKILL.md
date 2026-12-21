---
name: upstream-intake
description: Evaluate and adapt upstream Alchemy or Second Life changes into the maintained Apple-native viewer with recorded source lineage and focused verification. Use for upstream issue/commit intake, not general renderer redevelopment.
---

# Native maintenance intake

Inputs: upstream repository/ref/commit or issue, target branch and accepted behavior
that must remain. Prerequisites: Git source history and the relevant build/test
capability; network only when fetching current upstream evidence. Discover the
actual upstream/default refs instead of assuming a branch name.

1. Inspect target cleanliness/worktrees and remote relationships. Fetch/read the
   precise upstream diff and neighboring producers/consumers; record source SHA,
   original issue and license attribution. Determine whether it applies unchanged,
   needs adaptation or is already fixed/irrelevant under native architecture.
2. Search current PPDs/issues and retained acceptance before editing. Register a
   confirmed new defect or reported regression with stable ID and evidence. Use
   `original-viewer-reference` when original renderer semantics are material.
3. Preserve native Metal/macOS ARM64 ownership, sole production PNJ2K pixel decoding
   and retained non-rendering features. OpenJPEG parsing/encoding and test-only
   OpenHTJ2K references are separate; do not introduce a runtime decoder choice.
   Exclude retired GL/Vulkan/translation backend assumptions; adapt the behavior
   at existing native ownership boundaries. Do not
   copy a rendering fallback or unrelated platform rewrite to obtain the fix.
4. Implement on an isolated branch/worktree with exclusive shared-file ownership.
   Retain lineage through a history-preserving cherry-pick when suitable, or record
   the upstream SHA and precise adaptation in a focused commit. Review surrounding
   cache, completion, cancellation and teardown consequences.
5. Run focused reproduction/regression tests, native build/app checks when affected,
   and runtime/visual acceptance only when the change needs it. Use related skills
   at those boundaries; a routine upstream fix does not require a new performance
   study. Preserve failed evidence and separate automated proof from owner review.

Success: applicability decision, upstream/source lineage, local commit, adaptation,
focused verification and remaining owner boundary. Failure: preserve rejected
approaches/history and report the specific unresolved contract or test failure;
continue independent task work without weakening retained behavior.

Cleanup: keep other worktrees/branches and private evidence intact. Resolve own
partial changes into a reviewable commit or actionable handoff. Integration/push
and release follow existing owner policy; intake does not grant publication.
