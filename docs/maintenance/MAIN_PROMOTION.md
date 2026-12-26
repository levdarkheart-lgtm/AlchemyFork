# Owner-authorized main promotion — 2026-11-29

The owner explicitly instructs “merge into main” after corrected maintenance
transition `9cd0c904c5d3d3644daa70f3ae456fc26ee02556`. This authorization covers
main promotion and the previously prepared main onboarding/package-default switch.
Tags, releases and repository protection/settings remain separate operations.

## Exact source and preserved acceptance

- Previous remote main: `65c39b7bad928e165f1acdc0cbf39478e017ef1d` (observed unprotected).
- Accepted transition: `9cd0c904c5d3d3644daa70f3ae456fc26ee02556`, including PR21 merge `8b5ac17329b9eff65f4efa324da83b9dacecbe28` and the issue-status/qualification documentation follow-up.
- Authoritative viewer baseline: `fa12e198ba992ebfbbf43f8577f51e214c0a61f6`; complete indra tree `f2a6e493bdff89fe3d337a53dee0278e386578f5` remains byte-identical.
- Qualified review head: `abaf8996997f04b0fcb3de0d34d9323888fde61b`; actual native PR checkout `84d726ce6bad12b3c6a3fba6dae6dca8875932ea` has its identical whole tree.

The promotion commit is the commit containing this note. It descends from the
accepted transition and preserves all source history. Changes from that transition
are main-based README/BUILD/CONTRIBUTING, manual package source_ref default main,
its existing test assertion, release/CI guidance and current documentation/index.
No viewer, renderer, dependency pin, analyzer baseline or executable tool changes.
The package remains manual-only with publish=false by default.

## Validation and promotion command

Focused promotion checks use the existing harness environment:

```sh
python3 tools/metal/issue_index.py
python3 tools/metal/validate_harness.py
python3 -m unittest discover -s tools/metal/tests -v
actionlint
git diff --check
```

Inspect the main-based Markdown shell blocks with sh -n and resolve local links.
Require zero indra/.gitmodules/vcpkg diff from fa12, and zero executable-tool,
compiler/analyzer/configuration diff from the qualified head. The only workflow
YAML change from qualification is source_ref description/default; the corresponding
unit assertion now requires main. No native recompilation, app launch, broad
profiling or visual investigation is needed for these metadata changes.

After focused checks pass, verify the observed main is unchanged and is an
ancestor, then perform the authorized normal fast-forward push:

```sh
set -eu
test "$(git ls-remote origin refs/heads/main | cut -f1)" = 65c39b7bad928e165f1acdc0cbf39478e017ef1d
git merge-base --is-ancestor 65c39b7bad928e165f1acdc0cbf39478e017ef1d HEAD
git -c push.followTags=false push origin HEAD:main
```

No force push, tag upload, release dispatch or repository-settings change is part
of this operation. Record the actual final main SHA and command results in the
private promotion receipt/final handoff; a file cannot contain its own commit SHA.
The former upstream main remains retained by its immutable source identity/local
milestone; existing transition/native branches and tags are not rewritten.

## Observed focused promotion checks

On the isolated promotion worktree at accepted9cd0 plus the documented promotion
changes, the following commands/checks pass (exit0):

- `/tmp/alchemy-transition-venv/bin/python -m unittest discover -s tools/metal/tests -v`:267tests, one optional private-input skip,18.967s; log `artifacts/metal/main-promotion-20261129/python.log`.
- `python3 tools/metal/validate_harness.py`:51required files; regenerated issue index retains all records.
- `/tmp/alchemy-transition-venv/bin/actionlint` and `git diff --check`.
- Seven main-onboarding shell blocks parse with sh -n;43 local README/BUILD/CONTRIBUTING links resolve.
- Parsed old/new package workflow documents are identical after removing only source_ref default/description; new default is main, publish remains false and dispatch remains manual-only.
- Native code/dependency pins and analyzer baseline/configuration are unchanged; main's previous commit is an ancestor of the promotion target.

This note does not relabel the earlier qualified native/package sources as a new
viewer build. Final source/push/remote-ref results are retained in the private
promotion receipt after publishing the commit containing this note.

## Reused exact qualified evidence and remaining work

[PR21](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/21) and
[REVIEW_CORRECTIONS](REVIEW_CORRECTIONS.md) retain actual source/job/artifact identities:

- Native46308165659: viewer/Metal/CPU compilation,78/78 ordinary CTest entries and149/149 initial analyzer TUs;9 inherited findings,0new/0failures. Nonverbose output does not establish internal skipped-case counts.
- Docs46308165692 and lint46308165724 pass;267 Python tests/five Linux skips. Local267 tests/one optional private-input skip and13 real CTest selection fixtures pass.
- Artifact-only46308174280 succeeds on exact qualified headabaf. Package artifact15333078506, ZIP SHA2562364e1182d1bf99b089b1969e699310a3fada1d79b4e5f216a9e915a7677c403; publication skipped. Independent checksum/source/346ARM64/import/signature/license comparisons pass. The optional local builder-helper license-source precondition failure is retained; no replacement receipt forces a pass.

These are not relabeled as native builds or runtime tests of the promotion commit.
The149-file analysis remains initial scope excluding almetal, llrender and
Objective-C++. Expansion and remaining current-package attended GUI/skill gates
remain explicit tasks in WORK. This promotion does not establish whole-product
parity, stability, representative performance or strict no-GL runtime qualification.
Tags, public release publication, Sonar Cloud setup and branch protection still
need their applicable separate owner decisions; none is silently performed here.
