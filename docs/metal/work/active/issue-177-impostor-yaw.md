# Issue 177 · Impostor refresh when turning

[Issue 177](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/177) tracks PPD-875 under the native Metal architecture roadmap. The production correction is 276f4c9f0d and the regression tests are f831b7789b, based on 084b4bd832.

## Mechanism

A smooth camera turn through the signed yaw boundary can change the raw yaw by almost a full turn. Subtracting separately weighted values made a small movement appear large enough to invalidate many avatars together. LLVOAvatar now keeps the raw heading and its weight from the last successful publication. ALImpostorAngle chooses the nearest equivalent current heading before applying the existing weights. Missing or invalid references request a refresh. The existing threshold, pitch and weight checks, distance and bounds checks, profile isolation, elapsed-time policy and publication path remain in place.

## Qualification

The first interleaved trial left an unresolved question about inherited refresh timers and ordinary frame cost. Independent optimized main and candidate processes in both orders reproduced the extreme crossing stalls on main and removed the artificial bursts with the correction. Ordinary clean results varied with scene load. The complete crossing sweep had a slower clean mean despite much shorter hitches. There is no general throughput claim. Separate fixed-implementation diagnostic processes checked original production, presentation, update causes, generation history and camera movement. Genuine elapsed-time updates remain possible together after independent changes.

The focused angle, lifecycle and visibility tests passed. All nine focused rendering tests passed with Metal validation. Both builds retain the empty llbakingshadermgr test selection. Pre-existing invalid skin coefficients still exercise the guarded fallback. Independent replay of animated native avatar images, live color and depth sequences, transitions and interpolation checks found no new seam-specific corruption. This sampling does not guarantee identical pixels across changing scenes. Raw observations are private.

## Scope and follow-up

The owner accepted the direction and authorized integration and the normal Alpha workflow upon passing qualification. The owner verification field tracks a personal retest separately. No production diagnostic controls, user settings or changes from issue 176 are included. Keep issues 175 and 176 separate. If the symptom returns, reproduce with a fresh process, compare genuine angular changes against successful publications and check end-to-end timing through the following age intervals. Track release and integration receipts on issue 177.
