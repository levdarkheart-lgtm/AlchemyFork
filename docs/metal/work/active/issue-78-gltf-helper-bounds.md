# Issue #78 — bound glTF helper references

[Issue #78](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/78), parent
[intake #74](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/74), PPD-786.
Status: locally implemented; fixed-source ASan/UBSan verification passed;
canonical native build/app qualification passed; owner acceptance remains pending.

## Source and bounded change

- Base: `985b21e751137411656837959a3af9ec63f6c948`, the reviewed current main.
- Branch/worktree: `codex/issue-78-gltf-helper-bounds` at
  `/Users/dekstroza/Programming/AI/Secondlife/Alchemy-issue-78-gltf-helper-bounds`.
- Implementation: `c311dd428ff89e40bc5effed80b0c26d3b3337aa`.
- Upstream: Second Life
  [`f279f07b2b3443bfb03c58cd429da3173eec97d0`](https://github.com/secondlife/viewer/commit/f279f07b2b3443bfb03c58cd429da3173eec97d0),
  Andrey Kleshchev, 2026-12-02, “#792 Improve gltf validation.” Only its
  `lltinygltfhelper.cpp` hunk is adapted; the commit retains SHA/author attribution.
- The integrator registered PPD-786 before implementation and owns the canonical
  register, current-state pointers, combined build, shared ledgers and integration
  CMake. This issue worktree owns its helper, tests, local CMake hunk and ledger.

`getImageFromTextureIndex()` first rejects negative/out-of-range texture indices,
then rejects negative/out-of-range source indices before either vector access.
Malformed references retain the established `nullptr` missing-image result;
valid references return the selected image. The adaptation converts the already
nonnegative index to `size_t`, avoiding upstream's narrowing of vector sizes to
`S32`. No other production function changes. `llgltfmateriallist.cpp`, accepted
material overrides/cache identity, retry policy and rendering remain unchanged.

Four Catch2 cases use real tinygltf types and the actual current helper body,
extracted verbatim into a generated test translation unit. The extractor reads
only current source; its unused historical-revision option was removed before
qualification. Local CMake wiring uses the existing `al_add_test_binary` harness,
`llcommon` and the verified header target `ll::tinygltf`, with source dependencies
on the helper and extractor. Full CMake integration is assigned to the integrator.

## Fixed-source ASan/UBSan verification

Executed 2026-12-06 on Apple M1 Max, ARM64 macOS 27.2.1 / 26B131, Apple clang
21.0.0 (`clang-2100.4.1.1`). Candidate-only validation was explicitly assigned;
the old implementation was neither generated, compiled nor executed in this
verification. No viewer, texture import, simulator session or network transport
was used. The missing baseline bound is source-confirmed; no dynamic old-source
failure is claimed.

Private receipts are under
`artifacts/metal/issue-78-bounds-20261206/candidate-only/`. The private runner
checks that both guards exist, emits the current function through the shipping
test extractor and verifies that the generated function is verbatim. It strips
dependency-output flags and redirects every new object/executable to that private
directory. Both helper and test are compiled with `-O1 -g`, ARM64/macOS 26.0,
`-Werror`, `-fsanitize=address,undefined`,
`-fno-sanitize-recover=undefined` and `-fno-omit-frame-pointer`.

Commands were reconstructed read-only from the qualified donor
`/Users/dekstroza/Programming/AI/Secondlife/Alchemy-issue-47-completion/build-Darwin-ninja-os-arm64-development`:
`/opt/homebrew/bin/ninja -f build-Release.ninja -t commands llcircuit_test` (exit 0).
The circuit unit objects are removed from that link command and replaced only
with the current helper and its test. Existing Release test-support objects,
`llcommon`, `llmath`, `llcorehttp` and qualified third-party libraries are reused.
Those reused dependencies are not sanitizer-instrumented; the helper and test are.
The donor cache pins source `8817e3b21454121d752daa47e4761351c60908b9`; candidate
`indra/llcommon`, `indra/llmath`, `indra/llcorehttp`, `indra/test` and
`indra/llfilesystem` are byte-equivalent to that source (`git diff --exit-code`
returned 0). All 103 explicit reused object/library/TBD inputs have matching
before/after SHA-256 manifests.

| Check | Command / evidence | Result |
| --- | --- | --- |
| Private fixed-source compile/link/run | `python3 artifacts/metal/issue-78-bounds-20261206/candidate-only/verify-candidate.py` | Exit 0; extraction, both compiles, link and execution exit 0 |
| All helper cases | Private `lltinygltfhelper-tests-asan-ubsan '[#lltinygltfhelper_test]~[.]' --success` | 4 cases / 16 assertions pass; no skips or sanitizer diagnostics |
| Sanitizer runtime | `ASAN_OPTIONS=halt_on_error=1:abort_on_error=1 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1` | No suppression added; ASan dylib verified with `otool -L`, ASan and UBSan instrumentation verified with `nm -u` |
| Architecture | `/usr/bin/file` on the private executable | Exit 0; Mach-O 64-bit ARM64 |
| Python extractor syntax | Python `compile()` without bytecode writes | Exit 0; current-source generation also executed successfully |

Coverage includes empty texture/image vectors; negative indices including
`S32_MIN`; equal-to-size, larger and `S32_MAX` texture/source indices; and correct
valid-image identity after an invalid lookup. `commands-results.json` records
every exact argv, cwd, environment override, exit and elapsed time. Per-command
logs, `verification.log`, donor input manifests and `outputs-and-source.json`
retain the private evidence. The generated helper and all new binaries stay
outside shipping source.

| Candidate identity | SHA-256 |
| --- | --- |
| Production helper file | `a8f7049e499d184618f8164bc069388dfaf5ff4b45ecc01ff8701df77d605f6e` |
| Catch2 test source | `e102925f77a558e5ae7beca76cbfafd789ee312b3f833a9776f76f90904549ed` |
| Current-source extractor | `7f2d35252db8730c5c2a56400f9037ea196873c86c3113ac1b3ba930249447dd` |
| Generated helper translation unit | `e5ae58a29372d7b4a381a4d718a75bf1a4dbacbb48aeefa965dfa1c12eb1f17c` |
| ASan/UBSan test executable | `be9fbfc0e45993d7936f28e1d53eb189f3e59fe567f0e38e3f5d5e5f6ed0722b` |

## Failed attempts and limits retained

- The earlier `run-focused.py` compiled the fixed helper/test successfully but
  failed linking against absent RelWithDebInfo donor objects/libraries (exit 1).
  It executed no tests. Its original logs and `commands.json` remain intact in
  the parent evidence directory; that historical runner was not rerun.
- During Release command extraction an incorrect cwd briefly created an empty
  `artifacts/metal/issue-78-bounds-20261206/candidate-only` directory chain under
  the donor build. The redirection failed before Ninja execution; all newly
  created empty directories were immediately removed with `rmdir` (exit 0).
  No donor file, object, CMake/Ninja metadata or source was modified.
- An extra `python3 -m unittest discover -s tools/metal/tests -v` attempt exited 1:
  Homebrew Python 3.14 lacks PyYAML, so `test_manual_workflows` could not import.
  The run reports 284 tests, one import error and one optional skip. The private
  `tool-unit-tests.log` preserves it. This change modifies no `tools/metal` file;
  the integrator directed no unrelated dependency installation or broad repeat.
- This is focused qualification with reused dependencies, not a freshly rebuilt
  complete application or a full-application sanitizer run. No owner acceptance,
  renderer/GPU/runtime performance, asset-download repair or PPD closure follows.

## Documentation and integration boundary

`python3 tools/metal/validate_harness.py` exited 0 after adding this ledger;
`candidate-only/validate-harness.log` retains its output. The integrator owns the fresh canonical doctor/build,
`lltinygltfhelper_tests/lltinygltfhelper_test` CTest and app-verification receipts.
Keep PPD-786 open pending combined qualification and owner review. No push, merge,
release or raw-evidence publication was performed. Next: integrate the four-file
implementation and this ledger, qualify its generated-source target in the new
canonical graph and record the source-pinned owner review boundary.

## Combined review candidate

Integrated code `e698ffe8b40b56204cd4220816bfe5a133afdaab`, candidate69811,
passes the fresh canonical Release build,24affected CTests, ARM64/import/sole
OpenHTJ2K/signature gates and bounded normal-profile Home/fullscreen/normal-Quit
smoke. [Batch evidence](issues-75-82-review.md) records exact receipts, the helper
CMake correction, remaining live acceptance and environment/symbol limitations.
This supersedes earlier pending integration checks in this focused worktree
history; it does not invent a live voice/crossing/focus case or owner acceptance.
Fixes remain local; no issue closure, push, default merge or release.

## Owner acceptance — 2026-12-06

Owner expressly approves delivered candidate69811/review02d329 and directs merge
to the default branch. This supersedes this ledger's earlier publication/owner
hold; it does not invent a personally performed live call/crossing/focus test.
[Batch publication record](issues-75-82-review.md#owner-acceptance-and-publication--2026-12-06)
and the linked issue/PR retain the guarded head and resulting main SHA. Approved
scope may be pushed and merged; no release or unrelated repair is authorized.
