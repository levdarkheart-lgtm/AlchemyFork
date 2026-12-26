# Issue #103 — People icons stay on the placeholder

[Issue #103](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/103) and PPD-832 track the owner report from 2026-12-11. The investigation branch starts at main `1dd825427fa5bec5f3b6495d7de671218fa0e3be`.

## Live observation

The owner was already running Native Review 26.4.0.69874 from `54d23c1857453e27f18830d4880ff00c731b8a03`. Its `indra` tree is identical to the investigation base, `29433b13ddc5215c53ce19294927090597ec513c`. The executable SHA-256 is `8489dab9b7c50bf10ac61a0b23352a84d75533442107cea03464790a16f9d35c`. The active log identifies `OpenHTJ2K 0.27.0` and world entry. The read-only watcher backfilled byte zero and continued against the existing PID. The viewer had the log open, as verified with `lsof`. The investigation made no viewer settings or navigation changes.

Nearby initially displayed one portrait and ten solid-gray placeholders. The owner switched to Friends and returned to Nearby. All ten rows visible at the after check showed their portraits. Nearby membership changed during the session, so this is a before-and-after check of the affected view with overlapping rows. A separate Groups observation included a gray icon. Friends and Groups lack a matched live reproduction, and the log lacks a per-row link between an icon UUID and the publication event. Routine asset failures in the broader session are unassigned to these rows.

## Source and mechanism

- The avatar and group paths obtain their icon IDs independently. `LLIconCtrl::onVisibilityChange` releases the wrapper when hidden and reacquires the same UUID when shown. `LLUIImageList::loadUIImage` creates a fresh wrapper for `BOOST_ICON` without storing it in the persistent UI-image cache. The visibility behavior is inherited from original Alchemy.
- `LLImageGL::createMetalTexture` advances the content stamp when an upload is staged. `LLUIImage::drawCached` keys recorded draw data on that stamp. During the gap before publication, the Metal slot can still bind the default gray texture, which the draw record captures.
- `LLImageGL::syncTexName` makes the staged Metal backing authoritative without advancing the UI cache stamp. The next draw can reuse the record that binds the fallback. The fresh wrapper after a tab switch draws from the now-published backing. Original Alchemy keyed its cache on the published GL name. Native commit `2e255de87cb85a3f0147c694a32ad39a9191334e` changed the key to the native content stamp. This locates the mechanism in source history.

## Offscreen native control

The fixture uses the existing Metal draw-cache and readback machinery with the retained ARM64 Release libraries from issue #102. It stages a green icon while the shared image renders a red fallback, publishes the staged backing, and reads the same pixel from the existing and recreated UI wrappers. Both wrappers reference the same image object.

| Run | Content stamp before, staged, published | Existing wrapper after publication | Fresh wrapper |
| --- | --- | --- | --- |
| Stock, exit 42 | 0 / 2 / 2 | Red fallback | Green target |
| Private publication-stamp control, exit 0 | 0 / 2 / 3 | Green target | Green target |

Stock fails only the assertion requiring the existing wrapper to draw the target. The private control adds one `touchContents()` call after installation of the staged texture and passes all 29 assertions. The private control keeps the original early stamp to isolate the fault. The repair below moves the stamp to publication.

## Repair and regression

`1eb98a8f9e` advances the content stamp after successful installation of pending native backing and before publication observers run. Staging and cancellation leave the published stamp alone. Synchronous creation, updates and invalidation still advance it where they become visible. The same published stamp keys UI recordings and the shadow-caster cache. People tab logic and icon requests are unchanged.

`90ffb10777` adds a rendered regression that retains one `LLUIImage` through staging, cancellation, first publication and replacement. It compares exact RGBA readback and checks stamp changes. With the new test linked against the stock Release object, the stale-placeholder and staging assertions fail as expected (47/52, exit 42). With the fixed Release object, all 52 pass. Five UI and replay-diagnostic cases pass 134 assertions. The combined texture and UI run passes 46 cases and 8,179 assertions with Metal API and GPU validation. The filters are `[native-image-coverage],[texture-tuple],[upstream-texture],[LLUIImage],[native-replay-diagnostics]`. The run recompiles the changed production source and test sources with the retained compatible Release dependencies.

## Reproduction

Private files are under `~/.codex/private/alchemy/issue-103-people-icons-20261211/`. `owner-receipt.json` and `owner-watch/` retain identity and session evidence. `native-race/` retains `icon-publication.cpp`, `build-private.py`, the exact link commands, `provenance.log`, `publish-stamp-control.diff`, `native-race-result.log` and `native-publish-stamp-result.log`.

```sh
evidence="$HOME/.codex/private/alchemy/issue-103-people-icons-20261211/native-race"
release="$HOME/.codex/worktrees/issue-102-upstream-dec10/Alchemy/build-Darwin-ninja-os-arm64-release"
python3 "$evidence/build-private.py" "$release"
"$evidence/icon-publication" '[issue-103-race]'
python3 "$evidence/build-private.py" "$release" --publish-stamp-control
"$evidence/icon-publication-publish-stamp" '[issue-103-race]'
```

The stock fixture is expected to return 42 and the private control is expected to return zero. The committed regression can also run via `llrender_tests '[icon-publication]'` with `MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1`. The current regression scripts, source identities and logs are in `candidate-regression-control/` under the same private evidence root. The matching live package and owner verification are tracked separately.

## Owner review build

Native Review 26.4.0.69880 embeds `90ffb10777394a0e8bafe8631f87710f91c7463d`. Its complete `indra` tree is `da1d903cbccaf5161aa0e7053b92a661c50e4d0d`. Local evidence, exact package commands and the extracted app are under `~/Alchemy-candidates/issue-103-people-icons-20261211/`. `build-review.sh` uses the canonical Release configuration and pinned dependencies. Doctor, the Release build and TXZ package, 346 ARM64 checks, ad-hoc deep signature verification, exact embedded source and OpenHTJ2K receipt verification, and the strict first-party source audit pass. The archive SHA-256 is `f5a1b66af0b273ae4e530cb1d0853c532b3ffe7831ebcc4ef21dad551f6dc052`. `SHA256SUMS` also records executable and shader identities.

The exact extracted app reached `STATE_STARTED` with the normal saved login and continuous log watch. No ERROR or FATAL entry was recorded by the world-entry check. The watcher identified the running executable and the viewer reported OpenHTJ2K 0.27.0. The viewer stays open for the owner's first-display checks of Nearby, Friends and Groups. The owner requested to perform those checks personally.

## Owner acceptance and integration

On December 11 the owner tested Native Review 69880, confirmed the People icon fix and explicitly authorized merging and pushing to main and closing issue #103. The integration review compares the complete `indra` tree against `90ffb10777394a0e8bafe8631f87710f91c7463d` so the result carries the exact reviewed implementation and regression. The production diff contains only the texture publication fix and its rendered regression.
