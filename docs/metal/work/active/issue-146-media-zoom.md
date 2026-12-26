# Issue146 — browser zoom state before creation

Tracking: https://github.com/levdarkheart-lgtm/ReziumViewer/issues/146

Start from current origin/main490208a262e4ba33825415d33b4f5eea1e2885f6 in
codex/issue-146-media-zoom, separate from the SSR145 worktree/build. Preserve
accepted70176 behavior. PPD859 is registered before repair; raw owner video,
log observations and contact sheets remain private.

## Observed report and bounded source finding

Owner70176 recording shows embedded Destinations cards, text and scrollbar
alternating approximately1x/2x inside unchanged floater bounds. Mouse hover
correlates with transitions; it does not prove a direct mouse-triggered resize.

LLMediaCtrl requests the UI page zoom before navigation creates a plugin.
At baseline, LLViewerMediaImpl::setPageZoomFactor stored the request only if the
plugin already existed. New media owners default to1x. Hidden preloaded browser
controls do not execute the draw-time corrective request. initializePlugin also
copied the previous plugin's initialization zoom over the owner's later request.
Its existing newSourceFromMediaType call already passes the owner zoom to creation.

The recorded session has distinct guide/welcome-pack pages on the same origin and
shared-daemon registrations. Dullahan's per-tab update continually reapplies zoom
in a shared CEF context, which permits contention if those requested values
differ. Actual requested/applied zoom values are not in the log; this mechanism
is not yet attributed as the owner incident's cause. No DPI/device-scale or
accelerated-versus-CPU transition is established by the video.

## Initial delegated change and qualification boundary

Retain zoom before plugin creation and across recreation in the existing owner;
avoid repeated messages for unchanged requests. Do not alter browser contexts,
cache/cookies, UI scaling, rendering, frame loops or publication ownership.
Compile and run focused CPU tests using the actual extracted setter and creation
method; preserve an unchanged-source failing control. The initial worker scope
excluded full viewer builds, GPU/UI/session work and publication. Root owns
review/integration and the later exact-build owner test recorded below.

## Local implementation and checks

Product/test commit5ebe6bd2b3 changes only llviewermedia.cpp, the focused fixture
and its generator, plus the new CMake target. The owner now stores a changed zoom
even when no plugin exists; existing creation already passes that value to the
factory. Recreation preserves this latest request instead of importing the
previous plugin's stale initialization getter. Unchanged values still emit no
message. No per-frame log, allocation or presentation work is added.

The fixture compiles the complete actual setPageZoomFactor and initializePlugin
methods; only their external collaborators are stubbed. It covers pre-navigation
and deferred creation, repeated unchanged values, live updates, recreation with a
stale old getter, previous dimensions, factory failure and retry. Generated source
from unchanged main490fails10of23checks; repaired source passes23of23.

Actual commands: tests/media_zoom_source.py --emit-source <private output>;
xcrun clang++ -std=c++20 -O2 -Wall -Wextra -Werror -arch arm64
-mmacosx-version-min=26.0 <generated source> -o <private binary>; execute that
binary. A second candidate compile/run with -O1 -g -fsanitize=address,undefined
-fno-sanitize-recover=all -fno-omit-frame-pointer also passes23of23with no report.
git diff --check passes. Exact outputs, commands and unchanged-source control
remain private. CMake wires target almedia_zoom_tests and CTest newview/media_zoom;
the canonical target has not been built by this worker.

At the initial handoff, python3 tools/metal/validate_harness.py failed for the separate branch's
reserved859without concurrent145's858and its stale generated compact index.
This is retained as a failed documentation check, not waived or reported passing.
The publication qualification below resolves both records and regenerates the index.

No doctor, full viewer build, GPU validation, live UI test, launch, push or merge
was performed by this worker. Root owns combined source/build qualification and
the owner test. At that initial handoff, PPD859 remained investigating with owner
verification pending; acceptance is recorded below.


## Owner-accepted combined review — 70187

Root reviewed and integrated product5ebe6bd separately from the SSR experiment.
Combined review app70187/sourceb74ec01698bf158c931c388a7a22cc666fcade23 passes
canonical build, newview/media_zoom plus native preferences/preset CTests,
ARM64/source/OpenHT/owned-import and strict deep ad-hoc signature gates. The
llviewermedia.cpp and both media fixture files in that source are byte-identical
to the scoped146 product commit; this branch includes no SSR product changes.

The owner explicitly confirms “destinations is fixed.” PPD859 is now verified
with owner verification passed for this report. The shared-origin contention
mechanism remains source-supported, without an isolated actual-zoom trace.
The earlier missing858/index harness failure is preserved above; the legitimate
concurrent858 record now links Issue145 and the compact index is regenerated.

Under the owner standing authorization of2026-11-30, complete scoped146 branch
publication and open a draft PR with Fixes#146. This supplies push/PR authority;
main merge, issue closure and release remain separately unapproved. Exact remote
receipts are retained with the issue/PR and private publication record. No raw
video, logs, account data or private evidence paths are uploaded.

## Authorized main integration

The owner explicitly requests both changes merged to main, GitHub push and release.
[PR147](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/147) merges at
8a53faedec7343c20c8848f0133c14dcb464a495. The prospective treeb99ac5a548 matches
the reviewed scoped branch and product files equal accepted70187/sourceb74ec01698.
GitHub documentation/tooling passed; optional hosted native validation is queued,
with no configured branch protection, rulesets or required checks. Issue146
closes through the merge. SSR remains a separate optional default-OFF change.
No raw evidence was published and the running viewer is untouched.
