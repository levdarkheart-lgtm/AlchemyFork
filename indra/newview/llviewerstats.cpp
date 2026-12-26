/**
 * @file llviewerstats.cpp
 * @brief LLViewerStats class implementation
 *
 * $LicenseInfo:firstyear=2002&license=viewerlgpl$
 * Second Life Viewer Source Code
 * Copyright (C) 2010, Linden Research, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation;
 * version 2.1 of the License only.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
 *
 * Linden Research, Inc., 945 Battery Street, San Francisco, CA  94111  USA
 * $/LicenseInfo$
 */

#include "llviewerprecompiledheaders.h"

#include "alrendercapabilities.h"
#include "alsafepreferencetelemetry.h"

#include "llviewerstats.h"
#include "llviewerthrottle.h"

#include "message.h"
#include "llfloaterreg.h"
#include "llmemory.h"
#include "llrender.h"
#include "llfocusmgr.h"
#include "../almetal/almetaloriginalframes.h"
#include "../almetal/almetaldevice.h"
#if LL_DARWIN
#include "../almetal/almetalsurface.h"
#endif
#include "lltimer.h"

#include "llappviewer.h"

#include "pipeline.h"
#include "lltexturefetch.h"
#include "llviewerobjectlist.h"
#include "llviewertexturelist.h"
#include "lltexlayer.h"
#include "lltexlayerparams.h"
#include "llsurface.h"
#include "llvlmanager.h"
#include "llagent.h"
#include "llagentcamera.h"
#include "llviewercontrol.h"
#include "llversioninfo.h"
#include "llfloatertools.h"
#include "lldebugview.h"
#include "llviewerregion.h"
#include "llvoavatar.h"
#include "llvoavatarself.h"
#include "llworld.h"
#include "llfeaturemanager.h"
#include "llviewernetwork.h"
#include "llmeshrepository.h" //for LLMeshRepository::sBytesReceived
#include "llperfstats.h"
#include "aloriginalcadence.h"
#include "llsdserialize.h"
#include "llsdutil.h"
#include "llcorehttputil.h"
#include "llinventorymodel.h"
#include "lltranslate.h"
#include <cmath>
#if LL_VELOPACK
#include "llvelopack.h"
#endif

namespace LLStatViewer
{

LLTrace::CountStatHandle<>  FPS("FPS", "Successfully produced original worlds"),
                            APPLICATION_TICKS("applicationticks", "Application service iterations"),
                            PACKETS_IN("Packets In", "Packets received"),
                            PACKETS_LOST("packetsloststat", "Packets lost"),
                            PACKETS_OUT("packetsoutstat", "Packets sent"),
                            TEXTURE_PACKETS("texturepacketsstat", "Texture data packets received"),
                            CHAT_COUNT("chatcount", "Chat messages sent"),
                            IM_COUNT("imcount", "IMs sent"),
                            OBJECT_CREATE("objectcreate", "Number of objects created"),
                            OBJECT_REZ("objectrez", "Object rez count"),
                            LOGIN_TIMEOUTS("logintimeouts", "Number of login attempts that timed out"),
                            LSL_SAVES("lslsaves", "Number of times user has saved a script"),
                            ANIMATION_UPLOADS("animationuploads", "Animations uploaded"),
                            FLY("fly", "Fly count"),
                            TELEPORT("teleport", "Teleport count"),
                            DELETE_OBJECT("deleteobject", "Objects deleted"),
                            SNAPSHOT("snapshot", "Snapshots taken"),
                            UPLOAD_SOUND("uploadsound", "Sounds uploaded"),
                            UPLOAD_TEXTURE("uploadtexture", "Textures uploaded"),
                            EDIT_TEXTURE("edittexture", "Changes to textures on objects"),
                            KILLED("killed", "Number of times killed"),
                            TEX_BAKES("texbakes", "Number of times avatar textures have been baked"),
                            TEX_REBAKES("texrebakes", "Number of times avatar textures have been forced to rebake"),
                            NUM_NEW_OBJECTS("numnewobjectsstat", "Number of objects in scene that were not previously in cache");

LLTrace::CountStatHandle<LLUnit<F64, LLUnits::Kilotriangles> >
                            TRIANGLES_DRAWN("trianglesdrawnstat");

LLTrace::EventStatHandle<LLUnit<F64, LLUnits::Kilotriangles> >
                            TRIANGLES_DRAWN_PER_FRAME("trianglesdrawnperframestat");

LLTrace::CountStatHandle<F64Kilobytes >
                            ACTIVE_MESSAGE_DATA_RECEIVED("activemessagedatareceived", "Message system data received on all active regions"),
                            LAYERS_NETWORK_DATA_RECEIVED("layersdatareceived", "Network data received for layer data (terrain)"),
                            OBJECT_NETWORK_DATA_RECEIVED("objectdatareceived", "Network data received for objects"),
                            ASSET_UDP_DATA_RECEIVED("assetudpdatareceived", "Network data received for assets (animations, sounds) over UDP message system"),
                            TEXTURE_NETWORK_DATA_RECEIVED("texturedatareceived", "Network data received for textures"),
                            MESSAGE_SYSTEM_DATA_IN("messagedatain", "Incoming message system network data"),
                            MESSAGE_SYSTEM_DATA_OUT("messagedataout", "Outgoing message system network data");

SimMeasurement<>            SIM_TIME_DILATION("simtimedilation", "Simulator time scale", LL_SIM_STAT_TIME_DILATION),
                            SIM_FPS("simfps", "Simulator framerate", LL_SIM_STAT_FPS),
                            SIM_PHYSICS_FPS("simphysicsfps", "Simulator physics framerate", LL_SIM_STAT_PHYSFPS),
                            SIM_AGENT_UPS("simagentups", "", LL_SIM_STAT_AGENTUPS),
                            SIM_SCRIPT_EPS("simscripteps", "", LL_SIM_STAT_SCRIPT_EPS),
                            SIM_SKIPPED_SILHOUETTE("simsimskippedsilhouettesteps", "", LL_SIM_STAT_SKIPPEDAISILSTEPS_PS),
                            SIM_MAIN_AGENTS("simmainagents", "Number of avatars in current region", LL_SIM_STAT_NUMAGENTMAIN),
                            SIM_CHILD_AGENTS("simchildagents", "Number of avatars in neighboring regions", LL_SIM_STAT_NUMAGENTCHILD),
                            SIM_OBJECTS("simobjects", "", LL_SIM_STAT_NUMTASKS),
                            SIM_ACTIVE_OBJECTS("simactiveobjects", "Number of scripted and/or moving objects", LL_SIM_STAT_NUMTASKSACTIVE),
                            SIM_ACTIVE_SCRIPTS("simactivescripts", "Number of scripted objects", LL_SIM_STAT_NUMSCRIPTSACTIVE),
                            SIM_IN_PACKETS_PER_SEC("siminpps", "", LL_SIM_STAT_INPPS),
                            SIM_OUT_PACKETS_PER_SEC("simoutpps", "", LL_SIM_STAT_OUTPPS),
                            SIM_PENDING_DOWNLOADS("simpendingdownloads", "", LL_SIM_STAT_PENDING_DOWNLOADS),
                            SIM_PENDING_UPLOADS("simpendinguploads", "", LL_SIM_STAT_PENDING_UPLOADS),
                            SIM_PENDING_LOCAL_UPLOADS("simpendinglocaluploads", "", LL_SIM_STAT_PENDING_LOCAL_UPLOADS),
                            SIM_PHYSICS_PINNED_TASKS("physicspinnedtasks", "", LL_SIM_STAT_PHYSICS_PINNED_TASKS),
                            SIM_PHYSICS_LOD_TASKS("physicslodtasks", "", LL_SIM_STAT_PHYSICS_LOD_TASKS);

SimMeasurement<LLUnit<F64, LLUnits::Percent> >
                            SIM_PERCENTAGE_SCRIPTS_RUN("simpctscriptsrun", "", LL_SIM_STAT_PCTSCRIPTSRUN),
                            SIM_SKIPPED_CHARACTERS_PERCENTAGE("simsimpctsteppedcharacters", "", LL_SIM_STAT_PCTSTEPPEDCHARACTERS);

LLTrace::SampleStatHandle<> FPS_SAMPLE("fpssample"),
                            PRESENTED_FPS("presentedfps", "Displayed worlds including generated images, one second"),
                            ORIGINAL_FPS("originalfps", "Original world production, one second"),
                            GENERATED_FPS("generatedfps", "Presented generated images, one second"),
                            NUM_IMAGES("numimagesstat"),
                            NUM_RAW_IMAGES("numrawimagesstat"),
                            NUM_MATERIALS("nummaterials"),
                            NUM_OBJECTS("numobjectsstat"),
                            NUM_ACTIVE_OBJECTS("numactiveobjectsstat"),
                            VISIBLE_AVATARS("visibleavatars", "Visible Avatars"),
                            SHADER_OBJECTS("shaderobjects", "Object Shaders"),
                            DRAW_DISTANCE("drawdistance", "Draw Distance"),
                            WINDOW_WIDTH("windowwidth", "Window width"),
                            WINDOW_HEIGHT("windowheight", "Window height");

LLTrace::SampleStatHandle<LLUnit<F32, LLUnits::Percent> >
                            PACKETS_LOST_PERCENT("packetslostpercentstat");

static LLTrace::SampleStatHandle<bool>
                            CHAT_BUBBLES("chatbubbles", "Chat Bubbles Enabled");

LLTrace::SampleStatHandle<F64Megabytes > FORMATTED_MEM("formattedmemstat");

SimMeasurement<F64Milliseconds >    SIM_FRAME_TIME("simframemsec", "", LL_SIM_STAT_FRAMEMS),
                                                    SIM_NET_TIME("simnetmsec", "", LL_SIM_STAT_NETMS),
                                                    SIM_OTHER_TIME("simsimothermsec", "", LL_SIM_STAT_SIMOTHERMS),
                                                    SIM_PHYSICS_TIME("simsimphysicsmsec", "", LL_SIM_STAT_SIMPHYSICSMS),
                                                    SIM_PHYSICS_STEP_TIME("simsimphysicsstepmsec", "", LL_SIM_STAT_SIMPHYSICSSTEPMS),
                                                    SIM_PHYSICS_SHAPE_UPDATE_TIME("simsimphysicsshapeupdatemsec", "", LL_SIM_STAT_SIMPHYSICSSHAPEMS),
                                                    SIM_PHYSICS_OTHER_TIME("simsimphysicsothermsec", "", LL_SIM_STAT_SIMPHYSICSOTHERMS),
                                                    SIM_AI_TIME("simsimaistepmsec", "", LL_SIM_STAT_SIMAISTEPTIMEMS),
                                                    SIM_AGENTS_TIME("simagentmsec", "", LL_SIM_STAT_AGENTMS),
                                                    SIM_IMAGES_TIME("simimagesmsec", "", LL_SIM_STAT_IMAGESMS),
                                                    SIM_SCRIPTS_TIME("simscriptmsec", "", LL_SIM_STAT_SCRIPTMS),
                                                    SIM_SPARE_TIME("simsparemsec", "", LL_SIM_STAT_SIMSPARETIME),
                                                    SIM_SLEEP_TIME("simsleepmsec", "", LL_SIM_STAT_SIMSLEEPTIME),
                                                    SIM_PUMP_IO_TIME("simpumpiomsec", "", LL_SIM_STAT_IOPUMPTIME);

SimMeasurement<F64Kilobytes >   SIM_UNACKED_BYTES("simtotalunackedbytes", "", LL_SIM_STAT_TOTAL_UNACKED_BYTES);
SimMeasurement<F64Megabytes >   SIM_PHYSICS_MEM("physicsmemoryallocated", "", LL_SIM_STAT_SIMPHYSICSMEMORY);

LLTrace::SampleStatHandle<F64Milliseconds > ORIGINAL_MEAN("originalmean"),
                                            ORIGINAL_MEDIAN("originalmedian"),
                                            ORIGINAL_JITTER("originaljitter"),
                                            ORIGINAL_P95("originalp95"),
                                            ORIGINAL_P99("originalp99"),
                                            ORIGINAL_DEVIATION("originaldeviation"),
                                            FRAMETIME_JITTER("frametimejitter", "Mean absolute change in consecutive displayed intervals over one second"),
                                            FRAMETIME("frametime", "Mean displayed interval over the last second"),
                                            APPLICATION_INTERVAL("applicationinterval", "Application tick interval"),
                                            SIM_PING("simpingstat"),
                                            FRAMETIME_JITTER_99TH("frametimejitter99", "99th percentile of displayed jitter over the configured period."),
                                            FRAMETIME_JITTER_95TH("frametimejitter95", "95th percentile of displayed jitter over the configured period."),
                                            FRAMETIME_99TH("frametime99", "99th percentile of displayed intervals over the configured period."),
                                            FRAMETIME_95TH("frametime95", "95th percentile of displayed intervals over the configured period."),
                                            FRAMETIME_JITTER_CUMULATIVE("frametimejitcumulative", "Cumulative displayed jitter over the session."),
                                            FRAMETIME_JITTER_STDDEV("frametimejitterstddev", "Population standard deviation of displayed jitter over the configured period."),
                                            FRAMETIME_STDDEV("frametimestddev", "Population standard deviation of displayed intervals over the configured period.");

LLTrace::SampleStatHandle<F64> FRAMETIME_JITTER_EVENTS("frametimeevents", "Displayed intervals exceeding the relative worsening threshold this session."),
                                FRAMETIME_JITTER_EVENTS_PER_MINUTE("frametimeeventspm", "Average events per minute of observed display time."),
                                FRAMETIME_JITTER_EVENTS_LAST_MINUTE("frametimeeventslastmin", "Displayed events in the last 60 seconds.");

LLTrace::SampleStatHandle<U32> TIMING_VALIDITY("timingvalidity");
LLTrace::SampleStatHandle<U64> DOFRAME_TIME_US("doframetimeus", "doFrame wall time in microseconds.");

LLTrace::SampleStatHandle<F64> NOTRMALIZED_FRAMETIME_JITTER_SESSION("normalizedframetimejitter", "Normalized displayed jitter over the session.");
LLTrace::SampleStatHandle<F64> NFTV("nftv", "Population standard deviation of displayed intervals divided by their mean over the configured period.");
LLTrace::SampleStatHandle<F64> NORMALIZED_FRAMTIME_JITTER_PERIOD("normalizedframetimejitterperiod", "Normalized displayed jitter over the configured period.");

LLTrace::EventStatHandle<LLUnit<F64, LLUnits::Meters> > AGENT_POSITION_SNAP("agentpositionsnap", "agent position corrections");

LLTrace::EventStatHandle<>  LOADING_WEARABLES_LONG_DELAY("loadingwearableslongdelay", "Wearables took too long to load");

LLTrace::EventStatHandle<F64Milliseconds >  REGION_CROSSING_TIME("regioncrossingtime", "CROSSING_AVG"),
                                                                UPDATE_STACKTIME("updatestacktime", "UPDATE_SECS"),
                                                                NETWORK_STACKTIME("networkstacktime", "NETWORK_SECS"),
                                                                IMAGE_STACKTIME("imagestacktime", "IMAGE_SECS"),
                                                                REBUILD_STACKTIME("rebuildstacktime", "REBUILD_SECS"),
                                                                RENDER_STACKTIME("renderstacktime", "RENDER_SECS");

LLTrace::EventStatHandle<F64Seconds >   AVATAR_EDIT_TIME("avataredittime", "Seconds in Edit Appearance"),
                                                            TOOLBOX_TIME("toolboxtime", "Seconds using Toolbox"),
                                                            MOUSELOOK_TIME("mouselooktime", "Seconds in Mouselook");

LLTrace::EventStatHandle<LLUnit<F32, LLUnits::Percent> > OBJECT_CACHE_HIT_RATE("object_cache_hits");

LLTrace::EventStatHandle<F64Seconds >   TEXTURE_FETCH_TIME("texture_fetch_time");

LLTrace::SampleStatHandle<LLUnit<F32, LLUnits::Percent> >  SCENERY_FRAME_PCT("scenery_frame_pct");
LLTrace::SampleStatHandle<LLUnit<F32, LLUnits::Percent> >  AVATAR_FRAME_PCT("avatar_frame_pct");
LLTrace::SampleStatHandle<LLUnit<F32, LLUnits::Percent> >  HUDS_FRAME_PCT("huds_frame_pct");
LLTrace::SampleStatHandle<LLUnit<F32, LLUnits::Percent> >  UI_FRAME_PCT("ui_frame_pct");
LLTrace::SampleStatHandle<LLUnit<F32, LLUnits::Percent> >  SWAP_FRAME_PCT("swap_frame_pct");
LLTrace::SampleStatHandle<LLUnit<F32, LLUnits::Percent> >  IDLE_FRAME_PCT("idle_frame_pct");



LLTrace::SampleStatHandle<U32> WEBRTC_PACKETS_IN_LOST("webrtc_packets_in_lost", "Lost incoming packets"),
    WEBRTC_PACKETS_IN_RECEIVED("webrtc_packets_in_recv", "Incoming packets received"),
    WEBRTC_PACKETS_OUT_SENT("webrtc_packets_out_sent", "Outgoing packets sent"),
    WEBRTC_PACKETS_OUT_LOST("webrtc_packets_out_lost", "Lost outgoing packets");

LLTrace::SampleStatHandle<F32> WEBRTC_JITTER_OUT("webrtc_jitter_out", "Timing variation of outgoing audio"),
    WEBRTC_JITTER_IN("webrtc_jitter_in", "Timing variation of incoming audio"),
    WEBRTC_LATENCY("webrtc_latency", "Round-trip audio delay"),
    WEBRTC_UPLOAD_BANDWIDTH("webrtc_upload_bandwidth", "Estimated upload bandwidth"),
    WEBRTC_JITTER_BUFFER("webrtc_jitter_buffer", "Average delay added to smooth incoming audio");

}

struct LLViewerStats::Timing
{
    using Originals = ALMetalOriginalFrames<std::shared_ptr<const ALMetalCommandCompletion>>;
    Originals pending;
    ALMetalFrameTiming production;
    ALApplicationTickRate application;
    TimingSnapshot displayed, original;
    ALMetalFrameTiming::IntervalHistory display_history, original_history;
    const ALMetalSurface* surface = nullptr;
    U64 generation = 0;
    S32 resolution = -1;
    bool active = false, interpolation = false, fresh = false;
    ALOriginalCadence tuning;
    F64 next_refresh = 0., now = 0.;
    // History for derived graphs is sampled at the same bounded cadence as
    // the UI. Raw interval graphs retain every observed adjacency instead.
    struct Series
    {
        std::array<F64, 200> history{};
        size_t count = 0;
        F64 value = ALMetalFrameTiming::unavailable;
        void push(F64 v)
        {
            value = v;
            if (!std::isfinite(v)) return;
            if (count == history.size())
            {
                std::move(history.begin() + 1, history.end(), history.begin());
                --count;
            }
            history[count++] = v;
        }
    };
    std::array<Series, static_cast<size_t>(Metric::Count)> plots;
    void publish(Metric metric, F64 value) { plots[static_cast<size_t>(metric)].push(value); }

    void collect()
    {
        static LLCachedControl<F32> threshold(gSavedSettings, "StatsFrametimeEventThreshold", 0.1f);
        pending.drain([](const auto& completion)
        {
            switch (completion->status())
            {
                case ALMetalCommandStatus::completed: return Originals::Result::completed;
                case ALMetalCommandStatus::enqueued:
                case ALMetalCommandStatus::committed:
                case ALMetalCommandStatus::scheduled: return Originals::Result::pending;
                default: return Originals::Result::failed;
            }
        }, [&](double time, bool foreground)
        {
            if (!production.observe(time, threshold())) return;
            add(LLStatViewer::FPS, 1);
            if (foreground) ++gForegroundFrameCount;
            const double fps = production.currentRate();
            if (std::isfinite(fps)) sample(LLStatViewer::FPS_SAMPLE, fps);
            tuning.confirm(time, foreground, LLPerfStats::SMOOTHING_PERIODS);
        });
    }
};

LLViewerStats::LLViewerStats()
:   mTiming(std::make_unique<Timing>())
{
    getRecording().start();
}

LLViewerStats::~LLViewerStats() = default;

void LLViewerStats::resetStats()
{
    getRecording().reset();
    if (const auto* surface = gGL.getMetalPresentationSurface()) surface->presentationStats(false);
    // Keep storage addresses stable for any open LLStatBar providers.
    mTiming->production.reset();
    mTiming->pending = {};
    mTiming->resolution = -1;
    mTiming->active = false;
    mTiming->original = mTiming->displayed = {};
    mTiming->original_history.clear();
    mTiming->display_history.clear();
    for (auto& series : mTiming->plots) series.count = 0;
}

void LLViewerStats::applicationTick(F64 time)
{
    mTiming->application.observe(time);
    add(LLStatViewer::APPLICATION_TICKS, 1);
}

void LLViewerStats::beginTimingIteration(bool in_world, bool interpolation, bool paused)
{
    auto& t = *mTiming;
    t.fresh = false;
    static LLCachedControl<S32> resolution(gSavedSettings, "RenderMetalMainResolutionMode", 0);
    const auto* surface = gGL.getMetalPresentationSurface();
    const auto generation = surface ? surface->info().generation : 0;
    const bool active = in_world && !paused;
    if (t.active == active && t.interpolation == interpolation && t.surface == surface &&
        t.generation == generation && t.resolution == resolution()) return;

    // Do not infer cross-epoch intervals. Preserve already established
    // session totals when the same surface changes mode or is suspended.
    t.collect();
    t.pending = {};
    t.production.discontinuity();
    t.original = t.displayed = {};
    t.tuning = {};
    t.next_refresh = 0.;
    t.original_history.clear();
    t.display_history.clear();
    for (auto& series : t.plots)
    {
        series.count = 0;
        series.value = ALMetalFrameTiming::unavailable;
    }
    t.active = active;
    t.interpolation = interpolation;
    t.surface = surface;
    t.generation = generation;
    t.resolution = resolution();
    if (surface)
    {
        surface->presentationStats(true);
        surface->breakStatisticsContinuity();
    }
}

void LLViewerStats::worldSubmitted(U32 source, std::shared_ptr<const ALMetalCommandCompletion> completion)
{
    auto& t = *mTiming;
    if (t.active && t.pending.submitted(source, ALMetalSurface::statisticsTime(),
                                       std::move(completion), gFocusMgr.getAppHasFocus()))
        t.fresh = true;
}

bool LLViewerStats::claimWorldDisplay(U32 source, U64 background)
{
    return mTiming->fresh && mTiming->pending.claimDisplay(source, background);
}

const LLViewerStats::TimingSnapshot& LLViewerStats::originals() const noexcept { return mTiming->original; }
const LLViewerStats::TimingSnapshot& LLViewerStats::displayed() const noexcept { return mTiming->displayed; }
F64 LLViewerStats::applicationHz() const noexcept { return mTiming->application.rate(); }

F64 LLViewerStats::takeTuningInterval() noexcept
{
    return mTiming->tuning.consume(mTiming->fresh && gFocusMgr.getAppHasFocus());
}

F64 LLViewerStats::originalLagMS() const noexcept
{
    const auto& t = *mTiming;
    if (t.original.latest && !t.original.intervals_valid &&
        t.now - t.original.latest >= ALMetalFrameTiming::window_seconds)
        return (t.now - t.original.latest) * 1000.;
    return t.original.meanMS();
}

LLViewerStats::Plot LLViewerStats::timingPlot(Metric metric) const noexcept
{
    const auto& t = *mTiming;
    const auto& original = t.original_history;
    const auto& display = t.display_history;
    const auto& s = t.plots[static_cast<size_t>(metric)];
    switch (metric)
    {
        case Metric::Mean:
        case Metric::Median:
            return {s.value, t.displayed.meanMS(), display.interval_seconds.data(), &display.interval_samples, 1000.};
        case Metric::Jitter:
            return {s.value, s.value, display.jitter_seconds.data(), &display.jitter_samples, 1000.};
        case Metric::OriginalMean:
        case Metric::OriginalMedian:
            return {s.value, t.original.meanMS(), original.interval_seconds.data(), &original.interval_samples, 1000.};
        case Metric::OriginalJitter:
            return {s.value, s.value, original.jitter_seconds.data(), &original.jitter_samples, 1000.};
        default: return {s.value, s.value, s.history.data(), &s.count, 1.};
    }
}

void LLViewerStats::updatePresentedFPS()
{
    auto& t = *mTiming;
    t.collect();
    if (gFrameTimeSeconds.value() < t.next_refresh) return;
    t.next_refresh = gFrameTimeSeconds.value() + .125;
    static LLCachedControl<S32> period(gSavedSettings, "StatsFrametimeSampleSeconds", 5);
    static LLCachedControl<F32> threshold(gSavedSettings, "StatsFrametimeEventThreshold", .1f);
    t.now = ALMetalSurface::statisticsTime();
    if (!t.active)
    {
        sample(LLStatViewer::TIMING_VALIDITY, U32(0));
        return;
    }
    t.original = t.production.snapshot(t.now, true, &t.original_history, period());
    if (const auto* surface = gGL.getMetalPresentationSurface())
        t.displayed = surface->presentationStats(true, true, &t.display_history, period(), threshold());

    const auto& d = t.displayed;
    const auto& o = t.original;
    const auto scalar = [&](Metric key, auto& stat, F64 value)
    {
        t.publish(key, value);
        if (std::isfinite(value)) sample(stat, value);
    };
    const auto milliseconds = [&](Metric key, auto& stat, F64 value)
    {
        t.publish(key, value);
        if (std::isfinite(value)) sample(stat, F64Milliseconds(value));
    };
    using namespace LLStatViewer;
    scalar(Metric::Displayed, PRESENTED_FPS, d.rate());
    scalar(Metric::Original, ORIGINAL_FPS, o.rate());
    scalar(Metric::Generated, GENERATED_FPS, d.generated_valid ? d.generated_fps : ALMetalFrameTiming::unavailable);
    milliseconds(Metric::Mean, FRAMETIME, d.meanMS());
    t.publish(Metric::Median, d.medianMS());
    milliseconds(Metric::Jitter, FRAMETIME_JITTER, d.jitterMS());
    scalar(Metric::Session, NOTRMALIZED_FRAMETIME_JITTER_SESSION, d.normalized_session);
    scalar(Metric::Period, NORMALIZED_FRAMTIME_JITTER_PERIOD, d.normalized_period);
    scalar(Metric::Variation, NFTV, d.normalized_variation);
    scalar(Metric::EventsPerMinute, FRAMETIME_JITTER_EVENTS_PER_MINUTE, d.events_per_minute);
    scalar(Metric::EventsLastMinute, FRAMETIME_JITTER_EVENTS_LAST_MINUTE, d.events_last_minute);
    scalar(Metric::Events, FRAMETIME_JITTER_EVENTS,
        std::isfinite(d.cumulative_jitter) ? F64(d.events) : ALMetalFrameTiming::unavailable);
    milliseconds(Metric::Cumulative, FRAMETIME_JITTER_CUMULATIVE, 1000.*d.cumulative_jitter);
    milliseconds(Metric::Jitter99, FRAMETIME_JITTER_99TH, 1000.*d.jitter_p99);
    milliseconds(Metric::Jitter95, FRAMETIME_JITTER_95TH, 1000.*d.jitter_p95);
    milliseconds(Metric::JitterDeviation, FRAMETIME_JITTER_STDDEV, 1000.*d.jitter_stddev);
    milliseconds(Metric::Frame99, FRAMETIME_99TH, 1000.*d.frame_p99);
    milliseconds(Metric::Frame95, FRAMETIME_95TH, 1000.*d.frame_p95);
    milliseconds(Metric::FrameDeviation, FRAMETIME_STDDEV, 1000.*d.frame_stddev);
    milliseconds(Metric::OriginalMean, ORIGINAL_MEAN, o.meanMS());
    milliseconds(Metric::OriginalMedian, ORIGINAL_MEDIAN, o.medianMS());
    milliseconds(Metric::OriginalJitter, ORIGINAL_JITTER, o.jitterMS());
    milliseconds(Metric::Original95, ORIGINAL_P95, 1000.*o.frame_p95);
    milliseconds(Metric::Original99, ORIGINAL_P99, 1000.*o.frame_p99);
    milliseconds(Metric::OriginalDeviation, ORIGINAL_DEVIATION, 1000.*o.frame_stddev);
    // LLTrace carries the last sample into idle periods. Mark which fields
    // are meaningful instead of sampling NaN or manufacturing a zero.
    static_assert(static_cast<U32>(Metric::Count) <= 32);
    U32 valid = 0;
    for (U32 i = 0; i < t.plots.size(); ++i)
        if (std::isfinite(t.plots[i].value)) valid |= 1u << i;
    sample(TIMING_VALIDITY, valid);
}

void LLViewerStats::addToMessage(LLSD &body)
{
    LLSD &misc = body["misc"];

    misc["Version"] = true;

    body["AgentPositionSnaps"] = getRecording().getSum(LLStatViewer::AGENT_POSITION_SNAP).value(); //mAgentPositionSnaps.asLLSD();
    LL_INFOS() << "STAT: AgentPositionSnaps: Mean = " << getRecording().getMean(LLStatViewer::AGENT_POSITION_SNAP).value() << "; StdDev = " << getRecording().getStandardDeviation(LLStatViewer::AGENT_POSITION_SNAP).value()
            << "; Count = " << getRecording().getSampleCount(LLStatViewer::AGENT_POSITION_SNAP) << LL_ENDL;
}

// *NOTE:Mani The following methods used to exist in viewer.cpp
// Moving them here, but not merging them into LLViewerStats yet.
U32     gTotalLandIn = 0,
        gTotalLandOut = 0,
        gTotalWaterIn = 0,
        gTotalWaterOut = 0;

F32     gAveLandCompression = 0.f,
        gAveWaterCompression = 0.f,
        gBestLandCompression = 1.f,
        gBestWaterCompression = 1.f,
        gWorstLandCompression = 0.f,
        gWorstWaterCompression = 0.f;

U32Bytes                gTotalWorldData,
                                gTotalObjectData,
                                gTotalTextureData;
U32                             gSimPingCount = 0;
U32Bits             gObjectData;
F32Milliseconds     gAvgSimPing(0.f);
// rely on default initialization
U32Bytes            gTotalTextureBytesPerBoostLevel[LLViewerTexture::MAX_GL_IMAGE_CATEGORY];

extern U32  gVisCompared;
extern U32  gVisTested;

void update_statistics()
{
    LL_PROFILE_ZONE_SCOPED;

    LLViewerStats::instance().updatePresentedFPS();

    gTotalWorldData += gVLManager.getTotalBytes();
    gTotalObjectData += gObjectData;

    // make sure we have a valid time delta for this frame
    if (gFrameIntervalSeconds > 0.f)
    {
        if (gAgentCamera.getCameraMode() == CAMERA_MODE_MOUSELOOK)
        {
            record(LLStatViewer::MOUSELOOK_TIME, gFrameIntervalSeconds);
        }
        else if (gAgentCamera.getCameraMode() == CAMERA_MODE_CUSTOMIZE_AVATAR)
        {
            record(LLStatViewer::AVATAR_EDIT_TIME, gFrameIntervalSeconds);
        }
        else if (LLFloaterReg::instanceVisible("build"))
        {
            record(LLStatViewer::TOOLBOX_TIME, gFrameIntervalSeconds);
        }
    }

    LLTrace::Recording& last_frame_recording = LLTrace::get_frame_recording().getLastRecording();

    record(LLStatViewer::TRIANGLES_DRAWN_PER_FRAME, last_frame_recording.getSum(LLStatViewer::TRIANGLES_DRAWN));

    sample(LLStatViewer::DRAW_DISTANCE,   (F64)gSavedSettings.getF32("RenderFarClip"));
    sample(LLStatViewer::CHAT_BUBBLES,    gSavedSettings.getBOOL("UseChatBubbles"));

    if (gAgent.getRegion() && isAgentAvatarValid())
    {
        LLCircuitData *cdp = gMessageSystem->mCircuitInfo.findCircuit(gAgent.getRegion()->getHost());
        if (cdp)
        {
            sample(LLStatViewer::SIM_PING, F64Milliseconds(cdp->getPingDelay()));
            gAvgSimPing = ((gAvgSimPing * gSimPingCount) + cdp->getPingDelay()) / (gSimPingCount + 1);
            gSimPingCount++;
        }
        else
        {
            sample(LLStatViewer::SIM_PING, U32Seconds(10));
        }
    }

    F64Bits layer_bits = gVLManager.getLandBits() + gVLManager.getWindBits() + gVLManager.getCloudBits();
    add(LLStatViewer::LAYERS_NETWORK_DATA_RECEIVED, layer_bits);
    add(LLStatViewer::OBJECT_NETWORK_DATA_RECEIVED, gObjectData);
    add(LLStatViewer::ASSET_UDP_DATA_RECEIVED, F64Bits(gTransferManager.getTransferBitsIn(LLTCT_ASSET)));
    gTransferManager.resetTransferBitsIn(LLTCT_ASSET);

    sample(LLStatViewer::VISIBLE_AVATARS, LLVOAvatar::sNumVisibleAvatars);
    LLWorld *world = LLWorld::getInstance(); // not LLSingleton
    if (world)
    {
        world->updateNetStats();
        world->requestCacheMisses();
    }

    // Reset all of these values.
    gVLManager.resetBitCounts();
    gObjectData = (U32Bytes)0;
//  gDecodedBits = 0;

    // Only update texture stats periodically so that they are less noisy
    {
        static const F32 texture_stats_freq = 10.f;
        static LLFrameTimer texture_stats_timer;
        if (texture_stats_timer.getElapsedTimeF32() >= texture_stats_freq)
        {
            gTotalTextureData = LLViewerStats::instance().getRecording().getSum(LLStatViewer::TEXTURE_NETWORK_DATA_RECEIVED);
            texture_stats_timer.reset();
        }
    }

    if (LLFloaterReg::instanceVisible("scene_load_stats"))
    {
        static const F32 perf_stats_freq = 1;
        static LLFrameTimer perf_stats_timer;
        if (perf_stats_timer.getElapsedTimeF32() >= perf_stats_freq)
        {
            LLStringUtil::format_map_t args;
            LLPerfStats::bufferToggleLock.lock(); // prevent toggle for a moment

            auto tot_frame_time_raw = LLPerfStats::StatsRecorder::getSceneStat(LLPerfStats::StatType_t::RENDER_FRAME);
            // cumulative avatar time (includes idle processing, attachments and base av)
            auto tot_avatar_time_raw = LLPerfStats::ms_to_raw(LLVOAvatar::getTotalGPURenderTime());
            // cumulative avatar render specific time (a bit arbitrary as the processing is too.)
            // auto tot_av_idle_time_raw = LLPerfStats::StatsRecorder::getSum(AvType, LLPerfStats::StatType_t::RENDER_IDLE);
            // auto tot_avatar_render_time_raw = tot_avatar_time_raw - tot_av_idle_time_raw;
            // the time spent this frame on the "display()" call. Treated as "tot time rendering"
            auto tot_render_time_raw = LLPerfStats::StatsRecorder::getSceneStat(LLPerfStats::StatType_t::RENDER_DISPLAY);
            // sleep time is basically forced sleep when window out of focus
            auto tot_sleep_time_raw = LLPerfStats::StatsRecorder::getSceneStat(LLPerfStats::StatType_t::RENDER_SLEEP);
            // time spent on UI
            auto tot_ui_time_raw = LLPerfStats::StatsRecorder::getSceneStat(LLPerfStats::StatType_t::RENDER_UI);
            // cumulative time spent rendering HUDS
            auto tot_huds_time_raw = LLPerfStats::StatsRecorder::getSceneStat(LLPerfStats::StatType_t::RENDER_HUDS);
            // "idle" time. This is the time spent in the idle poll section of the main loop
            auto tot_idle_time_raw = LLPerfStats::StatsRecorder::getSceneStat(LLPerfStats::StatType_t::RENDER_IDLE);
            // similar to sleep time, induced by FPS limit
            //auto tot_limit_time_raw = LLPerfStats::StatsRecorder::getSceneStat(LLPerfStats::StatType_t::RENDER_FPSLIMIT);
            // swap time is time spent in swap buffer
            auto tot_swap_time_raw = LLPerfStats::StatsRecorder::getSceneStat(LLPerfStats::StatType_t::RENDER_SWAP);

            LLPerfStats::bufferToggleLock.unlock();

             auto tot_frame_time_ns = LLPerfStats::raw_to_ns(tot_frame_time_raw);
            auto tot_avatar_time_ns = LLPerfStats::raw_to_ns(tot_avatar_time_raw);
            auto tot_huds_time_ns = LLPerfStats::raw_to_ns(tot_huds_time_raw);
            // UI time includes HUD time so dedut that before we calc percentages
            auto tot_ui_time_ns = LLPerfStats::raw_to_ns(tot_ui_time_raw - tot_huds_time_raw);

            // auto tot_sleep_time_ns          = LLPerfStats::raw_to_ns( tot_sleep_time_raw );
            // auto tot_limit_time_ns          = LLPerfStats::raw_to_ns( tot_limit_time_raw );

            // auto tot_render_time_ns         = LLPerfStats::raw_to_ns( tot_render_time_raw );
            auto tot_idle_time_ns = LLPerfStats::raw_to_ns(tot_idle_time_raw);
            auto tot_swap_time_ns = LLPerfStats::raw_to_ns(tot_swap_time_raw);
            auto tot_scene_time_ns = LLPerfStats::raw_to_ns(tot_render_time_raw - tot_avatar_time_raw - tot_swap_time_raw - tot_ui_time_raw);
            // auto tot_overhead_time_ns  = LLPerfStats::raw_to_ns( tot_frame_time_raw - tot_render_time_raw - tot_idle_time_raw );

            // // remove time spent sleeping for fps limit or out of focus.
            // tot_frame_time_ns -= tot_limit_time_ns;
            // tot_frame_time_ns -= tot_sleep_time_ns;

            if (tot_frame_time_ns != 0)
            {
                auto pct_avatar_time = (tot_avatar_time_ns * 100) / tot_frame_time_ns;
                auto pct_huds_time = (tot_huds_time_ns * 100) / tot_frame_time_ns;
                auto pct_ui_time = (tot_ui_time_ns * 100) / tot_frame_time_ns;
                auto pct_idle_time = (tot_idle_time_ns * 100) / tot_frame_time_ns;
                auto pct_swap_time = (tot_swap_time_ns * 100) / tot_frame_time_ns;
                auto pct_scene_render_time = (tot_scene_time_ns * 100) / tot_frame_time_ns;
                pct_avatar_time = llclamp(pct_avatar_time, 0., 100.);
                pct_huds_time = llclamp(pct_huds_time, 0., 100.);
                pct_ui_time = llclamp(pct_ui_time, 0., 100.);
                pct_idle_time = llclamp(pct_idle_time, 0., 100.);
                pct_swap_time = llclamp(pct_swap_time, 0., 100.);
                pct_scene_render_time = llclamp(pct_scene_render_time, 0., 100.);
                if (tot_sleep_time_raw == 0)
                {
                    sample(LLStatViewer::SCENERY_FRAME_PCT, (U32)ll_round(pct_scene_render_time));
                    sample(LLStatViewer::AVATAR_FRAME_PCT, (U32)ll_round(pct_avatar_time));
                    sample(LLStatViewer::HUDS_FRAME_PCT, (U32)ll_round(pct_huds_time));
                    sample(LLStatViewer::UI_FRAME_PCT, (U32)ll_round(pct_ui_time));
                    sample(LLStatViewer::SWAP_FRAME_PCT, (U32)ll_round(pct_swap_time));
                    sample(LLStatViewer::IDLE_FRAME_PCT, (U32)ll_round(pct_idle_time));
                }
            }
            else
            {
                LL_WARNS("performance") << "Scene time 0. Skipping til we have data." << LL_ENDL;
            }
            perf_stats_timer.reset();
        }
    }
}

/*
 * The sim-side LLSD is in newsim/llagentinfo.cpp:forwardViewerStats.
 *
 * There's also a compatibility shim for the old fixed-format sim
 * stats in newsim/llagentinfo.cpp:processViewerStats.
 *
 * If you move stats around here, make the corresponding changes in
 * those locations, too.
 */
void send_viewer_stats(bool include_preferences)
{
    // IW 9/23/02 I elected not to move this into LLViewerStats
    // because it depends on too many viewer.cpp globals.
    // Someday we may want to merge all our stats into a central place
    // but that day is not today.

    // Only send stats if the agent is connected to a region.
    if (!gAgent.getRegion())
    {
        return;
    }

    LLSD body;
    std::string url = gAgent.getRegion()->getCapability("ViewerStats");

    if (url.empty()) {
        LL_WARNS() << "Could not get ViewerStats capability" << LL_ENDL;
        return;
    }

    LLViewerStats::instance().getRecording().pause();

    LLSD &agent = body["agent"];

    time_t ltime;
    time(&ltime);
    F32 run_time = F32(LLFrameTimer::getUptimeSeconds());

    agent["start_time"] = S32(ltime - S32(run_time));

    // The first stat set must have a 0 run time if it doesn't actually
    // contain useful data in terms of FPS, etc.  We use half the
    // SEND_STATS_PERIOD seconds as the point at which these statistics become
    // valid.  Data warehouse uses a 0 value here to easily discard these
    // records with non-useful FPS values etc.
    if (run_time < (SEND_STATS_PERIOD / 2))
    {
        agent["run_time"] = 0.0f;
    }
    else
    {
        agent["run_time"] = run_time;
    }

    // report time the viewer has spent in the foreground
    const F32 foreground_time = gForegroundTime.getElapsedTimeF32();
    agent["foreground_time"] = foreground_time;

    // send fps only for time app spends in foreground. There is none yet if the window has not had
    // focus since the scene load started, and the division would send 0/0.
    agent["fps"] = foreground_time > 0.f ? (F32)gForegroundFrameCount / foreground_time : 0.f;

    const auto& displayed = LLViewerStats::instance().displayed();
    // Existing numeric protocol has no unavailable sentinel.
    const auto finite_or_zero = [](F64 value) { return std::isfinite(value) ? value : 0.; };
    agent["normalized_session_jitter"] = finite_or_zero(displayed.normalized_session);
    agent["normalized_frametime_variance"] = finite_or_zero(displayed.normalized_variation);
    agent["normalized_period_jitter"] = finite_or_zero(displayed.normalized_period);

    agent["version"] = LLVersionInfo::instance().getChannelAndVersion();
    std::string language = LLUI::getLanguage();
    agent["language"] = language;

    agent["sim_fps"] = ((F32) gFrameCount - gSimFrames) /
        (F32) (gRenderStartTime.getElapsedTimeF32() - gSimLastTime);

    gSimLastTime = gRenderStartTime.getElapsedTimeF32();
    gSimFrames   = (F32) gFrameCount;

    agent["agents_in_view"] = LLVOAvatar::sNumVisibleAvatars;
    agent["ping"] = gAvgSimPing.value();
    agent["meters_traveled"] = gAgent.getDistanceTraveled();
    agent["regions_visited"] = gAgent.getRegionsVisited();
    agent["mem_use"] = LLMemory::getCurrentRSS() / 1024.0;
    agent["translation"] = LLTranslate::instance().asLLSD();

    LLSD &system = body["system"];

    system["ram"] = (S32) gSysMemory.getPhysicalMemoryKB().value();
    system["os"] = LLOSInfo::instance().getOSStringSimple();
    system["cpu"] = gSysCPU.getCPUString();
    system["cpu_sse"] = gSysCPU.getSSEVersions();
    system["cpu_simd"] = gSysCPU.getSIMDVersions();
    system["cpu_mhz"] = gSysCPU.getMHz();
    system["address_size"] = ADDRESS_SIZE;
    system["os_bitness"] = LLOSInfo::instance().getOSBitness();
    system["hardware_concurrency"] = (LLSD::Integer) std::thread::hardware_concurrency();
    unsigned char MACAddress[MAC_ADDRESS_BYTES];
    LLUUID::getNodeID(MACAddress);
    std::string macAddressString = llformat("%02x-%02x-%02x-%02x-%02x-%02x",
                                            MACAddress[0],MACAddress[1],MACAddress[2],
                                            MACAddress[3],MACAddress[4],MACAddress[5]);
    system["mac_address"] = macAddressString;
    system["serial_number"] = LLAppViewer::instance()->getSerialNumber();
#if LL_DARWIN
    const std::string gpu_desc = gRenderCapabilities.identity();
    const std::string gpu_vendor = gRenderCapabilities.vendor();
    const std::string gpu_version = gRenderCapabilities.version();
#else
    const std::string gpu_desc = llformat(
        "%-6s Class %d ",
        gGLManager.mGLVendorShort.substr(0,6).c_str(),
        (S32)LLFeatureManager::getInstance()->getGPUClass())
        + gGLManager.getRawGLString();
    const std::string gpu_vendor = gGLManager.mGLVendorShort;
    const std::string gpu_version = gGLManager.mDriverVersionVendorString;
#endif

    system["gpu"] = gpu_desc;
    system["gpu_class"] = (S32)LLFeatureManager::getInstance()->getGPUClass();
    system["gpu_memory_bandwidth"] = LLFeatureManager::getInstance()->getGPUMemoryBandwidth();
    system["gpu_vendor"] = gpu_vendor;
    system["gpu_version"] = gpu_version;
#if LL_DARWIN
    system["renderer_backend"] = "Metal";
    system["opengl_version"] = "not present";
    system["gpu_vram_mb"] = (S32)gRenderCapabilities.memoryBudgetMB();
    system["glsl_version"] = "not present";
#else
    system["opengl_version"] = gGLManager.mGLVersionString;
    system["gpu_vram_mb"] = (S32)gGLManager.mVRAM;
    system["glsl_version"] = llformat("%d.%d", gGLManager.mGLSLVersionMajor, gGLManager.mGLSLVersionMinor);
#endif

    // Resource usage
    // getAvailableMemKB might be a bit stale, but that's fine, this is statistics,
    // not a debug tool.
    // TODO: 26.3 branch introduced getAvailableCommitMemMB, use that on windows
    system["ram_avail_mb"] = (S32Megabytes)(LLMemory::getAvailableMemKB()).value();
    system["ram_allocated_mb"] = (S32Megabytes)(LLMemory::getAllocatedMemKB()).value();
    static constexpr F64 BYTES_TO_MB = 1024.0 * 1024.0;
    F64 texture_bytes_alloc = LLImageGL::getTextureBytesAllocated() / BYTES_TO_MB;
    F64 vertex_bytes_alloc = LLVertexBuffer::getBytesAllocated() / BYTES_TO_MB;
    system["gpu_vram_tracked_mb"] = (F32)(texture_bytes_alloc + vertex_bytes_alloc);

    gGLManager.asLLSD(system["gl"]);


    S32 shader_level = 0;
    if (LLPipeline::sRenderDeferred)
    {
        if (gPipeline.resourceInputs().mShadowDetail > 0)
        {
            shader_level = 5;
        }
        else if (gPipeline.resourceInputs().mSSAO)
        {
            shader_level = 4;
        }
        else
        {
            shader_level = 3;
        }
    }
    else
    {
        shader_level = 2;
    }



    system["shader_level"] = shader_level;

    LLSD &download = body["downloads"];

    download["world_kbytes"] = F64Kilobytes(gTotalWorldData).value();
    download["object_kbytes"] = F64Kilobytes(gTotalObjectData).value();
    download["texture_kbytes"] = F64Kilobytes(gTotalTextureData).value();
    download["mesh_kbytes"] = LLMeshRepository::sBytesReceived/1024.0;

    LLSD &in = body["stats"]["net"]["in"];

    in["kbytes"] = gMessageSystem->mTotalBytesIn / 1024.0;
    in["packets"] = (S32) gMessageSystem->mPacketsIn;
    in["compressed_packets"] = (S32) gMessageSystem->mCompressedPacketsIn;
    in["savings"] = (gMessageSystem->mUncompressedBytesIn -
                     gMessageSystem->mCompressedBytesIn) / 1024.0;

    LLSD &out = body["stats"]["net"]["out"];

    out["kbytes"] = gMessageSystem->mTotalBytesOut / 1024.0;
    out["packets"] = (S32) gMessageSystem->mPacketsOut;
    out["compressed_packets"] = (S32) gMessageSystem->mCompressedPacketsOut;
    out["savings"] = (gMessageSystem->mUncompressedBytesOut -
                      gMessageSystem->mCompressedBytesOut) / 1024.0;

    LLSD &fail = body["stats"]["failures"];

    fail["send_packet"] = (S32) gMessageSystem->mSendPacketFailureCount;
    fail["dropped"] = (S32) gMessageSystem->getTotalNumDroppedPackets();
    fail["resent"] = (S32) gMessageSystem->mResentPackets;
    fail["failed_resends"] = (S32) gMessageSystem->mFailedResendPackets;
    fail["off_circuit"] = (S32) gMessageSystem->mOffCircuitPackets;
    fail["invalid"] = (S32) gMessageSystem->mInvalidOnCircuitPackets;
#if LL_VELOPACK
    fail["missing_updater"] = !velopack_is_installed();
#else
    fail["missing_updater"] = true;
#endif

    LLSD &inventory = body["inventory"];
    inventory["usable"] = gInventory.isInventoryUsable();
    LLSD& validation_info = inventory["validation_info"];
    gInventory.mValidationInfo->asLLSD(validation_info);

    body["ui"] = LLSD();

    // Misc stats, two strings and two ints
    // These are not expecticed to persist across multiple releases
    // Comment any changes with your name and the expected release revision
    // If the current revision is recent, ping the previous author before overriding
    LLSD &misc = body["stats"]["misc"];

    misc["string_1"] = llformat("Unused");

    misc["string_2"] = llformat("Unused");
    misc["int_1"] = LLSD::Integer(0);
    misc["int_2"] = LLSD::Integer(0);

    LL_INFOS() << "Misc Stats: int_1: " << misc["int_1"] << " int_2: " << misc["int_2"] << LL_ENDL;
    LL_INFOS() << "Misc Stats: string_1: " << misc["string_1"] << " string_2: " << misc["string_2"] << LL_ENDL;

    body["DisplayNamesEnabled"] = gSavedSettings.getBOOL("UseDisplayNames");
    body["DisplayNamesShowUsername"] = gSavedSettings.getBOOL("NameTagShowUsernames");

    // Preferences
    if (include_preferences)
    {
        bool diffs_only = true; // only log preferences that differ from default
        // This body is logged and posted: extensible preference storage is not
        // a safe telemetry schema, even when only nondefault values are used.
        body["preferences"] = ALSafePreferenceTelemetry::build(gSavedSettings.asLLSD(diffs_only));
    }

    body["MinimalSkin"] = false;


    LL_INFOS("LogViewerStatsPacket") << "Sending viewer statistics: " << body << LL_ENDL;
    LL_DEBUGS("LogViewerStatsPacket");
    std::string filename("viewer_stats_packet.xml");
    llofstream of(filename.c_str());
    LLSDSerialize::toPrettyXML(body,of);
    LL_ENDL;

    // The session ID token must never appear in logs
    body["session_id"] = gAgentSessionID;

    LLViewerStats::getInstance()->addToMessage(body);

    LLCoreHttpUtil::HttpCoroutineAdapter::messageHttpPost(url, body,
        "Statistics posted to sim", "Failed to post statistics to sim");
    LLViewerStats::instance().getRecording().resume();
}

LLTimer& LLViewerStats::PhaseMap::getPhaseTimer(const std::string& phase_name)
{
    phase_map_t::iterator iter = mPhaseMap.find(phase_name);
    if (iter == mPhaseMap.end())
    {
        LLTimer timer;
        mPhaseMap[phase_name] = timer;
    }
    LLTimer& timer = mPhaseMap[phase_name];
    return timer;
}

void LLViewerStats::PhaseMap::startPhase(const std::string& phase_name)
{
    LLTimer& timer = getPhaseTimer(phase_name);
    timer.start();
    //LL_DEBUGS("Avatar") << "startPhase " << phase_name << LL_ENDL;
}

void LLViewerStats::PhaseMap::clearPhases()
{
    //LL_DEBUGS("Avatar") << "clearPhases" << LL_ENDL;

    mPhaseMap.clear();
}

LLSD LLViewerStats::PhaseMap::asLLSD()
{
    LLSD result;
    for (phase_map_t::iterator iter = mPhaseMap.begin(); iter != mPhaseMap.end(); ++iter)
    {
        const std::string& phase_name = iter->first;
        result[phase_name]["completed"] = LLSD::Integer(!(iter->second.getStarted()));
        result[phase_name]["elapsed"] = iter->second.getElapsedTimeF32();
    }
    return result;
}

// static initializer
//static
LLViewerStats::phase_stats_t LLViewerStats::PhaseMap::sStats;

LLViewerStats::PhaseMap::PhaseMap()
{
}

void LLViewerStats::PhaseMap::stopPhase(const std::string& phase_name)
{
    phase_map_t::iterator iter = mPhaseMap.find(phase_name);
    if (iter != mPhaseMap.end())
    {
        if (iter->second.getStarted())
        {
            // Going from started to stopped state - record stats.
            iter->second.stop();
        }
    }
}

// static
LLViewerStats::StatsAccumulator& LLViewerStats::PhaseMap::getPhaseStats(const std::string& phase_name)
{
    phase_stats_t::iterator it = sStats.find(phase_name);
    if (it == sStats.end())
    {
        LLViewerStats::StatsAccumulator new_stats;
        sStats[phase_name] = new_stats;
    }
    return sStats[phase_name];
}

// static
void LLViewerStats::PhaseMap::recordPhaseStat(const std::string& phase_name, F32 value)
{
    LLViewerStats::StatsAccumulator& stats = getPhaseStats(phase_name);
    stats.push(value);
}


bool LLViewerStats::PhaseMap::getPhaseValues(const std::string& phase_name, F32& elapsed, bool& completed)
{
    phase_map_t::iterator iter = mPhaseMap.find(phase_name);
    bool found = false;
    if (iter != mPhaseMap.end())
    {
        found = true;
        elapsed =  iter->second.getElapsedTimeF32();
        completed = !iter->second.getStarted();
        //LL_DEBUGS("Avatar") << " phase_name " << phase_name << " elapsed " << elapsed << " completed " << completed << " timer addr " << (S32)(&iter->second) << LL_ENDL;
    }
    else
    {
        //LL_DEBUGS("Avatar") << " phase_name " << phase_name << " NOT FOUND"  << LL_ENDL;
    }

    return found;
}
