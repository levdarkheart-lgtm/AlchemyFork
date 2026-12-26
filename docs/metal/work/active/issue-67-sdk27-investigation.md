# Issue67 — release SDK mismatch exposed during macOS27.3 investigation

Baseline origin/mainaec7b4c771a3a73143b853a7b448175001b7bf34. Local branch
codex/issue-67-sdk27-investigation. Scope now includes the owner-authorized release SDK correction and existing-counter
verification; no new interpolation implementation or publication. Preserve separate exposure149 and emoji150 work.

## Observed comparison — 18 December2026

Owner reports severe lock-like stutters after updating macOS, with interpolation
ON. Host now reports27.3/build26C62/ARM64. The installed Alpha22 executable is
unchanged70196/sourceaec7b4c771, SHA256
f29421c49d4065baf99d296dcccb5f8e473e14ca2676d8deb4b266eccb88b4cc.
Mach-O LC_BUILD_VERSION reports SDK26.5, minimumOS26.0.

Launched exact installed app with normal AlchemyNext profile, private logfile
and only RenderMetalFrameInterpolationfalse override. PID10337/watcher10338,
actual writerFD, sole OpenHTJ2K0.27.0 decoder and world startup verified. Owner
turns ON22:27:51 and reports FPS0–1 to14 with severe stalls. Log repeatedly says
Infinite projection interpolation requires SDK/runtime27 exact matrices; real-only,
interspersed with reseeding/cancellation. Owner turns OFF22:29:28 and confirms
normal responsiveness returns. No ERROR/FATAL/crash indication observed; ordinary
asset/network warnings retained. The renderer makes progress, so a permanent
recurrence of PPD841's old mutex deadlock is NOT established.

A bounded sample2seconds/10ms interval succeeds and is retained privately. Main
samples span normal rendering/shadow joins/outer loop; there is no single printed
permanent Surface lock/native wait explaining the entire report. Do not equate
these short samples with representative frame pacing or infer GPU occupancy.
The sample interval is diagnostic overhead, not an FPS measurement.

Owner normally quits installed70196; Goodbye and kernel exit verified. Reopen
preserved local70187/sourceb74ec01698bf158c931c388a7a22cc666fcade23 with normal
profile, same only interpolationOFF override and a new private byte-zero watcher.
This app's executable and metallib hashes match prior qualified receipts, strict
deep signature verifies, and git diff b74ec01698 aec7b4c771 -- indra tools is empty.
Its Mach-O reports SDK27.2/minimumOS26.0. Channel/toolchain differ; application
source is identical. No recompile, quality/camera/environment intervention or
counter/pacing modification was made for this comparison.

Control PID10794/watcher10795 starts22:31:21. Owner enables22:32:18 and reports
responsive on the same macOS27.3. Log has no SDK/projection rejection, and progresses
through seed/awaiting-presentation states. Focus loss/occlusion causes expected
suspension; this is not evidence of a lockup. One owner FrameProfile resolves
22:34:23 and is preserved, but its normal-world stage schema contains no
interpolation dispatch/presentation counters. It cannot certify generated scanout,
unique output rate or FPS benefit. Do not pretend that request proved them.

That initial local control was left running with continuous actual-log review,
then normally quit for the bounded counter verification below. No capture layers/new diagnostic
callbacks/hot-path logging were added. Before later manipulation reverify its
identity, log and current user preparation. All raw logs, sample, profile and
identity/SDK receipts remain private under the current diagnostic receipt.

## Concrete source/build mismatch

almetalframeinterpolator.mm218 and342 conditionally compile requiresPrevColorTexture
and exact camera/content-matrix APIs only when
__MAC_OS_X_VERSION_MAX_ALLOWED >=270000, then runtime availability27.0.
At269–274 an infinite projection is explicitly rejected when that exact path is
unavailable. The installed SDK26.5 binary has compiled out those operations;
an OS update cannot supply missing compiled code. Its actual runtime rejection
matches this guard. The local SDK27.2 binary includes the branch and removes the
rejection in the owner control. This is a confirmed release capability mismatch,
strong evidence of the stall's build dependency, not proof of an Apple OS defect
or a measurement of every cancellation's cost.

Current tag-release.yaml uses macos-26/default selected Xcode and only checks
SDK>=26.4 for translation. It therefore admits this SDK26.5 package despite the
interpolation camera requirement. Do not assume the hosted runner has an installed
SDK27 Xcode without checking its actual image/toolchain. Correct release toolchain
selection/minimum qualification and audit early unsupported-path admission before
paying motion/preparation cost. Preserve runtime26 support for unaffected features,
frame/history/cancellation/lifetime safeguards and default-OFF interpolation.
Do not fix this by removing the exact-camera guard or passing approximate/infinite
metadata through the older API.

The initial investigation stopped before build-policy changes. The owner then
explicitly authorized the release correction and verification described below.
No main merge or release authorization is implied by the earlier
SSR/Destinations release request; no remote operation has been performed here.

## Game Mode observation

Owner did not recall the fullscreen Game Mode popup after the update. Both actual
bundles retain LSApplicationCategoryTypepublic.app-category.games and
LSSupportsGameModetrue. No missing declaration was found; actual OS Game Mode
state was not independently observed. Apple documents Command-Esc→Game Overlay→
Settings for the actual status on macOS26+. Metadata or a missing popup alone
is not an activation measurement. Keep that separate from the explicit SDK failure.
[Apple reference](https://support.apple.com/en-mide/105118).

## Preserved parallel work

Issue150's category-only padding fix3812829de2 is local; canonical doctor,
configure and build completed for distinct Emoji Review70198. Final font/app
checks and owner visual verification remain pending; it was not used for this
SDK control. Tone swatches are intentional and were explained to the owner.
Source/app/evidence and its own continuation receipt remain preserved. Issue149's
exposure auditfe3ddf3098 is local and untouched.

## Authorized SDK repair and functional proof — 18 December 2026

Owner instruction: fix release configuration to use SDK 27 and verify generated
frames actually reach presentation, with performance first and no new work on
time-sensitive paths. This is separate from changing interpolation scheduling,
quality, statistics UI or the default-OFF setting.

Release/native CI now use ARM64 `xcode-27` with explicit
`DEVELOPER_DIR=/Applications/Xcode_27.2.app/Contents/Developer`. The shared setup
and release guard require a parseable SDK >=27.0. Removed a later GITHUB_ENV write
that would have replaced this pin with the runner's global Xcode selection.
Dependency caches already include Xcode/SDK. Deployment remains macOS 26.0.
The package verifier independently checks the main executable's actual
LC_BUILD_VERSION, rejecting old/ambiguous/malformed/non-macOS records and a raised
runtime floor. No application, shader, callback, render-loop or presentation-path
code changed.

Hosted availability is verified from GitHub's published
[xcode-27 ARM64 manifest](https://github.com/actions/runner-images/blob/693a7c7b38612637b096bdd04dd4df230c3a8e7c/images/macos/xcode-27-arm64-Readme.md).
This does not prove execution of the changed workflow; no hosted build was run.

The actual installed SDK26.5 Alpha22 fails the revised package verifier with the
specific SDK27 requirement. The preserved SDK27.2/sourceb74ec01698 app passes the
same verifier, including ARM64/import/feature/license/OpenHTJ2K/signature gates.
Its alpha1 argument is only a local format-check label; no tag/release was created.
Private JSON retains each command/result and actual executable build record.

Owner normally quit the first SDK27 control. Exact same 70187 binary then ran as
PID12969/watcher12970, normal profile, interpolation initially OFF, sole runtime
OpenHTJ2K0.27.0 verified. Existing process-latched ALCHEMY_WARNING_DIAGNOSTICS=1
exposed already-implemented five-second counters; no instrumentation was added.
Owner enabled interpolation and held the viewer visible/in front. Raw log rows
and the extracted JSON agree. During22:44:39–22:45:09UTC (30seconds):

| Existing counter | Start | End | Increase |
| --- | ---: | ---: | ---: |
| Generated encoded | 320 | 798 | 478 |
| Generated submitted | 320 | 798 | 478 |
| Generated positive presentation callbacks | 306 | 759 | 453 |
| Real positive presentation callbacks | 320 | 798 | 478 |
| Reported drops/cancellations/old callbacks/withheld | 0 | 0 | 0 |

Source provenance: Bridge increments encoded/submitted only after native effect
commit/interpolation-ready and presentation-ready respectively. Generated
presentation requires finite positive CAMetalDrawable.presentedTime propagated
through the Surface callback and per-pair duplicate suppression. This establishes
native generated-presentation progress rather than inferring it from a menu,
responsiveness, encode count or frame-profile stage. Independent source/raw-row
review confirms the result in multiple intervals.

Limits: the generated submitted-minus-presented deficit grows14→39 in the selected
interval and continues growing later. Zero reported drops does not mean every
optional generated submission displayed. Missing callbacks, output quality,
physical scanout cadence, latency and net FPS benefit remain separate questions.
The diagnostic process has opt-in work and cannot establish clean performance.
Approximately16 real +15 generated positive callbacks/second here is functional
proof, not a gain over the owner's uncaptured24–27FPS baseline. The owner asked
whether the implementation is optimal; it is not established, and the callback
deficit is a concrete future investigation lead. A comparable OFF/ON/OFF cadence
and input-response test is next if selected, without new hot-path monitoring.

The completed diagnostic watcher covers all1,402,729bytes from startup22:43:20
through Goodbye22:47:21 and kernel exit, no ERROR/FATAL/crash/SDK rejection.
Independent source-correlated triage confirms28 timeouts are known EventPoll
requests held30–39seconds: source-expected no-event completion. Actual content
failures remain13 HTTP403 textures and28 material-load failures across10 assets,
with6 exhausting retries. They are not decoder/Metal failures or demonstrated
interpolation regressions. One mirror-radiance warming/unadvertised warning has
no later readiness witness, and one LLSD parse failure lacks causal attribution.
Do not call this a warning-free session. Exact private receipts remain retained.
Owner turned interpolation OFF and quit. Relaunched the same app normally as
PID13744/watcher13745 at22:47:54, with diagnostic env absent and interpolation OFF
at launch; actual writer FD, runtime sole OpenHTJ2K decoder and absence of detailed
counter rows verified. This is the useful owner run, with continuous log watch.
No capture/API validation layers were enabled for this proof.

## Local qualification and handoff

Integrated CI commit9367c38771 as651706947d; final local commit follows this ledger.
All change paths are workflow/action, offline package verifier/tests and docs.
Diff against main has no application/render/shader/presentation edits. Root main
and the preserved accepted executables are unchanged.

Actual checks:

- Existing `.venv/bin/python -m unittest discover -s tools/metal/tests -v`:
 295 tests in20.518seconds, OK,1platform skip. Includes6 workflow tests (20
 executions of shipped shell SDK guards) and25 package-verifier tests.
 System Python lacked PyYAML for the first delegated focused attempt; existing
 project venv resolves that, no dependency installation.
- `tools/metal/doctor.sh --toolchain-only`: exit0, M1Max/ARM64/macOS27.3,
 Xcode27.2/SDK27.2 Metal compiler available; explicitly no new GPU device probe.
- Revised `verify_release.py` on actual70196/SDK26.5: expected exit1 specifically
 requiring SDK27. Same verifier on sourceb74ec01698/70187/SDK27.2: exit0.
 No tags/artifacts/releases were created or uploaded.
- `python3 tools/metal/audit_gl.py --mode strict`: exit0,3678files,
 925informational/zero blocking/zero scan errors. Source policy is not runtime proof.
- `python3 tools/metal/validate_harness.py`: initial stale compact-index failure
 corrected with canonical `issue_index.py`; then exit0,51required files.
- `git diff --check`: pass. YAML parsing and actual embedded guard shell execution
 pass in the workflow tests. `actionlint` unavailable locally, explicitly unrun.
- No new canonical application build/C++/GPU suite: no native source, shader,
 build-generator or runtime configuration changed. Existing exact SDK27.2 binary
 supplied the source-identical runtime control and package qualification. Hosted
 CI must still build the pinned release configuration; its successful execution
 is unproved until a separately authorized remote run.

Normal owner run PID13744 retains a byte-zero actual-log watcher and actual
writer-FD/sole OpenHTJ2K proof; detailed interpolation counters remain absent after
diagnostic-env removal. Current run is deliberately left useful for the owner.
Continue its log watch through actual Quit/crash; do not terminate it for this
handoff. Raw receipts live only in the private issue67 diagnostic directory.

Next selected boundary: review/accept and publish the scoped SDK configuration,
then execute the hosted build/package check. The broader question of interpolation
efficiency needs comparable displayed cadence, real throughput and control-response
measurements, including the growing native-callback deficit. Do not equate this
proof with optimal scheduling, doubled FPS, lower latency or quality acceptance.
No remote push, main merge or release has been performed for this SDK repair.

## Scoped main publication authorized

After the local repair and proof, the owner explicitly directs merge/push to main,
then a separate interpolation performance review. Scoped [PR151](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/151)
contains this release SDK repair only. Initial pushed headc49781acf3; this final
receipt-only update records authorization before merge. Main remainsaec7b4c771 at
review. Actor/repository and branch/ruleset checks verified: no branch protection,
active rulesets or required checks. Local checks remain as above; hosted docs,
actionlint and optional native compilation are checked at the actual merge
boundary. Do not equate queued optional native CI with success or use this as a
release/publication request. The final guarded merge SHA/check state will be
retained in the public PR/issue receipt and private integration record.

Issue67/PPD842 remain open for performance, callback deficit, latency and mode/
quality qualification. The owner selects that performance review next; no new
scheduler/callback code or counter UI is part of this merge.
