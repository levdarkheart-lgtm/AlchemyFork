// PPD-684: production cleanup/callback/destructor bodies, controlled CEF boundary.
#include <iostream>
#include <string>
#include <vector>

#define LL_WINDOWS 0
int checks = 0, failures = 0;
#define CHECK(condition) do { ++checks; if (!(condition)) { ++failures; std::cerr << __LINE__ << ": " #condition "\n"; } } while (false)

struct LLPluginMessage {
    std::string message_class, name;
    LLPluginMessage(std::string c, std::string n): message_class(c), name(n) {}
};
struct Runtime { int owners = 0; };
struct Browser {
    Runtime& runtime;
    int close_requests = 0, releases = 0;
    explicit Browser(Runtime& shared): runtime(shared) {}
    void requestExit() { ++close_requests; }
    // Pinned Dullahan release() decrements the shared count when nonzero.
    void shutdown() { ++releases; if (runtime.owners) --runtime.owners; }
};
class MediaPluginCEF {
public:
    Browser* mCEFLib;
    bool mCEFInitialized;
    bool mCleanupRequested = false;
    bool mDeleteMe = false;
    std::vector<std::string> replies;
    MediaPluginCEF(Browser& browser, bool initialized): mCEFLib(&browser), mCEFInitialized(initialized) {}
    ~MediaPluginCEF();
    void requestExit();
    void onRequestExitCallback();
    void sendMessage(const LLPluginMessage& message) { replies.push_back(message.message_class + "/" + message.name); }
};

@request_exit@
@exit_callback@
@destructor@

int main() {
    // A loaded plugin may never receive media/init (or initialization may fail).
    // It must acknowledge cleanup immediately and never release a sibling's CEF.
    for (int repeated = 0; repeated != 2; ++repeated) {
        Runtime runtime{1}; Browser browser(runtime);
        {
            MediaPluginCEF plugin(browser, false);
            plugin.requestExit();
            CHECK(plugin.replies == std::vector<std::string>{"base/goodbye"});
            CHECK(plugin.mDeleteMe);
            CHECK(browser.close_requests == 0);
            if (repeated) {
                plugin.requestExit();
                plugin.onRequestExitCallback();
                CHECK(plugin.replies.size() == 1);
            }
        }
        CHECK(browser.releases == 0);
        CHECK(runtime.owners == 1);
    }
    // Real browser cleanup remains asynchronous: keep its runtime ownership
    // until OnBeforeClose delivers the callback and plugin destruction follows.
    {
        Runtime runtime{2}; Browser browser(runtime);
        {
            MediaPluginCEF plugin(browser, true);
            plugin.requestExit();
            CHECK(browser.close_requests == 1);
            CHECK(plugin.replies.empty());
            CHECK(!plugin.mDeleteMe);
            CHECK(runtime.owners == 2);
            plugin.requestExit();
            CHECK(browser.close_requests == 1);
            plugin.onRequestExitCallback();
            CHECK(plugin.replies == std::vector<std::string>{"base/goodbye"});
            CHECK(plugin.mDeleteMe);
            CHECK(browser.releases == 0);
            plugin.onRequestExitCallback();
            CHECK(plugin.replies.size() == 1);
        }
        CHECK(browser.releases == 1);
        CHECK(runtime.owners == 1);
    }
    std::cout << checks << " checks, " << failures << " failures\n";
    return failures ? 1 : 0;
}
