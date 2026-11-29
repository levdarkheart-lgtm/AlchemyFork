// The generator inserts production policy bodies. No browser or viewer UI is started.
#include "linden_common.h"
#include "alregex.h"
#include "llsd.h"
#include "lluriparser.h"
#include "lluuid.h"

#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <string_view>

namespace
{
struct LLWeb
{
    enum { BROWSER_EXTERNAL_ONLY, BROWSER_INT_LL_EXT_OTHERS };
    static bool useExternalBrowser(const std::string&);
};

struct Settings
{
    U32 behavior = LLWeb::BROWSER_INT_LL_EXT_OTHERS;
    U32 getU32(std::string_view) const { return behavior; }
} gSavedSettings;

class LLMediaCtrl;

struct LLCommandHandler
{
    enum EUntrustedAccess { UNTRUSTED_ALLOW, UNTRUSTED_BLOCK, UNTRUSTED_CLICK_ONLY, UNTRUSTED_THROTTLE };
    static inline const std::string NAV_TYPE_CLICKED = "clicked";
    static inline const std::string NAV_TYPE_EXTERNAL = "external";

    virtual ~LLCommandHandler() = default;
    virtual bool canHandleUntrusted(const LLSD&, const LLSD&, LLMediaCtrl*, const std::string&) = 0;

    bool handle(const LLSD& params, const LLSD&, const std::string&, LLMediaCtrl*)
    {
        last_verb = params[1].asString();
        ++calls;
        return true;
    }

    std::string last_verb;
    int calls = 0;
};

struct LLAgentHandler final : LLCommandHandler
{
// @AGENT_POLICY@
};

enum { STATE_FIRST, STATE_STARTED };
struct LLStartUp
{
    static int getStartupState() { return STATE_STARTED; }
};
struct LLTimer
{
    static F64 getUptimeSeconds()
    {
        static F64 clock = 0.0;
        return clock += 10.0;
    }
};
constexpr F64 THROTTLE_PERIOD = 1.0;

struct LLCommandHandlerInfo
{
    LLCommandHandler::EUntrustedAccess mUntrustedBrowserAccess;
    LLCommandHandler* mHandler;
};

struct LLCommandHandlerRegistry
{
    bool dispatch(const std::string&, const LLSD&, const LLSD&, const std::string&,
                  LLMediaCtrl*, const std::string&, bool);

    void notifySlurlBlocked() { ++blocked; }
    void notifySlurlThrottled() { ++throttled; }

    std::map<std::string, LLCommandHandlerInfo> mMap;
    int blocked = 0;
    int throttled = 0;
};

struct Notification
{
    std::string name;
    LLSD payload;
    const std::string& getName() const { return name; }
    const LLSD& getPayload() const { return payload; }
};
using LLNotificationPtr = std::shared_ptr<const Notification>;

struct LLToastPanel
{
    static bool isNotificationContentTrusted(const LLNotificationPtr&);
};

struct TestAvatar {};
TestAvatar self_avatar, other_avatar;
TestAvatar* gAgentAvatarp = &self_avatar;

struct LLViewerObject
{
    TestAvatar* avatar = nullptr;
    TestAvatar* getAvatarAncestor() const { return avatar; }
};
struct ObjectList
{
    std::map<LLUUID, LLViewerObject> objects;
    LLViewerObject* findObject(const LLUUID& id)
    {
        const auto it = objects.find(id);
        return it == objects.end() ? nullptr : &it->second;
    }
} gObjectList;

bool isAgentAvatarValid() { return gAgentAvatarp != nullptr; }

// @PRODUCTION_BODIES@

int checks = 0;
int failures = 0;

void check(bool ok, std::string_view what)
{
    ++checks;
    if (!ok)
    {
        ++failures;
        std::cerr << "FAILED: " << what << '\n';
    }
}

void checkBrowserHosts()
{
    for (const char* url : {"https://lindenlab.com/", "https://support.SecondLife.COM/help",
                            "https://secondlife.io/", "https://secondlife.com:443/"})
    {
        check(!LLWeb::useExternalBrowser(url), url);
    }
    for (const char* url : {"https://example.test/", "https://secondlife.com.example.test/",
                            "https://example.test/secondlife.com",
                            "https://example.test/?site=secondlife.io", "https://secondlife-com/",
                            "https://sample-secondlife.com/"})
    {
        check(LLWeb::useExternalBrowser(url), url);
    }

    gSavedSettings.behavior = LLWeb::BROWSER_EXTERNAL_ONLY;
    check(LLWeb::useExternalBrowser("https://secondlife.com/"), "external-only preference");
    gSavedSettings.behavior = 2;
    check(LLWeb::useExternalBrowser("MAILTO:contact@example.test"), "mailto remains external");
    check(!LLWeb::useExternalBrowser("https://example.test/"), "internal preference");
}

void checkAgentPolicy()
{
    LLAgentHandler handler;
    LLCommandHandlerRegistry dispatcher;
    dispatcher.mMap.emplace("agent", LLCommandHandlerInfo{LLCommandHandler::UNTRUSTED_THROTTLE, &handler});

    auto dispatch = [&dispatcher](const char* verb, const std::string& navigation, bool trusted)
    {
        LLSD params = LLSD::emptyArray();
        params.append(LLUUID::null);
        params.append(verb);
        return dispatcher.dispatch("agent", params, LLSD(), "", nullptr, navigation, trusted);
    };
    for (const char* verb : {"mute", "unmute", "block", "unblock"})
    {
        const int before = handler.calls;
        check(dispatch(verb, LLCommandHandler::NAV_TYPE_CLICKED, false), "clicked block is handled");
        check(dispatch(verb, LLCommandHandler::NAV_TYPE_EXTERNAL, false), "external block is handled");
        check(handler.calls == before, verb);
        check(dispatch(verb, LLCommandHandler::NAV_TYPE_CLICKED, true), "trusted route is handled");
        check(handler.calls == before + 1 && handler.last_verb == verb, "trusted route reaches handler");
    }
    check(dispatcher.blocked == 8, "all untrusted state changes blocked");
    for (const char* verb : {"about", "inspect", "reportAbuse"})
    {
        const int before = handler.calls;
        check(dispatch(verb, "internal_redirect", false), verb);
        check(handler.calls == before + 1, "informational route reaches handler");
    }
    check(dispatcher.throttled == 0, "test has no throttle exclusions");
}

void checkNotificationPolicy()
{
    const LLUUID world("00000000-0000-0000-0000-000000000001");
    const LLUUID other("00000000-0000-0000-0000-000000000002");
    const LLUUID own("00000000-0000-0000-0000-000000000003");
    const LLUUID missing("00000000-0000-0000-0000-000000000004");
    gObjectList.objects = {{world, {}}, {other, {&other_avatar}}, {own, {&self_avatar}}};
    auto trusted = [](const char* name, const LLUUID& object)
    {
        LLSD payload;
        payload["object_id"] = object;
        return LLToastPanel::isNotificationContentTrusted(std::make_shared<Notification>(Notification{name, payload}));
    };
    check(!LLToastPanel::isNotificationContentTrusted({}), "missing notification");
    for (const char* type : {"ScriptDialog", "ScriptDialogGroup"})
    {
        check(!trusted(type, world), "world object");
        check(!trusted(type, other), "other attachment");
        check(trusted(type, own), "own attachment");
        check(!trusted(type, missing), "missing object");
        gAgentAvatarp = nullptr;
        check(!trusted(type, own), "no valid agent avatar");
        gAgentAvatarp = &self_avatar;
    }
    check(!trusted("LoadWebPage", own), "web-launch content is untrusted");
    check(trusted("OrdinaryViewerNotice", missing), "ordinary viewer notification");
}
}

int main()
{
    checkBrowserHosts();
    checkAgentPolicy();
    checkNotificationPolicy();
    std::cout << checks << " trust checks, " << failures << " failures\n";
    return failures != 0;
}
