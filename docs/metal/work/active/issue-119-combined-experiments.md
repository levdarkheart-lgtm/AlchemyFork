# Issue119 — combined owner next-run experiment

[Issue119](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/119): owner asks to retain Half SSAO115, projector batching117 and coarse exposure together and enable all three for the next run. This explicitly supersedes individual3ms screening/defaultOFF requirements for this temporary combined run, not production quality/main acceptance. The coarse meter did not previously exist; owner was told it is being added for this run.

## Identity, opportunity and scope before code

Current origin/main d87ea8e62d preserves accepted104/106/107/PFFFT111. Branch codex/issue-119-combined-experiments starts there and merges whole115/0540c0a084 and117/8776ab4915 histories. Root resolves the two post-display metadata calls together and preserves both context request controls; native CPP/MSL auto-merge and need combined checks. Current owner117app remains a03f9b431c, separate from this source, with byte-zero canonical log watch.

Existing exposure compute4OFFsamples2.093791/2.241583/2.077709/2.099250ms: median2.0965205, range2.077709–2.241583. Eliminating the entire stage is its optimistic ceiling, stated before code; no speedup is promised. Earlier crude SSAO reached4.194ms lower interval union, but careful comparison is confounded by changed BASE shader. Current matched projector fragment median improves1.004459ms, V/Funion1.198ms and displayed mean0.971060ms, below the previous2.5ms gate. Preserve these independent results rather than adding them as a prediction.

Class3 Half retains Full and depth-aware reconstruction; Class2 projector keeps scalar fallback and validated M1Max per-light FP16 tile recurrence. New Class3 coarse exposure retains128x72target, histogram lattice/weights/history, water provenance and kernel ABI; cap scene taps per meter-cell axis to2 for eligible ordinary main HDR Standard. At3456x2168 requested taps drop2,064,384→36,864; this count is not timing. Unsupported modes keep current metering. Reference switches remain available; the named next-run review launch explicitly selects Half+batching+coarse ON without changing unrelated owner settings.

Root owns newview/policy/profile metadata, transition fixture, docs/build and all execution. Native agent owns world.h/cpp; test agent owns sky_modernization_test.mm. No private performance harness rounds before owner combined check. Necessary canonical compile, focused actual GPU/API correctness and static source/decoder/metallib verification remain required. No quality, new default/main, merge or release approval is inferred. Raw evidence stays private.

## Current actions

Implement coarse native flag/tap stats, rooteligibility/current-frame context and meaningful odd/large GPU coverage. Keep the current viewer untouched for owner HUD reporting. Actual HUD HTML trigger needs the global macOS MetalHUD menu; triple-click overlay is settings, and no desktop control tool or supported report CLI is available in this session. Owner is being guided to GeneratePerformanceReport/30Seconds; no report is claimed saved. New combined app/build/owner run are pending.

Root/native integration is authored: cap2x2per-cell sampling, unchanged meter target/kernel, current-frame dispatch counts and snapshot/scaled fallback; mergedSSAOandprojector witnesses are both appended after display. Necessary GPU cases are authored, not yet executed. The next review launcher will pass the three explicit --set controls (parser declares compose/count2) to ensure Half/batching/coarse startON despite saved selections. Unrelated graphics/environment/camera settings stay owner-controlled.

Doctor/public dependency bootstrap pass; canonical source-pinned build and physical checks pending. Owner has logged out of the prior117viewer; safeQuit is observed and kernelPIDabsent. Canonical watcher ends2 at expected process-identity disappearance; continuous log coverage retained through normal exit. Both HUD30sHTML reports are copied privately: first invalidated by seated movement; second563653bytes/sha985e3a32 is independently analysed by a separate agent, from a different venue and with owner-modifiedHUDfeatures. It is not paired117performance evidence.

## Initial combined qualification checkpoint

Codee83ec9ed56 builds canonically (alchemy-bin,almetal_tests,light-mapnormaltests). Static review verification passes ARM64/source/OpenHT/imports/metallib/ad-hoc gates. Initial ten-entry selection: six pass (light-mapnormal6170assertions/3cases; exposuretransitions271/6; acceptedautomaticprobe5048307/3; sky/coarsewater372502/14; mainlighting86371/10; BASEfastpath17975/2). Both API/GPU layers explicitly Enabled in the physical renderer cases.

Retain failures distinctly: HDRfinite source-control helper assumes a shader token is globally unique; new projector batch helper duplicates the safe scalar expression. The fixture is corrected to scope both frozen scalar edits to its original fragment, keeping all negative controls/assertions and production MSL unchanged. Two graphics-control CTests initially NotRun because their executables were omitted from the targeted build; canonical alnative_graphics_preferences_tests/algraphics_preset_roundtrip_tests now build, execution pending.

Debug-buffer file has one failing negative case (threeassertions): it still expects RGBA16F output rejection, whereas the accepted native function permits it. The exact negative case also fails3/55assertions on original117/a03binary; both the entire debugtest file and renderDebugBuffer function are byte-identical to currentorigin/main. Other five cases pass. This is a confirmed pre-existing test-contract mismatch, not a coarse/combined renderer regression; no unrelated production/test repair is made. Preserve its failure and do not claim all ten entries passed.

Next: final scoped fixture commit/source-pin, affectedHDR/UI checks and final static identity, then owner nextreviewlaunch with all3explicitcontrolsON. Unchanged successful GPU cases are not a performance result. No viewer is running.

## Qualified owner review launch

Final code/source d3d37c6263396141ac8fdb2a3aa990022344de6e, build26.4.0.69922,
channel Alchemy Native Combined Experiments Review; draft[PR120](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/120). Finalsource delta from e83 is the HDRfinite fixture scope and receipt only; production shader/renderer source is unchanged.

Canonical configure/build passes; final affected CTests pass HDRfinite1355assertions/2cases, mainlighting86371/10, nativegraphics preferences and presetroundtrip231checks. The six successful initial entries remain applicable to unchanged production code; packaged metallib is byte-identical across e83/final. Initial and reference debug-negative failures remain explicitly retained above; no all-ten-pass claim. API/GPU validation reports Enabled, without validation failure. No private performance harness rounds.

Final static verification passes346ARM64slices, embedded source, pinned OpenHT receipt/compiledsoledecoder, owned imports, built/package shader identity and strict deep ad-hoc signature. No DeveloperID/notarization or foreign-subprocess runtime claim; no adjacentappdSYM. Actual commands use AL_METAL_MODE=tests, channel above, sixjobs/sharedpublicdependencyroot with tools/metal/build.sh configure/build/test. Selectedtest commands/completeoutputs remain private, alongside verifier command/receipts and all failures.

- Executable SHA256f24773497abca58e6063054d07c0e17033b7537b2def00854c1de7bb6c779c9e
- UUID8A1C3860-719A-367C-B1D4-247DCE92898D
- Metallib SHA256c91fd109e06f62ff13381d0b40769c1cbfc58633cf0c067da1c52beb3071fc7c

Exact app launched directly with the ordinary saved profile and these owner-authorized session overrides:

```text
--set RenderMetalSSAOResolution 1
--set RenderMetalBatchUnshadowedProjectors 1
--set RenderMetalCoarseExposureMeter 1
```

The canonical watcher starts4.7ms after spawn, scansbytezero; initial0.149s identity-setup interval is covered retroactively and actualwriterFD is verified. Metal HUD is enabled for the exact newPID via metalperftrace setup; unrelated graphics/environment/camera/login remain owner-controlled. Runtime actualfeatureactivation and combined FPS remain pending the first settled owner FrameProfile. No three-path speedup or quality acceptance is claimed. Original full/scalar references and three separate controls remain available.

The independent secondHUD report analysis is preserved privately:30s/630intervals, mean47.5924ms/median49.9997/p9558.3332; largest last-frame lightingfragment22.17ms, SSAOblurs3.18/3.13ms, exposuremeter2.13ms. Its lastframe291430 differs from reportedend291427, label-occurrence scopes are uncertified and noInsights section is emitted. It cannot certify projector switchstate/all-OFF and comes from a different venue/HUDconfiguration than117, so it is a standalone diagnostic, not a paired combined baseline.

Next: ownerlogs in/prepares the desired scene, firstprofile proves all three actual paths/taps/currentframe and BASE identity, then owner decides whether to collect further profiles/HUD data. Continue actual-log watch through Quit/crash. No main/default/release approval.

## Owner retention and integration decision — 13 December 2026

Owner explicitly instructs: keep them all and merge to main. This authorizes
retaining all three implementations, controls, requested profile witnesses and
meaningful tests. It supersedes earlier experiment-retirement/no-main-approval
text and individual continuation gates as a retention decision. It does not
retroactively prove combined performance or the open full-scene Class2/3
certificate. Keep actual failed, unexecuted and pre-existing checks above.

The reviewed source keeps Full/OFF defaults; the owner all-ON review run uses the
three explicit session controls. No untested source-default flip is included.
The remaining projector receipt4aee72f3dd is merged, preserving its full matched
table/history and making both prior experiment PR heads ancestors. Resolve only
CURRENT/WORK receipt conflicts; production indra/tools content stays byte-equal
to qualifiedd3d37c6263396141ac8fdb2a3aa990022344de6e.

Actual GitHub read-only branch query confirms main unprotected, required-status
contexts/checks empty, enforcementoff, and appliedbranchrules empty. Documentation/
tooling passes at cc67; optional nativecompile/CPU/static-analysis CI remains
in dependency setup. Pending is not a pass and no protection is bypassed. Final
expected-head guarded PR120 merge and post-merge identity/lineage checks remain
the next actions. No release, tag or private-evidence publication is authorized.

The69922viewer subsequently exits normally: safeQuittrue, no crash/fatal marker,
actualPIDabsent, canonicalwatcher exits2at identity disappearance. Initial0.149s
startup interval was scanned retroactively from bytezero; bounded agent reviews
and canonicalraw coverage retain actual content, animation and AvatarPieUI limits.

## Merge receipt

PR120 merges as11f3fa518e1961dc113096c948bd7e2d83713ff5 with expected-head guard
f8c712d1a2a3548e56c7978f79345f77821b9661. Merge tree equals that approvedhead;
production indra/tools/workflow content equals qualifiedd3d37c626339. Both prior
experimentheads0540c0a084/4aee72f3dd are ancestors; GitHub records PR116/118
merged. Localmain is fast-forwarded cleanly to the same merge. CurrentFull/OFF
source defaults are preserved; the all-ON review launch remains available.

Documentation/tooling CI passes onF8; optionalnativeCI remainsinprogress, not
passed. Actualbranchprotection/rules/requiredchecklists are empty; nonebypassed.
The two superseded115/117worktrees are removed only after clean-tree, main-ancestry
and no-running-process checks. Their code, branches, privateevidence and failure
receipts remain retained; the119worktree keeps the verified69922app available.
No release/tag published and no new viewer run or combined performance evidence
is created by this merge. Remaining qualification limits above stay visible.


## Owner retirement decision — 15 December 2026

The owner now explicitly requests removal of Half SSAO, coarse exposure and
unshadowed projector batching, superseding the earlier retention decision.
[Issue130](issue-130-retire-performance-experiments.md) removes their exclusive
production paths/controls while retaining full SSAO/full metering/scalar projectors.
This record and its original measurements, failures and acceptance remain intact.
No new performance claim follows from retirement.
