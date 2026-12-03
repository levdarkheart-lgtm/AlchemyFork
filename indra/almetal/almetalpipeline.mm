/**
 * @file almetalpipeline.mm
 * @brief Native MSL libraries, immutable pipeline state and command encoders.
 *
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Alchemy Viewer Source Code
 * Copyright (C) 2026, Alchemy Viewer Project
 * $/LicenseInfo$
 */

#include "almetalpipeline.h"
#include "almetalpipelinecache.h"
#include <CommonCrypto/CommonDigest.h>
#include "almetalstagetiming.h"

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <limits>
#include <optional>
#include <utility>

#ifndef AL_METAL_BUILTIN_SOURCE_PATH
#define AL_METAL_BUILTIN_SOURCE_PATH ""
#endif

namespace
{
    namespace RP = ALMetalResourcePlanning;
    struct ResourcePassGuard
    {
        ALMetalCommandBuffer* command = nullptr;
        std::uint64_t pass = 0;
        ~ResourcePassGuard() { if (command) command->endResourcePass(pass); }
    };
    bool graphUse(const std::shared_ptr<RP::Command>& plan, const RP::View& view,
                  RP::Access access, std::string* error)
    {
        if (!plan) return true;
        try { if (plan->use(view, access)) return true; } catch (...) {}
        plan->invalidate();
        if (error) *error = "Metal encoder could not retain the declared resource generation";
        return false;
    }

    std::atomic<std::uint64_t> sBuiltinReloadGeneration{1};

    void setError(std::string* destination, const std::string& message)
    {
        if (destination)
        {
            *destination = message;
        }
    }

    std::string fromNSString(NSString* value)
    {
        const char* utf8 = value.UTF8String;
        return utf8 ? std::string(utf8) : std::string();
    }

    std::string describeError(NSError* error)
    {
        if (!error)
        {
            return "Metal operation failed without an NSError";
        }
        return fromNSString([NSString stringWithFormat:@"%@ (%@:%ld)",
                             error.localizedDescription,
                             error.domain,
                             static_cast<long>(error.code)]);
    }

    NSString* toNSString(const std::string& value)
    {
        return value.empty() ? nil : [NSString stringWithUTF8String:value.c_str()];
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

    MTLBlendFactor blendFactor(ALMetalBlendFactor factor)
    {
        switch (factor)
        {
            case ALMetalBlendFactor::zero:                        return MTLBlendFactorZero;
            case ALMetalBlendFactor::one:                         return MTLBlendFactorOne;
            case ALMetalBlendFactor::source_color:                return MTLBlendFactorSourceColor;
            case ALMetalBlendFactor::one_minus_source_color:      return MTLBlendFactorOneMinusSourceColor;
            case ALMetalBlendFactor::source_alpha:                return MTLBlendFactorSourceAlpha;
            case ALMetalBlendFactor::one_minus_source_alpha:      return MTLBlendFactorOneMinusSourceAlpha;
            case ALMetalBlendFactor::destination_color:           return MTLBlendFactorDestinationColor;
            case ALMetalBlendFactor::one_minus_destination_color: return MTLBlendFactorOneMinusDestinationColor;
            case ALMetalBlendFactor::destination_alpha:           return MTLBlendFactorDestinationAlpha;
            case ALMetalBlendFactor::one_minus_destination_alpha: return MTLBlendFactorOneMinusDestinationAlpha;
        }
        return MTLBlendFactorOne;
    }

    MTLBlendOperation blendOperation(ALMetalBlendOperation operation)
    {
        switch (operation)
        {
            case ALMetalBlendOperation::add:              return MTLBlendOperationAdd;
            case ALMetalBlendOperation::subtract:         return MTLBlendOperationSubtract;
            case ALMetalBlendOperation::reverse_subtract: return MTLBlendOperationReverseSubtract;
            case ALMetalBlendOperation::minimum:          return MTLBlendOperationMin;
            case ALMetalBlendOperation::maximum:          return MTLBlendOperationMax;
        }
        return MTLBlendOperationAdd;
    }

    MTLColorWriteMask colorWriteMask(ALMetalColorWriteMask value)
    {
        const auto bits = static_cast<std::uint8_t>(value);
        MTLColorWriteMask mask = MTLColorWriteMaskNone;
        if ((bits & static_cast<std::uint8_t>(ALMetalColorWriteMask::red)) != 0)
        {
            mask |= MTLColorWriteMaskRed;
        }
        if ((bits & static_cast<std::uint8_t>(ALMetalColorWriteMask::green)) != 0)
        {
            mask |= MTLColorWriteMaskGreen;
        }
        if ((bits & static_cast<std::uint8_t>(ALMetalColorWriteMask::blue)) != 0)
        {
            mask |= MTLColorWriteMaskBlue;
        }
        if ((bits & static_cast<std::uint8_t>(ALMetalColorWriteMask::alpha)) != 0)
        {
            mask |= MTLColorWriteMaskAlpha;
        }
        return mask;
    }

    MTLCompareFunction compareFunction(ALMetalCompareFunction function)
    {
        switch (function)
        {
            case ALMetalCompareFunction::never:         return MTLCompareFunctionNever;
            case ALMetalCompareFunction::less:          return MTLCompareFunctionLess;
            case ALMetalCompareFunction::equal:         return MTLCompareFunctionEqual;
            case ALMetalCompareFunction::less_equal:    return MTLCompareFunctionLessEqual;
            case ALMetalCompareFunction::greater:       return MTLCompareFunctionGreater;
            case ALMetalCompareFunction::not_equal:     return MTLCompareFunctionNotEqual;
            case ALMetalCompareFunction::greater_equal: return MTLCompareFunctionGreaterEqual;
            case ALMetalCompareFunction::always:        return MTLCompareFunctionAlways;
        }
        return MTLCompareFunctionAlways;
    }

    MTLStencilOperation stencilOperation(ALMetalStencilOperation operation)
    {
        switch (operation)
        {
            case ALMetalStencilOperation::keep:
                return MTLStencilOperationKeep;
            case ALMetalStencilOperation::zero:
                return MTLStencilOperationZero;
            case ALMetalStencilOperation::replace:
                return MTLStencilOperationReplace;
            case ALMetalStencilOperation::increment_clamp:
                return MTLStencilOperationIncrementClamp;
            case ALMetalStencilOperation::decrement_clamp:
                return MTLStencilOperationDecrementClamp;
            case ALMetalStencilOperation::invert:
                return MTLStencilOperationInvert;
            case ALMetalStencilOperation::increment_wrap:
                return MTLStencilOperationIncrementWrap;
            case ALMetalStencilOperation::decrement_wrap:
                return MTLStencilOperationDecrementWrap;
        }
        return MTLStencilOperationKeep;
    }

    MTLStencilDescriptor* stencilDescriptor(
        const ALMetalStencilDescriptor& descriptor)
    {
        MTLStencilDescriptor* native_descriptor =
            [[MTLStencilDescriptor alloc] init];
        native_descriptor.stencilCompareFunction =
            compareFunction(descriptor.compare);
        native_descriptor.stencilFailureOperation =
            stencilOperation(descriptor.stencil_failure);
        native_descriptor.depthFailureOperation =
            stencilOperation(descriptor.depth_failure);
        native_descriptor.depthStencilPassOperation =
            stencilOperation(descriptor.depth_stencil_pass);
        native_descriptor.readMask = descriptor.read_mask;
        native_descriptor.writeMask = descriptor.write_mask;
        return native_descriptor;
    }

    MTLSamplerMinMagFilter samplerFilter(ALMetalSamplerFilter filter)
    {
        return filter == ALMetalSamplerFilter::nearest
            ? MTLSamplerMinMagFilterNearest : MTLSamplerMinMagFilterLinear;
    }

    MTLSamplerMipFilter samplerMipFilter(ALMetalSamplerMipFilter filter)
    {
        switch (filter)
        {
            case ALMetalSamplerMipFilter::none:    return MTLSamplerMipFilterNotMipmapped;
            case ALMetalSamplerMipFilter::nearest: return MTLSamplerMipFilterNearest;
            case ALMetalSamplerMipFilter::linear:  return MTLSamplerMipFilterLinear;
        }
        return MTLSamplerMipFilterNotMipmapped;
    }

    MTLSamplerAddressMode samplerAddressMode(ALMetalSamplerAddressMode mode)
    {
        switch (mode)
        {
            case ALMetalSamplerAddressMode::clamp_to_edge: return MTLSamplerAddressModeClampToEdge;
            case ALMetalSamplerAddressMode::repeat:        return MTLSamplerAddressModeRepeat;
            case ALMetalSamplerAddressMode::mirror_repeat: return MTLSamplerAddressModeMirrorRepeat;
            case ALMetalSamplerAddressMode::clamp_to_zero: return MTLSamplerAddressModeClampToZero;
        }
        return MTLSamplerAddressModeClampToEdge;
    }

    MTLPrimitiveType primitiveType(ALMetalPrimitiveType primitive)
    {
        switch (primitive)
        {
            case ALMetalPrimitiveType::point:          return MTLPrimitiveTypePoint;
            case ALMetalPrimitiveType::line:           return MTLPrimitiveTypeLine;
            case ALMetalPrimitiveType::line_strip:     return MTLPrimitiveTypeLineStrip;
            case ALMetalPrimitiveType::triangle:       return MTLPrimitiveTypeTriangle;
            case ALMetalPrimitiveType::triangle_strip: return MTLPrimitiveTypeTriangleStrip;
        }
        return MTLPrimitiveTypeTriangle;
    }

    MTLCullMode cullMode(ALMetalCullMode mode)
    {
        switch (mode)
        {
            case ALMetalCullMode::none:  return MTLCullModeNone;
            case ALMetalCullMode::front: return MTLCullModeFront;
            case ALMetalCullMode::back:  return MTLCullModeBack;
        }
        return MTLCullModeNone;
    }

    MTLTriangleFillMode triangleFillMode(ALMetalTriangleFillMode mode)
    {
        return mode == ALMetalTriangleFillMode::lines
            ? MTLTriangleFillModeLines : MTLTriangleFillModeFill;
    }

    MTLWinding winding(ALMetalWinding value)
    {
        return value == ALMetalWinding::clockwise ? MTLWindingClockwise : MTLWindingCounterClockwise;
    }

    MTLTessellationPartitionMode tessellationPartitionMode(
        ALMetalTessellationPartitionMode mode)
    {
        switch (mode)
        {
            case ALMetalTessellationPartitionMode::power_of_two:
                return MTLTessellationPartitionModePow2;
            case ALMetalTessellationPartitionMode::integer:
                return MTLTessellationPartitionModeInteger;
            case ALMetalTessellationPartitionMode::fractional_odd:
                return MTLTessellationPartitionModeFractionalOdd;
            case ALMetalTessellationPartitionMode::fractional_even:
                return MTLTessellationPartitionModeFractionalEven;
        }
        return MTLTessellationPartitionModeInteger;
    }

    MTLTessellationFactorStepFunction tessellationFactorStepFunction(
        ALMetalTessellationFactorStepFunction function)
    {
        switch (function)
        {
            case ALMetalTessellationFactorStepFunction::constant:
                return MTLTessellationFactorStepFunctionConstant;
            case ALMetalTessellationFactorStepFunction::per_patch:
                return MTLTessellationFactorStepFunctionPerPatch;
            case ALMetalTessellationFactorStepFunction::per_instance:
                return MTLTessellationFactorStepFunctionPerInstance;
            case ALMetalTessellationFactorStepFunction::per_patch_and_instance:
                return MTLTessellationFactorStepFunctionPerPatchAndPerInstance;
        }
        return MTLTessellationFactorStepFunctionConstant;
    }

    MTLWinding tessellationOutputWinding(ALMetalTessellationOutputWinding value)
    {
        return value == ALMetalTessellationOutputWinding::clockwise
            ? MTLWindingClockwise : MTLWindingCounterClockwise;
    }

    bool validBindingIndex(std::uint32_t index, std::uint32_t limit,
                           const char* kind, std::string* error)
    {
        if (index < limit)
        {
            return true;
        }
        setError(error, std::string("Metal ") + kind + " binding index exceeds the API limit");
        return false;
    }
}

struct ALMetalShaderLibrary::Impl
{
    id<MTLDevice> device = nil;
    id<MTLLibrary> library = nil;
};

ALMetalShaderLibrary::ALMetalShaderLibrary(std::unique_ptr<Impl> impl)
: mImpl(std::move(impl))
{
}

ALMetalShaderLibrary::~ALMetalShaderLibrary() = default;

std::uint64_t ALMetalShaderLibrary::builtinReloadGeneration() noexcept
{
    return sBuiltinReloadGeneration.load(std::memory_order_relaxed);
}

void ALMetalShaderLibrary::requestBuiltinReload() noexcept
{
    sBuiltinReloadGeneration.fetch_add(1, std::memory_order_relaxed);
}

std::unique_ptr<ALMetalShaderLibrary> ALMetalShaderLibrary::loadBuiltin(
    const ALMetalDevice& device,
    std::string* error)
{
    @autoreleasepool
    {
        NSString* bundled = [[NSBundle mainBundle] pathForResource:@"almetal_builtin" ofType:@"metallib"];
        if (bundled.length != 0)
        {
            return loadFile(device, fromNSString(bundled), error);
        }

        NSString* bundled_source = [[NSBundle mainBundle] pathForResource:@"almetal_builtin" ofType:@"metal"];
        NSString* source_path = bundled_source.length != 0
            ? bundled_source : toNSString(AL_METAL_BUILTIN_SOURCE_PATH);
        NSError* read_error = nil;
        NSString* source = source_path.length == 0 ? nil
            : [NSString stringWithContentsOfFile:source_path
                                        encoding:NSUTF8StringEncoding
                                           error:&read_error];
        if (source)
        {
            return compileSource(device, fromNSString(source), "Alchemy built-in Metal library", error);
        }
        setError(error, read_error
            ? describeError(read_error)
            : "Could not locate almetal_builtin.metallib or almetal_builtin.metal");
        return nullptr;
    }
}

std::string ALMetalShaderLibrary::builtinCacheIdentity(std::string* error)
{
    @autoreleasepool
    {
        // Match loadBuiltin's exact asset precedence. The offline metallib
        // remains an immutable application asset, separate from the cache.
        NSString* path = [[NSBundle mainBundle] pathForResource:@"almetal_builtin" ofType:@"metallib"];
        if (!path.length)
            path = [[NSBundle mainBundle] pathForResource:@"almetal_builtin" ofType:@"metal"];
        if (!path.length) path = toNSString(AL_METAL_BUILTIN_SOURCE_PATH);
        NSError* native_error = nil;
        NSData* bytes = path.length
            ? [NSData dataWithContentsOfFile:path options:NSDataReadingMappedIfSafe error:&native_error]
            : nil;
        if (!bytes || !bytes.length || bytes.length > std::numeric_limits<CC_LONG>::max())
        {
            setError(error, native_error ? describeError(native_error)
                : "Could not identify the built-in Metal shader asset");
            return {};
        }
        unsigned char digest[CC_SHA256_DIGEST_LENGTH];
        CC_SHA256(bytes.bytes, static_cast<CC_LONG>(bytes.length), digest);
        constexpr char hex[] = "0123456789abcdef";
        std::string identity;
        identity.reserve(sizeof(digest) * 2);
        for (unsigned char byte : digest)
        {
            identity.push_back(hex[byte >> 4]);
            identity.push_back(hex[byte & 15]);
        }
        return identity;
    }
}

std::unique_ptr<ALMetalShaderLibrary> ALMetalShaderLibrary::loadFile(
    const ALMetalDevice& device,
    const std::string& path,
    std::string* error)
{
    @autoreleasepool
    {
        if (!device.nativeHandle() || path.empty())
        {
            setError(error, "Cannot load a Metal library without a device and path");
            return nullptr;
        }
        NSError* native_error = nil;
        id<MTLDevice> native_device = (__bridge id<MTLDevice>)device.nativeHandle();
        NSURL* url = [NSURL fileURLWithPath:toNSString(path)];
        id<MTLLibrary> library = [native_device newLibraryWithURL:url error:&native_error];
        if (!library)
        {
            setError(error, describeError(native_error));
            return nullptr;
        }
        auto impl = std::make_unique<Impl>();
        impl->device = native_device;
        impl->library = library;
        return std::unique_ptr<ALMetalShaderLibrary>(new ALMetalShaderLibrary(std::move(impl)));
    }
}

std::unique_ptr<ALMetalShaderLibrary> ALMetalShaderLibrary::compileSource(
    const ALMetalDevice& device,
    const std::string& source,
    const std::string& label,
    std::string* error)
{
    @autoreleasepool
    {
        if (!device.nativeHandle() || source.empty())
        {
            setError(error, "Cannot compile an empty Metal shader source");
            return nullptr;
        }
        MTLCompileOptions* options = [[MTLCompileOptions alloc] init];
        // Match the packaged builtin shader language in almetal/CMakeLists.txt.
        options.languageVersion = MTLLanguageVersion3_1;
        options.mathMode = MTLMathModeFast;
        options.preserveInvariance = YES;
        NSError* native_error = nil;
        id<MTLDevice> native_device = (__bridge id<MTLDevice>)device.nativeHandle();
        id<MTLLibrary> library = [native_device newLibraryWithSource:toNSString(source)
                                                             options:options
                                                               error:&native_error];
        if (!library)
        {
            setError(error, describeError(native_error));
            return nullptr;
        }
        if (NSString* native_label = toNSString(label)) library.label = native_label;
        auto impl = std::make_unique<Impl>();
        impl->device = native_device;
        impl->library = library;
        return std::unique_ptr<ALMetalShaderLibrary>(new ALMetalShaderLibrary(std::move(impl)));
    }
}

void* ALMetalShaderLibrary::nativeHandle() const noexcept
{
    return mImpl ? (__bridge void*)mImpl->library : nullptr;
}

bool ALMetalShaderLibrary::hasFunction(const std::string& name) const
{
    if (!mImpl || name.empty())
    {
        return false;
    }
    @autoreleasepool
    {
        return [mImpl->library newFunctionWithName:toNSString(name)] != nil;
    }
}

bool ALMetalShaderLibrary::hasBoolFunctionConstant(
    const std::string& name, std::uint32_t index,
    const std::string& expected_constant_name) const
{
    if (!mImpl || name.empty()) return false;
    @autoreleasepool
    {
        id<MTLFunction> function =
            [mImpl->library newFunctionWithName:toNSString(name)];
        for (MTLFunctionConstant* constant in function.functionConstantsDictionary.allValues)
        {
            if (constant.index == index && constant.type == MTLDataTypeBool &&
                (expected_constant_name.empty() ||
                 [constant.name isEqualToString:toNSString(expected_constant_name)]))
                return true;
        }
        return false;
    }
}

struct ALMetalRenderPipeline::Impl
{
    id<MTLDevice> device = nil;
    id<MTLRenderPipelineState> state = nil;
    int shader_validation = -1;
};

ALMetalRenderPipeline::ALMetalRenderPipeline(
    std::unique_ptr<Impl> impl,
    ALMetalRenderPipelineDescriptor descriptor)
: mImpl(std::move(impl)),
  mDescriptor(std::move(descriptor))
{
    // The compiled state is independent of the source library. Do not retain
    // a caller-owned C++ pointer in the diagnostic descriptor.
    mDescriptor.library = nullptr;
}

ALMetalRenderPipeline::~ALMetalRenderPipeline() = default;

std::unique_ptr<ALMetalRenderPipeline> ALMetalRenderPipeline::create(
    const ALMetalDevice& device,
    const ALMetalRenderPipelineDescriptor& descriptor,
    std::string* error)
{
    @autoreleasepool
    {
        if (!descriptor.library || !descriptor.library->mImpl ||
            descriptor.library->mImpl->device != (__bridge id<MTLDevice>)device.nativeHandle())
        {
            setError(error, "Metal render pipeline requires a shader library from the same device");
            return nullptr;
        }
        if (descriptor.vertex_function.empty() ||
            descriptor.color_attachment_count > AL_METAL_MAX_COLOR_ATTACHMENTS ||
            descriptor.sample_count == 0 ||
            (descriptor.tessellation.enabled &&
             (descriptor.tessellation.maximum_factor == 0 ||
              descriptor.tessellation.maximum_factor > 64)))
        {
            setError(error, "Metal render pipeline descriptor is incomplete");
            return nullptr;
        }
        if (descriptor.fragment_function.empty() &&
            !descriptor.fragment_bool_constants.empty())
        {
            setError(error, "Metal fragment function constants require a fragment function");
            return nullptr;
        }
        id<MTLFunction> vertex = [descriptor.library->mImpl->library
            newFunctionWithName:toNSString(descriptor.vertex_function)];
        id<MTLFunction> fragment = descriptor.fragment_function.empty() ? nil
            : [descriptor.library->mImpl->library newFunctionWithName:toNSString(descriptor.fragment_function)];
        if (!vertex || (!descriptor.fragment_function.empty() && !fragment))
        {
            setError(error, "Metal render pipeline could not resolve its vertex or fragment function");
            return nullptr;
        }

        if (vertex.functionConstantsDictionary.count != 0)
        {
            setError(error, "Metal vertex function constants are not supported by this fragment-only descriptor");
            return nullptr;
        }

        NSDictionary<NSString*, MTLFunctionConstant*>* declared =
            fragment.functionConstantsDictionary;
        if (declared.count != 0 || !descriptor.fragment_bool_constants.empty())
        {
            // Metal can ignore supplied constants that the function does not use.
            // Require a declared bool at every requested index so an old metallib
            // cannot silently turn a requested specialization into a generic PSO.
            MTLFunctionConstantValues* values =
                [[MTLFunctionConstantValues alloc] init];
            for (std::size_t index = 0;
                 index < descriptor.fragment_bool_constants.size(); ++index)
            {
                const auto& constant = descriptor.fragment_bool_constants[index];
                for (std::size_t previous = 0; previous < index; ++previous)
                {
                    if (descriptor.fragment_bool_constants[previous].index == constant.index)
                    {
                        setError(error, "Metal fragment function constants contain duplicate index " +
                            std::to_string(constant.index));
                        return nullptr;
                    }
                }
                MTLFunctionConstant* declaration = nil;
                for (MTLFunctionConstant* entry in declared.allValues)
                {
                    if (entry.index == constant.index)
                    {
                        declaration = entry;
                        break;
                    }
                }
                if (!declaration || declaration.type != MTLDataTypeBool)
                {
                    setError(error, "Metal fragment function constant " +
                        std::to_string(constant.index) +
                        " is absent or is not bool in the loaded library");
                    return nullptr;
                }
                const bool value = constant.value;
                [values setConstantValue:&value type:MTLDataTypeBool atIndex:constant.index];
            }
            NSError* specialization_error = nil;
            fragment = [descriptor.library->mImpl->library
                newFunctionWithName:toNSString(descriptor.fragment_function)
                constantValues:values error:&specialization_error];
            if (!fragment)
            {
                setError(error, "Could not specialize Metal fragment function " +
                    descriptor.fragment_function + ": " + describeError(specialization_error));
                return nullptr;
            }
        }

        id<MTLDevice> native_device = (__bridge id<MTLDevice>)device.nativeHandle();
        if (![native_device supportsTextureSampleCount:descriptor.sample_count])
        {
            setError(error, "Metal device does not support the render pipeline sample count");
            return nullptr;
        }

        MTLRenderPipelineDescriptor* native_descriptor = [[MTLRenderPipelineDescriptor alloc] init];
        // Labels are optional diagnostics; leave native defaults intact when absent.
        if (NSString* native_label = toNSString(descriptor.label)) native_descriptor.label = native_label;
        native_descriptor.vertexFunction = vertex;
        native_descriptor.fragmentFunction = fragment;
        native_descriptor.rasterSampleCount = descriptor.sample_count;
        native_descriptor.supportIndirectCommandBuffers =
            descriptor.support_indirect_commands;
        if (descriptor.tessellation.enabled)
        {
            native_descriptor.tessellationPartitionMode =
                tessellationPartitionMode(descriptor.tessellation.partition_mode);
            native_descriptor.maxTessellationFactor = descriptor.tessellation.maximum_factor;
            native_descriptor.tessellationFactorScaleEnabled =
                descriptor.tessellation.factor_scale_enabled;
            native_descriptor.tessellationFactorFormat = MTLTessellationFactorFormatHalf;
            native_descriptor.tessellationControlPointIndexType =
                MTLTessellationControlPointIndexTypeNone;
            native_descriptor.tessellationFactorStepFunction =
                tessellationFactorStepFunction(descriptor.tessellation.factor_step_function);
            native_descriptor.tessellationOutputWindingOrder =
                tessellationOutputWinding(descriptor.tessellation.output_winding);
        }
        for (std::uint32_t index = 0; index < descriptor.color_attachment_count; ++index)
        {
            const auto& color = descriptor.colors[index];
            const MTLPixelFormat format = pixelFormat(color.format);
            if (format == MTLPixelFormatInvalid)
            {
                setError(error, "Metal render pipeline color attachment has an invalid format");
                return nullptr;
            }
            MTLRenderPipelineColorAttachmentDescriptor* native_color = native_descriptor.colorAttachments[index];
            native_color.pixelFormat = format;
            native_color.blendingEnabled = color.blending_enabled;
            native_color.sourceRGBBlendFactor = blendFactor(color.source_rgb);
            native_color.destinationRGBBlendFactor = blendFactor(color.destination_rgb);
            native_color.rgbBlendOperation = blendOperation(color.rgb_operation);
            native_color.sourceAlphaBlendFactor = blendFactor(color.source_alpha);
            native_color.destinationAlphaBlendFactor = blendFactor(color.destination_alpha);
            native_color.alphaBlendOperation = blendOperation(color.alpha_operation);
            native_color.writeMask = colorWriteMask(color.write_mask);
        }
        if (descriptor.depth_stencil_format != ALMetalPixelFormat::invalid)
        {
            native_descriptor.depthAttachmentPixelFormat = pixelFormat(descriptor.depth_stencil_format);
            if (descriptor.depth_stencil_format == ALMetalPixelFormat::depth32_float_stencil8)
            {
                native_descriptor.stencilAttachmentPixelFormat = MTLPixelFormatDepth32Float_Stencil8;
            }
        }

        NSError* native_error = nil;
        id<MTLRenderPipelineState> state;
        if (device.pipelineCache().enabled())
        {
            state = (__bridge_transfer id<MTLRenderPipelineState>)device.pipelineCache()
                .createRenderPipeline((__bridge void*)native_descriptor, error);
            if (!state) return nullptr;
        }
        else
        {
            state = [native_device newRenderPipelineStateWithDescriptor:native_descriptor error:&native_error];
        }
        if (!state)
        {
            setError(error, describeError(native_error));
            return nullptr;
        }
        auto impl = std::make_unique<Impl>();
        impl->device = native_device;
        impl->state = state;
        if (@available(macOS 15.0, *)) impl->shader_validation = static_cast<int>(state.shaderValidation);
        return std::unique_ptr<ALMetalRenderPipeline>(
            new ALMetalRenderPipeline(std::move(impl), descriptor));
    }
}

void* ALMetalRenderPipeline::nativeHandle() const noexcept
{
    return mImpl ? (__bridge void*)mImpl->state : nullptr;
}

int ALMetalRenderPipeline::shaderValidationMode() const noexcept
{ return mImpl ? mImpl->shader_validation : -1; }

const ALMetalRenderPipelineDescriptor& ALMetalRenderPipeline::descriptor() const noexcept
{
    return mDescriptor;
}

struct ALMetalComputePipeline::Impl
{
    id<MTLDevice> device = nil;
    id<MTLComputePipelineState> state = nil;
    int shader_validation = -1;
    std::string function;
};

ALMetalComputePipeline::ALMetalComputePipeline(std::unique_ptr<Impl> impl)
: mImpl(std::move(impl))
{
}

ALMetalComputePipeline::~ALMetalComputePipeline() = default;

std::unique_ptr<ALMetalComputePipeline> ALMetalComputePipeline::create(
    const ALMetalDevice& device,
    const ALMetalComputePipelineDescriptor& descriptor,
    std::string* error)
{
    @autoreleasepool
    {
        if (!descriptor.library || !descriptor.library->mImpl || descriptor.function.empty() ||
            descriptor.library->mImpl->device != (__bridge id<MTLDevice>)device.nativeHandle())
        {
            setError(error, "Metal compute pipeline requires a function and library from the same device");
            return nullptr;
        }
        id<MTLFunction> function = [descriptor.library->mImpl->library
            newFunctionWithName:toNSString(descriptor.function)];
        if (!function)
        {
            setError(error, "Metal compute pipeline could not resolve its function");
            return nullptr;
        }
        NSError* native_error = nil;
        id<MTLDevice> native_device = (__bridge id<MTLDevice>)device.nativeHandle();
        id<MTLComputePipelineState> state;
        if (device.pipelineCache().enabled())
        {
            MTLComputePipelineDescriptor* native_descriptor = [[MTLComputePipelineDescriptor alloc] init];
            native_descriptor.computeFunction = function;
            // The ordinary WithFunction factory has no creation-time label.
            // Keep that selection contract for selective shader validation.
            state = (__bridge_transfer id<MTLComputePipelineState>)device.pipelineCache()
                .createComputePipeline((__bridge void*)native_descriptor, error);
            if (!state) return nullptr;
        }
        else
        {
            state = [native_device newComputePipelineStateWithFunction:function error:&native_error];
        }
        if (!state)
        {
            setError(error, describeError(native_error));
            return nullptr;
        }
        auto impl = std::make_unique<Impl>();
        impl->device = native_device;
        impl->state = state;
        impl->function = descriptor.function;
        if (@available(macOS 15.0, *)) impl->shader_validation = static_cast<int>(state.shaderValidation);
        return std::unique_ptr<ALMetalComputePipeline>(new ALMetalComputePipeline(std::move(impl)));
    }
}

void* ALMetalComputePipeline::nativeHandle() const noexcept
{
    return mImpl ? (__bridge void*)mImpl->state : nullptr;
}

int ALMetalComputePipeline::shaderValidationMode() const noexcept
{ return mImpl ? mImpl->shader_validation : -1; }

std::uint32_t ALMetalComputePipeline::threadExecutionWidth() const noexcept
{
    return mImpl ? static_cast<std::uint32_t>(mImpl->state.threadExecutionWidth) : 0;
}

std::uint32_t ALMetalComputePipeline::maximumTotalThreadsPerThreadgroup() const noexcept
{
    return mImpl ? static_cast<std::uint32_t>(mImpl->state.maxTotalThreadsPerThreadgroup) : 0;
}

struct ALMetalDepthStencilState::Impl
{
    id<MTLDevice> device = nil;
    id<MTLDepthStencilState> state = nil;
};

ALMetalDepthStencilState::ALMetalDepthStencilState(std::unique_ptr<Impl> impl)
: mImpl(std::move(impl))
{
}

ALMetalDepthStencilState::~ALMetalDepthStencilState() = default;

std::unique_ptr<ALMetalDepthStencilState> ALMetalDepthStencilState::create(
    const ALMetalDevice& device,
    const ALMetalDepthStencilDescriptor& descriptor,
    std::string* error)
{
    @autoreleasepool
    {
        if (!device.nativeHandle())
        {
            setError(error, "Cannot create Metal depth state without a device");
            return nullptr;
        }
        MTLDepthStencilDescriptor* native_descriptor = [[MTLDepthStencilDescriptor alloc] init];
        if (NSString* native_label = toNSString(descriptor.label)) native_descriptor.label = native_label;
        native_descriptor.depthCompareFunction = compareFunction(descriptor.depth_compare);
        native_descriptor.depthWriteEnabled = descriptor.depth_write_enabled;
        if (descriptor.stencil_enabled)
        {
            native_descriptor.frontFaceStencil =
                stencilDescriptor(descriptor.front_stencil);
            native_descriptor.backFaceStencil =
                stencilDescriptor(descriptor.back_stencil);
        }
        id<MTLDevice> native_device = (__bridge id<MTLDevice>)device.nativeHandle();
        id<MTLDepthStencilState> state = [native_device newDepthStencilStateWithDescriptor:native_descriptor];
        if (!state)
        {
            setError(error, "Metal device could not create depth-stencil state");
            return nullptr;
        }
        auto impl = std::make_unique<Impl>();
        impl->device = native_device;
        impl->state = state;
        return std::unique_ptr<ALMetalDepthStencilState>(new ALMetalDepthStencilState(std::move(impl)));
    }
}

void* ALMetalDepthStencilState::nativeHandle() const noexcept
{
    return mImpl ? (__bridge void*)mImpl->state : nullptr;
}

struct ALMetalSamplerState::Impl
{
    id<MTLDevice> device = nil;
    id<MTLSamplerState> state = nil;
    std::uint32_t max_anisotropy = 1;
    bool support_argument_buffers = false;
};

ALMetalSamplerState::ALMetalSamplerState(std::unique_ptr<Impl> impl)
: mImpl(std::move(impl))
{
}

ALMetalSamplerState::~ALMetalSamplerState() = default;

std::unique_ptr<ALMetalSamplerState> ALMetalSamplerState::create(
    const ALMetalDevice& device,
    const ALMetalSamplerDescriptor& descriptor,
    std::string* error)
{
    @autoreleasepool
    {
        if (!device.nativeHandle() || descriptor.max_anisotropy == 0 || descriptor.max_anisotropy > 16)
        {
            setError(error, "Metal sampler requires a device and anisotropy in the range 1...16");
            return nullptr;
        }
        MTLSamplerDescriptor* native_descriptor = [[MTLSamplerDescriptor alloc] init];
        // MTLSamplerDescriptor rejects nil rather than treating it as an
        // unlabeled object. An empty public label is valid and intentionally
        // common for descriptors assembled from production GL sampler state.
        if (!descriptor.label.empty())
        {
            if (NSString* native_label = toNSString(descriptor.label)) native_descriptor.label = native_label;
        }
        native_descriptor.minFilter = samplerFilter(descriptor.min_filter);
        native_descriptor.magFilter = samplerFilter(descriptor.mag_filter);
        native_descriptor.mipFilter = samplerMipFilter(descriptor.mip_filter);
        native_descriptor.sAddressMode = samplerAddressMode(descriptor.address_s);
        native_descriptor.tAddressMode = samplerAddressMode(descriptor.address_t);
        native_descriptor.rAddressMode = samplerAddressMode(descriptor.address_r);
        native_descriptor.maxAnisotropy = descriptor.max_anisotropy;
        native_descriptor.normalizedCoordinates = descriptor.normalized_coordinates;
        native_descriptor.supportArgumentBuffers = descriptor.support_argument_buffers;
        id<MTLDevice> native_device = (__bridge id<MTLDevice>)device.nativeHandle();
        id<MTLSamplerState> state = [native_device newSamplerStateWithDescriptor:native_descriptor];
        if (!state)
        {
            setError(error, "Metal device could not create sampler state");
            return nullptr;
        }
        auto impl = std::make_unique<Impl>();
        impl->device = native_device;
        impl->state = state;
        impl->max_anisotropy = descriptor.max_anisotropy;
        impl->support_argument_buffers = descriptor.support_argument_buffers;
        return std::unique_ptr<ALMetalSamplerState>(new ALMetalSamplerState(std::move(impl)));
    }
}

std::uint32_t ALMetalSamplerState::maxAnisotropy() const noexcept
{
    return mImpl ? mImpl->max_anisotropy : 1;
}

bool ALMetalSamplerState::supportsArgumentBuffers() const noexcept
{
    return mImpl && mImpl->support_argument_buffers;
}

void* ALMetalSamplerState::nativeHandle() const noexcept
{
    return mImpl ? (__bridge void*)mImpl->state : nullptr;
}

struct ALMetalRenderEncoder::Impl
{
    std::shared_ptr<RP::Command> resources;
    std::uint64_t resource_pass = 0;
    RP::Command::ReadUseCache index_read;
    struct BufferBinding
    {
        void* handle = nullptr;
        std::size_t offset = 0;
    };
    id<MTLDevice> device = nil;
    id<MTLRenderCommandEncoder> encoder = nil;
    std::unique_ptr<ALMetalStageTimingWindow::PreparedPass> timed_pass;
    std::shared_ptr<const void> declaration_identity;
    void* command_buffer = nullptr;
    // The exact OpenGL renderer caches texture and sampler identity per slot.
    // Keep the narrower Metal equivalent per encoder so repeated material
    // batches do not re-enter the driver for unchanged bindings. Store the
    // actual native view identity: an sRGB shader view and its linear view
    // must remain distinct even when they belong to one ALMetalTexture.
    std::array<void*, 128> vertex_textures{};
    std::array<void*, 128> fragment_textures{};
    std::array<void*, 16> vertex_samplers{};
    std::array<void*, 16> fragment_samplers{};
    std::array<BufferBinding, 31> vertex_buffers{};
    std::array<BufferBinding, 31> fragment_buffers{};
    void* pipeline = nullptr;
    std::optional<void*> depth_stencil;
    std::optional<std::uint32_t> stencil_reference;
    std::optional<ALMetalViewport> viewport;
    std::optional<ALMetalScissorRect> scissor;
    std::optional<ALMetalCullMode> cull_mode;
    std::optional<ALMetalTriangleFillMode> fill_mode;
    std::optional<ALMetalWinding> front_winding;
    std::optional<ALMetalDepthClipMode> depth_clip_mode;
    std::optional<std::array<float, 3>> depth_bias;
    std::optional<ALMetalVisibilityResultMode> visibility_mode;
    std::size_t visibility_offset = 0;
    bool ended = false;
    bool pipeline_set = false;
    bool indirect_pipeline = false;
    bool count_draws = false;
    std::uint64_t encoded_draws = 0;
    std::uint64_t render_info_epoch = 0;
    ALMetalRenderInfo render_info;
    bool tessellation_enabled = false;
    bool tessellation_factor_buffer_set = false;
    bool indexed_triangle_joining = false;
    // ARC retains the IBO until native encoding; a released C++ wrapper cannot
    // invalidate a queued draw. All other resources are already native-bound.
    id<MTLBuffer> pending_index_buffer = nil;
    ALMetalIndexType pending_index_type = ALMetalIndexType::uint16;
    std::size_t pending_index_offset = 0;
    std::uint32_t pending_index_count = 0;

    bool useIndexRead(const RP::View& view, std::string* error)
    {
        if (!resources) return true;
        try
        {
            if (resources->useCachedRead(view, index_read) != RP::Command::ReadUseResult::failed)
                return true;
        }
        catch (...) {}
        resources->invalidate();
        setError(error, "Metal index read could not retain its exact current backing");
        return false;
    }

    static void addCount(std::uint64_t& destination, std::uint64_t value,
                         bool& known) noexcept
    {
        if (value > std::numeric_limits<std::uint64_t>::max() - destination)
        {
            destination = std::numeric_limits<std::uint64_t>::max();
            known = false;
        }
        else destination += value;
    }

    void recordDirect(std::uint64_t calls, std::uint64_t elements,
                      bool elements_known = true) noexcept
    {
        if (render_info_epoch == 0) return;
        addCount(render_info.draw_calls, calls, render_info.draw_calls_known);
        render_info.input_elements_known &= elements_known;
        addCount(render_info.input_elements, elements, render_info.input_elements_known);
    }

    void publishCounts() noexcept
    {
        if (count_draws) ALMetalDevice::addEncodedDrawCalls(encoded_draws);
        ALMetalDevice::publishRenderInfo(render_info_epoch, render_info);
        render_info_epoch = 0;
    }

    void flushPendingIndexed() noexcept
    {
        if (!pending_index_buffer) return;
        [encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle
                            indexCount:pending_index_count
                             indexType:pending_index_type == ALMetalIndexType::uint16
                                 ? MTLIndexTypeUInt16 : MTLIndexTypeUInt32
                           indexBuffer:pending_index_buffer
                     indexBufferOffset:pending_index_offset
                         instanceCount:1];
        if (count_draws) ++encoded_draws;
        recordDirect(1, pending_index_count);
        pending_index_buffer = nil;
        pending_index_count = 0;
    }
};

ALMetalRenderEncoder::ALMetalRenderEncoder(std::unique_ptr<Impl> impl)
: mImpl(std::move(impl))
{
}

ALMetalRenderEncoder::~ALMetalRenderEncoder()
{
    if (mImpl && mImpl->encoder && !mImpl->ended)
    {
        mImpl->flushPendingIndexed();
        [mImpl->encoder endEncoding];
        mImpl->publishCounts();
        mImpl->ended = true;
        if (mImpl->resources && !mImpl->resources->endPass(mImpl->resource_pass))
            mImpl->resources->invalidate();
    }
    if(mImpl)mImpl->declaration_identity.reset();
}

std::unique_ptr<ALMetalRenderEncoder> ALMetalRenderEncoder::begin(
    ALMetalCommandBuffer& command_buffer,
    const ALMetalRenderPass& render_pass,
    const std::string& label,
    std::string* error)
{
    @autoreleasepool
    {
        if (command_buffer.isCommitted() || !command_buffer.nativeHandleForEncoding() || !render_pass.nativeHandle())
        {
            setError(error, "Metal render encoding requires an uncommitted command and render pass");
            return nullptr;
        }
        ResourcePassGuard resource_guard{&command_buffer};
        if (!command_buffer.beginResourcePass(RP::Pass::render, resource_guard.pass, error)) return nullptr;
        if (!render_pass.registerResourceUses(command_buffer, error)) return nullptr;
        id<MTLCommandBuffer> command = (__bridge id<MTLCommandBuffer>)command_buffer.nativeHandleForEncoding();
        MTLRenderPassDescriptor* original =
            (__bridge MTLRenderPassDescriptor*)render_pass.nativeHandle();
        MTLRenderPassDescriptor* descriptor = original;
        std::unique_ptr<ALMetalStageTimingWindow::PreparedPass> timed_pass;
        // No scope is installed during ordinary rendering. The optional
        // diagnostic copies the descriptor and owns only its counter storage;
        // it cannot change attachment, shader, submission or wait policy.
        if (const auto* scope = ALMetalStageTimingScope::current();
            scope && scope->window())
        {
            try
            {
                const ALMetalStageTimingTag tag{
                    scope->frame(), scope->viewKind(), scope->face(), label};
                timed_pass = scope->window()->prepare(command_buffer, render_pass, tag);
                if (timed_pass)
                    if (void* handle = timed_pass->consume(command_buffer))
                        descriptor = (__bridge MTLRenderPassDescriptor*)handle;
            }
            catch (...)
            {
                if (timed_pass) timed_pass->abandon();
                timed_pass.reset();
                descriptor = original;
            }
        }
        id<MTLRenderCommandEncoder> encoder = nil;
        @try
        {
            encoder = [command renderCommandEncoderWithDescriptor:descriptor];
        }
        @catch (NSException* exception)
        {
            (void)exception;
            if (descriptor == original) @throw;
            // Counter admission is optional. An unchanged original pass must
            // still be allowed when the diagnostic descriptor is rejected.
        }
        if (!encoder && descriptor != original)
        {
            timed_pass->abandon();
            timed_pass.reset();
            encoder = [command renderCommandEncoderWithDescriptor:original];
        }
        if (!encoder)
        {
            setError(error, "Metal command buffer could not create a render encoder");
            return nullptr;
        }
        if (NSString* native_label = toNSString(label)) encoder.label = native_label;
        auto impl = std::make_unique<Impl>();
        impl->device = (__bridge id<MTLDevice>)command_buffer.nativeDevice();
        impl->encoder = encoder;
        impl->resources = command_buffer.resourceUsePlan();
        impl->resource_pass = resource_guard.pass;
        resource_guard.command = nullptr;
        impl->timed_pass = std::move(timed_pass);
        impl->command_buffer = command_buffer.nativeHandleForEncoding();
        impl->count_draws = ALMetalDevice::commandTimingEnabled();
        impl->render_info_epoch = ALMetalDevice::renderInfoEpoch();
        return std::unique_ptr<ALMetalRenderEncoder>(new ALMetalRenderEncoder(std::move(impl)));
    }
}

std::uint32_t ALMetalRenderEncoder::rasterTileWidth() const noexcept
{
    return mImpl && !mImpl->ended && mImpl->encoder
        ? static_cast<std::uint32_t>(mImpl->encoder.tileWidth) : 0u;
}

std::uint32_t ALMetalRenderEncoder::rasterTileHeight() const noexcept
{
    return mImpl && !mImpl->ended && mImpl->encoder
        ? static_cast<std::uint32_t>(mImpl->encoder.tileHeight) : 0u;
}

bool ALMetalRenderEncoder::setPipeline(const ALMetalRenderPipeline& pipeline, std::string* error)
{
    if (!mImpl || mImpl->ended || !pipeline.mImpl || pipeline.mImpl->device != mImpl->device)
    {
        setError(error, "Metal render pipeline is unavailable or belongs to another device");
        return false;
    }
    // Preserve the wrapper's factor-rebind precondition even when the native
    // pipeline is unchanged. A cache hit must not make a formerly invalid
    // drawPatches call valid.
    mImpl->pipeline_set = true;
    mImpl->indirect_pipeline =
        pipeline.mDescriptor.support_indirect_commands;
    mImpl->tessellation_enabled = pipeline.mDescriptor.tessellation.enabled;
    mImpl->tessellation_factor_buffer_set = false;
    void* handle = pipeline.nativeHandle();
    if (mImpl->pipeline != handle)
    {
        mImpl->flushPendingIndexed();
        [mImpl->encoder setRenderPipelineState:pipeline.mImpl->state];
        mImpl->pipeline = handle;
    }
    if (mImpl->timed_pass)
        mImpl->timed_pass->recordPipeline(pipeline.mDescriptor.vertex_function,
            pipeline.mDescriptor.fragment_function, {}, reinterpret_cast<std::uintptr_t>(pipeline.nativeHandle()));
    return true;
}

bool ALMetalRenderEncoder::setDepthStencilState(const ALMetalDepthStencilState* state,
                                                std::string* error)
{
    if (!mImpl || mImpl->ended || (state && (!state->mImpl || state->mImpl->device != mImpl->device)))
    {
        setError(error, "Metal depth state is unavailable or belongs to another device");
        return false;
    }
    void* handle = state ? state->nativeHandle() : nullptr;
    if (mImpl->depth_stencil && *mImpl->depth_stencil == handle)
    {
        return true;
    }
    mImpl->flushPendingIndexed();
    [mImpl->encoder setDepthStencilState:state ? state->mImpl->state : nil];
    mImpl->depth_stencil = handle;
    return true;
}

bool ALMetalRenderEncoder::setStencilReferenceValue(
    std::uint32_t value, std::string* error)
{
    if (!mImpl || mImpl->ended)
    {
        setError(error, "Metal render encoder has ended");
        return false;
    }
    if (mImpl->stencil_reference == value)
    {
        return true;
    }
    mImpl->flushPendingIndexed();
    [mImpl->encoder setStencilReferenceValue:value];
    mImpl->stencil_reference = value;
    return true;
}

bool ALMetalRenderEncoder::setVertexBuffer(std::uint32_t index, const ALMetalBuffer& buffer,
                                           std::size_t offset, std::string* error)
{
    if (!mImpl || mImpl->ended || !validBindingIndex(index, 31, "vertex buffer", error) ||
        offset >= buffer.length())
    {
        if (offset >= buffer.length()) setError(error, "Metal vertex buffer offset is out of range");
        return false;
    }
    void* handle = buffer.nativeHandle();
    auto& previous = mImpl->vertex_buffers[index];
    if (handle && previous.handle == handle)
    {
        if (previous.offset != offset)
        {
            // Constant arenas change ranges within one buffer frequently;
            // keep the existing resource binding and update only its range.
            mImpl->flushPendingIndexed();
            [mImpl->encoder setVertexBufferOffset:offset atIndex:index];
            previous.offset = offset;
        }
        return true;
    }
    id<MTLBuffer> native_buffer = (__bridge id<MTLBuffer>)handle;
    if (!native_buffer || buffer.nativeDevice() != (__bridge void*)mImpl->device)
    {
        setError(error, "Metal vertex buffer belongs to another device");
        return false;
    }
    if (!graphUse(mImpl->resources, buffer.resourceView(), RP::Access::read_write, error)) return false;
    mImpl->flushPendingIndexed();
    [mImpl->encoder setVertexBuffer:native_buffer offset:offset atIndex:index];
    mImpl->vertex_buffers[index] = {handle, offset};
    return true;
}

bool ALMetalRenderEncoder::setFragmentBuffer(std::uint32_t index, const ALMetalBuffer& buffer,
                                             std::size_t offset, std::string* error)
{
    if (!mImpl || mImpl->ended || !validBindingIndex(index, 31, "fragment buffer", error) ||
        offset >= buffer.length())
    {
        if (offset >= buffer.length()) setError(error, "Metal fragment buffer offset is out of range");
        return false;
    }
    void* handle = buffer.nativeHandle();
    auto& previous = mImpl->fragment_buffers[index];
    if (handle && previous.handle == handle)
    {
        if (previous.offset != offset)
        {
            mImpl->flushPendingIndexed();
            [mImpl->encoder setFragmentBufferOffset:offset atIndex:index];
            previous.offset = offset;
        }
        return true;
    }
    id<MTLBuffer> native_buffer = (__bridge id<MTLBuffer>)handle;
    if (!native_buffer || buffer.nativeDevice() != (__bridge void*)mImpl->device)
    {
        setError(error, "Metal fragment buffer belongs to another device");
        return false;
    }
    if (!graphUse(mImpl->resources, buffer.resourceView(), RP::Access::read_write, error)) return false;
    mImpl->flushPendingIndexed();
    [mImpl->encoder setFragmentBuffer:native_buffer offset:offset atIndex:index];
    mImpl->fragment_buffers[index] = {handle, offset};
    return true;
}

bool ALMetalRenderEncoder::setVertexBytes(std::uint32_t index, const void* bytes, std::size_t length,
                                          std::string* error)
{
    if (!mImpl || mImpl->ended || !bytes || length == 0 || length > 4096 ||
        !validBindingIndex(index, 31, "vertex bytes", error))
    {
        if (!bytes || length == 0 || length > 4096) setError(error, "Metal inline vertex data must be 1...4096 bytes");
        return false;
    }
    mImpl->flushPendingIndexed();
    [mImpl->encoder setVertexBytes:bytes length:length atIndex:index];
    // Inline bytes and explicit buffers share one Metal argument slot.
    mImpl->vertex_buffers[index] = {};
    return true;
}

bool ALMetalRenderEncoder::setFragmentBytes(std::uint32_t index, const void* bytes, std::size_t length,
                                            std::string* error)
{
    if (!mImpl || mImpl->ended || !bytes || length == 0 || length > 4096 ||
        !validBindingIndex(index, 31, "fragment bytes", error))
    {
        if (!bytes || length == 0 || length > 4096) setError(error, "Metal inline fragment data must be 1...4096 bytes");
        return false;
    }
    mImpl->flushPendingIndexed();
    [mImpl->encoder setFragmentBytes:bytes length:length atIndex:index];
    mImpl->fragment_buffers[index] = {};
    return true;
}

bool ALMetalRenderEncoder::setVertexTexture(std::uint32_t index, const ALMetalTexture* texture,
                                            std::string* error)
{
    if (!mImpl || mImpl->ended || !validBindingIndex(index, 128, "vertex texture", error)) return false;
    void* native_handle = texture ? texture->nativeHandle() : nullptr;
    if (mImpl->vertex_textures[index] == native_handle)
    {
        return true;
    }
    id<MTLTexture> native_texture = (__bridge id<MTLTexture>)native_handle;
    if (native_texture && native_texture.device != mImpl->device)
    {
        setError(error, "Metal vertex texture belongs to another device");
        return false;
    }
    if (texture && !graphUse(mImpl->resources, texture->resourceView(),
        alMetalHasUsage(texture->descriptor().usage, ALMetalTextureUsage::shader_write)
            ? RP::Access::read_write : RP::Access::read, error)) return false;
    mImpl->flushPendingIndexed();
    [mImpl->encoder setVertexTexture:native_texture atIndex:index];
    mImpl->vertex_textures[index] = native_handle;
    return true;
}

bool ALMetalRenderEncoder::setFragmentTexture(std::uint32_t index, const ALMetalTexture* texture,
                                              std::string* error)
{
    if (!mImpl || mImpl->ended || !validBindingIndex(index, 128, "fragment texture", error)) return false;
    void* native_handle = texture ? texture->nativeHandle() : nullptr;
    if (mImpl->fragment_textures[index] == native_handle)
    {
        return true;
    }
    id<MTLTexture> native_texture = (__bridge id<MTLTexture>)native_handle;
    if (native_texture && texture->nativeDevice() != (__bridge void*)mImpl->device)
    {
        setError(error, "Metal fragment texture belongs to another device");
        return false;
    }
    if (texture && !graphUse(mImpl->resources, texture->resourceView(),
        alMetalHasUsage(texture->descriptor().usage, ALMetalTextureUsage::shader_write)
            ? RP::Access::read_write : RP::Access::read, error)) return false;
    mImpl->flushPendingIndexed();
    [mImpl->encoder setFragmentTexture:native_texture atIndex:index];
    mImpl->fragment_textures[index] = native_handle;
    return true;
}

bool ALMetalRenderEncoder::setFragmentTextureLinear(std::uint32_t index,
                                                    const ALMetalTexture* texture,
                                                    std::string* error)
{
    if (!mImpl || mImpl->ended ||
        !validBindingIndex(index, 128, "fragment texture", error))
    {
        return false;
    }
    void* native_handle = texture ? texture->nativeLinearHandle() : nullptr;
    if (texture && !native_handle)
    {
        setError(error, "Metal could not provide the linear fragment texture view");
        return false;
    }
    if (mImpl->fragment_textures[index] == native_handle)
    {
        return true;
    }
    id<MTLTexture> native_texture = (__bridge id<MTLTexture>)native_handle;
    if (native_texture && texture->nativeDevice() != (__bridge void*)mImpl->device)
    {
        setError(error, "Metal fragment texture belongs to another device");
        return false;
    }
    if (texture && !graphUse(mImpl->resources, texture->resourceView(),
        alMetalHasUsage(texture->descriptor().usage, ALMetalTextureUsage::shader_write)
            ? RP::Access::read_write : RP::Access::read, error)) return false;
    mImpl->flushPendingIndexed();
    [mImpl->encoder setFragmentTexture:native_texture atIndex:index];
    mImpl->fragment_textures[index] = native_handle;
    return true;
}

bool ALMetalRenderEncoder::setVertexSampler(std::uint32_t index, const ALMetalSamplerState* sampler,
                                            std::string* error)
{
    if (!mImpl || mImpl->ended ||
        !validBindingIndex(index, 16, "vertex sampler", error))
    {
        return false;
    }
    if (sampler && !sampler->mImpl)
    {
        setError(error, "Metal vertex sampler belongs to another device");
        return false;
    }
    void* native_handle = sampler ? sampler->nativeHandle() : nullptr;
    if (mImpl->vertex_samplers[index] == native_handle)
    {
        return true;
    }
    id<MTLSamplerState> native_sampler = (__bridge id<MTLSamplerState>)native_handle;
    if (sampler && sampler->mImpl->device != mImpl->device)
    {
        setError(error, "Metal vertex sampler belongs to another device");
        return false;
    }
    mImpl->flushPendingIndexed();
    [mImpl->encoder setVertexSamplerState:native_sampler atIndex:index];
    mImpl->vertex_samplers[index] = native_handle;
    return true;
}

bool ALMetalRenderEncoder::setFragmentSampler(std::uint32_t index, const ALMetalSamplerState* sampler,
                                              std::string* error)
{
    if (!mImpl || mImpl->ended ||
        !validBindingIndex(index, 16, "fragment sampler", error))
    {
        return false;
    }
    if (sampler && !sampler->mImpl)
    {
        setError(error, "Metal fragment sampler belongs to another device");
        return false;
    }
    void* native_handle = sampler ? sampler->nativeHandle() : nullptr;
    if (mImpl->fragment_samplers[index] == native_handle)
    {
        return true;
    }
    id<MTLSamplerState> native_sampler = (__bridge id<MTLSamplerState>)native_handle;
    if (sampler && sampler->mImpl->device != mImpl->device)
    {
        setError(error, "Metal fragment sampler belongs to another device");
        return false;
    }
    mImpl->flushPendingIndexed();
    [mImpl->encoder setFragmentSamplerState:native_sampler atIndex:index];
    mImpl->fragment_samplers[index] = native_handle;
    return true;
}

bool ALMetalRenderEncoder::setViewport(const ALMetalViewport& viewport, std::string* error)
{
    if (!mImpl || mImpl->ended || viewport.width <= 0.0 || viewport.height <= 0.0 ||
        viewport.near_depth < 0.0 || viewport.far_depth > 1.0 || viewport.near_depth > viewport.far_depth)
    {
        setError(error, "Metal viewport has invalid dimensions or depth range");
        return false;
    }
    if (mImpl->viewport && mImpl->viewport->x == viewport.x &&
        mImpl->viewport->y == viewport.y && mImpl->viewport->width == viewport.width &&
        mImpl->viewport->height == viewport.height &&
        mImpl->viewport->near_depth == viewport.near_depth &&
        mImpl->viewport->far_depth == viewport.far_depth)
    {
        return true;
    }
    mImpl->flushPendingIndexed();
    [mImpl->encoder setViewport:MTLViewport{viewport.x, viewport.y, viewport.width, viewport.height,
                                            viewport.near_depth, viewport.far_depth}];
    mImpl->viewport = viewport;
    return true;
}

bool ALMetalRenderEncoder::setScissor(const ALMetalScissorRect& scissor, std::string* error)
{
    if (!mImpl || mImpl->ended || scissor.width == 0 || scissor.height == 0)
    {
        setError(error, "Metal scissor rectangle has zero area");
        return false;
    }
    if (mImpl->scissor && mImpl->scissor->x == scissor.x &&
        mImpl->scissor->y == scissor.y && mImpl->scissor->width == scissor.width &&
        mImpl->scissor->height == scissor.height)
    {
        return true;
    }
    mImpl->flushPendingIndexed();
    [mImpl->encoder setScissorRect:MTLScissorRect{scissor.x, scissor.y, scissor.width, scissor.height}];
    mImpl->scissor = scissor;
    return true;
}

bool ALMetalRenderEncoder::setCullMode(ALMetalCullMode mode, std::string* error)
{
    if (!mImpl || mImpl->ended)
    {
        setError(error, "Metal render encoder has ended");
        return false;
    }
    if (mImpl->cull_mode == mode)
    {
        return true;
    }
    mImpl->flushPendingIndexed();
    [mImpl->encoder setCullMode:cullMode(mode)];
    mImpl->cull_mode = mode;
    return true;
}

bool ALMetalRenderEncoder::setTriangleFillMode(
    ALMetalTriangleFillMode mode, std::string* error)
{
    if (!mImpl || mImpl->ended)
    {
        setError(error, "Metal render encoder has ended");
        return false;
    }
    if (mImpl->fill_mode == mode)
    {
        return true;
    }
    mImpl->flushPendingIndexed();
    [mImpl->encoder setTriangleFillMode:triangleFillMode(mode)];
    mImpl->fill_mode = mode;
    return true;
}

bool ALMetalRenderEncoder::setFrontFacingWinding(ALMetalWinding value, std::string* error)
{
    if (!mImpl || mImpl->ended)
    {
        setError(error, "Metal render encoder has ended");
        return false;
    }
    if (mImpl->front_winding == value)
    {
        return true;
    }
    mImpl->flushPendingIndexed();
    [mImpl->encoder setFrontFacingWinding:winding(value)];
    mImpl->front_winding = value;
    return true;
}

bool ALMetalRenderEncoder::setDepthClipMode(
    ALMetalDepthClipMode mode, std::string* error)
{
    if (!mImpl || mImpl->ended)
    {
        setError(error, "Metal render encoder has ended");
        return false;
    }
    if (mImpl->depth_clip_mode == mode)
    {
        return true;
    }
    mImpl->flushPendingIndexed();
    [mImpl->encoder setDepthClipMode:
        mode == ALMetalDepthClipMode::clamp
            ? MTLDepthClipModeClamp : MTLDepthClipModeClip];
    mImpl->depth_clip_mode = mode;
    return true;
}

bool ALMetalRenderEncoder::setDepthBias(float constant_bias,
                                        float slope_scale,
                                        float clamp,
                                        std::string* error)
{
    if (!mImpl || mImpl->ended || !std::isfinite(constant_bias) ||
        !std::isfinite(slope_scale) || !std::isfinite(clamp) || clamp < 0.f)
    {
        setError(error, "Metal depth bias is invalid or encoder has ended");
        return false;
    }
    const std::array<float, 3> bias = {constant_bias, slope_scale, clamp};
    if (mImpl->depth_bias == bias)
    {
        return true;
    }
    mImpl->flushPendingIndexed();
    [mImpl->encoder setDepthBias:constant_bias
                      slopeScale:slope_scale
                            clamp:clamp];
    mImpl->depth_bias = bias;
    return true;
}

bool ALMetalRenderEncoder::setVisibilityResultMode(
    ALMetalVisibilityResultMode mode,
    std::size_t offset,
    std::string* error)
{
    if (!mImpl || mImpl->ended ||
        (mode != ALMetalVisibilityResultMode::disabled &&
         offset % sizeof(std::uint64_t) != 0))
    {
        setError(error,
                 "Metal visibility result offset is unaligned or encoder has ended");
        return false;
    }
    mImpl->flushPendingIndexed();
    if (mImpl->visibility_mode == mode && mImpl->visibility_offset == offset)
    {
        return true;
    }
    MTLVisibilityResultMode native_mode = MTLVisibilityResultModeDisabled;
    switch (mode)
    {
        case ALMetalVisibilityResultMode::disabled:
            break;
        case ALMetalVisibilityResultMode::boolean:
            native_mode = MTLVisibilityResultModeBoolean;
            break;
        case ALMetalVisibilityResultMode::counting:
            native_mode = MTLVisibilityResultModeCounting;
            break;
    }
    [mImpl->encoder setVisibilityResultMode:native_mode
                                     offset:offset];
    mImpl->visibility_mode = mode;
    mImpl->visibility_offset = offset;
    return true;
}

bool ALMetalRenderEncoder::setTessellationFactorBuffer(const ALMetalBuffer& buffer,
                                                        std::size_t offset,
                                                        std::size_t instance_stride,
                                                        std::string* error)
{
    if (!mImpl || mImpl->ended || !mImpl->pipeline_set || !mImpl->tessellation_enabled ||
        offset >= buffer.length() || offset % 4 != 0 || instance_stride % 4 != 0)
    {
        setError(error, "Metal tessellation factors require an active tessellation pipeline and 4-byte-aligned range");
        return false;
    }
    id<MTLBuffer> native_buffer = (__bridge id<MTLBuffer>)buffer.nativeHandle();
    if (!native_buffer || native_buffer.device != mImpl->device)
    {
        setError(error, "Metal tessellation factor buffer belongs to another device");
        return false;
    }
    if (!graphUse(mImpl->resources, buffer.resourceView(), RP::Access::read, error)) return false;
    mImpl->flushPendingIndexed();
    [mImpl->encoder setTessellationFactorBuffer:native_buffer
                                          offset:offset
                                  instanceStride:instance_stride];
    mImpl->tessellation_factor_buffer_set = true;
    return true;
}

bool ALMetalRenderEncoder::setTessellationFactorScale(float scale, std::string* error)
{
    if (!mImpl || mImpl->ended || !mImpl->pipeline_set || !mImpl->tessellation_enabled ||
        !std::isnormal(scale) || scale <= 0.f)
    {
        setError(error, "Metal tessellation factor scale requires an active pipeline and a positive normal value");
        return false;
    }
    mImpl->flushPendingIndexed();
    [mImpl->encoder setTessellationFactorScale:scale];
    return true;
}

bool ALMetalRenderEncoder::setIndexedTriangleJoining(bool enabled,
                                                       std::string* error)
{
    if (!mImpl || mImpl->ended)
    {
        setError(error, "Metal indexed triangle joining requires an active encoder");
        return false;
    }
    if (mImpl->indexed_triangle_joining != enabled)
    {
        mImpl->flushPendingIndexed();
        mImpl->indexed_triangle_joining = enabled;
    }
    return true;
}

bool ALMetalRenderEncoder::draw(ALMetalPrimitiveType primitive, std::uint32_t vertex_start,
                                std::uint32_t vertex_count, std::uint32_t instance_count,
                                std::string* error)
{
    if (!mImpl || mImpl->ended || !mImpl->pipeline_set || mImpl->tessellation_enabled ||
        vertex_count == 0 || instance_count == 0)
    {
        setError(error, "Metal draw requires an active encoder, pipeline, vertices and instances");
        return false;
    }
    mImpl->flushPendingIndexed();
    [mImpl->encoder drawPrimitives:primitiveType(primitive)
                       vertexStart:vertex_start
                       vertexCount:vertex_count
                     instanceCount:instance_count];
    if (mImpl->count_draws) ++mImpl->encoded_draws;
    mImpl->recordDirect(1, std::uint64_t(vertex_count) * instance_count);
    return true;
}

bool ALMetalRenderEncoder::drawIndexed(ALMetalPrimitiveType primitive, std::uint32_t index_count,
                                       ALMetalIndexType index_type, const ALMetalBuffer& index_buffer,
                                       std::size_t index_buffer_offset, std::uint32_t instance_count,
                                       std::string* error)
{
    const std::size_t index_size = index_type == ALMetalIndexType::uint16 ? 2 : 4;
    if (!mImpl || mImpl->ended || !mImpl->pipeline_set || mImpl->tessellation_enabled ||
        index_count == 0 || instance_count == 0 ||
        index_buffer_offset > index_buffer.length() ||
        static_cast<std::size_t>(index_count) > (index_buffer.length() - index_buffer_offset) / index_size)
    {
        setError(error, "Metal indexed draw has invalid state or index range");
        return false;
    }
    if (!mImpl->useIndexRead(index_buffer.resourceView(), error)) return false;
    id<MTLBuffer> native_buffer = (__bridge id<MTLBuffer>)index_buffer.nativeHandle();
    if (!native_buffer || index_buffer.nativeDevice() != (__bridge void*)mImpl->device)
    {
        setError(error, "Metal index buffer belongs to another device");
        return false;
    }
    // Still validate each logical request before queueing. Admission belongs
    // to the caller: immutable inputs and no shader draw-boundary side effects.
    if (mImpl->indexed_triangle_joining &&
        primitive == ALMetalPrimitiveType::triangle && instance_count == 1 &&
        index_count % 3 == 0 &&
        (!mImpl->visibility_mode ||
         *mImpl->visibility_mode == ALMetalVisibilityResultMode::disabled))
    {
        const std::size_t pending_bytes =
            static_cast<std::size_t>(mImpl->pending_index_count) * index_size;
        if (mImpl->pending_index_buffer == native_buffer &&
            mImpl->pending_index_type == index_type &&
            mImpl->pending_index_offset <=
                std::numeric_limits<std::size_t>::max() - pending_bytes &&
            index_buffer_offset == mImpl->pending_index_offset + pending_bytes &&
            index_count <= std::numeric_limits<std::uint32_t>::max() -
                mImpl->pending_index_count)
        {
            mImpl->pending_index_count += index_count;
            return true;
        }
        mImpl->flushPendingIndexed();
        mImpl->pending_index_buffer = native_buffer;
        mImpl->pending_index_type = index_type;
        mImpl->pending_index_offset = index_buffer_offset;
        mImpl->pending_index_count = index_count;
        return true;
    }
    mImpl->flushPendingIndexed();
    [mImpl->encoder drawIndexedPrimitives:primitiveType(primitive)
                               indexCount:index_count
                                indexType:index_type == ALMetalIndexType::uint16 ? MTLIndexTypeUInt16 : MTLIndexTypeUInt32
                              indexBuffer:native_buffer
                        indexBufferOffset:index_buffer_offset
                            instanceCount:instance_count];
    if (mImpl->count_draws) ++mImpl->encoded_draws;
    mImpl->recordDirect(1, std::uint64_t(index_count) * instance_count);
    return true;
}

bool ALMetalRenderEncoder::drawIndexedWithBaseInstance(ALMetalPrimitiveType primitive,
    std::uint32_t index_count, ALMetalIndexType index_type,
    const ALMetalBuffer& index_buffer, std::size_t index_buffer_offset,
    std::uint32_t base_instance, std::string* error)
{
    const std::size_t index_size = index_type == ALMetalIndexType::uint16 ? 2 : 4;
    if (!mImpl || mImpl->ended || !mImpl->pipeline_set || mImpl->tessellation_enabled ||
        index_count == 0 || index_buffer_offset > index_buffer.length() ||
        static_cast<std::size_t>(index_count) > (index_buffer.length() - index_buffer_offset) / index_size)
    {
        setError(error, "Metal source-row draw has invalid state or index range");
        return false;
    }
    if (!mImpl->useIndexRead(index_buffer.resourceView(), error)) return false;
    id<MTLBuffer> native_buffer = (__bridge id<MTLBuffer>)index_buffer.nativeHandle();
    if (!native_buffer || index_buffer.nativeDevice() != (__bridge void*)mImpl->device)
    {
        setError(error, "Metal source-row index buffer belongs to another device");
        return false;
    }
    // Source ID and bank/root identity are shader inputs. Emit this draw at
    // its original boundary rather than reuse the ordinary pending join key.
    mImpl->flushPendingIndexed();
    [mImpl->encoder drawIndexedPrimitives:primitiveType(primitive)
                               indexCount:index_count
                                indexType:index_type == ALMetalIndexType::uint16 ? MTLIndexTypeUInt16 : MTLIndexTypeUInt32
                              indexBuffer:native_buffer
                        indexBufferOffset:index_buffer_offset
                            instanceCount:1
                               baseVertex:0
                             baseInstance:base_instance];
    if (mImpl->count_draws) ++mImpl->encoded_draws;
    mImpl->recordDirect(1, index_count);
    return true;
}

bool ALMetalRenderEncoder::drawIndexedIndirect(ALMetalPrimitiveType primitive,
    ALMetalIndexType index_type, const ALMetalBuffer& index_buffer,
    std::size_t index_buffer_offset, const ALMetalBuffer& arguments,
    std::size_t argument_offset, std::uint32_t maximum_index_count, std::string* error)
{
    constexpr std::size_t argument_size = 5 * sizeof(std::uint32_t);
    const std::size_t index_size = index_type == ALMetalIndexType::uint16 ? 2 : 4;
    if (!mImpl || mImpl->ended || !mImpl->pipeline_set || mImpl->tessellation_enabled ||
        !maximum_index_count || index_buffer_offset % index_size || argument_offset % 4 ||
        (index_type != ALMetalIndexType::uint16 && index_type != ALMetalIndexType::uint32) ||
        index_buffer_offset > index_buffer.length() ||
        maximum_index_count > (index_buffer.length() - index_buffer_offset) / index_size ||
        argument_offset > arguments.length() || argument_size > arguments.length() - argument_offset)
    {
        setError(error, "Metal indexed indirect draw has invalid state or admitted range");
        return false;
    }
    if (!mImpl->useIndexRead(index_buffer.resourceView(), error) ||
        !graphUse(mImpl->resources, arguments.resourceView(), RP::Access::read, error)) return false;
    id<MTLBuffer> native_indices = (__bridge id<MTLBuffer>)index_buffer.nativeHandle();
    id<MTLBuffer> native_arguments = (__bridge id<MTLBuffer>)arguments.nativeHandle();
    if (!native_indices || !native_arguments || native_indices.device != mImpl->device ||
        native_arguments.device != mImpl->device)
    {
        setError(error, "Metal indexed indirect buffers belong to another device");
        return false;
    }
    mImpl->flushPendingIndexed();
    [mImpl->encoder drawIndexedPrimitives:primitiveType(primitive)
        indexType:index_type == ALMetalIndexType::uint16 ? MTLIndexTypeUInt16 : MTLIndexTypeUInt32
        indexBuffer:native_indices indexBufferOffset:index_buffer_offset
        indirectBuffer:native_arguments indirectBufferOffset:argument_offset];
    // encoded_draws counts this submitted draw command, while RenderInfo
    // marks the GPU-selected actual draw/element counts unknown without readback.
    if (mImpl->count_draws) ++mImpl->encoded_draws;
    mImpl->render_info.draw_calls_known = false;
    mImpl->render_info.input_elements_known = false;
    Impl::addCount(mImpl->render_info.indirect_submissions, 1, mImpl->render_info.draw_calls_known);
    return true;
}

bool ALMetalRenderEncoder::drawPatches(std::uint32_t control_point_count,
                                       std::uint32_t patch_start,
                                       std::uint32_t patch_count,
                                       std::uint32_t instance_count,
                                       std::uint32_t base_instance,
                                       std::string* error)
{
    if (!mImpl || mImpl->ended || !mImpl->pipeline_set || !mImpl->tessellation_enabled ||
        !mImpl->tessellation_factor_buffer_set || control_point_count == 0 ||
        control_point_count > 32 || patch_count == 0 || instance_count == 0)
    {
        setError(error, "Metal patch draw has invalid tessellation state or dimensions");
        return false;
    }
    mImpl->flushPendingIndexed();
    [mImpl->encoder drawPatches:control_point_count
                     patchStart:patch_start
                     patchCount:patch_count
               patchIndexBuffer:nil
         patchIndexBufferOffset:0
                  instanceCount:instance_count
                   baseInstance:base_instance];
    if (mImpl->count_draws) ++mImpl->encoded_draws;
    const auto patch_elements = std::uint64_t(control_point_count) * patch_count;
    const bool elements_known = patch_elements <=
        std::numeric_limits<std::uint64_t>::max() / instance_count;
    mImpl->recordDirect(1, elements_known ? patch_elements * instance_count :
        std::numeric_limits<std::uint64_t>::max(), elements_known);
    return true;
}

bool ALMetalRenderEncoder::end(std::string* error)
{
    if (!mImpl || mImpl->ended)
    {
        setError(error, "Metal render encoder already ended");
        return false;
    }
    mImpl->flushPendingIndexed();
    [mImpl->encoder endEncoding];
    mImpl->publishCounts();
    mImpl->ended = true;
    if (mImpl->resources && !mImpl->resources->endPass(mImpl->resource_pass))
    { mImpl->resources->invalidate(); return false; }
    mImpl->declaration_identity.reset();
    return true;
}

std::shared_ptr<const void> ALMetalRenderEncoder::declarationIdentity(bool create)
{
    if(!mImpl || mImpl->ended || !mImpl->encoder)return {};
    if(create && !mImpl->declaration_identity)
        mImpl->declaration_identity=std::make_shared<const std::uint8_t>(0);
    return mImpl->declaration_identity;
}

void* ALMetalRenderEncoder::nativeHandleForResources() const noexcept
{
    if (mImpl && mImpl->resources) mImpl->resources->markOpaque();
    return mImpl && !mImpl->ended ? (__bridge void*)mImpl->encoder : nullptr;
}

bool ALMetalRenderEncoder::declareResourceUse(const RP::View& view, RP::Access access, std::string* error)
{
    if (!mImpl || mImpl->ended) return false;
    return graphUse(mImpl->resources, view, access, error);
}

void* ALMetalRenderEncoder::nativeHandleForDeclaredResources() const noexcept
{
    if (!mImpl || mImpl->ended) return nullptr;
    if (mImpl->resources)
    {
        const auto state = mImpl->resources->stats();
        if (!state.valid || state.retired || state.active_pass != mImpl->resource_pass) return nullptr;
    }
    // A declared native draw has the same ordering boundary as the legacy
    // indirect bridge: emit earlier joined draws before native state changes.
    mImpl->flushPendingIndexed();
    mImpl->indexed_triangle_joining = false;
    return (__bridge void*)mImpl->encoder;
}

const void* ALMetalRenderEncoder::nativeCommandBufferIdentity() const noexcept
{ return mImpl ? mImpl->command_buffer : nullptr; }

void* ALMetalRenderEncoder::nativeHandleForOpaqueResources() const noexcept
{
    if (!mImpl || mImpl->ended) return nullptr;
    if (mImpl->resources) mImpl->resources->markOpaque();
    return nativeHandleForDeclaredResources();
}

void* ALMetalRenderEncoder::nativeHandleForIndirect() const noexcept
{
    if (mImpl && mImpl->resources) mImpl->resources->markOpaque();
    if (mImpl && !mImpl->ended)
    {
        mImpl->flushPendingIndexed();
        mImpl->indexed_triangle_joining = false;
    }
    return mImpl && !mImpl->ended
        ? (__bridge void*)mImpl->encoder : nullptr;
}

void* ALMetalRenderEncoder::nativeDeviceForIndirect() const noexcept
{
    return mImpl ? (__bridge void*)mImpl->device : nullptr;
}

void* ALMetalRenderEncoder::nativeCommandBufferForIndirect() const noexcept
{
    if (mImpl && mImpl->resources) mImpl->resources->markOpaque();
    return mImpl ? mImpl->command_buffer : nullptr;
}

bool ALMetalRenderEncoder::canExecuteIndirect() const noexcept
{
    return mImpl && !mImpl->ended && mImpl->pipeline_set &&
        mImpl->indirect_pipeline && !mImpl->tessellation_enabled;
}

bool ALMetalRenderEncoder::canExecuteStaticDraws() const noexcept
{
    return mImpl && !mImpl->ended && mImpl->pipeline_set &&
        !mImpl->tessellation_enabled;
}

void ALMetalRenderEncoder::invalidateIndirectBufferBindings() noexcept
{
    if (!mImpl) return;
    if (!mImpl->ended) mImpl->flushPendingIndexed();
    mImpl->indexed_triangle_joining = false;
    mImpl->vertex_buffers.fill({});
    mImpl->fragment_buffers.fill({});
}

void ALMetalRenderEncoder::recordPrevalidatedDraws(
    std::uint32_t count, std::uint64_t input_elements) noexcept
{
    if (mImpl && !mImpl->ended)
    {
        mImpl->flushPendingIndexed();
        mImpl->indexed_triangle_joining = false;
    }
    if (!mImpl || mImpl->ended) return;
    if (mImpl->count_draws) mImpl->encoded_draws += count;
    mImpl->recordDirect(count, input_elements);
}

void ALMetalRenderEncoder::recordIndirectSubmission(std::uint32_t command_slots) noexcept
{
    if (!mImpl || mImpl->ended) return;
    mImpl->flushPendingIndexed();
    mImpl->indexed_triangle_joining = false;
    // Preserve the independent benchmark collector's populated-range census.
    if (mImpl->count_draws) mImpl->encoded_draws += command_slots;
    if (mImpl->render_info_epoch == 0) return;
    auto& counts = mImpl->render_info;
    counts.draw_calls_known = counts.input_elements_known = false;
    Impl::addCount(counts.indirect_submissions, 1, counts.draw_calls_known);
    Impl::addCount(counts.indirect_command_slots, command_slots, counts.draw_calls_known);
}

struct ALMetalComputeEncoder::Impl
{
    std::shared_ptr<RP::Command> resources;
    std::uint64_t resource_pass = 0;
    id<MTLDevice> device = nil;
    id<MTLComputeCommandEncoder> encoder = nil;
    id<MTLComputePipelineState> pipeline = nil;
    std::unique_ptr<ALMetalStageTimingWindow::PreparedPass> timed_pass;
    bool ended = false;
};

ALMetalComputeEncoder::ALMetalComputeEncoder(std::unique_ptr<Impl> impl)
: mImpl(std::move(impl))
{
}

ALMetalComputeEncoder::~ALMetalComputeEncoder()
{
    if (mImpl && mImpl->encoder && !mImpl->ended)
    {
        [mImpl->encoder endEncoding];
        mImpl->ended = true;
        if (mImpl->resources && !mImpl->resources->endPass(mImpl->resource_pass))
            mImpl->resources->invalidate();
    }
}

std::unique_ptr<ALMetalComputeEncoder> ALMetalComputeEncoder::begin(
    ALMetalCommandBuffer& command_buffer,
    const std::string& label,
    std::string* error)
{
    @autoreleasepool
    {
        if (command_buffer.isCommitted() || !command_buffer.nativeHandleForEncoding())
        {
            setError(error, "Metal compute encoding requires an uncommitted command buffer");
            return nullptr;
        }
        ResourcePassGuard resource_guard{&command_buffer};
        if (!command_buffer.beginResourcePass(RP::Pass::compute, resource_guard.pass, error)) return nullptr;
        id<MTLCommandBuffer> command = (__bridge id<MTLCommandBuffer>)command_buffer.nativeHandleForEncoding();
        std::unique_ptr<ALMetalStageTimingWindow::PreparedPass> timed_pass;
        if (const auto* scope = ALMetalStageTimingScope::current(); scope && scope->window())
        {
            try
            {
                timed_pass = scope->window()->prepareCompute(command_buffer,
                    {scope->frame(), scope->viewKind(), scope->face(), label});
            }
            catch (...) { timed_pass.reset(); }
        }
        id<MTLComputeCommandEncoder> encoder = nil;
        if (timed_pass)
        {
            @try
            {
                if (void* handle = timed_pass->consume(command_buffer))
                    encoder = [command computeCommandEncoderWithDescriptor:
                        (__bridge MTLComputePassDescriptor*)handle];
            }
            @catch (NSException*) {}
            if (!encoder) { timed_pass->abandon(); timed_pass.reset(); }
        }
        if (!encoder) encoder = [command computeCommandEncoder];
        if (!encoder)
        {
            setError(error, "Metal command buffer could not create a compute encoder");
            return nullptr;
        }
        if (NSString* native_label = toNSString(label)) encoder.label = native_label;
        auto impl = std::make_unique<Impl>();
        impl->device = (__bridge id<MTLDevice>)command_buffer.nativeDevice();
        impl->encoder = encoder;
        impl->resources = command_buffer.resourceUsePlan();
        impl->resource_pass = resource_guard.pass;
        resource_guard.command = nullptr;
        impl->timed_pass = std::move(timed_pass);
        return std::unique_ptr<ALMetalComputeEncoder>(new ALMetalComputeEncoder(std::move(impl)));
    }
}

bool ALMetalComputeEncoder::setPipeline(const ALMetalComputePipeline& pipeline, std::string* error)
{
    if (!mImpl || mImpl->ended || !pipeline.mImpl || pipeline.mImpl->device != mImpl->device)
    {
        setError(error, "Metal compute pipeline is unavailable or belongs to another device");
        return false;
    }
    [mImpl->encoder setComputePipelineState:pipeline.mImpl->state];
    mImpl->pipeline = pipeline.mImpl->state;
    if (mImpl->timed_pass) mImpl->timed_pass->recordPipeline({}, {}, pipeline.mImpl->function,
        reinterpret_cast<std::uintptr_t>(pipeline.nativeHandle()));
    return true;
}

bool ALMetalComputeEncoder::setBuffer(std::uint32_t index, const ALMetalBuffer& buffer,
                                      std::size_t offset, std::string* error)
{
    if (!mImpl || mImpl->ended || !validBindingIndex(index, 31, "compute buffer", error) ||
        offset >= buffer.length())
    {
        if (offset >= buffer.length()) setError(error, "Metal compute buffer offset is out of range");
        return false;
    }
    id<MTLBuffer> native_buffer = (__bridge id<MTLBuffer>)buffer.nativeHandle();
    if (!native_buffer || native_buffer.device != mImpl->device)
    {
        setError(error, "Metal compute buffer belongs to another device");
        return false;
    }
    if (!graphUse(mImpl->resources, buffer.resourceView(), RP::Access::read_write, error)) return false;
    [mImpl->encoder setBuffer:native_buffer offset:offset atIndex:index];
    return true;
}

bool ALMetalComputeEncoder::setBytes(std::uint32_t index, const void* bytes, std::size_t length,
                                     std::string* error)
{
    if (!mImpl || mImpl->ended || !bytes || length == 0 || length > 4096 ||
        !validBindingIndex(index, 31, "compute bytes", error))
    {
        if (!bytes || length == 0 || length > 4096) setError(error, "Metal inline compute data must be 1...4096 bytes");
        return false;
    }
    [mImpl->encoder setBytes:bytes length:length atIndex:index];
    return true;
}

bool ALMetalComputeEncoder::setTexture(std::uint32_t index, const ALMetalTexture* texture,
                                       std::string* error)
{
    if (!mImpl || mImpl->ended || !validBindingIndex(index, 128, "compute texture", error)) return false;
    id<MTLTexture> native_texture = texture ? (__bridge id<MTLTexture>)texture->nativeHandle() : nil;
    if (native_texture && native_texture.device != mImpl->device)
    {
        setError(error, "Metal compute texture belongs to another device");
        return false;
    }
    if (texture && !graphUse(mImpl->resources, texture->resourceView(),
        alMetalHasUsage(texture->descriptor().usage, ALMetalTextureUsage::shader_write)
            ? RP::Access::read_write : RP::Access::read, error)) return false;
    [mImpl->encoder setTexture:native_texture atIndex:index];
    return true;
}

bool ALMetalComputeEncoder::setSampler(std::uint32_t index, const ALMetalSamplerState* sampler,
                                       std::string* error)
{
    if (!mImpl || mImpl->ended || !validBindingIndex(index, 16, "compute sampler", error) ||
        (sampler && (!sampler->mImpl || sampler->mImpl->device != mImpl->device)))
    {
        if (sampler && (!sampler->mImpl || sampler->mImpl->device != mImpl->device))
            setError(error, "Metal compute sampler belongs to another device");
        return false;
    }
    [mImpl->encoder setSamplerState:sampler ? sampler->mImpl->state : nil atIndex:index];
    return true;
}

bool ALMetalComputeEncoder::dispatch(std::uint32_t width, std::uint32_t height, std::uint32_t depth,
                                     std::uint32_t threads_per_group_width,
                                     std::uint32_t threads_per_group_height,
                                     std::uint32_t threads_per_group_depth,
                                     std::string* error)
{
    if (!mImpl || mImpl->ended || !mImpl->pipeline ||
        width == 0 || height == 0 || depth == 0 ||
        threads_per_group_width == 0 || threads_per_group_height == 0 || threads_per_group_depth == 0)
    {
        setError(error, "Metal compute dispatch requires a pipeline and non-zero dimensions");
        return false;
    }
    const std::uint64_t total_threads = static_cast<std::uint64_t>(threads_per_group_width) *
                                        threads_per_group_height * threads_per_group_depth;
    if (total_threads > mImpl->pipeline.maxTotalThreadsPerThreadgroup)
    {
        setError(error, "Metal compute threadgroup exceeds the pipeline limit");
        return false;
    }
    [mImpl->encoder dispatchThreads:MTLSizeMake(width, height, depth)
              threadsPerThreadgroup:MTLSizeMake(threads_per_group_width,
                                                threads_per_group_height,
                                                threads_per_group_depth)];
    return true;
}

bool ALMetalComputeEncoder::end(std::string* error)
{
    if (!mImpl || mImpl->ended)
    {
        setError(error, "Metal compute encoder already ended");
        return false;
    }
    [mImpl->encoder endEncoding];
    mImpl->ended = true;
    if (mImpl->resources && !mImpl->resources->endPass(mImpl->resource_pass))
    { mImpl->resources->invalidate(); return false; }
    return true;
}

void* ALMetalComputeEncoder::nativeHandleForResources() const noexcept
{
    if (mImpl && mImpl->resources) mImpl->resources->markOpaque();
    return mImpl && !mImpl->ended ? (__bridge void*)mImpl->encoder : nullptr;
}

bool ALMetalComputeEncoder::declareResourceUse(const RP::View& view, RP::Access access, std::string* error)
{
    if (!mImpl || mImpl->ended) return false;
    return graphUse(mImpl->resources, view, access, error);
}

void* ALMetalComputeEncoder::nativeHandleForDeclaredResources() const noexcept
{
    if (!mImpl || mImpl->ended) return nullptr;
    if (mImpl->resources)
    {
        const auto state = mImpl->resources->stats();
        if (!state.valid || state.retired || state.active_pass != mImpl->resource_pass) return nullptr;
    }
    return (__bridge void*)mImpl->encoder;
}

void* ALMetalComputeEncoder::nativeHandleForOpaqueResources() const noexcept
{
    if (!mImpl || mImpl->ended) return nullptr;
    if (mImpl->resources) mImpl->resources->markOpaque();
    return nativeHandleForDeclaredResources();
}
