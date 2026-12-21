/**
 * @file alnativeimtranslationecho_test.cpp
 * @brief Actual IM send body: translated packets and bilingual local echo.
 *
 * alnativeimtranslationecho_test.py inserts the production method unchanged.
 * The services below capture its network and model boundaries; they do not
 * reproduce its send, local-echo or formatting decisions.
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Copyright (C) 2026, Alchemy Viewer Project
 * Licensed under the GNU Lesser General Public License version 2.1 only.
 * $/LicenseInfo$
 */
#include "alnativeimtranslationpolicy.h"

#include <cstdint>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <list>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

using U8 = std::uint8_t;
using S32 = std::int32_t;
using U32 = std::uint32_t;
using U64 = std::uint64_t;
using F64 = double;
// @PRODUCTION_LIMITS@

enum EInstantMessage
{
    IM_NOTHING_SPECIAL, IM_GROUP_INVITATION, IM_INVENTORY_OFFERED,
    IM_SESSION_INVITE, IM_SESSION_P2P_INVITE, IM_SESSION_CONFERENCE_START,
    IM_SESSION_SEND, IM_LURE_USER, IM_GODLIKE_LURE_USER, IM_FRIENDSHIP_OFFERED,
    IM_SESSION_GROUP_START
};
constexpr U8 IM_ONLINE = 0;
constexpr U8 IM_OFFLINE = 1;

struct LLUUID
{
    int value = 0;
    bool notNull() const { return value != 0; }
    friend bool operator==(const LLUUID&, const LLUUID&) = default;
};

struct Packet
{
    LLUUID from, agent_session, recipient, chat;
    std::string text;
    U8 offline;
    EInstantMessage dialog;
};
struct Echo
{
    LLUUID chat, sender;
    std::string text;
    bool direct;
    std::string display;
    std::string token;
};
std::vector<Packet> packets;
std::vector<Echo> echoes;
std::vector<LLUUID> session_lookups, group_lookups;
struct ArgumentOwner
{
    LLUUID chat{22}, peer{23};
    std::string name = "Owned sender", text = "Owned original text";
};
std::unique_ptr<ArgumentOwner> argument_owner;
std::vector<std::string> split_pieces;
std::string split_input;
std::size_t split_budget = 0;
char split_token = '\0';
int split_calls = 0;
int sends = 0;
bool remove_session_on_echo = false;
bool remove_arguments_on_echo = false;
bool gDisconnected = false;
int checks = 0;
int failures = 0;
std::function<void()> during_receive;
F64 seconds = 100;
struct LLTimer { static F64 getTotalSeconds() { return seconds; } };
const std::string SYSTEM_FROM = "System", INTERACTIVE_SYSTEM_FROM = "Interactive System";
struct Settings { bool translate = false; bool getBOOL(const char*) const { return translate; } } gSavedSettings;
int global_translations = 0;
int translateSuccess = 0, translateFailure = 0, _1 = 0, _2 = 0;
namespace boost { template <class... Args> int bind(Args&&...) { return 0; } }
struct LLTranslate
{
    static std::string getTranslateLanguage() { return "en"; }
    template <class... Args> static void translateMessage(Args&&...) { ++global_translations; }
};
struct LLFloater { virtual ~LLFloater() = default; };
template <class T> struct LLHandle { T* pointer; T* get() const { return pointer; } };
struct Key { LLUUID id; LLUUID asUUID() const { return id; } };
struct LLFloaterIMSession : LLFloater
{
    inline static LLFloaterIMSession* current = nullptr;
    bool native = false;
    LLUUID chat{22};
    U64 generation = 0;
    int incoming = 0;
    std::vector<std::string> tokens;
    std::string incoming_name, incoming_text;
    LLUUID incoming_sender;
    static LLFloaterIMSession* findInstance(const LLUUID&) { return current; }
    bool usesNativeIMTranslation() const { return native; }
    LLHandle<LLFloater> getHandle() { return {this}; }
    U64 getNativeIMSessionGeneration() const { return generation; }
    Key getKey() const { return {chat}; }
    void translateIncomingIM(const std::string& name, const LLUUID& sender, const std::string& text, bool,
                             const std::string& token = {})
    {
        ++incoming;
        tokens.push_back(token);
        incoming_name = name;
        incoming_text = text;
        incoming_sender = sender;
    }
};

void check(bool condition, const char* description)
{
    ++checks;
    if (!condition)
    {
        ++failures;
        std::cerr << "FAIL: " << description << '\n';
    }
}

struct Agent
{
    bool region = true;
    LLUUID getID() const { return {11}; }
    LLUUID getSessionID() const { return {12}; }
    const Agent* getRegion() const { return region ? this : nullptr; }
    void sendReliableMessage() { ++sends; }
} gAgent;
const LLUUID gAgentID{11};
void* gMessageSystem = nullptr;

void pack_instant_message(void*, const LLUUID& from, bool,
                          const LLUUID& agent_session, const LLUUID& recipient,
                          const char*, const char* text, U8 offline,
                          EInstantMessage dialog, const LLUUID& chat)
{
    packets.push_back({from, agent_session, recipient, chat, text, offline, dialog});
}

// A controlled splitter boundary, not a second copy of the UTF-8 algorithm.
// Cases supply complete UTF-8 pieces and verify which input the real sender
// submitted, then observe each resulting packet. Splitter correctness itself
// belongs to llcommon's existing string tests.
void utf8str_split(std::list<std::string>& output, std::string_view input,
                   std::size_t budget, char token)
{
    ++split_calls;
    split_input = input;
    split_budget = budget;
    split_token = token;
    output.assign(split_pieces.begin(), split_pieces.end());
}

struct LLAgentUI
{
    static void buildFullname(std::string& name) { name = "Local Resident"; }
};
struct LLRelationship
{
    bool online = true;
    bool isOnline() const { return online; }
};
struct LLAvatarTracker
{
    LLRelationship buddy;
    bool known = true;
    static LLAvatarTracker& instance() { static LLAvatarTracker tracker; return tracker; }
    const LLRelationship* getBuddyInfo(const LLUUID&) const { return known ? &buddy : nullptr; }
};
struct LLMuteList
{
    enum { AR_IM };
    static LLMuteList* getInstance() { static LLMuteList list; return &list; }
    void autoRemove(const LLUUID&, int) {}
};
struct LLIMSpeakerMgr
{
    void speakerChatted(const LLUUID&) {}
    void setSpeakerTyping(const LLUUID&, bool) {}
};
struct LLGroupMgr
{
    static LLGroupMgr* getInstance() { static LLGroupMgr manager; return &manager; }
    const void* getGroupData(const LLUUID& id) const { group_lookups.push_back(id); return nullptr; }
};
struct LLRecentPeople
{
    static LLRecentPeople& instance() { static LLRecentPeople recent; return recent; }
    void add(const LLUUID&) {}
};
struct LLIMModel
{
    struct LLIMSession
    {
        bool group = false;
        bool adhoc = false;
        U64 mNativeIMNextMessage = 0;
        std::vector<LLUUID> mInitialTargetIDs{{23}};
        bool isGroupSessionType() const { return group; }
        bool isP2PSessionType() const { return !group && !adhoc; }
        struct NativeIMSentEcho { std::string text, localEcho; F64 expires; };
        std::list<NativeIMSentEcho> mNativeIMSentEchoes;
        void recordNativeIMSentMessage(const std::string&, const std::string&);
        bool consumeNativeIMSentEcho(const std::string&, std::string&);
    };
    std::unique_ptr<LLIMSession> session = std::make_unique<LLIMSession>();

    static LLIMModel* getInstance() { static LLIMModel model; return &model; }
    static LLIMModel& instance() { return *getInstance(); }
    LLIMSession* findIMSession(const LLUUID& id) { session_lookups.push_back(id); return session.get(); }
    LLIMSpeakerMgr* getSpeakerManager(const LLUUID&) { static LLIMSpeakerMgr manager; return &manager; }
    static void addSpeakersToRecent(const LLUUID&) {}
    void addMessage(const LLUUID& chat, const std::string&, const LLUUID& sender,
                    const std::string& text)
    {
        echoes.push_back({chat, sender, text, false, {}, {}});
    }
    void processAddingMessage(const LLUUID& chat, const std::string&, const LLUUID& sender,
                              const std::string& text, bool = true, bool = false, std::uint32_t = 0,
                              const std::string& display = {}, const std::string& token = {})
    {
        echoes.push_back({chat, sender, text, true, display, token});
        if (remove_session_on_echo) session.reset();
        if (remove_arguments_on_echo) argument_owner.reset();
        if (during_receive) during_receive();
    }
    static void sendMessage(const std::string&, const LLUUID&, const LLUUID&,
                            EInstantMessage, const std::string& = {});
    void receiveMessage(const LLUUID&, const std::string&, const LLUUID&, const std::string&,
                        bool = true, bool = false, U32 = 0);
};

// @PRODUCTION_QUEUE_BODIES@

// @PRODUCTION_RECEIVE_BODY@

// @PRODUCTION_SEND_BODY@

void reset()
{
    packets.clear(); echoes.clear(); split_pieces.clear(); split_input.clear();
    session_lookups.clear(); group_lookups.clear(); argument_owner.reset();
    split_budget = 0; split_token = '\0'; split_calls = 0; sends = 0;
    remove_session_on_echo = false;
    remove_arguments_on_echo = false;
    seconds = 100;
    gSavedSettings.translate = false;
    global_translations = 0;
    LLFloaterIMSession::current = nullptr;
    during_receive = {};
    gDisconnected = false;
    gAgent.region = true;
    LLAvatarTracker::instance().known = true;
    LLAvatarTracker::instance().buddy.online = true;
    LLIMModel::getInstance()->session = std::make_unique<LLIMModel::LLIMSession>();
}

void shortSend(std::string_view original, std::string_view target,
               std::string_view local, bool direct)
{
    reset();
    LLIMModel::sendMessage(std::string(target), {22}, {23}, IM_NOTHING_SPECIAL, std::string(original));
    check(packets.size() == 1, "Short IM packs exactly one packet");
    check(sends == 1, "Short IM dispatches exactly one packet");
    check(split_calls == 0, "Short IM never invokes the splitter");
    if (!packets.empty())
    {
        check(packets.front().text == target, "Recipient gets exactly the translated bytes");
        check(packets.front().chat == LLUUID{22}, "Recipient packet retains the chat UUID");
        check(packets.front().recipient == LLUUID{23}, "Recipient packet retains the peer UUID");
        check(packets.front().dialog == IM_NOTHING_SPECIAL, "Ordinary P2P wire dialog is unchanged");
    }
    check(echoes.size() == 1, "Sent IM produces exactly one local echo");
    if (!echoes.empty())
    {
        check(echoes.front().text == local, "Local echo shows expected original and bracket translation");
        check(echoes.front().direct == direct, "Bilingual local echo bypasses the global translator");
        check(echoes.front().chat == LLUUID{22} && echoes.front().sender == gAgentID,
              "Local echo retains session and self identity");
    }
}

int main()
{
    shortSend("Hello", "こんにちは", "Hello\n[こんにちは]", true);
    shortSend("", "Ordinary text", "Ordinary text", false);
    shortSend("OK", "OK", "OK", true);
    shortSend("/me waves", "/me 挨拶する", "/me waves\n[挨拶する]", true);
    shortSend("/me's hat", "/me's 帽子", "/me's hat\n[s 帽子]", true);
    shortSend("/me waves", "/me'別の形式", "/me waves\n[/me'別の形式]", true);
    shortSend(std::string(5000, 'q'), "短い", std::string(5000, 'q') + "\n[短い]", true);
    shortSend("First line\nSecond line", "翻訳", "First line\nSecond line\n[翻訳]", true);
    shortSend("こんにちは 👋", "Bonjour 👋", "こんにちは 👋\n[Bonjour 👋]", true);
    shortSend("See https://example.com/a?b=1#c and `x[y]`", "https://example.com/a?b=1#c と `x[y]` を参照",
              "See https://example.com/a?b=1#c and `x[y]`\n[https://example.com/a?b=1#c と `x[y]` を参照]", true);

    reset();
    std::string first, second;
    for (int i = 0; i < 200; ++i) { first += "日"; second += "本"; }
    const std::string translated = first + second;
    const std::string original = "ORIGINAL_ONLY_LOCAL";
    split_pieces = {first, second};
    LLIMModel::sendMessage(translated, {22}, {23}, IM_NOTHING_SPECIAL, original);
    check(translated.size() > MAX_MSG_STR_LEN, "UTF-8 fixture exercises the long-wire path");
    check(split_calls == 1 && split_input == translated, "Only translated text enters the UTF-8 splitter");
    check(split_budget == MAX_MSG_STR_LEN && split_token == ' ', "Existing transport split policy is unchanged");
    check(packets.size() == 2 && sends == 2, "Every controlled UTF-8 piece is packed and dispatched once");
    if (packets.size() == 2)
    {
        check(packets[0].text == first && packets[1].text == second, "UTF-8 pieces retain their exact bytes");
        check(packets[0].text.find(original) == std::string::npos &&
              packets[1].text.find(original) == std::string::npos, "Original never enters a split packet");
    }
    check(echoes.size() == 1, "Split wire text has one complete local echo");
    if (!echoes.empty())
    {
        check(echoes[0].text == original + "\n[" + translated + "]", "Local echo retains complete translation across packet boundaries");
        check(echoes[0].direct, "Split bilingual local echo bypasses global translation");
    }

    reset();
    LLAvatarTracker::instance().buddy.online = false;
    LLIMModel::sendMessage("送信", {22}, {23}, IM_NOTHING_SPECIAL, "Original");
    check(packets.size() == 1 && packets[0].offline == IM_OFFLINE, "Offline-recipient routing is unchanged");

    for (const auto dialog : {IM_SESSION_P2P_INVITE, IM_SESSION_CONFERENCE_START})
    {
        reset();
        LLIMModel::sendMessage("Wire only", {22}, {23}, dialog, "Local original");
        check(packets.size() == 1 && packets[0].text == "Wire only", "Nonordinary dialog still transmits only target text");
        check(packets.size() == 1 && packets[0].dialog == IM_SESSION_SEND, "Existing server-echo dialog mapping is unchanged");
        check(echoes.empty(), "Server-echo dialogs do not gain duplicate local echoes");
    }

    reset();
    LLIMModel::sendMessage("Global target", {22}, {}, IM_NOTHING_SPECIAL, "Local original");
    check(packets.size() == 1 && packets[0].text == "Global target", "Null-recipient wire text is unchanged");
    check(echoes.empty(), "Null recipient does not gain a local P2P echo");

    reset();
    remove_session_on_echo = true;
    LLIMModel::sendMessage("翻訳", {22}, {23}, IM_NOTHING_SPECIAL, "Original");
    check(packets.size() == 1 && sends == 1, "Callback-close retains the already sent packet");
    check(echoes.size() == 1 && echoes[0].text == "Original\n[翻訳]",
          "Callback-close produces one correct bilingual echo");
    check(!LLIMModel::getInstance()->session, "Local echo can synchronously remove the session");

    reset();
    argument_owner = std::make_unique<ArgumentOwner>();
    remove_arguments_on_echo = true;
    LLIMModel::sendMessage("翻訳", argument_owner->chat, argument_owner->peer,
                          IM_NOTHING_SPECIAL, "Original");
    check(!argument_owner, "Local echo can synchronously destroy the owner of argument UUIDs");
    check(packets.size() == 1 && packets[0].chat == LLUUID{22} && packets[0].recipient == LLUUID{23},
          "Callback argument-owner deletion retains the sent routing IDs");
    check(!session_lookups.empty() && session_lookups.back() == LLUUID{22},
          "Post-echo session lookup retains the original owned ID");
    check(!group_lookups.empty() && group_lookups.back() == LLUUID{23},
          "Post-echo peer lookup retains the original owned ID");

    for (const auto dialog : {IM_SESSION_GROUP_START, IM_SESSION_CONFERENCE_START, IM_SESSION_INVITE, IM_SESSION_SEND})
    {
        reset();
        auto* model = LLIMModel::getInstance();
        model->session->group = dialog == IM_SESSION_GROUP_START;
        model->session->adhoc = !model->session->group;
        LLIMModel::sendMessage("送信", {42}, {}, dialog, "Original only local");
        check(packets.size() == 1 && packets[0].chat == LLUUID{42} &&
              packets[0].recipient == LLUUID{} && packets[0].dialog == IM_SESSION_SEND &&
              packets[0].text == "送信", "Group and conference dialogs send translated text to their exact session UUID");
        check(echoes.empty(), "Group and conference send waits for the server echo without adding a duplicate");
        // Turning native settings off must not discard display metadata for an
        // already transmitted message or feed it to the global translator.
        gSavedSettings.translate = true;
        model->receiveMessage({42}, "Local Resident", gAgentID, "送信");
        check(echoes.size() == 1 && echoes[0].text == "送信" &&
              echoes[0].display == "Original only local\n[送信]" && echoes[0].chat == LLUUID{42},
              "Returned group self echo preserves raw history text and separate bilingual display metadata");
        check(global_translations == 0, "Pending self-echo metadata works after per-chat native settings are disabled");
        check(model->session->mNativeIMSentEchoes.empty(), "Returned self echo consumes pending display metadata exactly once");
    }

    reset();
    auto* model = LLIMModel::getInstance();
    model->session->group = true;
    LLFloaterIMSession floater;
    floater.native = true;
    LLFloaterIMSession::current = &floater;
    LLIMModel::sendMessage("Identical target", {22}, {}, IM_SESSION_GROUP_START, "First original");
    LLIMModel::sendMessage("Identical target", {22}, {}, IM_SESSION_GROUP_START, "Second original");
    model->receiveMessage({22}, "Other Resident", {23}, "Identical target");
    check(echoes.size() == 1 && echoes[0].display.empty() && floater.incoming == 1,
          "Identical text from another participant does not consume our pending self-echo metadata");
    model->receiveMessage({22}, "Local Resident", gAgentID, "Identical target");
    model->receiveMessage({22}, "Local Resident", gAgentID, "Identical target");
    check(echoes.size() == 3 && echoes[1].display == "First original\n[Identical target]" &&
          echoes[2].display == "Second original\n[Identical target]",
          "Repeated identical translated sends match their own original wording in send order");
    check(model->session->mNativeIMSentEchoes.empty(), "Duplicate targets each retire one pending self echo");
    model->receiveMessage({22}, SYSTEM_FROM, {23}, "System text");
    model->receiveMessage({22}, INTERACTIVE_SYSTEM_FROM, {23}, "Interactive system text");
    check(floater.incoming == 1, "Named system messages bypass native incoming scheduling");

    reset();
    model = LLIMModel::getInstance();
    model->session->adhoc = true;
    std::string first_piece, last_piece;
    for (int i = 0; i < 200; ++i) { first_piece += "日"; last_piece += "本"; }
    split_pieces = {first_piece, last_piece};
    LLIMModel::sendMessage(first_piece + last_piece, {43}, {}, IM_SESSION_CONFERENCE_START, "Full original");
    check(packets.size() == 2 && packets[0].text == first_piece && packets[1].text == last_piece,
          "Split conference packets carry only the controlled translated UTF-8 fragments");
    model->receiveMessage({43}, "Local Resident", gAgentID, first_piece);
    model->receiveMessage({43}, "Local Resident", gAgentID, last_piece);
    check(echoes.size() == 2 && echoes[0].text == first_piece && echoes[1].text == last_piece &&
          echoes[0].display == "Full original\n[" + first_piece + "]" && echoes[1].display == last_piece,
          "Split conference self echoes retain raw fragments and display the complete original once");

    reset();
    model = LLIMModel::getInstance();
    model->session->group = true;
    LLIMModel::sendMessage("Old target", {22}, {}, IM_SESSION_GROUP_START, "Old original");
    seconds += 61;
    model->receiveMessage({22}, "Local Resident", gAgentID, "Old target");
    check(echoes.size() == 1 && echoes[0].text == "Old target" && echoes[0].display.empty() &&
          model->session->mNativeIMSentEchoes.empty(), "Expired self echo cannot attach a stale original to a later matching message");

    reset();
    model = LLIMModel::getInstance();
    model->session->group = true;
    LLIMModel::sendMessage("Replacement target", {22}, {}, IM_SESSION_GROUP_START, "Previous session original");
    model->session = std::make_unique<LLIMModel::LLIMSession>();
    model->session->group = true;
    model->receiveMessage({22}, "Local Resident", gAgentID, "Replacement target");
    check(echoes.size() == 1 && echoes[0].display.empty(),
          "Recreated model session never inherits a prior session's pending bilingual echo");

    reset();
    model = LLIMModel::getInstance();
    model->session->group = true;
    LLIMModel::sendMessage("Reserved self echo", {22}, {}, IM_SESSION_GROUP_START, "Reserved original");
    model->receiveMessage({22}, SYSTEM_FROM, gAgentID, "Reserved self echo");
    model->receiveMessage({22}, INTERACTIVE_SYSTEM_FROM, gAgentID, "Reserved self echo");
    model->receiveMessage({22}, "Region sender", gAgentID, "Reserved self echo", true, true);
    check(echoes.size() == 3 && echoes[0].display.empty() && echoes[1].display.empty() && echoes[2].display.empty(),
          "System and region rows with self identity cannot consume pending translated self echoes");
    model->receiveMessage({22}, "Local Resident", gAgentID, "Reserved self echo");
    check(echoes.size() == 4 && echoes[3].display == "Reserved original\n[Reserved self echo]",
          "Only the subsequent live resident self echo receives the retained original");

    reset();
    model = LLIMModel::getInstance();
    model->session->group = true;
    for (int i = 0; i < 130; ++i)
        LLIMModel::sendMessage("Target " + std::to_string(i), {22}, {}, IM_SESSION_GROUP_START, "Original " + std::to_string(i));
    check(model->session->mNativeIMSentEchoes.size() <= 128,
          "Unreturned group server echoes have a bounded metadata lifetime and count");
    model->receiveMessage({22}, "Local Resident", gAgentID, "Target 0");
    model->receiveMessage({22}, "Local Resident", gAgentID, "Target 129");
    check(echoes.size() == 2 && echoes[0].display.empty() && echoes[1].display == "Original 129\n[Target 129]",
          "Pending echo bound retires oldest originals while keeping the newest sent message");

    for (const bool disconnected : {false, true})
    {
        reset();
        model = LLIMModel::getInstance();
        model->session->group = true;
        gDisconnected = disconnected;
        gAgent.region = disconnected;
        LLIMModel::sendMessage("Unsent target", {22}, {}, IM_SESSION_GROUP_START, "Unsent original");
        check(model->session->mNativeIMSentEchoes.empty(),
              "Disconnected or regionless sends do not reserve original text for a future matching echo");
    }

    reset();
    model = LLIMModel::getInstance();
    model->session->group = true;
    LLFloaterIMSession listener_owner;
    listener_owner.native = true;
    LLFloaterIMSession::current = &listener_owner;
    during_receive = [&] { ++listener_owner.generation; };
    model->receiveMessage({22}, "Other Resident", {23}, "Callback closes chat");
    check(echoes.size() == 1 && listener_owner.incoming == 0,
          "Synchronous model listener close prevents incoming scheduling on the reused floater");

    reset();
    model = LLIMModel::getInstance();
    model->session->group = true;
    LLFloaterIMSession recursive_owner;
    recursive_owner.native = true;
    LLFloaterIMSession::current = &recursive_owner;
    bool recursive_inserted = false;
    during_receive = [&] {
        if (recursive_inserted) return;
        recursive_inserted = true;
        check(!echoes.back().token.empty(), "Actual model assigns incoming row identity before synchronous listeners");
        model->receiveMessage({22}, "Other Resident", {23}, "Recursive identical body");
    };
    model->receiveMessage({22}, "Other Resident", {23}, "Recursive identical body");
    check(echoes.size() == 2 && !echoes[0].token.empty() && echoes[0].token != echoes[1].token &&
          recursive_owner.tokens == std::vector<std::string>{echoes[1].token, echoes[0].token},
          "Recursive identical incoming messages retain distinct pre-listener tokens through native scheduling");

    reset();
    model = LLIMModel::getInstance();
    model->session->group = true;
    LLFloaterIMSession surviving_floater;
    surviving_floater.native = true;
    LLFloaterIMSession::current = &surviving_floater;
    argument_owner = std::make_unique<ArgumentOwner>();
    remove_arguments_on_echo = true;
    model->receiveMessage(argument_owner->chat, argument_owner->name,
                          argument_owner->peer, argument_owner->text);
    check(!argument_owner && surviving_floater.incoming == 1 &&
          surviving_floater.incoming_name == "Owned sender" && surviving_floater.incoming_sender == LLUUID{23} &&
          surviving_floater.incoming_text == "Owned original text",
          "Incoming model listener can delete argument owner before scheduling with owned routing and text");

    std::cout << "Native IM actual send body: " << checks << " checks, " << failures << " failures\n";
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
