# Packaging and releasing Rezium Viewer

Only the owner authorizes public release publication. Local builds, source checks,
package validation and automated success do not grant push or publication approval.
The former port and transition branches remain historical source references.
[Main promotion](maintenance/MAIN_PROMOTION.md) records the accepted source and
[transition history](maintenance/TRANSITION.md) retains earlier evidence.

## Package names

GitHub releases and tags are in `levdarkheart-lgtm/ReziumViewer`. The manual
workflow defaults to the `Rezium Viewer` channel, producing `Rezium Viewer.app`
in `Rezium-Viewer-<tag>-macos-arm64.zip`. The examples below use a separate
`Rezium Viewer Review` channel for local and hosted package checks. The ZIP
name alone cannot identify the channel. Verify the app inside the archive.

Earlier releases retain their original names, tags and checksums.

## Validate a package locally

Use [the supported build setup](../doc/BUILD.md), then:

```sh
AL_METAL_MODE=release AL_METAL_CHANNEL='Rezium Viewer Review' tools/metal/build.sh configure
AL_METAL_MODE=release tools/metal/build.sh build
AL_METAL_MODE=release tools/metal/build.sh package
```

`package` creates a local CPack TXZ; it neither tags nor uploads anything. Extract
it into a new review directory, locate the app, run `tools/metal/verify_app.sh` and
`codesign --verify --deep --strict --verbose=2`. Inspect `codesign -dvv` to report
actual signature identity and `spctl --assess --type execute` for the local policy
result. These checks do not create a Developer ID signature or notarization.

For an alpha-format package, `verify_release.py` joins source SHA, bundle version,
owned imports/features, licenses and the actual pinned PNJ2K archive receipt. It also
checks the packaged main executable's build-version record: SDK >=27.0 and
deployment target 26.0. The verifier host's SDK is not evidence of the package's
compiled SDK:

```sh
python3 tools/metal/verify_release.py '/absolute/review/Rezium Viewer Review.app' \
  --source-sha FULL_SOURCE_SHA --tag VERSION.REVISION-alphaN \
  --pnj-receipt "$PWD/.cache/alchemy-deps/pnj2k/build-receipt.json" \
  --output /absolute/review/build-provenance.json
```

The revision must match the built source, not an invented version. Retain the
executable and `almetal_builtin.metallib` SHA-256, build options, decoder receipt,
application verification and actual signing status. Hash the distributed archive
and verify the extracted copy again. Keep account data, sessions and captures out
of public packages. Use [viewer-build](../.agents/skills/viewer-build/SKILL.md) for
the complete review identity/cleanup contract.

PNJ2K is the sole production pixel decoder; OpenJPEG remains responsible for
header parsing and encoding. The required receipt records the pinned PNJ2K source,
Rust 1.100.1 build inputs and archive identity. Package checks also verify the
decoder marker and packaged dependency notices. OpenHTJ2K is a test/benchmark
reference only, with no runtime selector or decode fallback in the viewer.

## Manual GitHub workflow

`.github/workflows/tag-release.yaml` is **workflow_dispatch only**. Release and
native CI select the ARM64 `xcode-27` runner and explicitly pin
`DEVELOPER_DIR=/Applications/Xcode_27.2.app/Contents/Developer`. Both reject an
actual selected SDK below 27.0 or an unparseable version. Dependency cache identity
includes Xcode and SDK, and package verification independently checks the built
Mach-O. The runtime deployment target remains macOS 26.0. See the
[official pinned runner manifest](https://github.com/actions/runner-images/blob/693a7c7b38612637b096bdd04dd4df230c3a8e7c/images/macos/xcode-27-arm64-Readme.md)
for toolchain availability; that manifest is not evidence of a successful workflow
run with these changes.

The manual workflow accepts:

- `source_ref`: branch/tag/full source SHA; use an immutable SHA for review.
  Its default is `main`, the maintained native baseline after owner-approved
  promotion. Select an exact reviewed commit for package qualification.
- `alpha_number`: positive release number; default 10 is a suggestion, never an
  instruction to overwrite a prior tag.
- `release_tag`: optional `VERSION.REVISION-alphaN`, checked against source version.
- `channel` records the full application name in the bundle and build metadata.
- `publish`: **false by default**. False uploads a seven-day Actions review artifact
  containing ZIP, checksum and provenance. True explicitly publishes a prerelease.

After the owner authorizes the particular remote operation, a package-only run is:

```sh
gh workflow run tag-release.yaml --repo levdarkheart-lgtm/ReziumViewer \
  --ref REVIEWED_WORKFLOW_REF -f source_ref=FULL_SOURCE_SHA \
  -f alpha_number=N -f channel='Rezium Viewer Review' -F publish=false
```

Publication requires a separate explicit owner decision and `publish=true` for
the reviewed source/tag/channel. The workflow checks existing tag identity and
refuses an existing release, builds pinned public dependencies, validates source
and version before compilation, builds one ARM64 package, verifies owned graphics
imports and PNJ2K, checks strict codesign integrity, verifies ZIP extraction,
and produces checksums/provenance. Publication creates a tag only if absent,
creates a draft prerelease with those exact assets, then publishes it. It never
moves an existing tag or overwrites an existing release. This is an alpha release
format; a new stable-channel scheme needs its own reviewed version policy.

The successful hosted Alpha9 run is historical proof of the preceding release
workflow, not a result for these changed definitions:
[run 46081361440](https://github.com/levdarkheart-lgtm/ReziumViewer/actions/runs/46081361440),
source `63779df8beae1a81b3433b5e9e17ff9082899121`, successful job
`Build and publish native macOS ARM64`. It built the app and ran Python/source/
package checks; it did **not** execute C++/GPU regression suites.

## CI and acceptance boundaries

Pull requests to `main`, the preserved native branch or `codex/maintenance-*`
review branches are eligible for:

| Check/job | Environment | What it establishes |
| --- | --- | --- |
| Documentation and tooling | Ubuntu | Harness/retained evidence, Python tests, shell syntax and strict owned-GL source policy |
| Native compile and CPU tests | `xcode-27` ARM64, Xcode 27.2 | Viewer/Metal library compilation, selected llcommon/HTTP CPU tests, selected C++ static analysis |
| actionlint | Ubuntu, changed workflows | Workflow syntax/expressions and embedded shell diagnostics |

The native job is path-filtered to source/build/tooling changes, including the
root `vcpkg` gitlink. It must not be a globally required check for docs-only PRs
without an additional always-present aggregator. Ordinary CPU selection uses
the canonical wrapper's manual/`combined_pending` exclusions; the documented
`AL_METAL_INCLUDE_MANUAL=1` opt-in is reserved for deliberate qualification.
The selected 149-file analyzer scope excludes `almetal`, `llrender` and
Objective-C++; expanding native-renderer coverage is subsequent maintenance.
API/GPU execution, screenshot/recording
comparison, live login/teleport and owner visual/performance acceptance remain
explicit hardware or attended checks in [TESTING.md](../doc/TESTING.md). A skipped
hardware test is unverified, not passed. Release publication has no automatic
push/tag/schedule trigger.

The native workflow's manual `sonar` input defaults false. Enable it only after
importing this public repository into a SonarQube Cloud OSS project, setting
`SONAR_ORGANIZATION`/`SONAR_PROJECT_KEY` repository variables and the `SONAR_TOKEN`
secret. The manual scan uses the same native compilation database; ordinary PRs
never receive that token or upload to the dashboard. The official
[scan action](https://github.com/SonarSource/sonarqube-scan-action) is pinned to
v8.5.1 commit `70bad232163b09d998ea0707ee80c0ec80798c16`; follow
[QUALITY.md](QUALITY.md) for scope and external setup. This path has not been
remotely exercised until the separate Cloud setup and an explicitly requested run.

The maintained jobs were qualified on an actual PR before main promotion. Native
run46308165659 and artifact-only package46308174280 pass on the exact sources in
[REVIEW_CORRECTIONS](maintenance/REVIEW_CORRECTIONS.md); package publication was
skipped. Those records distinguish hosted proof, local checks and retained limits.
The default branch now carries the native workflow. Branch-protection changes
remain a separate owner-controlled setup step: use actual job names/results and
preserve the path-filtered native check boundary above. Do not globally require a
path-filtered check for docs-only PRs without an always-present aggregator.
