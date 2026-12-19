# UI responsiveness during world loading

Read-only review of main42fdfd0b9c, 19 December 2026. No architectural changes
or new performance measurements are included in the supported-mode repair.

The UI can be made more independent of world rendering. Moving the Contacts
floater alone to a worker would not unblock menus or Quit in the current design.

## Current ownership

`llappviewersdl.cpp` runs `LLAppViewer::frame/doFrame` from `SDL_AppIterate`.
That main-thread iteration handles input, idle updates, world rendering, LLUI
traversal and presentation. The viewer's menus and Contacts/People windows are
custom LLUI content within the Metal output. A main-thread GPU wait delays both
event processing and the next UI draw, even while the GPU/presentation worker
continue. The retained failure sample directly shows `reserveMainFrame` calling
`waitUntilCompleted`; no new profiler recording was made for this review.

Contacts already uses asynchronous property requests and texture fetching,
cache/decode workers and optional native upload workers. Adoption and row/widget
updates remain main-owned. `LLAvatarList::draw` refreshes rows/names while drawing;
calling it concurrently against the live tree would introduce races.

Apple permits [background Metal rendering](https://developer.apple.com/documentation/metal/creating-a-custom-metal-view).
The constraint is [main-thread AppKit event/view ownership](https://developer.apple.com/library/archive/documentation/Cocoa/Conceptual/Multithreading/ThreadSafetySummary/ThreadSafetySummary.html),
not a blanket requirement that all rendering run there. SDL normally pumps OS
events between [main iteration callbacks](https://wiki.libsdl.org/SDL3/SDL_AppEvent).

## Practical options and cost

1. Fix defective admission and long blocking work first. Unsupported interpolation
   must retain ordinary real presentation. Making GPU-pressure admission defer
   safely to another iteration also requires preserving leases, completion
   retirement and the last usable world image. Removing synchronization is unsafe.
2. A moderate follow-up is to budget/chunk costly scene/list updates and permit
   fresh UI over the latest completed world when a new world cannot be admitted.
   This needs explicit resource/presentation ownership, but avoids moving every
   widget to another thread. Prioritize visible icons where measurements support it.
3. A full split is a large project: keep events/widgets/settings on main, move
   world preparation/encoding behind immutable snapshots/queued commands, then
   compose fresh UI over completed world output. Scene pointers, camera/font/
   render globals, resource publication, cancellation, resize, shutdown and history
   transactions need audited handoffs. A coarse renderer mutex would often move
   the same stall to that mutex. No schedule or FPS estimate is established.

At runtime, safely deferring world admission is the cheapest option: it mostly
changes scheduling and does not make the GPU finish sooner. Background list
sorting/filtering moves CPU work with queue/snapshot overhead; icon decode is
already asynchronous. Independent UI refresh adds GPU composition, presentation
and shared-memory bandwidth per UI refresh. Retaining a completed world need
not copy it, but safe buffering can require additional output-sized textures and
retained resources. A full thread split also adds scene snapshots, synchronization
and possible latency; UI work can still queue behind a busy GPU. These costs
need measurement, and no percentage/FPS or engineering-time estimate is claimed.

Graceful Quit saves state, closes editors, sends logout and progresses through
`idleShutdown`; it requires a functioning application loop. Existing `forceQuit`
also marks application state rather than independently terminating the process.
A separate watchdog could provide emergency termination with possible lost state;
it cannot guarantee graceful logout. A native menu still depends on the macOS
event thread and cannot run while that thread is blocked.

Source anchors: `indra/newview/llappviewersdl.cpp:473`,
`llappviewer.cpp:1610`, `llviewerdisplay.cpp:2278`, `llviewerwindow.cpp:3200`,
`llavatarlist.cpp:204`, `llavatariconctrl.cpp:218`, `llviewertexture.cpp:1802`,
and `indra/almetal/almetalworld.cpp:3078`. These are review-baseline locations.
