/**
 * @file alnativeimtranslationsession_test.cpp
 * @brief Actual IM session translation bodies with controlled async boundaries.
 *
 * The Python driver inserts production methods unchanged. The services below
 * capture their requests, controls, history writes and model sends. They do not
 * reproduce production admission, cancellation or callback decisions.
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Copyright (C) 2026, Alchemy Viewer Project
 * Licensed under the GNU Lesser General Public License version 2.1 only.
 * $/LicenseInfo$
 */
#include "alnativeimtranslationpolicy.h"

#include <cstdint>
#include <cstdlib>
#include <deque>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

using S32 = std::int32_t;
using U32 = std::uint32_t;
using U64 = std::uint64_t;
constexpr S32 MAX_MSG_BUF_SIZE = 1024;
enum EInstantMessage { IM_SESSION_P2P_INVITE, IM_NOTHING_SPECIAL, IM_SESSION_INVITE, IM_SESSION_GROUP_START, IM_SESSION_CONFERENCE_START, IM_SESSION_SEND };
struct LLUUID
{
    int value = 0;
    bool notNull() const { return value != 0; }
    bool isNull() const { return value == 0; }
    friend auto operator<=>(const LLUUID&, const LLUUID&) = default;
    static const LLUUID null;
};
const LLUUID LLUUID::null{};
std::ostream& operator<<(std::ostream& stream, const LLUUID& id) { return stream << id.value; }
#define LL_WARNS(...) std::ostringstream{}
#define LL_INFOS(...) std::ostringstream{}
#define LL_ENDL std::endl
const LLUUID gAgentID{11};
using uuid_vec_t = std::vector<LLUUID>;

// Only the LLSD operations used at the captured boundaries are required here.
struct LLSD
{
    std::string text;
    int number = 0;
    LLUUID uuid;
    std::map<std::string, LLSD> values;
    std::vector<LLSD> array;
    LLSD() = default;
    LLSD(const char* value) : text(value) {}
    LLSD(std::string value) : text(std::move(value)) {}
    LLSD(bool value) : number(value) {}
    LLSD(int value) : number(value) {}
    LLSD(LLUUID value) : uuid(value) {}
    LLSD& operator[](const std::string& key) { return values[key]; }
    const LLSD& operator[](const std::string& key) const
    {
        static const LLSD empty;
        const auto it = values.find(key);
        return it == values.end() ? empty : it->second;
    }
    std::string asString() const { return text; }
    bool asBoolean() const { return number != 0; }
    int asInteger() const { return number; }
    LLUUID asUUID() const { return uuid; }
    bool isMap() const { return !values.empty(); }
    bool has(const std::string& key) const { return values.contains(key); }
    void append(const LLSD& value) { array.push_back(value); }
    void clear() { *this = {}; }
};

struct LLUICtrl
{
    using callback = std::function<void(LLUICtrl*, const LLSD&)>;
    LLSD value;
    bool enabled = true, read_only = false, visible = true;
    std::string text;
    std::vector<std::pair<std::string, LLSD>> items;
    std::map<std::string, std::unique_ptr<LLUICtrl>> children;
    callback commit, click, prearrange, mouse_down, mouse_up;
    template <class T> T* getChild(const std::string& name)
    {
        auto& child = children[name];
        if (!child) child = std::make_unique<LLUICtrl>();
        return static_cast<T*>(child.get());
    }
    LLSD getValue() const { return value; }
    void setValue(const LLSD& next) { value = next; }
    void add(const std::string& label, const LLSD& next) { items.emplace_back(label, next); }
    void selectFirstItem() { if (!items.empty()) value = items.front().second; }
    void setEnabled(bool next) { enabled = next; }
    bool getEnabled() const { return enabled; }
    void setVisible(bool next) { visible = next; }
    void setReadOnly(bool next) { read_only = next; }
    void setText(const std::string& next) { text = next; }
    std::string getText() const { return text; }
    void setToolTip(const std::string&) {}
    void setCommitCallback(callback next) { commit = std::move(next); }
    void setClickedCallback(callback next) { click = std::move(next); }
    void setPrearrangeCallback(callback next) { prearrange = std::move(next); }
    void setMouseDownCallback(callback next) { mouse_down = std::move(next); }
    void setMouseUpCallback(callback next) { mouse_up = std::move(next); }
};
using LLPanel = LLUICtrl;
using LLComboBox = LLUICtrl;
using LLCheckBoxCtrl = LLUICtrl;
using LLButton = LLUICtrl;
using LLTextBase = LLUICtrl;
struct LLFrameTimer
{
    bool hasExpired() const { return true; }
    void setTimerExpirySec(float) {}
    static U32 getFrameCount() { return 100; }
};
struct Popover
{
    bool isOpen() const { return false; }
    void close(bool = true) {}
};
struct History
{
    int scroll = 37;
    bool at_end = false;
    int getScrollPosition() const { return scroll; }
    bool isAtEnd() const { return at_end; }
    void restoreScrollPosition(int position, bool end) { scroll = position; at_end = end; }
};

class LLFloater;
template <class T> struct LLHandle
{
    std::weak_ptr<LLFloater*> cell;
    T* get() const
    {
        const auto locked = cell.lock();
        return locked ? static_cast<T*>(*locked) : nullptr;
    }
};
class LLFloater
{
    std::shared_ptr<LLFloater*> cell = std::make_shared<LLFloater*>(this);
public:
    virtual ~LLFloater() { *cell = nullptr; }
    LLHandle<LLFloater> getHandle() const { return {cell}; }
};
class LLFloaterIMSessionTab : public LLFloater
{
public:
    static void restoreFloater() {}
    static void onClose(bool) {}
};
struct Observer { virtual ~Observer() = default; int preceding = 7; };

struct LLSpeaker { LLUUID mID; };
struct LLSpeakerMgr
{
    using speaker_list_t = std::vector<const LLSpeaker*>;
    speaker_list_t speakers;
    void getSpeakerList(speaker_list_t* output, bool) const { *output = speakers; }
};
struct LLVoiceChannel { bool isActive() const { return false; } };
struct Send
{
    std::string wire, original;
    LLUUID session, recipient;
    EInstantMessage dialog;
};
std::vector<Send> sends;
std::function<void()> during_send, during_new_session;
struct LLIMModel
{
    struct LLIMSession
    {
        enum ESessionType { P2P_SESSION, GROUP_SESSION, ADHOC_SESSION, UNKNOWN_SESSION };
        ESessionType mSessionType = P2P_SESSION;
        bool mTextIMPossible = true;
        bool mSessionInitialized = true;
        EInstantMessage mType = IM_NOTHING_SPECIAL;
        LLUUID mSessionID;
        std::string mName = "Controlled conference";
        int voice_initializations = 0;
        void initVoiceChannel(const LLSD&) { ++voice_initializations; }
        uuid_vec_t mInitialTargetIDs{{23}};
        std::deque<LLSD> mMsgs;
        LLSpeakerMgr* mSpeakers = nullptr;
        bool isP2PSessionType() const { return mSessionType == P2P_SESSION; }
        bool isGroupSessionType() const { return mSessionType == GROUP_SESSION; }
        bool isAdHocSessionType() const { return mSessionType == ADHOC_SESSION; }
    };
    LLIMSession* session = nullptr;
    bool routed_sessions = false;
    std::map<LLUUID, LLIMSession*> sessions;
    LLIMSession* matched_conference = nullptr;
    std::unique_ptr<LLIMSession> created_session;
    int new_sessions = 0, match_lookups = 0;
    static LLIMModel& instance() { static LLIMModel model; return model; }
    static LLIMModel* getInstance() { return &instance(); }
    LLIMSession* findIMSession(const LLUUID& id)
    {
        if (!routed_sessions) return session;
        const auto found = sessions.find(id);
        return found == sessions.end() ? nullptr : found->second;
    }
    LLIMSession* findAdHocIMSession(const uuid_vec_t&) { ++match_lookups; return matched_conference; }
    std::string getName(const LLUUID& id) { auto* found = findIMSession(id); return found ? found->mName : ""; }
    void newSession(const LLUUID& id, const std::string& name, EInstantMessage dialog,
                    const LLUUID&, const uuid_vec_t& ids, const LLSD&)
    {
        ++new_sessions;
        created_session = std::make_unique<LLIMSession>();
        created_session->mSessionID = id;
        created_session->mName = name;
        created_session->mType = dialog;
        created_session->mSessionType = LLIMSession::ADHOC_SESSION;
        created_session->mSessionInitialized = false;
        created_session->mInitialTargetIDs = ids;
        sessions[id] = created_session.get();
        if (during_new_session) during_new_session();
    }
    LLVoiceChannel* getVoiceChannel(const LLUUID&) { return nullptr; }
    static void sendMessage(const std::string& wire, const LLUUID& session,
                            const LLUUID& recipient, EInstantMessage dialog,
                            const std::string& original)
    {
        sends.push_back({wire, original, session, recipient, dialog});
        if (during_send) during_send();
    }
};

constexpr int RLV_BHVR_SENDIM = 1, RLV_BHVR_SENDIMTO = 2;
// Match the normal Release build: optional RLVa diagnostic assertions are off.
#define RLV_ASSERT(condition)
namespace RlvActions
{
bool allow = true;
std::set<LLUUID> denied;
bool canSendIM(const LLUUID& id) { return allow && !denied.contains(id); }
bool hasBehaviour(int) { return !allow || !denied.empty(); }
}
namespace RlvStringKeys::Blocked { const int SendIm = 1; }
namespace RlvStrings { std::string getString(int) { return "Blocked"; } }
struct Agent { LLUUID getID() const { return gAgentID; } } gAgent;
struct LLStringUtil { inline static const std::string null; };
std::string utf8str_truncate(const std::string& value, std::size_t limit) { return value.substr(0, limit); }
bool gDisconnected = false;

struct Translation
{
    U64 id;
    std::string pieces, source, target;
};
std::vector<Translation> translations;
std::vector<U64> canceled;
std::map<U64, std::function<void(const LLSD&)>> callbacks;
U64 sNativeIMNextRequest = 0;
U64 nativeIMRequest(std::function<void(const LLSD&)> callback)
{
    callbacks[++sNativeIMNextRequest] = std::move(callback);
    return sNativeIMNextRequest;
}
// Keep canceled callbacks deliberately: native completion can already be in
// flight. Tests explicitly deliver them to exercise the production guards.
void nativeIMCancel(U64 request) { if (request) canceled.push_back(request); }
void nativeIMCompleted() {}
void al_native_im_translate_segments(U64 request, const char* pieces, const char* source,
                                     const char* target, void (*)())
{
    translations.push_back({request, pieces, source, target});
}
bool al_native_im_translation_available() { return true; }
void al_native_im_translation_setup(const char*, const char*) {}
std::string nativeIMProtectedMessage(const std::string& body) { return body; }
struct LLIMMgr
{
    LLUUID next_session_id{500};
    int activated = 0, started = 0;
    void leaveSession(const LLUUID& id) { if (LLIMModel::instance().routed_sessions) LLIMModel::instance().sessions.erase(id); }
    static LLIMMgr* getInstance();
    LLUUID computeSessionID(EInstantMessage, const LLUUID&) { return next_session_id; }
    void notifyObserverSessionActivated(const LLUUID&, const std::string&, const LLUUID&) { ++activated; }
    void notifyObserverSessionVoiceOrIMStarted(const LLUUID&) { ++started; }
    void noteMutedUsers(const LLUUID&, const uuid_vec_t&) {}
    LLUUID addSession(const std::string&, EInstantMessage, const LLUUID&, const uuid_vec_t&, const LLSD&, const LLUUID&);
} im_manager;
LLIMMgr* LLIMMgr::getInstance() { return &im_manager; }
LLIMMgr* gIMMgr = &im_manager;
namespace LLNotificationsUtil
{
S32 getSelectedOption(const LLSD&, const LLSD& response) { return response.asInteger(); }
}
std::function<void(const uuid_vec_t&, const LLUUID&)> start_conference;
namespace LLAvatarActions
{
void startConference(const uuid_vec_t& ids, const LLUUID& session) { if (start_conference) start_conference(ids, session); }
void startAdhocCall(const uuid_vec_t& ids, const LLUUID& session) { startConference(ids, session); }
}

class LLFloaterIMSession : public Observer, public LLFloaterIMSessionTab
{
public:
    LLUICtrl controls;
    LLIMModel::LLIMSession owned_session;
    LLIMModel::LLIMSession* mSession = &owned_session;
    bool mIsP2PChat = true;
    LLUUID mOtherParticipantUUID{23}, mSessionID{22};
    EInstantMessage mDialog = IM_NOTHING_SPECIAL;
    bool mSessionInitialized = true;
    U64 mSessionCloseGeneration = 0;
    LLSD mQueuedMsgsForInit;
    uuid_vec_t mInvitedParticipants;
    LLComboBox *mNativeIMOutgoing = nullptr, *mNativeIMSource = nullptr, *mNativeIMIncoming = nullptr;
    LLCheckBoxCtrl* mNativeIMIncomingEnabled = nullptr;
    LLPanel* mNativeIMSettingsPanel = nullptr;
    LLButton* mNativeIMSettingsButton = nullptr;
    LLUICtrl editor;
    LLUICtrl* mInputEditor = &editor;
    al::native_im_translation::RequestSlot mNativeIMSendRequest;
    std::set<U64> mNativeIMReceiveRequests;
    U64 mNativeIMLanguagesRequest = 0;
    LLSD mNativeIMLanguageReadiness;
    std::string mNativeIMAppliedLanguages, mNativeIMSystemLanguage = "en", status;
    bool mNativeIMReadinessPending = false, mNativeIMStatusIsReadiness = false;
    bool mNativeIMDisplayReplay = false;
    LLFrameTimer mNativeIMReadinessTimer;
    Popover mNativeIMSettingsPopover;
    U32 mNativeIMSettingsCloseFrame = 0, mNativeIMSettingsPressFrame = 0, mNativeIMSettingsReleaseFrame = 0;
    History history;
    History* mChatHistory = &history;
    int reloads = 0, updates = 0, readiness_refreshes = 0, rekeys = 0, floater_initializations = 0;
    inline static LLFloaterIMSession* active_floater = nullptr;
    inline static std::map<LLUUID, LLFloaterIMSession*> registry;
    static LLFloaterIMSession* findInstance(const LLUUID& id)
    {
        if (!LLIMModel::instance().routed_sessions) return active_floater;
        const auto found = registry.find(id);
        return found == registry.end() ? nullptr : found->second;
    }
    void setKey(const LLUUID& id)
    {
        ++rekeys;
        if (!LLIMModel::instance().routed_sessions) return;
        for (auto it = registry.begin(); it != registry.end();)
            if (it->second == this) it = registry.erase(it); else ++it;
        registry[id] = this;
    }
    LLSD getKey() const { return mSessionID; }
    U64 getNativeIMSessionGeneration() const { return mSessionCloseGeneration; }
    void initIMFloater() { ++floater_initializations; }
    template <class T> T* getChild(const std::string& name) { return controls.getChild<T>(name); }
    std::string getString(const std::string& key) const { return key; }
    void setNativeIMTranslationStatus(const std::string& next) { status = next; }
    void updateNativeIMTranslationLayout() {}
    void showNativeIMTranslationSettings() {}
    void applyNativeIMLanguageReadiness() {}
    void updateNativeIMReadinessStatus() {}
    void refreshNativeIMLanguageReadiness() { ++readiness_refreshes; }
    void setTyping(bool) {}
    void reloadMessages() { ++reloads; history.scroll = 0; history.at_end = true; }
    void updateMessages() { ++updates; }
    bool usesNativeIMTranslation() const;
    bool supportsNativeIMTranslation() const;
    bool canSendIMToSession() const;
    bool canSendNativeIM() const;
    void initNativeIMTranslation();
    void nativeIMTranslationChanged();
    void cancelNativeIMTranslation();
    bool translateOutgoingIM(const std::string& message);
    void translateIncomingIM(const std::string& from, const LLUUID& from_id,
                             const std::string& original, bool is_region_msg, const std::string& message_token);
    void sendMsg(const std::string& message, const std::string& original);
    void initIMSession(const LLUUID& session);
    void addP2PSessionParticipants(const LLSD&, const LLSD&, const uuid_vec_t&);
    void onClose(bool app_quitting);
};

// @PRODUCTION_SESSION_METHODS@

// @PRODUCTION_IM_MANAGER_METHOD@

int checks = 0, failures = 0;
void check(bool condition, const char* description)
{
    ++checks;
    if (!condition) { ++failures; std::cerr << "FAIL: " << description << '\n'; }
}
LLSD result(const std::string& text)
{
    LLSD value;
    value["ok"] = true;
    value["text"] = text;
    return value;
}
void complete(U64 id, const std::string& text)
{
    const auto callback = callbacks.at(id);
    callback(result(text));
}
void resetBoundaries()
{
    callbacks.clear(); translations.clear(); canceled.clear(); sends.clear();
    during_send = {};
    during_new_session = {};
    start_conference = {};
    auto& model = LLIMModel::instance();
    model.routed_sessions = false;
    model.sessions.clear();
    model.matched_conference = nullptr;
    model.created_session.reset();
    model.new_sessions = model.match_lookups = 0;
    LLFloaterIMSession::registry.clear();
    im_manager.next_session_id = {500};
    im_manager.activated = im_manager.started = 0;
    RlvActions::allow = true;
    RlvActions::denied.clear();
    gDisconnected = false;
}
void configure(LLFloaterIMSession& chat, LLIMModel::LLIMSession::ESessionType type, LLUUID session = {22})
{
    chat.owned_session.mSessionType = type;
    chat.owned_session.mType = type == LLIMModel::LLIMSession::P2P_SESSION ? IM_NOTHING_SPECIAL :
                              type == LLIMModel::LLIMSession::GROUP_SESSION ? IM_SESSION_GROUP_START :
                              IM_SESSION_CONFERENCE_START;
    chat.mIsP2PChat = type == LLIMModel::LLIMSession::P2P_SESSION;
    chat.mSessionID = session;
    chat.mOtherParticipantUUID = chat.mIsP2PChat ? LLUUID{23} : LLUUID{};
    chat.mDialog = chat.owned_session.mType;
    LLIMModel::instance().session = chat.mSession;
    LLFloaterIMSession::active_floater = &chat;
    chat.initNativeIMTranslation();
}
bool enable(LLFloaterIMSession& chat)
{
    const bool ready = chat.mNativeIMOutgoing && chat.mNativeIMSource &&
                       chat.mNativeIMIncoming && chat.mNativeIMIncomingEnabled;
    check(ready, "Every supported chat initializes all per-chat language controls");
    if (!ready) return false;
    chat.mNativeIMOutgoing->setValue("fr");
    chat.mNativeIMSource->setValue("en");
    chat.mNativeIMIncoming->setValue("ja");
    chat.mNativeIMIncomingEnabled->setValue(true);
    return true;
}
void receive(LLFloaterIMSession& chat, LLUUID sender, const std::string& original,
             S32 index, bool region = false, const std::string& name = "Resident")
{
    LLSD row;
    row["index"] = index;
    row["message"] = original;
    row["from_id"] = sender;
    static U64 next_row_token = 0;
    const auto token = std::to_string(++next_row_token);
    row["native_im_translation_token"] = token;
    chat.mSession->mMsgs.push_front(row);
    chat.translateIncomingIM(name, sender, original, region, token);
}

int main()
{
    using Session = LLIMModel::LLIMSession;
    for (const auto type : {Session::P2P_SESSION, Session::GROUP_SESSION, Session::ADHOC_SESSION})
    {
        resetBoundaries();
        LLFloaterIMSession chat;
        configure(chat, type);
        if (!enable(chat)) continue;
        check(chat.usesNativeIMTranslation(), "Configured direct, group and ad-hoc chats select native translation");
        chat.editor.text = "Hello";
        check(chat.translateOutgoingIM("Hello"), "Supported chat consumes translated send");
        check(translations.size() == 1, "Supported chat starts one outgoing request");
        if (translations.empty()) continue;
        check(translations.back().source == "en" && translations.back().target == "fr",
              "Outgoing request carries this chat's source and target");
        complete(translations.back().id, "Bonjour");
        check(sends.size() == 1 && sends[0].wire == "Bonjour" && sends[0].original == "Hello",
              "Actual send path passes translated wire and original display text separately");
        check(sends.size() == 1 && sends[0].session == chat.mSessionID &&
              sends[0].recipient == chat.mOtherParticipantUUID && sends[0].dialog == chat.mDialog,
              "Actual send path retains owning session, recipient and dialog");
        check(chat.editor.text.empty() && !chat.editor.read_only, "Successful send clears only its captured draft");

        translations.clear();
        receive(chat, {23}, "First original", 1);
        if (type != Session::P2P_SESSION) receive(chat, {24}, "Second original", 2);
        const auto expected = type == Session::P2P_SESSION ? 1u : 2u;
        check(translations.size() == expected, "Incoming admission accepts each actual group/conference sender");
        for (std::size_t offset = translations.size(); offset > 0; --offset)
        {
            const auto& request = translations[offset - 1];
            check(request.source.empty() && request.target == "ja", "Incoming sender is auto-detected into this chat's chosen language");
            complete(request.id, offset == 1 ? "First translated" : "Second translated");
        }
        check(chat.reloads == static_cast<int>(expected), "Each translated incoming row refreshes display once");
        check(chat.history.scroll == 37 && !chat.history.at_end, "Incoming display refresh retains scroll position");
        check(chat.mSession->mMsgs.back()["message"].asString() == "First original" &&
              chat.mSession->mMsgs.back()["native_im_translation"].asString() == "First translated",
              "Incoming translation annotates the exact row while preserving original history text");
        if (type != Session::P2P_SESSION)
            check(chat.mSession->mMsgs.front()["from_id"].asUUID() == LLUUID{24} &&
                  chat.mSession->mMsgs.front()["message"].asString() == "Second original" &&
                  chat.mSession->mMsgs.front()["native_im_translation"].asString() == "Second translated",
                  "Reverse-order completions keep each group sender's translation on its own row");
        translations.clear();
        receive(chat, gAgentID, "Self echo", 3);
        receive(chat, {}, "System", 4);
        receive(chat, {23}, "Region", 5, true);
        check(translations.empty(), "Own, null-sender and region messages never enter native incoming translation");
        if (type == Session::P2P_SESSION)
        {
            receive(chat, {24}, "Other conversation", 6);
            check(translations.empty(), "Direct chat does not admit an unrelated sender");
        }
    }

    resetBoundaries();
    LLFloaterIMSession group, other;
    configure(group, Session::GROUP_SESSION, {40});
    configure(other, Session::ADHOC_SESSION, {41});
    if (enable(group) && enable(other))
    {
        other.mNativeIMOutgoing->setValue("de");
        other.mNativeIMIncoming->setValue("es");
        group.editor.text = "Group draft";
        other.editor.text = "Other draft";
        group.translateOutgoingIM(group.editor.text);
        const auto old_send = translations.back().id;
        receive(group, {23}, "Incoming before choice change", 10);
        const auto old_receive = translations.back().id;
        other.translateOutgoingIM(other.editor.text);
        const auto other_send = translations.back().id;
        group.mNativeIMOutgoing->setValue("it");
        group.nativeIMTranslationChanged();
        check(!group.editor.read_only && !group.mNativeIMSendRequest.pending() && group.mNativeIMReceiveRequests.empty(),
              "Changing one chat's language releases its editor and cancels send/receive requests");
        complete(old_send, "Stale");
        complete(old_receive, "Stale");
        check(sends.empty() && group.reloads == 0 && group.editor.text == "Group draft",
              "Canceled settings-change completions cannot send or annotate");
        complete(other_send, "Andere");
        check(sends.size() == 1 && sends[0].session == LLUUID{41} && sends[0].wire == "Andere",
              "Changing group choices does not cancel or redirect another conversation");
        check(other.mNativeIMOutgoing->value.asString() == "de" && other.mNativeIMIncoming->value.asString() == "es",
              "Per-chat language selections do not leak across conversations");
        sends.clear();
        group.translateOutgoingIM(group.editor.text);
        const auto canceled_send = translations.back().id;
        auto* cancel = group.mNativeIMSettingsPanel->getChild<LLButton>("native_im_cancel");
        check(static_cast<bool>(cancel->click), "Group has the actual cancel button callback");
        if (cancel->click) cancel->click(cancel, {});
        complete(canceled_send, "Late cancel");
        check(sends.empty() && group.editor.text == "Group draft" && !group.editor.read_only,
              "Explicit cancel retains group draft and rejects an already queued completion");
        group.translateOutgoingIM(group.editor.text);
        const auto closed_send = translations.back().id;
        receive(group, {24}, "Closing incoming", 11);
        const auto closed_receive = translations.back().id;
        group.cancelNativeIMTranslation();
        ++group.mSessionCloseGeneration;
        group.mSession = nullptr;
        complete(closed_send, "Closed");
        complete(closed_receive, "Closed");
        check(sends.empty() && group.reloads == 0 && group.editor.text == "Group draft",
              "Closing chat rejects both late send and receive results");
    }

    resetBoundaries();
    auto closed = std::make_unique<LLFloaterIMSession>();
    configure(*closed, Session::ADHOC_SESSION);
    if (enable(*closed))
    {
        closed->editor.text = "Destroyed";
        closed->translateOutgoingIM(closed->editor.text);
        const auto request = translations.back().id;
        closed.reset();
        complete(request, "Too late");
        check(sends.empty(), "Destroyed floater weak handle rejects late completion");
    }

    resetBoundaries();
    LLFloaterIMSession promotion, independent;
    configure(promotion, Session::P2P_SESSION, {50});
    configure(independent, Session::GROUP_SESSION, {51});
    if (enable(promotion) && enable(independent))
    {
        promotion.mNativeIMOutgoing->setValue("it");
        promotion.mNativeIMSource->setValue("@auto");
        promotion.mNativeIMIncoming->setValue("ko");
        promotion.editor.text = "Unsent direct draft";
        promotion.translateOutgoingIM(promotion.editor.text);
        const auto direct_request = translations.back().id;
        promotion.mQueuedMsgsForInit.append("Old queued direct message");
        bool conference_started = false;
        start_conference = [&](const uuid_vec_t& ids, const LLUUID& old_session) {
            conference_started = true;
            check(ids == uuid_vec_t{{23}, {24}} && old_session == LLUUID{50},
                  "Actual promotion retains original peer and adds the third participant");
            LLIMModel::instance().session = nullptr;
            promotion.initIMSession({52});
        };
        LLFloaterIMSession::active_floater = &promotion;
        promotion.addP2PSessionParticipants({}, 0, {{24}});
        check(conference_started && !promotion.mSession && !promotion.mSessionInitialized,
              "Actual promotion closes direct session before asynchronous conference initialization");
        check(promotion.mQueuedMsgsForInit.array.empty() && !promotion.editor.read_only,
              "Promotion retires the direct initialization queue and releases the editor");
        check(promotion.mNativeIMOutgoing->value.asString() == "it" &&
              promotion.mNativeIMSource->value.asString() == "@auto" &&
              promotion.mNativeIMIncoming->value.asString() == "ko" &&
              promotion.mNativeIMIncomingEnabled->value.asBoolean(),
              "Direct-to-conference promotion transfers this conversation's language choices");
        complete(direct_request, "Stale direct translation");
        check(sends.empty(), "Pending direct translation cannot send into the replacement conference");
        check(promotion.translateOutgoingIM(promotion.editor.text),
              "Selected translated send stays consumed during the no-session promotion gap");
        check(sends.empty() && promotion.mQueuedMsgsForInit.array.empty(),
              "Promotion gap never queues an untranslated draft");
        promotion.owned_session.mSessionType = Session::ADHOC_SESSION;
        promotion.owned_session.mType = IM_SESSION_CONFERENCE_START;
        LLIMModel::instance().session = &promotion.owned_session;
        promotion.initIMSession({52});
        promotion.editor.enabled = true;
        promotion.translateOutgoingIM(promotion.editor.text);
        check(translations.back().source.empty() && translations.back().target == "it",
              "Initialized promoted conference uses the transferred outgoing choices");
        complete(translations.back().id, "Italian conference");
        check(sends.size() == 1 && sends[0].session == LLUUID{52} &&
              sends[0].dialog == IM_SESSION_CONFERENCE_START,
              "Promoted translated result routes through the new conference session");
        check(independent.mNativeIMOutgoing->value.asString() == "fr" &&
              independent.mNativeIMIncoming->value.asString() == "ja",
              "Promotion does not transfer language choices to another chat");
    }

    // Keep requests live while changing identity/generation without relying on
    // service cancellation. This reaches the callback's own stale-owner guards.
    for (const bool replace_id : {false, true})
    {
        resetBoundaries();
        LLFloaterIMSession chat;
        configure(chat, Session::GROUP_SESSION, {60});
        if (!enable(chat)) continue;
        chat.editor.text = "Generation draft";
        chat.translateOutgoingIM(chat.editor.text);
        const auto send_request = translations.back().id;
        receive(chat, {23}, "Generation incoming", 20);
        const auto receive_request = translations.back().id;
        if (replace_id) chat.mSessionID = {61};
        else ++chat.mSessionCloseGeneration;
        complete(send_request, "Wrong owner");
        complete(receive_request, "Wrong owner");
        check(sends.empty() && chat.reloads == 0 && chat.editor.text == "Generation draft",
              "Identity and close-generation guards reject both delayed send and receive results");
    }

    resetBoundaries();
    LLFloaterIMSession history;
    configure(history, Session::GROUP_SESSION);
    if (enable(history))
    {
        receive(history, {23}, "Repeated original", 5);
        const auto request = translations.back().id;
        // Server history can add an older identical row and renumber every
        // live index. The completion must still annotate the submitted row.
        LLSD older;
        older["index"] = 5;
        older["message"] = "Repeated original";
        older["from_id"] = LLUUID{23};
        history.mSession->mMsgs.front()["index"] = 15;
        history.mSession->mMsgs.push_front(older);
        complete(request, "Correct live annotation");
        check(!history.mSession->mMsgs.front().has("native_im_translation") &&
              history.mSession->mMsgs.back()["native_im_translation"].asString() == "Correct live annotation",
              "Server-history reindexing cannot redirect completion to an older identical row");
        complete(request, "Duplicate completion");
        check(history.reloads == 1 && history.mSession->mMsgs.back()["message"].asString() == "Repeated original",
              "Incoming completion is one-shot and preserves the original through history reindexing");
    }

    for (int blocked_state = 0; blocked_state < 5; ++blocked_state)
    {
        resetBoundaries();
        LLFloaterIMSession chat;
        configure(chat, Session::GROUP_SESSION, {70});
        if (!enable(chat)) continue;
        chat.editor.text = "Must remain draft";
        chat.translateOutgoingIM(chat.editor.text);
        const auto request = translations.back().id;
        switch (blocked_state)
        {
            case 0: chat.editor.text = "Programmatically changed draft"; break;
            case 1: gDisconnected = true; break;
            case 2: RlvActions::denied.insert({70}); break;
            case 3: chat.owned_session.mTextIMPossible = false; break;
            case 4: chat.editor.enabled = false; break;
        }
        complete(request, "Never send");
        check(sends.empty() && !chat.editor.text.empty() && !chat.editor.read_only,
              "Changed draft, disconnected, restricted or text-disabled group retains draft without sending");
    }

    resetBoundaries();
    LLFloaterIMSession queued;
    configure(queued, Session::ADHOC_SESSION);
    if (enable(queued))
    {
        queued.mSessionInitialized = false;
        queued.editor.text = "Before conference init";
        queued.translateOutgoingIM(queued.editor.text);
        complete(translations.back().id, "Translated before init");
        check(sends.empty() && queued.mQueuedMsgsForInit.array.size() == 1 &&
              queued.mQueuedMsgsForInit.array[0]["message"].asString() == "Translated before init" &&
              queued.mQueuedMsgsForInit.array[0]["local_original"].asString() == "Before conference init",
              "Uninitialized conference queues translated text with separate original metadata");
        queued.onClose(false);
        check(queued.mQueuedMsgsForInit.array.empty(), "Actual close discards queued translated conference text");
    }

    resetBoundaries();
    LLFloaterIMSession recursive;
    configure(recursive, Session::GROUP_SESSION);
    if (enable(recursive))
    {
        LLSD target;
        target["message"] = "Recursive identical original";
        target["from_id"] = LLUUID{23};
        target["native_im_translation_token"] = "before-callback";
        recursive.mSession->mMsgs.push_front(target);
        LLSD newer = target;
        newer["native_im_translation_token"] = "recursive-newer";
        recursive.mSession->mMsgs.push_front(newer);
        recursive.translateIncomingIM("Resident", {23}, "Recursive identical original", false, "before-callback");
        check(translations.size() == 1, "Incoming scheduling finds its token after a recursive message replaces the front row");
        if (!translations.empty()) complete(translations.back().id, "Correct recursive annotation");
        check(recursive.mSession->mMsgs.back()["native_im_translation"].asString() == "Correct recursive annotation" &&
              !recursive.mSession->mMsgs.front().has("native_im_translation"),
              "Recursive identical messages never steal another incoming request's annotation");
    }

    for (const auto dialog : {IM_SESSION_CONFERENCE_START, IM_SESSION_INVITE})
    {
        resetBoundaries();
        LLFloaterIMSession restricted;
        configure(restricted, Session::ADHOC_SESSION);
        restricted.mDialog = dialog;
        if (!enable(restricted)) continue;
        LLSpeaker self{gAgentID}, peer{{23}}, third{{24}};
        LLSpeakerMgr speakers;
        speakers.speakers = {&self, &peer, &third};
        restricted.owned_session.mSpeakers = &speakers;
        restricted.editor.text = "Restricted conference draft";
        RlvActions::denied.insert({24});
        check(restricted.translateOutgoingIM(restricted.editor.text) && translations.empty(),
              "Restricted third participant blocks outgoing conference translation before any request");
        RlvActions::denied.clear();
        restricted.translateOutgoingIM(restricted.editor.text);
        check(translations.size() == 1, "Ad-hoc incoming and outgoing session dialogs allow an unrestricted request");
        if (translations.empty()) continue;
        RlvActions::denied.insert({23});
        complete(translations.back().id, "Must not send");
        check(sends.empty() && restricted.editor.text == "Restricted conference draft",
              "Current conference participant restrictions are rechecked when native translation completes");
    }

    resetBoundaries();
    LLFloaterIMSession reentrant;
    configure(reentrant, Session::GROUP_SESSION);
    if (enable(reentrant))
    {
        reentrant.editor.text = "Original sent draft";
        reentrant.translateOutgoingIM(reentrant.editor.text);
        during_send = [&] {
            ++reentrant.mSessionCloseGeneration;
            reentrant.editor.text = "Replacement conversation draft";
        };
        complete(translations.back().id, "Sent before replacement");
        check(sends.size() == 1 && reentrant.editor.text == "Replacement conversation draft" && reentrant.updates == 0,
              "Synchronous model callback replacement prevents clearing or updating the replacement conversation");
    }

    resetBoundaries();
    LLFloaterIMSession rebound;
    configure(rebound, Session::GROUP_SESSION, {80});
    if (enable(rebound))
    {
        rebound.editor.text = "Same UUID old model draft";
        rebound.translateOutgoingIM(rebound.editor.text);
        const auto request = translations.back().id;
        receive(rebound, {23}, "Old model incoming", 40);
        const auto incoming_request = translations.back().id;
        const auto generation = rebound.mSessionCloseGeneration;
        rebound.initIMSession({80});
        check(rebound.mNativeIMSendRequest.pending() && rebound.mSessionCloseGeneration == generation,
              "Rebinding the exact same model retains the current operation");
        Session replacement;
        replacement.mSessionType = Session::GROUP_SESSION;
        replacement.mType = IM_SESSION_GROUP_START;
        LLIMModel::instance().session = &replacement;
        rebound.initIMSession({80});
        check(rebound.status == "native_im_cancelled" &&
              !rebound.mNativeIMSettingsPanel->getChild<LLButton>("native_im_cancel")->enabled,
              "Rebinding retires translating status and disables Cancel with the old request");
        complete(request, "Obsolete model result");
        complete(incoming_request, "Obsolete model result");
        check(sends.empty() && rebound.reloads == 0 && !rebound.editor.read_only &&
              rebound.mSession == &replacement && rebound.mSessionCloseGeneration > generation,
              "Actual same-UUID model replacement retires old send and receive generations");
        check(rebound.mNativeIMOutgoing->value.asString() == "fr" && rebound.mNativeIMIncoming->value.asString() == "ja",
              "Same-UUID replacement retains this conversation's language choices");
    }

    resetBoundaries();
    LLFloaterIMSession ordinary_gap;
    configure(ordinary_gap, Session::ADHOC_SESSION);
    ordinary_gap.mSession = nullptr;
    ordinary_gap.mSessionInitialized = false;
    LLIMModel::instance().session = nullptr;
    ordinary_gap.sendMsg("Ordinary untranslated initialization draft", "");
    check(sends.empty() && ordinary_gap.mQueuedMsgsForInit.array.size() == 1 &&
          ordinary_gap.mQueuedMsgsForInit.array[0]["message"].asString() == "Ordinary untranslated initialization draft",
          "Unrestricted ordinary send retains its original initialization queue during a null-model gap");
    RlvActions::allow = false;
    ordinary_gap.sendMsg("Restricted initialization draft", "Local original");
    check(ordinary_gap.mQueuedMsgsForInit.array.size() == 2 &&
          ordinary_gap.mQueuedMsgsForInit.array[1]["message"].asString() == "Blocked" &&
          ordinary_gap.mQueuedMsgsForInit.array[1]["local_original"].asString().empty(),
          "Restricted ordinary send with no model retains the existing blocked queue behavior");

    // Exercise the real manager owner of conference deduplication/reuse, not
    // a replacement startConference callback. Map/notification/registry effects
    // are captured boundaries; all branching and rebinding stays production.
    for (const bool computed_existing : {false, true})
    {
        resetBoundaries();
        LLFloaterIMSession previous, existing;
        configure(previous, Session::P2P_SESSION, {22});
        if (!enable(previous)) continue;
        configure(existing, Session::ADHOC_SESSION, {77});
        if (!enable(existing)) continue;
        existing.mNativeIMOutgoing->setValue("de");
        existing.mNativeIMSource->setValue("es");
        existing.mNativeIMIncoming->setValue("it");
        existing.mNativeIMIncomingEnabled->setValue(false);
        existing.owned_session.mSessionID = {77};
        auto& model = LLIMModel::instance();
        model.routed_sessions = true;
        model.sessions = {{{22}, &previous.owned_session}, {{77}, &existing.owned_session}};
        model.matched_conference = &existing.owned_session;
        LLFloaterIMSession::registry = {{{22}, &previous}, {{77}, &existing}};
        im_manager.next_session_id = computed_existing ? LLUUID{77} : LLUUID{500};
        previous.onClose(false);
        const auto selected = im_manager.addSession("Conference", IM_SESSION_CONFERENCE_START,
                                                    {23}, {{23}, {24}}, LLSD(), {22});
        check(selected == LLUUID{77} && model.new_sessions == 0 && im_manager.activated == 1,
              "Actual manager activates the existing conference rather than creating a duplicate");
        check(previous.mSessionID == LLUUID{22} && previous.rekeys == 0 && previous.mSession == nullptr &&
              LLFloaterIMSession::findInstance({22}) == &previous,
              "Existing conference selection never rekeys the old direct-chat floater");
        check(existing.mSession == &existing.owned_session && existing.mSessionID == LLUUID{77} &&
              existing.rekeys == 0 && existing.floater_initializations == 0 &&
              existing.mNativeIMOutgoing->getValue().asString() == "de" &&
              existing.mNativeIMSource->getValue().asString() == "es" &&
              existing.mNativeIMIncoming->getValue().asString() == "it" &&
              !existing.mNativeIMIncomingEnabled->getValue().asBoolean(),
              "Existing conference retains its independent source, send and receive choices");
        check(existing.owned_session.voice_initializations == 1 &&
              model.match_lookups == (computed_existing ? 0 : 1),
              "Actual manager uses participant dedup only when the computed session is absent");
    }

    resetBoundaries();
    LLFloaterIMSession newly_promoted;
    configure(newly_promoted, Session::P2P_SESSION, {22});
    if (enable(newly_promoted))
    {
        auto& model = LLIMModel::instance();
        model.routed_sessions = true;
        model.sessions[{22}] = &newly_promoted.owned_session;
        LLFloaterIMSession::registry[{22}] = &newly_promoted;
        newly_promoted.onClose(false);
        bool rekeyed_before_observers = false;
        during_new_session = [&] {
            rekeyed_before_observers = LLFloaterIMSession::findInstance({500}) == &newly_promoted &&
                newly_promoted.mSession == nullptr;
        };
        const auto selected = im_manager.addSession("New conference", IM_SESSION_CONFERENCE_START,
                                                    {23}, {{23}, {24}}, LLSD(), {22});
        check(selected == LLUUID{500} && model.new_sessions == 1 && im_manager.started == 1 &&
              rekeyed_before_observers,
              "New conference rekeys the retained floater before creation observers can duplicate it");
        check(newly_promoted.mSession == model.created_session.get() &&
              newly_promoted.mSessionID == selected && !newly_promoted.mIsP2PChat &&
              !newly_promoted.mSessionInitialized && newly_promoted.floater_initializations == 1,
              "Actual manager binds the new model and initializes its floater before returning");
        check(newly_promoted.mNativeIMOutgoing->getValue().asString() == "fr" &&
              newly_promoted.mNativeIMSource->getValue().asString() == "en" &&
              newly_promoted.mNativeIMIncoming->getValue().asString() == "ja" &&
              newly_promoted.mNativeIMIncomingEnabled->getValue().asBoolean(),
              "Only the explicit new conference carries the originating chat's language choices");
        newly_promoted.editor.text = "New conference initialization draft";
        newly_promoted.translateOutgoingIM(newly_promoted.editor.text);
        check(translations.size() == 1, "Immediately bound conference can translate before server initialization");
        if (!translations.empty()) complete(translations.back().id, "Translated new conference draft");
        check(sends.empty() && newly_promoted.mQueuedMsgsForInit.array.size() == 1 &&
              newly_promoted.mQueuedMsgsForInit.array[0]["message"].asString() == "Translated new conference draft" &&
              newly_promoted.mQueuedMsgsForInit.array[0]["local_original"].asString() == "New conference initialization draft",
              "New conference queues translated wire text and its original without an untranslated fallback");
    }

    for (const bool rebind_in_observer : {false, true})
    {
        resetBoundaries();
        LLFloaterIMSession interrupted;
        Session replacement;
        replacement.mSessionID = {88};
        replacement.mSessionType = Session::ADHOC_SESSION;
        replacement.mType = IM_SESSION_INVITE;
        configure(interrupted, Session::P2P_SESSION, {22});
        if (!enable(interrupted)) continue;
        auto& model = LLIMModel::instance();
        model.routed_sessions = true;
        model.sessions = {{{22}, &interrupted.owned_session}, {{88}, &replacement}};
        LLFloaterIMSession::registry[{22}] = &interrupted;
        interrupted.onClose(false);
        during_new_session = [&] {
            if (rebind_in_observer) interrupted.initIMSession({88});
            else interrupted.onClose(false);
        };
        im_manager.addSession("Interrupted conference", IM_SESSION_CONFERENCE_START,
                             {23}, {{23}, {24}}, LLSD(), {22});
        check(interrupted.floater_initializations == 0 &&
              (rebind_in_observer ? interrupted.mSession == &replacement && interrupted.mSessionID == LLUUID{88}
                                  : interrupted.mSession == nullptr && !model.sessions.contains({500})),
              "Observer close or session replacement prevents the manager from rebinding a retired floater");
        check(interrupted.mNativeIMOutgoing->getValue().asString() == "fr" &&
              interrupted.mNativeIMIncoming->getValue().asString() == "ja",
              "Observer retirement never overwrites retained language choices");
    }

    resetBoundaries();
    auto destroyed_during_creation = std::make_unique<LLFloaterIMSession>();
    configure(*destroyed_during_creation, Session::P2P_SESSION, {22});
    auto& destruction_model = LLIMModel::instance();
    destruction_model.routed_sessions = true;
    destruction_model.sessions[{22}] = &destroyed_during_creation->owned_session;
    LLFloaterIMSession::registry[{22}] = destroyed_during_creation.get();
    destroyed_during_creation->onClose(false);
    during_new_session = [&] { destroyed_during_creation.reset(); };
    const auto destruction_selected = im_manager.addSession("Destroyed conference", IM_SESSION_CONFERENCE_START,
                                                            {23}, {{23}, {24}}, LLSD(), {22});
    check(destruction_selected == LLUUID{500} && !destroyed_during_creation && destruction_model.new_sessions == 1,
          "Actual manager's weak handle tolerates floater destruction by a creation observer");

    std::cout << "Native IM actual session methods: " << checks << " checks, " << failures << " failures\n";
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
