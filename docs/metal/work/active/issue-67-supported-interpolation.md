# Issue67 — supported-mode interpolation controls

## Owner request and baseline — 19 December 2026

Move interpolation out of Rendering into Advanced Graphics as an experimental
checkbox. Disable it for unsupported modes, and preserve ordinary real output
when a stale saved/debug setting or mode transition requests unsupported work.
Also promote the owner-accepted issue145 evenly distributed four-ray SSR into
the implementation, removing its experimental switch.

Branch `codex/issue-67-supported-interpolation` starts at current origin/main
`42fdfd0b9cacd8b4cd47bac926b50b57a37afc97`. Accepted70187 product source
`b74ec01698` has the same applicable application code. Preserve its UI/HUD,
toolbar, normal FPS, SDK27 camera and resource/history/cancellation contracts.
The separate motion-cost experiment and pacing work remain paused; neither is
silently integrated. Root owns interpolation and canonical documentation. The
separate issue145 worktree owns SSR cleanup; root reviews/integrates its commit.

## Actual failure — PPD861

Owner selects Normal world resolution at2500m and enables interpolation in
SDK27.2 build70187 on M1Max/macOS27.3. Presentation becomes unusable; the menu
cannot disable interpolation. Logs show missing-motion suspension followed by
repeated old-epoch display cancellations. World submissions and GPU completions
continue without logged GPU failures. Two thread samples show main in world
GPU-completion waits as well as active drawing/events, so no permanent deadlock
is claimed. Source proves unsupported mode still selects deferred real output
and invalidates its presentation epoch on every suspended frame.

Raw logs, two thread samples, artifact hashes and authorized force-quit receipt
stay private under the issue67 macOS273 investigation. Owner-approved recovery
reopens the exact70187 binary with interpolation OFF, confirmed in startup log;
normal saved profile and accepted executable are preserved. Recovery is not a
code repair.

## Acceptance and next steps

- Share one supported-mode policy between UI and effective renderer admission.
- Unsupported selected/fallback paths never repeatedly enter deferred output;
  transitions cancel previous ownership once and retain ordinary real output.
- Advanced Graphics checkbox is visibly experimental and disabled when mode or
  device cannot support it. Remove the Rendering interpolation entry.
- Remove the SSR experiment control/reference switch; retain SSR overall enable,
  safe material/view/ray-count contracts and accepted four-ray sampling.
- Run focused policy/UI/transition/native tests, canonical build/app checks,
  then owner review. No new per-frame logging, counters, locks or waits.

Implementation, tests and review build are pending. Keep repairs local until
owner acceptance. No main merge, source push or release is authorized here.

## Implemented and focused checks

One shared admission policy requires a committed effective Spatial75, Temporal
or Aurora view matching the selected inputs. Native/Linear/other Spatial scales,
pending/stale status and active reconstruction fallback are ineligible. Device
and exact infinite-camera SDK/runtime27 support are cached at pipeline init,
after device creation; no new native query runs in the display admission loop.
The UI uses this same availability, and outer coalescing, motion preparation,
UI replay and terminal packet admission use the same effective enable helper.
Existing OFF transition stops/cancels deferred ownership once. The existing
supported-mode error and resource/history contracts are unchanged.

The checkbox displays inactive/disabled while unsupported, retaining the saved
preference for supported modes. No extra FPS display, diagnostic counter,
per-frame log, lock, wait or allocation is added.

Passed before native app qualification:

- Source-extracted admission/coalescing: 5 cases / 3,556 checks under ASan/UBSan
  and warnings as errors; current baseline lacks the new guard and fails.
- Source-extracted UI availability: 1,379 checks, zero failures, including all
  nine requested modes, five effective methods and capability-positive/negative.
- Reconstruction eligibility: 7 cases / 1,012 checks, zero failures.
- Tooling: 295 tests OK, one existing skip, using the existing project venv.
- Harness: 51 required files pass. Strict source audit: 3,678 files, zero blocking
  findings or scan errors; informational compatibility names are not API use.

The initial system-Python tooling run lacked PyYAML and observed the temporary
next-ID metadata mismatch; initial harness also caught the recovery-file line
limits. Corrected metadata/bounded pointers and project-venv rerun pass. No
threshold or assertion was weakened. A mistaken `newview` target request was
replaced by the actual `alchemy-bin` target; no build success was inferred.

Doctor passes on M1Max/macOS27.3 with actual Xcode/SDK27.3 (current host toolchain).
Fresh worktree uses canonical tests-mode configure/build with explicit sysroot.
The initial new-toolchain dependency rebuild was stopped; an isolated APFS clone
of the existing pinned public dependency install is selected with the existing
`AL_VCPKG_INSTALL=OFF` option. Dependency source/triplet/overlay pins match the
accepted build; no old CMake cache or application objects are copied. This is
not a clean dependency-bootstrap qualification. Native app build/checks pending.

First successful Spatial reconstruction can publish eligibility after motion
preparation skipped the previously unknown mode. Cover that one-frame warmup
and Normal↔Spatial/Temporal transitions in runtime review; no circular bootstrap
was found by independent source review.

[Separate UI responsiveness answer](issue-67-ui-responsiveness-review.md) is
read-only architectural advice. No UI-thread/render-thread rewrite is included.

The retained emoji sibling task had already reserved PPD860 on local3812829de2.
Before publication, preserve that record/ledger and use PPD861 for this repair;
no emoji implementation is integrated. The initial local collision is retained
in unpublished history rather than silently reusing the sibling defect ID.

## Review artifact and final local qualification

Review **70204**, embedded product source
`182186394750da5785ad9ef0e4c8977c7f8496b1`, actual SDK27.3/minOS26.0.
Executable SHA256 `d3e3de277e634cfeb0184f97c3bf96dac484f9d64eabd452ad534ecc17eb2c33`;
builtin metallib SHA256 `677927b0c4c6043115fabf1e5c6e6cec2a67f0b11477cea00922c8eef6995ead`.
MSL source remains identical to accepted main; the new SDK rebuild changes the
compiled library identity, so old/new metallibs are not claimed identical.
Later integration notes/PPD-ID reconciliation change documentation only.

Canonical `build.sh build --target alchemy-bin almetal_tests
alnative_graphics_preferences_tests reconstruction_eligibility_test
interpolation_admission_test algraphics_preset_roundtrip_tests` passes. Initial
six-job build is intentionally interrupted/resumed at ten jobs; no code failure
is hidden. Four canonical CTests pass: native graphics preferences,
reconstruction eligibility, interpolation admission and graphics preset roundtrip.

Actual Metal API + GPU validation: filters `[frame-interpolator]`,
`[ssr-stratified-four]`, `[ssr-tile-parity]`, `[water-ssr-stratified-control]`
pass **4 cases / 3,529,178 assertions**, no skips reported. These are offscreen
correctness checks while the owner viewer remains open, not FPS/performance or
physical display-cadence evidence. Existing Surface-window pressure suites were
not repeated; the admission/coalescing transition behavior is exercised by the
new actual-body CPU fixture.

`verify_app.sh` passes **346 Mach-O slices**, all ARM64.
`codesign --verify --deep --strict` passes; review signature is ad-hoc, not a
Developer ID/notarization claim. Embedded product SHA, actual SDK/deployment and
artifact hashes are verified privately. Canonical configuration validates pinned
sole OpenHTJ2K0.27.0; runtime decoder identity for the new app remains pending
its first launch. Harness and strict owned-source audit pass as recorded above.

Current owner70187 remains open and continuously watched; no automatic session
replacement or profile change is performed. Its retained log has noERROR/FATAL;
HTTP/material/missing-asset warnings remain evidence, not blanket-expected.
The owner is asked to close it when convenient so the new app can open.

Next owner check: Standard/Linear/Spatial50/67 disable the experimental checkbox;
Spatial75/Temporal/Aurora enable it only after a supported view commits. Enable
in Spatial75, then select Standard; real output/menu input must continue and
checkbox becomes inactive. Recheck supported-mode warmup on return. Confirm SSR
experiment entry is gone and accepted sampling remains active when SSR is on.
Keep this candidate local, PPD861 and issue67 open until owner verification.
No new push, default-branch merge or release has been performed.

## Owner-requested launch

Owner closes70187 normally; actual log ends Goodbye/stopped and kernel PID is
absent before replacement. Owner explicitly requests the repaired viewer.
Review70204 is directly launched with normal AlchemyNext profile, interpolation
OFF and last location selected; no cache/preset substitution or capture/Metal
validation environment. Exact binary hash is checked before launch. New byte-zero
watcher starts immediately; actual writer FD, sole OpenHTJ2K0.27.0 runtime decoder
and OFF startup override are verified. NoERROR/FATAL at startup. Libpng ICC/
interlace stderr warnings are retained without an invented image attribution.

Native startup frames progress, but login/world/dimensions are not inferred.
Owner is asked to log in and confirm Standard mode disables the new checkbox.
Supported-mode warmup/enable and return to Standard remain the next owner test.
The active watcher/normal-profile receipt remain private; do not relaunch
another viewer or discard the current run. No source publication.

## Owner acceptance and publication authorization

Owner confirms Standard disables the checkbox. Owner then confirms Spatial75
enables it and the live return to Standard remains responsive with interpolation
inactive/disabled. This accepts the reported PPD861 repair in70204/source1821863947.
Existing SSR ON appearance/cost acceptance and explicit production direction
cover the unchanged accepted four-ray sampling policy; no new FPS claim.

Owner explicitly authorizes these current changes merged to main, GitHub push
and a release, then a separate task for Spatial50/67 interpolation. PPD861 is
verified; broader interpolation issue67/PPD842 remain open. Publication is now
scoped/authorized; verify expected head and required checks immediately before
merging. No50/67 source extension is included in this accepted candidate.
