// Actual incoming handler, with addMessage policy outcomes injected at the IM
// owner boundary. This does not claim whole-policy or in-world voice coverage.
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <functional>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>
using U8 = std::uint8_t;
using U32 = unsigned;
struct LLUUID {
    int id = 0;
    LLUUID() = default;
    LLUUID(int value): id(value) {}
    bool operator==(const LLUUID&) const = default;
};
LLUUID gAgentID{99};
struct LLSD {
    std::map<std::string, LLSD> values;
    std::string text;
    LLSD() = default;
    LLSD(const char* value): text(value) {}
    LLSD(const std::string& value): text(value) {}
    LLSD(int value): text(std::to_string(value)) {}
    LLSD(LLUUID value): text(std::to_string(value.id)) {}
    LLSD& operator[](const std::string& key) { return values[key]; }
    const LLSD& operator[](const std::string& key) const { static LLSD none; auto it = values.find(key); return it == values.end() ? none : it->second; }
    bool has(const std::string& key) const { return values.contains(key); }
    LLSD get(const std::string& key) const { return (*this)[key]; }
    std::string asString() const { return text; }
    int asInteger() const { return text.empty() ? 0 : std::stoi(text); }
    LLUUID asUUID() const { return LLUUID(asInteger()); }
    std::vector<U8> asBinary() const { return {'c', 'o', 'n', 'f', 0}; }
};
std::ostream& operator<<(std::ostream& out, const LLSD&) { return out << "LLSD"; }
std::ostringstream logs;
#define LL_DEBUGS(...) logs
#define LL_ENDL '\n'
struct LLHTTPNode { using ResponsePtr = int; virtual ~LLHTTPNode() = default; virtual void post(ResponsePtr, const LLSD&, const LLSD&) const = 0; };
struct Agent {
    bool dnd = false, group = false;
    std::string url = "chat";
    bool isDoNotDisturb() { return dnd; }
    bool isInGroup(LLUUID) { return group; }
    std::string getRegionCapability(const std::string&) { return url; }
} gAgent;
constexpr int RLV_BHVR_RECVIM = 1, RLV_BHVR_RECVIMFROM = 2;
struct RlvActions {
    static bool active, allowed;
    static bool hasBehaviour(int) { return active; }
    static bool canReceiveIM(LLUUID) { return allowed; }
};
bool RlvActions::active = false, RlvActions::allowed = true;
namespace RlvStringKeys { namespace Blocked { constexpr int RecvIm = 0; } }
struct RlvStrings { static std::string getString(int) { return "blocked"; } };
struct LLStringUtil { using format_map_t = std::map<std::string, std::string>; };
std::string formatted_time(time_t) { return "time"; }
struct LLTrans { static std::string getString(const char*, const LLStringUtil::format_map_t&) { return "saved "; } };
constexpr int IM_OFFLINE = 1, IM_SESSION_INVITE = 2, IM_SESSION_P2P_INVITE = 3;
int ll_vector3_from_sd(const LLSD&) { return 0; }
struct LLMute { static constexpr int flagTextChat = 1; };
struct LLMuteList {
    bool muted = false;
    static LLMuteList* getInstance() { static LLMuteList list; return &list; }
    bool isMuted(LLUUID, const std::string&, int) { return muted; }
};
struct LLIMMgr {
    enum Invitation { INVITATION_TYPE_INSTANT_MESSAGE, INVITATION_TYPE_VOICE, INVITATION_TYPE_IMMEDIATE };
    bool policy_holds_session = true, held = false;
    int messages = 0, checks = 0, invites = 0;
    Invitation last_invite = INVITATION_TYPE_INSTANT_MESSAGE;
    LLUUID message_session, checked_session;
    std::string last_message;
    template<class... A> void addMessage(LLUUID session, LLUUID, const std::string&, const std::string& message, A...) {
        ++messages; message_session = session; last_message = message; held = policy_holds_session;
    }
    bool hasSession(LLUUID session) { ++checks; checked_session = session; return held && session == message_session; }
    template<class... A> void inviteToSession(LLUUID, const std::string&, LLUUID, const std::string&, int, Invitation type, A...) { ++invites; last_invite = type; }
} manager;
LLIMMgr* gIMMgr = &manager;
struct LLVoiceClient {
    bool enabled = true, working = true;
    static LLVoiceClient* getInstance() { static LLVoiceClient voice; return &voice; }
    bool voiceEnabled() { return enabled; }
    bool isVoiceWorking() { return working; }
};
namespace EMultiAgentChatSessionType { constexpr int P2P_CHAT_SESSION = 1; }
int accepted = 0;
LLUUID accepted_session;
void chatterBoxInvitationCoro(const std::string&, LLUUID session, LLIMMgr::Invitation, LLSD) { ++accepted; accepted_session = session; }
namespace boost { template<class F, class... A> auto bind(F function, A... args) { return std::bind(function, args...); } }
struct LLCoros { static LLCoros& instance() { static LLCoros coros; return coros; } void launch(const char*, std::function<void()> callable) { callable(); } };
// @PRODUCTION_HANDLER@
int checks = 0, failures = 0;
void check(bool value, const std::string& label) { ++checks; if (!value) { ++failures; std::cerr << "FAIL " << label << '\n'; } }
void reset() {
    manager = LLIMMgr(); accepted = 0; gAgent = Agent(); LLMuteList::getInstance()->muted = false;
    RlvActions::active = false; RlvActions::allowed = true; *LLVoiceClient::getInstance() = LLVoiceClient();
}
LLSD message() {
    LLSD input; auto& fields = input["body"]["instantmessage"]["message_params"];
    fields["message"] = "hello"; fields["from_name"] = "sender"; fields["from_id"] = 1; fields["id"] = 7;
    fields["data"]["binary_bucket"] = "conference"; fields["offline"] = 0; return input;
}
int main() {
    LLViewerChatterBoxInvitation handler;
    // These are injected outcomes from the existing addMessage owner. The
    // production handler must honor all missing-session outcomes identically.
    for (const char* outcome: {"reject-all conference", "nonfriend friends-only conference", "muted group", "failed session creation"}) {
        reset(); manager.policy_holds_session = false; handler.post(0, LLSD(), message());
        check(manager.messages == 1, std::string(outcome) + " reaches existing IM policy");
        check(accepted == 0, std::string(outcome) + " sends no accept after rejection");
        check(manager.checked_session == LLUUID(7), std::string(outcome) + " checks invitation session identity");
    }
    for (const char* outcome: {"allowed friend conference", "ordinary allowed conference", "existing allowed group"}) {
        reset(); handler.post(0, LLSD(), message());
        check(manager.messages == 1 && accepted == 1 && accepted_session == LLUUID(7), std::string(outcome) + " opens and accepts exactly once");
    }
    reset(); LLMuteList::getInstance()->muted = true; handler.post(0, LLSD(), message());
    check(manager.messages == 1 && accepted == 0 && manager.checks == 0, "muted sender still reaches IM policy then stops before acceptance");
    reset(); gAgent.dnd = true; handler.post(0, LLSD(), message());
    check(manager.messages == 0 && accepted == 0, "DND returns before opening");
    reset(); auto self = message(); self["body"]["instantmessage"]["message_params"]["from_id"] = gAgentID; handler.post(0, LLSD(), self);
    check(manager.messages == 0 && accepted == 0, "self invitation remains ignored");
    reset(); gAgent.url.clear(); handler.post(0, LLSD(), message());
    check(manager.messages == 1 && accepted == 0, "missing capability retains opened session without acceptance request");
    reset(); auto offline = message(); offline["body"]["instantmessage"]["message_params"]["offline"] = IM_OFFLINE; handler.post(0, LLSD(), offline);
    check(manager.last_message == "saved hello" && accepted == 1, "offline message formatting preserved");
    reset(); RlvActions::active = true; RlvActions::allowed = false; gAgent.group = true; handler.post(0, LLSD(), message());
    check(manager.messages == 0 && accepted == 0, "RLVa group restriction preserved");
    reset(); RlvActions::active = true; RlvActions::allowed = false; handler.post(0, LLSD(), message());
    check(manager.last_message == "blocked" && accepted == 1, "RLVa conference censor preserves allowed session acceptance");
    for (bool enabled: {false, true}) for (bool working: {false, true}) {
        reset(); LLVoiceClient::getInstance()->enabled = enabled; LLVoiceClient::getInstance()->working = working;
        LLSD input; input["body"]["voice"]["invitation_type"] = EMultiAgentChatSessionType::P2P_CHAT_SESSION; handler.post(0, LLSD(), input);
        check(manager.invites == static_cast<int>(enabled && working) && manager.messages == 0 && accepted == 0 && manager.checks == 0, "voice invitation branch keeps its existing availability gate");
    }
    reset(); LLSD immediate; immediate["body"]["immediate"] = 1; handler.post(0, LLSD(), immediate);
    check(manager.invites == 1 && manager.last_invite == LLIMMgr::INVITATION_TYPE_IMMEDIATE && manager.checks == 0, "immediate invitation branch preserved");
    std::cout << "PPD789 " << checks << " checks, " << failures << " failures\n";
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
