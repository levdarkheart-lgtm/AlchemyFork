# Apple-first engine source checkpoint — 69277

The owner explicitly authorized committing all completed work and pushing a
separate GitHub checkpoint branch on2026-11-18, after reboot and before new
functional repairs. This authorization covers the existing checkpoint; visual,
performance, loading and stability acceptance remain partial. It does not authorize
publishing a release, merging the default branch or pushing future repairs.

Checkpoint branch: `codex/apple-first-checkpoint-69277-20261118` in
[levdarkheart-lgtm/ReziumViewer](https://github.com/levdarkheart-lgtm/ReziumViewer).
The new branch preserves the integrated local history through
`d87f9aced63cb8903f0e9abbdef72f7beff5ba8f` and adds the previously untracked dated
research notes and this recovery record. The actual remote commit ID must be
verified against the push receipt; branch creation alone is not push verification.

The owner checkout remains on `codex/apple-silicon-metal`. The reboot removed the
temporary worktree, but committed work survived in the shared Git object store.
The persistent checkpoint worktree is
`/Users/dekstroza/Alchemy-worktrees/apple-first-checkpoint-69277-20261118`.

## Exact tested engine and retained limits

- Integrated engine source: `e426d7956f48268833513cae78894e92ce30a61e`.
- Initialized builder source: `d2c9bd1533cf7d7ca5044d476bf02c8e2540eb35`.
- Engine/69277/checkpoint indra tree: `7c5eaa088e1e2cb325fa6934e0d1dab8b9d856ad`.
- Viewer executable SHA256: `b2bd311fdd4bca654d8e1c2f059d51d0ea8fe580f6a3780d156136e9ebb59aaf`.
- Metal library SHA256: `b14478bea751dc27e099c2b575c23e7bb6066614eb1fd68997b496c741286cf6`.

[Architecture implementation ledger](../work/active/apple-first-engine-completion-20261118.md)
retains selected E1–E6 boundaries, qualified defaults, rejected experiments,
correctness/cost controls and final staged69277 build evidence.
[Runtime findings](engine-checkpoint-69277-findings-20261118.md) retain the Home
lighting growth, Club CPU costs, warnings and failed coverage. These observations
are not an isolated old/new FPS gain or complete product acceptance.

This source checkpoint includes no new renderer change or viewer run. Prior
build/native/parity/staging checks remain the evidence for that unchanged engine.
The checkpoint performs documentation/whitespace and source-identity checks.
Actual commands, exit status, outgoing-history audit, source/remote identities and
push verification are retained locally under ignored artifacts/metal/checkpoint-push-20261118.
Private GPU archives, CPU recordings, logs, user settings and credentials stay local.

## Preserved historical research

The five existing authored notes are included unchanged with their original dates
and source pins. They are historical source studies/plans, not evidence that an
old proposal is selected or that a runtime gate passed:

- [Alchemy CPU dependencies](alchemy-cpu-dependencies-2026-11-11.md).
- [Apple Silicon architecture plan](apple-silicon-rearchitecture-plan-2026-11-11.md).
- [Aurora rendering ownership](aurora-render-ownership-2026-11-11.md).
- [Aurora workers and streaming](aurora-workers-and-streaming-2026-11-11.md).
- [Threading architecture](threading-architecture-2026-11-11.md).

## Next priority

After this checkpoint is remotely verified, focus on functional failures first:
invalid skin-matrix inputs/fallback (PPD311), HUD/dark login report (PPD463),
teleport responsiveness (PPD464), avatar texture/hair appearance (PPD466) and
related source-mapped asset/material/bake/PNG warnings. Preserve object/producer
provenance and distinguish measured failures from unproved symptom associations.
PPD319 performance and PPD435 cost work remain retained while functionality takes
priority. Correct PPD465 recording coverage before the next authorized runtime.
No viewer launch, recording, release workflow or functional repair belongs to this
checkpoint publication step.
