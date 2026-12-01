// Actual pipeline admission expressions; GPU and external view/sky owners are controlled.
#include "almainresolutionstatus.h"

#include <array>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <string>

namespace
{
int checks = 0, failures = 0, cases = 0;
#define CHECK(value) do { ++checks; if (!(value)) { ++failures; std::cerr << __func__ << ':' << __LINE__ << ": " #value "\n"; } } while (false)

using Inputs = ALRenderResourceInputs;
using Mode = Inputs::MainResolutionMode;
using Method = Inputs::MainResolutionMethod;
using Cause = ALMainResolutionStatus::Fallback;

struct Settings
{
    std::map<std::string, bool> values;
} gSavedSettings;

template<class T> class LLCachedControl
{
public:
    LLCachedControl(Settings& settings, std::string name, T fallback): mSettings(settings), mName(std::move(name)), mFallback(fallback) {}
    operator T() const { const auto i = mSettings.values.find(mName); return i == mSettings.values.end() ? mFallback : i->second; }
    T operator()() const { return static_cast<T>(*this); }
private:
    Settings& mSettings;
    std::string mName;
    T mFallback;
};

struct Sky
{
    F32 ambiance = 1.f;
    F32 getReflectionProbeAmbiance(bool) const { return ambiance; }
};
struct LLEnvironment
{
    std::shared_ptr<Sky> sky = std::make_shared<Sky>();
    static LLEnvironment& instance() { static LLEnvironment environment; return environment; }
    auto getCurrentSky() const { return sky; }
};
constexpr int RLV_BHVR_SETSPHERE = 1;
struct RlvActions
{
    static inline bool restricted = false;
    static bool hasBehaviour(int) { return restricted; }
};
struct Tools { bool available = true; bool isAvailable() const { return available; } };
Tools* gFloaterTools = nullptr;
bool gSnapshot = false, gCubeSnapshot = false, gSnapshotNoPost = false, gUseWireframe = false;

struct Result
{
    bool ordinary_material = false, ordinary_scaled = false, temporal_requested = false;
    std::string temporal_ineligible;
    Cause cause = Cause::Unavailable;
    bool admitsTemporal() const { return temporal_requested && ordinary_material && temporal_ineligible.empty(); }
};

struct Fixture
{
    Inputs mResourceInputs;
    struct Capture
    {
        bool world_ui_chain_snapshot = false, world_ui_chain_debug_color = false, temporal_effective = false;
        Cause temporal_fallback_cause = Cause::Unavailable;
    } capture;
    bool main_world_capture = true, snapshot_request = false;
    bool sRenderingHUDs = false, sCutoutRender = false, cutout_snapshot = false;
    bool mMetalHeroWorldCaptureActive = false, mMetalReflectionWorldCaptureActive = false;
    bool main_pass = true, hdr = true, RenderDeferredAtmospheric = true, sUnderWaterRender = false, no_post = false;
    bool reconstructed_display = false, mismatch_display = false, mismatch_output = false;
    int RenderBufferVisualization = -1;
    int mMainRT = 0, other_rt = 1;
    int* mRT = &mMainRT;
    Tools tools;

    explicit Fixture(S32 choice)
    {
        mResourceInputs.mMainResolutionMode = Inputs::mainResolutionModeFromSetting(choice);
        mResourceInputs.mWidth = 3457;
        mResourceInputs.mHeight = 2169;
        gSavedSettings.values.clear();
        LLEnvironment::instance().sky = std::make_shared<Sky>();
        RlvActions::restricted = false;
        gSnapshot = gCubeSnapshot = gSnapshotNoPost = gUseWireframe = false;
        gFloaterTools = &tools;
    }
    bool hdrEnabled() const { return hdr; }
    bool isMainWorldPass() const { return main_pass; }

    Result evaluate()
    {
        @ordinary_material_view@
        @temporal_eligibility@
        const auto dimensions = mResourceInputs.mainViewDimensions();
        const auto requested_resolution = mResourceInputs.mMainResolutionMode;
        const struct { U32 width, height; } display_desc{
            (reconstructed_display ? dimensions.mOutputWidth : dimensions.mSceneWidth) + (mismatch_display ? 1u : 0u),
            reconstructed_display ? dimensions.mOutputHeight : dimensions.mSceneHeight};
        const U32 output_width = dimensions.mOutputWidth + (mismatch_output ? 1u : 0u);
        const U32 output_height = dimensions.mOutputHeight;
        @fixed_scaled_scene@
        @ordinary_scaled_view@
        return {ordinary_material_view, ordinary_scaled_view, mResourceInputs.mainResolutionPolicy().usesTemporal(),
                temporal_ineligible, capture.temporal_fallback_cause};
    }
};

void selection_and_status_identity()
{
    ++cases;
    const std::array methods{Method::Native, Method::Linear, Method::MetalFX, Method::MetalFX, Method::MetalFX,
                             Method::Temporal, Method::Temporal, Method::Temporal, Method::Aurora};
    for (S32 choice = 0; choice <= 8; ++choice)
    {
        Fixture f(choice);
        const auto selected = f.mResourceInputs.mMainResolutionMode;
        const auto policy = Inputs::mainResolutionPolicy(selected);
        // Standard retains supported legacy scaling controls. This baseline
        // represents native-sized Standard only with their defaults unchanged.
        CHECK(f.mResourceInputs.mResolutionDivisor == 1);
        CHECK(f.mResourceInputs.mResolutionMultiplier == 1.f);
        CHECK(static_cast<S32>(selected) == choice);
        CHECK(policy.method == methods[choice]);
        const auto result = f.evaluate();
        CHECK(result.ordinary_scaled == (choice != 0));
        CHECK(result.admitsTemporal() == policy.usesTemporal());
        ALMainResolutionStatus status{choice, static_cast<S32>(methods[choice]), true, 1, 1, 2, 2, 0.f, Cause::Unavailable};
        CHECK(status.controlsFor(selected, false).effective == methods[choice]);
        CHECK(status.controlsFor(selected, false).allowsAuroraSharpening() == (choice == 8));
        CHECK(!status.controlsFor(selected, true).allowsAuroraSharpening());
        CHECK(!status.controlsFor(selected, true).effective);
        CHECK(!status.controlsFor(Inputs::mainResolutionModeFromSetting((choice + 1) % 9), false).effective);
        status.known = false;
        CHECK(!status.controlsFor(selected, false).effective);
        CHECK(!status.controlsFor(selected, false).allowsAuroraSharpening());
    }
    for (S32 invalid : {-1, 9, 99}) CHECK(Inputs::mainResolutionModeFromSetting(invalid) == Mode::Native);
}

void legacy_and_no_post_admit_selected_methods()
{
    ++cases;
    for (S32 choice = 1; choice <= 8; ++choice)
    {
        for (int variant = 0; variant < 4; ++variant)
        {
            Fixture f(choice);
            if (variant == 0) LLEnvironment::instance().sky->ambiance = 0.f;
            if (variant == 1) { f.no_post = true; gSnapshotNoPost = true; }
            if (variant == 2) { f.no_post = true; gSavedSettings.values["RenderDisablePostProcessing"] = true; }
            if (variant == 3)
            {
                LLEnvironment::instance().sky->ambiance = 0.f;
                f.no_post = gSnapshotNoPost = true;
                gSavedSettings.values["RenderDisablePostProcessing"] = true;
            }
            const auto saved = gSavedSettings.values;
            const auto selected = f.mResourceInputs.mMainResolutionMode;
            const auto result = f.evaluate();
            CHECK(result.ordinary_material);
            CHECK(result.ordinary_scaled);
            if (f.mResourceInputs.mainResolutionPolicy().usesTemporal()) CHECK(result.admitsTemporal());
            CHECK(gSavedSettings.values == saved);
            CHECK(f.mResourceInputs.mMainResolutionMode == selected);
        }
    }
}

void special_views_stay_independent()
{
    ++cases;
    const std::array<std::function<void(Fixture&)>, 9> special{
        [](Fixture& f) { f.main_world_capture = f.main_pass = false; f.mRT = &f.other_rt; },
        [](Fixture&) { gSnapshot = true; },
        [](Fixture&) { gCubeSnapshot = true; },
        [](Fixture& f) { f.sRenderingHUDs = true; },
        [](Fixture& f) { f.sCutoutRender = f.cutout_snapshot = true; },
        [](Fixture& f) { f.snapshot_request = f.capture.world_ui_chain_snapshot = true; },
        [](Fixture& f) { f.capture.world_ui_chain_debug_color = true; },
        [](Fixture& f) { f.RenderBufferVisualization = 0; },
        [](Fixture& f) { f.mMetalReflectionWorldCaptureActive = true; f.main_world_capture = false; }};
    for (S32 choice = 1; choice <= 8; ++choice)
    {
        for (const auto& configure : special)
        {
            Fixture f(choice); configure(f);
            const auto result = f.evaluate();
            CHECK(!result.ordinary_material);
            CHECK(!result.ordinary_scaled);
            CHECK(!result.admitsTemporal());
        }
        Fixture hero(choice);
        hero.mMetalHeroWorldCaptureActive = true; hero.main_world_capture = false;
        CHECK(!hero.evaluate().ordinary_scaled);
        CHECK(!hero.evaluate().admitsTemporal());
    }
}

void temporal_safety_guards_remain()
{
    ++cases;
    struct Guard { std::function<void(Fixture&)> configure; Cause cause; };
    const std::array<Guard, 5> guards{{
        {[](Fixture& f) { f.hdr = false; }, Cause::TemporalHDRRequired},
        {[](Fixture& f) { f.RenderDeferredAtmospheric = false; }, Cause::LegacyOrNoPost},
        {[](Fixture& f) { f.sUnderWaterRender = true; }, Cause::Underwater},
        {[](Fixture&) { RlvActions::restricted = true; }, Cause::RestrictedVision},
        {[](Fixture&) { gUseWireframe = true; }, Cause::Wireframe}}};
    for (S32 choice : {5, 6, 7, 8})
    {
        for (const auto& guard : guards)
        {
            Fixture f(choice); guard.configure(f);
            const auto result = f.evaluate();
            CHECK(!result.admitsTemporal());
            CHECK(!result.temporal_ineligible.empty());
            CHECK(result.cause == guard.cause);
        }
        Fixture no_sky(choice); LLEnvironment::instance().sky.reset();
        CHECK(!no_sky.evaluate().admitsTemporal());
        CHECK(!no_sky.evaluate().temporal_ineligible.empty());
    }
}

void scaled_display_extent_guards_remain()
{
    ++cases;
    for (S32 choice = 1; choice <= 8; ++choice)
    {
        Fixture f(choice);
        f.mismatch_display = true;
        CHECK(!f.evaluate().ordinary_scaled);
        f.mismatch_display = false; f.mismatch_output = true;
        CHECK(!f.evaluate().ordinary_scaled);
        f.mismatch_output = false; f.reconstructed_display = true;
        CHECK(!f.evaluate().ordinary_scaled);
        if (f.mResourceInputs.mainResolutionPolicy().usesTemporal())
        {
            f.capture.temporal_effective = true;
            CHECK(f.evaluate().ordinary_scaled);
        }
    }
}
}

int main()
{
    selection_and_status_identity();
    legacy_and_no_post_admit_selected_methods();
    special_views_stay_independent();
    temporal_safety_guards_remain();
    scaled_display_extent_guards_remain();
    std::cout << cases << " cases, " << checks << " checks, " << failures << " failures\n";
    return failures ? 1 : 0;
}
