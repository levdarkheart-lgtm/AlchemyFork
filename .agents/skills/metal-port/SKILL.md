---
name: metal-port
description: Implement and integrate actual Alchemy rendering code changes for a native Metal-only macOS ARM64 viewer. Use for editing renderer resources, SDL Metal presentation, shaders, UI text, scene passes, compute, readback or replacing owned OpenGL calls; not for generic product planning.
---

# Native Metal source work

Read `AGENTS.md`, `doc/ARCHITECTURE.md`, the relevant `docs/metal/VALIDATION.md` gate and the selected issue/task evidence first. Verify the checkout's real symbols, state and call graph before applying changes. Ordinary native renderer, history and resource fixes use the accepted native implementation and current contracts as their baseline. Use `original-viewer-reference` for inherited semantics, upstream parity or a specific upstream adaptation; preserve any existing owner-required comparison.

For unexplained owner rendering defects, follow the
[visual attribution gate](../visual-regression/SKILL.md#attribute-the-reported-rendering-defect-before-repair)
and the [actual-frame procedure](../metal-capture/SKILL.md#actual-frame-evidence-for-a-rendered-defect)
before behavioral repair. Reuse an already established actual-frame diagnosis;
this routing does not require capture for unrelated implementation work.

1. **Modify actual renderer code.** Keep existing non-GPU viewer behavior. Implement native Metal C++/Objective-C++ integration with `.metal` shaders and Apple/SDL3 presentation. No GL shim, translation layer, fallback engine or general renderer framework.
2. Determine resource ownership and render passes before changing their implementation: who produces/consumes color/depth, camera matrices, materials, shader variants, CPU/GPU memory, readback and synchronization. Record the native invariant under repair. Include API-semantic mapping when adapting inherited behavior; a native-only fix needs its current ownership contract.
3. Use platform-supported APIs on M1 Max, with runtime feature checks for later GPUs. Manage `MTLRenderPipelineState`, `MTLDepthStencilState`, samplers, resource binds, command buffers and in-flight lifetime explicitly. Preserve actual PBR and shader math unless correctness demands change.
4. When changing shader paths, inspect the selected native MSL variants and actual binding/pipeline owners; cover affected material alpha, depth, sRGB/gamma, winding, mip levels, texture sampling and uniforms. Compare with the accepted native output and current shader contracts. Trace corresponding GLSL/upstream frames when inherited semantics, a parity question or the selected upstream adaptation requires them. Existing owner-specific reference cases remain required.
5. Protect shared files: `pipeline.cpp`, `llviewershadermgr.cpp`, `llrender.cpp`, `llwindowsdl.cpp` and shared shader managers have one integrator at a time. Delegate independent units with exclusive paths and acceptance tests only.
6. Build and run on real macOS hardware (`tools/metal/build.sh`, `verify_app.sh`), record applicable Metal compiler/API/GPU/rendered evidence and update affected feature-matrix claims. Capture only when the selected question needs it. Handle compile/runtime defects within the selected task; record unavailable runtime checks explicitly.
7. After meaningful implementation, update the selected task evidence and recovery snapshot with source SHA, exact tests and next executable step. A task completion does not claim all product release gates pass.

Do not mark a subsystem complete because it draws a first frame. Do not claim a speedup without `gpu-validation` and paired measurements.

Inputs/prerequisites: selected renderer issue and native source/build tooling. Success is source-pinned focused correction with applicable CPU/Metal/runtime proof and explicit owner acceptance status. On failure retain the original result and specific next action. Cleanup restores temporary diagnostics/settings, closes only owned processes and preserves private captures. Use `viewer-build` and `visual-regression` at those task boundaries.
