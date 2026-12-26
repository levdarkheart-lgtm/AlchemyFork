# Guarded reflection probe textures under memory pressure

[Issue 175](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/175) · The owner approved integration of the recovery change for the optional texture optimisation from issue 140. The startup setting `RenderMetalGuardedProbeTextures` remains off by default. Changing the setting requires a restart. Automatic recovery does not.

## What the viewer shows

The footer in Advanced Graphics reports the running policy. **Ready** counts published copies. **Active** means an ordinary probe encoder selected at least one copy during the last ten seconds. It makes no claim about GPU completion, presentation or FPS. **Paused** names the memory constraint. A countdown starts after old allocations retire and all memory margins are healthy. The normal log records transitions, reasons and memory readings under `Guarded probe images`. The ten-second texture pressure record includes ready, deferred and cumulative encoder counts.

## Recovery contract

Pressure immediately stops copy selection and admission. The viewer keeps the original textures. In-flight commands retain their existing leases until retirement. Shutdown permanently clears the registry. A pause preserves only weak references to successfully populated, unmodified source generations and keeps sensitive material protection active across aliases. A changed texture, a protected role, an abandoned upload or a stale completion cannot publish an old copy.

Recovery requires 30 continuous seconds with texture use at or below 90% of target, Metal use at or below 70% of the recommended working set and at least 512 MiB above the configured free-memory minimum. The existing 8 GiB minimum recommended working set still applies. A sampling gap over two seconds resets the timer. A bounded scan checks up to 64 of the existing 8,192 slots per attempt. New arrivals during recovery join the same backlog. The viewer attempts at most one copy every 50 ms, subject to the existing memory caps, maintenance credits and GPU completion. There is no synchronous wait, refetch or probe-time copy.

## Qualification

Use the Release targets `almetal_tests` with `[probe-guarded]` and `llrender_tests` with `[native-maintenance-admission]` on a Metal device. Tests inject memory readings and use real uploads, copied mip readback, command retirement and blocked completion. The margin and pacing values are conservative initial choices. Build 70319 at `51417026f7` passed 48 focused tests on M1 Max with Metal API and GPU validation enabled. The packaged status labels, ARM64 slices, signature and embedded source revision were verified. Live recovery under load remains unverified. No live hitch or frame-rate result is claimed.
