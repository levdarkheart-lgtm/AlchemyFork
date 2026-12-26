# Rezium Viewer repository rename

[Issue 189](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/189) follows the viewer rebrand in [PR 188](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/188).
The owner renamed the repository to `levdarkheart-lgtm/ReziumViewer`.
The base commit is `ef44cf29fdceae734ef6738a50d34f5f8e6df682`.

The local origin uses the new name for reads and pushes. The GitHub CLI
previously selected upstream Alchemy by default. It now selects ReziumViewer
for this clone. The upstream remote and checkout paths are unchanged.

Commit `0b785e101d` updates viewer URLs. Guides, GitHub forms, issue tracking,
and release commands use the same repository. Historical build identities and
issue numbers are preserved.

## Checks

The repository, issues, releases and issue 189 returned HTTP 200 without
following redirects. The SSH remote returned the expected main commit.

All 557 GitHub links preserved their paths, queries and fragments. The 11
viewer files match the base byte for byte after substituting the repository
name. The XML, JSON and YAML files parsed successfully. A local link check
flagged the same 28 archived references and three section anchors on both
revisions. Those pre-existing references are outside the rename.

The documentation harness and strict graphics audit passed. The Python suite
reported 313 passes and one optional retained recording skipped.

Release preview 26.4.0.70343 was built from `0b785e101d` with the documentation
edits staged. All six updated resource files matched the source. The executable
contains the new repository and release URLs. The version test, deep ad hoc
signature check and ARM64 inspection of 346 Mach-O slices passed. The optional
proprietary Discord integration was checked in source only. The app was neither
launched nor installed.
