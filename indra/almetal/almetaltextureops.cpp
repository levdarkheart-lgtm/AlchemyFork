/**
 * @file almetaltextureops.cpp
 * @brief Cached GPU texture transforms used by production resource owners.
 *
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Alchemy Viewer Source Code
 * Copyright (C) 2026, Alchemy Viewer Project
 * $/LicenseInfo$
 */

#include "almetaltextureops.h"

#include "almetalpipeline.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <limits>
#include <utility>
#include <vector>

namespace
{
    void setError(std::string* destination, const std::string& message)
    {
        if (destination)
        {
            *destination = message;
        }
    }
}

std::unique_ptr<ALMetalTexture> alMetalCreateUnormTexture2D(
    const ALMetalDevice& device,
    std::uint32_t width,
    std::uint32_t height,
    std::uint32_t components,
    std::uint32_t component_bytes,
    const void* pixels,
    const std::string& label,
    std::string* error)
{
    if (!pixels || width == 0 || height == 0 ||
        components < 1 || components > 4 ||
        (component_bytes != 1 && component_bytes != 2))
    {
        setError(error,
                 "Metal unorm 2D upload requires non-empty 8/16-bit input "
                 "with one to four components");
        return nullptr;
    }

    constexpr std::size_t max_size = std::numeric_limits<std::size_t>::max();
    if (width > max_size / height)
    {
        setError(error, "Metal unorm 2D dimensions overflow host size");
        return nullptr;
    }
    const std::size_t pixel_count =
        static_cast<std::size_t>(width) * height;
    if (pixel_count > max_size / (4u * component_bytes))
    {
        setError(error, "Metal unorm 2D byte count overflows host size");
        return nullptr;
    }

    const void* upload_pixels = pixels;
    std::vector<std::uint8_t> expanded;
    if (components != 4)
    {
        expanded.resize(pixel_count * 4u * component_bytes);
        const auto* source = static_cast<const std::uint8_t*>(pixels);
        for (std::size_t pixel = 0; pixel < pixel_count; ++pixel)
        {
            std::uint8_t* destination = expanded.data() +
                pixel * 4u * component_bytes;
            std::memcpy(destination,
                        source + pixel * components * component_bytes,
                        components * component_bytes);
            if (components < 3)
            {
                std::memset(destination + components * component_bytes, 0,
                            (3u - components) * component_bytes);
            }
            std::memset(destination + 3u * component_bytes, 0xff,
                        component_bytes);
        }
        upload_pixels = expanded.data();
    }

    ALMetalTextureDescriptor descriptor;
    descriptor.format = component_bytes == 2
        ? ALMetalPixelFormat::rgba16_unorm
        : ALMetalPixelFormat::rgba8_unorm;
    descriptor.width = width;
    descriptor.height = height;
    descriptor.storage = ALMetalStorageMode::private_gpu;
    descriptor.usage = ALMetalTextureUsage::shader_read;
    descriptor.label = label;
    auto texture = ALMetalTexture::create(device, descriptor, error);
    auto command = texture
        ? device.makeCommandBuffer(label + " upload", error)
        : nullptr;
    const std::size_t bytes_per_row =
        static_cast<std::size_t>(width) * 4u * component_bytes;
    if (!command ||
        !texture->upload(*command, 0, 0, {}, upload_pixels, bytes_per_row,
                         error) ||
        !command->commit(error))
    {
        return nullptr;
    }
    return texture;
}

std::unique_ptr<ALMetalTexture> alMetalCreateUnormVolumeArray(
    const ALMetalDevice& device,
    std::uint32_t edge,
    std::uint32_t components,
    std::uint32_t component_bytes,
    const void* pixels,
    const std::string& label,
    std::string* error)
{
    if (!pixels || edge == 0 || (components != 3 && components != 4) ||
        (component_bytes != 1 && component_bytes != 2))
    {
        setError(error,
                 "Metal unorm volume upload requires non-empty 8/16-bit "
                 "RGB or RGBA input");
        return nullptr;
    }

    constexpr std::size_t max_size = std::numeric_limits<std::size_t>::max();
    if (edge > max_size / edge ||
        static_cast<std::size_t>(edge) * edge > max_size / edge)
    {
        setError(error, "Metal unorm volume dimensions overflow host size");
        return nullptr;
    }
    const std::size_t voxel_count =
        static_cast<std::size_t>(edge) * edge * edge;
    if (voxel_count > max_size / (4u * component_bytes))
    {
        setError(error, "Metal unorm volume byte count overflows host size");
        return nullptr;
    }

    const void* upload_pixels = pixels;
    std::vector<std::uint8_t> expanded;
    if (components == 3)
    {
        expanded.resize(voxel_count * 4u * component_bytes);
        const auto* source = static_cast<const std::uint8_t*>(pixels);
        for (std::size_t voxel = 0; voxel < voxel_count; ++voxel)
        {
            std::uint8_t* destination = expanded.data() +
                voxel * 4u * component_bytes;
            std::memcpy(destination,
                        source + voxel * 3u * component_bytes,
                        3u * component_bytes);
            std::memset(destination + 3u * component_bytes, 0xff,
                        component_bytes);
        }
        upload_pixels = expanded.data();
    }

    ALMetalTextureDescriptor descriptor;
    descriptor.type = ALMetalTextureType::texture_2d_array;
    descriptor.format = component_bytes == 2
        ? ALMetalPixelFormat::rgba16_unorm
        : ALMetalPixelFormat::rgba8_unorm;
    descriptor.width = edge;
    descriptor.height = edge;
    descriptor.array_length = edge;
    descriptor.storage = ALMetalStorageMode::private_gpu;
    descriptor.usage = ALMetalTextureUsage::shader_read;
    descriptor.label = label;
    auto texture = ALMetalTexture::create(device, descriptor, error);
    auto command = texture
        ? device.makeCommandBuffer(label + " upload", error)
        : nullptr;
    if (!command)
    {
        return nullptr;
    }

    const std::size_t bytes_per_texel = 4u * component_bytes;
    const std::size_t bytes_per_row = edge * bytes_per_texel;
    const std::size_t bytes_per_slice = edge * bytes_per_row;
    const auto* source = static_cast<const std::uint8_t*>(upload_pixels);
    for (std::uint32_t slice = 0; slice < edge; ++slice)
    {
        if (!texture->upload(*command, 0, slice, {},
                             source + slice * bytes_per_slice,
                             bytes_per_row, error))
        {
            return nullptr;
        }
    }
    if (!command->commit(error))
    {
        return nullptr;
    }
    return texture;
}

struct ALMetalTextureResampler::Impl
{
    struct Pipeline
    {
        ALMetalPixelFormat format = ALMetalPixelFormat::invalid;
        bool flip_y = false;
        std::unique_ptr<ALMetalRenderPipeline> state;
    };

    const ALMetalDevice* device = nullptr;
    std::unique_ptr<ALMetalShaderLibrary> library;
    std::unique_ptr<ALMetalSamplerState> sampler;
    std::vector<Pipeline> pipelines;
    std::uint64_t shader_generation = 0;

    std::unique_ptr<ALMetalRenderPipeline> makePipeline(
        const ALMetalShaderLibrary& shader_library,
        ALMetalPixelFormat format, bool flip_y, std::string* error)
    {
        ALMetalRenderPipelineDescriptor descriptor;
        descriptor.library = &shader_library;
        descriptor.vertex_function = "almetal_resample_vertex";
        descriptor.fragment_function = flip_y
            ? "almetal_resample_flip_y_fragment"
            : "almetal_resample_fragment";
        descriptor.colors[0].format = format;
        descriptor.label = flip_y
            ? "Alchemy exact texture-row-flip pipeline"
            : "Alchemy bilinear texture-resample pipeline";
        return ALMetalRenderPipeline::create(*device, descriptor, error);
    }

    ALMetalRenderPipeline* pipeline(ALMetalPixelFormat format, bool flip_y,
                                    std::string* error)
    {
        const auto generation = ALMetalShaderLibrary::builtinReloadGeneration();
        if (shader_generation != generation)
        {
            auto candidate_library = ALMetalShaderLibrary::loadBuiltin(*device, error);
            if (!candidate_library) return nullptr;
            std::vector<Pipeline> candidates;
            bool requested = false;
            for (const Pipeline& entry : pipelines)
            {
                auto state = makePipeline(*candidate_library, entry.format, entry.flip_y, error);
                if (!state) return nullptr;
                candidates.push_back({entry.format, entry.flip_y, std::move(state)});
                requested |= entry.format == format && entry.flip_y == flip_y;
            }
            if (!requested)
            {
                auto state = makePipeline(*candidate_library, format, flip_y, error);
                if (!state) return nullptr;
                candidates.push_back({format, flip_y, std::move(state)});
            }
            // Previously encoded native commands retain their pipeline states.
            // Publish the complete used variant set only after every build succeeds.
            library = std::move(candidate_library);
            pipelines = std::move(candidates);
            shader_generation = generation;
        }
        for (Pipeline& entry : pipelines)
        {
            if (entry.format == format && entry.flip_y == flip_y)
            {
                return entry.state.get();
            }
        }
        auto state = makePipeline(*library, format, flip_y, error);
        if (!state)
        {
            return nullptr;
        }
        pipelines.push_back({format, flip_y, std::move(state)});
        return pipelines.back().state.get();
    }
};

ALMetalTextureResampler::ALMetalTextureResampler(std::unique_ptr<Impl> impl)
: mImpl(std::move(impl))
{
}

ALMetalTextureResampler::~ALMetalTextureResampler() = default;

std::uint64_t ALMetalTextureResampler::shaderReloadGeneration() const noexcept
{
    return mImpl ? mImpl->shader_generation : 0;
}

std::unique_ptr<ALMetalTextureResampler> ALMetalTextureResampler::create(
    const ALMetalDevice& device,
    std::string* error)
{
    auto impl = std::make_unique<Impl>();
    impl->device = &device;
    impl->shader_generation = ALMetalShaderLibrary::builtinReloadGeneration();
    impl->library = ALMetalShaderLibrary::loadBuiltin(device, error);
    if (!impl->library)
    {
        return nullptr;
    }

    ALMetalSamplerDescriptor sampler_descriptor;
    sampler_descriptor.min_filter = ALMetalSamplerFilter::linear;
    sampler_descriptor.mag_filter = ALMetalSamplerFilter::linear;
    sampler_descriptor.mip_filter = ALMetalSamplerMipFilter::none;
    sampler_descriptor.address_s = ALMetalSamplerAddressMode::clamp_to_edge;
    sampler_descriptor.address_t = ALMetalSamplerAddressMode::clamp_to_edge;
    sampler_descriptor.address_r = ALMetalSamplerAddressMode::clamp_to_edge;
    sampler_descriptor.label = "Alchemy bilinear texture-resample sampler";
    impl->sampler = ALMetalSamplerState::create(device, sampler_descriptor, error);
    if (!impl->sampler)
    {
        return nullptr;
    }
    return std::unique_ptr<ALMetalTextureResampler>(
        new ALMetalTextureResampler(std::move(impl)));
}

bool ALMetalTextureResampler::supports(ALMetalPixelFormat format) noexcept
{
    switch (format)
    {
        case ALMetalPixelFormat::r8_unorm:
        case ALMetalPixelFormat::rg8_unorm:
        case ALMetalPixelFormat::rgba8_unorm:
        case ALMetalPixelFormat::rgba8_unorm_srgb:
        case ALMetalPixelFormat::bgra8_unorm:
        case ALMetalPixelFormat::bgra8_unorm_srgb:
        case ALMetalPixelFormat::r16_unorm:
        case ALMetalPixelFormat::r16_float:
        case ALMetalPixelFormat::rg16_float:
        case ALMetalPixelFormat::rgba16_unorm:
        case ALMetalPixelFormat::rgba16_float:
        case ALMetalPixelFormat::r32_float:
        case ALMetalPixelFormat::rg32_float:
        case ALMetalPixelFormat::rgba32_float:
        case ALMetalPixelFormat::rgb10a2_unorm:
        case ALMetalPixelFormat::rg11b10_float:
            return true;
        default:
            // Integer and compressed textures cannot be linearly filtered.
            return false;
    }
}

bool ALMetalTextureResampler::encode(ALMetalCommandBuffer& command_buffer,
                                     const ALMetalTexture& source,
                                     const ALMetalTexture& destination,
                                     bool flip_y,
                                     std::string* error)
{
    return encodeInternal(command_buffer, source, destination, flip_y, nullptr, error);
}

bool ALMetalTextureResampler::encodeFlippedInto(ALMetalCommandBuffer& command_buffer,
                                                const ALMetalTexture& source,
                                                const ALMetalTexture& destination,
                                                const ALMetalClearColor& padding,
                                                std::string* error)
{
    return encodeInternal(command_buffer, source, destination, true, &padding, error);
}

bool ALMetalTextureResampler::encodeInternal(ALMetalCommandBuffer& command_buffer,
                                            const ALMetalTexture& source,
                                            const ALMetalTexture& destination,
                                            bool flip_y,
                                            const ALMetalClearColor* padding,
                                            std::string* error)
{
    if (!mImpl || !mImpl->device)
    {
        setError(error, "Metal texture resampler is unavailable");
        return false;
    }
    const ALMetalTextureDescriptor& source_descriptor = source.descriptor();
    const ALMetalTextureDescriptor& destination_descriptor = destination.descriptor();
    if (source_descriptor.type != ALMetalTextureType::texture_2d ||
        destination_descriptor.type != ALMetalTextureType::texture_2d ||
        source_descriptor.format != destination_descriptor.format ||
        !supports(source_descriptor.format))
    {
        setError(error, "Metal texture resample requires matching filterable 2D formats");
        return false;
    }
    const bool different_extents = source_descriptor.width != destination_descriptor.width ||
                                   source_descriptor.height != destination_descriptor.height;
    if (flip_y && different_extents &&
        (!padding || source_descriptor.width > destination_descriptor.width ||
         source_descriptor.height > destination_descriptor.height))
    {
        setError(error, padding
            ? "Metal texture row flip source exceeds destination dimensions"
            : "Metal texture row flip requires matching dimensions");
        return false;
    }
    if (!alMetalHasUsage(source_descriptor.usage, ALMetalTextureUsage::shader_read) ||
        !alMetalHasUsage(destination_descriptor.usage, ALMetalTextureUsage::render_target))
    {
        setError(error, "Metal texture resample usage must permit source sampling and destination rendering");
        return false;
    }

    ALMetalRenderPassColorConfig color;
    color.load = ALMetalLoadAction::dont_care;
    color.store = ALMetalStoreAction::store;
    if (padding && different_extents)
    {
        color.load = ALMetalLoadAction::clear;
        color.clear = *padding;
    }
    const ALMetalPixelFormat render_format = alMetalLinearFormat(
        destination_descriptor.format);
    auto pass = ALMetalRenderPass::createForColorAttachment(
        *mImpl->device, destination.nativeLinearHandle(), render_format,
        color, destination.resourceView(), error);
    if (!pass)
    {
        return false;
    }
    ALMetalRenderPipeline* pipeline =
        mImpl->pipeline(render_format, flip_y, error);
    if (!pipeline)
    {
        return false;
    }
    auto encoder = ALMetalRenderEncoder::begin(
        command_buffer, *pass, "Alchemy bilinear texture resample", error);
    if (!encoder)
    {
        return false;
    }

    const auto width = flip_y ? source_descriptor.width : destination_descriptor.width;
    const auto height = flip_y ? source_descriptor.height : destination_descriptor.height;
    const ALMetalViewport viewport{
        0.0,
        0.0,
        static_cast<double>(width),
        static_cast<double>(height),
        0.0,
        1.0,
    };
    const ALMetalScissorRect scissor{
        0,
        0,
        width,
        height,
    };
    return encoder->setPipeline(*pipeline, error) &&
           encoder->setFragmentTextureLinear(0, &source, error) &&
           (flip_y ||
            encoder->setFragmentSampler(0, mImpl->sampler.get(), error)) &&
           encoder->setViewport(viewport, error) &&
           encoder->setScissor(scissor, error) &&
           encoder->setCullMode(ALMetalCullMode::none, error) &&
           encoder->draw(ALMetalPrimitiveType::triangle, 0, 3, 1, error) &&
           encoder->end(error);
}

struct ALMetalNormalMapGenerator::Impl
{
    const ALMetalDevice* device = nullptr;
    std::unique_ptr<ALMetalShaderLibrary> library;
    std::unique_ptr<ALMetalSamplerState> sampler;
    std::unique_ptr<ALMetalRenderPipeline> pipeline;
    std::uint64_t shader_generation = 0;
};

ALMetalNormalMapGenerator::ALMetalNormalMapGenerator(
    std::unique_ptr<Impl> impl)
: mImpl(std::move(impl))
{
}

ALMetalNormalMapGenerator::~ALMetalNormalMapGenerator() = default;

std::uint64_t ALMetalNormalMapGenerator::shaderReloadGeneration() const noexcept
{
    return mImpl ? mImpl->shader_generation : 0;
}

std::unique_ptr<ALMetalNormalMapGenerator>
ALMetalNormalMapGenerator::create(const ALMetalDevice& device,
                                  std::string* error)
{
    auto impl = std::make_unique<Impl>();
    impl->device = &device;
    impl->shader_generation = ALMetalShaderLibrary::builtinReloadGeneration();
    impl->library = ALMetalShaderLibrary::loadBuiltin(device, error);
    if (!impl->library)
    {
        return nullptr;
    }

    ALMetalSamplerDescriptor sampler_descriptor;
    sampler_descriptor.min_filter = ALMetalSamplerFilter::linear;
    sampler_descriptor.mag_filter = ALMetalSamplerFilter::linear;
    sampler_descriptor.mip_filter = ALMetalSamplerMipFilter::none;
    sampler_descriptor.address_s = ALMetalSamplerAddressMode::repeat;
    sampler_descriptor.address_t = ALMetalSamplerAddressMode::repeat;
    sampler_descriptor.address_r = ALMetalSamplerAddressMode::repeat;
    sampler_descriptor.label = "Alchemy legacy bump-map generator sampler";
    impl->sampler = ALMetalSamplerState::create(
        device, sampler_descriptor, error);
    if (!impl->sampler)
    {
        return nullptr;
    }

    ALMetalRenderPipelineDescriptor pipeline_descriptor;
    pipeline_descriptor.library = impl->library.get();
    pipeline_descriptor.vertex_function = "almetal_resample_vertex";
    pipeline_descriptor.fragment_function =
        "almetal_normal_map_generate_fragment";
    pipeline_descriptor.colors[0].format =
        ALMetalPixelFormat::rgba8_unorm;
    pipeline_descriptor.label = "Alchemy legacy bump-map generator pipeline";
    impl->pipeline = ALMetalRenderPipeline::create(
        device, pipeline_descriptor, error);
    if (!impl->pipeline)
    {
        return nullptr;
    }
    return std::unique_ptr<ALMetalNormalMapGenerator>(
        new ALMetalNormalMapGenerator(std::move(impl)));
}

bool ALMetalNormalMapGenerator::encode(
    ALMetalCommandBuffer& command_buffer,
    const ALMetalTexture& source,
    const ALMetalTexture& destination,
    float normal_scale,
    bool darkness,
    std::string* error)
{
    if (!mImpl || !mImpl->device || !mImpl->pipeline || !mImpl->sampler)
    {
        setError(error, "Metal normal-map generator is unavailable");
        return false;
    }
    const ALMetalTextureDescriptor& source_descriptor = source.descriptor();
    const ALMetalTextureDescriptor& destination_descriptor =
        destination.descriptor();
    if (source_descriptor.type != ALMetalTextureType::texture_2d ||
        destination_descriptor.type != ALMetalTextureType::texture_2d ||
        destination_descriptor.format != ALMetalPixelFormat::rgba8_unorm ||
        source_descriptor.width == 0 || source_descriptor.height == 0 ||
        destination_descriptor.width == 0 ||
        destination_descriptor.height == 0 || normal_scale <= 0.f)
    {
        setError(error,
                 "Metal normal-map generation requires non-empty 2D "
                 "textures, RGBA8 output, and a positive scale");
        return false;
    }
    if (!alMetalHasUsage(source_descriptor.usage,
                         ALMetalTextureUsage::shader_read) ||
        !alMetalHasUsage(destination_descriptor.usage,
                         ALMetalTextureUsage::render_target))
    {
        setError(error,
                 "Metal normal-map usage must permit source sampling and "
                 "destination rendering");
        return false;
    }

    if (mImpl->shader_generation != ALMetalShaderLibrary::builtinReloadGeneration())
    {
        auto candidate = create(*mImpl->device, error);
        if (!candidate) return false;
        mImpl = std::move(candidate->mImpl);
    }

    struct alignas(16) Constants
    {
        float step_x;
        float step_y;
        float scale;
        std::uint32_t darkness;
    };
    const Constants constants{
        1.f / static_cast<float>(destination_descriptor.width),
        1.f / static_cast<float>(destination_descriptor.height),
        normal_scale,
        darkness ? 1u : 0u,
    };

    ALMetalRenderPassColorConfig color;
    color.load = ALMetalLoadAction::dont_care;
    color.store = ALMetalStoreAction::store;
    auto pass = ALMetalRenderPass::createForColorAttachment(
        *mImpl->device, destination.nativeHandle(),
        ALMetalPixelFormat::rgba8_unorm, color, destination.resourceView(), error);
    if (!pass)
    {
        return false;
    }
    auto encoder = ALMetalRenderEncoder::begin(
        command_buffer, *pass, "Alchemy legacy bump-map generation", error);
    if (!encoder)
    {
        return false;
    }
    const ALMetalViewport viewport{
        0.0,
        0.0,
        static_cast<double>(destination_descriptor.width),
        static_cast<double>(destination_descriptor.height),
        0.0,
        1.0,
    };
    const ALMetalScissorRect scissor{
        0,
        0,
        destination_descriptor.width,
        destination_descriptor.height,
    };
    return encoder->setPipeline(*mImpl->pipeline, error) &&
           encoder->setFragmentTexture(0, &source, error) &&
           encoder->setFragmentSampler(0, mImpl->sampler.get(), error) &&
           encoder->setFragmentBytes(
               0, &constants, sizeof(constants), error) &&
           encoder->setViewport(viewport, error) &&
           encoder->setScissor(scissor, error) &&
           encoder->setCullMode(ALMetalCullMode::none, error) &&
           encoder->draw(ALMetalPrimitiveType::triangle, 0, 3, 1, error) &&
           encoder->end(error);
}
