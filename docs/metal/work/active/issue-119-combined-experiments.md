# Issue119 — combined owner next-run experiment

[Issue119](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/119): owner asks to retain Half SSAO115, projector batching117 and coarse exposure together and enable all three for the next run. This explicitly supersedes individual3ms screening/defaultOFF requirements for this temporary combined run, not production quality/main acceptance. The coarse meter did not previously exist; owner was told it is being added for this run.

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
