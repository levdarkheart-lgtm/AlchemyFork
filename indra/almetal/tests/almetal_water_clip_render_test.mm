/**
 * @file almetal_water_clip_render_test.mm
 * @brief Production shiny/fullbright water-side scalar and retained skin scope.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include <dispatch/dispatch.h>
#include "../almetalworld.h"
#include "../almetalworlddraws.h"
#include "../almetalwaterclip.h"
#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>

namespace
{
constexpr unsigned extent = 64, pixel_count = extent * extent;
struct alignas(16) F4 { float x, y, z, w; };
struct alignas(16) U4 { std::uint32_t x, y, z, w; };
struct alignas(16) ShinyWaterConstants
{
    ALMetalWorldViewMatrices view;
    U4 config{1, 1, 0, 0};
    F4 wind{}, sine{}, gravity{}, cloth{}, mirror{0, 0, 0, 1}, source_plane{};
};
static_assert(sizeof(ShinyWaterConstants) == 400);
static_assert(offsetof(ShinyWaterConstants, config) == 288);
static_assert(offsetof(ShinyWaterConstants, source_plane) == 384);
static_assert(sizeof(ALMetalWorldAlphaEnvironment) == 336);
using Matrix = std::array<double, 16>;
using Point = std::array<double, 4>;
using Screen = std::array<double, 2>;

Matrix unit()
{
    Matrix m{}; m[0] = m[5] = m[10] = m[15] = 1.; return m;
}
Matrix product(const Matrix& a, const Matrix& b)
{
    Matrix result{};
    for (unsigned c = 0; c < 4; ++c)
        for (unsigned r = 0; r < 4; ++r)
            for (unsigned k = 0; k < 4; ++k)
                result[c * 4 + r] += a[k * 4 + r] * b[c * 4 + k];
    return result;
}
Point project(const float* matrix, Point p)
{
    Point result{};
    for (unsigned c = 0; c < 4; ++c)
        for (unsigned r = 0; r < 4; ++r)
            result[r] += double(matrix[c * 4 + r]) * p[c];
    return result;
}
Screen screen(const Point& clip)
{
    // The production vertex negates clip Y; native stored rows therefore
    // follow the viewer's original clip Y rather than Metal's Y-up NDC.
    return {(clip[0] / clip[3] + 1.) * extent / 2.,
            (clip[1] / clip[3] + 1.) * extent / 2.};
}
double edge(Screen a, Screen b, Screen p)
{
    return ((b[0] - a[0]) * (p[1] - a[1]) -
            (b[1] - a[1]) * (p[0] - a[0])) /
           std::hypot(b[0] - a[0], b[1] - a[1]);
}

struct WaterScene
{
    static constexpr float height = 20.f;
    ShinyWaterConstants constants;
    std::array<F4, 4> points{{{-1, -1, height, 0}, {1, -1, height, 0},
                              {1, 1, height, 0}, {-1, 1, height, 0}}};
    explicit WaterScene(unsigned camera, bool jitter)
    {
        const double yaw = camera ? -.31 : .20, pitch = camera ? .27 : -.13;
        auto ry = unit(), rx = unit(), translated = unit();
        ry[0] = ry[10] = std::cos(yaw); ry[8] = std::sin(yaw); ry[2] = -ry[8];
        rx[5] = rx[10] = std::cos(pitch); rx[9] = -std::sin(pitch); rx[6] = -rx[9];
        // A camera below the agent water plane, looking toward increasing Z.
        translated[10] = -1.; translated[14] = 18.;
        const auto mv = product(product(rx, ry), translated);
        Matrix projection{};
        projection[0] = projection[5] = .9;
        projection[10] = .1 / 99.9; projection[11] = -1.; projection[14] = 10. / 99.9;
        const auto mvp = product(projection, mv);
        for (unsigned i = 0; i < 16; ++i)
        {
            constants.view.modelview[i] = float(mv[i]);
            constants.view.modelview_projection[i] = float(mvp[i]);
        }
        if (jitter)
            for (unsigned c = 0; c < 4; ++c)
            {
                constants.view.modelview_projection[c * 4] +=
                    .5f / extent * constants.view.modelview_projection[c * 4 + 3];
                constants.view.modelview_projection[c * 4 + 1] -=
                    (1.f / 3.f) / extent * constants.view.modelview_projection[c * 4 + 3];
            }
        for (unsigned i = 0; i < 3; ++i)
            constants.view.normal_matrix[i][i] = constants.view.rigged_normal_matrix[i][i] = 1.f;
        const float plane[4]{0.f, 0.f, 1.f, -height};
        float pulled[4]{};
        REQUIRE(alMetalSourceWaterClipPlane(nullptr, plane, pulled));
        std::memcpy(&constants.source_plane, pulled, sizeof(pulled));
    }
    std::array<Point, 4> clips() const
    {
        std::array<Point, 4> result;
        for (unsigned i = 0; i < 4; ++i)
        {
            result[i] = project(constants.view.modelview_projection,
                {points[i].x, points[i].y, points[i].z, 1.});
            REQUIRE(result[i][3] > 0.);
        }
        return result;
    }
};
struct WaterPixels
{
    std::array<std::uint8_t, pixel_count * 4> color{};
    std::array<float, pixel_count> depth{};
};
struct WaterGPU
{
    id<MTLDevice> device;
    id<MTLCommandQueue> queue;
    id<MTLRenderPipelineState> plain, skinned;
    id<MTLDepthStencilState> write, read_only;
    id<MTLTexture> color, depth, white;
    id<MTLBuffer> color_read, depth_read, indices;
    id<MTLSamplerState> sampling;

    WaterGPU()
    {
        NSString* production_path = nil;
#ifdef AL_METAL_BUILTIN_LIBRARY_PATH
        production_path = @AL_METAL_BUILTIN_LIBRARY_PATH;
#else
        FAIL("Water clip test requires an offline production metallib");
#endif
        device = MTLCreateSystemDefaultDevice(); REQUIRE(device);
        queue = [device newCommandQueue]; REQUIRE(queue);
        NSError* error = nil;
        auto library = [device newLibraryWithURL:[NSURL fileURLWithPath:production_path] error:&error];
        INFO((error ? error.localizedDescription.UTF8String : "production offline metallib"));
        REQUIRE(library);
        const auto pipeline = [&](NSString* vertex)
        {
            auto d = [MTLRenderPipelineDescriptor new];
            d.vertexFunction = [library newFunctionWithName:vertex]; REQUIRE(d.vertexFunction);
            d.fragmentFunction = [library newFunctionWithName:@"almetal_world_pre_water_fullbright_fragment"];
            REQUIRE(d.fragmentFunction);
            d.colorAttachments[0].pixelFormat = MTLPixelFormatRGBA8Unorm;
            d.depthAttachmentPixelFormat = MTLPixelFormatDepth32Float;
            auto p = [device newRenderPipelineStateWithDescriptor:d error:&error];
            INFO((error ? error.localizedDescription.UTF8String : "water clip pipeline")); REQUIRE(p); return p;
        };
        plain = pipeline(@"almetal_world_shiny_vertex");
        skinned = pipeline(@"almetal_world_shiny_skinned_vertex");
        auto ds = [MTLDepthStencilDescriptor new];
        ds.depthCompareFunction = MTLCompareFunctionGreaterEqual;
        ds.depthWriteEnabled = YES; write = [device newDepthStencilStateWithDescriptor:ds];
        ds.depthWriteEnabled = NO; read_only = [device newDepthStencilStateWithDescriptor:ds];
        REQUIRE(write); REQUIRE(read_only);
        auto td = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
            width:extent height:extent mipmapped:NO];
        td.storageMode = MTLStorageModePrivate; td.usage = MTLTextureUsageRenderTarget;
        color = [device newTextureWithDescriptor:td]; td.pixelFormat = MTLPixelFormatDepth32Float;
        depth = [device newTextureWithDescriptor:td]; REQUIRE(color); REQUIRE(depth);
        color_read = [device newBufferWithLength:pixel_count * 4 options:MTLResourceStorageModeShared];
        depth_read = [device newBufferWithLength:pixel_count * 4 options:MTLResourceStorageModeShared];
        REQUIRE(color_read); REQUIRE(depth_read);
        const std::uint16_t index_data[6]{0, 1, 2, 0, 2, 3};
        indices = [device newBufferWithBytes:index_data length:sizeof(index_data)
            options:MTLResourceStorageModeShared]; REQUIRE(indices);
        td = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm_sRGB
            width:1 height:1 mipmapped:NO];
        td.storageMode = MTLStorageModeShared; td.usage = MTLTextureUsageShaderRead;
        white = [device newTextureWithDescriptor:td]; REQUIRE(white);
        const std::uint32_t white_pixel = ~0u;
        [white replaceRegion:MTLRegionMake2D(0, 0, 1, 1) mipmapLevel:0
            withBytes:&white_pixel bytesPerRow:4];
        auto sd = [MTLSamplerDescriptor new];
        sd.minFilter = sd.magFilter = MTLSamplerMinMagFilterLinear;
        sd.mipFilter = MTLSamplerMipFilterLinear; sd.maxAnisotropy = 4;
        sd.sAddressMode = sd.tAddressMode = MTLSamplerAddressModeRepeat;
        sampling = [device newSamplerStateWithDescriptor:sd]; REQUIRE(sampling);
    }
    WaterPixels render(const WaterScene& scene, bool source, bool post, bool skin = false)
    {
        auto constants = scene.constants; constants.config.w = source ? 1u : 0u;
        ALMetalWorldAlphaEnvironment environment;
        // Deliberately different from the source plane: source=false must
        // retain the existing positive eye-space side for every vertex.
        environment.water_plane[2] = 1.f; environment.water_plane[3] = 100.f;
        environment.agent_water_plane[2] = 1.f; environment.agent_water_plane[3] = -WaterScene::height;
        environment.water_fog[0] = 1.f; environment.water_fog[2] = post ? -1.f : 1.f;
        environment.water_fog[3] = .004f; environment.light_direction[2] = 1.f;
        environment.atmospheric[1] = environment.atmospheric[3] = 1.f;
        environment.glow_max_y[0] = environment.glow_max_y[2] = 1.f;
        environment.glow_max_y[3] = 10000.f;
        for (unsigned i = 0; i < 3; ++i) environment.eye_to_sky[i][i] = 1.f;
        const std::array<F4, 4> normals{{{0, 0, 1, 0}, {0, 0, 1, 0}, {0, 0, 1, 0}, {0, 0, 1, 0}}};
        const std::array<std::array<float, 2>, 4> uv{};
        const std::array<std::uint32_t, 4> colors{{0x14ffffffu, 0x14ffffffu, 0x14ffffffu, 0x14ffffffu}};
        const std::array<F4, 4> palette{{{0, 0, 0, 0}, {1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}}};
        const std::array<F4, 4> weights{{{.5f, 0, 0, 0}, {.5f, 0, 0, 0}, {.5f, 0, 0, 0}, {.5f, 0, 0, 0}}};
        const std::uint32_t joints = 1; const F4 material_sampling{};
        auto cb = [queue commandBuffer]; REQUIRE(cb);
        auto rp = [MTLRenderPassDescriptor renderPassDescriptor];
        rp.colorAttachments[0].texture = color; rp.colorAttachments[0].loadAction = MTLLoadActionClear;
        rp.colorAttachments[0].storeAction = MTLStoreActionStore;
        rp.colorAttachments[0].clearColor = MTLClearColorMake(0, 0, 0, 0);
        rp.depthAttachment.texture = depth; rp.depthAttachment.loadAction = MTLLoadActionClear;
        rp.depthAttachment.storeAction = MTLStoreActionStore; rp.depthAttachment.clearDepth = 0.;
        auto e = [cb renderCommandEncoderWithDescriptor:rp]; REQUIRE(e);
        [e setRenderPipelineState:skin ? skinned : plain];
        [e setDepthStencilState:post ? read_only : write];
        [e setCullMode:MTLCullModeNone]; [e setViewport:MTLViewport{0, 0, extent, extent, 0, 1}];
        [e setVertexBytes:scene.points.data() length:sizeof(scene.points) atIndex:0];
        [e setVertexBytes:normals.data() length:sizeof(normals) atIndex:1];
        [e setVertexBytes:uv.data() length:sizeof(uv) atIndex:2];
        [e setVertexBytes:colors.data() length:sizeof(colors) atIndex:3];
        [e setVertexBytes:&constants length:sizeof(constants) atIndex:4];
        if (skin)
        {
            [e setVertexBytes:palette.data() length:sizeof(palette) atIndex:5];
            [e setVertexBytes:weights.data() length:sizeof(weights) atIndex:6];
            [e setVertexBytes:&joints length:sizeof(joints) atIndex:7];
        }
        [e setFragmentBytes:&environment length:sizeof(environment) atIndex:0];
        [e setFragmentBytes:&material_sampling length:sizeof(material_sampling) atIndex:10];
        for (unsigned slot = 0; slot < 32; ++slot) [e setFragmentTexture:white atIndex:slot];
        [e setFragmentSamplerState:sampling atIndex:0];
        [e drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:6 indexType:MTLIndexTypeUInt16
            indexBuffer:indices indexBufferOffset:0]; [e endEncoding];
        auto b = [cb blitCommandEncoder]; REQUIRE(b);
        for (unsigned i = 0; i < 2; ++i)
            [b copyFromTexture:i ? depth : color sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0, 0, 0)
                sourceSize:MTLSizeMake(extent, extent, 1) toBuffer:i ? depth_read : color_read destinationOffset:0
                destinationBytesPerRow:extent * 4 destinationBytesPerImage:pixel_count * 4];
        [b endEncoding];
        auto completed = dispatch_semaphore_create(0);
        [cb addCompletedHandler:^(id<MTLCommandBuffer>) { dispatch_semaphore_signal(completed); }];
        [cb commit];
        REQUIRE(dispatch_semaphore_wait(completed, dispatch_time(DISPATCH_TIME_NOW, 30 * NSEC_PER_SEC)) == 0);
        INFO((cb.error ? cb.error.localizedDescription.UTF8String : "water clip completion"));
        REQUIRE(cb.status == MTLCommandBufferStatusCompleted);
        WaterPixels result;
        std::memcpy(result.color.data(), color_read.contents, sizeof(result.color));
        std::memcpy(result.depth.data(), depth_read.contents, sizeof(result.depth)); return result;
    }
};

void checkWaterMask(const WaterScene& scene, const WaterPixels& image, bool post,
                    int height_case, bool legacy)
{
    const auto clips = scene.clips(); std::array<Screen, 4> outline;
    for (unsigned i = 0; i < 4; ++i) outline[i] = screen(clips[i]);
    const double winding = edge(outline[0], outline[1], outline[2]) > 0. ? 1. : -1.;
    const Screen line_a = screen(project(scene.constants.view.modelview_projection, {0, -1, 20, 1}));
    const Screen line_b = screen(project(scene.constants.view.modelview_projection, {0, 1, 20, 1}));
    unsigned interior = 0, kept = 0, rejected = 0;
    for (unsigned y = 0; y < extent; ++y) for (unsigned x = 0; x < extent; ++x)
    {
        const Screen p{x + .5, y + .5}; double margin = std::numeric_limits<double>::infinity();
        for (unsigned i = 0; i < 4; ++i)
            margin = std::min(margin, winding * edge(outline[i], outline[(i + 1) % 4], p));
        if (margin <= 1.) continue; // Geometric silhouette only, never the shared diagonal.
        double expected_side = height_case;
        if (height_case == 2)
        {
            if (std::abs(edge(line_a, line_b, p)) <= 1.) continue;
            // x>0 was authored above water. Pick its projected side of the
            // waterline independently of the shader's interpolated scalar.
            const auto above = screen(project(scene.constants.view.modelview_projection, {1, 0, 20.25, 1}));
            expected_side = edge(line_a, line_b, p) * edge(line_a, line_b, above);
        }
        if (legacy) expected_side = 1.;
        const bool expected = post ? expected_side <= 0. : expected_side >= 0.;
        const unsigned pixel = y * extent + x;
        ++interior; kept += expected; rejected += !expected;
        CAPTURE(x, y, post, height_case, legacy);
        CHECK((image.color[pixel * 4 + 3] != 0) == expected);
        CHECK(std::isfinite(image.depth[pixel]));
        if (post || !expected) CHECK(image.depth[pixel] == 0.f);
        else CHECK(image.depth[pixel] > 0.f);
    }
    CHECK(interior > 50);
    if (height_case == 2 && !legacy) { CHECK(kept > 20); CHECK(rejected > 20); }
}
}

TEST_CASE("Production fullbright alpha clips source distance across perspective cameras and jitter",
          "[almetal][water-clip-render]")
{
    @autoreleasepool
    {
        WaterGPU gpu;
        for (unsigned camera = 0; camera < 2; ++camera) for (bool jitter : {false, true})
            for (int height_case : {-1, 0, 1, 2})
        {
            CAPTURE(camera, jitter, height_case);
            WaterScene scene(camera, jitter);
            for (auto& p : scene.points)
                p.z = height_case == 2 ? WaterScene::height + .25f * p.x :
                    height_case == 0 ? WaterScene::height : std::nextafter(WaterScene::height,
                        height_case > 0 ? std::numeric_limits<float>::infinity() :
                                          -std::numeric_limits<float>::infinity());
            for (bool post : {false, true})
                checkWaterMask(scene, gpu.render(scene, true, post), post, height_case, false);
        }
    }
}

TEST_CASE("Production fullbright alpha retains eye clipping for unselected and skinned geometry",
          "[almetal][water-clip-render]")
{
    @autoreleasepool
    {
        WaterGPU gpu;
        for (unsigned camera = 0; camera < 2; ++camera) for (bool post : {false, true})
        {
            WaterScene scene(camera, true);
            for (auto& p : scene.points) p.z = std::nextafter(WaterScene::height, 0.f);
            // Source distance is negative, but the deliberately positive eye
            // plane controls source=false and the retained skinned entry.
            checkWaterMask(scene, gpu.render(scene, false, post), post, -1, true);
            checkWaterMask(scene, gpu.render(scene, false, post, true), post, -1, true);
        }
    }
}
