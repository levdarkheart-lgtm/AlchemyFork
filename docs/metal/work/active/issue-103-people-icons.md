# Issue #103 — People icons stay on the placeholder

[Issue #103](https://github.com/levdarkheart-lgtm/AlchemyFork/issues/103) and PPD-832 track the owner report from 2026-12-11. The investigation branch starts at main `1dd825427fa5bec5f3b6495d7de671218fa0e3be`.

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

Stock fails only the assertion requiring the existing wrapper to draw the target. The private control adds one `touchContents()` call after installation of the staged texture and passes all 29 assertions. The working tree contains no application change. Cancelled or superseded uploads, replacement of an existing backing and actual patched People tabs remain to be qualified.

## Reproduction and follow-up

Private files are under `~/.codex/private/alchemy/issue-103-people-icons-20261211/`. `owner-receipt.json` and `owner-watch/` retain identity and session evidence. `native-race/` retains `icon-publication.cpp`, `build-private.py`, the exact link commands, `provenance.log`, `publish-stamp-control.diff`, `native-race-result.log` and `native-publish-stamp-result.log`.

```sh
evidence="$HOME/.codex/private/alchemy/issue-103-people-icons-20261211/native-race"
release="$HOME/.codex/worktrees/issue-102-upstream-dec10/Alchemy/build-Darwin-ninja-os-arm64-release"
python3 "$evidence/build-private.py" "$release"
"$evidence/icon-publication" '[issue-103-race]'
python3 "$evidence/build-private.py" "$release" --publish-stamp-control
"$evidence/icon-publication-publish-stamp" '[issue-103-race]'
```

The stock fixture is expected to return 42 and the private control is expected to return zero. The repair boundary is successful backing publication, with normal synchronous invalidation and upload ownership preserved. A production candidate needs an actual upload regression and owner validation of first-display Nearby, Friends and Groups; the current evidence alone leaves PPD-832 open.
