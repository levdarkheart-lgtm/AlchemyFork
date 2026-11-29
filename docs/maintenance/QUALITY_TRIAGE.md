# Initial selected-finding triage

Actual native scan: source `9cdc33c00aeb94001c223ebab2f84e4e2cecbe63`,
`indra` tree `04000b8aefc9c36d8832422bb139ddf6105739ae` (identical to accepted
045df56bc3), clean source. LLVM 23.1.6,149/149 TUs,9 selected inherited findings,
0 parse/timeout failures. [Baseline](../../tools/quality/baseline.json) retains exact
paths/lines, messages, fingerprints, scope/check hashes and coverage.

An initial inventory saw LLVM23.1.3; the actual scan used23.1.6. The baseline and
current quality guide pin the actual tool, not that earlier assumption.

| Emissions | Finding | Source disposition | Specific next action |
| --- | --- | --- | --- |
|1 | `llprocessor.cpp:868`, StackAddressEscape | **PPD-668 confirmed conversion defect.** Lines857–861 cast narrowed `&value` pointers to integer addresses. No dangling dereference is demonstrated. Available current-Mac sysctls returned8-byte128/4194304/24000000 for cacheline/L2/timebase, with cpufrequency absent; those queries do not exercise the bad branches. | Inject1/2/4/8-byte successes and failures, reproduce conversion, then select a focused repair and processor CTest. |
|3 | `llcallbacklist.cpp:196/239/262`, NewDeleteLeaks | Normal-path leak unconfirmed. Repeating callback ownership transfers to `gIdleCallbacks`; done callbacks delete themselves, and `deleteAllFunctions`/`delete_if_shim` dispose pending shims during viewer cleanup. Event timers register through `LLInstanceTracker` and delete when `tick` returns true. The analyzer does not model these asynchronous lifetimes. | Extend focused capture-destructor tests to repeating-done, timer one-shot completion and periodic false→true completion; separately examine exception/shutdown timer ownership. |
|2 | `llthreadsafequeue.h:335/403`, use after forwarding/move | Current warning appears path-insensitive: failed `push_` returns before consuming the payload, while successful insertion immediately exits the retry loop. No current failed-push consumption was demonstrated. | Capacity-one move-tracking fixture: full/spurious wakes, drain, timeout/close and successful insert; verify payload consumed exactly once. |
|2 | `llcond.h:151/246`, predicate forwarding | `std::forward` itself does not move. Current scalar wrappers use non-consuming lambdas; no failing current caller was identified. Destructive rvalue-qualified callable support is a separate contract question. | Multi-wakeup/timeout stable-capture fixture; explicitly decide supported callable contract before changing invocation semantics. |
|1 | `llcorehttp/examples/http_texture_load.cpp:323`, request leak | Nonshipping compiled example, selected by the HTTP owner-family prefix. Potential leak remains unproved; do not describe it as a viewer leak. | Inspect example request/callback teardown and reproduce in its own bounded example test before selecting repair. |

The9 findings are visible baseline debt, not9confirmed viewer defects. PPD-668 is
normal open maintenance work; other findings retain their proof gaps here instead
of speculative mass tracker issues. No warning is suppressed and no runtime fix,
formatting sweep or modernization is included in the transition.

The scope covers common/HTTP/filesystem/image C++ owners and selected message,
viewer, window and decoder files. It excludes most viewer/renderer TUs,
Objective-C++, MSL, generated/test/vendor sources. Header findings reached by the
selected TUs are included. Expand intentionally with measured coverage and
reviewed baseline changes; this is not whole-repository analysis or GPU proof.

PPD-670 corrected command context after the first f6 scan: the final baseline
selects the shipping `llimage.dir` command for llimageworker and explicitly
excludes787test-target entries. The same9normalized findings remain; the older
source-context receipts are retained privately with the transition evidence.

Final fresh onboarding separately identified PPD-673: the unsupported-size warning
omits the locally available queried key and returned size. Its actual runtime
occurrence is unproved. A future CPU-info task can exercise that warning alongside
the narrow-width fixtures while keeping it distinct from PPD-668's conversion.

After the external approved native update, the normal9cdc gate retained the same
9findings with0new/parse failures before refreshing baseline provenance. This
updates current source/coverage identity without accepting new findings. Initial
7f/f6/0496 records stay retained; the final metadata source is current-native0400.
