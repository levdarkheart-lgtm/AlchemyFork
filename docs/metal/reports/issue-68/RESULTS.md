# Issue 68: prepared cache and Metal I/O rejected

The owner accepted the rejection and authorized publishing the branch and findings
on 2026-12-08. The tested implementation did not demonstrate earlier target detail
or better loading frame tails on the required M1 Max workload, including a favorable
warm relaunch with 1,364 hits and only 59 misses. No prepared cache or Metal I/O owner
is retained in the final tree. This rejects the tested implementation; it does not
establish that every possible prepared cache is ineffective or that caching caused
the observed differences.

The [complete investigation ledger](../../work/active/issue-68-prepared-texture-cache.md)
retains source identities, successful and failed attempts, decisions and limits.
The [aggregate data](aggregate-results.json) includes every primary and supplementary
component, desired-discard and full-area stratum, endpoint categories and demand
changes, separate population/warm storage charges, frame-population checks and
input/tool hashes. These are aggregate results, not private asset or location traces.

## Source and controls

| Role | Source | Build |
| --- | --- | --- |
| Intake, freshly fetched main | `ff3aae2cdc0c6f7733338cefa661bed401197e0b` | Existing native baseline |
| Matched 8 GiB Off / population / warm | `fa253cdddc189d25b817fb063c2e4a97d33003fc` | 69868 |
| Cleaned candidate, no cache or observer | `33821609a17585dbff211ee6380f083790e7e502` | 69870 |

Hardware is Apple M1 Max with 64 GiB memory. All runtime work uses native Metal and
the verified sole OpenHTJ2K 0.27.0 pixel decoder. The normal profile and encoded cache
are retained. Native fullscreen is established before remembered login, with actual
Midday, active HDR and Spatial output 2592×1626 → 3456×2168. All 415 stored/effective
visual controls are checked and unchanged. No camera coordinates or avatar counts
are collected. The matched performance runs have no debugger, capture or profiler.

## Attribution, reuse and component costs

Current-workload statistical CPU sampling attributes 164.195 s / 63.53% of loading
thread sample weight to OpenHT, within a 60.35 s target span. Aggregate thread sample
weight is not wall latency, GPU load or proof of the limiting stage.

Two qualified observation runs support a conditional complete-source reuse model:
3,924 eligible episodes, 2,659 unique keys and a serialized native-layout working set
of 8,051,527,424 bytes (7.499 GiB), including padded rows and headers. At 4 GiB, the
model gives 662 potential hits, 1,793 evictions and 603 rewrites; at 8 GiB it gives
1,265 hits, no eviction/rewrite, and 538,407,168 bytes of headroom. A 16 GiB model adds
nothing. DEBUG logging is lossy, so these are conditional estimates, not measured
population hit rates. Among 892 shared complete assets, no byte changes are observed;
that finite observation is not a historical invalidation-rate guarantee.

The 17-asset component corpus contains 224 MiB padded RGBA, about 179 MB original
raw and 21 MB encoded data. Median corpus envelopes are:

| Component envelope | Median ms |
| --- | ---: |
| A: OpenHT decode adapter | 2952.078 |
| B: ordinary prepared read / native upload / mips | 51.561 |
| C: same prepared bytes via Metal I/O / native completion | 55.842 |

C is slower than B in 70 of 85 paired observations. Actual queue/file/completion work,
base and all-mip pixel parity, CPU component/alpha parity and short/missing-input
controls are exercised. Warm OS-cache files are not physical cold-storage tests.

These envelopes are not additive end-to-end predictions. Prepared creation costs
197.263 ms per corpus including transformation, CRC, write, fsync and rename; ordinary
read/validate/rehydrate costs 154.782 ms, with overlapping reads not double-counted.
POSIX fsync is not a claim of full power-loss durability. Production hits still pay
fresh decoder construction, compressed-input copy, main-header parse and possible
safe-discard reparse, eligibility/key hashing, validated read/rehydration and normal
upload/mips. They skip invoke_line_based and its tile/packet/codeblock/IDWT/plane and
pixel work. The retained prefix is excluded from standalone B; its magnitude and
causal contribution to viewer results are not measured.

## 4 GiB live trial

Full Home/Club return routes complete after the independent bounds repair. Frame
results are mixed: first-visit p95 improves roughly 7–10% in candidate comparisons,
while repeat-visit p95 worsens about 2.5%; one repeat p99 worsens about 8.1%.
The ledger preserves complete windows and disqualified/censored attempts separately.

A clean pre-login fullscreen Home60 pair freezes all 4,339 reference keys before On
analysis. Final target attainment is 96.98% Off versus 87.83% On; sampled means are
81.704% versus 74.426%. On settles 109 hits / 1,338 misses, 1,366 evictions,
347,524,352 logical read bytes and 5,171,907,072 published write bytes. The working-set
model therefore justifies a bounded 8 GiB trial rather than assuming all capacities
have failed. Neither result is used as a causal regression claim.

## Matched 8 GiB quality

Each exact initial Home60 window contains all 59 qualified samples, ticks 2–60.
Strict validation accepts all 131 / 131 / 135 contiguous Off / population / warm
censuses and their full-table digests, with zero dropped or I/O records and uncensored
shutdown. Every observation interval has a retained containing native frame in the
required mode and world/region/environment state.

The primary reference freezes all 4,349 standard/default keys and their target
discard/dimensions/components from Off tick60 before candidate analysis. Unknown,
absent and incompatible entries remain counted. Desired demand changes are separate.
The supplementary rule is frozen before warm launch: keep original reference keys
present in both final complete candidate censuses, selecting only by key presence,
never quality/demand/GPU/dimensions/components. Unknown, early absence, missing GPU,
incompatibility and demand relaxation remain counted within that cohort.

| Sampled target-detail result | Off | Population | Warm relaunch |
| --- | ---: | ---: | ---: |
| Primary denominator | 4,349 | 4,349 | 4,349 |
| Primary mean at frozen target | 81.390% | 76.729% | 76.778% |
| Primary final target count | 4,218 | 3,983 | 3,930 |
| Common-presence denominator | 4,127 | 4,127 | 4,127 |
| Common mean at frozen target | 81.834% | 80.013% | 80.092% |
| Common final target count | 4,014 | 3,934 | 3,892 |
| Common final target attainment | 97.262% | 95.323% | 94.306% |

The supplement omits 222 keys: 42 absent only at population END, 49 only at warm END,
and 131 at both. END means the final complete census, indices 131 and 135. Full
reference endpoint selection favors its own key presence; the primary comparison
is not causal proof. The supplementary conditional population also shows no overall
gain. Some small supplementary strata have slight positive means; all strata are
published rather than claiming uniformity. This is published-discard metadata,
not exact first-visible time, exact main-view membership or subjective image quality.

## Matched 8 GiB app cadence

The same predeclared initial Home60 anchors and fixed 60 s intervals are used, with
all raw frame IDs before filtering, both boundary neighbors, no ID gaps and no
eligibility exclusions. Later or faster intervals are not substituted.

| Phase | Frames / periods | p50 ms | p95 ms | p99 ms |
| --- | ---: | ---: | ---: | ---: |
| Off | 1383 / 1382 | 43.204 | 56.820 | 63.471 |
| Population | 1364 / 1363 | 43.708 | 56.396 | 63.989 |
| Warm | 1282 / 1281 | 46.216 | 59.567 | 66.658 |

Warm intervals are about 6.97% / 4.84% / 5.02% higher in this sequence. These are app
iteration intervals, not GPU durations or physical presentation. Generic drops in
other native event categories remain recorded and cannot certify the full stream;
the independently complete frame-ID populations support only this narrow cadence
claim. No statistical population-wide or cache-causal regression is established.

## Measured storage charges

| Logical complete-entry counter | Population | Warm relaunch |
| --- | ---: | ---: |
| Hits / misses | 1004 / 487 | 1364 / 59 |
| Published writes | 487 | 59 |
| Indexed read bytes | 4,222,254,080 | 5,276,738,560 |
| Published write bytes | 1,595,320,064 | 187,775,744 |
| Final resident bytes | 5,886,590,464 | 6,074,366,208 |
| Errors / rejections / evictions / purges | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 |

Population starts from 4,291,270,400 retained bytes. All active, queued, pending,
reserved and transient credits settle to zero. Population and warm charges remain
separate and unamortized. These counters do not measure physical storage I/O, CPU
time, fsync latency or energy. Off's policy is disabled; missing final owner counters
remain unknown, not invented zeros. No empty-cache or physical cold-storage claim.

## Failures, repairs and limits retained

The ledger and [defect register](../../POST_PORT_DEFECTS.md) retain every attempt:

- Initial DEBUG setup was ineffective outside the required test channel; no reuse
  conclusion uses that failed setup. A locked-desktop attempt and debugger timeout
  are retained without invented fullscreen or environment proof.
- First cache-on route crashes on return in existing dormant-child bounds propagation.
  PPD-815 exact symbols show a null spatial entry while logical links remain valid.
  The minimal independent repair preserves links, skips unavailable geometry and
  initializes the parent's own radius before child merges. Old actual-source control
  fails; repaired checks and repeated routes pass. Cache causality remains unproved.
- A CPU Overview save fails; PPD-811 numeric label qualification and PPD-816 duplicate
  stop defects are repaired with failing/passing tests. No invalid trace is promoted,
  and fixing the stop state does not establish a fix for Apple's save latency.
- PPD-812–814 and PPD-818–819 record prototype ownership/bounds/research lifecycle
  defects corrected during experimentation. Their exclusive shipping code/tests are
  removed after rejection; original and corrective source stays in history.
- A bounded quality attempt correctly censors at 8,614 rows above its 8,192 limit.
  The entire input is rejected. Revised bounds, large-record consumers, native-mode
  anchoring and receipt preservation are tested before later runs (PPD-820–823).
- Initial world-resize timing confounds are retained; the final matched protocol
  establishes fullscreen before login. No rejected prefix or faster interval is used.
- PPD-817's statistics API unit discrepancy is deferred outside this task.
- Cleaned-candidate setup crashes host LLDB in DWARF type completion (PPD-824), while
  the viewer stays running. A separate exact-UUID, 76-byte raw read verifies current
  Midday without inferior calls; the debugger defect remains deferred. That setup
  and functional run supply no new timing evidence.

Physical cold storage, energy, extended pressure/stability, broad device coverage,
full feature parity and whole-product release gates are not passed by these runs.
Those unrun gates are not required to retain a cache because no cache is retained.

## Cleanup and retained review scope

Thirteen experiment-only existing files are restored to intake and five new
cache/observer files removed, including preferences, identity wiring, CMake and
exclusive tests. No disabled cache or temporary observer ships. All 1,577 derived
entries (6,074,366,208 bytes including lock) are preserved by reversible rename into
private evidence; normal encoded/other caches are not purged. No experimental
preference persists. Raw asset identities/content and location/capture traces stay
private. Source history, aggregate results, hashes and failed-attempt descriptions
are published.

The final product/tool diff consists of five files: `llvocache.cpp`, its actual-source
recovery fixture/generator, and `quiet_capture.py` with its tests. These retain the
independent PPD-815 and PPD-811/816 repairs. Owner approval of the research rejection
and branch publication does not mark those repairs owner-verified or authorize
merging them to main.

## Cleaned validation

For source338216 / build69870: canonical configure/build pass; app verification
passes 346 ARM64 slices, source/OpenHT identity, strict signature and matching symbols.
The executable SHA256 is
`312d456c9f88b0400e9b4d9e34dd43f24590da55245bbc698c430eb2acd1a3e8`.
Five image/worker suites pass 59 cases / 1,518 assertions. Actual-source recovery
passes 121 ASan/UBSan checks (Darwin leak sanitizer disabled); tooling passes
295 tests with one optional skip. The cleaned Home/Club/Home/Club/Home route completes
both returns, normal Quit/Goodbye and verified process absence. Byte-zero log watch
records 11,651 INFO / 348 WARNING and no ERROR/FATAL. All 415 stored controls remain
unchanged; owned test/helper/idle processes are absent. Later publication commits
change only documentation and preserve the qualified application/tools trees.

The owner authorizes publishing the rejection and branch. No merge or release is
part of that authorization; retained repairs remain available for owner verification.
