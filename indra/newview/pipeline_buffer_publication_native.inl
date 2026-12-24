/**
 * @file pipeline_buffer_publication_native.inl
 * @brief Native buffer publication capture bodies shared with actual-owner tests.
 *
 * $LicenseInfo:firstyear=2005&license=viewerlgpl$
 * Second Life Viewer Source Code
 * Copyright (C) 2010, Linden Research, Inc.
 *
 * Alchemy Viewer Source Code
 * Copyright © 2026, Rye <rye@alchemyviewer.org>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation;
 * version 2.1 of the License only.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
 *
 * Linden Research, Inc., 945 Battery Street, San Francisco, CA  94111  USA
 * $/LicenseInfo$
 */

#include "pipeline_source_policy_native.inl"

void LLPipeline::captureMetalWorldGBufferBatch(const LLDrawInfo& params,
                                               bool batch_textures, bool editable)
{
    if (!mMetalWorldSimpleCapture ||
        !mMetalWorldSimpleCapture->frame_active ||
        !mMetalWorldSimpleCapture->pass_active)
    {
        return;
    }
    MetalWorldSimpleCapture& capture = *mMetalWorldSimpleCapture;
    if (!capture.complete || !params.mCount)
    {
        return;
    }
    // Legacy glow has a deliberately smaller vertex contract and is captured
    // directly by its native draw-pool enumerator.
    if (capture.legacy_glow)
    {
        return;
    }
    LLVertexBuffer* buffer = params.mVertexBuffer.get();
    if (capture.water_exclusion)
    {
        if (!buffer ||
            !buffer->hasDataType(LLVertexBuffer::TYPE_VERTEX) ||
            !buffer->prepareMetalBuffers(true))
        {
            capture.markIncomplete(__LINE__);
            capture.clearDraws();
            return;
        }
        LLMatrix4a modelview;
        LLMatrix4a modelview_projection;
        buildMetalWorldDrawMatrices(
            params, modelview, modelview_projection);
        // Build directly in the retained vector. A failed field/resource
        // check below clears the transaction before returning, so no partial
        // record can reach the renderer.
        ALMetalWorldSimpleBatch& batch = capture.batches.emplace_back();
        capture.retainGeometry(*buffer);
        batch.vertices = buffer->getMetalVertexBuffer();
        batch.position_offset = buffer->getOffset(
            LLVertexBuffer::TYPE_VERTEX);
        batch.vertex_count = buffer->getNumVerts();
        batch.indices = buffer->getMetalIndexBuffer();
        batch.index_offset = static_cast<std::size_t>(params.mOffset) *
                             buffer->getIndexStride();
        batch.index_type = buffer->getIndexStride() == 4
            ? ALMetalIndexType::uint32 : ALMetalIndexType::uint16;
        batch.index_count = params.mCount;
        batch.water_exclusion = true;
        std::memcpy(batch.modelview_projection,
                    modelview_projection.getF32ptr(),
                    sizeof(batch.modelview_projection));
        std::memcpy(batch.modelview, modelview.getF32ptr(),
                    sizeof(batch.modelview));
        return;
    }
    captureMetalPublishedWorldBatch(params, 0, batch_textures, editable);
}

void LLPipeline::captureMetalPublishedWorldBatch(const LLDrawInfo& params, U32 family, bool indexed, bool editable)
try
{
    if (!mMetalWorldSimpleCapture || !mMetalWorldSimpleCapture->frame_active ||
        !mMetalWorldSimpleCapture->pass_active) return;
    auto& capture = *mMetalWorldSimpleCapture;
    if (!capture.complete || !params.mCount) return;
    const auto selected = ALSceneSourcePolicyNative::select(params, family, indexed, editable,
        capture);
    const auto& flavor = selected.flavor;
#ifdef AL_VIEWER_PROBE_PREPARATION
    if (outsideProbeFace(capture,params,family,false,&flavor)) return;
    if (auto* p=ALProbePreparation::current) ++p->lookups;
#endif
    const bool ordinary_animated = selected.ordinary_animated;
    ALScenePublicationNative::WorldLease source;
    const ALMetalWorldSimpleBatch* prototype=nullptr;
#ifdef AL_VIEWER_PROBE_PREPARATION
    ALProbePreparation::Producer key{};
    prototype=tryProbeRecipe(params,flavor,capture,key);
#endif
    if (!prototype)
    {
        source=ALScenePublicationNative::world(params,flavor,sNativeSceneSources,
            sNativeSceneSerial,gFrameCount,capture.animated_compilation_budget);
        if (!source || !source.owner->native_tuple)
        {
            ++capture.scene_source_failures;
            capture.last_scene_source_failure=source.failure;
            capture.markIncomplete(__LINE__); capture.clearDraws(); return;
        }
        prototype=source.prototype;
#ifdef AL_VIEWER_PROBE_PREPARATION
        if (key.id && !source.reused && key==probeProducer(params,flavor))
            storeProbeRecipe(key,source);
#endif
    }
    if (!source || source.reused) ++capture.scene_source_hits; else ++capture.scene_source_builds;
    LLMatrix4a modelview, inverse_modelview, modelview_projection;
#ifdef AL_VIEWER_PROBE_PREPARATION
    if (auto* p=ALProbePreparation::current) p->warm+=source.reused;
    if (probeTransforms && capture.direct_probe_scene_active && !capture.rigged)
    {
        if (!probeTransforms->get(params,modelview,inverse_modelview,modelview_projection))
        { capture.markIncomplete(__LINE__); capture.clearDraws(); return; }
    }
    else
#endif
    if (!buildMetalWorldDrawMatrices(params, modelview, inverse_modelview, modelview_projection))
    { capture.markIncomplete(__LINE__); capture.clearDraws(); return; }
    if (source)
    {
#ifdef AL_VIEWER_PROBE_PREPARATION
        if (auto* p=ALProbePreparation::current) ++p->retains;
#endif
        capture.world_resources->retain(source.owner->native_tuple);
    }
    if (ALProbeIntervention::audit) ALScenePublicationNative::observeBatchLeases(*prototype);
    ALMetalWorldViewMatrices view;
    std::memcpy(view.modelview_projection, modelview_projection.getF32ptr(), sizeof(view.modelview_projection));
    std::memcpy(view.modelview, modelview.getF32ptr(), sizeof(view.modelview));
    std::memcpy(view.texture_matrix, prototype->texture_matrix, sizeof(view.texture_matrix));
    const F32* inverse = inverse_modelview.getF32ptr();
    const F32* values = modelview.getF32ptr();
    for (U32 column = 0; column < 3; ++column)
        for (U32 row = 0; row < 3; ++row)
        {
            view.normal_matrix[column][row] = inverse[row * 4 + column];
            view.rigged_normal_matrix[column][row] = values[column * 4 + row];
        }
    const bool indexed_source = family == 0
        ? indexed && params.mTextureList.size() > 1 : indexed;
    if (!indexed_source && params.mTextureMatrix &&
        (!gCubeSnapshot || mHeroProbeManager.isMirrorPass()))
        std::memcpy(view.texture_matrix, params.mTextureMatrix->mMatrix, sizeof(view.texture_matrix));
    std::shared_ptr<const ALMetalAttachmentPaletteRecord> palette;
    if(capture.rigged)
    {
        palette=params.mAvatar->updateSkinInfoMatrixPalette(params.mSkinInfo).getMetalAttachmentPalette();
        if(!palette)
        {capture.markIncomplete(__LINE__);capture.clearDraws();return;}
    }
    if(source && capture.tryCaptureAnimatedSource(params,source,flavor,view,palette,ordinary_animated))return;
    auto& batch = capture.batches.emplace_back(*prototype);
    batch.temporal_instance_id=params.metalSourcePublication()->identity();
    batch.temporal_generation=params.mVertexBuffer->nativePublication().publishedRevision();
    std::memcpy(batch.modelview_projection, view.modelview_projection, sizeof(batch.modelview_projection));
    std::memcpy(batch.modelview, view.modelview, sizeof(batch.modelview));
    std::memcpy(batch.normal_matrix, view.normal_matrix, sizeof(batch.normal_matrix));
    std::memcpy(batch.rigged_normal_matrix, view.rigged_normal_matrix, sizeof(batch.rigged_normal_matrix));
    std::memcpy(batch.texture_matrix, view.texture_matrix, sizeof(batch.texture_matrix));
    // View policy is finalized by the PBR-alpha decorator, after alpha/blend
    // facts exist; it must never be inherited from the immutable prototype.
    batch.temporal_animated_alpha_filtering = false;

    if (capture.rigged)
    {
        capture.retainCpu(palette);
        batch.skin_palette_record = palette.get();
        batch.skin_palette = palette->data();
        batch.skin_palette_float_count = palette->size();
        batch.skin_joint_count = palette->jointCount();
    }
}
catch (const std::bad_alloc&)
{
    if (mMetalWorldSimpleCapture)
    {
        mMetalWorldSimpleCapture->markIncomplete(__LINE__);
        mMetalWorldSimpleCapture->clearDraws();
    }
}
