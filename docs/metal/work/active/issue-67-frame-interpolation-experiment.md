# Issue 67 — temporary MetalFX frame interpolation trial

Owner selected a default-off on/off experiment at Home around24–26 real FPS on
2026-12-14. This does not authorize publication, merge, release or replacing an
active viewer. The main Temporal animated-texture task remains separate.

## Source and ownership

- Isolated branch `codex/issue-67-frame-interpolation`, from `origin/main`
  `dd766e9deb78b293d6740262fe630a3f4025cc70`.
- The saved/default-false setting and Develop → Rendering entry originated in
  helper commit43e1b6b9730e104510e1c9ea9da82d7ff76a1422, integrated as
  `8bf6629083e90c0903a77783c8b06a445b48b714`.
- This separate experiment does not include the unmerged issue123 sharpening
  review branch and is not an equivalent replacement for owner build69952.
- No changes to the main checkout, personal profile, owner camera, credentials,
  running application bundle or Temporal125 source. Parent owns shared ledgers.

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
128/256MiB logical destination caps; memory pressure, drain and invalid plans
fail closed. Main-busy state alone does not veto the owner's25FPS experiment.

The two observed startup pass-through calls remain real-only. Warmup resets with
descriptor/context/depth convention, abandoned commands and observed GPU failure.
Exact retained UI redraws preserve history without generating. Late presentation
callbacks cannot activate a newer toggle/reset epoch. Diagnostics distinguish
requested/warmup/suspended/awaiting/active, real/generated submissions, actual
positive presentation callbacks, drops and actual/target pair intervals. Positive
callbacks explicitly remain **pacing unverified** pending a visible run.

## Physical evidence retained privately

Host: Apple M1 Max, ARM64 macOS27.2.1, Xcode27.2. The classic descriptor's actual
`supportsDevice` predicate is true. Both RGBA16F and BGRA8 descriptors construct.
These construction probes encoded/submitted no commands.

Private evidence root:
`~/.codex/private/alchemy/issue-67-frame-interpolation-20261214/`.
Raw evidence is not published. All bounded native runs below used Metal API and
GPU validation; their logs contained no validation failures.

| Check | Observed result and limit |
| --- | --- |
| Initial two-call SDR/EDR × UI fixture | Signal health finite and highlights/UI preserved; moving feature stayed at current frame. The two presented callbacks had time0, so physical presentation failed. |
| Corrected content/matrix/window fixture | Same short-sequence pass-through; owned window occluded. No paired display retry was accepted as proof. |
| Explicit previous-color two-call control | Native property readback true; 0 changed pixels from current. Still failed genuine-image gate. |
| Reset plus five coherent pairs at25FPS and60FPS | First two calls were pass-through; steps3–6 generated changed images with centroids between the real controls at both rates. No low-FPS API cutoff was observed. |
| Strict±1pixel ideal-centroid bound | Final step failed at both rates (observed156.837 versus ideal155.5). This failure is retained, not waived or relabeled as image parity. |

The final delta-control source SHA256 is
`87a5e24d3a68afdee671f81b0fcb84471d6e36519277161bce9333a714f2621e`;
its executable is
`d71127febf1e2ebb06a7710243bb1aa03c1690b36fcd384945bfb1e3d99aa0a3`.
It ran12 tiny native encodes in0.203s, no window or display work. The coarse
health observations do not prove midpoint parity, viewer speedup or latency.

SDK/default correction: on this actual host content dimensions already default
to the input extent, disproving the earlier zero-content suspicion. In contrast,
`requiresPrevColorTexture` read false despite the SDK header describing true;
the adapter explicitly sets true where the property exists. That correction did
not by itself explain the first two pass-through outputs.

## Qualification and material limits

- Doctor, canonical fresh configure and initial own-tree app/CPU build passed.
  Integration was finalized during that initial build, so a final source-pinned
  rebuild and app identity remain to record before any launch.
- Standalone compiler checks passed for the adapter, bridge, UI renderer and
  focused native transaction test. These are not GPU execution of the wrapper.
- Canonical `llcommon_tests/alnativeframebudget_test` passed (all cases in the
  file, including the five new interpolation cases). An initial case-name regex
  selected no tests and exited8; it is retained separately from the corrected
  file-level invocation. Graphics-preferences ASan/UBSan fixture passed631 checks.
- Harness and strict owned-API audit passed. Final app verification and native
  wrapper execution remain pending; the latter is paused for Temporal capture.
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

Next: finish canonical build and focused checks locally; verify exact app,
decoder and source identities. When the parent releases the GPU/launch boundary,
execute the bounded native wrapper test, then let the owner try the separately
named app. Verify actual positive generated/real presentation counts and spacing
in the visible normal EDR view, then static/pan quality and real-vs-display FPS.
