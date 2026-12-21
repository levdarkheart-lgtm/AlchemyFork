# Home texture-loading tail: measured admission cause

## Result

The per-frame upload policy is the measured drain constraint in this Home run.
Every frame ending with a nonempty decoded-image FIFO also records an upload
admission refusal. Creation's elapsed-time allowance never ends a drain.

| Constraint already binding | Backlogged outer frames | Share |
| --- | ---: | ---: |
| 16-upload count allowance used | 691 | 91.4% |
| Next texture does not fit the 32MiB frame byte allowance | 65 | 8.6% |
| Total | 756 | 100% |

Raw refusal counts are848frame-count,65frame-byte,40inflight-count and10inflight-byte.
There can be multiple create visits/refusals in one outer frame, especially during
startup. All40inflight-count refusals also have16uploads already admitted; all10
inflight-byte refusals would also exceed the frame byte allowance. Thus those
inflight refusals do not identify an additional admission opportunity in that
same frame. Raising the frame allowance could expose inflight/worker/GPU costs;
this measurement does not predict the benefit of a different policy.

Across the capture12,436upload admissions equal12,436retirements, with12,436native
worker posts, no synchronous attempts/redundant skips/create retries, no memory
refusals and zero elapsed-creation-budget exits. These are upload operations,
including refinements/UI, not unique scene assets or visible-completion counts.
During arrival+5..25s,594outer-frame samples cover19.967s, about29.7budgetframes/s;
worker-post delta is8,957. This is not a displayed-FPS measurement.

## Why a faster decoder did not proportionally shorten the load

The decoder produces raw pixels; those pixels still enter a publication queue.
The ordinary frame owner replenishes the same16-upload/32MiB allowance each
frame regardless of which decoder produced them. Near30outer frames/s, the count
allowance permits at most roughly480uploads/s before byte-limit effects. A queue
of3,770images, as seen in the prior PNJ arm, cannot be admitted instantly by a
faster decoder: its count-only capacity bound is roughly7–8seconds even with no
new arrivals and zero preparation/copy cost.

There is also a per-texture feedback path. Queuing creation sets
mNeedsCreateTexture. Until worker/batch publication and the main continuation
call postCreateTexture, updateFetch skips new main-thread demand/request updates
and raw-result consumption for that texture. This can delay the next useful
refinement cohort and leave decode workers sampled idle. Already-issued fetch
workers may still advance toward their existing targets independently; not every
decode waits for publication.

The observed decode-call gain remains a CPU-stage benefit. The unchanged admission
allowance paces this workload; extra decoder throughput does not replenish it.
No claim is made that quotas are wrong globally, or that unbounded uploading would
improve responsiveness. They also protect rendering latency and outstanding work.

## Correcting the precision of the prior tail figure

The earlier33–35s values were first quiet rows in a roughly10-second publication
report, not precise load completion. All three saved arms already report decoder
waiting/active0 and queued-input bytes0 at+28s. In this diagnostic run, the last
nonempty end-of-frame FIFO is at about+28.34s. Late isolated uploads/publications
continue, so this is a bulk FIFO-drain result, not the instant every visible
texture becomes complete.

The earlier928MiB figure is valid as sampled logical queued input bytes. It is
not a cumulative byte counter, unique resident RAM, or all outstanding native
work. create_pending likewise excludes already-posted worker/GPU/publication work.

## Method and validation

Production baseline main632ce6150eecfa49333382cacfa606947a42423d is unchanged.
Temporary local probe source74015e78009cc06b3f3cf779be337be22ec21b09, build70250,
uses the same required PNJ codec and unchanged upload limits. A fixed8192-record
memory buffer samples the actual outer-frame policy and refusal operands under
its existing mutex; create exits use atomic counts. It writes one private numeric
CSV at normal exit, with no per-frame file writes or new lock. This probe is local
only and must not be published as production instrumentation.

A normal-profile remembered Home login runs95seconds after STATE_STARTED, with
cold derived previews preserved privately and compressed data retained. Selected
Spatial75/automaticEDR/High2/far160 match prior runs; interpolation is temporarily
OFF. Home and actual successful PNJ decoding are verified. The Mac remains locked
and the window maximized1728x958; native fullscreen, active Midday/effectiveHDR and
physical presentations are unverified. These limits prevent whole-viewer quality
or FPS claims, but the recorded admission branches/operands identify this run's
queue constraint directly. No compile/profiler/capture process competes with it.

Canonical tools/metal/build.sh configure/build passes; the affected
llcommon_tests/alnativeframebudget_test passes6,301assertions/62cases. A private
actual-budget-owner ASan/UBSan control passes denial operands/categories,
retirement, CSV columns/ring overflow, disabled output and existing-file refusal.
App/source/PNJ/SDK/minOS/notice and strict signature checks pass. An initial static
verification rejected a mistyped requested SHA; the corrected exact Git SHA passes.

CSV has5,646rows:5,645records plus a final summary; none overwritten. Backlogged
frame IDs exactly equal refused frame IDs. The viewer quits normally with
safeQuit/atexit evidence, no ERROR/FATAL, and balanced upload retirement. Content
HTTP/material failures remain separate from admission. Original PNJ previews,
preferences (including stored interpolation) and the original70235 login-screen
viewer are restored; PID62017/watch62018 monitor that preserved app, without the
probe environment. No live new-world or newer-app visual acceptance is claimed.

Private evidence: issue-157-tail-cause-20261221/RESULT.json, runtime/probe-home-01
CSV/log/watch/receipts, metric-audit/ and timeline/. Raw account/location/assets
remain private. No new source push, merge, limit change or release is performed.

## Remaining boundary

Analysis is complete for the measured admission constraint. A follow-up change
would need a bounded comparison of higher/adaptive per-frame allowance while
retaining inflight/memory/lease/cancellation protections, then assess load progress
alongside real-frame cadence and responsiveness. The current evidence supplies
no measured prediction for that policy change. PPD864 cache accounting remains
independent and unfixed.
