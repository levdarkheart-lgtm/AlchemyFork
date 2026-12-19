// Actual production availability and presentation-coalescing methods. Only
// settings, device capability and the asynchronous Surface boundary are faked.
#include "almainresolutionstatus.h"

#include <array>
#include <iostream>
#include <map>
#include <string>
#include <utility>

namespace
{
int checks = 0, failures = 0, cases = 0;
const char* current_case = "";
#define CHECK(value) do { ++checks; if (!(value)) { ++failures; std::cerr << current_case << ':' << __LINE__ << ": " #value "\n"; } } while (false)

using Inputs = ALRenderResourceInputs;
using Mode = Inputs::MainResolutionMode;
using Method = Inputs::MainResolutionMethod;

struct Settings
{
    std::map<std::string, S32> values;
} gSavedSettings;

template<class T> class LLCachedControl
{
public:
    LLCachedControl(Settings& settings, std::string name, T fallback = {})
        : mSettings(settings), mName(std::move(name)), mFallback(fallback) {}
    operator T() const
    {
        const auto i = mSettings.values.find(mName);
        return i == mSettings.values.end() ? mFallback : static_cast<T>(i->second);
    }
    T operator()() const { return static_cast<T>(*this); }
private:
    Settings& mSettings;
    std::string mName;
    T mFallback;
};

struct LLPipeline
{
    ALMainResolutionStatus mMetalMainResolutionStatus;
    struct Requests
    {
        bool value = false;
        bool pending() const { return value; }
    } mRenderInputRequests;
    bool mMetalFrameInterpolationSupported = true;

    ALMainResolutionControls getMetalMainResolutionControls() const;
    bool isMetalFrameInterpolationAvailable() const;
    bool isMetalFrameInterpolationEnabled() const;
};

// @PIPELINE_METHODS@

bool preparesSpatialMotion(const LLPipeline& gPipeline, const Inputs& inputs)
{
    // @SPATIAL_MOTION@
    return spatial_motion;
}

struct RetainedUI
{
    Inputs inputs;
    const Inputs& resourceInputs() const { return inputs; }
    bool redraw(bool has_color, U32 source_frame, U32 gFrameCount) const
    {
        struct Color { U32 source_frame; } color{source_frame};
        struct Packet
        {
            bool retained_ui_redraw = false;
            const Color* color_owner = nullptr;
        } interpolation{false, has_color ? &color : nullptr};
        // @RETAINED_UI_REDRAW@
        return interpolation.retained_ui_redraw;
    }
};

struct Surface
{
    bool pending = false;
    unsigned stops = 0, cancellations = 0, pumps = 0, queries = 0;
    void stopDeferredPresentation() { ++stops; }
    void cancelPendingPairs(const char*) { ++cancellations; pending = false; }
    void pumpPresentationHandoff() { ++pumps; }
    bool displayCopiesAwaitingCommit() { ++queries; return pending; }
};

struct LLRender
{
    Surface* mMetalUISurface = nullptr;
    bool mMetalDeferredDisplayRequested = false;
    void pumpMetalPresentationHandoff();
    bool coalesceMetalDisplayForPendingCopies(bool interpolation_requested,
                                             bool independent_capture = false);
};

// @PRESENTATION_METHODS@

void start_case(const char* name)
{
    ++cases;
    current_case = name;
    gSavedSettings.values = {{"RenderMetalMainResolutionMode", 0},
                             {"RenderMetalFrameInterpolation", 1}};
}

void select(LLPipeline& pipeline, S32 mode)
{
    gSavedSettings.values["RenderMetalMainResolutionMode"] = mode;
    const auto selected = Inputs::mainResolutionModeFromSetting(mode);
    pipeline.mMetalMainResolutionStatus = {};
    pipeline.mMetalMainResolutionStatus.known = true;
    pipeline.mMetalMainResolutionStatus.requested = static_cast<S32>(selected);
    pipeline.mMetalMainResolutionStatus.effective =
        static_cast<S32>(Inputs::mainResolutionPolicy(selected).method);
    pipeline.mRenderInputRequests.value = false;
    pipeline.mMetalFrameInterpolationSupported = true;
}

void test_modes()
{
    start_case("all selected modes require their supported effective method");
    // Standard and Linear have no motion stream; each active Spatial or
    // Temporal reconstruction scale can supply genuine submitted motion.
    constexpr std::array<bool, 9> supported{false, false, true, true,
                                          true, true, true, true, true};
    LLPipeline pipeline;
    for (S32 choice = 0; choice != 9; ++choice)
    {
        select(pipeline, choice);
        Inputs inputs;
        inputs.mMainResolutionMode = Inputs::mainResolutionModeFromSetting(choice);
        const bool spatial = choice >= 2 && choice <= 4;
        CHECK(pipeline.isMetalFrameInterpolationAvailable() == supported[choice]);
        CHECK(pipeline.isMetalFrameInterpolationEnabled() == supported[choice]);
        CHECK(preparesSpatialMotion(pipeline, inputs) == spatial);
        const RetainedUI ui{inputs};
        CHECK(ui.redraw(true, 5, 6) == supported[choice]);
        CHECK(!ui.redraw(true, 6, 6));
        CHECK(!ui.redraw(false, 5, 6));
        const auto requested_method = pipeline.mMetalMainResolutionStatus.effective;
        for (S32 effective = 0; effective <= static_cast<S32>(Method::Aurora); ++effective)
        {
            pipeline.mMetalMainResolutionStatus.effective = effective;
            const bool expected = supported[choice] && effective == requested_method;
            CHECK(pipeline.isMetalFrameInterpolationAvailable() == expected);
            CHECK(pipeline.isMetalFrameInterpolationEnabled() == expected);
            CHECK(preparesSpatialMotion(pipeline, inputs) == (expected && spatial));
        }
        pipeline.mMetalMainResolutionStatus.effective = requested_method;
        gSavedSettings.values["RenderMetalFrameInterpolation"] = 0;
        CHECK(pipeline.isMetalFrameInterpolationAvailable() == supported[choice]);
        CHECK(!pipeline.isMetalFrameInterpolationEnabled());
        CHECK(!preparesSpatialMotion(pipeline, inputs));
        // A disabled control must not overwrite the saved owner preference.
        gSavedSettings.values["RenderMetalFrameInterpolation"] = 1;
        pipeline.mMetalFrameInterpolationSupported = false;
        CHECK(!pipeline.isMetalFrameInterpolationAvailable());
        CHECK(!pipeline.isMetalFrameInterpolationEnabled());
        CHECK(!preparesSpatialMotion(pipeline, inputs));
        CHECK(gSavedSettings.values.at("RenderMetalFrameInterpolation") == 1);
    }
    for (S32 invalid : {-1, 9, 255})
    {
        select(pipeline, invalid);
        CHECK(!pipeline.isMetalFrameInterpolationAvailable());
        CHECK(!pipeline.isMetalFrameInterpolationEnabled());
    }
}

void test_status_validity()
{
    start_case("pending unknown mismatched or invalid status cannot admit interpolation");
    LLPipeline pipeline;
    for (S32 choice : {2, 3, 4, 5, 6, 7, 8})
    {
        select(pipeline, choice);
        Inputs inputs;
        inputs.mMainResolutionMode = Inputs::mainResolutionModeFromSetting(choice);
        CHECK(pipeline.isMetalFrameInterpolationEnabled());
        pipeline.mRenderInputRequests.value = true;
        CHECK(!pipeline.isMetalFrameInterpolationEnabled());
        CHECK(!preparesSpatialMotion(pipeline, inputs));
        pipeline.mRenderInputRequests.value = false;
        pipeline.mMetalMainResolutionStatus.known = false;
        CHECK(!pipeline.isMetalFrameInterpolationAvailable());
        CHECK(!pipeline.isMetalFrameInterpolationEnabled());
        CHECK(!preparesSpatialMotion(pipeline, inputs));
        pipeline.mMetalMainResolutionStatus.known = true;
        pipeline.mMetalMainResolutionStatus.requested = (choice + 1) % 9;
        CHECK(!pipeline.isMetalFrameInterpolationEnabled());
        pipeline.mMetalMainResolutionStatus.requested = choice;
        for (S32 invalid : {-1, 5, 255})
        {
            pipeline.mMetalMainResolutionStatus.effective = invalid;
            CHECK(!pipeline.isMetalFrameInterpolationEnabled());
        }
        select(pipeline, choice);
        CHECK(pipeline.isMetalFrameInterpolationEnabled());
    }
}

void test_repeated_unsupported()
{
    start_case("stale ON preference never starts deferred presentation in unsupported modes");
    for (S32 choice : {0, 1})
    {
        LLPipeline pipeline;
        select(pipeline, choice);
        Surface surface;
        surface.pending = true; // Even stale Surface work must not start this owner.
        LLRender render{&surface};
        unsigned ordinary_frames = 0;
        for (unsigned tick = 0; tick != 100; ++tick)
        {
            if (!render.coalesceMetalDisplayForPendingCopies(pipeline.isMetalFrameInterpolationEnabled()))
                ++ordinary_frames;
            CHECK(!render.mMetalDeferredDisplayRequested);
        }
        CHECK(ordinary_frames == 100);
        CHECK(surface.stops == 0);
        CHECK(surface.cancellations == 0);
        CHECK(surface.pumps == 0);
        CHECK(surface.queries == 0);
        CHECK(gSavedSettings.values.at("RenderMetalFrameInterpolation") == 1);
    }
}

void test_mode_transitions()
{
    start_case("supported to unsupported cancels once and returning can resume");
    // Exercise every supported source and each reason it can cease to qualify.
    for (S32 supported : {2, 3, 4, 5, 6, 7, 8})
    for (unsigned cause = 0; cause != 5; ++cause)
    {
        LLPipeline pipeline;
        select(pipeline, supported);
        Surface surface;
        LLRender render{&surface};
        CHECK(!render.coalesceMetalDisplayForPendingCopies(pipeline.isMetalFrameInterpolationEnabled()));
        CHECK(render.mMetalDeferredDisplayRequested);
        surface.pending = true;
        CHECK(render.coalesceMetalDisplayForPendingCopies(pipeline.isMetalFrameInterpolationEnabled()));

        switch (cause)
        {
            case 0: select(pipeline, 0); break;
            case 1: pipeline.mMetalMainResolutionStatus.effective = static_cast<S32>(Method::Linear); break;
            case 2: pipeline.mRenderInputRequests.value = true; break;
            case 3: pipeline.mMetalMainResolutionStatus.known = false; break;
            default: pipeline.mMetalFrameInterpolationSupported = false; break;
        }
        const auto previous_pumps = surface.pumps;
        unsigned ordinary_frames = 0;
        for (unsigned tick = 0; tick != 100; ++tick)
        {
            if (!render.coalesceMetalDisplayForPendingCopies(pipeline.isMetalFrameInterpolationEnabled()))
                ++ordinary_frames;
            CHECK(!render.mMetalDeferredDisplayRequested);
        }
        CHECK(ordinary_frames == 100);
        CHECK(surface.stops == 1);
        CHECK(surface.cancellations == 1);
        CHECK(surface.pumps == previous_pumps + 1);
        CHECK(!surface.pending);
        CHECK(gSavedSettings.values.at("RenderMetalFrameInterpolation") == 1);

        select(pipeline, supported);
        CHECK(!render.coalesceMetalDisplayForPendingCopies(pipeline.isMetalFrameInterpolationEnabled()));
        CHECK(render.mMetalDeferredDisplayRequested);
        surface.pending = true;
        CHECK(render.coalesceMetalDisplayForPendingCopies(pipeline.isMetalFrameInterpolationEnabled()));
        CHECK(surface.cancellations == 1);
        // Existing independent-capture cancellation is still enforced.
        CHECK(!render.coalesceMetalDisplayForPendingCopies(pipeline.isMetalFrameInterpolationEnabled(), true));
        CHECK(!render.mMetalDeferredDisplayRequested);
        CHECK(surface.stops == 2);
        CHECK(surface.cancellations == 2);
    }
}

void test_no_surface()
{
    start_case("missing Surface cannot retain deferred ownership");
    LLRender render;
    render.mMetalDeferredDisplayRequested = true;
    CHECK(!render.coalesceMetalDisplayForPendingCopies(true));
    CHECK(!render.mMetalDeferredDisplayRequested);
    CHECK(!render.coalesceMetalDisplayForPendingCopies(false));
}

void test_spatial_scale_transitions()
{
    start_case("Spatial scale changes retire old display before accepting matching committed status");
    LLPipeline pipeline;
    select(pipeline, 2);
    Surface surface;
    LLRender render{&surface};
    CHECK(!render.coalesceMetalDisplayForPendingCopies(pipeline.isMetalFrameInterpolationEnabled()));
    for (S32 choice : {3, 4, 2})
    {
        surface.pending = true;
        CHECK(render.coalesceMetalDisplayForPendingCopies(pipeline.isMetalFrameInterpolationEnabled()));
        const auto cancellations = surface.cancellations;
        gSavedSettings.values["RenderMetalMainResolutionMode"] = choice;
        Inputs inputs;
        inputs.mMainResolutionMode = Inputs::mainResolutionModeFromSetting(choice);
        // The previous scale's successfully committed output is not proof
        // that this newly selected scale has produced matching color/motion.
        CHECK(!pipeline.isMetalFrameInterpolationAvailable());
        CHECK(!preparesSpatialMotion(pipeline, inputs));
        CHECK(!render.coalesceMetalDisplayForPendingCopies(pipeline.isMetalFrameInterpolationEnabled()));
        CHECK(surface.cancellations == cancellations + 1);
        CHECK(!surface.pending);
        pipeline.mRenderInputRequests.value = true;
        CHECK(!pipeline.isMetalFrameInterpolationAvailable());
        CHECK(!render.coalesceMetalDisplayForPendingCopies(pipeline.isMetalFrameInterpolationEnabled()));
        CHECK(surface.cancellations == cancellations + 1);
        select(pipeline, choice); // The next ordinary Spatial color committed.
        CHECK(pipeline.isMetalFrameInterpolationAvailable());
        CHECK(preparesSpatialMotion(pipeline, inputs));
        CHECK(!render.coalesceMetalDisplayForPendingCopies(pipeline.isMetalFrameInterpolationEnabled()));
        CHECK(render.mMetalDeferredDisplayRequested);
        CHECK(gSavedSettings.values.at("RenderMetalFrameInterpolation") == 1);
    }
}
}

int main()
{
    test_modes();
    test_status_validity();
    test_repeated_unsupported();
    test_mode_transitions();
    test_spatial_scale_transitions();
    test_no_surface();
    std::cout << "Interpolation admission: " << cases << " cases, " << checks
              << " checks, " << failures << " failures\n";
    return failures ? 1 : 0;
}
