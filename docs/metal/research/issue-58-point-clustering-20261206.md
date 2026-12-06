# Issue 58: conservative point-light clustering prototype

## Scope and baseline

[Roadmap 57](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/57) contains
16 separate items. This investigation starts its first P1 item,
[issue 58](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/58), from main
`7101b076afacf38242df26d15cb73d31b70e45ab`, including accepted PR 84.
The application source tree is `a5ebc5c8ea4b54663aab2410ec212b191d51efcb`.
No production renderer, shader, preference or build wiring has changed.

The prototype bins only ordinary bounded point lights in stable original order.
It decodes material inputs once per covered pixel, evaluates the original light
equations, and preserves each old draw's scale, radiance clamp and FP16 store.
Tile overlap is conservative; an additional exact half-open rectangle check
preserves each original scissor. Inside-camera lights retain ordinary groups of
at most 16. Projectors, base/sky order, light selection, budgets and persistent
G-buffer attachments are retained contracts.

The accepted main pass already combines base, sky, points and projectors.
This is not another pass-fusion or memoryless-G-buffer implementation. Historical
#46 Home active intervals put points below base and projectors; those intervals
are neither current isolated costs nor an additive frame-time budget. No largest
bottleneck or FPS gain is inferred from that evidence or the HUD label suffixes.

## Executed correctness gates

All native work below ran on the physical Apple M1 Max with Xcode 27.2 and
macOS 27.2.1. No viewer was launched or scene recording repeated.

| Gate | Actual result | Limit |
| --- | --- | --- |
| Host doctor | Exit 0; ARM64, unified memory, Apple 7 | Not application validation |
| Stable conservative CPU bins | 41,868 checks pass with ASan/UBSan | Private reference; not completion-owned GPU publication |
| Initial hardware blend oracle | Ordinary half casts fail 46/69 cases; pre-half-source model fails 31/69 | PPD-793 records these failures before repair controls |
| Local explicit conversion | 71 cases / 9,940 raw half components match exactly under production Fast+preserveInvariance and Safe controls | Finite fixture on this device/compiler |
| Actual point shader | 60 cases / 4,768,232 RGBA half components match the frozen accepted shader exactly | Private standalone consumer; not production transaction/lifetime proof |
| Recompiled original control | Same 60 cases have zero differences from the frozen library | Prevents attributing a compiler/library change to clustering |

The blend model that passed is
`RTZ16(float32(existing half destination + full-float fragment source))`
after **each original bounded draw**. Ordinary `half` conversion rounds
differently; pre-rounding the source also fails a finite positive discriminator.
The candidate uses a local integer conversion. Global math flags and image
tolerances are unchanged; a macOS 27-only global rounding option was diagnostic
only. This is observed behavior, not a universal Metal blending guarantee.

The actual-point test uses the accepted library's real 512×512 RG16Float BRDF
kernel, shader-readable D32FloatS8 depth, both RGB10A2Unorm and RGBA16Unorm normals,
and the unchanged full-screen vertex shader. Coverage includes legacy/PBR,
HDR/classic scaling, forward/reverse Z, sky rejection, odd edges, zero/one/many
lights through 257 overlaps, bounded plus 17 inside lights, bright finite clamps,
subnormal initial color and whole-ordinary fallback on a forced byte-budget
decline. Both 1024×576 positive mixed-material planes match exactly. Candidate
draws actually execute in 54 cases; 54 cases change RGB from the initial color.
Fifty cases demonstrate both candidate execution and positive lighting; four
candidate draws intentionally exercise sky rejection. Nonzero destination alpha
is preserved. API and Shader Validation are enabled
and commands complete without runtime error. Depth/stencil is initialized in a
separate pass and sampled by these point passes; it is not also attached to the
accumulation pass. This does not prove carried main-pass depth/stencil, base/sky
prefix fetching or visibility-query behavior.

The CPU builder checks range/index/count arithmetic, bounded allocation and
stable membership against an independent pixel-enumeration oracle. Unknown
coverage includes the light. The private rectangle-only record is 16 bytes;
the production light record is 48 bytes and must be accessed with its real type.
Physical allocation failure and production resource cancellation are not proved
by the CPU reference.

## Cost and integration gate

Cost collection is pending. No candidate default, production policy, live FPS
benefit or cross-device qualification follows from these correctness results.
The next comparison includes bin preparation, allocation/upload, encoding,
complete command GPU execution and retirement, with sparse/few-light and
inside-only adverse controls. A synthetic win alone cannot select the product.

Before any shared integration, prepare optional bins and their PSO before the
existing native lighting prefix. Publish immutable data through the exact
command-completion owner. Restore the ordinary additive PSO for inside lights
and projectors. An actual binding/draw failure must cancel the transaction;
never replay ordinary points over partial candidate output. Resize, concurrent
pending frames, cancellation, reload, downstream readers and whole-frame costs
remain required production gates. A failed gate permits rejection of this
candidate, not a claim that every clustered approach is impossible.

## Evidence identity

Private raw results, sources, commands and failure receipts are retained under
`artifacts/metal/issue-58-20261206/` in this worktree. The accepted builtin library
SHA256 is `26c5f7732e335bed9a70249869169c789fef92840c641198d0523aba860d6e82`;
the unchanged builtin source SHA256 is
`091ed20d445cd5c850b57e3abc8007c6084969946d8625f244d94ccf12e8f5ed`.
The final production-matched blend report SHA256 is
`3423690a2fcdb4fc6f2c6b7570ebc364306b85e0035938042ca07670446cec2b`.
Independent review verifies its raw totals, changed pixels, bindings, command
completion and validation. Initial failures and the corrected private output
directory collision remain documented; no SDK getter defect was established.
The actual-point result SHA256 is
`882540ac671fd8156c711fce3e6bd7dd69266d24fb1fb5013259d4e9b5fd38f2`;
its generated candidate-only shader SHA256 is
`836a4a8859a07a7597d9ecdd174e17e81b0e41f91d0852f01f0a2046772c399a`.
Its host fixture has default host deployment 27; the shader is compiled with
Metal 3.1, Fast math and preserveInvariance. Runtime observation on macOS 27 does
not establish deployment-floor or other-device validation.

See the [work ledger](../work/active/issue-58-clustered-point-lighting.md) and
[PPD-793](../POST_PORT_DEFECTS.md#ppd-793--private-clustered-light-blend-models-differ-from-actual-rgba16float-blending).
Proposed work stays local pending owner acceptance. Issues 43/56 and the other
roadmap children are separate.
