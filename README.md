<picture>
  <source srcset="doc/alchemy_logo.png">
  <img alt="Alchemy Viewer Logo" src="doc/alchemy_logo.png">
</picture>

# Alchemy — Apple Silicon viewer

[![License: LGPL 2.1](https://img.shields.io/badge/License-LGPL_2.1-blue.svg)](LICENSE)

This is an independent fork of [Alchemy Viewer](https://www.alchemyviewer.org),
a third-party client for [Second Life](https://secondlife.com). It retains
Alchemy's open-source viewer functionality and uses native Metal for application-owned
rendering. Alchemy itself derives from the [Linden Lab viewer](https://github.com/secondlife/viewer).
This fork is not affiliated with Linden Lab or the upstream Alchemy team.

The supported product is **Apple Silicon (ARM64) on macOS 26.0 or later**.
Intel Macs, Rosetta, Windows and Linux are outside this fork's supported build.
M1 Max is the first physical validation target; additional Apple Silicon features
are selected by runtime capability checks. Build-time Xcode and dependency
requirements are listed separately in [the build guide](doc/BUILD.md).

## Obtain a build

Use this fork's [Releases](https://github.com/levdarkheart-lgtm/AlchemyFork/releases)
for published packages and their checksums. Follow the identity and signing notes
for the selected release. Private owner-review candidates are separately identified
and do not imply a public release or complete feature qualification.
Upstream Alchemy downloads contain the upstream renderer and are a different product.

## Build, test and run

Start with [doc/BUILD.md](doc/BUILD.md) for prerequisites and dependency bootstrap.
The transition branch is public. Before main promotion, check it out explicitly:

```sh
git clone --branch codex/maintenance-transition-20261129 --recurse-submodules \
  https://github.com/levdarkheart-lgtm/AlchemyFork.git alchemy
cd alchemy
git rev-parse HEAD
tools/metal/doctor.sh
tools/metal/build.sh bootstrap
tools/metal/build.sh configure
tools/metal/build.sh build
```

Record the source SHA, or select the exact reviewed commit before configuring.
The remote `main` still represents the former upstream baseline. After approved
promotion, the normal checkout uses `--branch main` instead; the build guide has
that onboarding block ready for promotion. Do not infer that promotion has occurred.

The build guide defines app discovery, launch, tests mode and package preparation;
[viewer-session](.agents/skills/viewer-session/SKILL.md) verifies the intended
executable and profile before a smoke run or attended login.

## Contributor map

| Subject | Canonical guide |
| --- | --- |
| Build prerequisites, configuration and running | [Building](doc/BUILD.md) |
| Test selection and limits | [Testing](doc/TESTING.md) |
| Native renderer and application ownership | [Architecture](doc/ARCHITECTURE.md) |
| Changes, bug reports and review policy | [Contributing](CONTRIBUTING.md) |
| Manual release and package verification | [Releases](docs/RELEASING.md) |
| Logs, captures and visual review | [Diagnostics](docs/DIAGNOSTICS.md) |
| Local and CI static analysis | [Code quality](docs/QUALITY.md) |
| Current issues and retained PPD identities | [Issue index](docs/ISSUES.md) |
| Known qualification limits | [Validation gates](docs/metal/VALIDATION.md), [defect register](docs/metal/POST_PORT_DEFECTS.md) |
| Porting decisions, unsuccessful work and evidence | [Indexed archive](docs/maintenance/ARCHIVE.md) |
| Codex task routing | [AGENTS.md](AGENTS.md) |

Native rendering is the baseline. Optional reconstruction paths have their own
quality and scene-specific acceptance limits; component tests do not establish
all-scene visual parity or a viewer FPS improvement. See the architecture and issue
guides before changing accepted foliage, glass or water behavior.

## Acknowledgements and license

This work builds on Alchemy Viewer, Linden Lab and the Second Life Viewer
contributors, and the open-source dependencies in [indra/vcpkg.json](indra/vcpkg.json).
The upstream [Alchemy website](https://www.alchemyviewer.org) and
[community Discord](https://discordapp.com/invite/KugCgs6) remain useful upstream
resources. Report defects in this fork to [this fork's issue tracker](https://github.com/levdarkheart-lgtm/AlchemyFork/issues).

Alchemy is licensed under the [GNU Lesser General Public License v2.1](LICENSE),
inherited from the Linden Lab viewer. Retain source notices, dependency licenses
and [native third-party notices](indra/almetal/THIRD_PARTY_NOTICES.txt) when distributing builds.
