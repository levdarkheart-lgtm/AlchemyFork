# Build the native macOS viewer

This fork builds **only on Apple Silicon macOS**, natively as ARM64. The supported
viewer uses Metal and OpenHTJ2K for texture pixel decoding. The upstream
[cross-platform guide is archived](../docs/archive/upstream-build-20261129.md).

## Prerequisites

Runtime and build requirements differ. The runtime deployment target is
**macOS 26.0** (`indra/cmake/AlchemyTarget.cmake`). Building requires **Xcode with
macOS SDK 26.4 or later**, including its Metal compiler, for native IM translation.
The transition was checked with Xcode 26.6 / SDK 26.5 on an M1 Max. Use a complete
Xcode installation, select it with `xcode-select`, accept its license and complete
first launch. `xcrun --find metal` must succeed; Xcode can install a missing
MetalToolchain component with `xcodebuild -downloadComponent MetalToolchain`.

Install Homebrew and Python 3.14, then use the same dependency lists as CI:

```sh
brew bundle --file tools/metal/Brewfile
python3 -m venv .venv
source .venv/bin/activate
python3 -m pip install -r tools/metal/build-requirements.txt
```

The tested frontend versions are CMake 4.4.4, Ninja 1.13.2 and Python 3.14.6;
Python dependencies are pinned in the requirements files. Ordinary Homebrew
build tools are listed by package name; record the actual compiler, SDK and
dependency inputs with each build. Static analysis has a separate exact LLVM
version contract: use [QUALITY](../docs/QUALITY.md) for its provisioning and
controlled upgrade procedure rather than assuming a floating LLVM package is
baseline-compatible. Rust, .NET, private
vcpkg registry credentials and proprietary SDKs are unnecessary for this path.
Allow substantial disk space and time for the first build: vcpkg prepares pinned
public ports. It compiles many from source and extracts vendor ARM64 binaries
for ports such as CEF; their versions and archive hashes are pinned in the
selected registry recipes.

## Clone, bootstrap, configure and build

Choose the source **before** installing or building. The transition branch is
public. Until the native viewer is promoted to `main`, use its explicit branch:

```sh
git clone --branch codex/maintenance-transition-20261129 --recurse-submodules \
  https://github.com/levdarkheart-lgtm/AlchemyFork.git alchemy
cd alchemy
git rev-parse HEAD
```

Record the returned source SHA with the build. For an exact review candidate,
use `git switch --detach` with its full reviewed SHA before configuring. The
[transition record](../docs/maintenance/TRANSITION.md) retains source history and
[CURRENT](../docs/metal/state/CURRENT.md) identifies the current baseline.
Use a new clone/build directory for a clean-checkout proof; do not copy an old
CMake cache or application objects.

After approved promotion into `main`, normal main-based onboarding becomes:

```sh
git clone --branch main --recurse-submodules \
  https://github.com/levdarkheart-lgtm/AlchemyFork.git alchemy
cd alchemy
```

At promotion, make that main-based block the default entry point. Keep the former
transition branch/history available as a reference. The branch/default change is
an owner-approved operation, not a prerequisite that contributors should infer
has already occurred.

From either selected source checkout, install the prerequisites above, then:

```sh
tools/metal/doctor.sh
tools/metal/build.sh bootstrap
tools/metal/build.sh configure
tools/metal/build.sh build
```

The source's submodule pins select vcpkg and Dullahan. Do not build the old remote
`main` as this native viewer before the promotion has actually occurred.

`bootstrap` downloads public source inputs and builds the accepted decoder in
`.cache/alchemy-deps/`. It uses the existing provenance-producing
`build_openhtj2k.sh`: clean OpenHTJ2K revision
`72ea0450d2b522a88e7dbb9c1a9c164fb029c1f2`, M1 tuning, ARM64-only static archive,
macOS 26.0 deployment target and a receipt checked by CMake. A source SHA alone
cannot authenticate an arbitrary decoder archive. The message-template checkout
is pinned at `9e1954e67f9ff99e0a6335457cda92a9f84a02a1`. No decode fallback exists;
OpenJPEG header parsing and encoding remain separate supported functions.

The default is Ninja, Release configuration, channel `Alchemy Native Development`,
with optimized release-only vcpkg ports. The build directory is
`build-Darwin-ninja-os-arm64-development`. The resulting app is under
`newview/Release/` in that directory. Discover its actual bundle name rather than
assuming a name from an old candidate:

```sh
find build-Darwin-ninja-os-arm64-development/newview/Release -maxdepth 1 -name '*.app' -print
# Substitute the exact returned path:
tools/metal/verify_app.sh '/absolute/path/to/Your Viewer.app'
open '/absolute/path/to/Your Viewer.app'
```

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
(default 3, decoder accepts 1–8) and `AL_METAL_PACKAGE_DIR` override paths, channel,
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

A missing OpenHTJ2K path/receipt means bootstrap was omitted or `AL_METAL_DEPS_DIR`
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
