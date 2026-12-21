# Home 16 / 32 / 16 upload-allowance comparison

## Decision

Doubling the per-frame count is a faster-loading candidate with a temporary
frame-cadence tradeoff. Keep the ordinary16 default; preserve32 locally for
review. This is not a measured free performance win and does not qualify an
always-on production change. No new source push, main merge or release occurs.

## Same-executable result

| Metric | A16 | B32 | C16 |
| --- | ---: | ---: | ---: |
| First FIFO zero sustained for10s, seconds after arrival | 27.89 | 20.03 | 28.38 |
| Upload posts, arrival0–60s | 11,507 | 11,602 | 11,595 |
| Admitted logical input, arrival0–60s, bytes | 4,570,572,010 | 4,800,084,330 | 4,880,417,898 |
| FIFO-nonempty mean outer interval, ms | 33.79 | 37.60 | 34.29 |
| FIFO-nonempty p95 outer interval, ms | 50.81 | 58.19 | 51.04 |
| FIFO-nonempty intervals above50ms | 5.77% | 10.00% | 5.77% |
| Settled45–75s mean outer interval, ms | 39.98 | 40.48 | 39.72 |
| Final admitted = retired operations | 12,366 | 12,457 | 12,449 |

B drains the bulk pre-upload FIFO about8.1seconds/28.8% sooner than the two16
controls' midpoint. Arrival text has one-second timestamp resolution; the
per-frame trace is precise but does not make that anchor precise. Work is close,
not identical: B has0.44% more posts and1.58% more logical input than the control
midpoint; C input bytes are6.78% above A. Operations include refinements and UI;
they are not unique scene assets or visible-completion counts.

The faster arm also has longer intervals while its FIFO remains nonempty:
mean37.60ms versus control midpoint34.04ms (about10.5% longer), p9558.19ms versus
50.93ms. Intervals above50ms rise from about5.8% to10.0%. The fixed0–30s mean is
38.02ms versus33.83ms (12.4% longer). Settled timing differs much less:
40.48ms versus39.85ms, about0.63ms/1.6%, in this one sandwich.

## Check the earlier-quality confound

A faster load renders more complete/heavier content earlier; a fixed clock
window alone can therefore mislabel quality convergence as extra upload cost.
A supplemental read-only reduction matches cumulative upload-post and logical-byte
progress. The B mean remains8–23% above the control midpoint in adequately sampled
post-progress bands (at least66intervals per arm). Byte-progress matching also
retains longer B means. Earlier post-quiet frames alone do not explain the gap.

B sends larger bursts: in the4,000–6,000post band, about21.2uploads/17.8MiB per
interval versus14.2uploads/10.7MiB controls. Pending-publication peak increases
from32to64 while actual upload-credit peak stays32. This is consistent with
more work clustered into each interval; progress proxies do not isolate that
cost from earlier heavier content or different asset order. No permanent FPS
or measured input-latency regression is established.

## Which gate replaced the count limit

For arrival0–60s, per-frame refusal-operand partitions are:

| Already-binding frame constraint | A16 | B32 | C16 |
| --- | ---: | ---: | ---: |
| Count allowance | 679 | 301 | 682 |
| Next texture does not fit frame bytes | 65 | 99 | 77 |
| Independent inflight/other | 4 | 26 | 7 |

The hard bounds stay32MiB/frame,32uploads/64MiB inflight. B encounters more
inflight refusals and larger byte bursts as expected after relaxing only count.
All three have zero elapsed-creation exits, no memory denials, no synchronous
fallback, no create retries and balanced retirement. No quota, byte or
retirement safeguard was removed to obtain the loading improvement.

## Source, protocol and validation

Main632ce6150eecfa49333382cacfa606947a42423d remains unchanged. Local branch
codex/issue-157-upload-allowance retains required PNJ and the fixed-buffer probe.
App70253/source7ea692a157b047355cefa054b4ac3b16a4a79284, executable SHA256
37d2ba8e97f62823d1fc4b1ae9aa1b4fbc013e161cbaf17885d1dddbd9b43efd, is identical
in all three arms. Startup-only ALCHEMY_TEXTURE_TAIL_UPLOAD_COUNT selects exact32
only with the private recorder enabled; absent/16/invalid/no-recorder stays16.
Custom budget owners retain their constructor contracts. No per-frame settings
lookup, new mutex or per-frame file writes are added.

Three fresh normal-profile remembered Home logins run95s after STATE_STARTED,
with PNJ previews reversibly preserved while closed and compressed cache retained.
Actual CSV limits prove16/32/16 and unchanged byte/inflight bounds. Actual PNJ,
Home, selected Spatial75/automaticEDR/High2/far160 and runtime interpolationOFF
are verified. No camera pose or avatar count is recorded. The locked Mac remains
maximized1728x958; native fullscreen, active Midday/effectiveHDR, physical
presentation and controlfeel are unverified. These are queue/outer-loop timings,
not a claim that the whole visible scene loads29% sooner or displays more FPS.
A10s completely quiet native pipeline is not observed: isolated publication
continues beyond bulk FIFO drain. Content failures are separate:42Http_403
mentions (not unique assets) in every arm; no ERROR/FATAL, safeQuit in all three.

The initial private sequence wrapper did not catch process_token's exception
on a normal exit after A16. It was corrected, then resumed and qualified the
already-complete A trace without repeating or replacing it. The comparison
continues B32/C16 unchanged; all watcher/CSV guards pass. Capture rows are
5,676/4,975/5,309, with final summaries and no overwritten records.

Canonical tools/metal/build.sh configure/build and the affected CTest pass
6,301assertions/62cases. A private actual-owner ARM64 ASan/UBSan control passes
11startup/freeze/fixed-bound cases. The reducer passes10private failure/positive
checks and reproduces the previous actual16 trace. App verification checks
346ARM64 files, source/PNJ/SDK27.3/minOS26/notices and deep strict ad-hoc signature;
strict source audit scans3,679files with0blocking/925informational. No physical
rendered pixel comparison is claimed for this policy-only experiment.

A durable signed copy is preserved at
/Users/dekstroza/Applications/Alchemy Upload Allowance Review 70253.app; it opens
with16 unless started with the explicit private comparison environment. Do not
mistake a Finder launch for the32 arm. The original70235 login-screen viewer,
PNJ previews and stored interpolation choice are restored: PID75453/watch75454,
with both diagnostic/count environment variables absent. Stored interpolation
remains1; no restore write was needed. Original app reports actual PNJ and no
ERROR/FATAL. Its source is the preserved ca6b166e379e, not the experimental build.

Private evidence: issue-157-upload-32-20261221 contains app/compile/test receipts,
runtime/{A16,B32,C16} CSV/log/watch and guards, analysis/completed-comparison and
analysis/matched-progress. Raw accounts/assets/locations stay private. Future
publication must remove the temporary recorder/startup selector and requalify
whichever actual policy is owner-accepted; these probes are not shipping code.
