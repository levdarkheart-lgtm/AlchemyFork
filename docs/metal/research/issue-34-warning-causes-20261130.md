# Issue34 — observed warning causes, 2026-11-30

The owner-assisted Home/Club run identifies a numeric terrain texture as one
alpha-warning owner. Every captured bad skinning product reproduces from its
original inputs. The early sound callback gap was not triggered in this run.
These are scoped observations, not whole-viewer quality/performance acceptance.

## Identity and collection

Actual Warning Review26.4.0.69722 source
`86a155ba5eb39646b6f771262448a38674a33d6e`;
executable SHA256`86c62b37e04742a36246c2ea21d5538612625dd277049ddfc5d9b378bbe5141a`;
ARM64 UUID`27BE72D5-17D9-3A71-8761-F4B65443C5AB`, matchingdSYM.
Packaged shader SHA256`b849a3cb9003d4f325155f7d770899050d4bce4d96b452fbb6027630225d1047`.
Runtime OpenHTJ2K0.27, opt-inbanner, kernelPID/start/path/hash and actual open
private log/profile/cache were verified. Ownerconfirms normal Home loading,
Clubteleport, then logout/viewerclosed. CLI confirms0owned main/helper processes;
normalGoodbye/main-loopexit/cleanupmarkers exist. No shutdownlatency benchmark.

Final private log is3,873,119bytes, SHA256
`bc72ad9c26648ab328436d0f43fe74bc2153dabe5e16e9752e67d4468658095e`.
Raw matrix/asset/account data, compressed files, cache copies, exact private joins,
traces and symbol packages remain private. No cache/profile reset or copied login
credentials were used. External LLDB observations pause the process and are not
performance evidence.

## PPD311 — exact original-input attribution

All16recorded product cases have compressed-original joins and exactF64→F32
inverse-matrix agreement under the captured FPCRflush-to-zero mode. Actual native
LLMatrix4a::setMulNoAlias replays16/16before/after bitwise matches; all observed
snapshots agree and all mode fields are known. This does not exclude races outside
these cases or between matching snapshots in general.

| Recorded products | Direct evidence | Interpretation |
| --- | --- | --- |
| 8 | Nonfinite inverseXYZ already exists in compressed LLSD input | Bad input reaches the existing guard; decoder conversion does not introduce it |
| 4 | Original inverseW nonfinite; worldW finite; native counterfactual changes only those W lanes and restores finiteXYZ4/4 | W contamination is causal for these four captured cases |
| 4 | All operands finite;11badXYZ coefficients out of48; every corresponding exact rational final sum exceeds maximum finiteF32 magnitude | Final result-range overflow, without a representable-final cancellation case |

Eight decode records from7assets also match their compressed-original F64 and
produced F32 bits exactly. No finiteF64→nonfiniteF32 conversion overflow is needed
to explain these records. Subnormal→signed-zero conversion is consistent with
actual viewer FP mode. The two originals missing from the representative archive
were recovered read-only from existing meshcache entries: header-derived ranges,
exact zlib/LLSD parsing and repeated stable reads were checked. No network fetch
or cache-content change was used.

This supports preserving the finiteGPU-input fallback. It does not justify a
multiply rewrite, lock change, guessed matrix normalization or a claim that the
fallback preserves authored deformation. Finite source coefficients are not
classified as malformed merely because the transformed result is out of range.
The original causes of uncaptured historical311cases remain distinct.

## PPD692 — terrain map ownership

A29.104s/63hit producer-only trace captures one261x261GL_RG16F/GL_RG/GL_FLOAT image
with alpha demand enabled. The exact stack isLLImageGL::setExplicitFormat →
ALTerrainSurfaceMaps::upload → composition/noise refresh → native terrain
reflection-probe capture. Warningcount grows4at Home→5after initial Club arrival,
then9by shutdown; only the captured new producer is individually attributed.

The terrain map owner stores numeric height/composition/noise, exposes sampled
bindings or native texture handles/leases, and has no CPU alpha/pick consumer.
CPU terrain picking reads surface data; terrain material masks use distinct
fetched textures. The appropriate local correction declares alpha/pick demand off
before explicitformat. Existing water data maps already do this. Global float
analysis, shader math, pixel formats and material alpha are separate contracts.

Frequent consumer breakpoints were deliberately removed before this trace; their
absence supplies no proof. Other possible float producers, including manualHDRI
and media forwarding, remain outside this exact attribution.

## PPD690 — expired root maintenance

The local candidate removes only the expired Entrust root;120retained PEM blocks
are byte-identical and no trust anchor is added. Native certificate policy tests,
fixed-date census and explicit-bundle independentTLS positives/wrong-hostname
negative pass. Owner login/Home loading succeeds. No earlier TLS failure or asset
HTTP403 is attributed to the expired root. [Provenance](../../../indra/externals/ca-certificates/MAINTENANCE.md).

## PPD691 — signal installers and proof limits

Actual startup entry tracing records LLProcess proposing SIGPIPEignore and
BoostAsio proposing/clearing SIGCHLD. Viewer startup still warns once while its
restoreErrorTrap reinstalls dispositions. Entries identify actual proposing
callers; they do not prove syscall return/displaced bytes or a single warning's
exact changed-signal set. A separate return-aware debugger prototype fails
concurrent qualification and is not used on the viewer. Preserve this failed
attempt rather than infer a renderer/driver cause.

## PPD697 — startup gap and filtering readiness

The first immutable Club snapshot contains53contiguoussound records:3markers and
50object-missing guard decisions, all trusted/single-block/audio-ready. No early
observer discard, accepted submit or transfer result appears. Eight records after
teleport completion retain Home sound/object identities; sender origin is not
recorded.16tracking slots are full; the64record logbudget is not yet exhausted at
that snapshot. Final log contains63sound records, with shutdown retained privately.

The original first-process callback gap remains untriggered. Source confirms
registration beside temporary audio callbacks would precede both WORLD_WAIT and
AGENT_WAIT dispatch. Literal early normal registration is memory/trust-safe but
not fully filtering-ready: mute/maturity metadata can still be unresolved and
later transfer does not recheck those initial decisions. An early readiness-gated
wrapper or a bounded owned deferred-hint contract needs qualification before
repair; no audible harm, queue repair or multi-block719trigger is claimed here.

## Qualification follow-ups

PPD723:71savedinputfiles include15without matching producer/decode log rows within
the snapshot interval. Log::flush can silently return on lock contention. Counts
are lower bounds; original files and exact joins are stronger evidence. This does
not prove contention accounts for every omitted row or justify global log changes.

PPD724: terrainGPU qualification exposes a runtime compiler-language mismatch.
Packaged builtin usesMetal3.1, runtimecompileSource left SDKdefault. The local
identifier coherent compiles3.1/fails4.0 in a small realcompiler control. Local
repair makes runtimeMetal3.1 explicit; original test failure is retained, and new
native qualification passes7suites/24cases/819342assertions underAPI/GPUvalidation.
69728owner terrain retest remains required.

[Task and exact executed checks](../work/active/issue-34-warning-diagnostics.md)
retain failures, candidate boundaries and next steps. No fixes are published or
whole-product release gates closed by this report.

## Shared environment follow-up (PPD725)

In69728 the owner saw daytime sky and scene at the Club, followed by automatic
correct shared darkness without changing controls. The ordinary release log
cannot date successful EEP requests/application because DEBUG is compiled out.
Joined long-poll timeouts are EventPoll; they do not establish an EEP failure.
The candidate closed normally with no float-format warnings. Full visual acceptance
is pending. Bounded opt-in direct timing is being prepared to distinguish capability,
HTTP, main-owner application and selection/sky progression; no cause or repair is
established. Private snapshots, hashes and source boundary findings are retained
in the active task and candidate receipts.

Owner69733 follow-up: fresh Club dark from the start; Home then Club switches
correctly. Seven complete successful HTTP/apply chains and normal5s parcel
transitions match the visible result. Owner explicitly closes725 as a one-off;
record dismissed with original cause unknown, no environment behavior repair.
Final153-event direct trace remains within cap; complete normal-shutdown log has
zero current-source alpha-layout warnings. This supports the terrain repair;
311 content/range,691 signal outcome and697 early-audio limits remain distinct.
