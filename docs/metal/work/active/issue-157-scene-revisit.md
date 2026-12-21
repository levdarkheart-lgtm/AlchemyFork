# Issue157 — scene revisits, texture cache and decoder comparison

## Scope and source — 21 December 2026

Owner reports that returning Home after hours and several teleports can feel
slower than initial login. Investigate existing cache/fetch/decode/publication
owners and the actual long-running viewer before proposing changes. Owner then
adds an independent performance/compatibility comparison of
[pnj2k](https://github.com/AlchemyViewer/pnj2k). No viewer decoder replacement,
cache clearing, restart, personal-setting change or source publication is implied.

[Issue157](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/157) was opened
before substantive investigation. Isolated branch codex/issue-157-scene-revisit
starts origin/main1cbad870fd33588c139da10cbcb08aab41db7549. Main and other worktrees
are preserved. Root owns documentation/integration; separate read-only agents
audit fetch/cache, decode scheduling and residency. Their component controls and
codec build/benchmark paths are private and exclusive; no viewer build tree is used.

Existing owner viewer is Group Translation Review70220/source62dbd6af1c, PID46201,
running since07:52:48UTC on M1Max/64GB/macOS27.3. Its indra/tools product source
matches1cbad870fd. Kernel executable hash is retained privately. The actual open
Alchemy.log was verified before a full retrospective scan and continuous watcher
attachment at11:48:57UTC. Monitoring before attachment is not claimed. Preserve
the process and its active log watch through its eventual normal Quit/crash.

## Investigation result

[Sanitized source/log report](../../research/issue-157-scene-revisit-20261221.md)
separates observed queues, HTTP failures, inherited retention policy, reproduced
cache accounting and evidence gaps. PPD864 registers the demonstrated stale
lazy-purge debit before any repair. No production behavior has changed.

The actual-source component control preserves14 methods unchanged, including
normal doWrite, updateEntry, victim collection, purge and removal. Positive
control passes15checks; same-UUID/same-index growth between selection and removal
passes23checks and fails exactly the accounting invariant. ASan/UBSan report no
errors. Filesystem/UUID/locking/logging interfaces are documented adapters over
real private synthetic files, not a full viewer or service-thread test. An
initial fixture-glue compile failure and unavailable old llfile_test target are
retained, not hidden. This demonstrates the component defect, not that it caused
the owner's subjective loading difference. A later collection rebuilds totals;
monotonic whole-session accounting drift is not established.

## Independent pnj2k test boundary

Upstream main79ea20a8f5e14b0086538a2f9615972b3724b388 is inspected under the
upstream-intake workflow: native ARM64 Rust codec, workspace0.3.0/CABI7,
MIT OR Apache-2.0. Upstream's reported comparisons are not measurements against
our OpenHTJ2K/M1Max. Keep the product's sole OpenHTJ2K pixel route intact while
testing a private standalone candidate. Match input bytes, reduction, caller
concurrency and U8 output; distinguish default and floating-point9/7 behavior,
partial-input compatibility, pixel differences and whole-viewer loading benefit.
No alternate decoder or fallback is configured in the application.

## Evidence and concrete next actions

Private root: ~/.codex/private/alchemy/issue-157-scene-revisit-20261221.
It retains exact app/log identity, full intake snapshot/hash, private region map,
numeric extraction with sample endpoints, log-watch receipts, source audits,
read-only cache metadata and cache-purge-control receipts/source/binaries/logs.
Raw logs, names, locations, asset identifiers and decoded pixels stay private.

Next: evaluate a local pnj2k viewer trial after progressive/bake/lifetime/cache
compatibility checks; the completed standalone comparison below shows worthwhile
CPU throughput. A bounded PPD864 repair can be evaluated independently of codec
replacement. Read-recency is an intentional inherited approximate policy;
changing it needs an explicit retention contract and representative IO evidence.
Do not treat decoder speed alone as end-to-end revisit improvement. Preserve
generation/cancellation/retirement contracts and add no per-frame instrumentation.

At this checkpoint no viewer source edit, native viewer build, restart, owner
repair acceptance, push, PR, main merge or release is claimed or authorized for157.

## Documentation checkpoint

`python3 tools/metal/issue_index.py` updates the retained PPD index.
`python3 tools/metal/validate_harness.py` passes51required files; `git diff --check`
passes. The first harness run failed only the CURRENT160/WORK180physical-line
recovery limits after adding this task. Reflowing existing prose without semantic
changes resolves them; both the failed and passing logs remain private. No
native application or shipping tool is changed, so no viewer rebuild or full
native suite is claimed for this documentation checkpoint.

## Standalone pnj2k result

Pinned79ea20a8f5 source builds cleanly on ARM64. Bounded read-only extraction
supplies96complete/24naturalpartial cached textures and18public compatibility
streams; all138private copies pass hash/size/manifest checks. Nine correctness
commands cover552requests per codec, matching layouts with no failures.
Complete reversible output is exact; complete lossy maximum byte difference1.
Partial previews differ by up to51 and remain a real integration boundary.

Root-controlled serial OpenHT/PNJdefault/PNJfloat/OpenHT arms use1warmup/3measured
rounds,1or4outer workers, one codec caller per image and identical preloaded
inputs. All16commands exit0 without decode failures. Full96and mixed384request
batches improve44–47% in wall time, about1.8–1.9times throughput. The report
retains before/after medians, control drift, configurations and limits. The
running viewer is preserved; these are CPU batch measurements, not isolated
scene-load or FPS results. No comparative decode runs overlap builds/each other.

Private pnj2k/ retains upstream source, MIT/Apache notices, build receipts/hashes,
adapters, correctness dumps/comparisons, corpus stability receipts and all timing
commands/rounds/thermal boundary text. Root independently checks all9correctness
exits,552request layouts and reversible exactness, plus all16timing results.
No shipping source, settings, decoder default or GPU code changes. No product
build, owner acceptance, push or release. PPD864 is registered and remains unfixed.

Final documentation harness again passes51required files and diff checks pass.
The first investigation checkpoint is local288b299eaf; the decoder result is
retained in a second scoped local documentation commit. Issue157 contains only
sanitized findings. Continuous watcher54302 remains attached to owner46201;
future Quit/crash and later log content require continued review, not inferred
success. No owner action is required to preserve this already-running session.
