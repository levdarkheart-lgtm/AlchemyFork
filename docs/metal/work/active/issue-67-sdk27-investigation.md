# Issue67 — release SDK mismatch exposed during macOS27.3 investigation

Baseline origin/mainaec7b4c771a3a73143b853a7b448175001b7bf34. Local branch
codex/issue-67-sdk27-investigation. This is diagnostic work, not a new interpolation
implementation or publication. Preserve separate exposure149 and emoji150 work.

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

The local control is left running as the currently useful owner session, ON at
handoff, with continuous actual-log review. No capture layers/new diagnostic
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

No product/build-policy fix has yet been implemented in this investigation.
No code push, main merge or release authorization is implied by the earlier
SSR/Destinations release request. A future scoped fix needs affected local
validation and owner acceptance; hosted SDK availability remains to verify.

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
