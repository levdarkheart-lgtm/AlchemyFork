# Reproducible offline Aurora WGSL → native MSL

This is an **offline developer tool**. It is not linked into the viewer and adds
no Rust, Naga, wgpu or WebGPU runtime dependency to the application.

Source algorithm: Aurora `ee458fbf1d95e98c5b3a55c0027a523bb28d7e7f`, the WGSL
port of FidelityFX FSR 3.1 from SDK 1.1.4, plus only the four shader patches from
Aurora PR6141 at `e5b5a8bc7f95410e826e55721b830fb8879beae3`. The canonical
patched pass modules and their unchanged scoped import receipt are in
[`../wgsl`](../wgsl/README.md). Their complete blobs deliberately differ from the
PR head because unrelated upstream changes were excluded. The four modules are
concatenated with the unmodified pinned `common.wgsl` from the evaluation vendor
directory; `fsr.rs`, native host graph, resources and ABI retain the original base.
Aurora's notices, GPL licence and AMD's MIT notice remain there. The generated
files retain provenance comments. They are produced rather than hand edited.

Run from the repository root with the pinned Cargo dependencies. The retained
evaluation compiler/toolchain is Rust1.99.0. The scoped import receipt records
Rust/Cargo1.100.1, which also reproduced the original base bundle byte-identically.
The same Homebrew compiler can regenerate the production bundle offline:

```
RUSTC=/opt/homebrew/bin/rustc /opt/homebrew/bin/cargo run --release --locked --offline --manifest-path tools/metal/aurora-native/translator/Cargo.toml -- "$PWD"
python3 tools/metal/aurora-native/translator/manifest.py --write
```

Naga is the **same Aurora fork/revision as the evaluated wgpu Metal backend**:
`6c13013b3f9c8a7e45154d45d120ada0cbe55a23`. Its MSL backend emits Metal 4.0,
explicit binding slots, bounds restriction for indexing/buffers/image loads,
normal loop bounding and integer-division checks. These retain the evaluated
backend's normal checked shader translation
policies, including its selected MSL 4.0 language on this macOS26 host. This
uses classic Metal APIs; it is not a Metal 4 command-system migration. Full
chronological output parity is checked independently. Whole modules retain all entry
points, including RCAS. The viewer optionally executes RCAS after accumulation:
the saved 0–100% control defaults to80%, and0% skips the pass. RCAS reads the
current unsharpened internal image and writes display output, preserving temporal
feedback. Its positive strength uses the pinned upstream exponential mapping.

Bindings are intentionally auditable: uniform buffer 0, sampler 0, texture N
for WGSL binding N, storage buffer N for binding N. Runtime-array byte lengths
are bound at buffer 30, in Naga's global declaration order. The component uses
Rezium Viewer’s existing completion-owned frame pages for the 208-byte constant ABI,
not per-world staging buffers.

`indra/almetal/shaders/aurora/*.metal` are the generated inspectable MSL.
`sources.h` embeds exactly these source bytes in the single production
`alAuroraShaders` namespace. No second bundle, selector or fallback is generated.
The native component compiles each module once during early preparation, using
`MTLLanguageVersion4_0` and `preserveInvariance=YES`, matching the evaluated
Metal backend's selected language, invariance and floating-point defaults. Defaults for floating-point compilation remain Metal's
normal defaults. A compilation failure rejects eligibility before jitter.
The compiler version is therefore part of application/test provenance; no
claim of compiler-independent binary equivalence is made.

The generated header also contains Naga's authoritative **entry-point name
reflection**, and every native PSO uses those names. Names need not be identical
to the WGSL spelling: the pinned `fs_farthest_depth_mip1` and
`fs_shading_change_mip0` become trailing-underscore MSL identifiers. The factory
requires both vertex and fragment functions before creating a PSO, because
Metal otherwise permits a vertex-only pipeline that silently clears a target.
The reflection/embedding tests retain this actual counterexample:

```
python3 -m unittest discover -s tools/metal/aurora-native/translator -p 'test_*.py' -v
```

The handwritten integration shaders live in `almetalaurora.mm`. The convention
adapter preserves reverse-Z depth, converts the viewer’s RG previous-minus-current
input pixels to Aurora's ZW current-minus-previous UV, and maps a nonzero
composition flag to Aurora's documented normal-X marker 2. The reconstruction
still generates its own reactive mask from **genuine**
opaque-before-transparency versus final HDR color. Glow resolve preserves the
reconstructed RGB and samples the original alpha linearly at the jitter-adjusted
UV, matching the viewer’s existing glow convention. These integration passes are
included in measured component cost.

With a viewer exposure texture, one small compute dispatch copies the
208-byte parameter block into GPU storage and writes the current effective
exposure into that block. In-flight worlds use distinct completion-owned
buffers. The generated code applies the same current exposure to current
samples and unexposed history, then removes it before writing scene-linear
RGB and luma history. Pre-exposure and its frame-to-frame ratio remain unity.
The no-texture component path uses unit exposure. Both paths use the same
pinned generated shaders and parameter ABI.

The runtime graph and fixed constants follow pinned `fsr.rs`. The only host
lifecycle adaptation stages parity/frame index/previous jitter until successful
main-world submission; an abandoned encode cannot advance history. Native
tracked resources are retained by the existing command-completion mechanism.

Verify generated identities without regenerating:

```
python3 tools/metal/aurora-native/translator/manifest.py
```
