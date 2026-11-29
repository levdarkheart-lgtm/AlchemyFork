/**
 * @file world_view_scale_contract_fixture.cpp
 * @brief Exercise production sizing and picking without a window or GPU.
 * Copyright (C) 2026, Alchemy Viewer Project
 * Licensed under the GNU Lesser General Public License version 2.1 only.
 */
#include "linden_common.h"
#include "alrenderresourceinputs.h"
#include "llrect.h"
#include "v2math.h"
#include "v3math.h"

#include <array>
#include <functional>
#include <utility>
#include <vector>

namespace
{
int checks = 0;
int failures = 0;

void check(bool ok, const char* what)
{
    ++checks;
    if (!ok)
    {
        std::cerr << "FAIL: " << what << '\n';
        ++failures;
    }
}

bool close(F32 a, F32 b)
{
    return std::abs(a - b) < 0.000001f;
}

bool directionMatches(const LLVector3& a, const LLVector3& b)
{
    return close(a.mV[VX], b.mV[VX]) && close(a.mV[VY], b.mV[VY]) && close(a.mV[VZ], b.mV[VZ]);
}

struct LLViewerCamera
{
    static LLViewerCamera* getInstance()
    {
        static LLViewerCamera camera;
        return &camera;
    }

    F32 getView() const { return F_PI_BY_TWO; }
    LLVector3 getAtAxis() const { return LLVector3(1, 0, 0); }
    LLVector3 getLeftAxis() const { return LLVector3(0, 1, 0); }
    LLVector3 getUpAxis() const { return LLVector3(0, 0, 1); }

    void setViewHeightInPixels(S32 height) { pixel_height = height; ++height_updates; }
    void setAspect(F32 value) { aspect = value; ++aspect_updates; }

    S32 pixel_height = 0;
    F32 aspect = 0;
    int height_updates = 0;
    int aspect_updates = 0;
};

struct
{
    int invalidations = 0;
    void markRenderInputsDirty() { ++invalidations; }
} gPipeline;

struct LLViewerWindow
{
    void updateWorldViewRect(bool use_full_window);
    static LLRect calcScaledRect(const LLRect&, const LLVector2&);
    F32 getWorldViewAspectRatio() const;
    LLRect getWorldViewRectScaled() const;
    S32 getWorldViewHeightRaw() const;
    S32 getWorldViewWidthRaw() const;
    S32 getWorldViewHeightScaled() const;
    LLVector3 mouseDirectionGlobal(S32 x, S32 y) const;

    LLRect mWindowRectRaw;
    LLRect mWorldViewRectRaw;
    LLRect mWorldViewRectScaled;
    LLVector2 mDisplayScale{2.f, 2.f};
    std::function<void(LLRect, LLRect)> mOnWorldViewRectUpdated;
};

// @ACTUAL_WORLD_VIEW_METHODS@

auto resourceDimensions(const LLViewerWindow& window)
{
    using Inputs = ALRenderResourceInputs;
    using Mode = Inputs::MainResolutionMode;
    constexpr std::array modes{Mode::Native, Mode::MetalFX67, Mode::Temporal75, Mode::Aurora67};
    std::array<Inputs::MainViewDimensions, modes.size()> dimensions;
    Inputs inputs;
    inputs.mWidth = window.getWorldViewWidthRaw();
    inputs.mHeight = window.getWorldViewHeightRaw();
    for (size_t i = 0; i < modes.size(); ++i)
    {
        inputs.mMainResolutionMode = modes[i];
        dimensions[i] = inputs.mainViewDimensions();
    }
    return dimensions;
}
}

int main()
{
    LLViewerWindow window;
    auto& camera = *LLViewerCamera::getInstance();
    std::vector<std::pair<LLRect, LLRect>> signals;
    bool signal_observes_updated_geometry = true;
    window.mOnWorldViewRectUpdated = [&](LLRect old_rect, LLRect new_rect)
    {
        signal_observes_updated_geometry = signal_observes_updated_geometry &&
            window.getWorldViewRectScaled() == new_rect &&
            camera.pixel_height == window.getWorldViewHeightRaw() &&
            close(camera.aspect, window.getWorldViewAspectRatio());
        signals.emplace_back(old_rect, new_rect);
    };

    window.mWindowRectRaw = LLRect{40, 1240, 1640, 40};
    const LLRect at_retina_scale{20, 620, 820, 20};
    window.updateWorldViewRect(false);
    check(window.getWorldViewRectScaled() == at_retina_scale, "initial Retina world rectangle");
    check(signals.size() == 1 && signals.back() == std::pair{LLRect{}, at_retina_scale}, "initial notification");
    check(gPipeline.invalidations == 1 && camera.height_updates == 1 && camera.aspect_updates == 1,
          "initial raw size publishes native geometry");
    const auto initial_sizes = resourceDimensions(window);
    const auto initial_left = window.mouseDirectionGlobal(220, 470);
    const auto initial_right = window.mouseDirectionGlobal(620, 170);

    // The same raw screen points in 2.5x UI coordinates. None of them
    // require rounding, and the raw viewport and camera remain fixed.
    window.mDisplayScale = LLVector2{2.5f, 2.5f};
    const LLRect at_larger_scale{16, 496, 656, 16};
    window.updateWorldViewRect(false);
    check(window.getWorldViewRectScaled() == at_larger_scale, "UI-only change refreshes the scaled world rectangle");
    check(signals.size() == 2 && signals.back() == std::pair{at_retina_scale, at_larger_scale},
          "UI-only change signals old and new rectangles");
    check(gPipeline.invalidations == 1 && camera.height_updates == 1 && camera.aspect_updates == 1,
          "UI-only world update does not republish native geometry");
    check(resourceDimensions(window) == initial_sizes, "UI scale leaves native, spatial, temporal and Aurora sizes alone");
    check(directionMatches(window.mouseDirectionGlobal(336, 256), camera.getAtAxis()), "center pick ray follows UI scale");
    check(directionMatches(window.mouseDirectionGlobal(176, 376), initial_left), "upper-left pick ray follows UI scale");
    check(directionMatches(window.mouseDirectionGlobal(496, 136), initial_right), "lower-right pick ray follows UI scale");

    const auto notified = signals.size();
    const auto before_resize = window.getWorldViewRectScaled();
    window.updateWorldViewRect(true);
    check(signals.size() == notified && gPipeline.invalidations == 1 &&
          camera.height_updates == 1 && camera.aspect_updates == 1,
          "repeating geometry and scale is a no-op in full-window mode");

    window.mWindowRectRaw = LLRect{40, 1540, 2240, 40};
    const LLRect resized{16, 616, 896, 16};
    window.updateWorldViewRect(true);
    check(window.getWorldViewRectScaled() == resized && camera.pixel_height == 1500 && close(camera.aspect, 22.f / 15.f),
          "raw resize updates scaled coordinates, pixel height and camera aspect");
    check(signals.size() == notified + 1 && signals.back() == std::pair{before_resize, resized}, "raw resize notification");
    check(gPipeline.invalidations == 2 && resourceDimensions(window) != initial_sizes, "raw resize updates native resources");

    // Preserve the historical notification on a one-pixel raw resize
    // even when rounding means both scaled rectangles compare equal.
    ++window.mWindowRectRaw.mRight;
    window.updateWorldViewRect(true);
    check(signals.size() == notified + 2 && signals.back() == std::pair{resized, resized} && gPipeline.invalidations == 3,
          "raw resize still notifies when the rounded scaled rectangle is unchanged");
    check(signal_observes_updated_geometry, "signals run after raw camera geometry and scaled bounds are updated");
    std::cout << checks << " world-view scale checks, " << failures << " failures\n";
    return failures ? 1 : 0;
}
