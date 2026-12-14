// Actual production preset-manager method bodies, real LLControlGroup and XML.
// Only app UI/translation/hardware-default services and the directory root are
// substituted; no copied preset saving/loading/control implementation is used.
#include "linden_common.h"
#include "llcontrol.h"
#include "llfile.h"
#include "llsdserialize.h"
#include "lluri.h"
#include <boost/bind/bind.hpp>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <list>
#include <stdexcept>
#include <type_traits>

// @PRESET_CONSTANTS@
// @CAMERA_PRESET_ENUM@

LLControlGroup gSavedSettings("PresetRoundtripGlobal");
LLControlGroup gSavedPerAccountSettings("PresetRoundtripAccount");

namespace
{
constexpr const char* MODE = "RenderMetalMainResolutionMode";
// @AURORA_SETTING@
// @SSAO_SETTING@
// @METALFX_TEMPORAL_SETTING@
struct Directory
{
    std::filesystem::path root;
    std::string getExpandedFilename(int, const std::string& part) const
    { return (root / part).string(); }
    std::string add(const std::string& parent, const std::string& child) const
    { return (std::filesystem::path(parent) / child).string(); }
    bool fileExists(const std::string& path) const { return std::filesystem::exists(path); }
    std::string getDirDelimiter() const { return "/"; }
} directory;
// Avoid defining the application's real LLDir global in a library-linked test.
#define gDirUtilp presetTestDirectory
Directory* presetTestDirectory = &directory;
constexpr int LL_PATH_USER_SETTINGS = 1;
}

struct LLTrans
{
    static std::string getString(const std::string& name) { return name; }
};
struct LLFloaterPreference { void refreshEnabledGraphics() {} };
class LLView
{
public:
    using child_list_t = std::list<LLView*>;
    virtual ~LLView() = default;
    template<class T> T* as() { return dynamic_cast<T*>(this); }
    const child_list_t* getChildList() const { return &children; }
    child_list_t children;
};
class LLUICtrl : public LLView
{
public:
    explicit LLUICtrl(LLControlVariable* control) : mControl(control) {}
    LLControlVariable* getControlVariable() { return mControl; }
private:
    LLControlVariable* mControl;
};
class LLColorSwatchCtrl : public LLView
{
public:
    std::string getName() const { return "unused color boundary"; }
    LLSD get() const { return {}; }
    void set(const LLSD&) {}
    void onCommit() {}
};
class LLFloater : public LLView {};
struct LLFloaterReg
{
    static inline LLFloater* advanced = nullptr;
    template<typename T> static T* findTypedInstance(const std::string& name)
    {
        if constexpr (std::is_same_v<T, LLFloater>)
            return name == "prefs_graphics_advanced" ? advanced : nullptr;
        else return nullptr;
    }
};
constexpr S32 STATE_STARTED = 18;
struct LLStartUp { static S32 getStartupState() { return STATE_STARTED; } };
class LLPanelPreference : public LLView
{
public:
    using control_values_map_t = std::map<LLControlVariable*, LLSD>;
    using string_color_map_t = std::map<std::string, LLSD>;
    control_values_map_t mSavedValues;
    string_color_map_t mSavedColors;
    template<class T> T* findChild(const std::string&) { return nullptr; }
    void saveSettings();
    void cancel(const std::vector<std::string> settings_to_skip = {});
};
struct LLFeatureManager
{
    static LLFeatureManager* getInstance() { static LLFeatureManager instance; return &instance; }
    LLSD getRecommendedSettingsMap() { return LLSD::emptyMap(); }
};

class LLPresetsManager
{
public:
    LLPresetsManager() { startWatching(PRESETS_GRAPHIC); }
    ~LLPresetsManager();
    static std::string getPresetsDir(const std::string& subdirectory);
    void getGraphicsControlNames(std::vector<std::string>& names);
    void startWatching(const std::string& subdirectory);
    void graphicsSettingChanged();
    bool savePreset(const std::string& subdirectory, std::string name, bool createDefault = false);
    void loadPreset(const std::string& subdirectory, std::string name);
    bool isDefaultCameraPreset(std::string name);
    bool isTemplateCameraPreset(std::string name);
    void getCameraControlNames(std::vector<std::string>& names) { names = {"CameraAngle"}; }
    void getLooksControlNames(std::vector<std::string>& names) { names.clear(); }
    void cameraSettingChanged() {}
    void looksSettingChanged() {}
    void triggerChangeSignal() { ++graphics_notifications; }
    void triggerChangeCameraSignal() { ++camera_notifications; }
    void triggerChangeLooksSignal() {}
    unsigned graphics_notifications = 0, camera_notifications = 0;
    bool mIgnoreChangedSignal = false;
    std::vector<boost::signals2::connection> mGraphicsChangedSignals, mCameraChangedSignals, mLooksChangedSignals;
private:
    LOG_CLASS(LLPresetsManager);
};

// @PRODUCTION_METHODS@

namespace
{
unsigned checks = 0;
void check(bool condition, const char* expression, int line)
{
    ++checks;
    if (!condition) throw std::runtime_error(std::to_string(line) + ": " + expression);
}
#define CHECK(condition) check(bool(condition), #condition, __LINE__)

LLSD setting(const char* type, LLSD value)
{
    LLSD result;
    result["Comment"] = "Hermetic preset fixture control";
    result["Persist"] = 1;
    result["Type"] = type;
    result["Value"] = value;
    return result;
}

std::string path(const std::string& kind, const std::string& name)
{
    return directory.add(LLPresetsManager::getPresetsDir(kind), LLURI::escape(name) + ".xml");
}

void write(const std::string& kind, const std::string& name, const LLSD& values)
{
    llofstream file(path(kind, name));
    CHECK(file.is_open());
    LLSDSerialize::toPrettyXML(values, file);
    file.close();
    CHECK(file.good());
}

LLSD read(const std::string& kind, const std::string& name)
{
    llifstream file(path(kind, name));
    CHECK(file.is_open());
    LLSD values;
    CHECK(LLSDSerialize::fromXML(values, file) != LLSDParser::PARSE_FAILURE);
    return values;
}

struct TemporaryRoot
{
    TemporaryRoot()
    {
        directory.root = std::filesystem::temp_directory_path() /
            ("alchemy-preset-roundtrip-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        if (!std::filesystem::create_directory(directory.root)) throw std::runtime_error("temporary root collision");
    }
    ~TemporaryRoot() { std::error_code error; std::filesystem::remove_all(directory.root, error); }
};

void run()
{
    TemporaryRoot root;
    gSavedSettings.declareS32(MODE, 0, "Optional main-world resolution mode");
    gSavedSettings.declareS32(AURORA, AURORA_DEFAULT, "Aurora percentage from packaged settings");
    gSavedSettings.declareS32(SSAO, SSAO_DEFAULT, "SSAO resolution from packaged settings");
    gSavedSettings.declareS32(METALFX_TEMPORAL, METALFX_TEMPORAL_DEFAULT, "MetalFX Temporal percentage from packaged settings");
    gSavedSettings.declareU32("RenderFSAAType", 0, "AA fixture");
    gSavedSettings.declareU32("RenderFSAASamples", 0, "AA quality fixture");
    gSavedSettings.declareF32("RenderCASSharpness", .4f, "CAS fixture");
    gSavedSettings.declareU32("RenderAvatarMaxComplexity", 100000, "Complexity fixture");
    gSavedSettings.declareU32("CameraPresetType", 0, "Camera fixture");
    gSavedSettings.declareF32("CameraAngle", 1.f, "Camera fixture");
    gSavedSettings.declareBOOL("AppearanceCameraMovement", true, "Camera fixture");
    gSavedSettings.declareBOOL("EditCameraMovement", true, "Camera fixture");
    for (const char* name : {"PresetGraphicActive", "PresetCameraActive", "PresetLooksActive", "PresetLooksLastApplied"})
        gSavedSettings.declareString(name, "", "Preset fixture");
    gSavedPerAccountSettings.declareBOOL("VoiceCallsFriendsOnly", false, "Preference snapshot boundary");
    LLPresetsManager manager;

    CHECK(gSavedSettings.getS32(AURORA) == 80);
    CHECK(gSavedSettings.getS32(SSAO) == 0);
    CHECK(gSavedSettings.getS32(METALFX_TEMPORAL) == 0);
    // Execute the real preference hierarchy traversal and cancellation with
    // the packaged slider binding and real control values, not a copied undo.
    {
        LLFloater advanced;
        LLUICtrl aurora(gSavedSettings.getControl(AURORA).get());
        LLUICtrl normal_cas(gSavedSettings.getControl("RenderCASSharpness").get());
        LLUICtrl ssao(gSavedSettings.getControl(SSAO).get());
        LLUICtrl temporal(gSavedSettings.getControl(METALFX_TEMPORAL).get());
        LLView nested;
        nested.children.push_back(&aurora);
        nested.children.push_back(&temporal);
        advanced.children = {&nested, &normal_cas, &ssao};
        LLFloaterReg::advanced = &advanced;
        LLPanelPreference panel;
        panel.saveSettings();
        CHECK(panel.mSavedValues.at(aurora.getControlVariable()).asInteger() == 80);
        CHECK(panel.mSavedValues.at(temporal.getControlVariable()).asInteger() == 0);
        gSavedSettings.setS32(AURORA, 0);
        gSavedSettings.setS32(SSAO, 1);
        gSavedSettings.setS32(METALFX_TEMPORAL, 100);
        gSavedSettings.setF32("RenderCASSharpness", .65f);
        panel.cancel();
        CHECK(gSavedSettings.getS32(AURORA) == 80);
        CHECK(gSavedSettings.getS32(SSAO) == 0);
        CHECK(gSavedSettings.getS32(METALFX_TEMPORAL) == 0);
        CHECK(std::abs(gSavedSettings.getF32("RenderCASSharpness") - .4f) < 1.e-6f);
        // A newly saved baseline (Apply/reopen) must retain an explicit Off.
        gSavedSettings.setS32(AURORA, 0);
        panel.saveSettings();
        gSavedSettings.setS32(AURORA, 100);
        panel.cancel();
        CHECK(gSavedSettings.getS32(AURORA) == 0);
        gSavedSettings.setS32(AURORA, 37);
        panel.saveSettings();
        gSavedSettings.setS32(AURORA, 80);
        panel.cancel();
        CHECK(gSavedSettings.getS32(AURORA) == 37);
        gSavedSettings.setS32(METALFX_TEMPORAL, 37);
        panel.saveSettings();
        gSavedSettings.setS32(METALFX_TEMPORAL, 0);
        panel.cancel();
        CHECK(gSavedSettings.getS32(METALFX_TEMPORAL) == 37);
        gSavedSettings.setS32(METALFX_TEMPORAL, 0);
        panel.saveSettings();
        gSavedSettings.setS32(METALFX_TEMPORAL, 100);
        panel.cancel();
        CHECK(gSavedSettings.getS32(METALFX_TEMPORAL) == 0);
        gSavedSettings.setS32(SSAO, 1);
        panel.saveSettings();
        gSavedSettings.setS32(SSAO, 0);
        panel.cancel();
        CHECK(gSavedSettings.getS32(SSAO) == 1);
        LLFloaterReg::advanced = nullptr;
    }
    // Persisted viewer settings preserve Off across a fresh control group.
    const auto settings_path = (directory.root / "saved-settings.xml").string();
    gSavedSettings.setS32(AURORA, 0);
    CHECK(gSavedSettings.saveToFile(settings_path, true) > 0);
    LLControlGroup reopened("AuroraReopenedSettings");
    reopened.declareS32(AURORA, AURORA_DEFAULT, "Same packaged default");
    reopened.declareS32(SSAO, SSAO_DEFAULT, "Same packaged SSAO default");
    reopened.declareS32(METALFX_TEMPORAL, METALFX_TEMPORAL_DEFAULT, "Same packaged MetalFX Temporal default");
    CHECK(reopened.loadFromFile(settings_path, false, true) > 0);
    CHECK(reopened.getS32(AURORA) == 0);
    CHECK(reopened.getS32(SSAO) == 1);
    CHECK(reopened.getS32(METALFX_TEMPORAL) == 0);
    gSavedSettings.setS32(METALFX_TEMPORAL, 37);
    CHECK(gSavedSettings.saveToFile(settings_path, true) > 0);
    CHECK(reopened.loadFromFile(settings_path, false, true) > 0);
    CHECK(reopened.getS32(METALFX_TEMPORAL) == 37);

    // Both SSAO quality choices survive the real preset serializer/loader.
    for (S32 quality : {0, 1})
    {
        gSavedSettings.setS32(SSAO, quality);
        const auto name = "SSAO quality " + std::to_string(quality);
        CHECK(manager.savePreset(PRESETS_GRAPHIC, name));
        CHECK(read(PRESETS_GRAPHIC, name)[SSAO]["Type"].asString() == "S32");
        CHECK(read(PRESETS_GRAPHIC, name)[SSAO]["Value"].asInteger() == quality);
        gSavedSettings.setS32(SSAO, 1 - quality);
        CHECK(gSavedSettings.getString("PresetGraphicActive").empty());
        manager.loadPreset(PRESETS_GRAPHIC, name);
        CHECK(gSavedSettings.getS32(SSAO) == quality);
    }

    // Owner request: actual manager saves MetalFX2, Standard0 is selected,
    // and loading the file must restore2 through the real control/XML loader.
    gSavedSettings.setS32(MODE, 2);
    gSavedSettings.setU32("RenderFSAAType", 2);
    gSavedSettings.setU32("RenderFSAASamples", 3);
    gSavedSettings.setF32("RenderCASSharpness", .35f);
    gSavedSettings.setS32(AURORA, 80);
    CHECK(manager.savePreset(PRESETS_GRAPHIC, "MetalFX roundtrip"));
    LLSD saved = read(PRESETS_GRAPHIC, "MetalFX roundtrip");
    CHECK(saved.has(MODE));
    CHECK(saved[MODE]["Type"].asString() == "S32");
    CHECK(saved[MODE]["Value"].asInteger() == 2);
    CHECK(saved[AURORA]["Type"].asString() == "S32");
    CHECK(saved[AURORA]["Value"].asInteger() == 80);
    gSavedSettings.setS32(MODE, 0);
    gSavedSettings.setU32("RenderFSAAType", 1);
    gSavedSettings.setU32("RenderFSAASamples", 1);
    gSavedSettings.setF32("RenderCASSharpness", .5f);
    gSavedSettings.setS32(AURORA, 0);
    CHECK(gSavedSettings.getString("PresetGraphicActive").empty());
    manager.loadPreset(PRESETS_GRAPHIC, "MetalFX roundtrip");
    CHECK(gSavedSettings.getS32(MODE) == 2);
    CHECK(gSavedSettings.getU32("RenderFSAAType") == 2);
    CHECK(gSavedSettings.getU32("RenderFSAASamples") == 3);
    CHECK(std::abs(gSavedSettings.getF32("RenderCASSharpness") - .35f) < 1.e-6f);
    CHECK(gSavedSettings.getS32(AURORA) == 80);
    CHECK(gSavedSettings.getString("PresetGraphicActive") == "MetalFX roundtrip");
    CHECK(!manager.mIgnoreChangedSignal);

    // Every optional mode returns to Standard when an older quality preset has no key.
    LLSD older;
    older["RenderFSAAType"] = setting("U32", 1);
    older["RenderCASSharpness"] = setting("F32", .25f);
    write(PRESETS_GRAPHIC, "Older graphics", older);
    gSavedSettings.setS32(AURORA, 37);
    for (S32 mode : {1, 2, 3, 4, 5, 6, 7, 8})
    {
        gSavedSettings.setS32(MODE, mode);
        gSavedSettings.setS32(SSAO, 1);
        gSavedSettings.setS32(METALFX_TEMPORAL, 37);
        manager.loadPreset(PRESETS_GRAPHIC, "Older graphics");
        CHECK(gSavedSettings.getS32(MODE) == 0);
        CHECK(gSavedSettings.getS32(SSAO) == 0);
        CHECK(gSavedSettings.getS32(METALFX_TEMPORAL) == 0);
        CHECK(gSavedSettings.getU32("RenderFSAAType") == 1);
        CHECK(std::abs(gSavedSettings.getF32("RenderCASSharpness") - .25f) < 1.e-6f);
        CHECK(gSavedSettings.getString("PresetGraphicActive") == "Older graphics");
        CHECK(!manager.mIgnoreChangedSignal);
        CHECK(gSavedSettings.getS32(AURORA) == 37); // Old presets retain the saved strength.
    }

    for (S32 strength : {0, 1, 37, 80, 100})
    {
        gSavedSettings.setS32(MODE, 8);
        gSavedSettings.setS32(AURORA, strength);
        const auto name = "Aurora strength " + std::to_string(strength);
        CHECK(manager.savePreset(PRESETS_GRAPHIC, name));
        CHECK(read(PRESETS_GRAPHIC, name)[AURORA]["Value"].asInteger() == strength);
        gSavedSettings.setS32(AURORA, strength == 0 ? 100 : 0);
        CHECK(gSavedSettings.getString("PresetGraphicActive").empty());
        manager.loadPreset(PRESETS_GRAPHIC, name);
        CHECK(gSavedSettings.getS32(MODE) == 8);
        CHECK(gSavedSettings.getS32(AURORA) == strength);
    }

    // Each MetalFX Temporal scale saves its independent integer strength,
    // including Off, and a live strength change clears the active preset.
    for (S32 mode : {5, 6, 7})
    {
        for (S32 strength : {0, 1, 37, 100})
        {
            gSavedSettings.setS32(MODE, mode);
            gSavedSettings.setS32(METALFX_TEMPORAL, strength);
            const auto normal_cas = gSavedSettings.getF32("RenderCASSharpness");
            const auto aurora = gSavedSettings.getS32(AURORA);
            const auto name = "MetalFX Temporal " + std::to_string(mode) + " strength " + std::to_string(strength);
            CHECK(manager.savePreset(PRESETS_GRAPHIC, name));
            const auto values = read(PRESETS_GRAPHIC, name);
            CHECK(values[METALFX_TEMPORAL]["Type"].asString() == "S32");
            CHECK(values[METALFX_TEMPORAL]["Value"].asInteger() == strength);
            gSavedSettings.setS32(METALFX_TEMPORAL, strength == 0 ? 100 : 0);
            CHECK(gSavedSettings.getString("PresetGraphicActive").empty());
            manager.loadPreset(PRESETS_GRAPHIC, name);
            CHECK(gSavedSettings.getS32(MODE) == mode);
            CHECK(gSavedSettings.getS32(METALFX_TEMPORAL) == strength);
            CHECK(gSavedSettings.getF32("RenderCASSharpness") == normal_cas);
            CHECK(gSavedSettings.getS32(AURORA) == aurora);
        }
    }

    // Standard, linear, Spatial, MetalFX Temporal and Aurora modes round-trip without remapping their saved IDs.
    for (S32 mode : {0, 1, 3, 4, 5, 6, 7, 8})
    {
        gSavedSettings.setS32(MODE, mode);
        const auto name = "Explicit mode " + std::to_string(mode);
        CHECK(manager.savePreset(PRESETS_GRAPHIC, name));
        CHECK(read(PRESETS_GRAPHIC, name)[MODE]["Value"].asInteger() == mode);
        gSavedSettings.setS32(MODE, 2);
        manager.loadPreset(PRESETS_GRAPHIC, name);
        CHECK(gSavedSettings.getS32(MODE) == mode);
    }

    // Generating a missing hardware Default must serialize the mode's
    // declared Standard default, without changing the currently selected FX.
    gSavedSettings.setS32(MODE, 2);
    gSavedSettings.setS32(SSAO, 1);
    gSavedSettings.setS32(METALFX_TEMPORAL, 100);
    CHECK(manager.savePreset(PRESETS_GRAPHIC, "MetalFX selected"));
    const auto active_before_default = gSavedSettings.getString("PresetGraphicActive");
    const auto default_notifications = manager.graphics_notifications;
    CHECK(manager.savePreset(PRESETS_GRAPHIC, PRESETS_DEFAULT, true));
    CHECK(gSavedSettings.getS32(MODE) == 2);
    CHECK(gSavedSettings.getS32(SSAO) == 1);
    CHECK(gSavedSettings.getS32(METALFX_TEMPORAL) == 100);
    CHECK(gSavedSettings.getString("PresetGraphicActive") == active_before_default);
    CHECK(manager.graphics_notifications == default_notifications + 1);
    LLSD defaults = read(PRESETS_GRAPHIC, PRESETS_DEFAULT);
    CHECK(defaults[MODE]["Value"].asInteger() == 0);
    CHECK(defaults[SSAO]["Value"].asInteger() == 0);
    CHECK(defaults[METALFX_TEMPORAL]["Value"].asInteger() == 0);
    CHECK(defaults[AURORA]["Value"].asInteger() == 100); // Preserve established dynamic-control behavior.
    CHECK(gSavedSettings.getS32(MODE) == 2);
    manager.loadPreset(PRESETS_GRAPHIC, PRESETS_DEFAULT);
    CHECK(gSavedSettings.getS32(MODE) == 0);
    CHECK(gSavedSettings.getS32(SSAO) == 0);
    CHECK(gSavedSettings.getS32(METALFX_TEMPORAL) == 0);
    CHECK(gSavedSettings.getS32(AURORA) == 100);
    CHECK(gSavedSettings.getString("PresetGraphicActive") == PRESETS_DEFAULT);

    // A Standard world with only Half SSAO selected is also distinct from
    // hardware Default. Saving Default must not relabel the current choice.
    gSavedSettings.setS32(MODE, 0);
    gSavedSettings.setS32(SSAO, 1);
    CHECK(manager.savePreset(PRESETS_GRAPHIC, "Standard with Half AO"));
    CHECK(manager.savePreset(PRESETS_GRAPHIC, PRESETS_DEFAULT, true));
    CHECK(read(PRESETS_GRAPHIC, PRESETS_DEFAULT)[SSAO]["Value"].asInteger() == 0);
    CHECK(gSavedSettings.getS32(SSAO) == 1);
    CHECK(gSavedSettings.getString("PresetGraphicActive") == "Standard with Half AO");

    // Do not replace loadFromFile/Include semantics with a shallow key scan.
    LLSD child;
    child[MODE] = setting("S32", 2);
    child[AURORA] = setting("S32", 53);
    child[SSAO] = setting("S32", 1);
    child[METALFX_TEMPORAL] = setting("S32", 61);
    write(PRESETS_GRAPHIC, "Included mode", child);
    LLSD including;
    including["Include"] = LLSD::emptyArray();
    including["Include"].append(LLURI::escape("Included mode") + ".xml");
    including["RenderCASSharpness"] = setting("F32", .3f);
    write(PRESETS_GRAPHIC, "Including graphics", including);
    gSavedSettings.setS32(MODE, 1);
    manager.loadPreset(PRESETS_GRAPHIC, "Including graphics");
    CHECK(gSavedSettings.getS32(MODE) == 2);
    CHECK(gSavedSettings.getS32(AURORA) == 53);
    CHECK(gSavedSettings.getS32(SSAO) == 1);
    CHECK(gSavedSettings.getS32(METALFX_TEMPORAL) == 61);
    CHECK(gSavedSettings.getString("PresetGraphicActive") == "Including graphics");

    // Failed loads cannot leave the staged Standard baseline behind or clear
    // the active preset through the ordinary graphics-change watcher.
    const auto active = gSavedSettings.getString("PresetGraphicActive");
    const auto notified = manager.graphics_notifications;
    manager.loadPreset(PRESETS_GRAPHIC, "Missing graphics");
    CHECK(gSavedSettings.getS32(MODE) == 2);
    CHECK(gSavedSettings.getS32(SSAO) == 1);
    CHECK(gSavedSettings.getS32(AURORA) == 53);
    CHECK(gSavedSettings.getS32(METALFX_TEMPORAL) == 61);
    CHECK(gSavedSettings.getString("PresetGraphicActive") == active);
    CHECK(manager.graphics_notifications == notified);
    CHECK(!manager.mIgnoreChangedSignal);
    write(PRESETS_GRAPHIC, "Empty graphics", LLSD::emptyMap());
    manager.loadPreset(PRESETS_GRAPHIC, "Empty graphics");
    CHECK(gSavedSettings.getS32(MODE) == 2);
    CHECK(gSavedSettings.getS32(AURORA) == 53);
    CHECK(gSavedSettings.getS32(METALFX_TEMPORAL) == 61);
    CHECK(gSavedSettings.getString("PresetGraphicActive") == active);
    CHECK(!manager.mIgnoreChangedSignal);

    // Camera files retain their existing merge semantics and do not reset a
    // graphics control simply because they predate its declaration.
    LLSD camera;
    camera["CameraAngle"] = setting("F32", .75f);
    camera["AppearanceCameraMovement"] = setting("Boolean", false);
    write(PRESETS_CAMERA, "Camera fixture", camera);
    manager.loadPreset(PRESETS_CAMERA, "Camera fixture");
    CHECK(gSavedSettings.getS32(MODE) == 2);
    CHECK(gSavedSettings.getS32(AURORA) == 53);
    CHECK(gSavedSettings.getS32(METALFX_TEMPORAL) == 61);
    CHECK(std::abs(gSavedSettings.getF32("CameraAngle") - .75f) < 1.e-6f);
    CHECK(gSavedSettings.getBOOL("AppearanceCameraMovement"));
    CHECK(gSavedSettings.getString("PresetCameraActive") == "Camera fixture");
    CHECK(!manager.mIgnoreChangedSignal);
}
}

int main()
{
    try { run(); }
    catch (const std::exception& error)
    { std::cerr << "graphics preset roundtrip FAILED: " << error.what() << '\n'; return 1; }
    std::cout << "graphics preset roundtrip: " << checks << " checks passed\n";
    return 0;
}
