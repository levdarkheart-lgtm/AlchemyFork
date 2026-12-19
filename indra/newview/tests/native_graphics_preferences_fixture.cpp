// Real native classification, availability, signal hookups and destruction bodies.
#include "alrenderresourceinputs.h"
#include <boost/bind/bind.hpp>
#include <boost/signals2.hpp>
#include <algorithm>
#include <cstdio>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
using F32 = float;
using S32 = int;
using LLSD = int;
template<typename T> T llclamp(T value, T low, T high) { return std::clamp(value, low, high); }
namespace LLStringUtil { using format_map_t = std::map<std::string, std::string>; }
std::string llformat(const char* format, double value)
{
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), format, value);
    return buffer;
}
using boost::placeholders::_2;
#define LL_INFOS(...) std::ostringstream()
#define LL_WARNS(...) std::ostringstream()
#define LL_ENDL std::endl
struct LLControlVariable
{
    boost::signals2::signal<void(LLControlVariable*, const LLSD&, const LLSD&)> signal;
    auto* getSignal() { return &signal; }
};
struct Control
{
    bool enabled = true, visible = true;
    double value = 1;
    std::set<std::string> items{"2x", "4x", "8x", "16x"};
    std::string text, tooltip;
    unsigned text_writes = 0;
    bool getEnabled() const { return enabled; }
    void setEnabled(bool state) { enabled = state; }
    void setVisible(bool state) { visible = state; }
    void setValue(int state) { value = state; }
    void setValue(const std::string& value) { setText(value); }
    void remove(const std::string& name) { items.erase(name); }
    const std::string& getText() const { return text; }
    void setText(const std::string& value) { text = value; ++text_writes; }
    void setToolTip(const std::string& value) { tooltip = value; }
    const std::string& getToolTip() const { return tooltip; }
};
using LLCheckBoxCtrl = Control;
using LLComboBox = Control;
using LLTextBox = Control;
using LLSliderCtrl = Control;
struct Settings
{
    std::map<std::string, bool> values;
    LLControlVariable impostors;
    mutable unsigned reads = 0;
    S32 resolution_mode = 0;
    U32 aa_type = 2;
    bool getBOOL(const std::string& name) const { ++reads; return values.at(name); }
    S32 getS32(const std::string& name) const
    {
        ++reads;
        if (name != "RenderMetalMainResolutionMode") throw std::runtime_error("unexpected integer setting");
        return resolution_mode;
    }
    U32 getU32(const std::string& name) const
    {
        ++reads;
        if (name != "RenderFSAAType") throw std::runtime_error("unexpected unsigned setting");
        return aa_type;
    }
    LLControlVariable* getControl(const std::string& name)
    {
        ++reads;
        if (name != "RenderAvatarMaxNonImpostors") throw std::runtime_error("unexpected setting");
        return &impostors;
    }
} gSavedSettings;
template<typename T> struct LLCachedControl
{
    Settings& settings;
    std::string name;
    LLCachedControl(Settings& store, const std::string& key) : settings(store), name(key) {}
    operator T() const { ++settings.reads; return settings.values.at(name); }
};
// @GPU_CLASS_ENUM@
struct LLFeatureManager
{
    std::map<std::string, bool> available;
    EGPUClass mGPUClass = GPU_CLASS_UNKNOWN;
    F32 mGPUMemoryBandwidth = -1.f;
    std::string mGPUString;
    static LLFeatureManager& instance() { static LLFeatureManager value; return value; }
    static LLFeatureManager* getInstance() { return &instance(); }
    bool isFeatureAvailable(const std::string& name) const { return available.at(name); }
    bool loadGPUClass();
    // @FEATURE_ACCESSORS@
};
struct Capabilities
{
    bool anisotropic = true;
    F32 max_anisotropy = 16.f;
    bool initialized = true;
    bool metal = true;
    std::string renderer_name = "Apple M1 Max";
    bool isInitialized() const { return initialized; }
    bool isMetal() const { return initialized && metal; }
    const std::string& renderer() const { return renderer_name; }
    bool hasAnisotropicFiltering() const { return anisotropic; }
    F32 maxAnisotropy() const { return max_anisotropy; }
} gRenderCapabilities;
struct { F32 mMaxAnisotropy = 16.f; } gGLManager;
struct
{
    const std::string& getMetalFrameInterpolationStatusText() const
    { static const std::string text = "Frame interpolation: off"; return text; }
} gGL;
// @RESOLUTION_CONTROL_TYPES@
struct
{
    // Published display status is an input to the real floater draw body.
    // This service boundary does not select physical headroom or macOS policy.
    struct DisplayOutputStatus
    {
        bool edr = false;
        F32 headroom = 1.f;
        std::string reason = "SDR";
    } display_output;
    const DisplayOutputStatus& getMetalDisplayOutputStatus() const { return display_output; }
#if HAS_RECONSTRUCTION_CONTROLS
    bool interpolation_supported = true;
    bool isMetalFrameInterpolationAvailable() const
    {
        return interpolation_supported && getMetalMainResolutionControls().allowsFrameInterpolation(
            ALRenderResourceInputs::mainResolutionModeFromSetting(gSavedSettings.resolution_mode));
    }
    ALMainResolutionStatus status;
    bool inputs_pending = false;
    const ALMainResolutionStatus& getMetalMainResolutionStatus() const { return status; }
    ALMainResolutionControls getMetalMainResolutionControls() const
    {
        const auto requested = ALRenderResourceInputs::mainResolutionModeFromSetting(
            gSavedSettings.getS32("RenderMetalMainResolutionMode"));
        return status.controlsFor(requested, inputs_pending);
    }
#else
    struct Status
    {
        S32 requested = 0, effective = 0;
        bool known = false;
        std::string reason;
        U32 scene_width = 0, scene_height = 0, output_width = 0, output_height = 0;
        float material_mip_bias = 0.f;
    } status;
    const Status& getMetalMainResolutionStatus() const { return status; }
#endif
} gPipeline;
void setResolutionStatus(S32 requested, S32 effective, bool known, [[maybe_unused]] const std::string& reason,
                         U32 scene_width = 0, U32 scene_height = 0, U32 output_width = 0,
                         U32 output_height = 0, F32 material_mip_bias = 0.f)
{
#if HAS_RECONSTRUCTION_CONTROLS
    gPipeline.status = {requested, effective, known, scene_width, scene_height,
                        output_width, output_height, material_mip_bias};
#else
    gPipeline.status = {requested, effective, known, reason, scene_width, scene_height,
                        output_width, output_height, material_mip_bias};
#endif
}
#if HAS_RECONSTRUCTION_CONTROLS
struct LLTrans
{
    static std::string getString(const std::string& name)
    {
        static const std::map<std::string, std::string> strings{
            // @SHARED_RECONSTRUCTION_STRINGS@
        };
        return strings.at(name);
    }
};
#endif
class LLFloater
{
public:
    unsigned draws = 0;
    void draw() { ++draws; }
};
class LLFloaterPreferenceGraphicsAdvanced : public LLFloater
{
public:
    std::map<std::string, Control> controls{
        // @PACKAGED_NAMES@
    };
    template<typename T> T* getChild(const std::string& name) { return &controls.at(name); }
    Control* getChildView(const std::string& name) { return &controls.at(name); }
    boost::signals2::connection mImpostorsChangedSignal, mComplexityChangedSignal,
        mComplexityModeChangedSignal, mLODFactorChangedSignal, mNumImpostorsChangedSignal;
    unsigned callbacks = 0;
    LLTextBox* mMainResolutionStatus = nullptr;
    LLCheckBoxCtrl* mFrameInterpolation = getChild<LLCheckBoxCtrl>("frame interpolation");
#if HAS_RECONSTRUCTION_CONTROLS
    LLComboBox* mAntialiasing = getChild<LLComboBox>("fsaa");
    LLComboBox* mAntialiasingQuality = getChild<LLComboBox>("fsaa quality");
    LLSliderCtrl* mSharpening = getChild<LLSliderCtrl>("RenderSharpness");
#if HAS_AURORA_SHARPNESS
    LLSliderCtrl* mAuroraSharpening = getChild<LLSliderCtrl>("RenderAuroraSharpness");
#endif
#if HAS_METALFX_TEMPORAL_SHARPNESS
    LLSliderCtrl* mMetalFXTemporalSharpening = getChild<LLSliderCtrl>("RenderMetalFXTemporalSharpness");
#endif
#endif
    std::string getString(const std::string& name, const LLStringUtil::format_map_t& args = {}) const
    {
        const std::map<std::string, std::string> strings{
            // @STATUS_STRINGS@
        };
        auto result = strings.at(name);
        for (const auto& [key, value] : args)
        {
            for (auto at = result.find(key); at != std::string::npos; at = result.find(key, at + value.size()))
                result.replace(at, key.size(), value);
        }
        return result;
    }
    void updateIndirectMaxNonImpostors(const LLSD&) { ++callbacks; }
    void connectNativeCallbacks()
    {
        // @PRODUCTION_HOOKUPS@
    }
    ~LLFloaterPreferenceGraphicsAdvanced();
    void refreshEnabledState();
    void refreshMainResolutionStatus();
    void draw();
    void disableUnavailableSettings(); // Used only by historical discrimination controls.
};
class LLFloaterPerformance
{
public:
    unsigned prompts = 0;
    std::string notification;
    void changeQualityLevel(const std::string& name) { ++prompts; notification = name; }
    void onClickShadows();
};
// @PRODUCTION_METHODS@
unsigned checks = 0, failures = 0;
#define CHECK(condition) do { ++checks; if (!(condition)) { ++failures; std::cerr << __LINE__ << ": " #condition "\n"; } } while (false)
#if HAS_RESOLUTION_STATUS
void checkResolutionStatus()
{
    LLFloaterPreferenceGraphicsAdvanced floater;
    auto& text = floater.controls.at("main resolution status");
    floater.mMainResolutionStatus = &text;
#if HAS_RECONSTRUCTION_CONTROLS
    gSavedSettings.values = {{"RenderDisableVintageMode", true}, {"RenderMetalFrameInterpolation", false}};
    const std::string spatial_notice = "\n" + LLTrans::getString("ReconstructionCASSpatial");
    const std::string temporal_notice = "\n" + floater.getString("main_resolution_temporal_controls");
    const auto fallback_reason = [](const std::string&) { return "Reconstruction is unavailable for this view"; };
#else
    const std::string spatial_notice, temporal_notice;
    const auto fallback_reason = [](const std::string& reason) { return reason; };
#endif
    const auto saved = gSavedSettings.values;
    gSavedSettings.resolution_mode = 2;
    setResolutionStatus(2, 0, false, "");
    floater.draw();
    CHECK(text.text == "Pending next world frame");
    CHECK(floater.draws == 1);
    const auto writes = text.text_writes;
    floater.draw();
    CHECK(text.text_writes == writes);
    CHECK(floater.draws == 2);
    setResolutionStatus(0, 0, true, "");
    floater.draw(); // A newly selected mode must not show the previous mode as active.
    CHECK(text.text == "Pending next world frame");
    for (const auto& [mode, expected] : std::map<S32, std::string>{
        {0, "Active: Standard"}, {1, "Active: 50% Linear"}, {2, "Active: 50% MetalFX Spatial" + spatial_notice}})
    {
        gSavedSettings.resolution_mode = mode;
        setResolutionStatus(mode, mode, true, "Old fallback reason");
        floater.draw();
        CHECK(text.text == expected);
        CHECK(text.tooltip == expected);
    }
    gSavedSettings.resolution_mode = 2;
    for (const auto& reason : {"Antialiasing is off", "MetalFX preparation failed", "This view uses linear scaling"})
    {
        setResolutionStatus(2, 1, true, reason);
        floater.draw();
        CHECK(text.text == std::string("Active: 50% Linear — ") + fallback_reason(reason));
        CHECK(text.tooltip == text.text);
    }
    setResolutionStatus(2, 1, true, "");
    floater.draw();
    CHECK(text.text == "Active: 50% Linear — Reconstruction is unavailable for this view");
    setResolutionStatus(2, 9, true, "");
    floater.draw();
    CHECK(text.text == "Pending next world frame");
    setResolutionStatus(2, 2, true, "");
    floater.draw();
    CHECK(text.text == "Active: 50% MetalFX Spatial" + spatial_notice);
    CHECK(text.tooltip == text.text);
#if HAS_SCALED_RESOLUTION
    for (const auto& [choice, percentage] : std::map<S32, std::string>{{3, "67"}, {4, "75"}})
    {
        gSavedSettings.resolution_mode = choice;
        floater.draw();
        CHECK(text.text == "Pending next world frame");
        setResolutionStatus(choice, 2, true, "");
        floater.draw();
        CHECK(text.text == "Active: " + percentage + "% MetalFX Spatial" + spatial_notice);
        setResolutionStatus(choice, 1, true, "Antialiasing is off");
        floater.draw();
        CHECK(text.text == "Active: " + percentage + "% Linear — " + fallback_reason("Antialiasing is off"));
    }
    gSavedSettings.resolution_mode = 3;
    setResolutionStatus(3, 2, true, "", 2305, 1446, 3457, 2169, -0.58f);
    floater.draw();
    CHECK(text.text == "Active: 67% MetalFX Spatial" + spatial_notice + "\nScene 2305×1446 → 3457×2169");
    CHECK(text.tooltip == text.text + "\nWorld material mip adjustment: -0.58");
    const auto dimension_writes = text.text_writes;
    gPipeline.status.material_mip_bias = -0.42f;
    floater.draw();
    CHECK(text.text_writes == dimension_writes);
    CHECK(text.tooltip == text.text + "\nWorld material mip adjustment: -0.42");
    gSavedSettings.resolution_mode = 4;
    setResolutionStatus(4, 2, true, "", 2593, 1627, 3457, 2169);
    floater.draw();
    CHECK(text.text == "Active: 75% MetalFX Spatial" + spatial_notice + "\nScene 2593×1627 → 3457×2169");
#if HAS_TEMPORAL_RESOLUTION
    for (const auto& [choice, percentage] : std::map<S32, std::string>{{5, "50"}, {6, "67"}, {7, "75"}})
    {
        gSavedSettings.resolution_mode = choice;
        floater.draw();
        CHECK(text.text == "Pending next world frame");
        setResolutionStatus(choice, 3, true, "");
        floater.draw();
        CHECK(text.text == "Active: " + percentage + "% MetalFX Temporal" + temporal_notice);
        setResolutionStatus(choice, 1, true, "Temporal is unavailable on this device");
        floater.draw();
        CHECK(text.text == "Active: " + percentage + "% Linear — " + fallback_reason("Temporal is unavailable on this device"));
        setResolutionStatus(choice, 2, true, "This view uses Spatial reconstruction");
        floater.draw();
        CHECK(text.text == "Active: " + percentage + "% MetalFX Spatial — " +
              fallback_reason("This view uses Spatial reconstruction") + spatial_notice);
    }
    gSavedSettings.resolution_mode = 6;
    setResolutionStatus(6, 3, true, "", 2305, 1446, 3457, 2169, -1.58f);
    floater.draw();
    CHECK(text.text == "Active: 67% MetalFX Temporal" + temporal_notice + "\nScene 2305×1446 → 3457×2169");

#if HAS_AURORA_RESOLUTION
    gSavedSettings.resolution_mode = 8;
    setResolutionStatus(8, 4, true, "", 2305, 1446, 3457, 2169, -1.5845f);
    floater.refreshMainResolutionStatus();
#if HAS_AURORA_SHARPNESS
    CHECK(text.text == "Active: 67% Aurora Temporal (Experimental)\nAurora supplies AA. Use Aurora sharpening.\nScene 2305×1446 → 3457×2169");
#else
    CHECK(text.text == "Active: 67% Aurora Temporal (Experimental)" + temporal_notice + "\nScene 2305×1446 → 3457×2169");
#endif
    setResolutionStatus(8, 1, true, "Aurora preparation failed", 2305, 1446, 3457, 2169, -1.5845f);
    floater.refreshMainResolutionStatus();
    CHECK(text.text == std::string("Active: 67% Linear — ") + fallback_reason("Aurora preparation failed") +
          "\nScene 2305×1446 → 3457×2169");
#endif
    CHECK(text.tooltip == text.text + "\nWorld material mip adjustment: -1.58");
#endif
    for (S32 invalid : {-1, 9, 99})
    {
        gSavedSettings.resolution_mode = invalid;
        setResolutionStatus(0, 0, true, "");
        floater.draw();
        CHECK(text.text == "Active: Standard");
        CHECK(text.tooltip == text.text);
    }
    gSavedSettings.resolution_mode = 2;
#endif
    CHECK(gSavedSettings.resolution_mode == 2);
    CHECK(gSavedSettings.values == saved);
    if (auto output = floater.controls.find("display output status"); output != floater.controls.end())
    {
        auto& published = gPipeline.display_output;
        published.edr = true;
        published.headroom = 14.609313f;
        published.reason = "HDR (EDR) active";
        floater.draw();
        CHECK(output->second.text.starts_with(published.reason + "\n"));
        CHECK(output->second.text.find("14.61x") != std::string::npos);
        CHECK(output->second.text.find("UI white unchanged") != std::string::npos);
        published.headroom = 1.f;
        published.reason = "HDR output enabled; paused by macOS";
        floater.draw();
        CHECK(output->second.text.starts_with(published.reason + "\n"));
        CHECK(output->second.text.find("1.00x") != std::string::npos);
        CHECK(output->second.text.find("14.61x") == std::string::npos);
        published.reason = "HDR output enabled; no highlight headroom";
        floater.draw();
        CHECK(output->second.text.starts_with(published.reason + "\n"));
        CHECK(output->second.text.find("1.00x") != std::string::npos);
        published.edr = false;
        published.reason = "SDR";
        floater.draw();
        CHECK(output->second.text == "SDR");
        published = {};
    }
}
#endif
#if HAS_RECONSTRUCTION_CONTROLS
void checkInterpolationAvailability()
{
    LLFloaterPreferenceGraphicsAdvanced floater;
    floater.mMainResolutionStatus = &floater.controls.at("main resolution status");
    auto& checkbox = floater.controls.at("frame interpolation");
    gSavedSettings.values = {{"RenderDisableVintageMode", true}, {"RenderMetalFrameInterpolation", true}};
    for (S32 mode = 0; mode != 9; ++mode)
    for (S32 effective = 0; effective != 5; ++effective)
    for (bool supported : {false, true})
    {
        gSavedSettings.resolution_mode = mode;
        setResolutionStatus(mode, effective, true, "");
        gPipeline.interpolation_supported = supported;
        const bool available = supported && ((mode >= 2 && mode <= 4 && effective == 2) ||
            (mode >= 5 && mode <= 7 && effective == 3) || (mode == 8 && effective == 4));
        floater.draw();
        CHECK(checkbox.enabled == available);
        CHECK(checkbox.value == (available ? 1 : 0));
        CHECK(gSavedSettings.values.at("RenderMetalFrameInterpolation")); // UI refresh must not rewrite preference.
    }
    gPipeline.interpolation_supported = true;
    for (S32 mode : {2, 3, 4})
    for (bool pending : {false, true})
    {
        gSavedSettings.resolution_mode = mode;
        setResolutionStatus(mode, 2, !pending, "");
        floater.draw();
        CHECK(checkbox.enabled == !pending);
    }
    gSavedSettings.values["RenderMetalFrameInterpolation"] = false;
}

void checkReconstructionControlAvailability()
{
    LLFloaterPreferenceGraphicsAdvanced floater;
    auto& status_text = floater.controls.at("main resolution status");
    floater.mMainResolutionStatus = &status_text;
    auto& aa = floater.controls.at("fsaa");
    auto& quality = floater.controls.at("fsaa quality");
    auto& cas = floater.controls.at("RenderSharpness");
#if HAS_AURORA_SHARPNESS
    auto& aurora = floater.controls.at("RenderAuroraSharpness");
    aurora.value = 80;
#endif
#if HAS_METALFX_TEMPORAL_SHARPNESS
    auto& temporal = floater.controls.at("RenderMetalFXTemporalSharpness");
    temporal.value = 0;
#endif
    aa.value = 2;
    quality.value = 3;
    cas.value = .43;
    gSavedSettings.values = {{"RenderDisableVintageMode", true}, {"RenderMetalFrameInterpolation", false}};
    gSavedSettings.aa_type = 2;

    const auto check_controls = [&](bool aa_enabled, bool quality_enabled, bool cas_enabled)
    {
        const auto saved = gSavedSettings.values;
        const auto selected = gSavedSettings.resolution_mode;
        const auto aa_type = gSavedSettings.aa_type;
        const auto aa_value = aa.value;
#if HAS_AURORA_SHARPNESS
        const auto aurora_value = aurora.value;
#endif
#if HAS_METALFX_TEMPORAL_SHARPNESS
        const auto temporal_value = temporal.value;
#endif
        floater.draw();
        CHECK(aa.enabled == aa_enabled);
        CHECK(quality.enabled == quality_enabled);
        CHECK(cas.enabled == cas_enabled);
        CHECK(aa.value == aa_value);
        CHECK(quality.value == 3);
        CHECK(cas.value == .43);
#if HAS_AURORA_SHARPNESS
        CHECK(aurora.value == aurora_value);
#endif
#if HAS_METALFX_TEMPORAL_SHARPNESS
        CHECK(temporal.value == temporal_value);
#endif
        CHECK(gSavedSettings.values == saved);
        CHECK(gSavedSettings.resolution_mode == selected);
        CHECK(gSavedSettings.aa_type == aa_type);
    };
    struct Case
    {
        S32 choice, method;
        bool post_aa, cas;
        std::string cas_tooltip;
    };
    const Case cases[]{
        {0, 0, true, true, ""},
        {1, 1, true, true, ""},
        {2, 2, true, false, LLTrans::getString("ReconstructionCASSpatial")},
        {3, 2, true, false, LLTrans::getString("ReconstructionCASSpatial")},
        {4, 2, true, false, LLTrans::getString("ReconstructionCASSpatial")},
        {5, 3, false, false, LLTrans::getString("ReconstructionCASTemporal")},
        {6, 3, false, false, LLTrans::getString("ReconstructionCASTemporal")},
        {7, 3, false, false, LLTrans::getString("ReconstructionCASTemporal")},
        {8, 4, false, false, LLTrans::getString("ReconstructionCASTemporal")},
    };
    for (const auto& current : cases)
    {
        gSavedSettings.resolution_mode = current.choice;
        setResolutionStatus(current.choice, current.method, true, "");
        check_controls(current.post_aa, current.post_aa, current.cas);
        CHECK(cas.tooltip == current.cas_tooltip);
#if HAS_AURORA_SHARPNESS
        CHECK(aurora.enabled == (current.method == 4));
        CHECK(aurora.tooltip == (current.method == 4 ? "Adjust Aurora Temporal sharpening. 0% turns it off."
            : "Select Aurora Temporal to adjust its sharpening."));
#endif
#if HAS_METALFX_TEMPORAL_SHARPNESS
        CHECK(temporal.enabled == (current.method == 3));
        CHECK(temporal.tooltip == (current.method == 3 ? "Adjust sharpening for MetalFX Temporal. 0% turns it off."
            : "Select MetalFX Temporal to adjust its sharpening."));
#endif
    }
    gPipeline.inputs_pending = true; // Same requested mode, but its previous frame is stale.
    check_controls(true, true, true);
    CHECK(status_text.text == "Pending next world frame");
#if HAS_AURORA_SHARPNESS
    CHECK(!aurora.enabled);
    CHECK(aurora.tooltip == "Pending next world frame");
#endif
#if HAS_METALFX_TEMPORAL_SHARPNESS
    CHECK(!temporal.enabled);
    CHECK(temporal.tooltip == "Pending next world frame");
#endif
    gPipeline.inputs_pending = false;
    setResolutionStatus(8, 1, true, "Temporal is unavailable");
    gPipeline.status.fallback = ALMainResolutionStatus::Fallback::TemporalHDRRequired;
    check_controls(true, true, true);
    CHECK(status_text.text == "Active: 67% Linear — Temporal requires HDR and Emissive.");
#if HAS_AURORA_SHARPNESS
    CHECK(!aurora.enabled);
    CHECK(aurora.tooltip == "Aurora sharpening is unavailable while a fallback is active.");
    // Both fallback paths preserve the independent saved sharpening values.
    setResolutionStatus(8, 2, true, "");
    check_controls(true, true, false);
    CHECK(!aurora.enabled);
    CHECK(aurora.tooltip == "Aurora sharpening is unavailable while a fallback is active.");
    for (S32 percent : {0, 1, 80, 100})
    {
        aurora.value = percent;
        setResolutionStatus(8, 4, true, "");
        check_controls(false, false, false);
        CHECK(aurora.enabled);
        CHECK(status_text.text.find("80%") == std::string::npos); // Configured strength is not committed-frame status.
        gPipeline.inputs_pending = true;
        check_controls(true, true, true);
        CHECK(!aurora.enabled);
        gPipeline.inputs_pending = false;
    }
#endif

#if HAS_METALFX_TEMPORAL_SHARPNESS
    gSavedSettings.resolution_mode = 6;
    using Fallback = ALMainResolutionStatus::Fallback;
    const std::pair<Fallback, const char*> reasons[]{
        {Fallback::Unavailable, "Reconstruction is unavailable for this view"},
        {Fallback::TemporalHDRRequired, "Temporal requires HDR and Emissive."},
        {Fallback::RestrictedVision, "Temporal is unavailable with restricted vision."},
        {Fallback::Wireframe, "Temporal is unavailable in Wireframe."},
        {Fallback::LegacyOrNoPost, "Temporal requires atmospheric rendering."},
    };
    for (const auto& [cause, reason] : reasons)
    {
        setResolutionStatus(6, 1, true, "");
        gPipeline.status.fallback = cause;
        check_controls(true, true, true);
        CHECK(!temporal.enabled);
        CHECK(temporal.tooltip == std::string("MetalFX Temporal sharpening is unavailable: ") + reason);
    }
    for (S32 choice : {5, 6, 7})
    {
        gSavedSettings.resolution_mode = choice;
        for (S32 percent : {0, 1, 37, 100})
        {
            temporal.value = percent;
            setResolutionStatus(choice, 3, true, "");
            check_controls(false, false, false);
            CHECK(temporal.enabled);
            setResolutionStatus(choice, 1, true, "");
            check_controls(true, true, true);
            CHECK(!temporal.enabled);
        }
    }
    setResolutionStatus(7, 3, false, "");
    check_controls(true, true, true);
    CHECK(!temporal.enabled);
    CHECK(temporal.tooltip == "Pending next world frame");
#endif

    gSavedSettings.resolution_mode = 3;
    check_controls(true, true, true); // Previous mode's resolution status does not gate the new choice.
    CHECK(status_text.text == "Pending next world frame");
    gSavedSettings.aa_type = 0;
    aa.value = 0;
    setResolutionStatus(3, 1, true, "Antialiasing is off");
    check_controls(true, false, true);
    CHECK(status_text.text == "Active: 67% Linear — Reconstruction is unavailable for this view");
    gPipeline.status.fallback = ALMainResolutionStatus::Fallback::SpatialAARequired;
    check_controls(true, false, true); // The AA selector must still allow Spatial recovery.
    CHECK(status_text.text == "Active: 67% Linear — Enable FXAA or SMAA to use Spatial.");
    CHECK(aa.tooltip == "Enable FXAA or SMAA to use Spatial.");
    gSavedSettings.aa_type = 2;
    aa.value = 2;
    setResolutionStatus(3, 2, true, "");
    check_controls(true, true, false);
    CHECK(aa.tooltip.empty());
    gSavedSettings.resolution_mode = 0;
    setResolutionStatus(0, 0, true, "");
    gSavedSettings.values["RenderDisableVintageMode"] = false;
    check_controls(true, true, false);
    CHECK(cas.tooltip == "This control is disabled in Vintage mode.");
}
#endif
int main()
{
    // @RESOLUTION_STATUS_TESTS@
#if HAS_RECONSTRUCTION_CONTROLS
    checkReconstructionControlAvailability();
    checkInterpolationAvailability();
#endif
    // Startup classification uses the initialized native identity, not an
    // automatic bandwidth workload or saved benchmark/workaround state.
    auto& manager = LLFeatureManager::instance();
    gSavedSettings.values = {{"SkipBenchmark", true}, {"UseOcclusion", false}};
    const auto saved = gSavedSettings.values;
    const auto reads = gSavedSettings.reads;
    for (const auto* name : {"Apple M1 Max", "Apple M4"})
    {
        gRenderCapabilities = {};
        gRenderCapabilities.renderer_name = name;
        CHECK(manager.loadGPUClass());
        CHECK(manager.getGPUClass() == GPU_CLASS_3);
        CHECK(manager.getGPUString() == name);
        CHECK(manager.getGPUMemoryBandwidth() == -1.f);
        CHECK(gSavedSettings.reads == reads);
        CHECK(gSavedSettings.values == saved);
    }
    for (bool initialized : {false, true})
    {
        gRenderCapabilities = {};
        gRenderCapabilities.initialized = initialized;
        gRenderCapabilities.metal = !initialized;
        manager.mGPUClass = GPU_CLASS_5;
        manager.mGPUString = "stale renderer";
        manager.mGPUMemoryBandwidth = 42.f;
        CHECK(!manager.loadGPUClass());
        CHECK(manager.getGPUClass() == GPU_CLASS_UNKNOWN);
        CHECK(manager.getGPUString().empty());
        CHECK(manager.getGPUMemoryBandwidth() == -1.f);
        CHECK(gSavedSettings.reads == reads);
        CHECK(gSavedSettings.values == saved);
    }
    for (bool ssao : {false, true})
    for (bool shadows : {false, true})
    for (bool modern : {false, true})
    for (bool old_shaders : {false, true})
    {
        auto& features = LLFeatureManager::instance().available;
        features = {{"RenderDeferredSSAO", ssao}, {"RenderShadowDetail", shadows},
            {"RenderAnisotropicLevel", true}, {"WindLightUseAtmosShaders", old_shaders},
            {"RenderDeferred", old_shaders}, {"RenderVBOEnable", true}, {"RenderObjectBump", old_shaders}};
        gSavedSettings.values = {{"RenderDisableVintageMode", modern}, {"RenderObjectBump", old_shaders},
            {"WindLightUseAtmosShaders", old_shaders}, {"RenderDeferred", old_shaders}};
        gRenderCapabilities = {};
        LLFloaterPreferenceGraphicsAdvanced floater;
        floater.refreshEnabledState();
        CHECK(floater.controls.at("UseSSAO").enabled == ssao);
        CHECK(floater.controls.at("UseDoF").enabled);
        CHECK(floater.controls.at("UseDoF").value == 1);
        CHECK(floater.controls.at("ShadowDetail").enabled == shadows);
        CHECK(floater.controls.at("RenderShadowDetailText").enabled == shadows);
        CHECK(floater.controls.at("UseSSAO").value == (ssao ? 1 : 0));
        CHECK(floater.controls.at("ShadowDetail").value == (shadows ? 1 : 0));
        for (const auto& name : {"TonemapType", "TonemapTypeText", "TonemapMix", "RenderExposure"})
            CHECK(floater.controls.at(name).enabled == modern);
#if !HAS_RECONSTRUCTION_CONTROLS
        CHECK(floater.controls.at("RenderSharpness").enabled == modern);
#endif
        LLFloaterPerformance performance;
        performance.onClickShadows();
        CHECK(performance.prompts == (shadows ? 0u : 1u));
        if (!shadows) CHECK(performance.notification == "ShadowsConfirm");
    }
    for (F32 maximum : {1.f, 2.f, 4.f, 8.f, 16.f})
    for (bool hardware : {false, true})
    for (bool feature : {false, true})
    {
        LLFeatureManager::instance().available = {{"RenderDeferredSSAO", true},
            {"RenderShadowDetail", true}, {"RenderAnisotropicLevel", feature},
            {"WindLightUseAtmosShaders", true}, {"RenderDeferred", true}, {"RenderVBOEnable", true}};
        gRenderCapabilities = {hardware, maximum};
        gGLManager.mMaxAnisotropy = maximum;
        LLFloaterPreferenceGraphicsAdvanced floater;
        floater.refreshEnabledState();
        const auto& af = floater.controls.at("anisotropic_filter");
        CHECK(af.enabled == (hardware && feature && maximum >= 2.f));
        for (unsigned level : {2u, 4u, 8u, 16u})
            CHECK(af.items.contains(std::to_string(level) + "x") == (maximum >= level));
    }
    auto* control = gSavedSettings.getControl("RenderAvatarMaxNonImpostors");
    CHECK(control->signal.num_slots() == 0);
    auto owned = std::make_unique<LLFloaterPreferenceGraphicsAdvanced>();
    owned->connectNativeCallbacks();
    CHECK(control->signal.num_slots() == 2);
    control->signal(control, 1, 0);
    CHECK(owned->callbacks == 2);
    owned.reset();
    CHECK(control->signal.num_slots() == 0);
    control->signal(control, 2, 1); // Must not visit the destroyed floater.
    std::cout << "native graphics preferences: " << checks << " checks, " << failures << " failures\n";
    return failures ? 1 : 0;
}
