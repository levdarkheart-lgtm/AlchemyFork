# Issue #13 — Cached-object admission under a stationary camera

[GitHub #13](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/13) · PPD-642.
The review branch starts at `fd7aa4611c17d413ec4dba0f0d4171943ced5486`
on `codex/apple-silicon-metal`, after approved issues #9, #11 and #12.

## Adaptation

| Alchemy reference | Native viewer behavior |
| --- | --- |
| `092f20df360a` | Record the last actual front traversal. Skipped and back-sphere culls do not change it. Consume ready results before the LOD refresh decision. A refresh can be queued without deferring admission of a group already seen. |
| `3749104d522c`, `8db279c90a` | A camera inside the region-shifted group bounds releases the obsolete answer. Reuse the existing conservative subtree discard and retain frustum, range and projected-size checks. Refusal frees the request and the next front cull can admit conservatively. A new query is eligible after one existing cache LOD period, independently of the group hash. |
| `5605b2ee8bba` | During a due retest, retire the parent's stale hidden bit without invalidating child tickets. Still hide a group with a newly completed zero result and hold the retesting group's own objects during that visit. |
| `cee10e24ca16` | Count only successful creation as cull-history progress. Failed attempts still consume the existing attempt quota and time allowance. |

The native query still uses `ALQueryTicket` and `captureMetalVisibilityQuery`.
A capture refusal releases the local, unproduced ticket and leaves no pending
answer. Pool refusal and the profiling guard use the same cache backoff.
Ordinary region cleanup clears queued requests without recording a refusal.
The existing pool retirement, submission/cancellation and conservative
expired/discarded result handling still use the native pool. The stale-parent exception
is local to cache front traversal. World and shadow culls retain their own
parent rules. Object creation uses the existing attempt quota and region ownership.

## Verification

The production-method fixtures control cull frames, camera bounds, query
responses and packed inputs. The native lifecycle tests exercise real Metal
submission and resource lifetimes separately. In-world scene convergence and
appearance remain pending review. Verification covers correctness.

Against `fd7aa4611c`, the ASan/UBSan admission fixture fails 21 of 5,887
checks. Application source `fa1213788db8ce880c28babe8bc932fda2f3d30a` passes all 5,887.
The cases cover quiet front-cull gaps, ready answers on refresh frames,
strict hidden parents, due retests with ready descendants, repeated camera
entry with a pending ticket, frustum rejection, native slot refusal,
capture failure and an unavailable producer. The recovery fixture changes
from one failure to zero across 89 checks. It covers refusal-only work and
successful creation followed by refusal with the existing throttle active.

Local logs are under `artifacts/metal/issue-13-cache-visibility`. The live
review is to revisit a loaded area with a stationary camera and check cached
objects converge without panning. PPD-475 covers prior native-result handling.
Earlier missing Club geometry still has no confirmed attribution.


## Native validation and Release candidate

On Apple M1 Max, macOS 27.2.1 and Xcode 26.6, all 15 selected Release CTest
suites passed. They cover cache recovery and admission, persistent cache
identity, glTF fetch and split faces, texture cache writes, query pool
retirement, native generation leases, frame completion, resource planning
and shadow capture/publication. GPU suites used API and shader validation.

The bare query diagnostics and lifecycle runner reproduced open PPD-629
against the integrated prerequisite build. Its SDK-default source compilation
rejects `coherent` in the existing builtin. Running the same tests with
`almetal_builtin.metallib` in a private test bundle exercised the same library
loading path as the viewer. Both the prerequisite and review runners passed
all eight cases and 1,337 assertions, including expiry, cancellation and
result-ring reuse, with API and GPU validation.

- Local build 26.4.0.69576 uses application source `fa1213788db8ce880c28babe8bc932fda2f3d30a`.
- Executable SHA-256 `58c1ca65f40641062d092d2ecf7abe77db2f998941e4647016ecb10ea369461c`.
- Builtin metallib SHA-256 `e8dbb23be140015875b36164f7c5e6ede8f2c7b0d39e80d6920c6bdc8196ef0b`.
- The Release build used `cmake -S indra -B build-issue-13` and
  `AL_METAL_BUILD_DIR=build-issue-13 AL_METAL_JOBS=12 tools/metal/build.sh build`.
  The executable embeds the exact source and links the OpenHTJ2K 0.27.0 decoder.
- The strict GL source audit and documentation harness passed.
- `tools/metal/verify_app.sh` checked 346 Mach-O slices, all arm64. The
  review app passed deep, strict verification of its ad-hoc signature.
  The in-world check remains with review.

## Integration

On 2026-11-29 the owner approved `1c5bce62c10a4ef15565ef4796dd49369c440909` for
integration into `codex/apple-silicon-metal`. The branch fast-forwarded from
`fd7aa4611c`. Build 69576 remains the source-pinned candidate for a stationary
revisit in-world.
The merged source passed the admission and recovery sanitizer fixtures again
with 5,887 and 89 checks, respectively. The documentation harness also passed.
