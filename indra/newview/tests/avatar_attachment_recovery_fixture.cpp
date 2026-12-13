// Actual PPD-837 owner methods. Network/time/lifetime boundaries are controlled.
#include "alattachmentrecovery.h"
#include <cstddef>
#include <cstdlib>
#include <cstdint>
#include <deque>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <new>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

static bool observe_allocations = false;
static unsigned allocations = 0;
void* operator new(std::size_t n)
{
    if (observe_allocations) ++allocations;
    if (void* p = std::malloc(n ? n : 1)) return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void* operator new[](std::size_t n) { return ::operator new(n); }
void operator delete[](void* p) noexcept { ::operator delete(p); }

using F64 = double;
using U64 = std::uint64_t;
using U32 = std::uint32_t;
// Identity comparison only; preserve LLUUID's zero-initializing default constructor.
struct LLUUID
{
    std::uint64_t value = 0;
    LLUUID(std::uint64_t id = 0) : value(id) {}
    friend bool operator==(const LLUUID&, const LLUUID&) = default;
    friend bool operator<(const LLUUID& a, const LLUUID& b) { return a.value < b.value; }
};
struct Log { template<class T> Log& operator<<(const T&) { return *this; } };
#define LL_INFOS(...) Log()
#define LL_DEBUGS(...) Log()
#define LL_WARNS(...) Log()
#define LL_ENDL '\n'
static unsigned checks = 0;
#define CHECK(x) do { ++checks; if (!(x)) throw std::runtime_error(std::string("line ") + std::to_string(__LINE__) + ": " + #x); } while (false)
struct LLFrameTimer { static inline F64 now = 0; static F64 getTotalSeconds() { return now; } };
struct LLApp { static inline bool exiting = false; static bool isExiting() { return exiting; } };
static bool gDisconnected = false;
static U32 gFrameCount = 100;
static bool friends_only_value = false, disable_all_value = false, render_enabled = true;
static int gSavedSettings = 0;
template<class T> struct LLCachedControl
{
    bool* value;
    LLCachedControl(int, const char* name, bool = false)
        : value(std::string_view(name) == "RenderAvatarFriendsOnly" ? &friends_only_value : &disable_all_value) {}
    operator bool() const { return *value; }
};
static const std::string IL_MODE_DEFAULT = "default";
static const std::string IL_MODE_360 = "360";
struct Agent
{
    std::string mode = IL_MODE_DEFAULT;
    const std::string& getInterestListMode() const { return mode; }
    int getAgentPolicy() const { return 7; }
} gAgent;
struct LLSD
{
    bool success = true;
    const LLSD& operator[](const char*) const { return *this; }
};
static std::string ll_pretty_print_sd(const LLSD&) { return {}; }
namespace LLCore
{
struct HttpStatus
{
    bool ok = false;
    explicit operator bool() const { return ok; }
    std::string toTerseString() const { return ok ? "200" : "error"; }
};
struct HttpRequest {};
struct HttpOptions
{
    unsigned timeout = 0, retries = 99;
    void setTimeout(unsigned n) { timeout = n; }
    void setRetries(unsigned n) { retries = n; }
};
}
struct CoroStop : std::exception {};
struct HTTP
{
    static inline unsigned calls = 0, cancels = 0;
    static inline unsigned timeout = 0, retries = 99;
    static inline bool success = true, throws = false, stopping = false;
    static inline std::function<void()> suspension;
    static inline std::string url;
};
namespace LLCoreHttpUtil
{
struct HttpCoroutineAdapter
{
    using ptr_t = std::shared_ptr<HttpCoroutineAdapter>;
    static constexpr const char* HTTP_RESULTS = "http_result";
    HttpCoroutineAdapter(const char*, int) {}
    void cancelSuspendedOperation() { ++HTTP::cancels; }
    LLSD deleteAndSuspend(std::shared_ptr<LLCore::HttpRequest>, const std::string& url,
                         std::shared_ptr<LLCore::HttpOptions> options)
    {
        ++HTTP::calls; HTTP::url = url; HTTP::timeout = options->timeout; HTTP::retries = options->retries;
        auto hook = std::exchange(HTTP::suspension, {});
        if (hook) hook();
        if (HTTP::stopping) throw CoroStop();
        if (HTTP::throws) throw std::bad_alloc();
        return {HTTP::success};
    }
    static LLCore::HttpStatus getStatusFromLLSD(const LLSD& value) { return {value.success}; }
};
}
struct LLCoros
{
    using Stop = CoroStop;
    static inline std::deque<std::function<void()>> pending;
    static inline bool throws = false;
    static LLCoros& instance() { static LLCoros value; return value; }
    template<class F> void launch(const char*, F callback)
    {
        if (throws) throw std::bad_alloc();
        pending.emplace_back(std::move(callback));
    }
    static void run()
    {
        while (!pending.empty())
        {
            auto callback = std::move(pending.front()); pending.pop_front(); callback();
        }
    }
};
struct LLViewerRegion;
struct LLWorld
{
    static inline bool available = true;
    std::map<U64, LLViewerRegion*> regions;
    static bool instanceExists() { return available; }
    static LLWorld* getInstance() { static LLWorld value; return &value; }
    bool isRegionListed(LLViewerRegion* region) const;
    LLViewerRegion* getRegionFromHandle(U64 handle)
    {
        auto it = regions.find(handle); return it == regions.end() ? nullptr : it->second;
    }
};
struct LLViewerRegionImpl
{
    std::shared_ptr<const bool> mSeedCapabilityEpoch = std::make_shared<const bool>(false);
    std::map<std::string, std::string> mCapabilities{{"Seed", "seed-A"}, {"InterestList", "interest-A"}};
    ALAttachmentRecovery::RegionGate mAttachmentRecovery;
    LLCoreHttpUtil::HttpCoroutineAdapter::ptr_t mAttachmentRecoveryAdapter;
};
struct LLViewerRegion
{
    std::unique_ptr<LLViewerRegionImpl> mImpl = std::make_unique<LLViewerRegionImpl>();
    std::string mInterestListMode = IL_MODE_DEFAULT;
    bool alive = true, ready = true;
    U64 handle;
    unsigned manual_requests = 0;
    explicit LLViewerRegion(U64 value = 1) : handle(value) { LLWorld::getInstance()->regions[handle] = this; }
    ~LLViewerRegion()
    {
        cancelAttachmentRecovery();
        auto& world = LLWorld::getInstance()->regions;
        if (world[handle] == this) world.erase(handle);
    }
    bool isAlive() const { return alive; }
    bool capabilitiesReceived() const { return ready; }
    bool isCapabilityAvailable(const char* name) const { return mImpl->mCapabilities.count(name) != 0; }
    U64 getHandle() const { return handle; }
    LLUUID getRegionID() const { return handle; }
    const std::string& getInterestListMode() const { return mInterestListMode; }
    std::string getCapability(const char* name) const
    { auto it = mImpl->mCapabilities.find(name); return it == mImpl->mCapabilities.end() ? "" : it->second; }
    LLViewerRegionImpl* getRegionImplNC() { return mImpl.get(); }
    bool requestDelCapability(const char*, std::function<void(const LLSD&)> callback)
    { ++manual_requests; callback(LLSD{}); return true; }
    void requestAttachmentRecovery();
    void cancelAttachmentRecovery();
    void resetInterestList();
};
bool LLWorld::isRegionListed(LLViewerRegion* region) const
{ auto it = regions.find(region->handle); return it != regions.end() && it->second == region; }
struct LLDrawable
{
    static inline U32 visibleClock = 100;
    static U32 getCurrentFrame() { return visibleClock; }
    U32 visible = 100;
    U32 getVisible() const { return visible; }
};
struct LLPipeline { static constexpr int RENDER_TYPE_AVATAR = 0; };
struct Pipeline { bool hasRenderType(int) const { return render_enabled; } } gPipeline;
struct DrawablePointer
{
    LLDrawable value; bool present = true;
    bool notNull() const { return present; }
    LLDrawable* operator->() { return &value; }
};
struct ObjectList
{
    std::map<LLUUID, bool> present;
    void* findObject(LLUUID id) const
    { auto it = present.find(id); return it != present.end() && it->second ? (void*)this : nullptr; }
} gObjectList;
struct LLVOAvatar
{
    static constexpr int AOA_NORMAL = 0;
    ALAttachmentRecovery::MissingRoot<LLUUID> mAttachmentRecovery;
    DrawablePointer mDrawable;
    std::map<LLUUID, int> mSimAttachments;
    LLViewerRegion* region = nullptr;
    bool self = false, control = false, ui = false, mIsDummy = false, dead = false, muted = false, buddy = true;
    bool mFullyLoaded = true; // Actual recovery must not depend on this.
    int appearance = AOA_NORMAL;
    LLViewerRegion* getRegion() { return region; }
    bool isSelf() const { return self; }
    bool isControlAvatar() const { return control; }
    bool isUIAvatar() const { return ui; }
    bool isDead() const { return dead; }
    bool isInMuteList() const { return muted; }
    bool isBuddy() const { return buddy; }
    int getOverallAppearance() const { return appearance; }
    void updateAttachmentRecovery();
};
static F64 sNextAutomaticAttachmentRecovery = 0;
// @PRODUCTION@

static void reset()
{
    LLCoros::run();
    LLFrameTimer::now = 0; sNextAutomaticAttachmentRecovery = 0;
    gDisconnected = false; LLApp::exiting = false; LLWorld::available = true;
    friends_only_value = disable_all_value = false; render_enabled = true;
    LLDrawable::visibleClock = 100; gFrameCount = 1000;
    gAgent.mode = IL_MODE_DEFAULT;
    HTTP::calls = HTTP::cancels = 0; HTTP::throws = HTTP::stopping = false; HTTP::success = true;
    HTTP::suspension = {}; LLCoros::throws = false; gObjectList.present.clear();
}
static void tick(LLVOAvatar& avatar, double now)
{ LLFrameTimer::now = now; avatar.updateAttachmentRecovery(); }
int main()
{
    try
    {
        reset();
        {
            LLViewerRegion region;
            LLVOAvatar avatar; avatar.region = &region; avatar.mSimAttachments = {{10, 0}, {11, 2}};
            // Advertised roots can be absent while the base avatar is fully loaded.
            CHECK(gFrameCount != LLDrawable::getCurrentFrame()); // Divergent clock domains are intentional.
            tick(avatar, 0); tick(avatar, 29); CHECK(HTTP::calls == 0 && LLCoros::pending.empty());
            tick(avatar, 34); CHECK(LLCoros::pending.size() == 1); LLCoros::run();
            CHECK(HTTP::calls == 1 && HTTP::url == "interest-A");
            CHECK(HTTP::timeout == 30 && HTTP::retries == 0);
            CHECK(!region.mImpl->mAttachmentRecovery.inFlight);
            // Appearance-only roots can fill, but do not claim unknown children complete.
            gObjectList.present[11] = true; tick(avatar, 200); CHECK(LLCoros::pending.empty());
        }
        reset();
        {
            LLViewerRegion region;
            LLVOAvatar avatar; avatar.region = &region; avatar.mSimAttachments = {{10, 0}};
            for (int i=0; i<10; ++i) tick(avatar, i*10);
            CHECK(LLCoros::pending.empty()); // Server point-zero is still loading.
            avatar.mSimAttachments[10] = 3; tick(avatar, 100);
            gObjectList.present[10] = true; tick(avatar, 125); tick(avatar, 200);
            CHECK(LLCoros::pending.empty()); // Transient arrival retires witness.
            gObjectList.present[10] = false; avatar.muted = true;
            tick(avatar, 250); tick(avatar, 300); CHECK(LLCoros::pending.empty());
            avatar.muted = false; avatar.mDrawable.value.visible = 90;
            tick(avatar, 350); tick(avatar, 400); CHECK(LLCoros::pending.empty());
            avatar.mDrawable.value.visible = 100; friends_only_value = true; avatar.buddy = false;
            tick(avatar, 450); tick(avatar, 500); CHECK(LLCoros::pending.empty());
        }
        reset();
        {
            LLViewerRegion region;
            LLVOAvatar avatar; avatar.region = &region; avatar.mSimAttachments = {{10, 1}};
            // Constructor visibility is current-2, not a displayed frame.
            avatar.mDrawable.value.visible = 98; tick(avatar, 0); tick(avatar, 60);
            CHECK(LLCoros::pending.empty());
            avatar.mDrawable.value.visible = 100;
            // Intentional policy omissions never trigger a reset.
            render_enabled = false; tick(avatar, 100); tick(avatar, 160);
            CHECK(LLCoros::pending.empty());
            render_enabled = true; region.ready = false; tick(avatar, 200); tick(avatar, 260);
            CHECK(LLCoros::pending.empty());
            region.ready = true; region.alive = false; tick(avatar, 300); tick(avatar, 360);
            CHECK(LLCoros::pending.empty());
            region.alive = true; avatar.self = true; tick(avatar, 400); tick(avatar, 460);
            CHECK(LLCoros::pending.empty());
            avatar.self = false; avatar.control = true; tick(avatar, 500); tick(avatar, 560);
            CHECK(LLCoros::pending.empty());
            avatar.control = false; avatar.appearance = 1; tick(avatar, 600); tick(avatar, 660);
            CHECK(LLCoros::pending.empty());
        }
        reset();
        {
            LLViewerRegion region;
            std::vector<LLVOAvatar> avatars(86);
            for (auto& avatar : avatars) { avatar.region = &region; avatar.mSimAttachments = {{42, 4}}; tick(avatar, 0); }
            for (auto& avatar : avatars) tick(avatar, 30);
            CHECK(LLCoros::pending.size() == 1); LLCoros::run(); CHECK(HTTP::calls == 1);
            LLFrameTimer::now = 149; region.requestAttachmentRecovery(); CHECK(LLCoros::pending.empty());
            LLFrameTimer::now = 150; region.requestAttachmentRecovery(); LLCoros::run(); CHECK(HTTP::calls == 2);
            LLFrameTimer::now = 1000; region.requestAttachmentRecovery(); CHECK(LLCoros::pending.empty());
        }
        reset();
        {
            LLViewerRegion first(1), neighbor(2);
            first.requestAttachmentRecovery(); neighbor.requestAttachmentRecovery();
            CHECK(LLCoros::pending.size() == 1); LLCoros::run();
            LLFrameTimer::now = 60; neighbor.requestAttachmentRecovery(); LLCoros::run(); CHECK(HTTP::calls == 2);
        }
        reset();
        {
            LLViewerRegion region;
            gAgent.mode = IL_MODE_360; region.requestAttachmentRecovery(); CHECK(LLCoros::pending.empty());
            gAgent.mode = IL_MODE_DEFAULT; region.mInterestListMode = IL_MODE_360;
            region.requestAttachmentRecovery(); CHECK(LLCoros::pending.empty());
            region.mInterestListMode = IL_MODE_DEFAULT; region.requestAttachmentRecovery();
            region.resetInterestList(); CHECK(HTTP::cancels == 1 && region.manual_requests == 1);
            LLCoros::run(); CHECK(HTTP::calls == 0); // Cancelled queued automatic request cannot dispatch.
            LLFrameTimer::now = 119; region.requestAttachmentRecovery(); CHECK(LLCoros::pending.empty());
            LLFrameTimer::now = 120; region.requestAttachmentRecovery(); LLCoros::run(); CHECK(HTTP::calls == 1);
        }
        reset();
        {
            LLViewerRegion region;
            HTTP::success = false; region.requestAttachmentRecovery(); LLCoros::run();
            CHECK(!region.mImpl->mAttachmentRecovery.inFlight && region.mImpl->mAttachmentRecovery.attempts == 1);
            LLFrameTimer::now = 120; HTTP::throws = true; region.requestAttachmentRecovery(); LLCoros::run();
            CHECK(!region.mImpl->mAttachmentRecovery.inFlight && region.mImpl->mAttachmentRecovery.attempts == 2);
        }
        reset();
        {
            LLViewerRegion region;
            HTTP::stopping = true; region.requestAttachmentRecovery();
            bool stopped = false;
            try { LLCoros::run(); } catch (const LLCoros::Stop&) { stopped = true; }
            CHECK(stopped && !region.mImpl->mAttachmentRecovery.inFlight && !region.mImpl->mAttachmentRecoveryAdapter);
            HTTP::stopping = false;
        }
        reset();
        {
            LLViewerRegion region;
            LLCoros::throws = true; region.requestAttachmentRecovery();
            CHECK(!region.mImpl->mAttachmentRecovery.inFlight && region.mImpl->mAttachmentRecovery.attempts == 1);
            LLCoros::throws = false; region.requestAttachmentRecovery(); CHECK(LLCoros::pending.empty());
        }
        reset();
        {
            LLViewerRegion region;
            region.requestAttachmentRecovery();
            HTTP::suspension = [&] { gDisconnected = true; region.alive = false; };
            LLCoros::run();
            CHECK(!region.mImpl->mAttachmentRecovery.inFlight && !region.mImpl->mAttachmentRecoveryAdapter);
        }
        reset();
        {
            auto region = std::make_unique<LLViewerRegion>();
            region->requestAttachmentRecovery();
            HTTP::suspension = [&]
            {
                region->cancelAttachmentRecovery();
                region->mImpl->mSeedCapabilityEpoch = std::make_shared<const bool>(false);
                region->mImpl->mCapabilities["Seed"] = "seed-B";
                LLFrameTimer::now = 120;
                region->requestAttachmentRecovery();
            };
            LLCoros::run();
            CHECK(HTTP::calls == 2 && !region->mImpl->mAttachmentRecovery.inFlight);
            CHECK(region->mImpl->mAttachmentRecovery.attempts == 2); // Seed churn doesn't replenish budget.
        }
        reset();
        {
            auto region = std::make_unique<LLViewerRegion>();
            region->requestAttachmentRecovery();
            HTTP::suspension = [&]
            {
                region.reset();
                region = std::make_unique<LLViewerRegion>(); // Same handle, new lifetime.
            };
            LLCoros::run();
            CHECK(HTTP::calls == 1 && region->mImpl->mAttachmentRecovery.attempts == 0);
        }
        reset();
        {
            LLViewerRegion region;
            region.requestAttachmentRecovery();
            region.cancelAttachmentRecovery(); region.mImpl->mCapabilities["InterestList"] = "interest-B";
            LLCoros::run(); CHECK(HTTP::calls == 0);
            LLFrameTimer::now = 120; region.requestAttachmentRecovery();
            HTTP::suspension = [&] { region.cancelAttachmentRecovery(); gDisconnected = true; };
            LLCoros::run(); CHECK(!region.mImpl->mAttachmentRecovery.inFlight && HTTP::calls == 1);
        }
        reset();
        {
            LLViewerRegion region;
            LLVOAvatar avatar; avatar.region = &region; avatar.mSimAttachments = {{10, 1}};
            tick(avatar, 0);
            avatar.mSimAttachments = {{11, 1}}; tick(avatar, 25); tick(avatar, 50);
            CHECK(LLCoros::pending.empty());
            // Identical repeated appearances do not extend the witness grace.
            avatar.mSimAttachments = {{11, 1}}; tick(avatar, 55);
            CHECK(LLCoros::pending.size() == 1); LLCoros::run();
        }
        reset();
        {
            LLViewerRegion region(2);
            LLVOAvatar avatar; avatar.region = &region; avatar.mSimAttachments = {{10, 1}};
            tick(avatar, 0); tick(avatar, 20);
            region.handle = 3; LLWorld::getInstance()->regions.erase(2); LLWorld::getInstance()->regions[3] = &region;
            tick(avatar, 30); tick(avatar, 55); CHECK(LLCoros::pending.empty());
            tick(avatar, 60); CHECK(LLCoros::pending.size() == 1); LLCoros::run();
        }
        reset();
        {
            LLViewerRegion region;
            LLVOAvatar avatar; avatar.region = &region; avatar.mSimAttachments = {{10, 1}};
            gObjectList.present[10] = true;
            tick(avatar, 0); // Prime cached-control static before allocation accounting.
            allocations = 0; observe_allocations = true;
            for (int i=1; i<1000; ++i) tick(avatar, i*5);
            observe_allocations = false; CHECK(allocations == 0 && LLCoros::pending.empty());
        }
        std::cout << "PPD-837 actual-source recovery: " << checks << " checks passed\n";
    }
    catch (const std::exception& error)
    { observe_allocations = false; std::cerr << error.what() << '\n'; return 1; }
}
