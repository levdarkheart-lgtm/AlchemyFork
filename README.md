<img alt="Rezium Viewer" src="doc/rezium.png" width="144">

# Rezium Viewer

An independent [Second Life](https://secondlife.com) viewer for Apple silicon,
with a native Metal renderer.

[![License: LGPL 2.1](https://img.shields.io/badge/License-LGPL_2.1-blue.svg)](LICENSE)

Rezium Viewer runs on **Apple silicon Macs with macOS 26.0 or later**.
We test first on M1 Max and check GPU capabilities at runtime. Intel Macs,
Rosetta, Windows and Linux are outside the supported build. See the
[build guide](doc/BUILD.md) for developer requirements.

## Obtain a build

Find downloads, checksums and signing instructions on the
[Rezium Viewer releases page](https://github.com/levdarkheart-lgtm/ReziumViewer/releases).
The [ReziumViewer repository](https://github.com/levdarkheart-lgtm/ReziumViewer)
hosts the source and [issue reports](https://github.com/levdarkheart-lgtm/ReziumViewer/issues).

### Switching from Alchemy Metal

Earlier previews of this project used the name **Alchemy Metal**. Quit the old
viewer before opening `Rezium Viewer.app`. Both use the same local profile for
preferences and saved logins. Leave the `AlchemyNext` folder in place.
To check which build is running, choose **Help → About Rezium Viewer**.

## Build, test and run

Start with [doc/BUILD.md](doc/BUILD.md) for prerequisites and dependency bootstrap.
The following commands build the maintained `main` branch.

```sh
git clone --branch main --recurse-submodules \
  https://github.com/levdarkheart-lgtm/ReziumViewer.git
cd ReziumViewer
git rev-parse HEAD
tools/metal/doctor.sh
tools/metal/build.sh bootstrap
tools/metal/build.sh configure
tools/metal/build.sh build
```

Record the source SHA, or select the exact reviewed commit before configuring.
The public `codex/maintenance-transition-20261129` branch remains a historical
reference; the [transition record](docs/maintenance/TRANSITION.md) preserves its
source and validation history.

The build guide covers app discovery, launch, tests and packaging.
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

Rezium Viewer is a fork of [Alchemy Viewer](https://www.alchemyviewer.org),
which derives from [Linden Lab’s Second Life Viewer](https://github.com/secondlife/viewer).
This project is independent of Linden Lab and the upstream Alchemy team.
We thank both projects’ contributors and the maintainers of our
[open-source dependencies](indra/vcpkg.json). The
[Alchemy community Discord](https://discordapp.com/invite/KugCgs6) serves the upstream project.

Rezium Viewer retains the [GNU Lesser General Public License v2.1](LICENSE)
inherited from the upstream viewer. When distributing builds, include source
notices, dependency licenses and the
[native third-party notices](indra/almetal/THIRD_PARTY_NOTICES.txt).
