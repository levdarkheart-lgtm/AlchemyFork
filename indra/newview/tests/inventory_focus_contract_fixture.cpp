// PPD-788: unchanged production query, panel predicate and give-inventory helper
// bodies. Registry, z-order, RLVa permission and UI effects stop at their existing
// owner boundaries. Restoring calls are observed; live focus/crash proof is separate.
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

using S32 = std::int32_t;
constexpr S32 S32_MAX = std::numeric_limits<S32>::max();
std::ostringstream warning_log;
#define LL_WARNS(...) warning_log
#define LL_ENDL '\n'

struct LLInventoryPanel
{
    std::string name;
    const std::string& getName() const { return name; }
    // @ACTUAL_DECLARATION@
};

struct LLSidepanelInventory
{
    LLInventoryPanel* panel = nullptr;
    LLInventoryPanel* getActivePanel() { return panel; }
};

struct LLPanelOutfitEdit
{
    LLInventoryPanel* panel = nullptr;
    template<class T> T* findChild(const char*) { return panel; }
};

struct LLFloater;
LLFloater* focused_floater = nullptr;
struct LLFloater
{
    bool visible = true;
    bool minimized = false;
    S32 z_order = 0;
    unsigned restores = 0;
    unsigned opens = 0;
    virtual ~LLFloater() = default;
    template<class T> T* as() { return dynamic_cast<T*>(this); }
    bool getVisible() const { return visible; }
    bool isMinimized() const { return minimized; }
    bool hasFocus() const { return focused_floater == this; }
    const char* getInstanceName() const { return "inventory"; }
    void setMinimized(bool value)
    {
        if (minimized && !value)
        {
            ++restores;
            // Models the setFrontmost() boundary in LLFloater::setMinimized.
            focused_floater = this;
        }
        minimized = value;
    }
    void openFloater()
    {
        ++opens;
        visible = true;
        minimized = false;
        focused_floater = this;
    }
};

LLSidepanelInventory* main_sidepanel = nullptr;
LLPanelOutfitEdit* outfit_editor = nullptr;
struct LLFloaterSidePanelContainer : LLFloater
{
    LLSidepanelInventory* sidepanel = nullptr;
    template<class T> T* findChild(const char*) { return sidepanel; }
    template<class T> static T* getPanel(const char*, const char* = nullptr)
    {
        if constexpr (std::is_same_v<T, LLSidepanelInventory>) return main_sidepanel;
        else return outfit_editor;
    }
};

struct LLFloaterReg
{
    using const_instance_list_t = std::vector<LLFloater*>;
    static inline LLFloater* inventory = nullptr;
    static inline LLFloater* appearance = nullptr;
    static inline const_instance_list_t inventory_list;
    static inline bool can_show = true;
    static LLFloater* getInstance(const char*) { return inventory; }
    static LLFloater* findInstance(const char*) { return appearance; }
    static const_instance_list_t& getFloaterList(const char*) { return inventory_list; }
    static bool canShowInstance(const char*) { return can_show; }
};

struct LLFloaterView
{
    S32 getZOrder(LLFloater* floater) const { return floater->z_order; }
} floater_view;
LLFloaterView* gFloaterView = &floater_view;

// @ACTUAL_QUERY@
// @ACTUAL_PREDICATE@
namespace action_give_inventory
{
// @ACTUAL_OUTFIT@
// @ACTUAL_GIVE@
}

struct Context
{
    LLInventoryPanel primary{"primary"}, secondary{"secondary"}, outfit{"outfit"};
    LLSidepanelInventory first_panel{&primary}, second_panel{&secondary};
    LLPanelOutfitEdit editor{&outfit};
    LLFloaterSidePanelContainer first, second;
    LLFloater appearance, settings;
    Context()
    {
        first.sidepanel = &first_panel;
        second.sidepanel = &second_panel;
        main_sidepanel = &first_panel;
        outfit_editor = &editor;
        LLFloaterReg::inventory = &first;
        LLFloaterReg::appearance = nullptr;
        LLFloaterReg::inventory_list = {&first};
        LLFloaterReg::can_show = true;
        focused_floater = &settings;
        warning_log.str("");
    }
    ~Context()
    {
        LLFloaterReg::inventory_list.clear();
        LLFloaterReg::inventory = LLFloaterReg::appearance = nullptr;
        main_sidepanel = nullptr;
        outfit_editor = nullptr;
        focused_floater = nullptr;
    }
};

unsigned checks = 0, failures = 0, cases = 0;
void check(bool value, const char* message)
{
    ++checks;
    if (!value)
    {
        ++failures;
        std::cerr << "FAIL " << message << '\n';
    }
}

int main()
{
    for (bool minimized : {false, true})
    {
        ++cases;
        Context c;
        c.first.minimized = minimized;
        check(isPanelActive("primary"), "panel predicate finds the active inventory panel");
        check(!isPanelActive("secondary"), "panel predicate rejects a different panel name");
        check(c.first.minimized == minimized && c.first.restores == 0,
              "panel predicate preserves minimized state");
        check(focused_floater == &c.settings, "panel predicate does not cross focus boundary");
        check(c.first.opens == 0, "panel predicate never opens inventory");
    }
    for (bool appearance_focus : {false, true})
    {
        ++cases;
        Context c;
        c.first.minimized = true;
        LLFloaterReg::appearance = &c.appearance;
        focused_floater = appearance_focus ? &c.appearance : &c.settings;
        check(action_give_inventory::get_active_inventory_panel() ==
                  (appearance_focus ? &c.outfit : &c.primary),
              "give query preserves appearance-focus selection");
        check(c.first.minimized && c.first.restores == 0 && c.first.opens == 0,
              "give query leaves minimized inventory alone");
        check(focused_floater == (appearance_focus ? &c.appearance : &c.settings),
              "give query preserves caller focus");
    }
    {
        ++cases;
        Context c;
        c.first.minimized = true;
        LLFloaterReg::appearance = &c.appearance;
        focused_floater = &c.appearance;
        outfit_editor = nullptr;
        check(action_give_inventory::get_active_inventory_panel() == nullptr,
              "focused appearance without an outfit panel retains null fallback");
        check(c.first.minimized && c.first.restores == 0, "null outfit fallback does not restore inventory");
    }
    for (bool restricted : {false, true})
    {
        ++cases;
        Context c;
        LLFloaterReg::can_show = !restricted;
        c.first.visible = false;
        check(!isPanelActive("primary"), "hidden inventory is inactive");
        check(action_give_inventory::get_active_inventory_panel() == &c.outfit,
              "hidden inventory retains outfit fallback");
        check(c.first.opens == 0 && focused_floater == &c.settings,
              "focus-sensitive callers never auto-open hidden inventory");
        check(LLInventoryPanel::getActiveInventoryPanel(false) == nullptr,
              "explicit auto_open false leaves hidden inventory alone");
        check(LLInventoryPanel::getActiveInventoryPanel() == (restricted ? nullptr : &c.primary),
              "default auto-open respects RLVa visibility permission");
        check(c.first.opens == (restricted ? 0u : 1u), "default auto-open has one permitted open effect");
    }
    for (bool restricted : {false, true})
    {
        ++cases;
        Context c;
        LLFloaterReg::can_show = !restricted;
        c.first.minimized = true;
        check(isPanelActive("primary"), "RLVa opening permission does not hide an existing visible panel");
        check(c.first.minimized && c.first.restores == 0, "restricted focus query still does not restore");
        check(LLInventoryPanel::getActiveInventoryPanel(false) == &c.primary,
              "one-argument query preserves default restore behavior");
        check(!c.first.minimized && c.first.restores == 1 && c.first.opens == 0,
              "existing floater restores without an auto-open operation");
    }
    {
        ++cases;
        Context c;
        c.first.minimized = true;
        check(LLInventoryPanel::getActiveInventoryPanel() == &c.primary,
              "no-argument query selects the existing panel");
        check(!c.first.minimized && c.first.restores == 1, "no-argument query retains default restoration");
    }
    for (bool second_on_top : {false, true})
    {
        ++cases;
        Context c;
        c.first.minimized = c.second.minimized = true;
        c.first.z_order = second_on_top ? 10 : 1;
        c.second.z_order = second_on_top ? 1 : 10;
        LLFloaterReg::inventory_list = {&c.second, &c.first};
        auto* expected_panel = second_on_top ? &c.secondary : &c.primary;
        auto* expected_floater = second_on_top ? &c.second : &c.first;
        auto* other_floater = second_on_top ? &c.first : &c.second;
        check(isPanelActive(expected_panel->name), "multiple floaters select by z-order rather than registry order");
        check(c.first.minimized && c.second.minimized && c.first.restores + c.second.restores == 0,
              "multiple-floater predicate restores neither floater");
        check(action_give_inventory::get_active_inventory_panel() == expected_panel,
              "give query preserves topmost multi-floater selection");
        check(LLInventoryPanel::getActiveInventoryPanel(false) == expected_panel,
              "ordinary query returns the same topmost panel");
        check(!expected_floater->minimized && expected_floater->restores == 1 && other_floater->minimized,
              "ordinary restoration affects only the selected floater");
    }
    {
        ++cases;
        Context c;
        c.first.minimized = true;
        c.second.visible = false;
        c.second.z_order = -1;
        LLFloaterReg::inventory_list = {&c.second, &c.first};
        check(isPanelActive("primary"), "hidden higher floater is excluded from active selection");
        check(c.first.minimized && c.first.restores == 0 && c.second.opens == 0,
              "hidden higher floater does not alter non-restoring behavior");
    }
    {
        ++cases;
        Context c;
        LLFloaterReg::inventory = nullptr;
        check(!isPanelActive("primary"), "missing inventory floater makes predicate false");
        check(action_give_inventory::get_active_inventory_panel() == &c.outfit,
              "missing inventory floater retains outfit fallback");
        check(!warning_log.str().empty(), "missing registry instance retains diagnostic");
        check(c.first.opens == 0 && c.first.restores == 0, "missing registry instance has no UI effects");
    }
    std::cout << "PPD-788 " << cases << " cases, " << checks << " checks, " << failures << " failures\n";
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
