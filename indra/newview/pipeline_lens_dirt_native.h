/**
 * @file pipeline_lens_dirt_native.h
 * @brief Cache the procedural Lens Dirt plate at the display source extent.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once

#include "../almetal/almetalworld.h"

inline const ALMetalRenderTarget* alMetalDisplayPostSource(
    const ALMetalRenderTarget* scene, const ALMetalRenderTarget* reconstructed)
{
    return reconstructed ? reconstructed : scene;
}

class ALMetalLensDirtPlate
{
public:
    // Early scheduling can detect a preference change before the current post
    // source exists. Resizing is checked against the actual source at preparation.
    bool needsRefresh(const ALMetalWorldLensDirtScene& settings) const
    {
        auto requested = settings;
        requested.width = mDescription.width;
        requested.height = mDescription.height;
        return mDescription.width == 0 || requested != mDescription;
    }

    bool prepare(ALMetalWorldGBufferRenderer& renderer,
                 const ALMetalWorldLensDirtScene& settings,
                 const ALMetalRenderTarget& display_source, std::string* error,
                 bool retry_missing = true)
    {
        const auto description = forSource(settings, display_source);
        if (description != mDescription || (retry_missing && !mPlate))
        {
            // renderLensDirt submits its own producer command. The plate can
            // survive an abandoned main-post transaction and be reused later.
            mPlate = renderer.renderLensDirt(description, error);
            mDescription = description;
        }
        return static_cast<bool>(mPlate);
    }

    const ALMetalTexture* textureFor(const ALMetalWorldLensDirtScene& settings,
                                     const ALMetalRenderTarget& display_source) const
    {
        return mPlate && mDescription == forSource(settings, display_source)
            ? mPlate->colorTexture(0) : nullptr;
    }

    bool hasPlate() const { return static_cast<bool>(mPlate); }
    void reset()
    {
        mPlate.reset();
        mDescription = {};
    }

private:
    static ALMetalWorldLensDirtScene forSource(ALMetalWorldLensDirtScene settings,
                                               const ALMetalRenderTarget& source)
    {
        settings.width = source.descriptor().width;
        settings.height = source.descriptor().height;
        return settings;
    }

    ALMetalWorldLensDirtScene mDescription;
    std::unique_ptr<ALMetalRenderTarget> mPlate;
};

// The display source is chosen after reconstruction preflight. Probes can
// produce color without owning a display consumer. Prepare only for an owner,
// then validate the plate against the actual source after reconstruction.
struct ALMetalDisplayPostInputs
{
    ALMetalDisplayPostInputs(const ALMetalRenderTarget* scene,
                            const ALMetalRenderTarget* reconstructed,
                            bool owns_display, bool lens_dirt_enabled)
        : source(alMetalDisplayPostSource(scene, reconstructed)),
          lens_dirt_required(owns_display && lens_dirt_enabled)
    {}

    bool prepareLensDirt(ALMetalLensDirtPlate& cache, ALMetalWorldGBufferRenderer& renderer,
                         const ALMetalWorldLensDirtScene& settings, bool hold,
                         bool retry_missing, std::string* error) const
    {
        if (!lens_dirt_required || !source || hold)
        {
            return true;
        }
        return cache.prepare(renderer, settings, *source, error, retry_missing);
    }

    const ALMetalTexture* lensDirtTexture(const ALMetalLensDirtPlate& cache,
                                         const ALMetalWorldLensDirtScene& settings,
                                         const ALMetalRenderTarget* actual_source) const
    {
        return lens_dirt_required && actual_source ? cache.textureFor(settings, *actual_source) : nullptr;
    }

    bool lensDirtReady(const ALMetalTexture* texture) const
    {
        return !lens_dirt_required || texture;
    }

    const ALMetalRenderTarget* source;
    bool lens_dirt_required;
};
