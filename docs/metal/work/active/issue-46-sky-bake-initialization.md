# Issue46 — Remove redundant sky-bake initialization

## Active scope — PPD749

Owner explicitly directs continuing from supplied Home/Club HUD evidence into
actual implementation. Accepted local source47d55d9d7847c99d3469a15ba02963b20ff68611
retains SSR origin candidate and verified748regional-mode repair. Keep both and all
prior copied candidates; proposed code remains local without push approval.

Home HUD adds ray-dome cube-bake work. Source proof at almetalworld.cpp28143–28194:
bakeModernSkyCube calls createNeutralModernSkyCube, which uploads all6faces×7mips,
then bake renders its sky strip, overwrites all6basefaces and generates all lower
mips before returning/publishing. Failed bake returns null; caller retains previous
cube. No consumer observes the neutral initialization inside a successful bake.
Private GPU textures make those42uploads allocate42staging buffers and42blit
encoders plus a neutral command buffer, for131064raw/195072aligned staging bytes.
This is redundant initialization, not42render passes or proof of a frame-time gain.

Native invariant: bootstrap remains initialized neutral at every face/mip; a
successful bake returns the same descriptor/full actual sky contents and complete
mips, with unchanged atomic publication/failure/cache/environment policy. Dome
constants already exclude stars/cloud clocks and use tolerance/.25s cache gating;
do not remove required regional updates.

Root owns canonical docs, integration/build/GPU tests and existing-capture analysis.
Independent exclusive worktrees own the minimal world allocation change and a
native component-cost fixture. Execute old/new actual renderer cost and existing
cube face/mip/neutral oracles, then full canonical build/verification and affected
normal-profile/fullscreen/regional behavior. Keep failures and source identities.
No broad scene baseline is assigned. Viewer already normally quit20:53:25UTC;
kernel absence is observed before offline replay. Current GPUDebug198 reads the
retained Club frame for its actual616-draw pipeline census; close before GPU costs.


Qualification correction750: the cost fixture labels disabled as normal-default,
but actual viewer/device callers pass fallback enabled. Both cells are explicitly
measured, so preserve raw inputs/timings and correct attribution to enabled. Root
inferred from a declaration default without checking the actual callers. No public
comparative table was published; approximate preliminary0.34→0.10fits both cells.
Correct metadata/comment and comparison receipt without repeating identical work.


## Qualified component result and retained candidate

Local sourcefix8c6ee90fc4 integrates as896a8636ce on top of cost fixturec425f4b232.
Onlybake allocation changes(+7/−1 world.cpp): descriptor is identical, neutral
bootstrap helper and complete strip/facecopy/mipgen/failuretail are byte-identical.
Actualviewer metalSkyEnvironment returns early during any active command batch,
so its permitted bake route is standalone; the native2→1commit comparison applies.
No cache/sky/shader/quality or timing policy changes.

A1/B1/B2/A2 each executes4warmups and24measurements in each explicitly disabled/
enabled planning mode, no capture/HUD/API/shader validation or other viewer/replayer.
The normal source default is **enabled** (750correction), whose medians are:

|Per-bake metric|A1|B1|B2|A2|
|---|---:|---:|---:|---:|
|Encoding/submission wall ms|0.3354995|0.1023540|0.1025625|0.3307290|
|Completion-barrier wall ms|0.2625210|0.3059165|0.3060415|0.2606040|
|Call through completion wall ms|0.5997085|0.4091455|0.4084795|0.5913750|
|Committed command buffers before wait/readback|2|1|1|2|
|New registered backings before wait/readback|43|1|1|43|

Mean of encoding medians0.33311425→0.10245825ms(**69.24%component reduction**),
control drift−1.42%. Completion barrier grows; do not hide that adverse component
or call it isolated GPU cost. Totalcall→completion mean of medians0.59554175→
0.40881250ms also improves. Neither measure is consumedthreadCPU or viewerFPS.
Disabled mode is a separate diagnostic cell; its results are retained unchanged.
Actual bakefrequency/frame-time/FPSbenefit remains unmeasured.

All4runs pass1089assertions each. All672raw output files (first/last×42subresources×
2modes×4runs) match byte-exact, with SHA256 manifests. Independent production
cube-face/mip/neutral/layer/optics and canonical-sky-handoff GPU oracles then pass
**69335assertions/5cases** with MetalAPI+shader validation. Normal Release build,
verify_app346ARM64/0invalid and deep/strict codesign all exit0.

Retained separate69798/source896a8636ce app has executableSHA256
c02252ca7b136f9fe8f6c91414d832e86701ed3c408ada4da19a2cdb0feb0aaa,
UUID5D0E2FAF-3264-3BD7-BF2A-BC6368C284B1, shaderlibrarybf14unchanged. Named local
reviewlauncher in Alchemy-candidates/issue-46-sky-bake-20261202 uses normal profile,
savedformlogin, HUD+encoder timing1, capture/validationoff and sharedregional.
Actual60629logsOpenHTJ2K0.27.0, advances ordinaryworldpublication beyond3300,
main input2592×1626,0sky-bakefailure warnings and0temporal-publication rejections.
Nativefullscreen Exitmenu is observed. CUA screenshot times out/resets, so **no
agentvisualcomparison** is claimed. Preferencesstatus dimension text is cached
at3456×1916 while currentworldsource log is2592×1626; do not use that stale text
as fresh drawable proof. Normal UI Quit/kernel absence is verified before next
GPUwork, only missing PSOarchives restored. Owner visual acceptance remains pending.
All prior copied candidates remain intact. Proposed source stays local; publish
sanitized component findings while continuing328materialSSR qualification.
