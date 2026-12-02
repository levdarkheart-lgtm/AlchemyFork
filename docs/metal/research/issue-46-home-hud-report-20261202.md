# Issue46 — Home-only HUD-guided restart, 2026-12-02

Owner explicitly restarts at Home only, normal saved profile, native fullscreen
and actively applied Midday. Exact camera/spot/avatar counts are not gates.
Midday provides repeatability; regional and other environments remain supported.
One HUD-report retry and separate old/new crash-log review are authorized.

## Qualified baseline and launch

Preserved69791 embeds source2521868948c34ceeabc6aee32a29540ba9f5ecf0; complete
indra tree d87cd79c3fd57c951e01a85609e3a82e40ba0e39 is byte-identical to latest main
e05edc92b665ff324b98b33909491c35ae307173. Reverted CPUcandidate/diagnostic are absent.
Executable aa7ad6c053469f7e7a1465090f9a05176eb32e539794d8fe81ff5615396786e7,
UUID8FCFF4A0-5A05-3A4E-80E1-6D7A8A763CF0; metallib175d552758a470db07a7a68e8d4bbdb435de428b16e91f4033cda0558d2a29f9.
Doctor and346ARM64 verify_app checks exit0; deep/strict signature and decoder
archive/source provenance pass. Runtime log verifies sole OpenHTJ2K0.27.0.

PID34235 launches11:55:20UTC with the normal profile and Home URL last. The existing
login-screen API fallback uses the remembered form; no credential reads/copies.
Inherited ALCHEMY_METAL_* variables are removed, explicitly preventing the
POST_FAMILY_ENCODERS diagnostic. HUD/Insights and encoder GPU timing are enabled;
viewer stage timing remains unarmed. No graphics preset/session override.

Native fullscreen is observed as Exit Full Screen and3456×2168 HUD drawable;
Spatial input2592×1626. CommandShiftY applies Midday, visibly daylight. The actual
Home region is verified in private live logs. Similar-attachment warning and
working Encoder GPU timing are visible. No exact camera or avatar counts collected.

## Separate crash review and authorized report retry

Original PPD738:69791/PID41621, EXC_BAD_ACCESS/SIGSEGV invalid-address0x20 on
Metal completion queue. Apple AGX encoder creation →metrics interposition →
HUDUIDownloadTexture/HUDUIDrawFrames/presentation;29Apple-only frames and zero
viewer frames on the crashing thread. This does not identify an offending texture
or distinguish viewer resource state from an Apple HUD/driver defect.

New Home retry selects Metal HUD →Generate Performance Report →30Seconds; the
native menu offers5or30seconds rather than10. The next kernel check finds34235
absent. Matching IPS captures11:59:30.6594UTC; its signature is different and is
registered as PPD741. EXC_CRASH/SIGSEGV raw codes0/0, main thread in AGX virtual
mapping/pipeline binding →GPUToolsCapture →viewer setPipeline/renderSpotShadow →
generateSunShadow. Do not equate this with the old HUD-download signature or
interpret raw zero codes as a null fault address. Report causality is unproved.

No successful HUD report is claimed. Preserve both IPS files/session logs and
locate any partial/saved report before choosing the equivalent capture route.
The viewer remains closed after the failure; no renderer change is selected.

Private evidence: artifacts/metal/issue-46-home-restart-20261202/. No raw report,
scene destinations, account data or credentials are published.
