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
