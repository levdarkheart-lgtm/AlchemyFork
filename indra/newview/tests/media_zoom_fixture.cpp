// Compiles the complete production methods, with only their external collaborators
// replaced. No CEF process, UI, account, graphics device or viewer state is created.
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#define LL_DEBUGS(category) std::ostringstream()
#define LL_ENDL '\n'

struct SavedSettings
{
    bool getBOOL(const char*) const { return false; }
};
constexpr SavedSettings gSavedSettings;
struct Directories
{
    std::string getCAFile() const { return "fixture-ca"; }
};
Directories directories;
Directories* gDirUtilp = &directories;

struct LLViewerMedia
{
    static LLViewerMedia* getInstance()
    {
        static LLViewerMedia instance;
        return &instance;
    }
    std::string getCurrentUserAgent() const { return "fixture"; }
};

struct LLPluginClassMedia
{
    enum EPriority { PRIORITY_UNLOADED, PRIORITY_NORMAL };
    int width = 64;
    int height = 32;
    double initial_zoom = 1.0;
    std::vector<double> zoom_messages;

    int getSetWidth() const { return width; }
    int getSetHeight() const { return height; }
    // The real plugin getter retains its initialization value; its runtime
    // set_page_zoom_factor only sends a message to the browser.
    double getZoomFactor() const { return initial_zoom; }
    void set_page_zoom_factor(double factor) { zoom_messages.push_back(factor); }
    void injectOpenIDCookie() {}
    void setDisableTimeout(bool) {}
    void setLoop(bool) {}
    void setAutoScale(bool) {}
    void setBrowserUserAgent(const std::string&) {}
    void focus(bool) {}
    void setBackgroundColor(int) {}
    void ignore_ssl_cert_errors(bool) {}
    void addCertificateFilePath(const std::string&) {}
    void clear_cache() {}
    void setDeleteOK(bool) {}
};

struct LLViewerMediaImpl
{
    std::unique_ptr<LLPluginClassMedia> mMediaSource;
    int mMediaWidth = 64;
    int mMediaHeight = 32;
    double mZoomFactor = 1.0;
    LLPluginClassMedia::EPriority mPriority = LLPluginClassMedia::PRIORITY_NORMAL;
    bool mMediaSourceFailed = false;
    bool mMediaLoop = false;
    bool mMediaAutoScale = false;
    bool mHasFocus = false;
    int mBackgroundColor = 0;
    bool mClearCache = false;
    bool mCleanBrowser = false;
    std::string mMimeType;
    std::string mCurrentMimeType;
    std::string mTarget;

    bool fail_creation = false;
    std::vector<double> creation_requests;
    bool initializePlugin(const std::string& media_type);
    void setPageZoomFactor(double factor);
    void destroyMediaSource() { mMediaSource.reset(); }
    void updateVolume() {}
};

// Model only the factory boundary: record the actual production method's zoom
// argument and create an external plugin with that initialization value.
LLPluginClassMedia* newSourceFromMediaType(const std::string&, LLViewerMediaImpl* owner,
                                         int width, int height, double zoom,
                                         const std::string&, bool)
{
    owner->creation_requests.push_back(zoom);
    if (owner->fail_creation) return nullptr;
    auto* plugin = new LLPluginClassMedia;
    plugin->width = width;
    plugin->height = height;
    plugin->initial_zoom = zoom;
    return plugin;
}

// @MEDIA_ZOOM_METHODS@

int main()
{
    int checks = 0;
    int failures = 0;
    const auto check = [&](bool passed, const char* description)
    {
        ++checks;
        if (!passed)
        {
            ++failures;
            std::cerr << "FAIL: " << description << '\n';
        }
    };

    LLViewerMediaImpl hidden;
    hidden.setPageZoomFactor(2.0);
    check(hidden.mZoomFactor == 2.0, "pre-navigation request is retained");
    check(!hidden.mMediaSource, "zoom request does not create a browser");
    hidden.setPageZoomFactor(2.0);
    check(hidden.creation_requests.empty(), "unchanged queued request creates no work");
    check(hidden.initializePlugin("text/html"), "hidden browser creation succeeds");
    check(hidden.creation_requests == std::vector<double>{2.0},
          "creation receives the requested zoom without a draw or hover");
    check(hidden.mMediaSource->zoom_messages.empty(), "creation needs no corrective message");
    hidden.setPageZoomFactor(2.0);
    check(hidden.mMediaSource->zoom_messages.empty(), "unchanged live request sends no message");
    hidden.setPageZoomFactor(1.25);
    hidden.setPageZoomFactor(1.25);
    check(hidden.mZoomFactor == 1.25, "later request becomes authoritative");
    check(hidden.mMediaSource->zoom_messages == std::vector<double>{1.25},
          "changed live request sends exactly one message");
    check(hidden.mMediaSource->getZoomFactor() == 2.0,
          "fixture preserves the real plugin getter's stale initialization value");
    hidden.mMediaSource->width = 117;
    hidden.mMediaSource->height = 83;
    check(hidden.initializePlugin("text/html"), "browser recreation succeeds");
    check(hidden.creation_requests == std::vector<double>({2.0, 1.25}),
          "recreation keeps the latest request rather than the old initialization value");
    check(hidden.mMediaSource->width == 117 && hidden.mMediaSource->height == 83,
          "recreation still preserves the previous requested dimensions");
    hidden.setPageZoomFactor(1.25);
    check(hidden.mMediaSource->zoom_messages.empty(), "recreated source needs no repeat");

    LLViewerMediaImpl deferred;
    deferred.mPriority = LLPluginClassMedia::PRIORITY_UNLOADED;
    deferred.setPageZoomFactor(1.5);
    deferred.setPageZoomFactor(2.0);
    check(!deferred.initializePlugin("text/html"), "unloaded browser stays unloaded");
    check(deferred.creation_requests.empty(), "unloaded request does not invoke factory");
    check(deferred.mZoomFactor == 2.0, "latest queued request survives deferred creation");
    deferred.mPriority = LLPluginClassMedia::PRIORITY_NORMAL;
    deferred.fail_creation = true;
    check(!deferred.initializePlugin("text/html"), "factory failure is retained");
    check(deferred.mMediaSourceFailed && !deferred.mMediaSource,
          "failed factory publishes no browser");
    check(deferred.mZoomFactor == 2.0, "factory failure preserves requested zoom");
    deferred.fail_creation = false;
    check(deferred.initializePlugin("text/html"), "factory retry succeeds");
    check(deferred.creation_requests == std::vector<double>({2.0, 2.0}),
          "retry receives the same latest requested zoom");
    check(!deferred.mMediaSourceFailed, "successful creation clears failure state");

    std::cout << "Media zoom: " << checks << " checks, " << failures << " failures\n";
    return failures == 0 ? 0 : 1;
}
