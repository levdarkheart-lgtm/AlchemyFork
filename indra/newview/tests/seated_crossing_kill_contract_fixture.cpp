// PPD-787: actual handler, root traversal, held-kill and cache-reachability bodies.
// Message transport, live deletion, cache retirement, selection and debug drawing
// stop at their existing owner boundaries. No simulator or viewer is started.
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

using S32 = std::int32_t;
using U32 = std::uint32_t;
std::ostringstream info_log, debug_log;
std::vector<std::string> events;
#define LL_PROFILE_ZONE_SCOPED
#define LL_INFOS(...) info_log
#define LL_DEBUGS(...) debug_log
#define LL_ENDL '\n'
constexpr int _PREHASH_ObjectData = 0, _PREHASH_ID = 1;

struct LLUUID
{
    U32 value = 0;
    static const LLUUID null;
    bool notNull() const { return value != 0; }
    bool operator==(const LLUUID&) const = default;
    bool operator<(const LLUUID& rhs) const { return value < rhs.value; }
};
const LLUUID LLUUID::null;
std::ostream& operator<<(std::ostream& out, LLUUID id) { return out << id.value; }
const LLUUID gAgentID{1};

struct LLXform
{
    LLXform* mParent = nullptr;
    LLXform* getRoot() const;
};
struct LLViewerObject : LLXform
{
    LLUUID id;
    bool avatar = false, attachment = false, temporary = false, owned = true, dead = false;
    explicit LLViewerObject(U32 value) : id{value} {}
    bool isAvatar() const { return avatar; }
    bool isAttachment() const { return attachment; }
    bool isTempAttachment() const { return temporary; }
    bool permYouOwner() const { return owned; }
    LLUUID getID() const { return id; }
    int getPositionAgent() const { return static_cast<int>(id.value); }
    LLViewerObject* getRootEdit() const;
};
struct LLVOAvatarSelf : LLViewerObject
{
    bool valid = true, seated = true;
    LLVOAvatarSelf() : LLViewerObject(gAgentID.value) { avatar = true; }
    bool isValid() const { return valid; }
    bool isSitting() const { return seated; }
};
template<class T> struct Pointer
{
    T* pointer = nullptr;
    bool notNull() const { return pointer != nullptr; }
    explicit operator bool() const { return notNull(); }
    T* operator->() const { return pointer; }
    Pointer& operator=(T* value) { pointer = value; return *this; }
};
Pointer<LLVOAvatarSelf> gAgentAvatarp;
bool isAgentAvatarValid();

struct LLVOCacheEntry
{
    bool mNeedsReplacement = false;
    unsigned mRefusals = 0;
    // @CACHE_QUERIES@
};
struct LLViewerRegion
{
    static inline bool sVOCacheCullingEnabled = true;
    std::string name;
    std::map<U32, LLVOCacheEntry> cache;
    std::vector<U32> cache_kills;
    explicit LLViewerRegion(std::string value) : name(std::move(value)) {}
    const std::string& getName() const { return name; }
    const LLVOCacheEntry* getCacheEntry(U32 local_id, bool)
    {
        const auto found = cache.find(local_id);
        return found == cache.end() ? nullptr : &found->second;
    }
    void killCacheEntry(U32 local_id)
    {
        cache_kills.push_back(local_id);
        events.push_back("cache:" + name + ":" + std::to_string(local_id));
    }
};
struct LLAgent
{
    enum { TELEPORT_NONE = 0, TELEPORT_MOVING = 1 };
    LLViewerRegion* region = nullptr;
    int teleport = TELEPORT_NONE;
    LLViewerRegion* getRegion() const { return region; }
    int getTeleportState() const { return teleport; }
} gAgent;
struct Settings
{
    bool block_attachment_kills = true;
    bool getBOOL(const char*) const { return block_attachment_kills; }
} gSavedSettings;
struct LLHost
{
    U32 ip, port;
    LLHost(U32 address, U32 socket) : ip(address), port(socket) {}
    bool operator<(const LLHost& rhs) const { return std::tie(ip, port) < std::tie(rhs.ip, rhs.port); }
};
struct LLWorld
{
    std::map<LLHost, LLViewerRegion*> regions;
    static LLWorld* getInstance() { static LLWorld value; return &value; }
    LLViewerRegion* getRegion(const LLHost& host)
    {
        const auto found = regions.find(host);
        return found == regions.end() ? nullptr : found->second;
    }
};
struct LLMessageSystem
{
    U32 ip = 1, port = 9000;
    std::vector<U32> local_ids;
    U32 getSenderIP() const { return ip; }
    U32 getSenderPort() const { return port; }
    S32 getNumberOfBlocksFast(int) const { return static_cast<S32>(local_ids.size()); }
    void getU32Fast(int, int, U32& value, S32 index) const { value = local_ids.at(index); }
};
struct LLViewerObjectList
{
    std::map<std::tuple<U32, U32, U32>, LLUUID> local_ids;
    std::map<LLUUID, LLViewerObject*> objects;
    std::vector<LLUUID> live_kills;
    void getUUIDFromLocal(LLUUID& id, U32 local_id, U32 ip, U32 port)
    {
        const auto found = local_ids.find({ip, port, local_id});
        id = found == local_ids.end() ? LLUUID::null : found->second;
    }
    LLViewerObject* findObject(LLUUID id)
    {
        const auto found = objects.find(id);
        return found == objects.end() ? nullptr : found->second;
    }
    void killObject(LLViewerObject* object)
    {
        live_kills.push_back(object->id);
        object->dead = true;
        events.push_back("live:" + std::to_string(object->id.value));
    }
    static bool killHeldForTeleport(const LLViewerObject* objectp);
} gObjectList;
struct ALObjectUpdate
{
    static bool killReachesCache(const LLUUID& id, const LLUUID& agent_id, bool culling_enabled);
};
struct LLColor4 { LLColor4(float, float, float, float) {} };
bool gShowObjectUpdates = true;
struct Pipeline
{
    unsigned blips = 0;
    void addDebugBlip(int, LLColor4) { ++blips; }
} gPipeline;
struct LLSelectMgr
{
    std::vector<LLUUID> removed;
    static LLSelectMgr* getInstance() { static LLSelectMgr value; return &value; }
    void removeObjectFromSelections(LLUUID id)
    {
        removed.push_back(id);
        events.push_back("selection:" + std::to_string(id.value));
    }
};
struct LLViewerStatsRecorder
{
    unsigned calls = 0;
    S32 kills = 0;
    static LLViewerStatsRecorder& instance() { static LLViewerStatsRecorder value; return value; }
    void recordObjectKills(S32 count) { ++calls; kills += count; }
};

// @PRODUCTION_BODIES@

struct Context
{
    LLViewerRegion outgoing{"outgoing"}, current{"current"};
    LLViewerObject root{10}, child{11}, grandchild{12}, unrelated{20}, attachment{30};
    LLVOAvatarSelf avatar;
    LLMessageSystem message;
    Context()
    {
        gObjectList = {};
        events.clear();
        info_log.str("");
        debug_log.str("");
        gPipeline = {};
        gShowObjectUpdates = true;
        LLSelectMgr::getInstance()->removed.clear();
        LLViewerStatsRecorder::instance() = {};
        LLWorld::getInstance()->regions = {{LLHost{1, 9000}, &outgoing}, {LLHost{2, 9000}, &current}};
        gAgent.region = &current;
        gAgent.teleport = LLAgent::TELEPORT_NONE;
        gAgentAvatarp = &avatar;
        gSavedSettings.block_attachment_kills = true;
        LLViewerRegion::sVOCacheCullingEnabled = true;
        child.mParent = &root;
        grandchild.mParent = &child;
        avatar.mParent = &root;
        attachment.mParent = &avatar;
        attachment.attachment = true;
        for (auto* object : {&root, &child, &grandchild, &unrelated, &attachment, static_cast<LLViewerObject*>(&avatar)})
        {
            gObjectList.objects[object->id] = object;
            for (U32 ip : {1u, 2u, 3u}) gObjectList.local_ids[{ip, 9000, object->id.value}] = object->id;
        }
    }
    ~Context()
    {
        gAgentAvatarp = nullptr;
        gAgent.region = nullptr;
        gObjectList = {};
        LLWorld::getInstance()->regions.clear();
    }
    void cache(U32 local_id, unsigned state)
    {
        if (state)
        {
            // 1 normal, 2/3 first/repeated refusal, 4 discarded without refusal.
            LLVOCacheEntry value{state >= 2, state == 2 ? 1u : state == 3 ? 2u : 0u};
            outgoing.cache[local_id] = current.cache[local_id] = value;
        }
    }
    void dispatch(std::initializer_list<U32> ids)
    {
        message.local_ids = ids;
        process_kill_object(&message, nullptr);
    }
};

unsigned cases = 0, checks = 0, failures = 0;
void check(bool value, const char* message)
{
    ++checks;
    if (!value)
    {
        ++failures;
        if (failures <= 32) std::cerr << "FAIL case " << cases << ": " << message << '\n';
    }
}
unsigned root_notices()
{
    const auto text = info_log.str();
    return static_cast<unsigned>(std::count(text.begin(), text.end(), '\n'));
}
bool killed_before_deselected(U32 id)
{
    const auto live = std::find(events.begin(), events.end(), "live:" + std::to_string(id));
    const auto selection = std::find(events.begin(), events.end(), "selection:" + std::to_string(id));
    return live != events.end() && selection != events.end() && live < selection;
}

int main()
{
    for (U32 sender : {1u, 2u, 3u})
    for (bool seated : {false, true})
    for (U32 target : {10u, 11u, 12u, 20u})
    for (bool culling : {false, true})
    for (unsigned cache_state : {0u, 1u, 2u, 3u, 4u})
    {
        ++cases;
        Context c;
        c.message.ip = sender;
        c.avatar.seated = seated;
        LLViewerRegion::sVOCacheCullingEnabled = culling;
        c.cache(target, cache_state);
        const bool ignored = sender == 1 && seated && target != 20;
        const bool cache_reached = sender != 3 && (culling || cache_state == 2 || cache_state == 3);
        c.dispatch({target});
        check(gObjectList.live_kills.size() == (ignored ? 0u : 1u), "only outgoing seated linkset avoids live deletion");
        check(LLSelectMgr::getInstance()->removed.size() == (ignored ? 0u : 1u), "ignored live linkset retains its selection");
        check(gPipeline.blips == (ignored ? 0u : 1u), "ignored kill creates no deletion debug blip");
        check(root_notices() == (ignored && target == 10 ? 1u : 0u), "crossing log is bounded to the linkset root");
        const auto* sender_region = sender == 1 ? &c.outgoing : sender == 2 ? &c.current : nullptr;
        check(!sender_region || sender_region->cache_kills.size() == (cache_reached ? 1u : 0u),
              "sender cache uses retained culling/refusal policy even for ignored kills");
        check(!cache_reached || (sender_region->cache_kills.size() == 1 && sender_region->cache_kills.front() == target),
              "cache invalidation uses sender local ID");
        check((sender == 1 ? c.current.cache_kills : c.outgoing.cache_kills).empty(), "other region cache is untouched");
        check(ignored || killed_before_deselected(target), "ordinary deletion happens before selection removal");
        check(LLViewerStatsRecorder::instance().calls == 1 && LLViewerStatsRecorder::instance().kills == 1,
              "ignored and ordinary messages retain kill statistics");
    }
    for (bool owned : {false, true})
    for (bool temporary : {false, true})
    for (bool teleporting : {false, true})
    for (bool preference : {false, true})
    {
        ++cases;
        Context c;
        c.attachment.owned = owned;
        c.attachment.temporary = temporary;
        gAgent.teleport = teleporting ? LLAgent::TELEPORT_MOVING : LLAgent::TELEPORT_NONE;
        gSavedSettings.block_attachment_kills = preference;
        c.cache(30, 2);
        const bool held = owned && !temporary && teleporting && preference;
        c.dispatch({30});
        check(gObjectList.live_kills.size() == (held ? 0u : 1u), "teleport-held attachment policy remains exact");
        check(c.outgoing.cache_kills.size() == (held ? 0u : 1u), "held attachments still bypass cache kills");
        check(LLSelectMgr::getInstance()->removed.size() == (held ? 0u : 1u), "held attachments retain selection");
        check(root_notices() == 0, "attached object is not mistaken for the seated vehicle root");
    }
    for (bool missing_avatar : {false, true})
    {
        ++cases;
        Context c;
        c.avatar.valid = false;
        if (missing_avatar) gAgentAvatarp = nullptr;
        c.cache(10, 2);
        c.dispatch({10});
        check(c.root.dead && gObjectList.live_kills.size() == 1, "invalid or missing local avatar cannot suppress a kill");
        check(c.outgoing.cache_kills == std::vector<U32>{10}, "invalid-avatar kill retains sender cache invalidation");
        check(killed_before_deselected(10), "invalid-avatar ordinary kill keeps selection ordering");
    }
    for (bool seated_on_grandchild : {false, true})
    {
        ++cases;
        Context c;
        c.avatar.mParent = seated_on_grandchild ? &c.grandchild : &c.child;
        LLViewerRegion::sVOCacheCullingEnabled = false;
        for (U32 id : {10u, 11u, 12u}) c.cache(id, 2);
        c.dispatch({10, 11, 12});
        check(gObjectList.live_kills.empty(), "sitting on a nested child protects the entire root linkset");
        check(LLSelectMgr::getInstance()->removed.empty(), "nested seating preserves all linkset selections");
        check(c.outgoing.cache_kills == std::vector<U32>({10, 11, 12}), "nested-seat ignored kills retain per-member refusal invalidation");
        check(c.current.cache_kills.empty(), "nested seating leaves current-region cache alone");
        check(root_notices() == 1, "nested seating still logs only the root prim");
        check(LLViewerStatsRecorder::instance().kills == 3, "nested-seat messages retain received-block statistics");
    }
    {
        ++cases;
        Context c;
        gAgent.teleport = LLAgent::TELEPORT_MOVING;
        LLViewerRegion::sVOCacheCullingEnabled = false;
        c.cache(10, 2);
        c.dispatch({10});
        check(!c.root.dead && gObjectList.live_kills.empty(), "crossing vehicle remains separate from attachment-held policy");
        check(c.outgoing.cache_kills == std::vector<U32>{10}, "crossing vehicle still retires refused sender cache while teleporting");
    }
    {
        ++cases;
        Context c;
        c.cache(gAgentID.value, 2);
        c.dispatch({gAgentID.value});
        check(!c.avatar.dead && gObjectList.live_kills.empty(), "local avatar is never killed");
        check(c.outgoing.cache_kills.empty() && LLSelectMgr::getInstance()->removed.empty(), "local-avatar skip still precedes cache and selection");
        check(root_notices() == 0, "local-avatar skip produces no crossing notice");
    }
    for (bool known_uuid : {false, true})
    for (bool culling : {false, true})
    for (unsigned cache_state : {0u, 1u, 2u, 3u, 4u})
    {
        ++cases;
        Context c;
        if (known_uuid) gObjectList.local_ids[{1, 9000, 40}] = LLUUID{40};
        LLViewerRegion::sVOCacheCullingEnabled = culling;
        c.cache(40, cache_state);
        c.dispatch({40});
        const bool cache_reached = culling || cache_state == 2 || cache_state == 3;
        check(gObjectList.live_kills.empty(), "missing live object does not invent a deletion");
        check(c.outgoing.cache_kills.size() == (cache_reached ? 1u : 0u), "unknown/missing object retains cache-only kill semantics");
        check(LLSelectMgr::getInstance()->removed.size() == (known_uuid ? 1u : 0u), "known missing UUID retains selection cleanup; null UUID is excluded");
    }
    {
        ++cases;
        Context c;
        for (U32 id : {10u, 11u, 20u, 1u, 40u}) c.cache(id, 2);
        c.dispatch({10, 11, 20, 1, 40});
        check(gObjectList.live_kills == std::vector<LLUUID>{LLUUID{20}}, "mixed message preserves vehicle members and kills unrelated object");
        check(LLSelectMgr::getInstance()->removed == std::vector<LLUUID>{LLUUID{20}}, "mixed message removes only legitimate live selection");
        check(c.outgoing.cache_kills == std::vector<U32>({10, 11, 20, 40}), "mixed message invalidates sender cache per eligible block");
        check(c.current.cache_kills.empty(), "mixed outgoing message never touches current-region cache");
        check(root_notices() == 1, "mixed root/child message produces one root notice");
        check(LLViewerStatsRecorder::instance().kills == 5, "mixed-message statistics include every received block");
    }
    std::cout << "PPD-787 " << cases << " cases, " << checks << " checks, " << failures << " failures\n";
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
