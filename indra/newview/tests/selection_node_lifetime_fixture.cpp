/** Selection lifetime regression with counted nodes and the production manager routes. */
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <list>
#include <map>
#include <set>
#include <unordered_set>
#include <vector>

using S32 = int;
template<class T> using LLPointer = T*;
constexpr int SELECT_ALL_TES = -1;
constexpr int SELECT_MAX_TES = 32;
constexpr int SELECT_TYPE_WORLD = 0;

#define llassert_always assert
#define LL_ERRS() std::cerr
#define LL_ENDL '\n'

struct LLRefCount {};
struct LLViewerObject
{
    using child_list_t = std::vector<LLViewerObject*>;
    using const_child_list_t = const child_list_t;

    bool isDead() const { return dead; }
    bool isRoot() const { return true; }
    LLViewerObject* getRoot() { return this; }
    const_child_list_t& getChildren() const { return children; }
    S32 getNumTEs() const { return 2; }
    void setSelected(bool value) { selected = value; }
    void setTESelected(S32 face, bool value) { faces[face] = value; }

    bool selected = true;
    bool dead = false;
    bool faces[2] = {true, true};
    child_list_t children;
};

struct LLSelectNode
{
    static inline std::set<LLSelectNode*> live;
    static inline int destroyed = 0;
    mutable LLViewerObject* mObject;
    std::uint32_t face_mask = 0;
    bool mIndividualSelection = false;

    LLSelectNode(LLViewerObject* object, bool) : mObject(object) { live.insert(this); }
    ~LLSelectNode()
    {
        if (live.erase(this) != 1)
        {
            std::abort();
        }
        ++destroyed;
    }
    LLViewerObject* getObject() const;
    void setObject(LLViewerObject* value);
    void selectAllTEs(bool value) { face_mask = value ? 0xffffffffU : 0U; }
    bool isTESelected(S32 face) const { return face_mask & (1U << face); }
    void selectTE(S32 face, bool value)
    {
        const auto bit = 1U << face;
        face_mask = value ? face_mask | bit : face_mask & ~bit;
    }
};

struct DeletePointer
{
    void operator()(LLSelectNode* node) const { delete node; }
};

struct LLObjectSelection : LLRefCount
{
    using list_t = std::list<LLSelectNode*>;
    using iterator = list_t::iterator;
    LLObjectSelection();
    ~LLObjectSelection();
    void cleanupNodes();
    void addNode(LLSelectNode* node);
    void addNodeAtEnd(LLSelectNode* node);
    void removeNode(LLSelectNode* node);
    void deleteAllNodes();
    void deleteRemovedNodes();
    LLSelectNode* findNode(LLViewerObject* object);
    S32 getObjectCount();
    iterator begin() { return mList.begin(); }
    iterator end() { return mList.end(); }

    list_t mList;
    LLViewerObject* mPrimaryObject = nullptr;
    std::map<LLPointer<LLViewerObject>, LLSelectNode*> mSelectNodeMap;
    int mSelectType;
    list_t mRemovedNodes;
};

static int dialog_updates = 0;
void dialog_refresh_all() { ++dialog_updates; }
struct Settings
{
    bool getBOOL(const char*) const { return true; }  // Edit linked parts.
} gSavedSettings;

struct LLSelectMgr
{
    LLObjectSelection selected;
    LLObjectSelection highlighted;
    LLObjectSelection* mSelectedObjects = &selected;
    LLObjectSelection* mHighlightedObjects = &highlighted;
    std::set<LLPointer<LLViewerObject>> mRectSelectedObjects;
    bool owns_edit_menu = false;
    int center_updates = 0;

    void update();
    void remove(std::vector<LLViewerObject*>& objects);
    void remove(LLViewerObject* object, S32 face, bool undoable);
    void unhighlightAll();
    void updateHighlightedObjects();

    void updateSelectionCenter()
    {
        ++center_updates;
        if (owns_edit_menu)  // updateSelectionCenter's existing getObjectCount() path.
        {
            selected.getObjectCount();
        }
    }
    bool canSelectObject(LLViewerObject*) const { return true; }
};

// @PRODUCTION_METHODS@

static int checks = 0;
static int failures = 0;
void check(bool value, const char* message)
{
    ++checks;
    if (!value)
    {
        ++failures;
        std::cerr << message << '\n';
    }
}

LLSelectNode* select(LLObjectSelection& owner, LLViewerObject& object, bool add_at_end = false)
{
    auto* node = new LLSelectNode(&object, true);
    node->selectAllTEs(true);
    if (add_at_end)
    {
        owner.addNodeAtEnd(node);
    }
    else
    {
        owner.addNode(node);
    }
    return node;
}

void removeObjects()
{
    LLViewerObject first, removed, last;
    LLSelectMgr manager;
    auto* first_node = select(manager.selected, first);
    auto* borrowed = select(manager.selected, removed, true);
    auto* last_node = select(manager.selected, last, true);
    manager.selected.mPrimaryObject = &removed;
    std::vector<LLViewerObject*> batch{&removed, &removed};
    const int before = LLSelectNode::destroyed;
    const int dialogs_before = dialog_updates;

    manager.remove(batch);
    check(!removed.selected && first.selected && last.selected, "Object deselection must update only its selected state");
    check(!manager.selected.findNode(&removed), "Object removal must drop the indexed node");
    check(!manager.selected.mPrimaryObject, "Removing the primary must clear primary state");
    check(manager.selected.mList == LLObjectSelection::list_t{first_node, last_node}, "Object removal must preserve survivor order");
    check(manager.center_updates == 1 && dialog_updates == dialogs_before + 1, "Object removal must retain observer updates");
    check(LLSelectNode::destroyed == before && borrowed->getObject() == nullptr, "A borrowed node must live until cleanup");

    auto* replacement = select(manager.selected, removed);
    manager.selected.removeNode(borrowed);
    check(manager.selected.findNode(&removed) == replacement, "Repeated retirement must preserve a later index entry");
    manager.update();
    manager.update();
    check(LLSelectNode::destroyed == before + 1, "Update must reclaim the removed node exactly once");
    check(manager.selected.findNode(&removed) == replacement, "Cleanup must preserve the new selection");
}

void removeLastFace()
{
    LLViewerObject object;
    LLSelectMgr manager;
    auto* node = select(manager.selected, object);
    manager.selected.mPrimaryObject = &object;
    const int before = LLSelectNode::destroyed;
    manager.owns_edit_menu = true;

    manager.remove(&object, 0, false);
    check(object.selected && !object.faces[0] && object.faces[1], "A partial face removal must preserve the remaining selected face");
    check(manager.selected.findNode(&object) == node && manager.selected.mPrimaryObject == &object, "A partial face removal must keep the node and primary object");
    check(LLSelectNode::destroyed == before, "Removing one of several faces must keep the node");

    manager.remove(&object, 1, false);
    check(!object.selected && !object.faces[1], "The last face must deselect the object");
    check(!manager.selected.findNode(&object) && manager.selected.mList.empty(), "The last face must clear list and index");
    check(!manager.selected.mPrimaryObject, "The last face must clear primary state");
    check(LLSelectNode::destroyed == before + 1, "The selection-center cleanup may reclaim a removed node");
}

void removeDeadObjects()
{
    for (bool precleared : {false, true})
    {
        LLViewerObject removed, kept;
        LLSelectMgr manager;
        auto* node = select(manager.selected, removed);
        auto* kept_node = select(manager.selected, kept, true);
        manager.selected.mPrimaryObject = precleared ? &kept : &removed;
        const int before = LLSelectNode::destroyed;
        removed.dead = true;
        if (precleared)
        {
            check(!node->getObject(), "Reading a dead node must clear its object");
        }

        manager.remove(&removed, SELECT_ALL_TES, false);
        check(!removed.selected && kept.selected, "Removing a dead object must deselect only that object");
        check(!manager.selected.mSelectNodeMap.contains(&removed), "Retiring a dead node must remove its index entry before cleanup");
        check(manager.selected.mPrimaryObject == (precleared ? &kept : nullptr),
              "Retiring a dead node must clear only its own primary state");
        check(manager.selected.mList == LLObjectSelection::list_t{kept_node} &&
              manager.selected.findNode(&kept) == kept_node, "Dead-node retirement must preserve the live selection");
        check(LLSelectNode::destroyed == before, "A dead node must remain alive until cleanup");

        manager.update();
        check(LLSelectNode::destroyed == before + 1, "Cleanup must reclaim an explicitly retired dead node");
        check(!manager.selected.mSelectNodeMap.contains(&removed), "Cleanup must leave no index entry for the reclaimed dead node");
    }
}

void removeNullIndexedNode()
{
    LLViewerObject object;
    LLObjectSelection owner;
    auto* node = select(owner, object);
    const int before = LLSelectNode::destroyed;
    // Model an already-cleared node with an exact nullable-key association.
    node->setObject(nullptr);
    owner.mSelectNodeMap.erase(&object);
    owner.mSelectNodeMap.emplace(nullptr, node);

    owner.removeNode(node);
    check(!owner.mSelectNodeMap.contains(nullptr), "Retirement must erase an exact null-key association");
    owner.cleanupNodes();
    check(LLSelectNode::destroyed == before + 1, "Cleanup must reclaim the retired null-indexed node");
}

void cleanupDeadObjects()
{
    for (bool dead_is_primary : {false, true})
    {
        LLViewerObject first, dead, precleared, last;
        LLSelectMgr manager;
        auto* first_node = select(manager.selected, first);
        select(manager.selected, dead, true);
        auto* precleared_node = select(manager.selected, precleared, true);
        auto* last_node = select(manager.selected, last, true);
        manager.selected.mPrimaryObject = dead_is_primary ? &dead : &last;
        manager.selected.mSelectNodeMap.emplace(nullptr, nullptr);
        const int before = LLSelectNode::destroyed;
        dead.dead = true;
        precleared.dead = true;
        check(!precleared_node->getObject(), "A reader must be able to clear a dead node before cleanup");

        if (dead_is_primary)
        {
            manager.update();
        }
        else
        {
            check(manager.selected.getObjectCount() == 2, "Counting must clean up dead nodes before reporting the selection");
        }
        check(!manager.selected.mSelectNodeMap.contains(&dead) &&
              !manager.selected.mSelectNodeMap.contains(&precleared), "Cleanup must remove the dead object keys");
        check(manager.selected.mPrimaryObject == (dead_is_primary ? nullptr : &last),
              "Cleanup must clear a dead primary and preserve a live primary");
        check(manager.selected.mList == LLObjectSelection::list_t{first_node, last_node},
              "Cleanup must preserve live selection order");
        check(manager.selected.findNode(&first) == first_node && manager.selected.findNode(&last) == last_node,
              "Cleanup must preserve live index entries");
        check(manager.selected.mSelectNodeMap.contains(nullptr), "Cleanup must preserve an unrelated null placeholder");
        check(LLSelectNode::destroyed == before + 2, "Cleanup must reclaim both dead nodes");
        manager.update();
        check(LLSelectNode::destroyed == before + 2, "Repeated cleanup must preserve the remaining nodes");
    }

    LLViewerObject unindexed_primary;
    LLObjectSelection owner;
    owner.mPrimaryObject = &unindexed_primary;
    unindexed_primary.dead = true;
    check(owner.getObjectCount() == 0 && !owner.mPrimaryObject, "Cleanup must clear a dead primary with no node");
}

void removeHighlights()
{
    LLViewerObject removed, kept;
    LLSelectMgr manager;
    auto* borrowed = select(manager.highlighted, removed);
    auto* kept_node = select(manager.highlighted, kept, true);
    manager.mRectSelectedObjects.insert(&kept);
    const int before = LLSelectNode::destroyed;

    manager.updateHighlightedObjects();
    check(LLSelectNode::destroyed == before && !borrowed->getObject(), "Highlight replacement must retire a borrowed node");
    check(!manager.highlighted.findNode(&removed) && manager.highlighted.mList.size() == 1, "Highlight replacement must remove only the retired highlight");
    check(manager.highlighted.findNode(&kept) == kept_node, "The remaining highlight must keep its node");

    manager.unhighlightAll();
    manager.unhighlightAll();
    check(manager.mRectSelectedObjects.empty() && manager.highlighted.mList.empty() &&
          manager.highlighted.mSelectNodeMap.empty(), "Highlight clearing must empty its visible and indexed state");
    check(LLSelectNode::destroyed == before + 2, "Highlight clearing must reclaim active and retired nodes");
}

void deleteWithoutCleanup()
{
    LLViewerObject retired, active;
    const int before = LLSelectNode::destroyed;
    {
        LLObjectSelection owner;
        owner.removeNode(select(owner, retired));
        select(owner, active);
    }
    check(LLSelectNode::destroyed == before + 2, "Destruction without cleanup must reclaim both owned lists");

    {
        LLObjectSelection owner;
        owner.removeNode(select(owner, retired));
        owner.cleanupNodes();
        select(owner, active);
        owner.deleteAllNodes();
        owner.deleteAllNodes();
    }
    check(LLSelectNode::destroyed == before + 4, "Cleanup followed by repeated full deletion must destroy each node once");
}

void repeatDeselect()
{
    LLViewerObject object;
    LLSelectMgr manager;
    for (int cycle = 0; cycle < 32; ++cycle)
    {
        const auto before = LLSelectNode::live.size();
        select(manager.selected, object);
        manager.remove(&object, SELECT_ALL_TES, false);
        manager.update();
        check(LLSelectNode::live.size() == before, "A select/deselect cycle must leave the live count unchanged");
    }
}

int main()
{
    removeObjects();
    removeLastFace();
    removeDeadObjects();
    removeNullIndexedNode();
    cleanupDeadObjects();
    removeHighlights();
    deleteWithoutCleanup();
    repeatDeselect();
    check(LLSelectNode::live.empty(), "All nodes must be reclaimed by their owner");
    // Dispose of any orphan after all owners have left scope so a red run
    // isolates the ownership assertion even without the leak sanitizer.
    while (!LLSelectNode::live.empty())
    {
        delete *LLSelectNode::live.begin();
    }
    std::cout << checks << " selection-node lifetime checks, " << failures << " failures\n";
    return failures ? 1 : 0;
}
