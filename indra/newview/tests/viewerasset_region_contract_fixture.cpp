// PPD-643. Run the production queue, coroutine and fan-out with Boost signals.
// The cooperative wait boundary, clock and HTTP result are fixture inputs.
#include <boost/bind/bind.hpp>
#include <boost/signals2.hpp>
#include <fmt/format.h>
#include <algorithm>
#include <array>
#include <deque>
#include <functional>
#include <iostream>
#include <list>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

using S32 = int;
using S64 = long long;
using F32 = float;
using F64Seconds = double;
struct F32Seconds
{
    float seconds;
    float value() const { return seconds; }
    operator float() const { return seconds; }
};
using U32Seconds = unsigned;
using boost::placeholders::_1;
constexpr float LL_ASSET_STORAGE_TIMEOUT = 300.f;
constexpr int LL_ERR_NOERR = 0, LL_ERR_NO_CAP = -1, LL_ERR_ASSET_REQUEST_FAILED = -2,
              LL_ERR_TCP_TIMEOUT = -3, LL_ERR_CIRCUIT_GONE = -4;
enum class LLExtStat { NONE, CACHE_CORRUPT, REQUEST_DROPPED };
constexpr int STATE_WORLD_INIT = 1;
enum class LLAppCoreHttp { AP_ASSET };
struct LLUUID
{
    int value{};
    bool operator==(const LLUUID&) const = default;
    bool isNull() const { return !value; }
    std::string asString() const { return std::to_string(value); }
    void generate() { value = 42; }
};
struct LLAssetType
{
    enum EType { SOUND };
    static const char* lookup(EType) { return "sound"; }
};
struct TestLog
{
    template<class T> TestLog& operator<<(const T&) { return *this; }
};
#define LL_PROFILE_ZONE_SCOPED
#define LL_DEBUGS(...) TestLog()
#define LL_INFOS_ONCE(...) TestLog()
#define LL_WARNS(...) TestLog()
#define LL_WARNS_ONCE(...) TestLog()
#define LL_ENDL 0

static double now;
struct LLTimer
{
    void setTimerExpirySec(F32Seconds seconds) { end = now + seconds.value(); }
    F32Seconds getRemainingTimeF32() const { return {float(std::max(0.0, end - now))}; }
    bool hasExpired() const { return now >= end; }
    double end{};
};
struct LLMessageSystem
{
    static F64Seconds getMessageTimeSeconds() { return now; }
};
struct LLXferManager {};
struct LLApp
{
    static inline bool exiting;
    static bool isExiting() { return exiting; }
};
struct LLStartUp
{
    static inline int state;
    static int getStartupState() { return state; }
};
struct LLCoros
{
    struct Stopping {};
};
struct LLSD
{
    using Boolean = bool;
    using Binary = std::vector<unsigned char>;
    bool timeout{};
    Binary raw;
    bool has(const char* key) const { return std::string(key) == "timeout" ? timeout : !raw.empty(); }
    bool isBinary() const { return !raw.empty(); }
    const LLSD& operator[](const char*) const { return *this; }
    const Binary& asBinary() const { return raw; }
};
LLSD LLSDMap(const char*, bool timeout) { return {timeout, {}}; }

struct LLViewerRegion
{
    LLViewerRegion(LLUUID region_id, std::string url, bool received = false)
        : id(region_id), ready(received), cap(std::move(url)) {}

    using Caps = boost::signals2::signal<void(const LLUUID&, LLViewerRegion*)>;
    LLUUID id;
    bool ready;
    std::string cap;
    Caps caps;

    bool capabilitiesReceived() const { return ready; }
    std::string getViewerAssetUrl() const { return cap; }
    boost::signals2::connection setCapabilitiesReceivedCallback(const Caps::slot_type& fn)
    {
        return caps.connect(fn);
    }
    void receive()
    {
        ready = true;
        caps(id, this);
        caps.disconnect_all_slots();
    }
};
struct LLAgent
{
    boost::signals2::signal<void()> changed;
    LLViewerRegion* region{};
    LLViewerRegion* getRegion() const { return region; }
    boost::signals2::connection addRegionChangedCallback(
        const boost::signals2::signal<void()>::slot_type& cb)
    {
        return changed.connect(cb);
    }
    void removeRegionChangedCallback(boost::signals2::connection cb) { cb.disconnect(); }
    void cross(LLViewerRegion* to)
    {
        region = to;
        changed();
    }
} gAgent;
struct LLWorld
{
    std::map<int, LLViewerRegion*> regions;
    static LLWorld& instance() { static LLWorld instance; return instance; }
    LLViewerRegion* getRegionFromID(LLUUID id) { return regions.at(id.value); }
};
class LLEventStream
{
public:
    LLEventStream(std::string name, bool) : mName(std::move(name)) { open.emplace(mName, this); }
    ~LLEventStream() { open.erase(mName); }
    const std::string& getName() const { return mName; }
    void post(const LLSD&) { posted = true; }
    bool posted{};
    static inline std::map<std::string, LLEventStream*> open;

private:
    std::string mName;
};
struct LLEventPumps
{
    static LLEventPumps& instance() { static LLEventPumps instance; return instance; }
    LLEventStream& obtain(const std::string& name) { return *LLEventStream::open.at(name); }
};
static std::deque<std::function<void()>> wait_steps;
static std::vector<float> budgets;
static bool settled_without_timeout;
namespace llcoro
{
LLSD suspendUntilEventOnWithTimeout(LLEventStream& wake, F32 timeout, const LLSD& timeout_result)
{
    budgets.push_back(timeout);
    const double until = now + timeout;
    if (!wait_steps.empty())
    {
        auto step = std::move(wait_steps.front());
        wait_steps.pop_front();
        step();
    }
    settled_without_timeout = wake.posted;
    if (wake.posted && now < until)
    {
        return {};
    }
    now = std::max(now, until);
    return timeout_result;
}
}
struct LLFileSystem
{
    enum Mode { WRITE };
    LLFileSystem(LLUUID, LLAssetType::EType, Mode) {}
    bool write(const unsigned char*, S32) { return true; }
    bool rename(LLUUID, LLAssetType::EType) { return true; }
};
struct LLAppViewer
{
    static LLAppViewer* instance() { static LLAppViewer app; return &app; }
    LLAppViewer& getAppCoreHttp() { return *this; }
    int getPolicy(LLAppCoreHttp) { return 7; }
};
namespace LLCore
{
struct HttpRequest { using ptr_t = std::shared_ptr<HttpRequest>; using policy_t = int; };
struct HttpOptions { using ptr_t = std::shared_ptr<HttpOptions>; };
struct HttpStatus { bool operator!() const { return false; } std::string toTerseString() const { return {}; } };
}
static std::vector<std::string> sent;
static std::function<void()> during_http;
static std::vector<int> policies;
namespace LLCoreHttpUtil
{
struct HttpCoroutineAdapter
{
    using ptr_t = std::shared_ptr<HttpCoroutineAdapter>;
    static constexpr const char* HTTP_RESULTS = "http", *HTTP_RESULTS_RAW = "raw";
    HttpCoroutineAdapter(const char*, int policy) { policies.push_back(policy); }
    static LLCore::HttpStatus getStatusFromLLSD(const LLSD&) { return {}; }
    LLSD getRawAndSuspend(LLCore::HttpRequest::ptr_t, const std::string& url, LLCore::HttpOptions::ptr_t)
    {
        sent.push_back(url);
        if (auto step = std::exchange(during_http, {})) step();
        return {false, {1, 2, 3}};
    }
};
}
struct LLCoprocedureManager
{
    using Job = std::function<void(LLCoreHttpUtil::HttpCoroutineAdapter::ptr_t&, const LLUUID&)>;
    std::deque<Job> jobs;
    bool closed{};
    static bool wasDeleted() { return false; }
    static LLCoprocedureManager& instance() { static LLCoprocedureManager instance; return instance; }
    static LLCoprocedureManager* getInstance() { return &instance(); }
    void initializePool(const std::string&) { closed = false; }
    void close(const std::string&) { closed = true; }
    LLUUID enqueueCoprocedure(const std::string&, const std::string&, Job job)
    {
        if (closed) return {};
        jobs.push_back(std::move(job));
        return {1};
    }
    void run()
    {
        auto job = std::move(jobs.front());
        jobs.pop_front();
        LLCoreHttpUtil::HttpCoroutineAdapter::ptr_t adapter;
        job(adapter, {});
    }
};
namespace LLViewerAssetStats
{
struct duration_t
{
    explicit duration_t(U32Seconds n) : ticks(n) {}
    unsigned value() const { return ticks; }
    duration_t& operator=(U32Seconds n) { ticks = n; return *this; }
    unsigned operator-(duration_t other) const { return ticks - other.ticks; }
    unsigned ticks;
};
}
namespace LLViewerAssetStatsFF
{
LLViewerAssetStats::duration_t get_timestamp() { return LLViewerAssetStats::duration_t(1); }
void record_enqueue(LLAssetType::EType, bool, bool) {}
void record_dequeue(LLAssetType::EType, bool, bool) {}
void record_response(LLAssetType::EType, bool, bool, unsigned, int) {}
}

using LLGetAssetCallback = std::function<void(const LLUUID&, LLAssetType::EType, void*, S32, LLExtStat)>;
struct LLAssetInfo {};
struct LLAssetRequest
{
    LLAssetRequest(LLUUID uuid, LLAssetType::EType type) : mType(type), mID(uuid) {}
    virtual ~LLAssetRequest() = default;
    LLUUID getUUID() const { return mID; }
    LLAssetType::EType getType() const { return mType; }
    LLAssetType::EType mType;
    LLUUID mID;
    F64Seconds mTime = now;
    int mBytesFetched{};
    bool mIsPriority{};
    void* mUserData{};
    LLGetAssetCallback mDownCallback;
    std::function<void(LLUUID, void*, S32, LLExtStat)> mUpCallback;
    std::function<void(LLAssetInfo*, void*, S32)> mInfoCallback;
};
static int sFailedDownloadCount;
void add(int& counter, int value) { counter += value; }
struct LLAssetStorage
{
    using request_list_t = std::list<LLAssetRequest*>;
    enum ERequestType { RT_DOWNLOAD, RT_UPLOAD, RT_LOCALUPLOAD, RT_COUNT };
    LLAssetStorage(LLMessageSystem*, LLXferManager*) {}
    virtual ~LLAssetStorage() { mShutDown = true; _cleanupRequests(true, LL_ERR_CIRCUIT_GONE); }
    request_list_t* getRequestList(ERequestType type)
    {
        return type == RT_DOWNLOAD ? &mPendingDownloads : &other[type - 1];
    }
    static const char* getRequestName(ERequestType) { return "download"; }
    bool mShutDown{};
    request_list_t mPendingDownloads;
    std::array<request_list_t, 2> other;
    void _cleanupRequests(bool, S32);
    static LLAssetRequest* findRequest(request_list_t*, LLAssetType::EType, const LLUUID&);
    bool deletePendingRequestImpl(request_list_t*, LLAssetType::EType, const LLUUID&);
    static void removeAndCallbackPendingDownloads(const LLUUID&, LLAssetType::EType,
                                                   const LLUUID&, LLAssetType::EType,
                                                   S32, LLExtStat, S32);
};
LLAssetStorage* gAssetStorage;
struct LLViewerAssetFlight;
struct LLViewerAssetStorage : LLAssetStorage
{
    LLViewerAssetStorage(LLMessageSystem*, LLXferManager*);
    ~LLViewerAssetStorage() override;
    void queueRequestHttp(const LLUUID&, LLAssetType::EType, LLGetAssetCallback, void*, bool, bool);
    struct RequestLifetime;
    static void assetRequestCoro(const std::shared_ptr<RequestLifetime>&,
                                 const std::weak_ptr<LLViewerAssetFlight>&, LLUUID, LLAssetType::EType);
    static std::string getAssetURL(const std::string&, const LLUUID&, LLAssetType::EType);
    std::shared_ptr<RequestLifetime> mRequestLifetime;
    S32 mCountRequests, mCountStarted, mCountCompleted, mCountSucceeded;
    S64 mTotalBytesFetched;
    static inline S32 sAssetCoroCount;
};
static const std::string VIEWER_ASSET_STORAGE_CORO_POOL = "AssetStorage";

// @PRODUCTION_BODIES@

static int checks, failures;
void check(bool ok, const char* what)
{
    ++checks;
    if (!ok)
    {
        ++failures;
        std::cerr << "FAIL: " << what << '\n';
    }
}

struct Fixture
{
    static constexpr LLUUID asset{99};
    LLViewerRegion a{{1}, "https://a.example.test"};
    LLViewerRegion b{{2}, "https://b.example.test", true};
    std::unique_ptr<LLViewerAssetStorage> storage;
    std::vector<int> results;
    std::vector<bool> priorities;
    LLCoprocedureManager& manager = LLCoprocedureManager::instance();

    Fixture()
    {
        now = 0;
        gAgent.region = nullptr;
        gAgent.changed.disconnect_all_slots();
        LLApp::exiting = false;
        LLStartUp::state = STATE_WORLD_INIT;
        LLWorld::instance().regions = {{1, &a}, {2, &b}};
        sent.clear();
        budgets.clear();
        wait_steps.clear();
        policies.clear();
        during_http = {};
        manager.jobs.clear();
        settled_without_timeout = false;
        storage = std::make_unique<LLViewerAssetStorage>(nullptr, nullptr);
        gAssetStorage = storage.get();
    }
    ~Fixture() { shutdown(); }
    void shutdown()
    {
        storage.reset();
        gAssetStorage = nullptr;
    }
    void queue(bool priority = false)
    {
        const bool duplicate = LLAssetStorage::findRequest(&storage->mPendingDownloads,
                                                            LLAssetType::SOUND, asset);
        storage->queueRequestHttp(asset, LLAssetType::SOUND,
            [&](const LLUUID& id, LLAssetType::EType type, void*, S32 result, LLExtStat)
            {
                check(id == asset && type == LLAssetType::SOUND, "completion keeps subscriber identity");
                results.push_back(result);
            }, nullptr, duplicate, priority);
        if (!storage->mPendingDownloads.empty())
        {
            priorities.push_back(storage->mPendingDownloads.back()->mIsPriority);
        }
    }
    void cancel()
    {
        storage->deletePendingRequestImpl(&storage->mPendingDownloads, LLAssetType::SOUND, asset);
    }
    void run()
    {
        if (!manager.jobs.empty()) manager.run();
    }
    void succeeded_in(const LLViewerRegion& region, const char* what)
    {
        const auto expected = region.cap + "/?sound_id=99";
        check(sent == std::vector<std::string>{expected}, what);
        check(policies == std::vector<int>{7}, "asset HTTP policy preserved");
    }
};

void crossing_and_late_capabilities()
{
    for (const bool late : {false, true})
    {
        Fixture f;
        gAgent.cross(&f.a);
        f.queue(true);
        f.queue();
        wait_steps.push_back([&] {
            now += 7;
            gAgent.cross(&f.b);
            if (late) f.a.receive();
        });
        check(f.manager.jobs.size() == 1, "duplicate subscribers share one request");
        f.run();
        f.succeeded_in(f.b, late ? "late A capability cannot select A after crossing" : "crossing wakes A's capability wait");
        check(f.results == std::vector<int>{0, 0}, "crossing fans out one success per subscriber");
        check(f.priorities == std::vector<bool>{true, false}, "individual request priorities preserved");
        check(f.a.caps.empty() && gAgent.changed.empty(), "successful wait releases both signal connections");
    }
}

void startup_and_ready_transitions()
{
    {
        Fixture f;
        f.queue();
        wait_steps.push_back([&] { gAgent.cross(&f.b); });
        f.run();
        f.succeeded_in(f.b, "first region arrival selects its URL");
        check(f.results == std::vector<int>{0}, "first region arrival completes once");
    }
    {
        Fixture f;
        gAgent.cross(&f.a);
        f.queue();
        wait_steps.push_back([&] { f.a.receive(); });
        f.run();
        f.succeeded_in(f.a, "ordinary capability receipt selects A");
        gAgent.cross(&f.b);
        f.queue();
        f.run();
        check(sent == std::vector<std::string>{f.a.cap + "/?sound_id=99", f.b.cap + "/?sound_id=99"},
              "ready B cannot reuse last request's A capability");
        check(budgets.size() == 1 && f.results == std::vector<int>{0, 0},
              "ready-region request completed without suspension");
    }
    {
        Fixture f;
        f.b.cap.clear();
        gAgent.cross(&f.b);
        f.queue();
        f.run();
        check(f.results == std::vector<int>{LL_ERR_NO_CAP} && sent.empty(),
              "empty capability on ready region fails once");
    }
    {
        Fixture f;
        LLStartUp::state = 0;
        f.queue();
        f.run();
        check(f.results == std::vector<int>{LL_ERR_NO_CAP} && budgets.empty(),
              "before world init missing region fails immediately");
    }
}

void shared_deadline()
{
    Fixture f;
    f.b.ready = false;
    f.queue();
    f.queue();
    wait_steps.push_back([&] { now = 100; gAgent.cross(&f.a); });
    wait_steps.push_back([&] { now = 220; gAgent.cross(&f.b); });
    wait_steps.push_back([&] { now = 280; gAgent.cross(&f.a); });
    f.run();
    check(budgets == std::vector<float>{300, 200, 80, 20}, "every wake consumes the original deadline");
    check(now == 300 && sent.empty(), "no HTTP after deadline");
    check(f.results == std::vector<int>{LL_ERR_NO_CAP, LL_ERR_NO_CAP}, "timeout settles both subscribers once");
    check(f.storage->mPendingDownloads.empty() && f.a.caps.empty() && f.b.caps.empty() && gAgent.changed.empty(),
          "timeout clears entries and both signal connections");
}

void interrupted_waits()
{
    for (const bool have_region : {false, true})
    {
        for (const bool stop_app : {false, true})
        {
            Fixture f;
            if (have_region) gAgent.cross(&f.a);
            f.queue();
            wait_steps.push_back([&] {
                if (stop_app)
                {
                    LLApp::exiting = true;
                    throw LLCoros::Stopping{};
                }
                f.shutdown();
            });
            try
            {
                f.run();
                check(!stop_app, "explicit storage teardown resumes safely");
            }
            catch (const LLCoros::Stopping&)
            {
                check(stop_app && f.a.caps.empty() && gAgent.changed.empty(),
                      "app stop unwinds temporary subscriptions before storage destruction");
                f.shutdown();
            }
            if (!stop_app)
            {
                check(settled_without_timeout, "storage teardown wakes suspended coroutine");
            }
            check(f.a.caps.empty() && gAgent.changed.empty(), "shutdown disconnects both temporary listeners");
            check(f.results == std::vector<int>{LL_ERR_CIRCUIT_GONE} && sent.empty(), "shutdown settles pending once");
        }
        {
            Fixture f;
            if (have_region) gAgent.cross(&f.a);
            f.queue();
            wait_steps.push_back([&] { f.cancel(); });
            f.run();
            check(settled_without_timeout && now == 0, "last subscriber cancellation wakes either wait promptly");
            check(f.a.caps.empty() && gAgent.changed.empty(), "cancellation releases listeners");
            check(f.results == std::vector<int>{LL_ERR_TCP_TIMEOUT} && sent.empty(), "cancelled flight cannot dispatch");
        }
    }
}

void coalesced_lifetime_and_replacements()
{
    {
        Fixture f;
        gAgent.cross(&f.a);
        f.queue();
        now = 100;
        f.queue();
        wait_steps.push_back([&] {
            now = 301;
            f.storage->_cleanupRequests(false, LL_ERR_TCP_TIMEOUT);
            gAgent.cross(&f.b);
        });
        f.run();
        f.succeeded_in(f.b, "expired primary does not invalidate a younger coalesced subscriber");
        check(f.results == std::vector<int>{LL_ERR_TCP_TIMEOUT, 0},
              "primary timeout and surviving subscriber each settle once");
    }
    {
        Fixture f;
        gAgent.cross(&f.b);
        f.queue();
        during_http = [&] {
            f.cancel();
            f.queue();
        };
        f.run();
        check(f.results == std::vector<int>{LL_ERR_TCP_TIMEOUT}, "an old HTTP result cannot settle the same UUID's successor");
        f.run();
        check(sent.size() == 2 && f.results == std::vector<int>{LL_ERR_TCP_TIMEOUT, 0},
              "replacement issues and completes exactly one new HTTP request");
    }
    {
        Fixture f;
        gAgent.cross(&f.b);
        f.queue();
        f.cancel();
        f.queue();
        f.run();
        check(sent.empty(), "a cancelled queued flight cannot issue HTTP for its successor");
        f.run();
        f.succeeded_in(f.b, "successor owns the only HTTP request");
    }
    {
        Fixture f;
        f.manager.closed = true;
        f.queue();
        check(f.results == std::vector<int>{LL_ERR_CIRCUIT_GONE} && f.storage->mPendingDownloads.empty(),
              "closed queue settles the pending group exactly once");
    }
    {
        Fixture f;
        gAgent.cross(&f.b);
        f.queue();
        f.shutdown();
        f.storage = std::make_unique<LLViewerAssetStorage>(nullptr, nullptr);
        gAssetStorage = f.storage.get();
        f.queue();
        f.run();
        check(sent.empty(), "old queued callback cannot target a replacement storage instance");
        f.run();
        f.succeeded_in(f.b, "replacement storage owns its request");
    }
}

int main()
{
    crossing_and_late_capabilities();
    startup_and_ready_transitions();
    shared_deadline();
    interrupted_waits();
    coalesced_lifetime_and_replacements();
    std::cout << checks << " ViewerAsset checks, " << failures << " failures\n";
    return failures ? 1 : 0;
}
