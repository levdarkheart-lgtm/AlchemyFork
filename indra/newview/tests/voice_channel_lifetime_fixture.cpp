// Actual channel/IM owner bodies. HTTP, scheduler, UI and voice-device boundaries
// are deterministic substitutes; no live viewer or network is started.
#include <cstdlib>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>
using U32 = unsigned;
struct LLUUID {
    int id = 0;
    LLUUID() = default;
    LLUUID(int value): id(value) {}
    auto operator<=>(const LLUUID&) const = default;
    static const LLUUID null;
};
const LLUUID LLUUID::null;
std::ostream& operator<<(std::ostream& out, LLUUID id) { return out << id.id; }
using uuid_vec_t = std::vector<LLUUID>;
struct LLSD {
    std::map<std::string, LLSD> values;
    std::string text;
    bool defined = false;
    LLSD() = default;
    LLSD(const char* value): text(value), defined(true) {}
    LLSD(const std::string& value): text(value), defined(true) {}
    LLSD(LLUUID value): text(std::to_string(value.id)), defined(true) {}
    LLSD& operator[](const std::string& key) { defined = true; return values[key]; }
    const LLSD& operator[](const std::string& key) const { static LLSD none; auto it = values.find(key); return it == values.end() ? none : it->second; }
    bool operator==(const LLSD&) const = default;
    bool isMap() const { return defined && text.empty(); }
    bool isDefined() const { return defined; }
    bool isUndefined() const { return !defined; }
    void erase(const std::string& key) { values.erase(key); }
    auto beginMap() const { return values.begin(); }
    auto endMap() const { return values.end(); }
    using map_const_iterator = std::map<std::string, LLSD>::const_iterator;
};
std::ostream& operator<<(std::ostream& out, const LLSD&) { return out << "LLSD"; }
std::ostringstream logs;
#define LL_DEBUGS(...) logs
#define LL_INFOS(...) logs
#define LL_WARNS(...) logs
#define LL_ENDL '\n'
int checks = 0, failures = 0;
void check(bool value, const std::string& label) { ++checks; if (!value) { ++failures; std::cerr << "FAIL " << label << '\n'; } }
bool in_coroutine = false;
void require_main(const char* effect) { check(!in_coroutine, std::string(effect) + " runs on main loop"); }
template<class T> struct LLHandle {
    std::weak_ptr<T*> target;
    T* get() const { auto live = target.lock(); return live ? *live : nullptr; }
};
template<class T> struct LLHandleProvider {
    std::shared_ptr<T*> target;
    LLHandle<T> getHandle() { if (!target) target = std::make_shared<T*>(static_cast<T*>(this)); return {target}; }
    ~LLHandleProvider() { if (target) *target = nullptr; }
};
struct LLVoiceChannel;
struct LLVoiceP2POutgoingCallInterface {};
struct LLVoiceVersionInfo { std::string internalVoiceServerType = "webrtc"; };
struct LLVoiceClient {
    struct Join { bool first, p2p; };
    std::vector<Join> joins;
    int spatial = 0, leaves = 0;
    bool enabled = true, p2p_interface = false;
    LLVoiceP2POutgoingCallInterface outgoing;
    static LLVoiceClient* getInstance() { static LLVoiceClient client; return &client; }
    static void removeObserver(LLVoiceChannel*) {}
    void setNonSpatialChannel(const LLSD&, bool first, bool p2p) { require_main("voice join"); joins.push_back({first, p2p}); }
    void activateSpatialChannel(bool) { require_main("spatial activation"); ++spatial; }
    void leaveNonSpatialChannel() { require_main("voice leave"); ++leaves; }
    bool voiceEnabled() const { return enabled; }
    LLVoiceVersionInfo getVersion() { return {}; }
    LLVoiceP2POutgoingCallInterface* getOutgoingCallInterface(const LLSD&) { return p2p_interface ? &outgoing : nullptr; }
};
int signal_disconnects = 0;
struct SignalConnection { void disconnect() { ++signal_disconnects; } };
struct LLVoiceChannel
#if HAS_HANDLE
    : LLHandleProvider<LLVoiceChannel>
#endif
{
    enum EState { STATE_NO_CHANNEL_INFO, STATE_ERROR, STATE_HUNG_UP, STATE_READY, STATE_CALL_STARTED, STATE_RINGING, STATE_CONNECTED };
    enum EDirection { INCOMING_CALL, OUTGOING_CALL };
    using voice_channel_map_t = std::map<LLUUID, LLVoiceChannel*>;
    static voice_channel_map_t sVoiceChannelMap;
    static LLVoiceChannel* sCurrentVoiceChannel;
    static LLVoiceChannel* sSuspendedVoiceChannel;
    static bool sSuspended;
    static std::function<void(const LLUUID&)> sCurrentVoiceChannelChangedSignal;
    LLUUID mSessionID;
    EState mState;
    std::string mSessionName;
    EDirection mCallDirection;
    bool mIgnoreNextSessionLeave, mCallEndedByAgent;
    LLSD mNotifyArgs, mChannelInfo;
    int infos = 0, deactivations = 0;
    LLVoiceChannel(const LLUUID&, const std::string&);
    virtual ~LLVoiceChannel();
    virtual void activate() { require_main("channel activation"); sCurrentVoiceChannel = this; mState = STATE_CALL_STARTED; }
    virtual void deactivate() { require_main("channel deactivation"); ++deactivations; mState = STATE_HUNG_UP; }
    virtual void setChannelInfo(const LLSD& info) { require_main("channel info"); mChannelInfo = info; ++infos; }
    virtual void requestChannelInfo() {}
    void setState(EState state) { mState = state; }
    EState getState() const { return mState; }
    bool callStarted() const { return mState >= STATE_CALL_STARTED; }
    bool isThisVoiceChannel(const LLSD& info) const { return info == mChannelInfo; }
    const LLSD& getNotifyArgs() const { return mNotifyArgs; }
    template<class T> SignalConnection setStateChangedCallback(T) { return {}; }
    static LLVoiceChannel* getChannelByID(const LLUUID&);
    void updateSessionID(const LLUUID&);
    static void suspend();
    static void resume();
};
LLVoiceChannel::voice_channel_map_t LLVoiceChannel::sVoiceChannelMap;
LLVoiceChannel* LLVoiceChannel::sCurrentVoiceChannel = nullptr;
LLVoiceChannel* LLVoiceChannel::sSuspendedVoiceChannel = nullptr;
bool LLVoiceChannel::sSuspended = false;
LLUUID last_signal;
std::function<void(const LLUUID&)> LLVoiceChannel::sCurrentVoiceChannelChangedSignal = [](const LLUUID& id) { last_signal = id; };
struct LLVoiceChannelGroup: LLVoiceChannel {
    bool mIsRetrying = false, mIsP2P;
    LLVoiceChannelGroup(const LLUUID& id, const std::string& name, bool p2p): LLVoiceChannel(id, name), mIsP2P(p2p) {}
    void activate() override;
    void setChannelInfo(const LLSD&) override;
    void requestChannelInfo() override;
#if HAS_HANDLE
    static void voiceCallCapCoro(std::string, LLUUID, LLHandle<LLVoiceChannel>);
#else
    void voiceCallCapCoro(std::string);
#endif
#if HAS_DISPATCH
    static void handleVoiceCallCapResult(const LLUUID&, LLHandle<LLVoiceChannel>, LLSD);
#endif
#if HAS_JOIN
    void joinNonSpatialChannel(const LLSD&);
#endif
};
struct LLVoiceChannelP2P: LLVoiceChannel {
    LLVoiceChannelP2P(const LLUUID& id, const std::string& name, LLUUID, LLVoiceP2POutgoingCallInterface*): LLVoiceChannel(id, name) {}
};
struct LLVoiceChannelProximal: LLVoiceChannel {
    LLVoiceChannelProximal(): LLVoiceChannel(LLUUID::null, "Nearby") {}
    static LLVoiceChannelProximal* getInstance() { static LLVoiceChannelProximal proximal; return &proximal; }
    void activate() override;
};
struct LLIMSpeakerMgr { LLIMSpeakerMgr(LLVoiceChannel*) {} void setVoiceChannel(LLVoiceChannel*) {} };
constexpr int IM_NOTHING_SPECIAL = 0, IM_SESSION_P2P_INVITE = 1;
struct LLIMModel {
    struct LLIMSession {
        enum SessionType { GROUP_SESSION, ADHOC_SESSION, P2P_SESSION };
        LLVoiceChannel* mVoiceChannel = nullptr;
        SignalConnection mVoiceChannelStateChangeConnection;
        bool mP2PAsAdhocCall = false;
        int mType = IM_NOTHING_SPECIAL;
        LLUUID mSessionID{30}, mOtherParticipantID{40};
        std::string mName = "call";
        SessionType mSessionType = P2P_SESSION;
        LLIMSpeakerMgr* mSpeakers = nullptr;
        uuid_vec_t mInitialTargetIDs;
        void initVoiceChannel(const LLSD&);
        void onVoiceChannelStateChanged(int, int, int) {}
        bool isOutgoingAdHoc() const { return true; }
        ~LLIMSession() { delete mVoiceChannel; delete mSpeakers; }
    };
    static LLIMModel* getInstance() { static LLIMModel model; return &model; }
    LLIMSession* findIMSession(LLUUID) { return nullptr; }
    static void addSpeakersToRecent(LLUUID) {}
};
struct LLRecentPeople { static LLRecentPeople& instance() { static LLRecentPeople recent; return recent; } void add(LLUUID) {} };
struct LLViewerRegion { std::string getCapability(const std::string&) { return "chat"; } } region;
struct Agent { LLViewerRegion* current = &region; LLViewerRegion* getRegion() { return current; } bool isInGroup(LLUUID) { return true; } } gAgent;
struct Settings { std::string getString(const std::string&) { return ""; } } gSavedSettings;
namespace boost {
using std::placeholders::_1; using std::placeholders::_2; using std::placeholders::_3;
template<class F, class... A> auto bind(F function, A... args) { return std::bind(function, args...); }
}
using boost::_1; using boost::_2; using boost::_3;
std::vector<std::function<void()>> coroutines;
struct LLCoros { static LLCoros& instance() { static LLCoros value; return value; } void launch(const char*, std::function<void()> callable) { coroutines.push_back(std::move(callable)); } };
namespace LL {
struct WorkQueue {
    using ptr_t = std::shared_ptr<WorkQueue>;
    static ptr_t available;
    bool closed = false;
    std::vector<std::function<void()>> pending;
    static ptr_t getInstance(const char*) { return available; }
    bool post(std::function<void()> work) { if (closed) return false; pending.push_back(std::move(work)); return true; }
};
WorkQueue::ptr_t WorkQueue::available;
}
constexpr int HTTP_FORBIDDEN = 403;
namespace LLCore {
struct HttpStatus { int status; explicit HttpStatus(int value): status(value) {} explicit operator bool() const { return status < 400; } bool operator==(const HttpStatus&) const = default; };
struct HttpRequest { using ptr_t = std::shared_ptr<HttpRequest>; using policy_t = int; static constexpr int DEFAULT_POLICY_ID = 0; };
}
LLSD http_reply, sent_request;
int http_status = 200;
std::function<void()> during_http;
namespace LLCoreHttpUtil {
struct HttpCoroutineAdapter {
    using ptr_t = std::shared_ptr<HttpCoroutineAdapter>;
    static constexpr const char* HTTP_RESULTS = "http";
    HttpCoroutineAdapter(const char*, int) {}
    LLSD postAndSuspend(LLCore::HttpRequest::ptr_t, const std::string&, const LLSD& body) { sent_request = body; if (during_http) during_http(); return http_reply; }
    static LLCore::HttpStatus getStatusFromLLSD(const LLSD&) { return LLCore::HttpStatus(http_status); }
};
}
std::vector<std::string> notices;
namespace LLNotificationsUtil { void add(const std::string& notice, const LLSD&) { require_main("notification"); notices.push_back(notice); } }
// @PRODUCTION_BODIES@
LLSD credentials() { LLSD info; info["channel"] = "test"; return info; }
void reset() {
    signal_disconnects = 0; in_coroutine = false; http_status = 200; http_reply = LLSD(); http_reply["voice_credentials"] = credentials();
    sent_request = LLSD(); during_http = {}; coroutines.clear(); notices.clear();
    LL::WorkQueue::available = std::make_shared<LL::WorkQueue>();
    LLVoiceClient::getInstance()->joins.clear(); gAgent.current = &region;
    LLVoiceChannel::sCurrentVoiceChannel = nullptr; LLVoiceChannel::sSuspendedVoiceChannel = nullptr; LLVoiceChannel::sSuspended = false;
}
void run_request() { auto requests = std::move(coroutines); coroutines.clear(); in_coroutine = true; for (auto& request: requests) request(); in_coroutine = false; }
void drain_main() { if (auto queue = LL::WorkQueue::available) { auto pending = std::move(queue->pending); queue->pending.clear(); for (auto& work: pending) work(); } }
int main(int argc, char** argv) {
    reset();
    std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "--null-suspend") {
        LLVoiceChannel::suspend(); check(last_signal == LLUUID::null && LLVoiceChannel::sSuspended, "null suspend signals nearby");
        LLVoiceChannel::resume(); check(LLVoiceChannel::sCurrentVoiceChannel == LLVoiceChannelProximal::getInstance(), "null suspended channel resumes nearby");
    } else if (mode == "--unregistered-update") {
        LLVoiceChannel orphan(LLUUID(1), "orphan"); LLVoiceChannel::sVoiceChannelMap.erase(LLUUID(1)); orphan.updateSessionID(LLUUID(2));
        check(LLVoiceChannel::getChannelByID(LLUUID(2)) == &orphan, "unregistered channel may change session id safely");
    } else if (mode == "--delete-during-http") {
        auto* channel = new LLVoiceChannelGroup(LLUUID(1), "deleted", false); channel->requestChannelInfo();
        during_http = [&] { delete channel; }; run_request(); drain_main(); check(notices.empty(), "deleted channel reply has no UI effects");
    } else {
        {
            LLVoiceChannel original(LLUUID(1), "original");
            { LLVoiceChannel duplicate(LLUUID(1), "duplicate"); }
            check(LLVoiceChannel::getChannelByID(LLUUID(1)) == &original, "destroying duplicate preserves registered owner");
            { LLVoiceChannel duplicate(LLUUID(1), "duplicate"); duplicate.updateSessionID(LLUUID(2));
              check(LLVoiceChannel::getChannelByID(LLUUID(1)) == &original, "moving duplicate preserves registered original");
              check(LLVoiceChannel::getChannelByID(LLUUID(2)) == &duplicate, "moving duplicate registers new session"); }
        }
        for (bool p2p: {false, true}) for (auto direction: {LLVoiceChannel::INCOMING_CALL, LLVoiceChannel::OUTGOING_CALL}) {
            reset(); LLVoiceChannelGroup channel(LLUUID(1), "group", p2p); channel.mCallDirection = direction;
            channel.mChannelInfo = credentials(); channel.mState = LLVoiceChannel::STATE_READY; channel.activate();
            check(LLVoiceClient::getInstance()->joins.size() == 1, "first join reaches voice once");
            channel.mIsRetrying = true; channel.setChannelInfo(credentials());
            const auto& joins = LLVoiceClient::getInstance()->joins;
            check(joins.size() == 2, "retry reaches voice once");
            if (joins.size() == 2) check(joins[0].first == joins[1].first && joins[1].first == (p2p && direction == LLVoiceChannel::OUTGOING_CALL) && joins[1].p2p == p2p,
                "group retry and outgoing P2P retain first-join flags");
        }
        for (int status: {200, HTTP_FORBIDDEN, 500}) {
            reset(); LLVoiceChannel channel(LLUUID(9), "target");
#if HAS_HANDLE
            http_status = status; in_coroutine = true; LLVoiceChannelGroup::voiceCallCapCoro("chat", LLUUID(9), channel.getHandle()); in_coroutine = false;
#else
            LLVoiceChannelGroup group(LLUUID(10), "target", false); http_status = status; group.requestChannelInfo(); run_request();
#endif
            check(notices.empty() && channel.infos == 0 && channel.deactivations == 0, "HTTP coroutine defers UI and voice effects");
            drain_main();
#if HAS_HANDLE
            if (status == 200) check(channel.infos == 1 && notices.empty(), "main loop applies successful credentials once");
            else check(channel.deactivations == 1 && notices == std::vector<std::string>{status == HTTP_FORBIDDEN ? "VoiceNotAllowed" : "VoiceCallGenericError"}, "main loop failure notifies and deactivates once");
#endif
        }
        for (bool no_queue: {false, true}) {
            reset(); LLVoiceChannelGroup channel(LLUUID(7), "late", false); channel.requestChannelInfo();
            during_http = [&] { channel.updateSessionID(LLUUID(8)); };
            if (no_queue) LL::WorkQueue::available.reset();
            run_request(); check(sent_request["session-id"].text == "7", "request copies original session identity");
            check(channel.mChannelInfo.isUndefined(), "channel untouched until main dispatch");
            drain_main(); check(channel.mChannelInfo.isDefined() != no_queue, "surviving changed-id channel receives reply only with queue");
        }
        reset(); {
            auto* channel = new LLVoiceChannelGroup(LLUUID(10), "delete-before-dispatch", false); channel->requestChannelInfo(); run_request(); delete channel; drain_main();
            check(notices.empty(), "destroyed-before-dispatch reply dropped");
        }
        reset(); LL::WorkQueue::available->closed = true; {
            LLVoiceChannelGroup channel(LLUUID(11), "closed-queue", false); channel.requestChannelInfo(); run_request(); drain_main();
            check(channel.mChannelInfo.isUndefined(), "closed queue drops reply");
        }
        for (bool started: {false, true}) for (bool supplied: {false, true}) {
            reset(); LLIMModel::LLIMSession session; session.mVoiceChannel = new LLVoiceChannel(LLUUID(30), "old");
            session.mVoiceChannel->mState = started ? LLVoiceChannel::STATE_CONNECTED : LLVoiceChannel::STATE_READY;
            session.mVoiceChannel->mChannelInfo = credentials(); auto* old = session.mVoiceChannel;
            LLSD info; if (supplied) info["new-channel"] = "different";
            session.initVoiceChannel(info);
            check(signal_disconnects == static_cast<int>(!started || supplied), "absent info preserves only started call");
            if (started && !supplied) check(session.mVoiceChannel == old && session.mVoiceChannel->mState == LLVoiceChannel::STATE_CONNECTED, "active P2P call identity/state retained");
            else check(session.mVoiceChannel != nullptr && session.mP2PAsAdhocCall, "new or changed channel remains supported");
        }
    }
    std::cout << "PPD784 " << checks << " checks, " << failures << " failures\n";
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
