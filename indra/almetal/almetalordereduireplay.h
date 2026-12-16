/**
 * @file almetalordereduireplay.h
 * @brief Bounded, generation-owned UI operations for interpolation replay.
 *
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Alchemy Viewer Source Code
 * Copyright (C) 2026, Alchemy Viewer Project
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation;
 * version 2.1 of the License only.
 * $/LicenseInfo$
 */

#pragma once

#include "almetaluirenderer.h"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <type_traits>
#include <variant>
#include <vector>

// Records successfully encoded real UI work, not a second UI traversal. The
// caller supplies exact-generation leases and must reject any operation it
// cannot describe. An incomplete prefix must never be replayed as a complete G.
// This owner only checks lease identity; resource ranges and rendering validity
// remain the production renderer's checks. It never dereferences a resource.
class ALMetalOrderedUIReplay final
{
public:
    static constexpr std::size_t max_operations = 4096;

    struct DepthRect
    {
        ALMetalScissorRect rect{};
        bool restore = false;
        float clear_depth = 0.f;
        ALMetalCompareFunction compare = ALMetalCompareFunction::always;
    };

    using Operation = std::variant<ALMetalUIBatch, ALMetalHUDIndexedBatch, DepthRect>;

    ALMetalOrderedUIReplay()
    {
        mOperations.reserve(max_operations);
    }

    ALMetalOrderedUIReplay(const ALMetalOrderedUIReplay&) = delete;
    ALMetalOrderedUIReplay& operator=(const ALMetalOrderedUIReplay&) = delete;
    ALMetalOrderedUIReplay(ALMetalOrderedUIReplay&&) = delete;
    ALMetalOrderedUIReplay& operator=(ALMetalOrderedUIReplay&&) = delete;

    void reset() noexcept
    {
        mOperations.clear();
        mReason = nullptr;
    }

    bool record(const ALMetalUIBatch& batch) noexcept
    {
        if (!canAppend()) return false;
        if (!owns(batch.vertex_lease, batch.vertices))
            return fail("UI replay requires its exact vertex generation lease");
        if (batch.indices && !owns(batch.index_lease, batch.indices))
            return fail("UI replay requires its exact index generation lease");

        switch (batch.shader)
        {
            case ALMetalUIShader::textured:
            case ALMetalUIShader::solid_color:
            case ALMetalUIShader::alpha_mask_textured:
                if (!owns(batch.texture_lease, batch.texture))
                    return fail("UI replay requires its exact sampled texture generation lease");
                break;
            case ALMetalUIShader::vertex_color:
            case ALMetalUIShader::uniform_color:
            case ALMetalUIShader::alpha_mask_solid:
                break;
            default:
                return fail("UI replay has an unsupported UI shader");
        }

        mOperations.emplace_back(copy(batch));
        return true;
    }

    bool record(const ALMetalHUDIndexedBatch& batch) noexcept
    {
        if (!canAppend()) return false;
        if (!owns(batch.vertex_lease, batch.vertices) ||
            !owns(batch.index_lease, batch.indices))
            return fail("UI replay requires exact HUD geometry generation leases");
        if (batch.skin_palette || batch.skin_palette_float_count ||
            batch.skin_joint_count || batch.weight_offset ||
            batch.shader == ALMetalHUDShader::highlight_skinned ||
            batch.shader == ALMetalHUDShader::debug_skinned)
            return fail("Skinned HUD replay is not certified");

        bool debug = false;
        bool pbr = false;
        switch (batch.shader)
        {
            case ALMetalHUDShader::debug:
                debug = true;
                break;
            case ALMetalHUDShader::pbr_alpha:
            case ALMetalHUDShader::pbr_opaque:
                pbr = true;
                break;
            case ALMetalHUDShader::fullbright:
            case ALMetalHUDShader::fullbright_alpha_mask:
            case ALMetalHUDShader::fullbright_alpha:
            case ALMetalHUDShader::fullbright_shiny:
            case ALMetalHUDShader::emboss:
            case ALMetalHUDShader::highlight:
                break;
            default:
                return fail("UI replay has an unsupported HUD shader");
        }
        if (batch.texture_count > ALMetalHUDIndexedBatch::max_textures ||
            (debug ? batch.texture_count != 0 : batch.texture_count == 0))
            return fail("UI replay has an invalid HUD texture count");
        for (std::size_t index = 0; index < batch.texture_count; ++index)
            if (!owns(batch.texture_leases[index], batch.textures[index]))
                return fail("UI replay requires every sampled HUD texture generation lease");
        if ((pbr || batch.emissive_texture) &&
            !owns(batch.emissive_lease, batch.emissive_texture))
            return fail("UI replay requires its exact HUD emissive generation lease");

        mOperations.emplace_back(copy(batch));
        return true;
    }

    bool record(const DepthRect& operation) noexcept
    {
        if (!canAppend()) return false;
        mOperations.emplace_back(operation);
        return true;
    }

    // The reason must have static storage (a literal at the call site). Preserve
    // the first failure so later rejected draws do not hide the missing work.
    void reject(const char* literal) noexcept
    {
        if (!mReason)
            mReason = literal && *literal ? literal : "UI replay capture is incomplete";
    }

    bool complete() const noexcept { return mReason == nullptr; }
    const char* reason() const noexcept { return mReason ? mReason : ""; }
    const std::vector<Operation>& operations() const noexcept { return mOperations; }

private:
    static_assert(std::is_nothrow_move_constructible_v<Operation>);

    template <typename Resource>
    static bool owns(const std::shared_ptr<const Resource>& lease,
                     const Resource* binding) noexcept
    {
        // An alias of an empty shared_ptr can have get()!=nullptr without
        // owning anything. It cannot certify a resource generation.
        return binding && lease.get() == binding && lease.use_count() > 0;
    }

    bool fail(const char* literal) noexcept
    {
        reject(literal);
        return false;
    }

    bool canAppend() noexcept
    {
        if (!complete()) return false;
        return mOperations.size() < max_operations ||
            fail("UI replay operation limit exceeded");
    }

    static ALMetalSamplerDescriptor copySampler(const ALMetalSamplerDescriptor& source) noexcept
    {
        ALMetalSamplerDescriptor result;
        result.min_filter = source.min_filter;
        result.mag_filter = source.mag_filter;
        result.mip_filter = source.mip_filter;
        result.address_s = source.address_s;
        result.address_t = source.address_t;
        result.address_r = source.address_r;
        result.max_anisotropy = source.max_anisotropy;
        result.normalized_coordinates = source.normalized_coordinates;
        // label is diagnostic only. Copying an arbitrary label could allocate
        // for every operation despite the pre-reserved operation storage.
        return result;
    }

    static ALMetalUIBatch copy(const ALMetalUIBatch& source) noexcept
    {
        ALMetalUIBatch result;
        result.vertex_lease = source.vertex_lease;
        result.index_lease = source.index_lease;
        result.texture_lease = source.texture_lease;
        result.vertices = source.vertices;
        result.position_offset = source.position_offset;
        result.texcoord_offset = source.texcoord_offset;
        result.color_offset = source.color_offset;
        result.indices = source.indices;
        result.index_offset = source.index_offset;
        result.index_type = source.index_type;
        result.index_count = source.index_count;
        result.texture = source.texture;
        result.sample_linear_storage = source.sample_linear_storage;
        result.texture_premultiplied_color = source.texture_premultiplied_color;
        result.sampler = copySampler(source.sampler);
        result.matrices = source.matrices;
        result.blend = source.blend;
        result.depth = source.depth;
        result.depth_bias_slope = source.depth_bias_slope;
        result.depth_bias_units = source.depth_bias_units;
        result.cull_mode = source.cull_mode;
        result.viewport = source.viewport;
        result.scissor = source.scissor;
        result.shader = source.shader;
        result.primitive = source.primitive;
        result.vertex_count = source.vertex_count;
        result.text_shadow_mode = source.text_shadow_mode;
        result.minimum_alpha = source.minimum_alpha;
        std::copy(std::begin(source.solid_color), std::end(source.solid_color), result.solid_color);
        result.target_width = source.target_width;
        result.target_height = source.target_height;
        return result;
    }

    static ALMetalHUDIndexedBatch copy(const ALMetalHUDIndexedBatch& source) noexcept
    {
        ALMetalHUDIndexedBatch result;
        result.vertex_lease = source.vertex_lease;
        result.index_lease = source.index_lease;
        result.texture_leases = source.texture_leases;
        result.emissive_lease = source.emissive_lease;
        result.vertices = source.vertices;
        result.position_offset = source.position_offset;
        result.texcoord_offset = source.texcoord_offset;
        result.texcoord1_offset = source.texcoord1_offset;
        result.color_offset = source.color_offset;
        result.weight_offset = source.weight_offset;
        result.vertex_count = source.vertex_count;
        result.indices = source.indices;
        result.index_offset = source.index_offset;
        result.index_type = source.index_type;
        result.index_count = source.index_count;
        result.textures = source.textures;
        result.texture_count = source.texture_count;
        result.emissive_texture = source.emissive_texture;
        result.skin_palette = source.skin_palette;
        result.skin_palette_float_count = source.skin_palette_float_count;
        result.skin_joint_count = source.skin_joint_count;
        std::copy(std::begin(source.highlight_color), std::end(source.highlight_color), result.highlight_color);
        std::copy(std::begin(source.pbr_base_color_transform), std::end(source.pbr_base_color_transform), result.pbr_base_color_transform);
        std::copy(std::begin(source.pbr_emissive_transform), std::end(source.pbr_emissive_transform), result.pbr_emissive_transform);
        std::copy(std::begin(source.pbr_emissive_color), std::end(source.pbr_emissive_color), result.pbr_emissive_color);
        result.sampler = copySampler(source.sampler);
        result.matrices = source.matrices;
        result.blend = source.blend;
        result.depth = source.depth;
        result.viewport = source.viewport;
        result.scissor = source.scissor;
        result.shader = source.shader;
        result.minimum_alpha = source.minimum_alpha;
        result.depth_bias_slope = source.depth_bias_slope;
        result.depth_bias_units = source.depth_bias_units;
        result.double_sided = source.double_sided;
        result.target_width = source.target_width;
        result.target_height = source.target_height;
        return result;
    }

    std::vector<Operation> mOperations;
    const char* mReason = nullptr;
};
