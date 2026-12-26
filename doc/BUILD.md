# Build Rezium Viewer for macOS

Rezium Viewer builds **only on Apple Silicon macOS**, natively as ARM64. It
uses Metal and pinned PNJ2K for texture pixel decoding. The upstream
[cross-platform guide is archived](../docs/archive/upstream-build-20261129.md).

## Prerequisites

Runtime and build requirements differ. The runtime deployment target is
**macOS 26.0** (`indra/cmake/AlchemyTarget.cmake`). Full-feature release and CI
builds require **macOS SDK 27 or later**, including its Metal compiler. Native IM
translation requires SDK 26.4, but infinite-camera MetalFX interpolation needs
camera APIs compiled with SDK 27 and available at runtime. An older-SDK binary
cannot acquire those APIs after an OS update. Xcode 27.2 / SDK 27.2 was checked on
an M1 Max; hosted jobs pin Xcode 27.2 on the ARM64 `xcode-27` image. Use a complete
Xcode installation, select it with `DEVELOPER_DIR` or `xcode-select`, accept its
license and complete first launch. `xcrun --find metal` must succeed; Xcode can install a missing
MetalToolchain component with `xcodebuild -downloadComponent MetalToolchain`.

Install Homebrew and Python 3.14, then use the same dependency lists as CI:

```sh
brew bundle --file tools/metal/Brewfile
python3 -m venv .venv
source .venv/bin/activate
python3 -m pip install -r tools/metal/build-requirements.txt
```

PNJ2K requires `rustc` and `cargo` **1.100.1**. The Homebrew list includes `rustup`;
install the pinned toolchain and select its binaries for this shell without
changing the global default:

```sh
PNJ_RUSTUP="$(brew --prefix rustup)/bin/rustup"
"$PNJ_RUSTUP" toolchain install 1.100.1 --profile minimal --no-self-update
PNJ_RUST_BIN="$(dirname "$("$PNJ_RUSTUP" which --toolchain 1.100.1 rustc)")"
export PATH="$PNJ_RUST_BIN:$PATH"
```

An existing exact-version `rustc`/`cargo` pair is also accepted. The decoder helper
checks both versions and records them; it does not install Rust or change the
machine's selected toolchain.

The tested frontend versions are CMake 4.4.4, Ninja 1.13.2 and Python 3.14.6;
Python dependencies are pinned in the requirements files. Ordinary Homebrew
build tools are listed by package name; record the actual compiler, SDK and
dependency inputs with each build. Static analysis has a separate exact LLVM
version contract: use [QUALITY](../docs/QUALITY.md) for its provisioning and
controlled upgrade procedure rather than assuming a floating LLVM package is
baseline-compatible. .NET, private vcpkg registry credentials and proprietary SDKs
are unnecessary for this path.
Allow substantial disk space and time for the first build: vcpkg prepares pinned
public ports. It compiles many from source and extracts vendor ARM64 binaries
for ports such as CEF; their versions and archive hashes are pinned in the
selected registry recipes.

## Clone, bootstrap, configure and build

Choose the source **before** installing or building. `main` is the maintained
native viewer branch:

```sh
git clone --branch main --recurse-submodules \
  https://github.com/levdarkheart-lgtm/ReziumViewer.git
cd ReziumViewer
git rev-parse HEAD
```

Record the returned source SHA with the build. For an exact review candidate,
use `git switch --detach` with its full reviewed SHA before configuring. The
[transition record](../docs/maintenance/TRANSITION.md) retains source history and
[CURRENT](../docs/metal/state/CURRENT.md) identifies the current baseline.
Use a new clone/build directory for a clean-checkout proof; do not copy an old
CMake cache or application objects.

The public `codex/maintenance-transition-20261129` branch remains available as a
historical reference. From the selected checkout, install the prerequisites above,
then:

```sh
tools/metal/doctor.sh
tools/metal/build.sh bootstrap
tools/metal/build.sh configure
tools/metal/build.sh build
```

The source's submodule pins select vcpkg and Dullahan.

`bootstrap` downloads public source inputs and builds the accepted decoder in
`.cache/alchemy-deps/`. `build_pnj2k.sh` builds PNJ2K 0.3.0 / C ABI 7 at clean
revision `79ea20a8f5e14b0086538a2f9615972b3724b388`, using the pinned Rust toolchain,
floating-point decode and ARM64 runtime SIMD selection. Its ARM64-only static
archive targets macOS 26.0. CMake validates the source, archive and receipt at
`DEPS/pnj2k/build-receipt.json`, where `DEPS` is `AL_METAL_DEPS_DIR` or the default
`.cache/alchemy-deps`. A source SHA alone cannot authenticate an arbitrary decoder
archive. The message-template checkout is pinned at
`9e1954e67f9ff99e0a6335457cda92a9f84a02a1`.

PNJ2K is required for every production profile, with no runtime decoder selector
or fallback. OpenJPEG header parsing and encoding remain separate supported
functions. The tests profile additionally builds pinned OpenHTJ2K as a
test/benchmark reference; it is not linked into the production viewer.

The build wrapper defaults to Ninja, the Release configuration, optimized
vcpkg ports and the `Rezium Viewer` channel. The default development build
produces `Rezium Viewer.app`. A custom `AL_METAL_CHANNEL` changes both the
bundle and executable names. Check the directory and quit any earlier
preview using the same profile before opening the new build.

```sh
stage="$PWD/build-Darwin-ninja-os-arm64-development/newview/Release"
find "$stage" -maxdepth 1 -name '*.app' -print
# Use the actual bundle name if you configured a different channel.
app="$stage/Rezium Viewer.app"
tools/metal/verify_app.sh "$app" && open "$app"
```

An ordinary launch reuses `AlchemyNext` preferences and saved logins. Keep
that folder name and the internal build target `alchemy-bin` unchanged.

`verify_app.sh` checks Mach-O ARM64 slices only. Use the separate import/provenance
and signing checks in [RELEASING](../docs/RELEASING.md); follow
[viewer-session](../.agents/skills/viewer-session/SKILL.md) for process identity,
isolated settings and login-screen smoke. A successful build or launch does not
establish rendered quality, account functionality or performance.

## Development, tests and packaging

All supported profiles share `build.sh`, the public bootstrap and the same build
options as CI. Keep each profile's environment on every command:

| Profile | Configuration and commands | Purpose |
| --- | --- | --- |
| Development | defaults; `build.sh configure`, `build.sh build` | Ordinary viewer build, no C++ tests or packaging |
| Tests | `AL_METAL_MODE=tests tools/metal/build.sh configure`, then `build` and `test` with the same variable | Compile C++/Objective-C++ tests; execution may require Metal hardware |
| Release | `AL_METAL_MODE=release tools/metal/build.sh configure`, then `build` and `package` with the same variable | Local CPack TXZ, publication is separate |

For tests, follow [TESTING.md](TESTING.md) to select CPU checks or actual hardware
checks. `test` passes additional arguments to CTest and fails if no tests exist:

```sh
AL_METAL_MODE=tests tools/metal/build.sh build --target llcommon_tests llcorehttp_tests
AL_METAL_MODE=tests tools/metal/build.sh test -R '^(llcommon_tests|llcorehttp_tests)/'
```

Use `AL_METAL_CONFIG=OptDebug` consistently for an optimized build with assertions.
Debug ports are outside the supported release-triplet wrapper; create a separate
custom CMake build if needed. Additional CMake arguments follow `configure`.
`AL_METAL_PRESET=xcode-os-arm64` selects the supported Xcode generator; Ninja is
required for a compilation database used by [static analysis](../docs/QUALITY.md).

`AL_METAL_BUILD_DIR`, `AL_METAL_DEPS_DIR`, `AL_METAL_CHANNEL`, `AL_METAL_JOBS`
(default 3, decoder bootstrap accepts 1–4) and `AL_METAL_PACKAGE_DIR` override paths, channel,
parallelism and local package output. Paths are resolved from the repository root;
quote paths containing spaces. Never reuse a cache that configured another source
worktree. For changed dependency pins, re-run bootstrap and configure; keep old
accepted candidates separately.

## Downloads and caches

No private archive or prior project setup is required. vcpkg verifies pinned
source archives and selects ports from the manifest/registry pins. Its ordinary
public download and local binary caches can accelerate subsequent builds. To rebuild the
ports without restoring local binary packages, with a separate download cache:

```sh
mkdir -p "$PWD/.cache/isolated-downloads"
VCPKG_BINARY_SOURCES=clear VCPKG_DOWNLOADS="$PWD/.cache/isolated-downloads" \
  tools/metal/build.sh configure
```

These variables disable binary restoration and isolate downloaded archives;
vcpkg can still reuse its public Git registry metadata cache. CI may use an
Actions binary cache, and that is optional acceleration. Neither cache permits a
private decoder archive to bypass the receipt gate.

## Troubleshooting and evidence

A missing PNJ2K path/receipt means bootstrap was omitted or `AL_METAL_DEPS_DIR`
differs between commands. A changed/dirty pinned source fails closed; inspect it
before choosing a new empty dependency directory. Do not select another decoder.
A missing submodule needs `git submodule update --init --recursive`. A failed
public download should retain its URL/hash/error log and be retried after network
availability is restored. Do not bypass hash, source or architecture checks.

Preserve command, exit code, source SHA, compiler/SDK, decoder receipt and failing
logs. See [diagnostics](../docs/DIAGNOSTICS.md), [release guide](../docs/RELEASING.md)
and the [transition evidence](../docs/maintenance/TRANSITION.md) for the concrete
fresh-checkout attempt and its result. Signing status is determined from the
resulting app; a local ad-hoc signature is not Developer ID notarization.

For a headless native compile host, `tools/metal/doctor.sh --toolchain-only`
checks the toolchain and explicitly skips the physical-device probe. It does not
replace the default physical-host doctor for GPU correctness evidence.
