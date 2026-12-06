// Actual production bodies stop at deterministic HTTP, WebRTC and observer boundaries.
// This does not open devices, run the viewer or make a network request.
#include <algorithm>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>
using F32 = float;
using S32 = int;
struct LLUUID {
    int id = 0;
    LLUUID() = default;
    LLUUID(int value): id(value) {}
    void setNull() { id = 0; }
    bool notNull() const { return id != 0; }
    bool operator==(const LLUUID&) const = default;
};
std::ostream& operator<<(std::ostream& out, const LLUUID& id) { return out << id.id; }
struct LLSD {
    std::map<std::string, LLSD> values;
    std::string text;
    LLSD() = default;
    LLSD(const char* value): text(value) {}
    LLSD(const std::string& value): text(value) {}
    LLSD(const LLUUID& value): text(std::to_string(value.id)) {}
    LLSD(int value): text(std::to_string(value)) {}
    LLSD(bool value): text(value ? "true" : "false") {}
    LLSD& operator[](const std::string& key) { return values[key]; }
    const LLSD& operator[](const std::string& key) const {
        static LLSD absent;
        auto found = values.find(key);
        return found == values.end() ? absent : found->second;
    }
    bool has(const std::string& key) const { return values.contains(key); }
    std::string asString() const { return text; }
    operator LLUUID() const { return LLUUID(text.empty() ? 0 : std::stoi(text)); }
    bool operator==(const char* value) const { return text == value; }
};
std::ostream& operator<<(std::ostream& out, const LLSD&) { return out << "LLSD"; }
std::ostringstream logs;
#define LL_DEBUGS(...) logs
#define LL_INFOS(...) logs
#define LL_WARNS(...) logs
#define LL_ENDL '\n'
#define LL_PROFILE_ZONE_SCOPED_CATEGORY_VOICE
#define LL_PROFILE_ZONE_NAMED_CATEGORY_VOICE(...)
constexpr float UPDATE_THROTTLE_SECONDS = 0.1f, MAX_RETRY_WAIT_SECONDS = 10.f, STATS_TIMER_DELAY = 5.f;
constexpr int INVALID_PARCEL_ID = -1, HTTP_CONFLICT = 409, HTTP_UNAUTHORIZED = 401;
constexpr const char* WEBRTC_VOICE_SERVER_TYPE = "webrtc";
float ll_frand() { return 0.25f; }
struct LLTimer { float getElapsedTimeF32() { return 0; } void reset() {} };
struct LLViewerRegion {
    LLUUID id{1};
    bool capabilities = true;
    std::string url = "provision";
    bool capabilitiesReceived() const { return capabilities; }
    LLUUID getRegionID() const { return id; }
    std::string getCapability(const std::string&) const { return url; }
};
LLViewerRegion region;
struct Agent { LLViewerRegion* current = &region; LLViewerRegion* getRegion() { return current; } } gAgent;
struct LLWorld {
    LLViewerRegion* current = &region;
    static LLWorld& instance() { static LLWorld world; return world; }
    LLViewerRegion* getRegionFromID(const LLUUID&) { return current; }
};
namespace LLCore {
struct HttpStatus {
    int value = 200;
    explicit operator bool() const { return value < 400; }
    int getType() const { return value; }
    std::string toString() const { return std::to_string(value); }
};
struct HttpRequest { using ptr_t = std::shared_ptr<HttpRequest>; static constexpr int DEFAULT_POLICY_ID = 0; };
struct HttpOptions { using ptr_t = std::shared_ptr<HttpOptions>; void setWantHeaders(bool) {} };
}
LLSD http_reply;
int http_status = 200, http_posts = 0;
std::function<void()> during_http;
namespace LLCoreHttpUtil {
struct HttpCoroutineAdapter {
    using ptr_t = std::shared_ptr<HttpCoroutineAdapter>;
    static constexpr const char* HTTP_RESULTS = "http";
    HttpCoroutineAdapter(const char*, int) {}
    static LLCore::HttpStatus getStatusFromLLSD(const LLSD&) { return {http_status}; }
    LLSD postAndSuspend(LLCore::HttpRequest::ptr_t, const std::string&, const LLSD&, LLCore::HttpOptions::ptr_t) {
        ++http_posts;
        if (during_http) during_http();
        return http_reply;
    }
};
}
std::vector<std::function<void()>> coroutines;
struct LLCoros {
    static LLCoros& instance() { static LLCoros coros; return coros; }
    static LLCoros* getInstance() { return &instance(); }
    void launch(const char*, std::function<void()> function) { coroutines.push_back(std::move(function)); }
};
namespace boost { template<class F, class... A> auto bind(F function, A... args) { return std::bind(function, args...); } }
struct LLVoiceClientStatusObserver { enum EStatusType { ERROR_UNKNOWN, ERROR_CHANNEL_FULL, ERROR_CHANNEL_LOCKED }; };
struct LLWebRTCVoiceClient {
    struct Session { std::string mChannelID; int removals = 0; void removeAllParticipants(const LLUUID&) { ++removals; } };
    std::shared_ptr<Session> mNextSession, mSession;
    std::vector<LLVoiceClientStatusObserver::EStatusType> notifications;
    static bool quitting;
    static LLWebRTCVoiceClient* getInstance() { static LLWebRTCVoiceClient client; return &client; }
    static bool isShuttingDown() { return quitting; }
    void notifyStatusObservers(LLVoiceClientStatusObserver::EStatusType status) { notifications.push_back(status); }
    void OnConnectionFailure(const std::string&, const LLUUID&, LLVoiceClientStatusObserver::EStatusType);
    void OnConnectionEstablished(const std::string&, const LLUUID&) {}
    void OnConnectionShutDown(const std::string&, const LLUUID&);
    void updatePosition() {}
    void sendPositionUpdate(bool) {}
};
bool LLWebRTCVoiceClient::quitting = false;
struct LLVoiceWebRTCStats {
    static LLVoiceWebRTCStats* getInstance() { static LLVoiceWebRTCStats stats; return &stats; }
    void provisionAttemptStart() {}
    void provisionAttemptEnd(bool) {}
};
struct Audio { void setReceiveVolume(float) {} void setMute(bool) {} };
struct Data { void unsetDataObserver(void*) {} };
struct Peer {
    int answers = 0, closed = 0, initialized = 0;
    bool initializeConnection(int) { ++initialized; return true; }
    void AnswerAvailable(const std::string&) { ++answers; }
    void shutdownConnection() { ++closed; }
    void gatherConnectionStats() {}
};
int getConnectionOptions() { return 0; }
enum VoiceState {
    VOICE_STATE_START_SESSION, VOICE_STATE_WAIT_FOR_SESSION_START, VOICE_STATE_REQUEST_CONNECTION,
    VOICE_STATE_CONNECTION_WAIT, VOICE_STATE_SESSION_ESTABLISHED, VOICE_STATE_WAIT_FOR_DATA_CHANNEL,
    VOICE_STATE_SESSION_UP, VOICE_STATE_SESSION_RETRY, VOICE_STATE_DISCONNECT, VOICE_STATE_WAIT_FOR_EXIT,
    VOICE_STATE_SESSION_EXIT, VOICE_STATE_WAIT_FOR_CLOSE, VOICE_STATE_CLOSED
};
struct LLVoiceWebRTCConnection: std::enable_shared_from_this<LLVoiceWebRTCConnection> {
    using connectionPtr_t = std::shared_ptr<LLVoiceWebRTCConnection>;
    bool mShutDown = false, mIceCompleted = false, mPrimary = false, mMuted = false;
    int mOutstandingRequests = 0, mRetryWaitPeriod = 0;
    float mRetryWaitSecs = 0.75f, mSpeakerVolume = 1.f;
    LLUUID mViewerSession, mRegionID{1};
    std::string mChannelID = "channel", mChannelSDP = "offer", mRemoteChannelSDP;
    LLVoiceClientStatusObserver::EStatusType mCurrentStatus = LLVoiceClientStatusObserver::ERROR_UNKNOWN;
    VoiceState mVoiceConnectionState = VOICE_STATE_START_SESSION;
    VoiceState& state = mVoiceConnectionState;
    Peer peer;
    Audio audio;
    Peer* mWebRTCPeerConnectionInterface = &peer;
    Audio* mWebRTCAudioInterface = &audio;
    Data* mWebRTCDataInterface = nullptr;
    virtual ~LLVoiceWebRTCConnection() = default;
    virtual void requestVoiceConnection() {}
    void setVoiceConnectionState(VoiceState next) { state = next; }
    VoiceState getVoiceConnectionState() const { return state; }
    void processIceUpdates() {}
    bool isSpatial() const { return true; }
    void resetConnectionStats() {}
    void sendJoin() {}
    static void requestVoiceConnectionCoro(connectionPtr_t connection) { connection->requestVoiceConnection(); }
    static void breakVoiceConnectionCoro(connectionPtr_t);
    void OnVoiceConnectionRequestSuccess(const LLSD&);
    bool connectionStateMachine();
};
struct LLVoiceWebRTCSpatialConnection: LLVoiceWebRTCConnection { int mParcelLocalID = -1; void requestVoiceConnection() override; };
struct LLVoiceWebRTCAdHocConnection: LLVoiceWebRTCConnection { std::string mCredentials = "credentials"; void requestVoiceConnection() override; };
// @PRODUCTION_BODIES@
int checks = 0, failures = 0;
void check(bool value, const std::string& label) { ++checks; if (!value) { ++failures; std::cerr << "FAIL " << label << '\n'; } }
LLSD answer() { LLSD result; result["viewer_session"] = 22; result["jsep"]["type"] = "answer"; result["jsep"]["sdp"] = "answer-sdp"; return result; }
void reset() {
    region.capabilities = true; region.url = "provision"; gAgent.current = &region; LLWorld::instance().current = &region;
    http_posts = 0; http_status = 200; http_reply = answer(); during_http = {}; coroutines.clear();
    LLWebRTCVoiceClient::quitting = false;
    auto* client = LLWebRTCVoiceClient::getInstance(); client->notifications.clear();
    client->mSession = std::make_shared<LLWebRTCVoiceClient::Session>(); client->mSession->mChannelID = "channel";
    client->mNextSession.reset();
}
int main(int argc, char**) {
    reset();
    if (argc > 1) {
        gAgent.current = nullptr;
        LLWebRTCVoiceClient::getInstance()->OnConnectionFailure("channel", LLUUID(1), LLVoiceClientStatusObserver::ERROR_UNKNOWN);
        check(LLWebRTCVoiceClient::getInstance()->notifications.empty(), "cleared region suppresses failure notification");
        LLWebRTCVoiceClient::getInstance()->OnConnectionShutDown("channel", LLUUID(1));
        check(LLWebRTCVoiceClient::getInstance()->mSession->removals == 1, "cleared region still removes shutdown participants");
    } else {
        for (bool adhoc: {false, true}) for (int status: {HTTP_CONFLICT, HTTP_UNAUTHORIZED, 500}) {
            reset();
            std::shared_ptr<LLVoiceWebRTCConnection> connection = adhoc
                ? std::static_pointer_cast<LLVoiceWebRTCConnection>(std::make_shared<LLVoiceWebRTCAdHocConnection>())
                : std::static_pointer_cast<LLVoiceWebRTCConnection>(std::make_shared<LLVoiceWebRTCSpatialConnection>());
            connection->state = VOICE_STATE_CONNECTION_WAIT; connection->mOutstandingRequests = 1; http_status = status;
            connection->requestVoiceConnection();
            check(connection->state == VOICE_STATE_SESSION_RETRY, "rejected provisioning enters retry");
            check(connection->mOutstandingRequests == 0, "rejected request retires accounting");
            const auto expected = status == HTTP_CONFLICT ? LLVoiceClientStatusObserver::ERROR_CHANNEL_FULL
                : status == HTTP_UNAUTHORIZED ? LLVoiceClientStatusObserver::ERROR_CHANNEL_LOCKED : LLVoiceClientStatusObserver::ERROR_UNKNOWN;
            check(connection->mCurrentStatus == expected, "failure status preserved");
            connection->connectionStateMachine();
            check(connection->state == VOICE_STATE_SESSION_RETRY && http_posts == 1, "no immediate provisioning restart");
            for (int tick = 0; tick < 200 && connection->state == VOICE_STATE_SESSION_RETRY; ++tick) connection->connectionStateMachine();
            check(connection->state == VOICE_STATE_DISCONNECT, "retry eventually disconnects");
            check(LLWebRTCVoiceClient::getInstance()->notifications == std::vector{expected}, "retry reports exact failure once");
            check(connection->mRetryWaitSecs > 0.75f && connection->mRetryWaitSecs <= MAX_RETRY_WAIT_SECONDS + 1.5f, "retry grows bounded wait");
            connection->connectionStateMachine();
            check(connection->state == VOICE_STATE_SESSION_EXIT && coroutines.empty(), "failed initial provisioning sends no logout");
        }
        for (int missing = 0; missing < 5; ++missing) {
            reset(); auto connection = std::make_shared<LLVoiceWebRTCConnection>(); auto malformed = answer();
            if (missing == 0) malformed.values.erase("viewer_session");
            if (missing == 1) malformed.values.erase("jsep");
            if (missing == 2) malformed["jsep"].values.erase("type");
            if (missing == 3) malformed["jsep"]["type"] = "offer";
            if (missing == 4) malformed["jsep"].values.erase("sdp");
            connection->mCurrentStatus = LLVoiceClientStatusObserver::ERROR_CHANNEL_LOCKED;
            connection->OnVoiceConnectionRequestSuccess(malformed);
            check(connection->state == VOICE_STATE_SESSION_RETRY && connection->mCurrentStatus == LLVoiceClientStatusObserver::ERROR_UNKNOWN, "malformed answer retries as unknown");
            check(connection->peer.answers == 0 && !connection->mViewerSession.notNull(), "malformed answer never reaches WebRTC");
        }
        reset(); auto connection = std::make_shared<LLVoiceWebRTCConnection>(); connection->OnVoiceConnectionRequestSuccess(answer());
        check(connection->peer.answers == 1 && connection->mViewerSession == LLUUID(22), "valid answer forwarded and session retained");
        connection->state = VOICE_STATE_START_SESSION; connection->connectionStateMachine();
        check(!connection->mViewerSession.notNull() && connection->peer.initialized == 1, "reconnect clears old session before provisioning");
        connection->state = VOICE_STATE_SESSION_RETRY; connection->mShutDown = true; connection->mRetryWaitSecs = 10.f;
        connection->connectionStateMachine();
        check(connection->state == VOICE_STATE_DISCONNECT && LLWebRTCVoiceClient::getInstance()->notifications.empty(), "shutdown bypasses retry wait and observers");
        LLWebRTCVoiceClient::quitting = true; connection->mViewerSession = LLUUID(22); connection->connectionStateMachine();
        check(connection->state == VOICE_STATE_SESSION_EXIT && coroutines.empty(), "quit bypasses courtesy logout");
        connection->state = VOICE_STATE_WAIT_FOR_EXIT; connection->connectionStateMachine();
        check(connection->state == VOICE_STATE_SESSION_EXIT, "quit leaves outstanding logout wait");
        connection->connectionStateMachine();
        check(connection->state == VOICE_STATE_WAIT_FOR_CLOSE && connection->peer.closed == 1 && connection->mOutstandingRequests == 1, "native close path and accounting retained");
        for (VoiceState state: {VOICE_STATE_WAIT_FOR_EXIT, VOICE_STATE_WAIT_FOR_CLOSE, VOICE_STATE_CLOSED}) for (int unavailable = 0; unavailable < 3; ++unavailable) {
            reset(); connection->state = state; connection->mOutstandingRequests = 1;
            if (unavailable == 0) LLWorld::instance().current = nullptr;
            if (unavailable == 1) region.capabilities = false;
            if (unavailable == 2) region.url.clear();
            LLVoiceWebRTCConnection::breakVoiceConnectionCoro(connection);
            check(connection->state == (state == VOICE_STATE_WAIT_FOR_EXIT ? VOICE_STATE_SESSION_RETRY : state), "obsolete logout cannot revive retry for missing capability");
            check(connection->mOutstandingRequests == 0 && http_posts == 0, "missing capability releases logout request");
        }
        for (VoiceState late: {VOICE_STATE_WAIT_FOR_EXIT, VOICE_STATE_WAIT_FOR_CLOSE, VOICE_STATE_CLOSED}) {
            reset(); connection->state = VOICE_STATE_WAIT_FOR_EXIT; connection->mOutstandingRequests = 1;
            during_http = [&] { connection->state = late; };
            LLVoiceWebRTCConnection::breakVoiceConnectionCoro(connection);
            check(connection->state == (late == VOICE_STATE_WAIT_FOR_EXIT ? VOICE_STATE_SESSION_EXIT : late), "late logout reply changes only its own wait state");
            check(connection->mOutstandingRequests == 0 && http_posts == 1, "logout completion retires exactly once");
        }
        reset(); connection->state = VOICE_STATE_DISCONNECT; connection->mViewerSession = LLUUID(22); connection->connectionStateMachine();
        check(connection->state == VOICE_STATE_WAIT_FOR_EXIT && coroutines.size() == 1 && connection->mOutstandingRequests == 1, "valid established session gets courtesy logout");
        coroutines.front()(); check(connection->state == VOICE_STATE_SESSION_EXIT && connection->mOutstandingRequests == 0, "ordinary logout completes");
    }
    std::cout << "PPD783 " << checks << " checks, " << failures << " failures\n";
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
