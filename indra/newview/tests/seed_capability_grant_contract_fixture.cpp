// Issue 28 / PPD-689. Execute actual region request/setter bodies with real LLSD.
// HTTP suspension, region lifetime and service effects are controlled boundaries.
#include "llsd.h"
#include "lluuid.h"
#include "lluri.h"
#include "llstring.h"
#include "llstl.h"
#include <boost/algorithm/string.hpp>
#include <boost/bind/bind.hpp>
#include <boost/signals2.hpp>
#include <boost/unordered_map.hpp>
#include <algorithm>
#include <cstdlib>
#include <deque>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// Isolate controlled viewer boundaries from similarly named llcommon symbols.
namespace SeedCapabilityContract
{
// @CAPABILITY_MAP@
struct Effects
{
    unsigned warnings = 0, polls_created = 0, polls_destroyed = 0;
    unsigned untrusted_sets = 0, feature_requests = 0, permissions = 0, interests = 0;
    std::vector<std::string> requests;
} effects;
struct TestLog
{
    explicit TestLog(bool warning = false) { effects.warnings += warning; }
    template<class T> TestLog& operator<<(const T&) { return *this; }
};
#undef LL_PROFILE_ZONE_SCOPED
#undef LL_DEBUGS
#undef LL_INFOS
#undef LL_WARNS
#undef LL_WARNS_ONCE
#undef LL_ENDL
#define LL_PROFILE_ZONE_SCOPED
#define LL_DEBUGS(...) TestLog()
#define LL_INFOS(...) TestLog()
#define LL_WARNS(...) TestLog(true)
#define LL_WARNS_ONCE(...) TestLog(true)
#define LL_ENDL '\n'

static unsigned checks, failures;
void check(bool value, const char* message)
{
    ++checks;
    if (!value) { ++failures; std::cerr << "FAIL: " << message << '\n'; }
}
constexpr S32 STATE_WORLD_INIT = 3;
struct LLStartUp
{
    static inline S32 state = STATE_WORLD_INIT;
    static S32 getStartupState() { return state; }
};
class LLApp { public: static inline bool exiting = false; static bool isExiting() { return exiting; } };
static bool gDisconnected = false;
struct LLHost
{
    std::string untrusted;
    void setUntrustedSimulatorCap(const std::string& value)
    { untrusted = value; ++effects.untrusted_sets; }
};
struct LLEventPoll
{
    static inline std::function<void()> on_construct;
    static inline std::set<LLEventPoll*> live;
    std::string url;
    LLEventPoll(std::string value, const LLHost&) : url(std::move(value))
    {
        live.insert(this); ++effects.polls_created;
        auto hook = std::exchange(on_construct, {});
        if (hook) hook();
    }
    ~LLEventPoll() { live.erase(this); ++effects.polls_destroyed; }
};
struct LLViewerRegion;
struct LLWorld
{
    static inline LLWorld* current = nullptr;
    std::map<U64, LLViewerRegion*> regions;
    static LLWorld* getInstance() { return current; }
    static bool instanceExists() { return current != nullptr; }
    LLViewerRegion* getRegionFromHandle(U64 handle)
    {
        auto found = regions.find(handle);
        return found == regions.end() ? nullptr : found->second;
    }
};
void featureLaunch();
struct LLCoros
{
    static inline std::deque<std::function<void()>> pending;
    static LLCoros& instance() { static LLCoros coros; return coros; }
    template<class F> std::string launch(const std::string& name, F callback)
    {
        if (name == "LLViewerRegionImpl::requestSimulatorFeatureCoro") featureLaunch();
        else pending.emplace_back(std::move(callback));
        return name;
    }
    static void checkStop() {}
};
struct LLViewerRegionImpl
{
    LLUUID mRegionID = LLUUID::generateNewID();
    CapabilityMap mCapabilities, mSecondCapabilitiesTracker; // Latter supports historical source only.
    LLHost mHost;
    LLEventPoll* mEventPoll = nullptr;
    std::string mEventQueueURL, mUntrustedSimulatorURL;
    U64 mEventQueueGeneration = 0;
    std::shared_ptr<const bool> mSeedCapabilityEpoch = std::make_shared<const bool>(false);
    U64 mSeedCapabilityRequestSequence = 0, mSeedCapabilityAcceptedSequence = 0;
    S32 mSeedCapAttempts = 0, mSeedCapMaxAttempts = 30, mHttpResponderID = 0;
    ~LLViewerRegionImpl() { delete mEventPoll; }
    // The simulator grant is controlled independently of the outgoing name list.
    static void buildCapabilityNames(LLSD& names)
    {
        for (const char* name : {"ViewerAsset", "SimulatorFeatures", "EventQueueGet", "UntrustedSimulatorMessage"})
            names.append(name);
    }
    static LLViewerRegion* getSeedCapabilityRegion(U64, const std::shared_ptr<const bool>&,
                                                  const std::string&, U64);
    static bool validSeedCapabilityGrant(const LLSD&);
    static bool applySeedCapabilityGrant(U64, const LLSD&, const std::shared_ptr<const bool>&,
                                         const std::string&, U64);
    static void requestBaseCapabilitiesCoro(U64);
    static void requestBaseCapabilitiesCompleteCoro(U64);
    static void requestSimulatorFeatureCoro(std::string, U64) {}
};
struct Agent { S32 getInterestListMode() const { return 1; } } gAgent;
struct LLFloaterPermsDefault { static void sendInitialPerms() { ++effects.permissions; } };
struct LLViewerRegion
{
    using url_mapping_t = boost::unordered_multimap<std::string, std::string>;
    enum { CAPABILITIES_STATE_INIT, CAPABILITIES_STATE_RECEIVED, CAPABILITIES_STATE_ERROR };
    std::unique_ptr<LLViewerRegionImpl> mImpl = std::make_unique<LLViewerRegionImpl>();
    url_mapping_t mCapURLMappings;
    std::string mViewerAssetUrl;
    S32 mCapabilitiesState = CAPABILITIES_STATE_INIT;
    U64 handle = 42;
    // @CAPABILITY_SIGNAL_DECLARATIONS@
    // @READINESS_SIGNAL_DECLARATION@
    static inline std::function<void()> on_features;
    LLViewerRegionImpl* getRegionImplNC() { return mImpl.get(); }
    const U64& getHandle() const { return handle; }
    const LLUUID& getRegionID() const { return mImpl->mRegionID; }
    const LLHost& getHost() const { return mImpl->mHost; }
    std::string getName() const { return "fixture"; }
    std::string getViewerAssetUrl() const { return mViewerAssetUrl; }
    bool getReleaseNotesRequested() const { return false; }
    void showReleaseNotes() {}
    void setInterestListMode(S32) { ++effects.interests; }
    void requestSimulatorFeatures();
    void cancelAttachmentRecovery() {} // Separate PPD-837 fixture executes the actual owner.
    void setSeedCapability(const std::string&);
    void setCapability(const std::string&, const std::string&);
    void setCapabilityDebug(const std::string&, const std::string&);
    std::string getCapabilityDebug(std::string_view) const;
    std::string getCapability(std::string_view) const;
    static bool isSpecialCapabilityName(std::string_view);
    bool isCapabilityAvailable(std::string_view) const;
    bool capabilitiesReceived() const;
    bool capabilitiesError() const;
    void setCapabilitiesError();
    void setCapabilitiesReceived(bool);
    boost::signals2::connection setCapabilitiesReceivedCallback(const caps_received_signal_t::slot_type&);
};
void featureLaunch()
{
    ++effects.feature_requests;
    auto hook = std::exchange(LLViewerRegion::on_features, {});
    if (hook) hook();
}
static void newRegionEntry(LLViewerRegion&) {}
namespace LLCore
{
struct HttpRequest
{
    using policy_t = int; using ptr_t = std::shared_ptr<HttpRequest>;
    static constexpr policy_t DEFAULT_POLICY_ID = 0;
};
struct HttpStatus
{
    bool okay = true;
    bool operator!() const { return !okay; }
    explicit operator bool() const { return okay; }
};
}
struct Response { LLSD result; std::function<void()> during_http; };
static std::deque<Response> responses;
namespace LLCoreHttpUtil
{
struct HttpCoroutineAdapter
{
    using ptr_t = std::shared_ptr<HttpCoroutineAdapter>;
    HttpCoroutineAdapter(const char*, LLCore::HttpRequest::policy_t) {}
    static LLCore::HttpStatus getStatusFromLLSD(const LLSD& value)
    { return {!value.has("okay") || value["okay"].asBoolean()}; }
    LLSD postAndSuspend(LLCore::HttpRequest::ptr_t, const std::string& url, const LLSD&)
    {
        if (responses.empty()) throw std::runtime_error("unexpected HTTP request");
        effects.requests.push_back(url);
        auto response = std::move(responses.front()); responses.pop_front();
        if (response.during_http) response.during_http();
        return response.result;
    }
};
}

std::string get_base_cap_url(std::string);

// @PRODUCTION_BODIES@

namespace
{
LLSD grant(std::initializer_list<std::pair<const char*, const char*>> entries)
{
    LLSD value = LLSD::emptyMap();
    for (const auto& [name, url] : entries) value[name] = url;
    value["http_result"]["okay"] = true;
    return value;
}
void runNext()
{
    if (LLCoros::pending.empty()) throw std::runtime_error("missing queued coroutine");
    auto next = std::move(LLCoros::pending.front()); LLCoros::pending.pop_front(); next();
}
struct Environment
{
    std::optional<std::string> previous;
    Environment()
    {
        if (const char* value = std::getenv("VIEWERASSET")) previous = value;
        unsetenv("VIEWERASSET");
    }
    ~Environment()
    { if (previous) setenv("VIEWERASSET", previous->c_str(), 1); else unsetenv("VIEWERASSET"); }
};
struct Fixture
{
    Environment environment;
    LLWorld world;
    std::unique_ptr<LLViewerRegion> region = std::make_unique<LLViewerRegion>();
    unsigned ready = 0;
    Fixture()
    {
        effects = {}; responses.clear(); LLCoros::pending.clear();
        LLStartUp::state = STATE_WORLD_INIT; LLApp::exiting = gDisconnected = false;
        LLWorld::current = &world; world.regions[42] = region.get();
        region->mCapabilitiesReceivedSignal.connect([this](const LLUUID&, LLViewerRegion*) { ++ready; });
        region->setSeedCapability("https://fixture.invalid/cap/seed-A");
    }
    ~Fixture()
    {
        LLEventPoll::on_construct = {}; LLViewerRegion::on_features = {};
        LLCoros::pending.clear(); responses.clear(); LLWorld::current = nullptr;
        region.reset(); check(LLEventPoll::live.empty(), "event polls retired at fixture teardown");
    }
    void initial(const LLSD& response)
    { responses.push_back({response, {}}); runNext(); }
    void duplicate(const LLSD& response, std::function<void()> during = {})
    {
        region->setSeedCapability(region->getCapability("Seed"));
        responses.push_back({response, std::move(during)}); runNext();
    }
    void coherent(const std::string& expected)
    {
        check(region->getCapability("ViewerAsset") == expected, "ordinary ViewerAsset map is current");
        check(region->getViewerAssetUrl() == expected, "cached ViewerAsset agrees with ordinary map");
    }
};

void contents_and_sizes()
{
    Fixture f;
    f.initial(grant({{"ViewerAsset", "asset-old"}, {"Existing", "first"}}));
    f.duplicate(grant({{"ViewerAsset", "asset-equal"}, {"Existing", "changed"}}));
    f.coherent("asset-equal");
    check(f.region->getCapability("Existing") == "changed", "equal-size URL update is applied");
    f.duplicate(grant({{"ViewerAsset", "asset-key"}, {"Added", "second"}}));
    f.coherent("asset-key");
    check(f.region->getCapability("Added") == "second", "equal-size new key is added");
    check(f.region->getCapability("Existing") == "changed", "same-seed omission retains old key");
    f.duplicate(grant({{"ViewerAsset", "asset-smaller"}}));
    f.coherent("asset-smaller");
    check(f.region->getCapability("Added") == "second", "smaller grant supplements rather than revokes");
    f.duplicate(grant({{"ViewerAsset", "asset-larger"}, {"One", "1"}, {"Two", "2"},
                       {"Three", "3"}, {"Four", "4"}, {"Five", "5"}}));
    f.coherent("asset-larger");
    check(f.region->getCapability("Existing") == "changed", "larger grant retains omitted keys");
    check(f.region->getCapability("Five") == "5", "larger grant adds every present key");
    check(f.ready == 1 && effects.permissions == 1 && effects.interests == 1,
          "duplicate grants do not repeat readiness effects");
}

void services_and_override()
{
    Fixture f;
    setenv("VIEWERASSET", "asset-override", 1);
    const auto initial = grant({{"ViewerAsset", "server-asset"}, {"SimulatorFeatures", "features-1"},
                               {"EventQueueGet", "event-1"}, {"UntrustedSimulatorMessage", "message-1"}});
    f.initial(initial); f.coherent("asset-override");
    const auto initial_untrusted_sets = effects.untrusted_sets;
    check(effects.polls_created == 1 && initial_untrusted_sets >= 1 && effects.feature_requests == 1,
          "initial grant routes special services");
    f.region->setSeedCapability(f.region->getCapability("Seed"));
    const auto before = effects.warnings;
    responses.push_back({initial, {}}); runNext();
    check(effects.warnings == before, "unchanged grant has no false filtered-map mismatch");
    check(effects.polls_created == 1 && effects.untrusted_sets == initial_untrusted_sets && effects.feature_requests == 1,
          "unchanged services do not restart");
    f.duplicate(grant({{"ViewerAsset", "server-asset-2"}, {"SimulatorFeatures", "features-2"},
                       {"EventQueueGet", "event-2"}, {"UntrustedSimulatorMessage", "message-2"}}));
    f.coherent("asset-override");
    check(f.region->getCapability("SimulatorFeatures") == "features-2", "SimulatorFeatures remains ordinary and current");
    check(f.region->mImpl->mEventPoll && f.region->mImpl->mEventPoll->url == "event-2",
          "changed event queue is attached");
    check(f.region->getHost().untrusted == "message-2", "changed untrusted endpoint reaches host");
    check(effects.untrusted_sets == initial_untrusted_sets + 1, "changed untrusted service dispatches once");
    check(effects.polls_created == 2 && effects.polls_destroyed == 1 && effects.feature_requests == 2,
          "changed services dispatch once");
    f.duplicate(grant({{"One", "1"}, {"Two", "2"}, {"Three", "3"}, {"Four", "4"}, {"Five", "5"}}));
    f.coherent("asset-override");
    check(f.region->getCapability("SimulatorFeatures") == "features-2", "larger grant cannot drop SimulatorFeatures");
    check(effects.feature_requests == 2 && effects.polls_created == 2, "omitted service endpoints remain active");
}

void uri_grants_preserve_services()
{
    Fixture f;
    auto response = grant({{"ViewerAsset", "https://fixture.invalid/assets"},
                           {"SimulatorFeatures", "https://fixture.invalid/features"},
                           {"EventQueueGet", "https://fixture.invalid/events"},
                           {"UntrustedSimulatorMessage", "https://fixture.invalid/messages"}});
    const auto text_response = response;
    for (const char* name : {"ViewerAsset", "SimulatorFeatures", "EventQueueGet", "UntrustedSimulatorMessage"})
    {
        response[name] = LLURI(response[name].asString());
    }
    f.initial(response);
    f.coherent("https://fixture.invalid/assets");
    check(f.ready == 1 && effects.feature_requests == 1 && effects.polls_created == 1,
          "URI-valued initial grant starts services and publishes readiness");
    check(f.region->getCapability("SimulatorFeatures") == "https://fixture.invalid/features",
          "URI-valued SimulatorFeatures remains in the ordinary map");
    check(f.region->getHost().untrusted == "https://fixture.invalid/messages",
          "URI-valued untrusted capability reaches its service");
    const auto untrusted_sets = effects.untrusted_sets;
    f.duplicate(text_response);
    f.duplicate(response);
    f.coherent("https://fixture.invalid/assets");
    check(effects.feature_requests == 1 && effects.polls_created == 1 &&
              effects.untrusted_sets == untrusted_sets && f.ready == 1,
          "equivalent URI and string grants do not restart services or readiness");
    response["ViewerAsset"] = LLURI("https://fixture.invalid/new-assets");
    response["EventQueueGet"] = LLURI("https://fixture.invalid/new-events");
    f.duplicate(response);
    f.coherent("https://fixture.invalid/new-assets");
    check(f.region->mImpl->mEventPoll &&
              f.region->mImpl->mEventPoll->url == "https://fixture.invalid/new-events" &&
              effects.polls_created == 2 && effects.polls_destroyed == 1,
          "changed URI service endpoint replaces its previous poll once");
}

void uri_grants_preserve_asset_override()
{
    Fixture f;
    auto response = grant({{"ViewerAsset", "https://fixture.invalid/server-assets"}});
    response["ViewerAsset"] = LLURI(response["ViewerAsset"].asString());
    setenv("VIEWERASSET", "https://fixture.invalid/override", 1);
    f.initial(response);
    f.coherent("https://fixture.invalid/override");
    response["ViewerAsset"] = LLURI("https://fixture.invalid/changed-assets");
    f.duplicate(response);
    f.coherent("https://fixture.invalid/override");
    unsetenv("VIEWERASSET");
    f.duplicate(response);
    f.coherent("https://fixture.invalid/changed-assets");
    check(f.ready == 1, "URI normalization and override changes retain one-shot readiness");
}

void new_seed_and_stale_response()
{
    Fixture f;
    f.initial(grant({{"ViewerAsset", "asset-A"}, {"OldOnly", "old"}}));
    f.duplicate(grant({{"ViewerAsset", "stale-A"}, {"StaleOnly", "stale"}}), [&]
    { f.region->setSeedCapability("https://fixture.invalid/cap/seed-B"); });
    f.coherent("");
    check(!f.region->capabilitiesReceived(), "new seed clears readiness while HTTP is pending");
    check(f.region->getCapability("OldOnly").empty() && f.region->getCapability("StaleOnly").empty(),
          "new seed rejects old grant and removes old ordinary keys");
    responses.push_back({grant({{"ViewerAsset", "asset-B"}}), {}}); runNext();
    f.coherent("asset-B");
    check(f.region->capabilitiesReceived(), "replacement seed's own grant becomes ready");
}

void replacement_region()
{
    Fixture f;
    f.initial(grant({{"ViewerAsset", "asset-A"}}));
    f.duplicate(grant({{"ViewerAsset", "stale-region"}}), [&]
    {
        auto replacement = std::make_unique<LLViewerRegion>();
        f.region = std::move(replacement); f.world.regions[42] = f.region.get();
        f.region->setSeedCapability("https://fixture.invalid/cap/seed-A");
    });
    f.coherent("");
    check(!f.region->capabilitiesReceived(), "same-handle new region cannot accept old region's response");
    responses.push_back({grant({{"ViewerAsset", "replacement-own"}}), {}}); runNext();
    f.coherent("replacement-own");
}

void overlapping_responses()
{
    Fixture f;
    f.initial(grant({{"ViewerAsset", "asset-initial"}}));
    f.duplicate(grant({{"ViewerAsset", "older"}}), [&]
    { f.duplicate(grant({{"ViewerAsset", "newer"}})); });
    f.coherent("newer");
    check(f.ready == 1 && effects.permissions == 1, "out-of-order duplicate requests preserve readiness once");
}

void initial_overlaps_duplicate()
{
    Fixture f;
    responses.push_back({grant({{"ViewerAsset", "older-initial"}}), [&]
    { f.duplicate(grant({{"ViewerAsset", "newer-duplicate"}})); }});
    runNext();
    f.coherent("newer-duplicate");
    check(f.ready == 1 && effects.permissions == 1 && effects.interests == 1,
          "first successful duplicate grants readiness once before older primary returns");
}

void stale_primary_seed()
{
    Fixture f;
    responses.push_back({grant({{"ViewerAsset", "stale-initial"}, {"OldOnly", "old"}}), [&]
    { f.region->setSeedCapability("https://fixture.invalid/cap/seed-B"); }});
    runNext();
    f.coherent("");
    check(!f.region->capabilitiesReceived() && f.ready == 0,
          "stale primary cannot make replacement seed ready");
    check(f.region->getCapability("OldOnly").empty(), "stale primary cannot add ordinary keys");
    responses.push_back({grant({{"ViewerAsset", "new-initial"}}), {}}); runNext();
    f.coherent("new-initial");
    check(f.ready == 1, "new seed primary becomes ready once");
}

void stale_primary_region()
{
    Fixture f;
    responses.push_back({grant({{"ViewerAsset", "stale-initial-region"}}), [&]
    {
        f.region = std::make_unique<LLViewerRegion>(); f.world.regions[42] = f.region.get();
        f.region->setSeedCapability("https://fixture.invalid/cap/seed-A");
    }});
    responses.push_back({grant({{"ViewerAsset", "own-initial"}}), {}});
    runNext();
    check(responses.size() == 1 && effects.requests.size() == 1,
          "stale primary cannot retry against the replacement region");
    f.coherent("");
    check(!f.region->capabilitiesReceived(), "old primary cannot make same-handle replacement ready");
    if (responses.empty()) return; // Historical retry may consume the replacement response.
    runNext();
    f.coherent("own-initial");
}

void viewerasset_normalization()
{
    Fixture f;
    setenv("VIEWERASSET", "override-one", 1);
    const auto response = grant({{"ViewerAsset", "server-unchanged"}});
    f.initial(response); f.coherent("override-one");
    setenv("VIEWERASSET", "override-two", 1);
    f.duplicate(response); f.coherent("override-two");
    unsetenv("VIEWERASSET");
    f.duplicate(response); f.coherent("server-unchanged");
    setenv("VIEWERASSET", "", 1);
    f.duplicate(response); f.coherent("");
    check(f.ready == 1 && effects.permissions == 1, "override normalization does not repeat readiness");
}

void new_seed_resets_services()
{
    Fixture f;
    const auto response = grant({{"ViewerAsset", "asset"}, {"SimulatorFeatures", "features"},
                                 {"EventQueueGet", "events"}, {"UntrustedSimulatorMessage", "messages"}});
    f.initial(response);
    f.region->setSeedCapability("https://fixture.invalid/cap/seed-B");
    f.coherent("");
    check(!f.region->capabilitiesReceived() && f.region->getCapability("SimulatorFeatures").empty(),
          "replacement Seed clears readiness and ordinary service capability");
    check(f.region->mImpl->mEventPoll == nullptr && f.region->getHost().untrusted.empty(),
          "replacement Seed retires old event poll and untrusted endpoint");
    responses.push_back({response, {}}); runNext(); f.coherent("asset");
    check(effects.polls_created == 2 && effects.feature_requests == 2,
          "replacement Seed reinstalls even unchanged service URLs");
}

void pending_later_request()
{
#if HAS_GRANT_HELPER
    Fixture f;
    f.initial(grant({{"ViewerAsset", "initial"}}));
    auto* impl = f.region->mImpl.get();
    const auto epoch = impl->mSeedCapabilityEpoch;
    const auto seed = f.region->getCapability("Seed");
    const U64 older = ++impl->mSeedCapabilityRequestSequence;
    ++impl->mSeedCapabilityRequestSequence; // Later request exists but has no accepted response.
    auto older_grant = grant({{"ViewerAsset", "older-while-later-pending"}}); older_grant.erase("http_result");
    check(LLViewerRegionImpl::applySeedCapabilityGrant(42, older_grant, epoch, seed, older),
          "later pending request does not discard a valid older response");
    f.coherent("older-while-later-pending");
#else
    std::cout << "Historical source has no common grant helper; direct helper ordering case unavailable\n";
#endif
}

void failed_and_removed_context()
{
    for (unsigned state = 0; state < 4; ++state)
    {
        Fixture f; f.initial(grant({{"ViewerAsset", "initial"}}));
        auto response = grant({{"ViewerAsset", "bad"}});
        if (state == 0) response["http_result"]["okay"] = false;
        f.duplicate(response, [&]
        {
            if (state == 1) LLWorld::current = nullptr;
            if (state == 2) f.world.regions.erase(42);
            if (state == 3) LLApp::exiting = true;
        });
        check(f.region->getCapability("ViewerAsset") == "initial", "failed/unowned response cannot change map");
        check(f.region->getViewerAssetUrl() == "initial", "failed/unowned response cannot change asset cache");
    }
}

void response_validation_and_retry()
{
    Fixture f;
    auto error = grant({{"ViewerAsset", "must-not-apply"}}); error["error"] = "synthetic error";
    auto failed = grant({{"ViewerAsset", "must-not-apply"}}); failed["http_result"]["okay"] = false;
    responses.push_back({LLSD::emptyArray(), {}});
    responses.push_back({error, {}});
    responses.push_back({failed, {}});
    responses.push_back({grant({{"ViewerAsset", "retried-success"}}), {}}); runNext();
    f.coherent("retried-success");
    check(f.region->mImpl->mSeedCapAttempts == 3 && effects.requests.size() == 4,
          "primary retries malformed, explicit-error and HTTP-failed responses");
    check(f.ready == 1 && effects.permissions == 1, "only successful primary response publishes readiness");
    f.duplicate(error); f.coherent("retried-success");
    f.duplicate(LLSD::emptyArray()); f.coherent("retried-success");
    check(f.region->getCapability("http_result").empty() && f.region->getCapability("error").empty(),
          "transport metadata and response errors cannot become active capabilities");
}

std::vector<LLSD> malformed_values()
{
    return {LLSD(), LLSD::emptyMap(), LLSD::emptyArray(), LLSD(42), LLSD(true), LLSD(1.5),
            LLSD(LLUUID::generateNewID()), LLSD(LLDate(1.0)), LLSD(LLSD::Binary{1, 2})};
}

void mixed_primary_values_keep_valid_entries()
{
    for (const auto& value : malformed_values())
    {
        Fixture f;
        auto mixed = grant({{"AWorking", "valid-ordinary"}, {"ViewerAsset", "valid-asset"}});
        mixed["EventQueueGet"] = value;
        f.initial(mixed);
        f.coherent("valid-asset");
        check(f.region->mImpl->mSeedCapAttempts == 0 && effects.requests.size() == 1,
              "mixed primary accepts usable URLs without retrying its non-URL entry");
        check(f.region->getCapability("AWorking") == "valid-ordinary" && effects.polls_created == 0,
              "mixed primary installs valid endpoints and skips the non-URL service");
        check(f.ready == 1 && effects.permissions == 1 && effects.interests == 1,
              "mixed primary publishes readiness once after valid endpoints are installed");
    }
}

void invalid_only_primary_values_retry()
{
    for (const auto& value : malformed_values())
    {
        Fixture f;
        auto malformed = grant({{"Seed", "untrusted-response-seed"}});
        malformed["EventQueueGet"] = value;
        malformed["ViewerAsset"] = value;
        responses.push_back({malformed, {}});
        responses.push_back({grant({{"ViewerAsset", "valid-after-malformed"}}), {}});
        runNext();
        f.coherent("valid-after-malformed");
        check(f.region->mImpl->mSeedCapAttempts == 1 && effects.requests.size() == 2,
              "primary retries an invalid-only response; incoming Seed cannot make it usable");
        check(f.region->getCapability("Seed") == "https://fixture.invalid/cap/seed-A" && effects.polls_created == 0,
              "invalid-only primary cannot change Seed or start a service");
        check(f.ready == 1 && effects.permissions == 1 && effects.interests == 1,
              "only usable retried primary publishes readiness");
    }
}

void mixed_duplicate_values_preserve_invalid_entries()
{
    for (const char* invalid_name : {"ViewerAsset", "SimulatorFeatures", "EventQueueGet", "UntrustedSimulatorMessage"})
    {
        for (const auto& value : malformed_values())
        {
            Fixture f;
            f.initial(grant({{"AWorking", "working"}, {"ViewerAsset", "working-asset"},
                             {"EventQueueGet", "working-poll"}, {"SimulatorFeatures", "working-features"},
                             {"UntrustedSimulatorMessage", "working-message"}}));
            auto* const initial_poll = f.region->mImpl->mEventPoll;
            const unsigned untrusted_sets = effects.untrusted_sets;
            auto mixed = grant({{"AWorking", "changed-ordinary"}});
            mixed[invalid_name] = value;
            const bool invalid_asset = std::string(invalid_name) == "ViewerAsset";
            if (!invalid_asset) mixed["ViewerAsset"] = "changed-asset";
#if HAS_GRANT_HELPER
            const auto accepted = f.region->mImpl->mSeedCapabilityAcceptedSequence;
#endif
            f.duplicate(mixed);
            f.coherent(invalid_asset ? "working-asset" : "changed-asset");
            check(f.region->getCapability("AWorking") == "changed-ordinary",
                  "mixed duplicate applies a valid changed ordinary endpoint");
            check(f.region->getCapability("SimulatorFeatures") == "working-features" && effects.feature_requests == 1,
                  "invalid or omitted SimulatorFeatures preserves its working endpoint without a request");
            check(f.region->mImpl->mEventPoll == initial_poll && effects.polls_created == 1 && effects.polls_destroyed == 0,
                  "invalid or omitted EventQueueGet preserves its working poll");
            check(f.region->getHost().untrusted == "working-message" && effects.untrusted_sets == untrusted_sets,
                  "invalid or omitted untrusted capability preserves its working endpoint");
#if HAS_GRANT_HELPER
            check(f.region->mImpl->mSeedCapabilityAcceptedSequence > accepted,
                  "accepted mixed response advances order for its usable entries");
#endif
            check(f.ready == 1 && effects.permissions == 1 && effects.interests == 1,
                  "mixed duplicates do not repeat readiness effects");
        }
    }
}

void invalid_only_duplicate_preserves_grant_and_order()
{
    Fixture f;
    f.initial(grant({{"ViewerAsset", "working-asset"}, {"EventQueueGet", "working-poll"},
                     {"SimulatorFeatures", "working-features"}, {"UntrustedSimulatorMessage", "working-message"}}));
    const auto* initial_poll = f.region->mImpl->mEventPoll;
    const auto untrusted_sets = effects.untrusted_sets;
    for (const auto& value : malformed_values())
    {
        auto malformed = grant({{"Seed", "untrusted-response-seed"}});
        for (const char* name : {"ViewerAsset", "SimulatorFeatures", "EventQueueGet", "UntrustedSimulatorMessage"})
            malformed[name] = value;
#if HAS_GRANT_HELPER
        const auto accepted = f.region->mImpl->mSeedCapabilityAcceptedSequence;
#endif
        f.duplicate(malformed);
        f.coherent("working-asset");
        check(f.region->getCapability("SimulatorFeatures") == "working-features" && effects.feature_requests == 1,
              "invalid-only duplicate retains working SimulatorFeatures");
        check(f.region->mImpl->mEventPoll == initial_poll && effects.polls_created == 1 && effects.polls_destroyed == 0,
              "invalid-only duplicate retains its working event poll");
        check(f.region->getHost().untrusted == "working-message" && effects.untrusted_sets == untrusted_sets,
              "invalid-only duplicate retains its working untrusted endpoint");
#if HAS_GRANT_HELPER
        check(f.region->mImpl->mSeedCapabilityAcceptedSequence == accepted,
              "invalid-only duplicate cannot advance accepted response order");
#endif
    }
    check(f.ready == 1 && effects.permissions == 1 && effects.interests == 1,
          "invalid-only duplicates cannot repeat readiness effects");
}

void newer_invalid_only_response_does_not_supersede_valid()
{
    Fixture f;
    f.initial(grant({{"ViewerAsset", "initial"}, {"EventQueueGet", "working-poll"}}));
    f.duplicate(grant({{"ViewerAsset", "older-valid"}}), [&]
    {
        auto malformed = grant({});
        malformed["ViewerAsset"] = LLSD::emptyMap();
        malformed["EventQueueGet"] = LLSD::emptyArray();
        f.duplicate(malformed);
    });
    f.coherent("older-valid");
    check(effects.polls_created == 1 && effects.polls_destroyed == 0,
          "newer invalid-only response neither supersedes valid response nor retires poll");
}

void newer_mixed_response_supersedes_older_valid()
{
    Fixture f;
    f.initial(grant({{"ViewerAsset", "initial"}, {"EventQueueGet", "working-poll"}}));
    f.duplicate(grant({{"ViewerAsset", "older-valid"}, {"OlderOnly", "must-not-apply"}}), [&]
    {
        auto mixed = grant({{"ViewerAsset", "newer-valid"}});
        mixed["EventQueueGet"] = LLSD::emptyMap();
        f.duplicate(mixed);
    });
    f.coherent("newer-valid");
    check(f.region->getCapability("OlderOnly").empty(), "older response cannot supplement after newer mixed response is accepted");
    check(effects.polls_created == 1 && effects.polls_destroyed == 0,
          "accepted newer mixed response still preserves its invalid service entry");
}

void empty_response_preserves_readiness_semantics()
{
    Fixture f;
    f.initial(grant({}));
    check(f.region->capabilitiesReceived() && f.ready == 1 && effects.permissions == 1 && effects.interests == 1,
          "a genuinely empty map retains initial readiness semantics");
    check(f.region->mImpl->mSeedCapAttempts == 0 && effects.requests.size() == 1,
          "empty map is distinct from a nonempty invalid-only response");
    f.duplicate(grant({}));
    check(f.ready == 1 && effects.permissions == 1 && effects.interests == 1,
          "empty repeated map does not publish readiness again");
}

void explicit_empty_strings_keep_setter_semantics()
{
    Fixture f;
    f.initial(grant({{"ViewerAsset", "asset"}, {"SimulatorFeatures", "features"},
                     {"EventQueueGet", "events"}, {"UntrustedSimulatorMessage", "messages"}}));
    f.duplicate(grant({{"ViewerAsset", ""}, {"SimulatorFeatures", ""},
                       {"EventQueueGet", ""}, {"UntrustedSimulatorMessage", ""}}));
    f.coherent("");
    check(!f.region->mImpl->mEventPoll && effects.polls_created == 1 && effects.polls_destroyed == 1,
          "explicit empty EventQueueGet still retires its prior poll");
    check(f.region->getCapability("SimulatorFeatures").empty() && effects.feature_requests == 1,
          "explicit empty SimulatorFeatures remains stored without a new GET");
    check(f.region->getHost().untrusted.empty(), "explicit empty untrusted endpoint still clears the host");
    check(f.ready == 1 && effects.permissions == 1, "empty endpoint update does not repeat readiness");
}

void event_constructor_reseed()
{
    Fixture f; f.initial(grant({{"ViewerAsset", "initial"}}));
    LLEventPoll::on_construct = [&]
    { f.region->setSeedCapability("https://fixture.invalid/cap/seed-B"); };
    f.duplicate(grant({{"EventQueueGet", "event-old"}, {"ViewerAsset", "after-old-event"}}));
    check(f.region->mImpl->mEventPoll == nullptr, "reseed during poll creation cannot attach obsolete poll");
    f.coherent("");
    responses.push_back({grant({{"ViewerAsset", "new"}, {"EventQueueGet", "event-new"}}), {}}); runNext();
    f.coherent("new");
    check(f.region->mImpl->mEventPoll && f.region->mImpl->mEventPoll->url == "event-new", "new owner attaches own poll");
}

void event_constructor_region_destruction()
{
    Fixture f; f.initial(grant({{"ViewerAsset", "initial"}}));
    LLEventPoll::on_construct = [&]
    { f.world.regions.erase(42); f.region.reset(); };
    f.duplicate(grant({{"EventQueueGet", "event-dead"}, {"ViewerAsset", "after-dead-event"}}));
    check(!f.region, "event constructor destroyed region at cooperative boundary");
    check(LLEventPoll::live.empty(), "poll created for destroyed region is retired");
}

void event_constructor_newer_endpoint()
{
    Fixture f; f.initial(grant({{"ViewerAsset", "initial"}}));
    LLEventPoll::on_construct = [&]
    { f.duplicate(grant({{"EventQueueGet", "event-newer"}, {"ViewerAsset", "asset-newer"}})); };
    f.duplicate(grant({{"EventQueueGet", "event-older"}, {"ViewerAsset", "asset-older"}}));
    f.coherent("asset-newer");
    check(f.region->mImpl->mEventPoll && f.region->mImpl->mEventPoll->url == "event-newer",
          "newer endpoint accepted during poll creation keeps its poll");
    check(LLEventPoll::live.size() == 1, "superseded in-flight poll is retired");
}

void feature_launch_reseed()
{
    Fixture f;
    LLViewerRegion::on_features = [&]
    { f.region->setSeedCapability("https://fixture.invalid/cap/seed-B"); };
    f.initial(grant({{"SimulatorFeatures", "feature-old"}, {"ViewerAsset", "after-old-feature"}}));
    f.coherent("");
    check(!f.region->capabilitiesReceived() && f.ready == 0,
          "feature dispatch yield cannot publish obsolete initial grant");
    responses.push_back({grant({{"ViewerAsset", "feature-owner-new"}}), {}}); runNext();
    f.coherent("feature-owner-new");
    check(effects.feature_requests == 1, "actual feature request launcher dispatched once");
}

void feature_launch_region_destruction()
{
    Fixture f;
    LLViewerRegion::on_features = [&]
    { f.world.regions.erase(42); f.region.reset(); };
    f.initial(grant({{"SimulatorFeatures", "feature-dead"}, {"ViewerAsset", "after-dead-feature"}}));
    check(!f.region, "actual feature request launch can destroy its region");
    check(effects.permissions == 0 && effects.interests == 0,
          "destroyed feature owner cannot publish readiness effects");
}

void readiness_callback_reseed()
{
    Fixture f;
    f.region->mCapabilitiesReceivedSignal.connect([&](const LLUUID&, LLViewerRegion*)
    { f.region->setSeedCapability("https://fixture.invalid/cap/seed-B"); });
    f.initial(grant({{"ViewerAsset", "before-ready-callback"}}));
    f.coherent("");
    check(!f.region->capabilitiesReceived(), "readiness callback may replace its Seed");
    check(effects.permissions == 0 && effects.interests == 0,
          "obsolete readiness callback cannot send follow-up effects");
    responses.push_back({grant({{"ViewerAsset", "after-ready-callback"}}), {}}); runNext();
    f.coherent("after-ready-callback");
    check(effects.permissions == 1 && effects.interests == 1,
          "replacement Seed publishes its readiness effects once");
}

void readiness_callback_region_destruction()
{
    Fixture f;
    f.region->mCapabilitiesReceivedSignal.connect([&](const LLUUID&, LLViewerRegion*)
    { f.world.regions.erase(42); f.region.reset(); });
    f.initial(grant({{"ViewerAsset", "before-ready-destruction"}}));
    check(!f.region, "actual readiness signal may destroy its region");
    check(effects.permissions == 0 && effects.interests == 0,
          "destroyed readiness owner cannot send follow-up effects");
}

void readiness_slots_stop_after_reseed()
{
    Fixture f;
    unsigned later_calls = 0;
    std::vector<unsigned> order;
    f.region->mCapabilitiesReceivedSignal.disconnect_all_slots();
    f.region->setCapabilitiesReceivedCallback([&](const LLUUID&, LLViewerRegion* region)
    {
        order.push_back(1);
        region->setSeedCapability("https://fixture.invalid/cap/seed-B");
    });
    f.region->setCapabilitiesReceivedCallback([&](const LLUUID&, LLViewerRegion* region)
    {
        // A normal consumer trusts the signal's owner and reads its current caps.
        ++later_calls;
        order.push_back(2);
        check(region->getViewerAssetUrl() == "before-slot-reseed",
              "later slot cannot consume capabilities from a replacement Seed");
    });
    f.initial(grant({{"ViewerAsset", "before-slot-reseed"}}));
    check(later_calls == 0 && order == std::vector<unsigned>{1},
          "readiness emission stops before the next slot after Seed replacement");
    check(!f.region->capabilitiesReceived() && effects.permissions == 0 && effects.interests == 0,
          "reseeded readiness emission cannot publish obsolete follow-up effects");
    responses.push_back({grant({{"ViewerAsset", "after-slot-reseed"}}), {}}); runNext();
    f.coherent("after-slot-reseed");
    check(later_calls == 0, "interrupted slots do not leak into replacement Seed emission");
}

void readiness_slots_stop_after_destruction()
{
    Fixture f;
    unsigned later_calls = 0;
    f.region->mCapabilitiesReceivedSignal.disconnect_all_slots();
    f.region->setCapabilitiesReceivedCallback([&](const LLUUID&, LLViewerRegion*)
    { f.world.regions.erase(42); f.region.reset(); });
    f.region->setCapabilitiesReceivedCallback([&](const LLUUID&, LLViewerRegion* region)
    {
        ++later_calls;
        // Historical candidate 0d342 dispatches this stale pointer: ASan red.
        check(region->getViewerAssetUrl() == "before-slot-destruction",
              "later slot can dereference only a live readiness owner");
    });
    f.initial(grant({{"ViewerAsset", "before-slot-destruction"}}));
    check(!f.region && later_calls == 0,
          "readiness emission stops before the next slot after owner destruction");
    check(effects.permissions == 0 && effects.interests == 0,
          "destroyed readiness emission cannot publish follow-up effects");
}

void readiness_slots_stop_after_region_replacement()
{
    Fixture f;
    unsigned later_calls = 0;
    f.region->mCapabilitiesReceivedSignal.disconnect_all_slots();
    f.region->setCapabilitiesReceivedCallback([&](const LLUUID&, LLViewerRegion*)
    {
        f.region = std::make_unique<LLViewerRegion>();
        f.world.regions[42] = f.region.get();
        f.region->setSeedCapability("https://fixture.invalid/cap/seed-A");
    });
    f.region->setCapabilitiesReceivedCallback([&](const LLUUID&, LLViewerRegion*) { ++later_calls; });
    f.initial(grant({{"ViewerAsset", "old-owner"}}));
    check(later_calls == 0 && !f.region->capabilitiesReceived(),
          "same-handle same-Seed replacement invalidates the old emission between slots");
    check(effects.permissions == 0 && effects.interests == 0,
          "replacement owner does not inherit obsolete readiness effects");
    responses.push_back({grant({{"ViewerAsset", "replacement-owner"}}), {}}); runNext();
    f.coherent("replacement-owner");
    check(effects.permissions == 1 && effects.interests == 1, "replacement owner publishes its own readiness once");
}

void readiness_expired_and_disconnected_slots()
{
    Fixture f;
    unsigned inactive_calls = 0, active_calls = 0;
    f.region->mCapabilitiesReceivedSignal.disconnect_all_slots();
    auto tracked = std::make_shared<bool>(true);
    LLViewerRegion::caps_received_signal_t::slot_type slot(
        [&](const LLUUID&, LLViewerRegion*) { ++inactive_calls; });
    slot.track_foreign(std::weak_ptr<bool>(tracked));
    f.region->setCapabilitiesReceivedCallback(slot);
    tracked.reset();
    auto disconnected = f.region->setCapabilitiesReceivedCallback(
        [&](const LLUUID&, LLViewerRegion*) { ++inactive_calls; });
    disconnected.disconnect();
    f.region->setCapabilitiesReceivedCallback([&](const LLUUID&, LLViewerRegion*) { ++active_calls; });
    f.initial(grant({{"ViewerAsset", "tracked-slot-owner"}}));
    check(inactive_calls == 0 && active_calls == 1,
          "readiness combiner skips expired/disconnected slots and preserves following valid slot");
    check(effects.permissions == 1 && effects.interests == 1, "skipped slots preserve normal readiness follow-up");
}

void readiness_valid_slots_order_once()
{
    Fixture f;
    std::vector<unsigned> order;
    f.region->mCapabilitiesReceivedSignal.disconnect_all_slots();
    for (unsigned index = 1; index <= 3; ++index)
    {
        f.region->setCapabilitiesReceivedCallback([&, index](const LLUUID& id, LLViewerRegion* region)
        {
            check(region == f.region.get() && id == region->getRegionID(), "valid readiness slot receives its owner");
            check(region->getViewerAssetUrl() == "valid-slot-owner", "valid readiness slot can consume its capability");
            order.push_back(index);
        });
    }
    f.initial(grant({{"ViewerAsset", "valid-slot-owner"}}));
    check(order == std::vector<unsigned>({1, 2, 3}), "valid readiness slots preserve connection order");
    f.duplicate(grant({{"ViewerAsset", "duplicate-after-valid-slots"}}));
    check(order == std::vector<unsigned>({1, 2, 3}), "valid readiness slots dispatch only once");
    check(effects.permissions == 1 && effects.interests == 1, "valid readiness follow-up effects dispatch once");
    f.coherent("duplicate-after-valid-slots");
}
}
} // namespace SeedCapabilityContract

int main(int argc, char** argv)
{
    using namespace SeedCapabilityContract;
    const std::vector<std::pair<const char*, void(*)()>> cases{
        {"contents_and_sizes", contents_and_sizes}, {"services_and_override", services_and_override},
        {"uri_grants_preserve_services", uri_grants_preserve_services},
        {"uri_grants_preserve_asset_override", uri_grants_preserve_asset_override},
        {"new_seed_and_stale_response", new_seed_and_stale_response}, {"replacement_region", replacement_region},
        {"overlapping_responses", overlapping_responses}, {"pending_later_request", pending_later_request},
        {"initial_overlaps_duplicate", initial_overlaps_duplicate}, {"stale_primary_seed", stale_primary_seed},
        {"stale_primary_region", stale_primary_region},
        {"viewerasset_normalization", viewerasset_normalization}, {"new_seed_resets_services", new_seed_resets_services},
        {"failed_and_removed_context", failed_and_removed_context}, {"event_constructor_reseed", event_constructor_reseed},
        {"response_validation_and_retry", response_validation_and_retry},
        {"mixed_primary_values_keep_valid_entries", mixed_primary_values_keep_valid_entries},
        {"invalid_only_primary_values_retry", invalid_only_primary_values_retry},
        {"mixed_duplicate_values_preserve_invalid_entries", mixed_duplicate_values_preserve_invalid_entries},
        {"invalid_only_duplicate_preserves_grant_and_order", invalid_only_duplicate_preserves_grant_and_order},
        {"newer_invalid_only_response_does_not_supersede_valid", newer_invalid_only_response_does_not_supersede_valid},
        {"newer_mixed_response_supersedes_older_valid", newer_mixed_response_supersedes_older_valid},
        {"empty_response_preserves_readiness_semantics", empty_response_preserves_readiness_semantics},
        {"explicit_empty_strings_keep_setter_semantics", explicit_empty_strings_keep_setter_semantics},
        {"event_constructor_region_destruction", event_constructor_region_destruction},
        {"event_constructor_newer_endpoint", event_constructor_newer_endpoint},
        {"feature_launch_reseed", feature_launch_reseed}, {"feature_launch_region_destruction", feature_launch_region_destruction},
        {"readiness_callback_reseed", readiness_callback_reseed},
        {"readiness_callback_region_destruction", readiness_callback_region_destruction},
        {"readiness_slots_stop_after_reseed", readiness_slots_stop_after_reseed},
        {"readiness_slots_stop_after_destruction", readiness_slots_stop_after_destruction},
        {"readiness_slots_stop_after_region_replacement", readiness_slots_stop_after_region_replacement},
        {"readiness_expired_and_disconnected_slots", readiness_expired_and_disconnected_slots},
        {"readiness_valid_slots_order_once", readiness_valid_slots_order_once}};
    try
    {
        unsigned selected = 0;
        for (const auto& [name, run] : cases)
        {
            if (argc > 1 && std::string(argv[1]) != name) continue;
            ++selected; std::cout << "CASE " << name << '\n'; run();
        }
        if (!selected) throw std::runtime_error("unknown capability-grant case");
    }
    catch (const std::exception& error)
    { ++failures; std::cerr << "Fixture exception: " << error.what() << '\n'; }
    std::cout << checks << " capability-grant checks, " << failures << " failures\n";
    return failures ? 1 : 0;
}
