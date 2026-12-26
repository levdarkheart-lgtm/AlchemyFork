# Alpha18 — owner-authorized release dispatch

Owner explicitly requests the GitHub release after the ordered three production
promotions. All are merged, with expected-head guards, on15December2026:

| Scope | PR | Merge |
| --- | --- | --- |
| Always-on shader arrays/Aurora | [128](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/128) | fabd00e8b4 |
| Automatic MetalFX Temporal pool fixes, not Aurora | [129](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/129) | 6ccbea2223 |
| Remove Half SSAO/coarse meter/projector batching | [131](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/131) | 936b9a7715 |

Issues127/125/130 are closed. Main is synchronized at
`936b9a7715bd4599f0fb52e76552f95ec82240d9`; merged trees equal their reviewed
heads. Required/applied branch rules were absent at each merge; optional hosted
checks were pending, not represented as passes. Local canonical builds, scoped
GPU/CPU, portable, source/ABI, app/signature and retained baseline-failure results
are recorded in the three task ledgers. Retirement core781fe534ac passes all12
focused checks; no general performance or whole-product completion claim.

Actual command:

```sh
gh workflow run tag-release.yaml --repo levdarkheart-lgtm/ReziumViewer \
  --ref main -f source_ref=936b9a7715bd4599f0fb52e76552f95ec82240d9 \
  -f alpha_number=18 -f channel='Alchemy Native Preview' -F publish=true
```

Dispatch accepted exit0. [Run49592166350](https://github.com/levdarkheart-lgtm/ReziumViewer/actions/runs/49592166350)
was queued as observed16:40UTC, with exactsource936b9a7715 and alpha18 in its
display title. It is now completed/success. The public prerelease
[26.4.0.70022-alpha18](https://github.com/levdarkheart-lgtm/ReziumViewer/releases/tag/26.4.0.70022-alpha18)
was published18:25:24UTC (verified with the actual run and release APIs). Existing releases/tags/runs were checked first: highest release17,
no alpha18 tag or queued predecessor. Hosted package/upload completion is established by that run and publication;
no downloaded-package local runtime or independent signing/provenance audit is
claimed. No prior tag was moved.

Private dispatch/input/state receipt: production-promotions-20261215. No raw
evidence is published. Unaccepted interpolation repairs are excluded from this
source/release. Owner's next instruction is resuming those repairs locally after
reconciling accepted main; original checkpoint24a81ad4a6 remains untouched.
