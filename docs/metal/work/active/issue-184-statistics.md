# Issue 184 · Viewer frame statistics

[Issue 184](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/184) under [175](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/175) · PPD-876 · Owner approved integration and Alpha 32 publication. Base e7192df51e, tested code 7a81612aa5, arm64 Release 26.4.0.70334.

## Reading the numbers

| Stream | Observation | Consumers |
|---|---|---|
| Application | Each idle tick, including display coalescing, with the existing application clock | Application Hz, handler timing, simulation and overload protection |
| Original | One distinct main world, timestamped after successful final post submission and history settlement, confirmed by its final Metal command completing | Original FPS and frame times, Lag Meter client, asset FPS samples, opt-in automatic tuning |
| Displayed | Unique positive Metal drawable presentation times for eligible original and generated worlds | Basic and Render timing rows, status bar, Performance, presentation diagnostics |
| Generated | Positive generated presentation times from the same eligible callbacks | Frame Generation subgroup, generated FPS |

Original production can precede display or have no corresponding display. The source-frame guard excludes retained UI redraws. Metal callbacks publish to a fixed inbox. The owner sorts late observations within retained history. Calculations run at most eight times per second under ordinary operation even with all floaters closed. A new surface or session starts a new display history. Mode changes and suspension break adjacency. Pending old-epoch submissions and stale callbacks cannot seed a new segment.

The primary window contains intervals ending in the last second, using the preceding observation where available. Rate equals interval count divided by their elapsed seconds. Two observations are required for an FPS value, three for jitter. A stale primary window has no rate. Mean, median and mean absolute change between adjacent intervals use milliseconds. Advanced tails use linear interpolation at p × (n − 1), population deviation and the configured rolling period (default five seconds). Variation divides interval deviation by mean interval. Normalized jitter divides total absolute changes by total interval duration, within the period or across observed session segments.

An event occurs when the current interval exceeds the preceding interval by more than StatsFrametimeEventThreshold times that preceding interval. The event is included immediately. Session events per minute use actual observed seconds. The last minute is the trailing 60 seconds by event endpoint. A full history can limit the measured span at extreme rates. Extended results with truncated history are withheld.

## Reporting contracts

LLStats.getPerfData keeps the existing frametime arrays newest first. Graphical values use the last valid cached reading for each recording period. A validity mask prevents stale held samples from being emitted as fresh. Invalid entries are omitted. The fps array and displayed_fps describe display. New original_fps, generated_fps, original_frame_time_ms, original_frame_time_jitter_ms, application_tick_interval_ms and application_tick_hz separate the other streams. do_frame_time_us remains application execution time. The displayed and original maps hold the current snapshots. Missing numeric results are omitted. Legacy viewer-report fields retain their numeric schema, using zero if unavailable. The normalized_frametime_variance field contains the corrected dimensionless coefficient. Asset FPS count counts original-rate samples. LLTrace supplies their extrema and time-weighted mean.

AutoFPS previously accepted short service iterations through RENDER_FRAME. Only a confirmed foreground production interval can advance its cadence input now. Consumption occurs once on a rendering iteration. Existing smoothing, 50-entry median, sleep, VSync and target policies remain. Enabled automatic quality decisions can therefore differ. Particle admission remains on the clamped application clock. No rendering, scheduling, simulation or resource-budget policy changed.

## Verification and limits

65 focused Catch cases and the viewer reporting preference contract passed. Metal API and shader validation covered ordinary and deferred drawable fixtures. A first drawable can have zero presented time, reproduced before the change. The test checks the initial callback independently and requires three subsequent positive timestamps. The reducer tests cover cold startup, pressure recovery, late delivery, rates through 144 Hz, transitions and minute boundaries. A private archived replay agreed with an independent calculation. The strict graphics audit, package slice check and local signature verification passed.

On 2026-12-26 the owner requested integration and a new release after running build 70334. The normal-profile session reached the world and logged separate original, displayed and application rates. Review head 25ccc2bae2 and the release notes update preserve the tested code. This is a measurement correction. It makes no claim of faster rendering.

Translated layouts, interactive graph behavior across transitions and live tuning response have no independent qualification. Delivery ratio, missed opportunities, original age and optional slow-frame rows remain deferred. The release workflow must use the exact merge commit and the Alchemy Native Preview channel.
