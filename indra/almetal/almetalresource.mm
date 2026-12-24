/**
 * @file almetalresource.mm
 * @brief Typed Metal buffers, textures, render targets and transfer paths.
 *
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Alchemy Viewer Source Code
 * Copyright (C) 2026, Alchemy Viewer Project
 * $/LicenseInfo$
 */

#include "almetalprobepreparation.h"
#include "almetalresource.h"
#include "almetalprobemips.h"
#include "almetalprobeconsumers.h"
#include "almetalresidencycensus.h"
#include <string_view>
#include "almetaldiagnostictelemetry.h"

#import <Foundation/Foundation.h>
#import <IOSurface/IOSurface.h>
#import <Metal/Metal.h>

#include <algorithm>
#include <atomic>
#include <cstring>
#include <limits>
#include <mutex>
#include <utility>
#include <vector>

namespace
{
    namespace RP = ALMetalResourcePlanning;
    namespace D = ALMetalDiagnosticTelemetry;

    void observeAllocation(const ALMetalDevice& device, const RP::View& view,
                           const RP::Description& description, id<MTLResource> resource,
                           std::uint64_t begin, std::uint64_t end)
    {
        const auto frame = D::currentFrameTag();
        const auto kind = static_cast<unsigned>(description.kind);
        D::recordMetrics(frame, "fx_allocation", {view.identity(), view.generation(), kind,
            begin, end, resource.allocatedSize, description.declared_bytes, D::forensicsThread()});
        D::recordMetrics(frame, "fx_storage", {view.identity(), kind, resource.storageMode,
            resource.hazardTrackingMode, resource.resourceOptions, resource.heap != nil,
            view.generation(), device.diagnosticQueueID()});
        if (description.kind == RP::Kind::texture)
        {
            id<MTLTexture> texture = (id<MTLTexture>)resource;
            D::recordMetrics(frame, "fx_texture", {view.identity(), texture.width, texture.height,
                texture.arrayLength, texture.mipmapLevelCount, texture.sampleCount,
                texture.pixelFormat, texture.usage});
        }
    }

    struct NativeBackingOwner
    {
        explicit NativeBackingOwner(id<MTLResource> value) : resource(value) {}
        id<MTLResource> resource;
    };

    unsigned censusFamily(std::string_view label) noexcept
    {
        // Only these coarse classes leave the producer. Do not copy labels.
        constexpr std::string_view keys[] = {
            "vertex data","index data","material uniforms","material constants",
            "frame draw data","shadow constants","image texture","shared vertices",
            "vertices","indices","uniform","terrain","Terrain","water","Water","radiance",
            "irradiance","reflection","probe","shadow","G-buffer","gbuffer","light",
            "HDR","SMAA","presentation","UI ","fallback","default","pose","avatar",
            "particle","Particle","skinning","environment","Sky","depth","visibility"};
        unsigned code = 0;
        for (auto key : keys)
        {
            ++code;
            if (label.find(key) != std::string_view::npos) return code;
        }
        return 0;
    }
    bool allocationView(const std::shared_ptr<RP::Plan>& registry,
        id<MTLResource> resource, RP::Description description, RP::View& output,
        std::string* error, std::string_view label = {})
    {
        if (!registry) return true;
        try
        {
            if (description.origin == RP::Origin::viewer_owned && !description.memoryless)
                description.metal_reported_bytes = static_cast<std::uint64_t>(resource.allocatedSize);
            output = registry->allocate(description, std::make_shared<NativeBackingOwner>(resource), (__bridge const void*)resource);
            if (output && ALResidencyCensus::enabled.load(std::memory_order_relaxed))
            {
                using N = std::uint64_t;
                RP::CensusInfo info;
                info.time = ALResidencyCensus::now();
                info.family = censusFamily(label);
                info.options = resource.resourceOptions;
                info.mode = N(resource.storageMode) | N(resource.hazardTrackingMode)<<8 |
                            N(resource.heap != nil)<<16;
                if (description.kind == RP::Kind::texture)
                {
                    __unsafe_unretained id<MTLTexture> tex = (id<MTLTexture>)resource;
                    info.dimensions = N(tex.width) | N(tex.height)<<32;
                    info.shape = N(tex.depth) | N(tex.arrayLength)<<24 |
                                 N(tex.mipmapLevelCount)<<48 | N(tex.sampleCount)<<56;
                    info.texture = N(tex.pixelFormat) | N(tex.textureType)<<16 | N(tex.usage)<<32;
                }
                output.observeCreation(info);
            }
            if (output) return true;
        }
        catch (...) {}
        if (error) *error = "Metal could not register the exact native allocation backing";
        return false;
    }
    class TransferResourcePass
    {
    public:
        TransferResourcePass(ALMetalCommandBuffer& command, RP::Pass kind, std::string* error)
        : mCommand(command), mError(error)
        { mValid = mCommand.beginResourcePass(kind, mPass, error); }
        ~TransferResourcePass() { if (mValid && !mEnded) mCommand.endResourcePass(mPass); }
        explicit operator bool() const noexcept { return mValid; }
        void beginEncoder() noexcept { mCommand.observeEncoderBegin(); }
        void endEncoder() noexcept { mCommand.observeEncoderEnd(); }
        bool use(const RP::View& view, RP::Access access)
        { return mValid && mCommand.useResource(view, access, mError); }
        bool end()
        {
            if (!mValid || mEnded) return false;
            mEnded = true;
            return mCommand.endResourcePass(mPass, mError);
        }
    private:
        ALMetalCommandBuffer& mCommand;
        std::string* mError = nullptr;
        std::uint64_t mPass = 0;
        bool mValid = false, mEnded = false;
    };
    bool stagingView(const std::shared_ptr<RP::Plan>& registry, id<MTLBuffer> buffer,
                     std::size_t bytes, RP::View& view, std::string* error)
    {
        RP::Description description;
        description.kind = RP::Kind::staging_buffer; description.declared_bytes = bytes;
        return allocationView(registry, buffer, description, view, error);
    }
    std::atomic<std::uint64_t> buffers_created{0};
    std::atomic<std::uint64_t> buffers_destroyed{0};
    std::atomic<std::uint64_t> buffer_bytes_live{0};
    std::atomic<std::uint64_t> textures_created{0};
    std::atomic<std::uint64_t> textures_destroyed{0};
    std::atomic<std::uint64_t> texture_bytes_live{0};
    std::atomic<std::uint64_t> image_textures_live{0};
    std::atomic<std::uint64_t> image_texture_bytes_live{0};

    void setError(std::string* destination, const std::string& message)
    {
        if (destination)
        {
            *destination = message;
        }
    }

    NSString* toNSString(const std::string& value)
    {
        return value.empty() ? nil : [NSString stringWithUTF8String:value.c_str()];
    }

    MTLStorageMode storageMode(ALMetalStorageMode mode)
    {
        switch (mode)
        {
            case ALMetalStorageMode::shared:      return MTLStorageModeShared;
            case ALMetalStorageMode::private_gpu: return MTLStorageModePrivate;
            case ALMetalStorageMode::memoryless:  return MTLStorageModeMemoryless;
        }
        return MTLStorageModePrivate;
    }

    MTLResourceOptions resourceOptions(ALMetalStorageMode storage,
                                       ALMetalHazardTrackingMode hazards,
                                       ALMetalCpuCacheMode cache)
    {
        MTLResourceOptions options = static_cast<MTLResourceOptions>(storageMode(storage) << MTLResourceStorageModeShift);
        if (hazards == ALMetalHazardTrackingMode::untracked)
        {
            options |= MTLResourceHazardTrackingModeUntracked;
        }
        else
        {
            options |= MTLResourceHazardTrackingModeTracked;
        }
        if (cache == ALMetalCpuCacheMode::write_combined)
        {
            options |= MTLResourceCPUCacheModeWriteCombined;
        }
        return options;
    }

    bool checkedRange(std::size_t total, std::size_t offset, std::size_t length,
                      std::string* error)
    {
        if (length == 0)
        {
            setError(error, "Metal transfer length must be non-zero");
            return false;
        }
        if (offset > total || length > total - offset)
        {
            setError(error, "Metal transfer range exceeds the resource");
            return false;
        }
        return true;
    }

    MTLPixelFormat pixelFormat(ALMetalPixelFormat format)
    {
        switch (format)
        {
            case ALMetalPixelFormat::r8_unorm:               return MTLPixelFormatR8Unorm;
            case ALMetalPixelFormat::r8_sint:                return MTLPixelFormatR8Sint;
            case ALMetalPixelFormat::r8_uint:                return MTLPixelFormatR8Uint;
            case ALMetalPixelFormat::rg8_unorm:              return MTLPixelFormatRG8Unorm;
            case ALMetalPixelFormat::rg8_sint:               return MTLPixelFormatRG8Sint;
            case ALMetalPixelFormat::rg8_uint:               return MTLPixelFormatRG8Uint;
            case ALMetalPixelFormat::rgba8_unorm:            return MTLPixelFormatRGBA8Unorm;
            case ALMetalPixelFormat::rgba8_unorm_srgb:       return MTLPixelFormatRGBA8Unorm_sRGB;
            case ALMetalPixelFormat::rgba8_sint:             return MTLPixelFormatRGBA8Sint;
            case ALMetalPixelFormat::rgba8_uint:             return MTLPixelFormatRGBA8Uint;
            case ALMetalPixelFormat::bgra8_unorm:            return MTLPixelFormatBGRA8Unorm;
            case ALMetalPixelFormat::bgra8_unorm_srgb:       return MTLPixelFormatBGRA8Unorm_sRGB;
            case ALMetalPixelFormat::r16_unorm:              return MTLPixelFormatR16Unorm;
            case ALMetalPixelFormat::r16_float:              return MTLPixelFormatR16Float;
            case ALMetalPixelFormat::r16_sint:               return MTLPixelFormatR16Sint;
            case ALMetalPixelFormat::r16_uint:               return MTLPixelFormatR16Uint;
            case ALMetalPixelFormat::rg16_float:             return MTLPixelFormatRG16Float;
            case ALMetalPixelFormat::rg16_sint:              return MTLPixelFormatRG16Sint;
            case ALMetalPixelFormat::rg16_uint:              return MTLPixelFormatRG16Uint;
            case ALMetalPixelFormat::rgba16_unorm:           return MTLPixelFormatRGBA16Unorm;
            case ALMetalPixelFormat::rgba16_float:           return MTLPixelFormatRGBA16Float;
            case ALMetalPixelFormat::rgba16_sint:            return MTLPixelFormatRGBA16Sint;
            case ALMetalPixelFormat::rgba16_uint:            return MTLPixelFormatRGBA16Uint;
            case ALMetalPixelFormat::r32_float:              return MTLPixelFormatR32Float;
            case ALMetalPixelFormat::r32_sint:               return MTLPixelFormatR32Sint;
            case ALMetalPixelFormat::r32_uint:               return MTLPixelFormatR32Uint;
            case ALMetalPixelFormat::rg32_float:             return MTLPixelFormatRG32Float;
            case ALMetalPixelFormat::rg32_sint:              return MTLPixelFormatRG32Sint;
            case ALMetalPixelFormat::rg32_uint:              return MTLPixelFormatRG32Uint;
            case ALMetalPixelFormat::rgba32_float:           return MTLPixelFormatRGBA32Float;
            case ALMetalPixelFormat::rgba32_sint:            return MTLPixelFormatRGBA32Sint;
            case ALMetalPixelFormat::rgba32_uint:            return MTLPixelFormatRGBA32Uint;
            case ALMetalPixelFormat::rgb10a2_unorm:          return MTLPixelFormatRGB10A2Unorm;
            case ALMetalPixelFormat::rgb10a2_uint:           return MTLPixelFormatRGB10A2Uint;
            case ALMetalPixelFormat::rg11b10_float:          return MTLPixelFormatRG11B10Float;
            case ALMetalPixelFormat::bc1_rgba:               return MTLPixelFormatBC1_RGBA;
            case ALMetalPixelFormat::bc1_rgba_srgb:          return MTLPixelFormatBC1_RGBA_sRGB;
            case ALMetalPixelFormat::bc2_rgba:               return MTLPixelFormatBC2_RGBA;
            case ALMetalPixelFormat::bc2_rgba_srgb:          return MTLPixelFormatBC2_RGBA_sRGB;
            case ALMetalPixelFormat::bc3_rgba:               return MTLPixelFormatBC3_RGBA;
            case ALMetalPixelFormat::bc3_rgba_srgb:          return MTLPixelFormatBC3_RGBA_sRGB;
            case ALMetalPixelFormat::depth32_float:          return MTLPixelFormatDepth32Float;
            case ALMetalPixelFormat::depth32_float_stencil8: return MTLPixelFormatDepth32Float_Stencil8;
            case ALMetalPixelFormat::invalid:                return MTLPixelFormatInvalid;
        }
        return MTLPixelFormatInvalid;
    }

    std::size_t formatBytesPerPixel(ALMetalPixelFormat format)
    {
        switch (format)
        {
            case ALMetalPixelFormat::r8_unorm:               return 1;
            case ALMetalPixelFormat::r8_sint:
            case ALMetalPixelFormat::r8_uint:                return 1;
            case ALMetalPixelFormat::rg8_unorm:              return 2;
            case ALMetalPixelFormat::rg8_sint:
            case ALMetalPixelFormat::rg8_uint:               return 2;
            case ALMetalPixelFormat::rgba8_unorm:
            case ALMetalPixelFormat::rgba8_unorm_srgb:
            case ALMetalPixelFormat::rgba8_sint:
            case ALMetalPixelFormat::rgba8_uint:
            case ALMetalPixelFormat::bgra8_unorm:
            case ALMetalPixelFormat::bgra8_unorm_srgb:
            case ALMetalPixelFormat::r32_float:
            case ALMetalPixelFormat::r32_sint:
            case ALMetalPixelFormat::r32_uint:
            case ALMetalPixelFormat::rgb10a2_unorm:
            case ALMetalPixelFormat::rgb10a2_uint:
            case ALMetalPixelFormat::rg11b10_float:
            case ALMetalPixelFormat::depth32_float:          return 4;
            case ALMetalPixelFormat::r16_unorm:
            case ALMetalPixelFormat::r16_float:              return 2;
            case ALMetalPixelFormat::r16_sint:
            case ALMetalPixelFormat::r16_uint:               return 2;
            case ALMetalPixelFormat::rg16_float:
            case ALMetalPixelFormat::rg16_sint:
            case ALMetalPixelFormat::rg16_uint:              return 4;
            case ALMetalPixelFormat::rgba16_unorm:
            case ALMetalPixelFormat::rgba16_float:
            case ALMetalPixelFormat::rgba16_sint:
            case ALMetalPixelFormat::rgba16_uint:            return 8;
            case ALMetalPixelFormat::rg32_float:
            case ALMetalPixelFormat::rg32_sint:
            case ALMetalPixelFormat::rg32_uint:              return 8;
            case ALMetalPixelFormat::rgba32_float:
            case ALMetalPixelFormat::rgba32_sint:
            case ALMetalPixelFormat::rgba32_uint:            return 16;
            case ALMetalPixelFormat::depth32_float_stencil8: return 8;
            case ALMetalPixelFormat::bc1_rgba:
            case ALMetalPixelFormat::bc1_rgba_srgb:
            case ALMetalPixelFormat::bc2_rgba:
            case ALMetalPixelFormat::bc2_rgba_srgb:
            case ALMetalPixelFormat::bc3_rgba:
            case ALMetalPixelFormat::bc3_rgba_srgb:          return 0;
            case ALMetalPixelFormat::invalid:                return 0;
        }
        return 0;
    }

    std::uint32_t formatBlockWidth(ALMetalPixelFormat format)
    {
        switch (format)
        {
            case ALMetalPixelFormat::bc1_rgba:
            case ALMetalPixelFormat::bc1_rgba_srgb:
            case ALMetalPixelFormat::bc2_rgba:
            case ALMetalPixelFormat::bc2_rgba_srgb:
            case ALMetalPixelFormat::bc3_rgba:
            case ALMetalPixelFormat::bc3_rgba_srgb: return 4;
            default:                                return 1;
        }
    }

    std::uint32_t formatBlockHeight(ALMetalPixelFormat format)
    {
        return formatBlockWidth(format);
    }

    std::size_t formatBytesPerBlock(ALMetalPixelFormat format)
    {
        switch (format)
        {
            case ALMetalPixelFormat::bc1_rgba:
            case ALMetalPixelFormat::bc1_rgba_srgb: return 8;
            case ALMetalPixelFormat::bc2_rgba:
            case ALMetalPixelFormat::bc2_rgba_srgb:
            case ALMetalPixelFormat::bc3_rgba:
            case ALMetalPixelFormat::bc3_rgba_srgb: return 16;
            default:                                return formatBytesPerPixel(format);
        }
    }

    MTLTextureSwizzle textureSwizzle(ALMetalTextureSwizzle swizzle)
    {
        switch (swizzle)
        {
            case ALMetalTextureSwizzle::zero:  return MTLTextureSwizzleZero;
            case ALMetalTextureSwizzle::one:   return MTLTextureSwizzleOne;
            case ALMetalTextureSwizzle::red:   return MTLTextureSwizzleRed;
            case ALMetalTextureSwizzle::green: return MTLTextureSwizzleGreen;
            case ALMetalTextureSwizzle::blue:  return MTLTextureSwizzleBlue;
            case ALMetalTextureSwizzle::alpha: return MTLTextureSwizzleAlpha;
        }
        return MTLTextureSwizzleRed;
    }

    bool hasIdentitySwizzle(const ALMetalTextureDescriptor& descriptor)
    {
        const std::array<ALMetalTextureSwizzle, 4> identity = {
            ALMetalTextureSwizzle::red,
            ALMetalTextureSwizzle::green,
            ALMetalTextureSwizzle::blue,
            ALMetalTextureSwizzle::alpha,
        };
        return descriptor.swizzle == identity;
    }

    MTLTextureType textureType(ALMetalTextureType type)
    {
        switch (type)
        {
            case ALMetalTextureType::texture_2d:             return MTLTextureType2D;
            case ALMetalTextureType::texture_2d_array:       return MTLTextureType2DArray;
            case ALMetalTextureType::texture_cube:           return MTLTextureTypeCube;
            case ALMetalTextureType::texture_cube_array:     return MTLTextureTypeCubeArray;
            case ALMetalTextureType::texture_2d_multisample: return MTLTextureType2DMultisample;
        }
        return MTLTextureType2D;
    }

    MTLTextureUsage textureUsage(ALMetalTextureUsage usage)
    {
        MTLTextureUsage native_usage = MTLTextureUsageUnknown;
        if (alMetalHasUsage(usage, ALMetalTextureUsage::shader_read))
        {
            native_usage |= MTLTextureUsageShaderRead;
        }
        if (alMetalHasUsage(usage, ALMetalTextureUsage::shader_write))
        {
            native_usage |= MTLTextureUsageShaderWrite;
        }
        if (alMetalHasUsage(usage, ALMetalTextureUsage::render_target))
        {
            native_usage |= MTLTextureUsageRenderTarget;
        }
        return native_usage;
    }

    std::uint32_t mipDimension(std::uint32_t dimension, std::uint32_t level)
    {
        return std::max(1u, dimension >> level);
    }

    std::uint32_t maxMipLevels(std::uint32_t width, std::uint32_t height)
    {
        std::uint32_t levels = 1;
        for (std::uint32_t dimension = std::max(width, height); dimension > 1; dimension >>= 1)
        {
            ++levels;
        }
        return levels;
    }

    std::uint32_t sliceCount(const ALMetalTextureDescriptor& descriptor)
    {
        switch (descriptor.type)
        {
            case ALMetalTextureType::texture_2d_array: return descriptor.array_length;
            case ALMetalTextureType::texture_cube:     return 6;
            case ALMetalTextureType::texture_cube_array:
                return descriptor.array_length * 6;
            default:                                   return 1;
        }
    }

    bool normalizedRegion(const ALMetalTextureDescriptor& descriptor,
                          std::uint32_t mip_level,
                          std::uint32_t slice,
                          ALMetalRegion2D* region,
                          std::string* error)
    {
        if (mip_level >= descriptor.mipmap_level_count)
        {
            setError(error, "Metal texture mip level is out of range");
            return false;
        }
        if (slice >= sliceCount(descriptor))
        {
            setError(error, "Metal texture slice is out of range");
            return false;
        }
        const std::uint32_t mip_width = mipDimension(descriptor.width, mip_level);
        const std::uint32_t mip_height = mipDimension(descriptor.height, mip_level);
        if (region->width == 0)
        {
            region->width = mip_width;
        }
        if (region->height == 0)
        {
            region->height = mip_height;
        }
        if (region->x >= mip_width || region->y >= mip_height ||
            region->width > mip_width - region->x || region->height > mip_height - region->y)
        {
            setError(error, "Metal texture region exceeds the selected mip level");
            return false;
        }
        return true;
    }

    struct TextureTransferLayout
    {
        std::size_t tight_row = 0;
        std::uint32_t rows = 0;
    };

    bool textureTransferLayout(const ALMetalTextureDescriptor& descriptor,
                               std::uint32_t mip_level,
                               const ALMetalRegion2D& region,
                               TextureTransferLayout* layout,
                               std::string* error)
    {
        const std::uint32_t block_width = formatBlockWidth(descriptor.format);
        const std::uint32_t block_height = formatBlockHeight(descriptor.format);
        const std::size_t bytes_per_block = formatBytesPerBlock(descriptor.format);
        if (bytes_per_block == 0)
        {
            setError(error, "Metal texture format has no transferable pixel/block size");
            return false;
        }

        const std::uint32_t mip_width = mipDimension(descriptor.width, mip_level);
        const std::uint32_t mip_height = mipDimension(descriptor.height, mip_level);
        if (block_width > 1 || block_height > 1)
        {
            if ((region.x % block_width) != 0 || (region.y % block_height) != 0 ||
                ((region.width % block_width) != 0 && region.x + region.width != mip_width) ||
                ((region.height % block_height) != 0 && region.y + region.height != mip_height))
            {
                setError(error, "Compressed Metal texture transfer is not block aligned");
                return false;
            }
        }

        const std::size_t blocks_per_row =
            (static_cast<std::size_t>(region.width) + block_width - 1) / block_width;
        if (blocks_per_row > std::numeric_limits<std::size_t>::max() / bytes_per_block)
        {
            setError(error, "Metal texture transfer row size overflowed");
            return false;
        }
        layout->tight_row = blocks_per_row * bytes_per_block;
        layout->rows = (region.height + block_height - 1) / block_height;
        return true;
    }

    std::uint64_t textureAllocationBytes(
        const ALMetalTextureDescriptor& descriptor) noexcept
    {
        const std::uint64_t bytes_per_block =
            formatBytesPerBlock(descriptor.format);
        const std::uint64_t block_width =
            formatBlockWidth(descriptor.format);
        const std::uint64_t block_height =
            formatBlockHeight(descriptor.format);
        if (bytes_per_block == 0 || block_width == 0 || block_height == 0)
        {
            return 0;
        }

        std::uint64_t bytes = 0;
        for (std::uint32_t level = 0;
             level < descriptor.mipmap_level_count; ++level)
        {
            const std::uint64_t width = mipDimension(
                descriptor.width, level);
            const std::uint64_t height = mipDimension(
                descriptor.height, level);
            const std::uint64_t blocks_x =
                (width + block_width - 1) / block_width;
            const std::uint64_t blocks_y =
                (height + block_height - 1) / block_height;
            bytes += blocks_x * blocks_y * bytes_per_block;
        }
        return bytes * sliceCount(descriptor) * descriptor.sample_count;
    }

    bool isImageTexture(
        const ALMetalTextureDescriptor& descriptor) noexcept
    {
        return descriptor.label == "Alchemy image texture" ||
               descriptor.label == "Alchemy render-produced image texture";
    }

    void recordTextureCreated(
        const ALMetalTextureDescriptor& descriptor) noexcept
    {
        const std::uint64_t bytes = textureAllocationBytes(descriptor);
        textures_created.fetch_add(1, std::memory_order_relaxed);
        texture_bytes_live.fetch_add(bytes, std::memory_order_relaxed);
        if (isImageTexture(descriptor))
        {
            image_textures_live.fetch_add(1, std::memory_order_relaxed);
            image_texture_bytes_live.fetch_add(
                bytes, std::memory_order_relaxed);
        }
    }

    void recordTextureDestroyed(
        const ALMetalTextureDescriptor& descriptor) noexcept
    {
        const std::uint64_t bytes = textureAllocationBytes(descriptor);
        texture_bytes_live.fetch_sub(bytes, std::memory_order_relaxed);
        textures_destroyed.fetch_add(1, std::memory_order_relaxed);
        if (isImageTexture(descriptor))
        {
            image_texture_bytes_live.fetch_sub(
                bytes, std::memory_order_relaxed);
            image_textures_live.fetch_sub(1, std::memory_order_relaxed);
        }
    }

    std::size_t alignUp(std::size_t value, std::size_t alignment)
    {
        return (value + alignment - 1) & ~(alignment - 1);
    }

    MTLLoadAction loadAction(ALMetalLoadAction action)
    {
        switch (action)
        {
            case ALMetalLoadAction::dont_care: return MTLLoadActionDontCare;
            case ALMetalLoadAction::load:      return MTLLoadActionLoad;
            case ALMetalLoadAction::clear:     return MTLLoadActionClear;
        }
        return MTLLoadActionDontCare;
    }

    MTLStoreAction storeAction(ALMetalStoreAction action)
    {
        switch (action)
        {
            case ALMetalStoreAction::dont_care:                    return MTLStoreActionDontCare;
            case ALMetalStoreAction::store:                        return MTLStoreActionStore;
            case ALMetalStoreAction::multisample_resolve:          return MTLStoreActionMultisampleResolve;
            case ALMetalStoreAction::store_and_multisample_resolve: return MTLStoreActionStoreAndMultisampleResolve;
        }
        return MTLStoreActionDontCare;
    }

    bool isResolveAction(ALMetalStoreAction action)
    {
        return action == ALMetalStoreAction::multisample_resolve ||
               action == ALMetalStoreAction::store_and_multisample_resolve;
    }
}

ALMetalResourceAllocationStats
alMetalResourceAllocationStats() noexcept
{
    ALMetalResourceAllocationStats stats;
    stats.buffers_created = buffers_created.load(std::memory_order_relaxed);
    stats.buffers_destroyed =
        buffers_destroyed.load(std::memory_order_relaxed);
    stats.buffer_bytes_live =
        buffer_bytes_live.load(std::memory_order_relaxed);
    stats.textures_created = textures_created.load(std::memory_order_relaxed);
    stats.textures_destroyed =
        textures_destroyed.load(std::memory_order_relaxed);
    stats.texture_bytes_live =
        texture_bytes_live.load(std::memory_order_relaxed);
    stats.image_textures_live =
        image_textures_live.load(std::memory_order_relaxed);
    stats.image_texture_bytes_live =
        image_texture_bytes_live.load(std::memory_order_relaxed);
    return stats;
}

struct ALMetalBuffer::Impl
{
    id<MTLDevice> device = nil;
    id<MTLBuffer> buffer = nil;
    std::shared_ptr<RP::Plan> registry;
    RP::View resource_view;
};

ALMetalBuffer::ALMetalBuffer(std::unique_ptr<Impl> impl, ALMetalBufferDescriptor descriptor)
: mImpl(std::move(impl)),
  mDescriptor(std::move(descriptor))
{
}

ALMetalBuffer::~ALMetalBuffer()
{
    buffer_bytes_live.fetch_sub(
        static_cast<std::uint64_t>(mDescriptor.length),
        std::memory_order_relaxed);
    buffers_destroyed.fetch_add(1, std::memory_order_relaxed);
}

std::unique_ptr<ALMetalBuffer> ALMetalBuffer::create(
    const ALMetalDevice& device,
    const ALMetalBufferDescriptor& descriptor,
    std::string* error)
{
    @autoreleasepool
    {
        if (!device.nativeHandle())
        {
            setError(error, "Cannot create a Metal buffer without a device");
            return nullptr;
        }
        if (descriptor.length == 0 || descriptor.length > device.info().max_buffer_length)
        {
            setError(error, "Metal buffer length is zero or exceeds the device limit");
            return nullptr;
        }
        if (descriptor.storage == ALMetalStorageMode::memoryless)
        {
            setError(error, "Metal buffers cannot use memoryless storage");
            return nullptr;
        }

        id<MTLDevice> native_device = (__bridge id<MTLDevice>)device.nativeHandle();
        const auto tier = D::forensicsTier();
        const auto begin = tier && (tier == 2 || descriptor.length >= 65536) ? D::machTimeNs() : 0;
        id<MTLBuffer> buffer = [native_device
            newBufferWithLength:descriptor.length
                       options:resourceOptions(descriptor.storage,
                                               descriptor.hazard_tracking,
                                               descriptor.cpu_cache)];
        const auto end = begin ? D::machTimeNs() : 0;
        if (!buffer)
        {
            setError(error, "Metal device could not allocate the buffer");
            return nullptr;
        }
        buffer.label = toNSString(descriptor.label);

        auto impl = std::make_unique<Impl>();
        impl->device = native_device;
        impl->buffer = buffer;
        if (device.resourcePlanningMode() != ALMetalResourcePlanMode::disabled)
            impl->registry = device.resourcePlan();
        RP::Description allocation;
        allocation.kind = RP::Kind::buffer; allocation.declared_bytes = descriptor.length;
        if (!allocationView(impl->registry, buffer, allocation, impl->resource_view, error, descriptor.label)) return nullptr;
        if (begin) observeAllocation(device, impl->resource_view, allocation, buffer, begin, end);
        auto result = std::unique_ptr<ALMetalBuffer>(
            new ALMetalBuffer(std::move(impl), descriptor));
        buffers_created.fetch_add(1, std::memory_order_relaxed);
        buffer_bytes_live.fetch_add(
            static_cast<std::uint64_t>(descriptor.length),
            std::memory_order_relaxed);
        return result;
    }
}

void* ALMetalBuffer::nativeHandle() const noexcept
{
    return mImpl ? (__bridge void*)mImpl->buffer : nullptr;
}

void* ALMetalBuffer::nativeDevice() const noexcept
{
    return mImpl ? (__bridge void*)mImpl->device : nullptr;
}

const RP::View& ALMetalBuffer::resourceView() const noexcept
{ static const RP::View unavailable; return mImpl ? mImpl->resource_view : unavailable; }

std::size_t ALMetalBuffer::length() const noexcept
{
    return mDescriptor.length;
}

void ALMetalBuffer::setLabel(const std::string& label)
{
    if (mDescriptor.label == label) return;
    mDescriptor.label = label;
    @autoreleasepool
    {
        if (mImpl && mImpl->buffer) mImpl->buffer.label = toNSString(label);
    }
}

ALMetalStorageMode ALMetalBuffer::storageMode() const noexcept
{
    return mDescriptor.storage;
}

void* ALMetalBuffer::mappedBytes() const noexcept
{
    return mImpl && mDescriptor.storage == ALMetalStorageMode::shared ? mImpl->buffer.contents : nullptr;
}

bool ALMetalBuffer::write(std::size_t offset, const void* bytes, std::size_t length,
                          std::string* error)
{
    if (!bytes)
    {
        setError(error, "Cannot write a Metal buffer from a null source");
        return false;
    }
    if (mDescriptor.storage != ALMetalStorageMode::shared)
    {
        setError(error, "Direct Metal buffer writes require shared storage");
        return false;
    }
    if (!checkedRange(mDescriptor.length, offset, length, error))
    {
        return false;
    }
    std::memcpy(static_cast<std::uint8_t*>(mImpl->buffer.contents) + offset, bytes, length);
    return true;
}

bool ALMetalBuffer::read(std::size_t offset, void* bytes, std::size_t length,
                         std::string* error) const
{
    if (!bytes)
    {
        setError(error, "Cannot read a Metal buffer into a null destination");
        return false;
    }
    if (mDescriptor.storage != ALMetalStorageMode::shared)
    {
        setError(error, "Direct Metal buffer reads require shared storage");
        return false;
    }
    if (!checkedRange(mDescriptor.length, offset, length, error))
    {
        return false;
    }
    std::memcpy(bytes, static_cast<const std::uint8_t*>(mImpl->buffer.contents) + offset, length);
    return true;
}

bool ALMetalBuffer::upload(ALMetalCommandBuffer& command_buffer,
                           std::size_t offset,
                           const void* bytes,
                           std::size_t length,
                           std::string* error)
{
    if (!bytes)
    {
        setError(error, "Cannot upload a Metal buffer from a null source");
        return false;
    }
    if (!checkedRange(mDescriptor.length, offset, length, error))
    {
        return false;
    }
    if (command_buffer.isCommitted())
    {
        setError(error, "Cannot upload with an already committed Metal command buffer");
        return false;
    }
    if (command_buffer.nativeDevice() != (__bridge void*)mImpl->device)
    {
        setError(error, "Metal buffer and command buffer use different devices");
        return false;
    }
    if (mDescriptor.storage == ALMetalStorageMode::shared)
    {
        return write(offset, bytes, length, error);
    }

    @autoreleasepool
    {
        id<MTLBuffer> staging = [mImpl->device
            newBufferWithBytes:bytes
                      length:length
                     options:MTLResourceStorageModeShared | MTLResourceCPUCacheModeWriteCombined];
        if (!staging)
        {
            setError(error, "Metal could not allocate the buffer upload staging resource");
            return false;
        }
        RP::View staging_view;
        if (!stagingView(mImpl->registry, staging, length, staging_view, error)) return false;
        TransferResourcePass resources(command_buffer, RP::Pass::blit, error);
        if (!resources || !resources.use(staging_view, RP::Access::read) ||
            !resources.use(mImpl->resource_view, RP::Access::write)) return false;
        id<MTLCommandBuffer> command = (__bridge id<MTLCommandBuffer>)command_buffer.nativeHandleForEncoding();
        resources.beginEncoder();
        id<MTLBlitCommandEncoder> encoder = [command blitCommandEncoder];
        if (!encoder)
        {
            setError(error, "Metal could not create a buffer upload blit encoder");
            return false;
        }
        [encoder copyFromBuffer:staging
                   sourceOffset:0
                       toBuffer:mImpl->buffer
              destinationOffset:offset
                           size:length];
        [encoder endEncoding];
        resources.endEncoder();
        return true;
    }
}

bool ALMetalBuffer::fillWords(ALMetalCommandBuffer& command_buffer,
                              std::size_t offset,
                              std::size_t length,
                              std::uint32_t value,
                              std::string* error)
{
    if ((offset % sizeof(value)) != 0 || (length % sizeof(value)) != 0)
    {
        setError(error, "Metal word fill range is not four-byte aligned");
        return false;
    }
    if (!checkedRange(mDescriptor.length, offset, length, error))
    {
        return false;
    }
    if (command_buffer.isCommitted())
    {
        setError(error, "Cannot fill with an already committed Metal command buffer");
        return false;
    }
    if (command_buffer.nativeDevice() != (__bridge void*)mImpl->device)
    {
        setError(error, "Metal buffer and command buffer use different devices");
        return false;
    }

    @autoreleasepool
    {
        TransferResourcePass resources(command_buffer, RP::Pass::blit, error);
        if (!resources || !resources.use(mImpl->resource_view, RP::Access::write)) return false;
        id<MTLCommandBuffer> command =
            (__bridge id<MTLCommandBuffer>)command_buffer.nativeHandleForEncoding();
        resources.beginEncoder();
        id<MTLBlitCommandEncoder> encoder = [command blitCommandEncoder];
        if (!encoder)
        {
            setError(error, "Metal could not create a buffer fill blit encoder");
            return false;
        }

        const std::uint8_t byte = static_cast<std::uint8_t>(value);
        if (value == static_cast<std::uint32_t>(byte) * 0x01010101u)
        {
            [encoder fillBuffer:mImpl->buffer
                          range:NSMakeRange(offset, length)
                          value:byte];
        }
        else
        {
            const std::vector<std::uint32_t> pattern(length / sizeof(value), value);
            id<MTLBuffer> staging = [mImpl->device
                newBufferWithBytes:pattern.data()
                          length:length
                         options:MTLResourceStorageModeShared |
                                 MTLResourceCPUCacheModeWriteCombined];
            if (!staging)
            {
                [encoder endEncoding];
                resources.endEncoder();
                setError(error, "Metal could not allocate buffer-fill staging storage");
                return false;
            }
            RP::View staging_view;
            if (!stagingView(mImpl->registry, staging, length, staging_view, error) ||
                !resources.use(staging_view, RP::Access::read))
            { [encoder endEncoding]; resources.endEncoder(); return false; }
            [encoder copyFromBuffer:staging
                       sourceOffset:0
                           toBuffer:mImpl->buffer
                  destinationOffset:offset
                               size:length];
        }
        [encoder endEncoding];
        resources.endEncoder();
        return true;
    }
}

bool ALMetalBuffer::copyFrom(ALMetalCommandBuffer& command_buffer,
                             const ALMetalBuffer& source,
                             std::size_t source_offset,
                             std::size_t destination_offset,
                             std::size_t length,
                             std::string* error)
{
    if (!checkedRange(source.mDescriptor.length, source_offset, length, error) ||
        !checkedRange(mDescriptor.length, destination_offset, length, error))
    {
        return false;
    }
    if (&source == this &&
        !(source_offset + length <= destination_offset ||
          destination_offset + length <= source_offset))
    {
        setError(error, "Metal same-buffer copy ranges overlap");
        return false;
    }
    if (command_buffer.isCommitted())
    {
        setError(error, "Cannot copy with an already committed Metal command buffer");
        return false;
    }
    if (source.mImpl->device != mImpl->device ||
        command_buffer.nativeDevice() != (__bridge void*)mImpl->device)
    {
        setError(error, "Metal buffer copy resources use different devices");
        return false;
    }

    @autoreleasepool
    {
        TransferResourcePass resources(command_buffer, RP::Pass::blit, error);
        if (!resources || !resources.use(source.resourceView(), RP::Access::read) ||
            !resources.use(mImpl->resource_view, RP::Access::write)) return false;
        id<MTLCommandBuffer> command =
            (__bridge id<MTLCommandBuffer>)command_buffer.nativeHandleForEncoding();
        resources.beginEncoder();
        id<MTLBlitCommandEncoder> encoder = [command blitCommandEncoder];
        if (!encoder)
        {
            setError(error, "Metal could not create a buffer copy blit encoder");
            return false;
        }
        [encoder copyFromBuffer:source.mImpl->buffer
                   sourceOffset:source_offset
                       toBuffer:mImpl->buffer
              destinationOffset:destination_offset
                           size:length];
        [encoder endEncoding];
        resources.endEncoder();
        return true;
    }
}

bool ALMetalBuffer::readback(const ALMetalDevice& device,
                             std::size_t offset,
                             void* bytes,
                             std::size_t length,
                             std::string* error) const
{
    if (!bytes)
    {
        setError(error, "Cannot read a Metal buffer into a null destination");
        return false;
    }
    if (!checkedRange(mDescriptor.length, offset, length, error))
    {
        return false;
    }
    if (device.nativeHandle() != (__bridge void*)mImpl->device)
    {
        setError(error, "Metal buffer and readback device do not match");
        return false;
    }
    @autoreleasepool
    {
        if (mDescriptor.storage == ALMetalStorageMode::shared)
        {
            // A command committed after the buffer's producers establishes an
            // explicit completion point on the device's ordered queue before
            // coherent shared memory is read by the CPU.
            auto completion = device.makeCommandBuffer(
                "Alchemy shared buffer readback completion", error);
            if (!completion) return false;
            if (device.resourcePlanningMode() == ALMetalResourcePlanMode::enabled &&
                !mImpl->resource_view.canReadAfterQueueBarrier())
            { setError(error, "Metal shared buffer readback requires its uncommitted producer owner to settle"); return false; }
            TransferResourcePass resources(*completion, RP::Pass::readback, error);
            if (!resources || !resources.use(mImpl->resource_view, RP::Access::read) || !resources.end()) return false;
            if (!completion->commitAndWait(error))
            {
                return false;
            }
            return read(offset, bytes, length, error);
        }

        id<MTLBuffer> staging = [mImpl->device newBufferWithLength:length
                                                          options:MTLResourceStorageModeShared];
        if (!staging)
        {
            setError(error, "Metal could not allocate the buffer readback staging resource");
            return false;
        }
        auto command_buffer = device.makeCommandBuffer("Alchemy buffer readback", error);
        if (!command_buffer)
        {
            return false;
        }
        RP::View staging_view;
        if (!stagingView(mImpl->registry, staging, length, staging_view, error)) return false;
        if (device.resourcePlanningMode() == ALMetalResourcePlanMode::enabled &&
            !mImpl->resource_view.canReadAfterQueueBarrier())
        { setError(error, "Metal buffer readback requires its uncommitted producer owner to settle"); return false; }
        TransferResourcePass resources(*command_buffer, RP::Pass::readback, error);
        if (!resources || !resources.use(mImpl->resource_view, RP::Access::read) ||
            !resources.use(staging_view, RP::Access::write)) return false;
        id<MTLCommandBuffer> command = (__bridge id<MTLCommandBuffer>)command_buffer->nativeHandleForEncoding();
        resources.beginEncoder();
        id<MTLBlitCommandEncoder> encoder = [command blitCommandEncoder];
        if (!encoder)
        {
            setError(error, "Metal could not create a buffer readback blit encoder");
            return false;
        }
        [encoder copyFromBuffer:mImpl->buffer
                   sourceOffset:offset
                       toBuffer:staging
              destinationOffset:0
                           size:length];
        [encoder endEncoding];
        resources.endEncoder();
        if (!resources.end()) return false;
        if (!command_buffer->commitAndWait(error))
        {
            return false;
        }
        std::memcpy(bytes, staging.contents, length);
        return true;
    }
}

struct ALMetalVisibilityResultBatch::Impl
{
    id<MTLDevice> device = nil;
    std::unique_ptr<ALMetalBuffer> buffer;
    id<MTLCommandBuffer> command = nil;
    std::uint64_t session_id = 0, command_id = 0;
    std::shared_ptr<const ALMetalCommandCompletion> completion;
    std::size_t result_count = 0;
};

ALMetalVisibilityResultBatch::ALMetalVisibilityResultBatch(
    std::unique_ptr<Impl> impl)
: mImpl(std::move(impl))
{
}

ALMetalVisibilityResultBatch::~ALMetalVisibilityResultBatch() = default;

std::shared_ptr<ALMetalVisibilityResultBatch>
ALMetalVisibilityResultBatch::create(const ALMetalDevice& device,
                                     std::size_t result_count,
                                     std::string* error)
{
    @autoreleasepool
    {
        if (!device.nativeHandle() || result_count == 0 ||
            result_count >
                std::numeric_limits<std::size_t>::max() / sizeof(std::uint64_t))
        {
            setError(error,
                     "Metal visibility results require a device and a non-empty bounded result count");
            return nullptr;
        }
        ALMetalBufferDescriptor descriptor;
        descriptor.length = result_count * sizeof(std::uint64_t);
        descriptor.storage = ALMetalStorageMode::shared;
        descriptor.cpu_cache = ALMetalCpuCacheMode::default_cache;
        descriptor.label = "Alchemy visibility results";
        auto buffer = ALMetalBuffer::create(device, descriptor, error);
        if (!buffer || !buffer->mappedBytes())
        {
            return nullptr;
        }
        std::memset(buffer->mappedBytes(), 0, descriptor.length);

        auto impl = std::make_unique<Impl>();
        impl->device = (__bridge id<MTLDevice>)device.nativeHandle();
        impl->buffer = std::move(buffer);
        impl->result_count = result_count;
        return std::shared_ptr<ALMetalVisibilityResultBatch>(
            new ALMetalVisibilityResultBatch(std::move(impl)));
    }
}

std::size_t ALMetalVisibilityResultBatch::resultCount() const noexcept
{
    return mImpl ? mImpl->result_count : 0;
}

ALMetalVisibilityResultBatch::Status
ALMetalVisibilityResultBatch::status() const noexcept
{
    if (!mImpl || !mImpl->buffer || !mImpl->command)
    {
        return Status::failed;
    }
    if (mImpl->command.status < MTLCommandBufferStatusCommitted &&
        mImpl->completion && mImpl->completion->isComplete())
    {
        // The C++ producer was abandoned. Retaining the native command here
        // must not leave query consumers pending forever (PPD-097).
        return Status::failed;
    }
    switch (mImpl->command.status)
    {
        case MTLCommandBufferStatusCompleted:
            return Status::ready;
        case MTLCommandBufferStatusError:
            return Status::failed;
        default:
            return Status::pending;
    }
}

bool ALMetalVisibilityResultBatch::result(
    std::size_t index, std::uint64_t& value) const noexcept
{
    value = 0;
    if (status() != Status::ready || index >= resultCount() ||
        !mImpl->buffer->mappedBytes())
    {
        return false;
    }
    value = static_cast<const std::uint64_t*>(
        mImpl->buffer->mappedBytes())[index];
    return true;
}

bool ALMetalVisibilityResultBatch::wait(
    std::size_t index, std::uint64_t& value, std::string* error) const
{
    value = 0;
    if (!mImpl || !mImpl->command || index >= resultCount())
    {
        setError(error, "Metal visibility result is unavailable");
        return false;
    }
    const MTLCommandBufferStatus command_status = mImpl->command.status;
    if (command_status < MTLCommandBufferStatusCommitted)
    {
        setError(error,
                 "Metal visibility command has not been committed");
        return false;
    }
    const auto begin = mImpl->session_id ? D::machTimeNs() : 0;
    [mImpl->command waitUntilCompleted];
    if (begin) D::pacingCallback(mImpl->session_id, "fx_wait",
        {mImpl->command_id, begin, D::machTimeNs(), D::forensicsThread(), 3,
         static_cast<std::uint64_t>(mImpl->command.status), D::currentFrameTag().frame_id});
    if (mImpl->command.status != MTLCommandBufferStatusCompleted)
    {
        NSString* description = mImpl->command.error.localizedDescription;
        const char* utf8 = description.UTF8String;
        setError(error, utf8 && *utf8
            ? std::string(utf8)
            : "Metal visibility command did not complete successfully");
        return false;
    }
    return result(index, value);
}

void* ALMetalVisibilityResultBatch::nativeBufferHandle() const noexcept
{
    return mImpl && mImpl->buffer
        ? mImpl->buffer->nativeHandle() : nullptr;
}

bool ALMetalVisibilityResultBatch::attachCommand(
    const ALMetalCommandBuffer& command, std::string* error)
{
    if (!mImpl || !mImpl->buffer || !command.nativeHandleForEncoding() ||
        command.nativeDevice() != (__bridge void*)mImpl->device)
    {
        setError(error,
                 "Metal visibility results and command use different devices");
        return false;
    }
    mImpl->command =
        (__bridge id<MTLCommandBuffer>)command.nativeHandleForEncoding();
    mImpl->completion = command.completionToken();
    mImpl->session_id = command.diagnosticTier() ? D::pacingSession() : 0;
    mImpl->command_id = mImpl->session_id ? command.diagnosticCommandID() : 0;
    return true;
}

struct ALMetalTextureAllocationRecord
{
    explicit ALMetalTextureAllocationRecord(const ALMetalTextureDescriptor& value)
    : descriptor(value) {}
    ~ALMetalTextureAllocationRecord() { recordTextureDestroyed(descriptor); }
    ALMetalTextureDescriptor descriptor;
};

#include "almetalprobemips_native.inl"
struct ALMetalTexture::Impl
{
    std::shared_ptr<ALProbeMips::Slot> probe_slot;
    std::unique_ptr<ALMetalTexture> preview;
    bool slot_refused=false;
    id<MTLDevice> device = nil;
    id<MTLTexture> texture = nil;
    id<MTLTexture> shader_view = nil;
    id<MTLTexture> linear_view = nil;
    std::mutex linear_view_mutex;
    // Created lazily only when a second wrapper shares this allocation.
    // Allocation telemetry retires once, at the last wrapper's destruction.
    std::shared_ptr<const ALMetalTextureAllocationRecord> allocation_record;
    std::shared_ptr<RP::Plan> registry;
    RP::View resource_view;
};

ALMetalTexture::ALMetalTexture(std::unique_ptr<Impl> impl, ALMetalTextureDescriptor descriptor)
: mImpl(std::move(impl)),
  mDescriptor(std::move(descriptor)),
  mEstimatedAllocationBytes(textureAllocationBytes(mDescriptor))
{
}

ALMetalTexture::~ALMetalTexture()
{
    if (!mImpl || !mImpl->allocation_record)
        recordTextureDestroyed(mDescriptor);
}

std::unique_ptr<ALMetalTexture> ALMetalTexture::retainSharedBacking(
    const ALMetalTexture& source, std::string* error)
{
    if (!source.mImpl || !source.mImpl->texture)
    {
        setError(error, "Cannot retain an unavailable Metal texture backing");
        return nullptr;
    }
    auto impl = std::make_unique<Impl>();
    ALMetalTextureDescriptor descriptor = source.mDescriptor;
    std::lock_guard<std::mutex> lock(source.mImpl->linear_view_mutex);
    if (!source.mImpl->allocation_record)
    {
        source.mImpl->allocation_record =
            std::make_shared<ALMetalTextureAllocationRecord>(source.mDescriptor);
    }
    impl->probe_slot = source.mImpl->probe_slot;
    impl->slot_refused = source.mImpl->slot_refused;
    impl->allocation_record = source.mImpl->allocation_record;
    impl->device = source.mImpl->device;
    impl->texture = source.mImpl->texture;
    impl->shader_view = source.mImpl->shader_view;
    impl->linear_view = source.mImpl->linear_view;
    impl->registry = source.mImpl->registry;
    impl->resource_view = source.mImpl->resource_view;
    return std::unique_ptr<ALMetalTexture>(
        new ALMetalTexture(std::move(impl), std::move(descriptor)));
}

std::unique_ptr<ALMetalTexture> ALMetalTexture::create(
    const ALMetalDevice& device,
    const ALMetalTextureDescriptor& descriptor,
    std::string* error)
{
    @autoreleasepool
    {
        if (!device.nativeHandle())
        {
            setError(error, "Cannot create a Metal texture without a device");
            return nullptr;
        }
        if (pixelFormat(descriptor.format) == MTLPixelFormatInvalid ||
            descriptor.width == 0 || descriptor.height == 0 ||
            descriptor.array_length == 0 || descriptor.mipmap_level_count == 0)
        {
            setError(error, "Metal texture descriptor has an invalid format or dimension");
            return nullptr;
        }
        if (descriptor.width > device.info().max_texture_2d_dimension ||
            descriptor.height > device.info().max_texture_2d_dimension)
        {
            setError(error, "Metal texture dimensions exceed the selected device limit");
            return nullptr;
        }
        if (descriptor.mipmap_level_count > maxMipLevels(descriptor.width, descriptor.height))
        {
            setError(error, "Metal texture mip count exceeds its dimensions");
            return nullptr;
        }
        const bool multisample = descriptor.type == ALMetalTextureType::texture_2d_multisample;
        if ((multisample && (descriptor.sample_count <= 1 || descriptor.mipmap_level_count != 1 ||
                             descriptor.array_length != 1)) ||
            (!multisample && descriptor.sample_count != 1))
        {
            setError(error, "Metal texture sample count does not match its texture type");
            return nullptr;
        }
        if (descriptor.type != ALMetalTextureType::texture_2d_array &&
            descriptor.type != ALMetalTextureType::texture_cube_array &&
            descriptor.array_length != 1)
        {
            setError(error, "Only an array Metal texture accepts array_length greater than one");
            return nullptr;
        }
        if (descriptor.storage == ALMetalStorageMode::memoryless &&
            (!alMetalHasUsage(descriptor.usage, ALMetalTextureUsage::render_target) ||
             alMetalHasUsage(descriptor.usage, ALMetalTextureUsage::shader_read) ||
             alMetalHasUsage(descriptor.usage, ALMetalTextureUsage::shader_write)))
        {
            setError(error, "Memoryless Metal textures must be render-target-only");
            return nullptr;
        }

        id<MTLDevice> native_device = (__bridge id<MTLDevice>)device.nativeHandle();
        if (formatBlockWidth(descriptor.format) > 1 && !native_device.supportsBCTextureCompression)
        {
            setError(error, "Metal device does not support BC-compressed textures");
            return nullptr;
        }
        if (multisample && ![native_device supportsTextureSampleCount:descriptor.sample_count])
        {
            setError(error, "Metal device does not support the requested sample count");
            return nullptr;
        }

        MTLTextureDescriptor* native_descriptor = [[MTLTextureDescriptor alloc] init];
        native_descriptor.textureType = textureType(descriptor.type);
        native_descriptor.pixelFormat = pixelFormat(descriptor.format);
        native_descriptor.width = descriptor.width;
        native_descriptor.height = descriptor.height;
        native_descriptor.depth = 1;
        native_descriptor.arrayLength = descriptor.array_length;
        native_descriptor.mipmapLevelCount = descriptor.mipmap_level_count;
        native_descriptor.sampleCount = descriptor.sample_count;
        native_descriptor.storageMode = storageMode(descriptor.storage);
        native_descriptor.hazardTrackingMode = descriptor.hazard_tracking == ALMetalHazardTrackingMode::tracked
            ? MTLHazardTrackingModeTracked : MTLHazardTrackingModeUntracked;
        native_descriptor.cpuCacheMode = MTLCPUCacheModeDefaultCache;
        native_descriptor.usage = textureUsage(descriptor.usage);
        // Swizzle and compatible linear/sRGB views need no PixelFormatView
        // usage. Avoid unnecessarily disabling lossless texture compression.

        const auto begin = D::forensicsEnabled() ? D::machTimeNs() : 0;
        id<MTLTexture> texture = [native_device newTextureWithDescriptor:native_descriptor];
        const auto end = begin ? D::machTimeNs() : 0;
        if (!texture)
        {
            setError(error, "Metal device could not allocate the texture");
            return nullptr;
        }
        texture.label = toNSString(descriptor.label);

        id<MTLTexture> shader_view = nil;
        if (!hasIdentitySwizzle(descriptor))
        {
            const MTLTextureSwizzleChannels channels = MTLTextureSwizzleChannelsMake(
                textureSwizzle(descriptor.swizzle[0]),
                textureSwizzle(descriptor.swizzle[1]),
                textureSwizzle(descriptor.swizzle[2]),
                textureSwizzle(descriptor.swizzle[3]));
            shader_view = [texture
                newTextureViewWithPixelFormat:native_descriptor.pixelFormat
                                  textureType:native_descriptor.textureType
                                       levels:NSMakeRange(0, descriptor.mipmap_level_count)
                                       slices:NSMakeRange(0, sliceCount(descriptor))
                                      swizzle:channels];
            if (!shader_view)
            {
                setError(error, "Metal could not create the requested texture swizzle view");
                return nullptr;
            }
            shader_view.label = toNSString(descriptor.label + " swizzle");
        }

        auto impl = std::make_unique<Impl>();
        impl->device = native_device;
        impl->texture = texture;
        impl->shader_view = shader_view;
        if (device.resourcePlanningMode() != ALMetalResourcePlanMode::disabled)
            impl->registry = device.resourcePlan();
        RP::Description allocation;
        allocation.kind = RP::Kind::texture; allocation.declared_bytes = textureAllocationBytes(descriptor);
        allocation.memoryless = descriptor.storage == ALMetalStorageMode::memoryless;
        if (!allocationView(impl->registry, texture, allocation, impl->resource_view, error, descriptor.label)) return nullptr;
        if (descriptor.image_source && descriptor.type == ALMetalTextureType::texture_2d &&
            descriptor.storage == ALMetalStorageMode::private_gpu && descriptor.sample_count == 1 &&
            descriptor.usage == ALMetalTextureUsage::shader_read && !texture.heap &&
            !texture.parentTexture && !texture.buffer && !texture.isFramebufferOnly)
        {
            impl->resource_view.markImageSource((__bridge const void*)native_device);
            if (ALProbeMips::enabled && descriptor.format == ALMetalPixelFormat::rgba8_unorm_srgb &&
                descriptor.array_length == 1 && descriptor.hazard_tracking == ALMetalHazardTrackingMode::tracked &&
                ALProbeMips::level(descriptor.width,descriptor.height,descriptor.mipmap_level_count))
            {
                impl->probe_slot=ALProbeMips::admit();
                impl->slot_refused=!impl->probe_slot;
            }
        }
        if (begin) observeAllocation(device, impl->resource_view, allocation, texture, begin, end);
        auto result = std::unique_ptr<ALMetalTexture>(
            new ALMetalTexture(std::move(impl), descriptor));
        recordTextureCreated(descriptor);
        return result;
    }
}

std::unique_ptr<ALMetalTexture> ALMetalTexture::createFromIOSurface(
    const ALMetalDevice& device,
    void* iosurface,
    std::uint32_t plane,
    const ALMetalTextureDescriptor& descriptor,
    std::string* error)
{
    @autoreleasepool
    {
        IOSurfaceRef surface = static_cast<IOSurfaceRef>(iosurface);
        if (!device.nativeHandle() || !surface)
        {
            setError(error, "Cannot import a Metal texture without a device and IOSurface");
            return nullptr;
        }
        if (descriptor.type != ALMetalTextureType::texture_2d ||
            descriptor.storage != ALMetalStorageMode::shared ||
            descriptor.format != ALMetalPixelFormat::bgra8_unorm ||
            descriptor.width == 0 || descriptor.height == 0 ||
            descriptor.array_length != 1 ||
            descriptor.mipmap_level_count != 1 ||
            descriptor.sample_count != 1 ||
            pixelFormat(descriptor.format) == MTLPixelFormatInvalid ||
            !hasIdentitySwizzle(descriptor))
        {
            setError(error, "IOSurface import requires one shared BGRA8, identity-swizzled 2D Metal level");
            return nullptr;
        }
        if (descriptor.width > device.info().max_texture_2d_dimension ||
            descriptor.height > device.info().max_texture_2d_dimension)
        {
            setError(error, "IOSurface dimensions exceed the selected Metal device limit");
            return nullptr;
        }
        const std::size_t plane_count = IOSurfaceGetPlaneCount(surface);
        if ((plane_count == 0 && plane != 0) ||
            (plane_count != 0 && plane >= plane_count))
        {
            setError(error, "IOSurface import plane is out of range");
            return nullptr;
        }
        const std::size_t surface_width = plane_count == 0
            ? IOSurfaceGetWidth(surface)
            : IOSurfaceGetWidthOfPlane(surface, plane);
        const std::size_t surface_height = plane_count == 0
            ? IOSurfaceGetHeight(surface)
            : IOSurfaceGetHeightOfPlane(surface, plane);
        if (descriptor.width != surface_width ||
            descriptor.height != surface_height)
        {
            setError(error, "IOSurface dimensions do not match the Metal texture descriptor");
            return nullptr;
        }
        const std::size_t surface_element_bytes = plane_count == 0
            ? IOSurfaceGetBytesPerElement(surface)
            : IOSurfaceGetBytesPerElementOfPlane(surface, plane);
        const std::size_t surface_row_bytes = plane_count == 0
            ? IOSurfaceGetBytesPerRow(surface)
            : IOSurfaceGetBytesPerRowOfPlane(surface, plane);
        if (surface_element_bytes != 4 ||
            surface_row_bytes < surface_width * surface_element_bytes ||
            surface_row_bytes % 16 != 0)
        {
            setError(error, "IOSurface BGRA rows are incompatible with Metal texture alignment");
            return nullptr;
        }

        id<MTLDevice> native_device =
            (__bridge id<MTLDevice>)device.nativeHandle();
        MTLTextureDescriptor* native_descriptor =
            [[MTLTextureDescriptor alloc] init];
        native_descriptor.textureType = MTLTextureType2D;
        native_descriptor.pixelFormat = pixelFormat(descriptor.format);
        native_descriptor.width = descriptor.width;
        native_descriptor.height = descriptor.height;
        native_descriptor.depth = 1;
        native_descriptor.arrayLength = 1;
        native_descriptor.mipmapLevelCount = 1;
        native_descriptor.sampleCount = 1;
        native_descriptor.storageMode = MTLStorageModeShared;
        native_descriptor.hazardTrackingMode =
            descriptor.hazard_tracking == ALMetalHazardTrackingMode::tracked
                ? MTLHazardTrackingModeTracked
                : MTLHazardTrackingModeUntracked;
        native_descriptor.cpuCacheMode = MTLCPUCacheModeDefaultCache;
        native_descriptor.usage = textureUsage(descriptor.usage);

        id<MTLTexture> texture = [native_device
            newTextureWithDescriptor:native_descriptor
                           iosurface:surface
                               plane:plane];
        if (!texture)
        {
            setError(error, "Metal device could not import the IOSurface texture");
            return nullptr;
        }
        texture.label = toNSString(descriptor.label);

        auto impl = std::make_unique<Impl>();
        impl->device = native_device;
        impl->texture = texture;
        if (device.resourcePlanningMode() != ALMetalResourcePlanMode::disabled)
            impl->registry = device.resourcePlan();
        RP::Description allocation;
        allocation.kind = RP::Kind::texture; allocation.origin = RP::Origin::external_unknown;
        if (!allocationView(impl->registry, texture, allocation, impl->resource_view, error, descriptor.label)) return nullptr;
        auto result = std::unique_ptr<ALMetalTexture>(
            new ALMetalTexture(std::move(impl), descriptor));
        recordTextureCreated(descriptor);
        return result;
    }
}

const RP::View& ALMetalTexture::resourceView() const noexcept
{ static const RP::View unavailable; return mImpl ? mImpl->resource_view : unavailable; }
bool ALMetalTexture::issueResourceGeneration(const std::shared_ptr<RP::Command>& current) noexcept
{
    if (mImpl && mImpl->probe_slot) mImpl->probe_slot->invalidate();
    return mImpl && mImpl->resource_view.issueGeneration(current); }

void* ALMetalTexture::nativeHandle() const noexcept
{
    if (!mImpl)
    {
        return nullptr;
    }
    return (__bridge void*)(mImpl->shader_view ? mImpl->shader_view : mImpl->texture);
}

void* ALMetalTexture::nativeDevice() const noexcept
{
    return mImpl ? (__bridge void*)mImpl->device : nullptr;
}

void* ALMetalTexture::nativeLinearHandle() const noexcept
{
    if (!mImpl)
    {
        return nullptr;
    }
    const MTLPixelFormat linear_format = pixelFormat(
        alMetalLinearFormat(mDescriptor.format));
    if (linear_format == pixelFormat(mDescriptor.format))
    {
        return nativeHandle();
    }

    // A viewer can own thousands of sRGB mirrors but only a small fraction
    // are resized. Defer the compatible view object until a raw-storage
    // operation actually needs it.
    std::lock_guard<std::mutex> lock(mImpl->linear_view_mutex);
    if (!mImpl->linear_view)
    {
        @autoreleasepool
        {
            const MTLTextureSwizzleChannels channels = MTLTextureSwizzleChannelsMake(
                textureSwizzle(mDescriptor.swizzle[0]),
                textureSwizzle(mDescriptor.swizzle[1]),
                textureSwizzle(mDescriptor.swizzle[2]),
                textureSwizzle(mDescriptor.swizzle[3]));
            mImpl->linear_view = [mImpl->texture
                newTextureViewWithPixelFormat:linear_format
                                  textureType:mImpl->texture.textureType
                                       levels:NSMakeRange(0, mDescriptor.mipmap_level_count)
                                       slices:NSMakeRange(0, sliceCount(mDescriptor))
                                      swizzle:channels];
            if (mImpl->linear_view)
            {
                mImpl->linear_view.label = toNSString(
                    mDescriptor.label + " linear storage view");
            }
        }
    }
    return (__bridge void*)mImpl->linear_view;
}

// A controlled mip-range view changes only what is sampled. Native identity,
// plan and retirement remain those of the full allocation. Never count this
// as an eliminated original. Only the synchronous visual trial calls here.
const ALMetalTexture* ALMetalTexture::probePreview(unsigned skip) const noexcept
{
    const auto& d=mDescriptor;
    if (!mImpl || !d.image_source || !skip || skip>=d.mipmap_level_count ||
        d.type!=ALMetalTextureType::texture_2d || d.array_length!=1 || d.sample_count!=1 ||
        d.usage!=ALMetalTextureUsage::shader_read) return nullptr;
    auto& view=mImpl->preview;
    if (view && view->descriptor().mipmap_level_count==d.mipmap_level_count-skip &&
        view->resourceView().generation()==resourceView().generation()) return view.get();
    try
    {
        auto result=retainSharedBacking(*this,nullptr);
        if (!result) return nullptr;
        const auto channels=MTLTextureSwizzleChannelsMake(textureSwizzle(d.swizzle[0]),
            textureSwizzle(d.swizzle[1]),textureSwizzle(d.swizzle[2]),textureSwizzle(d.swizzle[3]));
        const auto levels=NSMakeRange(skip,d.mipmap_level_count-skip);
        const auto make=[&](MTLPixelFormat format) {
            return [mImpl->texture newTextureViewWithPixelFormat:format textureType:MTLTextureType2D
                levels:levels slices:NSMakeRange(0,1) swizzle:channels];
        };
        auto& dst=*result->mImpl;
        dst.shader_view=make(pixelFormat(d.format));
        dst.linear_view=alMetalLinearFormat(d.format)==d.format ? dst.shader_view :
            make(pixelFormat(alMetalLinearFormat(d.format)));
        if (!dst.shader_view || !dst.linear_view) return nullptr;
        dst.probe_slot.reset();
        result->mDescriptor.width=width(skip);
        result->mDescriptor.height=height(skip);
        result->mDescriptor.mipmap_level_count-=skip;
        view=std::move(result);
        return view.get();
    }
    catch (...) { return nullptr; }
}

const ALMetalTextureDescriptor& ALMetalTexture::descriptor() const noexcept
{
    return mDescriptor;
}

std::uint64_t ALMetalTexture::estimatedAllocationBytes() const noexcept
{
    return mEstimatedAllocationBytes;
}

void ALMetalTexture::setLabel(const std::string& label)
{
    if (mDescriptor.label == label) return;
    @autoreleasepool
    {
        NSString* value = [[NSString alloc] initWithBytes:label.data()
            length:label.size() encoding:NSUTF8StringEncoding];
        if (!value) return;
        mDescriptor.label = label;
        if (!mImpl) return;
        std::lock_guard<std::mutex> lock(mImpl->linear_view_mutex);
        mImpl->texture.label = value;
        if (mImpl->shader_view) mImpl->shader_view.label = value;
        if (mImpl->linear_view) mImpl->linear_view.label = value;
    }
}

std::uint32_t ALMetalTexture::width(std::uint32_t mip_level) const noexcept
{
    return mip_level < mDescriptor.mipmap_level_count ? mipDimension(mDescriptor.width, mip_level) : 0;
}

std::uint32_t ALMetalTexture::height(std::uint32_t mip_level) const noexcept
{
    return mip_level < mDescriptor.mipmap_level_count ? mipDimension(mDescriptor.height, mip_level) : 0;
}

std::size_t ALMetalTexture::bytesPerPixel() const noexcept
{
    return formatBytesPerPixel(mDescriptor.format);
}

std::uint32_t ALMetalTexture::blockWidth() const noexcept
{
    return formatBlockWidth(mDescriptor.format);
}

std::uint32_t ALMetalTexture::blockHeight() const noexcept
{
    return formatBlockHeight(mDescriptor.format);
}

std::size_t ALMetalTexture::bytesPerBlock() const noexcept
{
    return formatBytesPerBlock(mDescriptor.format);
}

bool ALMetalTexture::isCompressed() const noexcept
{
    return blockWidth() > 1 || blockHeight() > 1;
}

#include "almetalprobemips_copy.inl"

bool ALMetalTexture::upload(ALMetalCommandBuffer& command_buffer,
                            std::uint32_t mip_level,
                            std::uint32_t slice,
                            ALMetalRegion2D region,
                            const void* bytes,
                            std::size_t bytes_per_row,
                            std::string* error)
{
    if (mImpl && mImpl->probe_slot) mImpl->probe_slot->invalidate();

    if (!bytes)
    {
        setError(error, "Cannot upload a Metal texture from a null source");
        return false;
    }
    if (mDescriptor.type == ALMetalTextureType::texture_2d_multisample ||
        mDescriptor.storage == ALMetalStorageMode::memoryless)
    {
        setError(error, "Multisample and memoryless Metal textures cannot receive CPU uploads");
        return false;
    }
    if (mDescriptor.format ==
        ALMetalPixelFormat::depth32_float_stencil8)
    {
        setError(
            error,
            "Combined Metal depth-stencil textures cannot receive an interleaved CPU upload");
        return false;
    }
    if (!normalizedRegion(mDescriptor, mip_level, slice, &region, error))
    {
        return false;
    }
    TextureTransferLayout layout;
    if (!textureTransferLayout(mDescriptor, mip_level, region, &layout, error))
    {
        return false;
    }
    if (bytes_per_row < layout.tight_row)
    {
        setError(error, "Metal texture upload row pitch is too small");
        return false;
    }
    if (command_buffer.isCommitted() ||
        command_buffer.nativeDevice() != (__bridge void*)mImpl->device)
    {
        setError(error, "Metal texture upload requires an uncommitted command buffer from the same device");
        return false;
    }

    @autoreleasepool
    {
        const MTLRegion native_region = MTLRegionMake2D(region.x, region.y, region.width, region.height);
        if (mDescriptor.storage == ALMetalStorageMode::shared)
        {
            [mImpl->texture replaceRegion:native_region
                              mipmapLevel:mip_level
                                    slice:slice
                                withBytes:bytes
                              bytesPerRow:bytes_per_row
                            bytesPerImage:bytes_per_row * layout.rows];
            return true;
        }

        const std::size_t aligned_row = alignUp(layout.tight_row, 256);
        if (aligned_row > std::numeric_limits<std::size_t>::max() / layout.rows)
        {
            setError(error, "Metal texture upload staging size overflowed");
            return false;
        }
        const std::size_t staging_size = aligned_row * layout.rows;
        id<MTLBuffer> staging = [mImpl->device
            newBufferWithLength:staging_size
                         options:MTLResourceStorageModeShared | MTLResourceCPUCacheModeWriteCombined];
        if (!staging)
        {
            setError(error, "Metal could not allocate the texture upload staging resource");
            return false;
        }
        auto* destination = static_cast<std::uint8_t*>(staging.contents);
        const auto* source = static_cast<const std::uint8_t*>(bytes);
        for (std::uint32_t row = 0; row < layout.rows; ++row)
        {
            std::memcpy(destination + row * aligned_row,
                        source + row * bytes_per_row,
                        layout.tight_row);
        }

        RP::View staging_view;
        if (!stagingView(mImpl->registry, staging, staging_size, staging_view, error)) return false;
        TransferResourcePass resources(command_buffer, RP::Pass::blit, error);
        if (!resources || !resources.use(staging_view, RP::Access::read) ||
            !resources.use(mImpl->resource_view, RP::Access::write)) return false;
        id<MTLCommandBuffer> command = (__bridge id<MTLCommandBuffer>)command_buffer.nativeHandleForEncoding();
        resources.beginEncoder();
        id<MTLBlitCommandEncoder> encoder = [command blitCommandEncoder];
        if (!encoder)
        {
            setError(error, "Metal could not create a texture upload blit encoder");
            return false;
        }
        [encoder copyFromBuffer:staging
                   sourceOffset:0
              sourceBytesPerRow:aligned_row
            sourceBytesPerImage:staging_size
                     sourceSize:MTLSizeMake(region.width, region.height, 1)
                      toTexture:mImpl->texture
               destinationSlice:slice
               destinationLevel:mip_level
              destinationOrigin:MTLOriginMake(region.x, region.y, 0)];
        [encoder endEncoding];
        resources.endEncoder();
        return true;
    }
}

bool ALMetalTexture::copyFrom(ALMetalCommandBuffer& command_buffer,
                              const ALMetalTexture& source,
                              ALMetalTextureCopy copy,
                              std::string* error)
{
    if (mImpl && mImpl->probe_slot) mImpl->probe_slot->invalidate();

    if (!mImpl || !source.mImpl)
    {
        setError(error, "Metal texture copy requires live source and destination textures");
        return false;
    }
    if (mDescriptor.type == ALMetalTextureType::texture_2d_multisample ||
        source.mDescriptor.type == ALMetalTextureType::texture_2d_multisample ||
        mDescriptor.storage == ALMetalStorageMode::memoryless ||
        source.mDescriptor.storage == ALMetalStorageMode::memoryless)
    {
        setError(error, "Multisample and memoryless Metal textures cannot use a direct blit copy");
        return false;
    }
    if (mDescriptor.format != source.mDescriptor.format)
    {
        setError(error, "Metal texture copy requires matching pixel formats");
        return false;
    }
    if (mImpl->device != source.mImpl->device)
    {
        setError(error, "Metal texture copy source and destination use different devices");
        return false;
    }
    if (!normalizedRegion(source.mDescriptor, copy.source_mip_level,
                          copy.source_slice, &copy.source_region, error))
    {
        return false;
    }
    TextureTransferLayout source_layout;
    if (!textureTransferLayout(source.mDescriptor, copy.source_mip_level,
                               copy.source_region, &source_layout, error))
    {
        return false;
    }

    ALMetalRegion2D destination_region{
        copy.destination_x,
        copy.destination_y,
        copy.source_region.width,
        copy.source_region.height,
    };
    if (!normalizedRegion(mDescriptor, copy.destination_mip_level,
                          copy.destination_slice, &destination_region, error))
    {
        return false;
    }
    TextureTransferLayout destination_layout;
    if (!textureTransferLayout(mDescriptor, copy.destination_mip_level,
                               destination_region, &destination_layout, error))
    {
        return false;
    }
    if (command_buffer.isCommitted() ||
        command_buffer.nativeDevice() != (__bridge void*)mImpl->device)
    {
        setError(error, "Metal texture copy requires an uncommitted command buffer from the same device");
        return false;
    }

    @autoreleasepool
    {
        TransferResourcePass resources(command_buffer, RP::Pass::blit, error);
        if (!resources || !resources.use(source.resourceView(), RP::Access::read) ||
            !resources.use(mImpl->resource_view, RP::Access::write)) return false;
        id<MTLCommandBuffer> command = (__bridge id<MTLCommandBuffer>)command_buffer.nativeHandleForEncoding();
        resources.beginEncoder();
        id<MTLBlitCommandEncoder> encoder = [command blitCommandEncoder];
        if (!encoder)
        {
            setError(error, "Metal could not create a texture copy blit encoder");
            return false;
        }
        [encoder copyFromTexture:source.mImpl->texture
                     sourceSlice:copy.source_slice
                     sourceLevel:copy.source_mip_level
                    sourceOrigin:MTLOriginMake(copy.source_region.x, copy.source_region.y, 0)
                      sourceSize:MTLSizeMake(copy.source_region.width, copy.source_region.height, 1)
                       toTexture:mImpl->texture
                destinationSlice:copy.destination_slice
                destinationLevel:copy.destination_mip_level
               destinationOrigin:MTLOriginMake(copy.destination_x, copy.destination_y, 0)];
        [encoder endEncoding];
        resources.endEncoder();
        return true;
    }
}

bool ALMetalTexture::generateMipmaps(ALMetalCommandBuffer& command_buffer,
                                     std::string* error)
{
    if (mImpl && mImpl->probe_slot) mImpl->probe_slot->invalidate();

    if (mDescriptor.mipmap_level_count <= 1)
    {
        setError(error, "Metal texture has no mip levels to generate");
        return false;
    }
    if (isCompressed())
    {
        setError(error, "Metal cannot generate mipmaps for a block-compressed texture");
        return false;
    }
    if (mDescriptor.type == ALMetalTextureType::texture_2d_multisample ||
        mDescriptor.storage == ALMetalStorageMode::memoryless)
    {
        setError(error, "Multisample and memoryless Metal textures cannot generate mipmaps");
        return false;
    }
    if (command_buffer.isCommitted() ||
        command_buffer.nativeDevice() != (__bridge void*)mImpl->device)
    {
        setError(error, "Metal mip generation requires an uncommitted command buffer from the same device");
        return false;
    }

    @autoreleasepool
    {
        TransferResourcePass resources(command_buffer, RP::Pass::blit, error);
        if (!resources || !resources.use(mImpl->resource_view, RP::Access::read_write)) return false;
        id<MTLCommandBuffer> command = (__bridge id<MTLCommandBuffer>)command_buffer.nativeHandleForEncoding();
        resources.beginEncoder();
        id<MTLBlitCommandEncoder> encoder = [command blitCommandEncoder];
        if (!encoder)
        {
            setError(error, "Metal could not create a mip-generation blit encoder");
            return false;
        }
        [encoder generateMipmapsForTexture:mImpl->texture];
        [encoder endEncoding];
        resources.endEncoder();
        return true;
    }
}

bool ALMetalTexture::readback(const ALMetalDevice& device,
                              std::uint32_t mip_level,
                              std::uint32_t slice,
                              ALMetalRegion2D region,
                              void* bytes,
                              std::size_t bytes_per_row,
                              std::string* error) const
{
    if (!bytes)
    {
        setError(error, "Cannot read a Metal texture into a null destination");
        return false;
    }
    if (mDescriptor.type == ALMetalTextureType::texture_2d_multisample ||
        mDescriptor.storage == ALMetalStorageMode::memoryless)
    {
        setError(error, "Multisample and memoryless Metal textures require a resolve before readback");
        return false;
    }
    if (!normalizedRegion(mDescriptor, mip_level, slice, &region, error))
    {
        return false;
    }
    if (device.nativeHandle() != (__bridge void*)mImpl->device)
    {
        setError(error, "Metal texture and readback device do not match");
        return false;
    }
    TextureTransferLayout layout;
    const bool depth_from_combined =
        mDescriptor.format == ALMetalPixelFormat::depth32_float_stencil8;
    if (depth_from_combined)
    {
        // The generic readback contract exposes the depth plane of a
        // combined attachment. Stencil remains render-state-owned; callers
        // validate it through a draw because Metal copies the two planes
        // independently rather than as an interleaved eight-byte texel.
        layout.tight_row = static_cast<std::size_t>(region.width) *
                           sizeof(float);
        layout.rows = region.height;
    }
    else if (!textureTransferLayout(
                 mDescriptor, mip_level, region, &layout, error))
    {
        return false;
    }
    if (bytes_per_row < layout.tight_row)
    {
        setError(error, "Metal texture readback row pitch is too small");
        return false;
    }

    @autoreleasepool
    {
        if (mDescriptor.storage == ALMetalStorageMode::shared &&
            !depth_from_combined)
        {
            if (device.resourcePlanningMode() == ALMetalResourcePlanMode::enabled)
            {
                if (!mImpl->resource_view.canReadAfterQueueBarrier())
                { setError(error, "Metal shared texture readback requires its uncommitted producer owner to settle"); return false; }
                auto completion = device.makeCommandBuffer("Alchemy shared texture readback completion", error);
                if (!completion) return false;
                TransferResourcePass resources(*completion, RP::Pass::readback, error);
                if (!resources || !resources.use(mImpl->resource_view, RP::Access::read) ||
                    !resources.end() || !completion->commitAndWait(error)) return false;
            }
            [mImpl->texture getBytes:bytes
                         bytesPerRow:bytes_per_row
                       bytesPerImage:bytes_per_row * layout.rows
                          fromRegion:MTLRegionMake2D(region.x, region.y, region.width, region.height)
                         mipmapLevel:mip_level
                               slice:slice];
            return true;
        }

        const std::size_t aligned_row = alignUp(layout.tight_row, 256);
        if (aligned_row > std::numeric_limits<std::size_t>::max() / layout.rows)
        {
            setError(error, "Metal texture readback staging size overflowed");
            return false;
        }
        const std::size_t staging_size = aligned_row * layout.rows;
        id<MTLBuffer> staging = [mImpl->device newBufferWithLength:staging_size
                                                          options:MTLResourceStorageModeShared];
        if (!staging)
        {
            setError(error, "Metal could not allocate the texture readback staging resource");
            return false;
        }
        auto command_buffer = device.makeCommandBuffer("Alchemy texture readback", error);
        if (!command_buffer)
        {
            return false;
        }
        RP::View staging_view;
        if (!stagingView(mImpl->registry, staging, staging_size, staging_view, error)) return false;
        if (device.resourcePlanningMode() == ALMetalResourcePlanMode::enabled &&
            !mImpl->resource_view.canReadAfterQueueBarrier())
        { setError(error, "Metal texture readback requires its uncommitted producer owner to settle"); return false; }
        TransferResourcePass resources(*command_buffer, RP::Pass::readback, error);
        if (!resources || !resources.use(mImpl->resource_view, RP::Access::read) ||
            !resources.use(staging_view, RP::Access::write)) return false;
        id<MTLCommandBuffer> command = (__bridge id<MTLCommandBuffer>)command_buffer->nativeHandleForEncoding();
        resources.beginEncoder();
        id<MTLBlitCommandEncoder> encoder = [command blitCommandEncoder];
        if (!encoder)
        {
            setError(error, "Metal could not create a texture readback blit encoder");
            return false;
        }
        [encoder copyFromTexture:mImpl->texture
                     sourceSlice:slice
                     sourceLevel:mip_level
                    sourceOrigin:MTLOriginMake(region.x, region.y, 0)
                      sourceSize:MTLSizeMake(region.width, region.height, 1)
                        toBuffer:staging
               destinationOffset:0
          destinationBytesPerRow:aligned_row
        destinationBytesPerImage:staging_size
                         options:depth_from_combined
                             ? MTLBlitOptionDepthFromDepthStencil
                             : MTLBlitOptionNone];
        [encoder endEncoding];
        resources.endEncoder();
        if (!resources.end()) return false;
        if (!command_buffer->commitAndWait(error))
        {
            return false;
        }

        const auto* source = static_cast<const std::uint8_t*>(staging.contents);
        auto* destination = static_cast<std::uint8_t*>(bytes);
        for (std::uint32_t row = 0; row < layout.rows; ++row)
        {
            std::memcpy(destination + row * bytes_per_row,
                        source + row * aligned_row,
                        layout.tight_row);
        }
        return true;
    }
}

bool ALMetalTexture::readbackRGB8(const ALMetalDevice& device,
                                  std::uint32_t mip_level,
                                  std::uint32_t slice,
                                  ALMetalRegion2D region,
                                  void* bytes,
                                  std::size_t bytes_per_row,
                                  std::string* error) const
{
    if (!bytes)
    {
        setError(error, "Cannot read Metal RGB pixels into a null destination");
        return false;
    }
    const bool bgra =
        mDescriptor.format == ALMetalPixelFormat::bgra8_unorm ||
        mDescriptor.format == ALMetalPixelFormat::bgra8_unorm_srgb;
    const bool rgba =
        mDescriptor.format == ALMetalPixelFormat::rgba8_unorm ||
        mDescriptor.format == ALMetalPixelFormat::rgba8_unorm_srgb;
    if (!bgra && !rgba)
    {
        setError(error,
                 "Metal RGB readback requires an RGBA8 or BGRA8 texture");
        return false;
    }
    if (!normalizedRegion(mDescriptor, mip_level, slice, &region, error))
    {
        return false;
    }
    const std::size_t rgb_row =
        static_cast<std::size_t>(region.width) * 3u;
    if (bytes_per_row < rgb_row)
    {
        setError(error, "Metal RGB readback row pitch is too small");
        return false;
    }
    const std::size_t rgba_row =
        static_cast<std::size_t>(region.width) * 4u;
    if (region.height != 0 &&
        rgba_row > std::numeric_limits<std::size_t>::max() / region.height)
    {
        setError(error, "Metal RGB readback staging size overflowed");
        return false;
    }

    std::vector<std::uint8_t> storage(
        rgba_row * static_cast<std::size_t>(region.height));
    if (!readback(device, mip_level, slice, region, storage.data(),
                  rgba_row, error))
    {
        return false;
    }

    auto* destination = static_cast<std::uint8_t*>(bytes);
    for (std::uint32_t row = 0; row < region.height; ++row)
    {
        const std::uint8_t* source = storage.data() + row * rgba_row;
        std::uint8_t* output = destination + row * bytes_per_row;
        for (std::uint32_t column = 0; column < region.width; ++column)
        {
            const std::size_t source_pixel =
                static_cast<std::size_t>(column) * 4u;
            const std::size_t output_pixel =
                static_cast<std::size_t>(column) * 3u;
            output[output_pixel + 0] =
                source[source_pixel + (bgra ? 2u : 0u)];
            output[output_pixel + 1] = source[source_pixel + 1u];
            output[output_pixel + 2] =
                source[source_pixel + (bgra ? 0u : 2u)];
        }
    }
    return true;
}

struct ALMetalTextureReadbackRing::Impl
{
    struct Slot
    {
        std::unique_ptr<ALMetalBuffer> staging;
        std::unique_ptr<ALMetalCommandBuffer> command;
        std::size_t tight_row = 0;
        std::size_t aligned_row = 0;
        std::uint32_t rows = 0;
    };

    const ALMetalDevice* device = nullptr;
    std::vector<Slot> slots;
    std::string label;
    std::size_t next = 0;
    std::uint32_t pending = 0;
};

ALMetalTextureReadbackRing::ALMetalTextureReadbackRing() = default;

ALMetalTextureReadbackRing::~ALMetalTextureReadbackRing()
{
    release();
}

bool ALMetalTextureReadbackRing::allocate(const ALMetalDevice& device,
                                          std::uint32_t slots,
                                          std::string label,
                                          std::string* error)
{
    release();
    if (!device.nativeHandle())
    {
        setError(error, "Cannot allocate a Metal texture readback ring without a device");
        return false;
    }
    if (slots == 0)
    {
        setError(error, "Metal texture readback ring requires at least one slot");
        return false;
    }

    auto impl = std::make_unique<Impl>();
    impl->device = &device;
    impl->slots.resize(slots);
    impl->label = label.empty() ? "Alchemy texture readback ring" : std::move(label);
    mImpl = std::move(impl);
    return true;
}

void ALMetalTextureReadbackRing::release()
{
    if (!mImpl)
    {
        return;
    }

    for (auto& slot : mImpl->slots)
    {
        if (slot.command &&
            slot.command->status() != ALMetalCommandStatus::completed &&
            slot.command->status() != ALMetalCommandStatus::error)
        {
            slot.command->waitUntilCompleted();
        }
        slot.command.reset();
    }
    mImpl.reset();
}

bool ALMetalTextureReadbackRing::isAllocated() const noexcept
{
    return mImpl && mImpl->device && !mImpl->slots.empty();
}

std::uint32_t ALMetalTextureReadbackRing::pending() const noexcept
{
    return mImpl ? mImpl->pending : 0;
}

bool ALMetalTextureReadbackRing::request(const ALMetalTexture& source,
                                         std::uint32_t mip_level,
                                         std::uint32_t slice,
                                         ALMetalRegion2D region,
                                         std::string* error)
{
    if (!isAllocated())
    {
        setError(error, "Metal texture readback ring is not allocated");
        return false;
    }
    if (!source.nativeHandle())
    {
        setError(error, "Cannot queue readback from an invalid Metal texture");
        return false;
    }
    if (mImpl->pending == mImpl->slots.size())
    {
        return false;
    }

    const auto& descriptor = source.descriptor();
    if (descriptor.type == ALMetalTextureType::texture_2d_multisample ||
        descriptor.storage == ALMetalStorageMode::memoryless)
    {
        setError(error, "Multisample and memoryless Metal textures require a resolve before readback");
        return false;
    }
    if (!normalizedRegion(descriptor, mip_level, slice, &region, error))
    {
        return false;
    }

    id<MTLTexture> texture = (__bridge id<MTLTexture>)source.nativeHandle();
    if ((__bridge void*)texture.device != mImpl->device->nativeHandle())
    {
        setError(error, "Metal texture and readback ring device do not match");
        return false;
    }

    TextureTransferLayout layout;
    const bool depth_from_combined =
        descriptor.format == ALMetalPixelFormat::depth32_float_stencil8;
    if (depth_from_combined)
    {
        layout.tight_row = static_cast<std::size_t>(region.width) * sizeof(float);
        layout.rows = region.height;
    }
    else if (!textureTransferLayout(descriptor, mip_level, region, &layout, error))
    {
        return false;
    }

    const std::size_t aligned_row = alignUp(layout.tight_row, 256);
    if (aligned_row > std::numeric_limits<std::size_t>::max() / layout.rows)
    {
        setError(error, "Metal texture readback staging size overflowed");
        return false;
    }
    const std::size_t staging_size = aligned_row * layout.rows;
    auto& slot = mImpl->slots[mImpl->next];
    if (!slot.staging || slot.staging->length() < staging_size)
    {
        ALMetalBufferDescriptor staging_descriptor;
        staging_descriptor.length = staging_size;
        staging_descriptor.storage = ALMetalStorageMode::shared;
        staging_descriptor.label = mImpl->label + " slot " +
                                   std::to_string(mImpl->next);
        slot.staging = ALMetalBuffer::create(
            *mImpl->device, staging_descriptor, error);
        if (!slot.staging)
        {
            return false;
        }
    }

    auto command = mImpl->device->makeCommandBuffer(mImpl->label, error);
    if (!command)
    {
        return false;
    }

    @autoreleasepool
    {
        if (mImpl->device->resourcePlanningMode() == ALMetalResourcePlanMode::enabled &&
            !source.resourceView().canReadAfterQueueBarrier())
        { setError(error, "Metal queued readback requires its uncommitted producer owner to settle"); return false; }
        TransferResourcePass resources(*command, RP::Pass::readback, error);
        if (!resources || !resources.use(source.resourceView(), RP::Access::read) ||
            !resources.use(slot.staging->resourceView(), RP::Access::write)) return false;
        id<MTLCommandBuffer> native_command =
            (__bridge id<MTLCommandBuffer>)command->nativeHandleForEncoding();
        id<MTLBuffer> staging = (__bridge id<MTLBuffer>)slot.staging->nativeHandle();
        resources.beginEncoder();
        id<MTLBlitCommandEncoder> encoder = [native_command blitCommandEncoder];
        if (!encoder)
        {
            setError(error, "Metal could not create a texture readback ring blit encoder");
            return false;
        }
        [encoder copyFromTexture:texture
                     sourceSlice:slice
                     sourceLevel:mip_level
                    sourceOrigin:MTLOriginMake(region.x, region.y, 0)
                      sourceSize:MTLSizeMake(region.width, region.height, 1)
                        toBuffer:staging
               destinationOffset:0
          destinationBytesPerRow:aligned_row
        destinationBytesPerImage:staging_size
                         options:depth_from_combined
                             ? MTLBlitOptionDepthFromDepthStencil
                             : MTLBlitOptionNone];
        [encoder endEncoding];
        resources.endEncoder();
        if (!resources.end()) return false;
    }
    if (!command->commit(error))
    {
        return false;
    }

    slot.command = std::move(command);
    slot.tight_row = layout.tight_row;
    slot.aligned_row = aligned_row;
    slot.rows = layout.rows;
    mImpl->next = (mImpl->next + 1) % mImpl->slots.size();
    ++mImpl->pending;
    return true;
}

bool ALMetalTextureReadbackRing::collect(void* bytes,
                                         std::size_t bytes_per_row,
                                         bool wait,
                                         std::string* error)
{
    if (!isAllocated())
    {
        setError(error, "Metal texture readback ring is not allocated");
        return false;
    }
    if (mImpl->pending == 0)
    {
        return false;
    }
    if (!bytes)
    {
        setError(error, "Cannot collect a Metal texture readback into a null destination");
        return false;
    }

    const std::size_t oldest =
        (mImpl->next + mImpl->slots.size() - mImpl->pending) %
        mImpl->slots.size();
    auto& slot = mImpl->slots[oldest];
    if (bytes_per_row < slot.tight_row)
    {
        setError(error, "Metal texture readback ring row pitch is too small");
        return false;
    }

    const auto retire = [&slot, this]()
    {
        slot.command.reset();
        --mImpl->pending;
    };

    if (!slot.command)
    {
        setError(error, "Metal texture readback ring slot has no command buffer");
        retire();
        return false;
    }
    if (slot.command->status() == ALMetalCommandStatus::error)
    {
        const std::string description = slot.command->errorDescription();
        setError(error, description.empty()
                            ? "Metal texture readback ring command failed"
                            : description);
        retire();
        return false;
    }
    if (slot.command->status() != ALMetalCommandStatus::completed)
    {
        if (!wait)
        {
            return false;
        }
        if (!slot.command->waitUntilCompleted(error))
        {
            retire();
            return false;
        }
    }

    const auto* source = static_cast<const std::uint8_t*>(
        slot.staging->mappedBytes());
    if (!source)
    {
        setError(error, "Metal texture readback ring staging buffer is not mapped");
        retire();
        return false;
    }
    auto* destination = static_cast<std::uint8_t*>(bytes);
    for (std::uint32_t row = 0; row < slot.rows; ++row)
    {
        std::memcpy(destination + row * bytes_per_row,
                    source + row * slot.aligned_row,
                    slot.tight_row);
    }
    retire();
    return true;
}

struct ALMetalRenderPass::Impl
{
    MTLRenderPassDescriptor* descriptor = nil;
    std::vector<RP::View> resources;
    // Matches the existing ordered registrations. A raw single attachment
    // uses slot zero. No additional resource ownership or native retention.
    std::array<std::uint8_t, AL_METAL_MAX_COLOR_ATTACHMENTS * 2 + 2> roles{};
    bool opaque = false;
};

ALMetalRenderPass::ALMetalRenderPass(std::unique_ptr<Impl> impl)
: mImpl(std::move(impl))
{
}

ALMetalRenderPass::~ALMetalRenderPass() = default;

std::unique_ptr<ALMetalRenderPass> ALMetalRenderPass::createForColorAttachment(
    const ALMetalDevice& device,
    void* native_texture,
    ALMetalPixelFormat format,
    const ALMetalRenderPassColorConfig& config,
    std::string* error)
{
    return createColorAttachment(device, native_texture, format, config, nullptr, error);
}

std::unique_ptr<ALMetalRenderPass> ALMetalRenderPass::createForColorAttachment(
    const ALMetalDevice& device, void* native_texture, ALMetalPixelFormat format,
    const ALMetalRenderPassColorConfig& config, const RP::View& supplied_backing,
    std::string* error)
{
    return createColorAttachment(device, native_texture, format, config, &supplied_backing, error);
}

std::unique_ptr<ALMetalRenderPass> ALMetalRenderPass::createColorAttachment(
    const ALMetalDevice& device, void* native_texture, ALMetalPixelFormat format,
    const ALMetalRenderPassColorConfig& config, const RP::View* supplied_backing,
    std::string* error)
{
    @autoreleasepool
    {
        id<MTLTexture> texture = (__bridge id<MTLTexture>)native_texture;
        id<MTLDevice> native_device = (__bridge id<MTLDevice>)device.nativeHandle();
        const MTLPixelFormat expected_format = pixelFormat(format);
        if (!texture || !native_device || expected_format == MTLPixelFormatInvalid)
        {
            setError(error, "Metal drawable pass requires a texture, device and valid color format");
            return nullptr;
        }
        if (texture.device != native_device)
        {
            setError(error, "Metal drawable texture belongs to a different device");
            return nullptr;
        }
        if (texture.textureType != MTLTextureType2D || texture.sampleCount != 1 ||
            (texture.usage & MTLTextureUsageRenderTarget) == 0)
        {
            setError(error, "Metal drawable pass requires a single-sample renderable 2D texture");
            return nullptr;
        }
        if (texture.pixelFormat != expected_format)
        {
            setError(error, "Metal drawable texture format does not match the render pass");
            return nullptr;
        }
        if (isResolveAction(config.store))
        {
            setError(error, "A single-sample Metal drawable cannot use a resolve store action");
            return nullptr;
        }
        if (supplied_backing && device.resourcePlanningMode() != ALMetalResourcePlanMode::disabled)
        {
            bool matches = false;
            id<MTLTexture> ancestor = texture;
            // Format views retain their parent; do not treat a new shader
            // view as a new allocation or trust an unrelated supplied token.
            for (unsigned depth = 0; ancestor && depth != 16; ++depth)
            {
                if ((__bridge const void*)ancestor == supplied_backing->nativeIdentity())
                { matches = true; break; }
                ancestor = ancestor.parentTexture;
            }
            if (!matches || !device.resourcePlan()->containsCurrent(*supplied_backing))
            {
                setError(error, "Metal color attachment backing does not match this texture and generation");
                return nullptr;
            }
        }

        MTLRenderPassDescriptor* descriptor = [MTLRenderPassDescriptor renderPassDescriptor];
        MTLRenderPassColorAttachmentDescriptor* attachment = descriptor.colorAttachments[0];
        attachment.texture = texture;
        attachment.loadAction = loadAction(config.load);
        attachment.storeAction = storeAction(config.store);
        attachment.clearColor = MTLClearColorMake(config.clear.red,
                                                   config.clear.green,
                                                   config.clear.blue,
                                                   config.clear.alpha);

        auto impl = std::make_unique<ALMetalRenderPass::Impl>();
        impl->descriptor = descriptor;
        if (device.resourcePlanningMode() != ALMetalResourcePlanMode::disabled)
        {
            if (supplied_backing) impl->resources.push_back(*supplied_backing);
            else
            {
                RP::Description allocation;
                allocation.kind = RP::Kind::texture; allocation.origin = RP::Origin::external_unknown;
                RP::View view;
                if (!allocationView(device.resourcePlan(), texture, allocation, view, error)) return nullptr;
                impl->resources.push_back(std::move(view));
                // A raw native attachment may alias a known owned texture.
                // Only a factory-captured supplied backing proves identity.
                impl->opaque = true;
            }
        }
        return std::unique_ptr<ALMetalRenderPass>(new ALMetalRenderPass(std::move(impl)));
    }
}

void* ALMetalRenderPass::nativeHandle() const noexcept
{
    return mImpl ? (__bridge void*)mImpl->descriptor : nullptr;
}

namespace
{
void observeAttachment(const ALMetalCommandBuffer& command, std::uint64_t pass,
                       const RP::View& view, unsigned role, MTLRenderPassDescriptor* descriptor)
{
    const auto id_value = command.diagnosticCommandID();
    if (!id_value) return;
    const auto frame = D::currentFrameTag();
    if (role == 9)
    {
        D::recordMetrics(frame, "fx_attachment", {id_value, view.identity(), view.generation(), pass, role});
        return;
    }
    const bool resolve = role >= 16 && role < 24;
    MTLRenderPassAttachmentDescriptor* attachment = role == 8 ?
        (MTLRenderPassAttachmentDescriptor*)descriptor.depthAttachment :
        (MTLRenderPassAttachmentDescriptor*)descriptor.colorAttachments[role % 8];
    const auto actions = attachment.loadAction | (static_cast<std::uint64_t>(attachment.storeAction) << 8);
    D::recordMetrics(frame, "fx_attachment", {id_value, view.identity(), view.generation(), pass, role,
        resolve ? attachment.resolveLevel : attachment.level,
        resolve ? attachment.resolveSlice : attachment.slice, actions});

    // First sampled texture view per backing and encoding thread. Hash
    // collisions only cause repeated metadata. Never retain a native handle.
    struct Seen { std::uint64_t session, queue, backing; };
    static thread_local std::array<Seen, 256> seen{};
    auto& previous = seen[view.identity() % seen.size()];
    const auto session = D::pacingSession();
    const auto queue = command.diagnosticQueueID();
    if (session == previous.session && queue == previous.queue && view.identity() == previous.backing)
        return;
    id<MTLTexture> texture = resolve ? attachment.resolveTexture : attachment.texture;
    if (!texture) return;
    previous = {session, queue, view.identity()};
    D::recordMetrics(frame, "fx_attachment_meta", {id_value, view.identity(), texture.width, texture.height,
        texture.arrayLength, texture.mipmapLevelCount, texture.sampleCount, texture.pixelFormat});
    D::recordMetrics(frame, "fx_attachment_storage", {id_value, view.identity(), texture.storageMode,
        texture.hazardTrackingMode, texture.resourceOptions, texture.heap != nil,
        texture.usage, texture.allocatedSize});
}
}

bool ALMetalRenderPass::registerResourceUses(ALMetalCommandBuffer& command, std::uint64_t pass,
                                              std::string* error) const
{
    if (!mImpl) return false;
    if (mImpl->opaque)
        if (const auto plan = command.resourceUsePlan()) plan->markOpaque();
    for (const auto& view : mImpl->resources)
        if (!command.useResource(view, RP::Access::read_write, error)) return false;
    if (command.diagnosticTier() == 2)
        for (std::size_t i = 0; i < mImpl->resources.size() && i < mImpl->roles.size(); ++i)
            observeAttachment(command, pass, mImpl->resources[i], mImpl->roles[i], mImpl->descriptor);
    return true;
}

struct ALMetalRenderTarget::Impl
{
    std::array<std::unique_ptr<ALMetalTexture>, AL_METAL_MAX_COLOR_ATTACHMENTS> colors;
    std::array<const ALMetalTexture*, AL_METAL_MAX_COLOR_ATTACHMENTS> borrowed_colors{};
    std::array<std::unique_ptr<ALMetalTexture>, AL_METAL_MAX_COLOR_ATTACHMENTS> multisample_colors;
    std::unique_ptr<ALMetalTexture> depth_stencil;
    const ALMetalTexture* borrowed_depth_stencil = nullptr;
    // Attachment wrappers may borrow a pooled color target while owning its
    // lifetime. The child retains its original color-only pool descriptor.
    std::unique_ptr<ALMetalRenderTarget> color_owner;
};

struct ALMetalRenderTargetPool::Impl
{
    struct Entry
    {
        ALMetalRenderTargetDescriptor descriptor;
        std::unique_ptr<ALMetalRenderTarget::Impl> storage;
        std::uint64_t bytes = 0;
    };

    const ALMetalDevice* device = nullptr;
    std::uint64_t maximum_cached_bytes = 0;
    std::uint64_t cached_bytes = 0;
    std::uint64_t acquisitions = 0;
    std::uint64_t reuses = 0;
    std::uint64_t evictions = 0;
    std::uint64_t dependency_deferrals = 0;
    mutable std::mutex mutex;
    std::vector<Entry> entries;

    static bool issueGeneration(ALMetalRenderTarget::Impl& storage,
        const std::shared_ptr<RP::Command>& current) noexcept
    {
        const auto each = [&](const auto& operation)
        {
            for (const auto& texture : storage.colors)
                if (texture && !operation(*texture)) return false;
            for (const auto& texture : storage.multisample_colors)
                if (texture && !operation(*texture)) return false;
            return !storage.depth_stencil || operation(*storage.depth_stencil);
        };
        if (!each([&](const ALMetalTexture& texture) {
            return texture.resourceView() && texture.resourceView().canIssueGeneration(current); })) return false;
        // The pool exclusively owns these wrappers. A concurrent opaque scope
        // may conservatively interrupt this step; no native use is emitted and
        // any already advanced metadata generation remains private to the pool.
        return each([&](ALMetalTexture& texture) { return texture.issueResourceGeneration(current); });
    }

    static bool complete(
        const ALMetalRenderTarget::Impl& storage,
        const ALMetalRenderTargetDescriptor& descriptor) noexcept
    {
        for (std::uint32_t index = 0;
             index < descriptor.color_attachment_count; ++index)
        {
            if (!storage.colors[index] || storage.borrowed_colors[index] ||
                (descriptor.sample_count > 1 &&
                 !storage.multisample_colors[index]))
            {
                return false;
            }
        }
        return descriptor.depth_stencil_format == ALMetalPixelFormat::invalid ||
            (storage.depth_stencil && !storage.borrowed_depth_stencil);
    }

    static std::uint64_t storageBytes(
        const ALMetalRenderTarget::Impl& storage) noexcept
    {
        std::uint64_t bytes = 0;
        for (std::size_t index = 0;
             index < AL_METAL_MAX_COLOR_ATTACHMENTS; ++index)
        {
            if (storage.colors[index])
            {
                bytes += textureAllocationBytes(
                    storage.colors[index]->descriptor());
            }
            if (storage.multisample_colors[index])
            {
                bytes += textureAllocationBytes(
                    storage.multisample_colors[index]->descriptor());
            }
        }
        if (storage.depth_stencil)
        {
            bytes += textureAllocationBytes(
                storage.depth_stencil->descriptor());
        }
        return bytes;
    }
};

namespace
{
    bool reusableRenderTargetDescriptor(
        const ALMetalRenderTargetDescriptor& descriptor) noexcept
    {
        if (descriptor.depth_stencil_texture)
        {
            return false;
        }
        for (std::uint32_t index = 0;
             index < descriptor.color_attachment_count; ++index)
        {
            if (descriptor.colors[index].texture)
            {
                return false;
            }
        }
        return true;
    }

    bool matchingRenderTargetDescriptor(
        const ALMetalRenderTargetDescriptor& left,
        const ALMetalRenderTargetDescriptor& right) noexcept
    {
        if (left.width != right.width || left.height != right.height ||
            left.sample_count != right.sample_count ||
            left.mipmap_level_count != right.mipmap_level_count ||
            left.color_attachment_count != right.color_attachment_count ||
            left.depth_stencil_format != right.depth_stencil_format ||
            left.depth_stencil_shader_read !=
                right.depth_stencil_shader_read ||
            left.memoryless_multisample != right.memoryless_multisample ||
            left.memoryless_depth_stencil !=
                right.memoryless_depth_stencil ||
            left.label != right.label ||
            !reusableRenderTargetDescriptor(left) ||
            !reusableRenderTargetDescriptor(right))
        {
            return false;
        }
        for (std::uint32_t index = 0;
             index < left.color_attachment_count; ++index)
        {
            const auto& a = left.colors[index];
            const auto& b = right.colors[index];
            if (a.format != b.format ||
                a.shader_read != b.shader_read ||
                a.shader_write != b.shader_write ||
                a.label != b.label)
            {
                return false;
            }
        }
        return true;
    }

}

ALMetalRenderTarget::ALMetalRenderTarget(
    std::unique_ptr<Impl> impl,
    ALMetalRenderTargetDescriptor descriptor)
: mImpl(std::move(impl)),
  mDescriptor(std::move(descriptor))
{
}

ALMetalRenderTarget::~ALMetalRenderTarget()
{
    if (mPool)
    {
        mPool->recycle(*this);
    }
}

ALMetalRenderTargetPool::ALMetalRenderTargetPool(
    std::unique_ptr<Impl> impl)
: mImpl(std::move(impl))
{
}

ALMetalRenderTargetPool::~ALMetalRenderTargetPool() = default;

std::shared_ptr<ALMetalRenderTargetPool>
ALMetalRenderTargetPool::create(
    const ALMetalDevice& device,
    std::uint64_t maximum_cached_bytes)
{
    constexpr std::uint64_t mib = 1024ull * 1024ull;
    constexpr std::uint64_t minimum_cache = 256ull * mib;
    constexpr std::uint64_t maximum_cache = 2048ull * mib;
    if (maximum_cached_bytes == 0)
    {
        const std::uint64_t recommended =
            device.info().recommended_working_set_size;
        maximum_cached_bytes = recommended == 0
            ? 512ull * mib
            : std::clamp(
                  recommended / 32ull, minimum_cache, maximum_cache);
    }
    auto impl = std::make_unique<Impl>();
    impl->device = &device;
    impl->maximum_cached_bytes = maximum_cached_bytes;
    return std::shared_ptr<ALMetalRenderTargetPool>(
        new ALMetalRenderTargetPool(std::move(impl)));
}

std::unique_ptr<ALMetalRenderTarget>
ALMetalRenderTargetPool::acquire(
    const ALMetalRenderTargetDescriptor& descriptor,
    std::string* error,
    const std::shared_ptr<RP::Command>& current_command)
{
    if (!mImpl || !mImpl->device)
    {
        setError(error, "Metal render-target pool is unavailable");
        return nullptr;
    }
    if (reusableRenderTargetDescriptor(descriptor))
    {
        std::lock_guard<std::mutex> lock(mImpl->mutex);
        ++mImpl->acquisitions;
        for (auto entry = mImpl->entries.rbegin();
             entry != mImpl->entries.rend(); ++entry)
        {
            if (!matchingRenderTargetDescriptor(
                    entry->descriptor, descriptor))
            {
                continue;
            }
            if (mImpl->device->resourcePlanningMode() == ALMetalResourcePlanMode::enabled &&
                !Impl::issueGeneration(*entry->storage, current_command))
            { ++mImpl->dependency_deferrals; continue; }
            auto storage = std::move(entry->storage);
            ++mImpl->reuses;
            mImpl->cached_bytes -= entry->bytes;
            mImpl->entries.erase(std::next(entry).base());
            auto target = std::unique_ptr<ALMetalRenderTarget>(
                new ALMetalRenderTarget(
                    std::move(storage), descriptor));
            target->mPool = shared_from_this();
            return target;
        }
    }

    auto target = ALMetalRenderTarget::create(
        *mImpl->device, descriptor, error);
    if (target && reusableRenderTargetDescriptor(descriptor))
    {
        target->mPool = shared_from_this();
    }
    return target;
}

void ALMetalRenderTargetPool::recycle(
    ALMetalRenderTarget& target) noexcept
{
    if (!mImpl || !target.mImpl ||
        !reusableRenderTargetDescriptor(target.mDescriptor) ||
        !Impl::complete(
            *target.mImpl, target.mDescriptor))
    {
        return;
    }

    const std::uint64_t bytes = Impl::storageBytes(*target.mImpl);
    if (bytes == 0 || bytes > mImpl->maximum_cached_bytes)
    {
        return;
    }

    try
    {
        Impl::Entry entry{
            target.mDescriptor, std::move(target.mImpl), bytes};
        std::lock_guard<std::mutex> lock(mImpl->mutex);
        while (!mImpl->entries.empty() &&
               mImpl->cached_bytes + bytes >
                   mImpl->maximum_cached_bytes)
        {
            ++mImpl->evictions;
            mImpl->cached_bytes -= mImpl->entries.front().bytes;
            mImpl->entries.erase(mImpl->entries.begin());
        }
        if (mImpl->cached_bytes + bytes <=
            mImpl->maximum_cached_bytes)
        {
            mImpl->cached_bytes += bytes;
            mImpl->entries.push_back(std::move(entry));
        }
    }
    catch (...)
    {
        // Resource retirement must remain noexcept. A failed cache insertion
        // simply releases the target through normal unique ownership.
    }
}

void ALMetalRenderTargetPool::purge() noexcept
{
    if (!mImpl)
    {
        return;
    }
    std::lock_guard<std::mutex> lock(mImpl->mutex);
    mImpl->entries.clear();
    mImpl->cached_bytes = 0;
}

std::size_t ALMetalRenderTargetPool::cachedTargetCount() const noexcept
{
    if (!mImpl)
    {
        return 0;
    }
    std::lock_guard<std::mutex> lock(mImpl->mutex);
    return mImpl->entries.size();
}

std::uint64_t ALMetalRenderTargetPool::cachedBytes() const noexcept
{
    if (!mImpl)
    {
        return 0;
    }
    std::lock_guard<std::mutex> lock(mImpl->mutex);
    return mImpl->cached_bytes;
}

ALMetalRenderTargetPoolStats
ALMetalRenderTargetPool::stats() const noexcept
{
    if (!mImpl)
    {
        return {};
    }
    std::lock_guard<std::mutex> lock(mImpl->mutex);
    return {
        mImpl->acquisitions,
        mImpl->reuses,
        mImpl->evictions,
        mImpl->entries.size(),
        mImpl->cached_bytes,
        mImpl->dependency_deferrals,
    };
}

std::unique_ptr<ALMetalRenderTarget> ALMetalRenderTarget::create(
    const ALMetalDevice& device,
    const ALMetalRenderTargetDescriptor& descriptor,
    std::string* error)
{
    if (descriptor.width == 0 || descriptor.height == 0 ||
        descriptor.mipmap_level_count == 0 ||
        descriptor.color_attachment_count > AL_METAL_MAX_COLOR_ATTACHMENTS ||
        (descriptor.color_attachment_count == 0 && descriptor.depth_stencil_format == ALMetalPixelFormat::invalid))
    {
        setError(error, "Metal render target descriptor has invalid dimensions or attachment count");
        return nullptr;
    }
    if (descriptor.sample_count == 0 ||
        (descriptor.sample_count != 1 && descriptor.sample_count != 2 &&
         descriptor.sample_count != 4 && descriptor.sample_count != 8))
    {
        setError(error, "Metal render target sample count must be 1, 2, 4 or 8");
        return nullptr;
    }
    if (descriptor.sample_count > 1 && descriptor.mipmap_level_count != 1)
    {
        setError(error, "A multisample Metal render target cannot carry a mip chain");
        return nullptr;
    }
    if (descriptor.depth_stencil_format != ALMetalPixelFormat::invalid &&
        descriptor.depth_stencil_format != ALMetalPixelFormat::depth32_float &&
        descriptor.depth_stencil_format != ALMetalPixelFormat::depth32_float_stencil8)
    {
        setError(error, "Metal render target depth attachment requires a depth format");
        return nullptr;
    }
    if (descriptor.memoryless_depth_stencil && descriptor.depth_stencil_shader_read)
    {
        setError(error, "A memoryless Metal depth attachment cannot be shader-readable");
        return nullptr;
    }

    auto impl = std::make_unique<Impl>();
    id<MTLDevice> native_device = (__bridge id<MTLDevice>)device.nativeHandle();
    for (std::uint32_t index = 0; index < descriptor.color_attachment_count; ++index)
    {
        const auto& color = descriptor.colors[index];
        if (pixelFormat(color.format) == MTLPixelFormatInvalid ||
            color.format == ALMetalPixelFormat::depth32_float ||
            color.format == ALMetalPixelFormat::depth32_float_stencil8)
        {
            setError(error, "Metal render target color attachment has a non-color format");
            return nullptr;
        }

        ALMetalTextureDescriptor resolved;
        resolved.format = color.format;
        resolved.width = descriptor.width;
        resolved.height = descriptor.height;
        resolved.mipmap_level_count = descriptor.mipmap_level_count;
        resolved.storage = ALMetalStorageMode::private_gpu;
        resolved.usage = ALMetalTextureUsage::render_target;
        if (color.shader_read)
        {
            resolved.usage = resolved.usage | ALMetalTextureUsage::shader_read;
        }
        if (color.shader_write)
        {
            resolved.usage = resolved.usage | ALMetalTextureUsage::shader_write;
        }
        resolved.label = color.label.empty()
            ? descriptor.label + " color " + std::to_string(index)
            : color.label;
        if (color.texture)
        {
            const ALMetalTextureDescriptor& external = color.texture->descriptor();
            id<MTLTexture> native_texture =
                (__bridge id<MTLTexture>)color.texture->nativeHandle();
            const bool ordinary_2d =
                external.type == ALMetalTextureType::texture_2d &&
                color.texture_slice == 0;
            const bool array_slice =
                external.type == ALMetalTextureType::texture_2d_array &&
                descriptor.sample_count == 1 &&
                color.texture_slice < external.array_length;
            if (!native_texture || native_texture.device != native_device ||
                (!ordinary_2d && !array_slice) ||
                external.format != resolved.format ||
                external.width != resolved.width ||
                external.height != resolved.height ||
                external.mipmap_level_count != resolved.mipmap_level_count ||
                external.sample_count != 1 ||
                !alMetalHasUsage(external.usage,
                                 ALMetalTextureUsage::render_target))
            {
                setError(error,
                         "Borrowed Metal color attachment does not match its render target");
                return nullptr;
            }
            impl->borrowed_colors[index] = color.texture;
        }
        else
        {
            if (color.texture_slice != 0)
            {
                setError(error,
                         "An owned Metal color attachment cannot select an array slice");
                return nullptr;
            }
            impl->colors[index] = ALMetalTexture::create(device, resolved, error);
            if (!impl->colors[index])
            {
                return nullptr;
            }
        }

        if (descriptor.sample_count > 1)
        {
            ALMetalTextureDescriptor multisample = resolved;
            multisample.type = ALMetalTextureType::texture_2d_multisample;
            multisample.sample_count = descriptor.sample_count;
            multisample.storage = descriptor.memoryless_multisample
                ? ALMetalStorageMode::memoryless : ALMetalStorageMode::private_gpu;
            multisample.usage = ALMetalTextureUsage::render_target;
            multisample.label = resolved.label + " MSAA";
            impl->multisample_colors[index] = ALMetalTexture::create(device, multisample, error);
            if (!impl->multisample_colors[index])
            {
                return nullptr;
            }
        }
    }

    if (descriptor.depth_stencil_format != ALMetalPixelFormat::invalid)
    {
        ALMetalTextureDescriptor depth;
        depth.type = descriptor.sample_count > 1
            ? ALMetalTextureType::texture_2d_multisample : ALMetalTextureType::texture_2d;
        depth.format = descriptor.depth_stencil_format;
        depth.width = descriptor.width;
        depth.height = descriptor.height;
        depth.sample_count = descriptor.sample_count;
        depth.storage = descriptor.memoryless_depth_stencil
            ? ALMetalStorageMode::memoryless : ALMetalStorageMode::private_gpu;
        depth.usage = ALMetalTextureUsage::render_target;
        if (descriptor.depth_stencil_shader_read)
        {
            depth.usage = depth.usage | ALMetalTextureUsage::shader_read;
        }
        depth.label = descriptor.label + " depth-stencil";
        if (descriptor.depth_stencil_texture)
        {
            const ALMetalTextureDescriptor& external =
                descriptor.depth_stencil_texture->descriptor();
            id<MTLTexture> native_texture = (__bridge id<MTLTexture>)
                descriptor.depth_stencil_texture->nativeHandle();
            const ALMetalTextureType expected_type = descriptor.sample_count > 1
                ? ALMetalTextureType::texture_2d_multisample
                : ALMetalTextureType::texture_2d;
            if (!native_texture || native_texture.device != native_device ||
                external.type != expected_type ||
                external.format != depth.format ||
                external.width != depth.width ||
                external.height != depth.height ||
                external.sample_count != depth.sample_count ||
                !alMetalHasUsage(external.usage,
                                 ALMetalTextureUsage::render_target))
            {
                setError(error,
                         "Borrowed Metal depth attachment does not match its render target");
                return nullptr;
            }
            impl->borrowed_depth_stencil =
                descriptor.depth_stencil_texture;
        }
        else
        {
            impl->depth_stencil = ALMetalTexture::create(device, depth, error);
            if (!impl->depth_stencil)
            {
                return nullptr;
            }
        }
    }

    return std::unique_ptr<ALMetalRenderTarget>(
        new ALMetalRenderTarget(std::move(impl), descriptor));
}

std::unique_ptr<ALMetalRenderTarget> ALMetalRenderTarget::rebuildPreservingAttachments(
    const ALMetalDevice& device, const ALMetalRenderTargetDescriptor& descriptor,
    ALMetalRenderTarget& previous, std::string* error)
{
    if (!previous.mImpl || previous.mPool || previous.mImpl->color_owner ||
        descriptor.sample_count != 1 || previous.mDescriptor.sample_count != 1 ||
        descriptor.width != previous.mDescriptor.width ||
        descriptor.height != previous.mDescriptor.height)
    {
        setError(error, "Attachment preservation requires matching ordinary unpooled single-sample targets");
        return nullptr;
    }
    for (std::uint32_t i = 0; i < descriptor.color_attachment_count && i < AL_METAL_MAX_COLOR_ATTACHMENTS; ++i)
    {
        const auto& color = descriptor.colors[i];
        if (!color.texture || color.texture != previous.colorTexture(i)) continue;
        const auto& held = color.texture->descriptor();
        if (held.type != ALMetalTextureType::texture_2d || color.texture_slice != 0 ||
            held.format != color.format || held.width != descriptor.width || held.height != descriptor.height ||
            held.mipmap_level_count != descriptor.mipmap_level_count || held.sample_count != 1 ||
            !alMetalHasUsage(held.usage, ALMetalTextureUsage::render_target) ||
            (color.shader_read && !alMetalHasUsage(held.usage, ALMetalTextureUsage::shader_read)) ||
            (color.shader_write && !alMetalHasUsage(held.usage, ALMetalTextureUsage::shader_write)))
        {
            setError(error, "Preserved color attachment does not satisfy the new descriptor");
            return nullptr;
        }
    }
    if (descriptor.depth_stencil_texture && previous.mImpl->depth_stencil &&
        descriptor.depth_stencil_texture == previous.mImpl->depth_stencil.get())
    {
        const auto& held = descriptor.depth_stencil_texture->descriptor();
        if (held.type != ALMetalTextureType::texture_2d || held.format != descriptor.depth_stencil_format ||
            held.width != descriptor.width || held.height != descriptor.height || held.sample_count != 1 ||
            held.mipmap_level_count != 1 ||
            !alMetalHasUsage(held.usage, ALMetalTextureUsage::render_target) ||
            (descriptor.depth_stencil_shader_read && !alMetalHasUsage(held.usage, ALMetalTextureUsage::shader_read)))
        {
            setError(error, "Preserved depth attachment does not satisfy the new descriptor");
            return nullptr;
        }
    }
    auto replacement = create(device, descriptor, error);
    if (!replacement) return nullptr;
    for (std::uint32_t i = 0; i < descriptor.color_attachment_count; ++i)
    {
        if (previous.mImpl->colors[i] && descriptor.colors[i].texture == previous.mImpl->colors[i].get())
        {
            replacement->mImpl->colors[i] = std::move(previous.mImpl->colors[i]);
            replacement->mImpl->borrowed_colors[i] = nullptr;
            replacement->mDescriptor.colors[i].texture = nullptr;
        }
    }
    if (previous.mImpl->depth_stencil && descriptor.depth_stencil_texture == previous.mImpl->depth_stencil.get())
    {
        replacement->mImpl->depth_stencil = std::move(previous.mImpl->depth_stencil);
        replacement->mImpl->borrowed_depth_stencil = nullptr;
        replacement->mDescriptor.depth_stencil_texture = nullptr;
    }
    return replacement;
}

std::unique_ptr<ALMetalRenderTarget>
ALMetalRenderTarget::attachBorrowedDepth(
    const ALMetalDevice& device,
    std::unique_ptr<ALMetalRenderTarget> color_owner,
    const ALMetalTexture& depth,
    std::string* error)
{
    if (!color_owner || !color_owner->mImpl ||
        color_owner->mDescriptor.sample_count != 1 ||
        color_owner->mDescriptor.color_attachment_count == 0 ||
        color_owner->mDescriptor.depth_stencil_format !=
            ALMetalPixelFormat::invalid ||
        color_owner->depthStencilTexture())
    {
        setError(error,
                 "Borrowed-depth attachment requires an owned single-sample color-only target");
        return nullptr;
    }
    ALMetalRenderTargetDescriptor descriptor = color_owner->mDescriptor;
    for (std::uint32_t index = 0;
         index < descriptor.color_attachment_count; ++index)
    {
        if (!color_owner->mImpl->colors[index] ||
            color_owner->mImpl->borrowed_colors[index])
        {
            setError(error,
                     "Borrowed-depth attachment requires owned color storage");
            return nullptr;
        }
        descriptor.colors[index].texture = color_owner->colorTexture(index);
    }
    const ALMetalTextureDescriptor& source = depth.descriptor();
    if ((source.format != ALMetalPixelFormat::depth32_float &&
         source.format != ALMetalPixelFormat::depth32_float_stencil8) ||
        source.storage == ALMetalStorageMode::memoryless)
    {
        setError(error,
                 "Borrowed-depth attachment requires retained depth storage");
        return nullptr;
    }
    descriptor.depth_stencil_format = source.format;
    descriptor.depth_stencil_shader_read = alMetalHasUsage(
        source.usage, ALMetalTextureUsage::shader_read);
    descriptor.depth_stencil_texture = &depth;
    descriptor.memoryless_depth_stencil = false;
    // create() verifies native devices, formats, dimensions, sample count and
    // render-target usage for every borrowed attachment before publication.
    auto target = create(device, descriptor, error);
    if (target)
    {
        target->mImpl->color_owner = std::move(color_owner);
    }
    return target;
}

const ALMetalRenderTargetDescriptor& ALMetalRenderTarget::descriptor() const noexcept
{
    return mDescriptor;
}

void ALMetalRenderTarget::setLabel(const std::string& label)
{
    mDescriptor.label = label;
    if (!mImpl) return;
    if (mImpl->color_owner) mImpl->color_owner->setLabel(label);
    for (std::uint32_t i = 0; i < mDescriptor.color_attachment_count; ++i)
    {
        if (mImpl->colors[i])
        {
            mDescriptor.colors[i].label = label.empty() ? "" : label + ".color" + std::to_string(i);
            mImpl->colors[i]->setLabel(mDescriptor.colors[i].label);
        }
        if (mImpl->multisample_colors[i])
            mImpl->multisample_colors[i]->setLabel(label.empty() ? "" : label + ".multisample" + std::to_string(i));
    }
    if (mImpl->depth_stencil)
        mImpl->depth_stencil->setLabel(label.empty() ? "" : label + ".depth");
}

const ALMetalTexture* ALMetalRenderTarget::colorTexture(std::uint32_t index) const noexcept
{
    return mImpl && index < mDescriptor.color_attachment_count
        ? (mImpl->colors[index] ? mImpl->colors[index].get()
                                : mImpl->borrowed_colors[index])
        : nullptr;
}

std::unique_ptr<ALMetalTexture> ALMetalRenderTarget::takeColorTexture(
    std::uint32_t index) noexcept
{
    return mImpl && index < mDescriptor.color_attachment_count &&
            !mImpl->borrowed_colors[index]
        ? std::move(mImpl->colors[index]) : nullptr;
}

const ALMetalTexture* ALMetalRenderTarget::multisampleColorTexture(std::uint32_t index) const noexcept
{
    return mImpl && index < mDescriptor.color_attachment_count
        ? mImpl->multisample_colors[index].get() : nullptr;
}

const ALMetalTexture* ALMetalRenderTarget::depthStencilTexture() const noexcept
{
    return mImpl ? (mImpl->depth_stencil ? mImpl->depth_stencil.get()
                                         : mImpl->borrowed_depth_stencil)
                 : nullptr;
}

bool ALMetalRenderTarget::copyColorFrom(
    ALMetalCommandBuffer& command_buffer,
    std::uint32_t destination_index,
    const ALMetalTexture& source,
    ALMetalTextureCopy copy,
    std::string* error)
{
    if (!mImpl || destination_index >= mDescriptor.color_attachment_count ||
        !colorTexture(destination_index))
    {
        setError(error, "Metal render-target color copy destination is unavailable");
        return false;
    }
    return const_cast<ALMetalTexture*>(colorTexture(destination_index))->copyFrom(
        command_buffer, source, copy, error);
}

bool ALMetalRenderTarget::copyDepthStencilFrom(
    ALMetalCommandBuffer& command_buffer,
    const ALMetalTexture& source,
    ALMetalTextureCopy copy,
    std::string* error)
{
    if (!mImpl || !depthStencilTexture())
    {
        setError(error, "Metal render-target depth copy destination is unavailable");
        return false;
    }
    return const_cast<ALMetalTexture*>(depthStencilTexture())->copyFrom(
        command_buffer, source, copy, error);
}

std::unique_ptr<ALMetalRenderPass> ALMetalRenderTarget::makeRenderPass(
    const ALMetalRenderPassConfig& config,
    std::string* error) const
{
    @autoreleasepool
    {
        if (!mImpl)
        {
            setError(error, "Metal render target is unavailable");
            return nullptr;
        }
        switch (config.raster_tile_size)
        {
            case ALMetalRasterTileSize::automatic:
            case ALMetalRasterTileSize::tile16:
                break;
            default:
                setError(error, "Metal raster tile size is invalid");
                return nullptr;
        }
        MTLRenderPassDescriptor* descriptor = [MTLRenderPassDescriptor renderPassDescriptor];
        id<MTLDevice> target_device = nil;
        for (std::uint32_t index = 0; index < mDescriptor.color_attachment_count; ++index)
        {
            const auto& pass_config = config.colors[index];
            if (!pass_config.bind)
            {
                continue;
            }
            const bool multisample = mDescriptor.sample_count > 1;
            const ALMetalPixelFormat attachment_format =
                mDescriptor.colors[index].format;
            if (pass_config.linear_storage_view &&
                (multisample ||
                 alMetalLinearFormat(attachment_format) == attachment_format))
            {
                setError(error,
                         "A linear-storage Metal render-pass view requires a single-sample sRGB color attachment");
                return nullptr;
            }
            if (!multisample && isResolveAction(pass_config.store))
            {
                setError(error, "A single-sample Metal color attachment cannot use a resolve store action");
                return nullptr;
            }
            if (multisample && mDescriptor.memoryless_multisample &&
                (pass_config.load == ALMetalLoadAction::load ||
                 pass_config.store == ALMetalStoreAction::store ||
                 pass_config.store == ALMetalStoreAction::store_and_multisample_resolve))
            {
                setError(error, "A memoryless Metal multisample attachment cannot load or preserve its samples");
                return nullptr;
            }

            MTLRenderPassColorAttachmentDescriptor* attachment = descriptor.colorAttachments[index];
            const ALMetalTexture* resolved_color = colorTexture(index);
            void* color_handle = multisample
                ? mImpl->multisample_colors[index]->nativeHandle()
                : pass_config.linear_storage_view
                    ? resolved_color->nativeLinearHandle()
                    : resolved_color->nativeHandle();
            if (!color_handle)
            {
                setError(error,
                         "Metal could not create the requested linear-storage render-pass view");
                return nullptr;
            }
            attachment.texture = (__bridge id<MTLTexture>)color_handle;
            attachment.slice = mDescriptor.colors[index].texture_slice;
            target_device = attachment.texture.device;
            attachment.resolveTexture = multisample
                ? (__bridge id<MTLTexture>)resolved_color->nativeHandle() : nil;
            attachment.loadAction = loadAction(pass_config.load);
            attachment.storeAction = storeAction(pass_config.store);
            attachment.clearColor = MTLClearColorMake(pass_config.clear.red,
                                                       pass_config.clear.green,
                                                       pass_config.clear.blue,
                                                       pass_config.clear.alpha);
        }

        if (depthStencilTexture() && config.bind_depth_stencil)
        {
            const bool memoryless = mDescriptor.memoryless_depth_stencil;
            if ((memoryless && (config.depth_load == ALMetalLoadAction::load ||
                                config.depth_store != ALMetalStoreAction::dont_care)) ||
                isResolveAction(config.depth_store))
            {
                setError(error, "Metal depth load/store actions are incompatible with this attachment");
                return nullptr;
            }
            id<MTLTexture> depth_texture = (__bridge id<MTLTexture>)
                depthStencilTexture()->nativeHandle();
            target_device = depth_texture.device;
            descriptor.depthAttachment.texture = depth_texture;
            descriptor.depthAttachment.loadAction = loadAction(config.depth_load);
            descriptor.depthAttachment.storeAction = storeAction(config.depth_store);
            descriptor.depthAttachment.clearDepth = config.clear_depth;

            if (mDescriptor.depth_stencil_format == ALMetalPixelFormat::depth32_float_stencil8)
            {
                if ((memoryless && (config.stencil_load == ALMetalLoadAction::load ||
                                    config.stencil_store != ALMetalStoreAction::dont_care)) ||
                    isResolveAction(config.stencil_store))
                {
                    setError(error, "Metal stencil load/store actions are incompatible with this attachment");
                    return nullptr;
                }
                descriptor.stencilAttachment.texture = depth_texture;
                descriptor.stencilAttachment.loadAction = loadAction(config.stencil_load);
                descriptor.stencilAttachment.storeAction = storeAction(config.stencil_store);
                descriptor.stencilAttachment.clearStencil = config.clear_stencil;
            }
        }

        if (config.raster_tile_size == ALMetalRasterTileSize::tile16)
        {
            if (!target_device || ![target_device supportsFamily:MTLGPUFamilyApple4])
            {
                setError(error, "Metal 16-pixel raster tiles require an Apple4-or-later target device");
                return nullptr;
            }
            descriptor.tileWidth = 16;
            descriptor.tileHeight = 16;
        }

        if (config.visibility_results)
        {
            id<MTLBuffer> visibility = (__bridge id<MTLBuffer>)
                config.visibility_results->nativeBufferHandle();
            if (!visibility || !target_device ||
                visibility.device != target_device)
            {
                setError(error,
                         "Metal visibility results do not match the render-target device");
                return nullptr;
            }
            descriptor.visibilityResultBuffer = visibility;
        }

        auto impl = std::make_unique<ALMetalRenderPass::Impl>();
        impl->descriptor = descriptor;
        for (std::uint32_t index = 0; index < mDescriptor.color_attachment_count; ++index)
        {
            if (!config.colors[index].bind) continue;
            if (mDescriptor.sample_count > 1 && mImpl->multisample_colors[index]->resourceView())
            {
                impl->roles[impl->resources.size()] = static_cast<std::uint8_t>(24 + index);
                impl->resources.push_back(mImpl->multisample_colors[index]->resourceView());
            }
            if (const auto* texture = colorTexture(index); texture && texture->resourceView())
            {
                impl->roles[impl->resources.size()] = static_cast<std::uint8_t>(
                    (mDescriptor.sample_count > 1 ? 16 : 0) + index);
                impl->resources.push_back(texture->resourceView());
            }
        }
        if (config.bind_depth_stencil)
            if (const auto* texture = depthStencilTexture(); texture && texture->resourceView())
            {
                impl->roles[impl->resources.size()] = 8;
                impl->resources.push_back(texture->resourceView());
            }
        if (config.visibility_results && config.visibility_results->mImpl->buffer->resourceView())
        {
            impl->roles[impl->resources.size()] = 9;
            impl->resources.push_back(config.visibility_results->mImpl->buffer->resourceView());
        }

        return std::unique_ptr<ALMetalRenderPass>(new ALMetalRenderPass(std::move(impl)));
    }
}
