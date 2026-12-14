# Issue 67 — temporary MetalFX frame interpolation trial

Owner selected a default-off on/off experiment at Home around 24–26 real FPS on
2026-12-14. This does not authorize publication, merge, release or replacing an
active viewer. The main Temporal animated-texture task remains separate.

## Source and ownership

- Isolated branch `codex/issue-67-frame-interpolation`, from `origin/main`
  `dd766e9deb78b293d6740262fe630a3f4025cc70`.
- The saved/default-false setting and Develop → Rendering entry originated in
  helper commit `43e1b6b9730e104510e1c9ea9da82d7ff76a1422`, integrated as
  `8bf6629083e90c0903a77783c8b06a445b48b714`.
- This separate experiment does not include the unmerged issue 123 sharpening
  review branch and is not an equivalent replacement for owner build 69952.
- No changes to the main checkout, personal profile, owner camera, credentials,
  running application bundle or Temporal 125 source. Parent owns shared ledgers.

## Bounded implementation

`RenderMetalFrameInterpolation` is saved, default false. It consumes only a newly
submitted ordinary Temporal/Aurora world with coherent raw motion/depth; other
modes/views remain real-only with a stated reason. It preserves the selected
reconstruction and SDR/EDR output. Actual submitted world IDs, camera, projection,
raw input jitter, seconds and exact backing leases are copied at the real-world
producer. The budget frame serial is distinct from `gFrameCount`.

The existing ordered UI owner uses MetalFX's composited-UI input. A native
intermediate and the real composed frame are copied to two distinct ordinary
CAMetalLayer drawables on the existing UI command. No display-link, new GPU queue,
simulation tick, exposure history or reconstructed real-frame history is added.
`afterMinimumDuration` holds the previous drawable; the requested interval is half
the measured real-world interval, not a fictional higher input frame rate.

Actual color target, raw motion/depth target, generated target and outer budget
credit remain owned through their command and drawable callbacks. The dedicated
admission lane has one generation per actual real frame, two in flight and
128/256 MiB logical destination caps; memory pressure, drain and invalid plans
fail closed. Main-busy state alone does not veto the owner's 25 FPS experiment.

The two observed startup pass-through calls remain real-only. Warmup resets with
descriptor/context/depth convention, abandoned commands and observed GPU failure.
Exact retained UI redraws preserve history without generating. Late presentation
callbacks cannot activate a newer toggle/reset epoch. Diagnostics distinguish
requested/warmup/suspended/awaiting/active, real/generated submissions, actual
positive presentation callbacks, drops and actual/target pair intervals. Positive
callbacks explicitly remain **pacing unverified** pending a visible run.

## Physical evidence retained privately

Host: Apple M1 Max, ARM64 macOS 27.2.1, Xcode 27.2. The classic descriptor's actual
`supportsDevice` predicate is true. Both RGBA16F and BGRA8 descriptors construct.
These construction probes encoded/submitted no commands.

Private evidence root:
`~/.codex/private/alchemy/issue-67-frame-interpolation-20261214/`.
Raw evidence is not published. All bounded native runs below used Metal API and
GPU validation; their logs contained no validation failures.

| Check | Observed result and limit |
| --- | --- |
| Initial two-call SDR/EDR × UI fixture | Signal health finite and highlights/UI preserved; moving feature stayed at current frame. The two presented callbacks had time 0, so physical presentation failed. |
| Corrected content/matrix/window fixture | Same short-sequence pass-through; owned window occluded. No paired display retry was accepted as proof. |
| Explicit previous-color two-call control | Native property readback true; 0 changed pixels from current. Still failed genuine-image gate. |
| Reset plus five coherent pairs at 25 FPS and 60 FPS | First two calls were pass-through; steps 3–6 generated changed images with centroids between the real controls at both rates. No low-FPS API cutoff was observed. |
| Strict ±1 pixel ideal-centroid bound | Final step failed at both rates (observed 156.837 versus ideal 155.5). This failure is retained, not waived or relabeled as image parity. |

The final delta-control source SHA256 is
`87a5e24d3a68afdee671f81b0fcb84471d6e36519277161bce9333a714f2621e`;
its executable is
`d71127febf1e2ebb06a7710243bb1aa03c1690b36fcd384945bfb1e3d99aa0a3`.
It ran 12 tiny native encodes in 0.203 s, no window or display work. The coarse
health observations do not prove midpoint parity, viewer speedup or latency.

SDK/default correction: on this actual host content dimensions already default
to the input extent, disproving the earlier zero-content suspicion. In contrast,
`requiresPrevColorTexture` read false despite the SDK header describing true;
the adapter explicitly sets true where the property exists. That correction did
not by itself explain the first two pass-through outputs.

## Qualification and material limits

- Doctor, canonical fresh configure and the final source-pinned own-tree build
  passed for `alchemy-bin`, `llcommon_tests`, `almetal_tests` and
  `alnative_graphics_preferences_tests`, with six workers and the qualified
  dependency cache selected explicitly.
- Standalone compiler checks passed for the adapter, bridge, UI renderer and
  focused native transaction test. These are not GPU execution of the wrapper.
- Canonical `llcommon_tests/alnativeframebudget_test` passed (all cases in the
  file, including the five new interpolation cases). An initial case-name regex
  selected no tests and exited 8; it is retained separately from the corrected
  file-level invocation. Graphics-preferences ASan/UBSan fixture passed 631 checks.
- Harness and final strict owned-API audit passed. Both canonical CPU CTests
  passed again against the final code. After the parent's explicit GPU release,
  `almetal_tests/almetal_frame_interpolator_test` passed295,038 assertions in one
  case under confirmed Metal API/GPU validation, with no validation failures.
  CTest time was0.17s; the independently55s-bounded invocation completed in0.655s.
  Six native encode calls/five submissions exercised two seeds, third ready,
  precommit refusal, meaningful last-color/output alias negatives, abandon/reseed
  and stream reset. The fixture used private RGBA16F color/UI/output,
  128×72 motion/depth →256×144 color, finite forward depth and zero jitter.
  This is transaction/finite-output evidence, not visible pacing or image parity.
- Physical visible paired order/spacing, bounded drawable backpressure and
  latency remain unverified. No viewer FPS improvement is claimed.
- The direct moving-feature fixture used finite forward depth and zero jitter.
  The viewer's reverse/infinite projection, reconstructed color plus raw jittered
  depth/motion, static/pan output and transparent/world UI require a visible check.
  Apple's jitter property documentation does not by itself settle this standalone
  reconstructed-color pairing. Raw input jitter is a candidate convention, not a
  qualified claim. Normal EDR and selected reconstruction are not turned off.
- Composited UI cannot perfectly undo arbitrary blending; moving transparency,
  animated textures, disocclusion and camera motion are quality risks to inspect.
- New host consumer/credit/callback allocations remain in this crude path. The
  owner's no-new-per-frame-allocation acceptance gate is **unpassed**, as are
  final quality/default acceptance. Target allocation is bounded by the pool and
  admission; this is not a claim that the whole trial is allocation-free.
- Owner reference is default-off. No push, merge, release, owner-app launch or
  default flip has occurred. Temporal capture has priority over GPU execution.

## Local candidate — not launched

Code source: `fd7215a501c955a95af931417689111fe4fb8a03`.
Later task-record-only commits do not change that compiled app code identity.
App: `build-Darwin-ninja-os-arm64-issue67/newview/Release/Alchemy Frame Interpolation Experiment.app`,
version 26.4.0.69941, bundle ID
`org.alchemyviewer.viewer.frame-interpolation-experiment`.

The native property guards preserve compilation against older SDK headers;
actual SDK26.4 compilation was not run. Infinite projection is real-only without
SDK/runtime27 exact matrices. The ordinary main stream's real world serial may
restart, so only exact retained backing identity classifies a UI redraw; an ID
collision cannot suppress a reset transaction.

`verify_app.sh` checked 346 Mach-O slices, with 0 non-ARM64 slices. Deep/strict
codesign verification passed; signature is ad-hoc, not Developer ID/notarization.
Executable UUID: `3D28F163-BBC3-38A8-B09F-DF2D6B91B2F8`.
Executable SHA256:
`c0eda7cf514d2dbf978086e7b687db211202a060db8872bae0614b9bb21b955d`.
Built-in metallib SHA256:
`c91fd109e06f62ff13381d0b40769c1cbfc58633cf0c067da1c52beb3071fc7c`.
Full commands, build logs and artifact receipt remain private under the evidence
root above. No viewer run means actual runtime decoder/log identity is still
unobserved; the canonical build consumed its CMake-verified OpenHTJ2K receipt.
The prior unlaunched source08da/version69938 receipt is preserved separately;
that artifact was superseded by SDK/stream-reset follow-ups.

One early ad-hoc surface syntax check lacked the SDL dependency include and
failed; the later canonical configured builds compiled the surface successfully.
The corrected alias negative control uses the last submitted color for both
current and previous, so the existing previous-world identity check would pass
without the new alias guard. The test binary SHA256 was
`5f60d0caeacd9d1da0d2271e92dc2517b28a34be625a3e18a46fa1043d197f98`;
its later validation run passed. Viewer remained closed and no display work ran.

Next: keep the app closed until the separately coordinated owner trial. In that trial,
verify actual positive generated/real presentation counts and spacing in the
visible normal EDR view, then static/pan quality and real-vs-display FPS. The
advanced graphics resolution-status tooltip and five-second Metal log report
expose the distinct counters; the ordinary viewer FPS remains the real rate.
