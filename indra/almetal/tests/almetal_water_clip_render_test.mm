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
static_assert(sizeof(ALMetalWorldAlphaEnvironment) == 352);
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
    id<MTLLibrary> library;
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
        library = [device newLibraryWithURL:[NSURL fileURLWithPath:production_path] error:&error];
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

namespace
{
struct alignas(16) ContactField
{
    float mvp[16]{}, inverse_projection[16]{};
    F4 cell{}, default_height{}, rings{}, plane{}, fog_color{}, fog{};
    U4 patch{}, config{1, 1, 0, 0};
};
struct alignas(16) ContactSurface
{
    float modelview[16]{};
    F4 normal[3]{}, environment[3]{}, eye{}, big{}, little{}, sweep{}, far{}, mean{}, lattice{};
    U4 lattice_base{};
    F4 normal_scale{1, 1, 1, .35f}, optics{}, rim{}, light{}, parameters{0, 0, 1, 0}, wave_eye{}, wave_reach{};
    U4 patch{}, patch_order{};
    F4 screen{extent, extent, 0, 0};
    U4 config{1, 0, 0, 1}, environment_config{};
    F4 mirror{}, contact{}, agent_plane{0, 0, 1, -20};
};
static_assert(sizeof(ContactField) == 256);
static_assert(sizeof(ContactSurface) == 528);
static_assert(offsetof(ContactSurface, contact) == 496);
static_assert(offsetof(ContactSurface, agent_plane) == 512);
struct ContactPixels
{
    std::array<float, pixel_count * 4> color{};
    std::array<float, pixel_count> depth{};
    std::array<std::uint8_t, pixel_count> stencil{};
};
using ContactStages = std::array<ContactPixels, 4>; // opaque, pre-alpha, water, post-alpha

struct ContactGPU : WaterGPU
{
    id<MTLRenderPipelineState> alpha_contact, opaque, water_contact, water_plain;
    id<MTLDepthStencilState> water_write;
    id<MTLTexture> cells, normals, blue;

    ContactGPU()
    {
        NSError* error = nil;
        const auto pipeline = [&](NSString* vertex, NSString* fragment, bool blend)
        {
            auto d = [MTLRenderPipelineDescriptor new];
            d.vertexFunction = [library newFunctionWithName:vertex]; REQUIRE(d.vertexFunction);
            d.fragmentFunction = [library newFunctionWithName:fragment]; REQUIRE(d.fragmentFunction);
            d.colorAttachments[0].pixelFormat = MTLPixelFormatRGBA32Float;
            d.colorAttachments[0].writeMask = MTLColorWriteMaskRed | MTLColorWriteMaskGreen | MTLColorWriteMaskBlue;
            d.colorAttachments[0].blendingEnabled = blend;
            d.colorAttachments[0].sourceRGBBlendFactor = MTLBlendFactorSourceAlpha;
            d.colorAttachments[0].destinationRGBBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
            d.depthAttachmentPixelFormat = d.stencilAttachmentPixelFormat = MTLPixelFormatDepth32Float_Stencil8;
            auto p = [device newRenderPipelineStateWithDescriptor:d error:&error];
            INFO((error ? error.localizedDescription.UTF8String : fragment.UTF8String)); REQUIRE(p); return p;
        };
        alpha_contact = pipeline(@"almetal_world_shiny_vertex", @"almetal_world_pre_water_fullbright_fragment_contact", true);
        opaque = pipeline(@"almetal_world_shiny_vertex", @"almetal_world_pre_water_fullbright_fragment", false);
        water_contact = pipeline(@"almetal_world_flat_water_vertex", @"almetal_world_underwater_fragment_contact", false);
        water_plain = pipeline(@"almetal_world_flat_water_vertex", @"almetal_world_underwater_fragment", false);
        auto ds = [MTLDepthStencilDescriptor new]; ds.depthCompareFunction = MTLCompareFunctionGreaterEqual;
        ds.depthWriteEnabled = YES;
        auto stencil = [MTLStencilDescriptor new]; stencil.stencilCompareFunction = MTLCompareFunctionEqual;
        stencil.readMask = 1; stencil.writeMask = 2; stencil.depthStencilPassOperation = MTLStencilOperationReplace;
        ds.frontFaceStencil = ds.backFaceStencil = stencil;
        water_write = [device newDepthStencilStateWithDescriptor:ds]; REQUIRE(water_write);
        auto td = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA32Float
            width:extent height:extent mipmapped:NO];
        td.storageMode = MTLStorageModePrivate; td.usage = MTLTextureUsageRenderTarget;
        color = [device newTextureWithDescriptor:td]; td.pixelFormat = MTLPixelFormatDepth32Float_Stencil8;
        depth = [device newTextureWithDescriptor:td]; REQUIRE(color); REQUIRE(depth);
        const auto constant = [&](MTLPixelFormat format, const void* bytes, unsigned row)
        {
            auto d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:1 height:1 mipmapped:NO];
            d.storageMode = MTLStorageModeShared; d.usage = MTLTextureUsageShaderRead;
            auto t = [device newTextureWithDescriptor:d]; REQUIRE(t);
            [t replaceRegion:MTLRegionMake2D(0, 0, 1, 1) mipmapLevel:0 withBytes:bytes bytesPerRow:row]; return t;
        };
        const std::uint16_t normal[4]{0x3800, 0x3800, 0x3c00, 0x3c00};
        const std::uint16_t source[4]{0, 0, 0x3c00, 0x3c00};
        normals = constant(MTLPixelFormatRGBA16Float, normal, 8);
        blue = constant(MTLPixelFormatRGBA16Float, source, 8);
    }

    ContactStages renderContact(const WaterScene& scene, float alpha_offset, bool occluder,
                                float water_height = 20.f, bool contact_water = true)
    {
        auto constants = scene.constants; constants.config.w = 1;
        auto points = scene.points; for (auto& p : points) p.z += alpha_offset;
        auto blocker = scene.points; blocker[1].x = blocker[2].x = 0.f;
        for (auto& p : blocker) p.z = 19.5f;
        const std::array<F4, 4> normal_data{{{0, 0, 1, 0}, {0, 0, 1, 0}, {0, 0, 1, 0}, {0, 0, 1, 0}}};
        const std::array<std::array<float, 2>, 4> uv{};
        const std::array<std::uint32_t, 4> alpha_colors{{0x14ffffffu, 0x14ffffffu, 0x14ffffffu, 0x14ffffffu}};
        const std::array<std::uint32_t, 4> opaque_colors{{0xff0000ffu, 0xff0000ffu, 0xff0000ffu, 0xff0000ffu}};
        ALMetalWorldAlphaEnvironment env{};
        env.water_plane[2] = 1; env.water_plane[3] = 100; env.agent_water_plane[2] = 1; env.agent_water_plane[3] = -20;
        env.water_fog[0] = 1; env.water_fog[2] = 1; env.water_fog[3] = .004f;
        env.atmospheric[1] = env.atmospheric[3] = 1; env.light_direction[2] = 1;
        env.glow_max_y[0] = env.glow_max_y[2] = 1; env.glow_max_y[3] = 10000;
        for (unsigned i = 0; i < 3; ++i) env.eye_to_sky[i][i] = 1;
        REQUIRE(alMetalWaterContactDepthPlane(constants.view.modelview_projection, 20.f, true,
            extent, extent, env.contact_depth_plane));
        ContactField field; std::copy_n(constants.view.modelview_projection, 16, field.mvp);
        field.cell = {-2, -2, 4, 1}; field.default_height.x = water_height;
        field.plane = {0, 0, 1, 1}; field.fog.x = 1; // Zero density gives exact neutral fog.
        ContactSurface water; std::copy_n(constants.view.modelview, 16, water.modelview);
        std::memcpy(&water.contact, env.contact_depth_plane, 16);
        auto td = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRG32Float width:1 height:1 mipmapped:NO];
        td.storageMode = MTLStorageModeShared; td.usage = MTLTextureUsageShaderRead;
        cells = [device newTextureWithDescriptor:td]; REQUIRE(cells);
        const float cell[2]{water_height, 1};
        [cells replaceRegion:MTLRegionMake2D(0, 0, 1, 1) mipmapLevel:0 withBytes:cell bytesPerRow:8];
        std::array<id<MTLBuffer>, 4> colors{}, depths{}, stencils{};
        auto cb = [queue commandBuffer]; REQUIRE(cb);
        const F4 sampling_data{};
        for (unsigned stage = 0; stage < 4; ++stage)
        {
            auto rp = [MTLRenderPassDescriptor renderPassDescriptor];
            rp.colorAttachments[0].texture = color; rp.colorAttachments[0].loadAction = stage ? MTLLoadActionLoad : MTLLoadActionClear;
            rp.colorAttachments[0].storeAction = MTLStoreActionStore;
            rp.depthAttachment.texture = depth; rp.depthAttachment.loadAction = stage ? MTLLoadActionLoad : MTLLoadActionClear;
            rp.depthAttachment.storeAction = MTLStoreActionStore; rp.depthAttachment.clearDepth = 0;
            rp.stencilAttachment.texture = depth; rp.stencilAttachment.loadAction = stage ? MTLLoadActionLoad : MTLLoadActionClear;
            rp.stencilAttachment.storeAction = MTLStoreActionStore; rp.stencilAttachment.clearStencil = 0;
            auto e = [cb renderCommandEncoderWithDescriptor:rp]; REQUIRE(e);
            [e setViewport:MTLViewport{0, 0, extent, extent, 0, 1}]; [e setCullMode:MTLCullModeNone];
            if (stage == 2)
            {
                [e setRenderPipelineState:contact_water ? water_contact : water_plain];
                [e setDepthStencilState:water_write]; [e setStencilReferenceValue:2];
                [e setVertexBytes:&field length:sizeof(field) atIndex:0]; [e setVertexBytes:&water length:sizeof(water) atIndex:1];
                [e setVertexTexture:cells atIndex:0]; [e setFragmentBytes:&field length:sizeof(field) atIndex:0];
                [e setFragmentBytes:&water length:sizeof(water) atIndex:1];
                [e setFragmentTexture:normals atIndex:1]; [e setFragmentTexture:normals atIndex:2];
                [e setFragmentTexture:blue atIndex:3]; [e setFragmentSamplerState:sampling atIndex:0];
                [e setFragmentSamplerState:sampling atIndex:1];
                // The larger production cell uses the opposite diagonal from
                // the smaller indexed prim. They share no raster triangle.
                [e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:1];
            }
            else if (stage || occluder)
            {
                auto c = constants; if (!stage) c.config.w = 0;
                env.water_fog[2] = stage == 3 ? -1.f : 1.f;
                [e setRenderPipelineState:stage ? alpha_contact : opaque];
                [e setDepthStencilState:stage == 3 ? read_only : write];
                [e setVertexBytes:stage ? points.data() : blocker.data() length:sizeof(points) atIndex:0];
                [e setVertexBytes:normal_data.data() length:sizeof(normal_data) atIndex:1];
                [e setVertexBytes:uv.data() length:sizeof(uv) atIndex:2];
                [e setVertexBytes:stage ? alpha_colors.data() : opaque_colors.data() length:sizeof(alpha_colors) atIndex:3];
                [e setVertexBytes:&c length:sizeof(c) atIndex:4];
                [e setFragmentBytes:&env length:sizeof(env) atIndex:0];
                [e setFragmentBytes:&sampling_data length:sizeof(sampling_data) atIndex:10];
                for (unsigned slot = 0; slot < 32; ++slot) [e setFragmentTexture:white atIndex:slot];
                [e setFragmentSamplerState:sampling atIndex:0];
                [e drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:6 indexType:MTLIndexTypeUInt16
                    indexBuffer:indices indexBufferOffset:0];
            }
            [e endEncoding];
            colors[stage] = [device newBufferWithLength:pixel_count * 16 options:MTLResourceStorageModeShared];
            depths[stage] = [device newBufferWithLength:pixel_count * 4 options:MTLResourceStorageModeShared];
            stencils[stage] = [device newBufferWithLength:extent * 256 options:MTLResourceStorageModeShared];
            REQUIRE(colors[stage]); REQUIRE(depths[stage]); REQUIRE(stencils[stage]);
            auto b = [cb blitCommandEncoder]; REQUIRE(b);
            [b copyFromTexture:color sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0, 0, 0)
                sourceSize:MTLSizeMake(extent, extent, 1) toBuffer:colors[stage] destinationOffset:0
                destinationBytesPerRow:extent * 16 destinationBytesPerImage:pixel_count * 16];
            [b copyFromTexture:depth sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0, 0, 0)
                sourceSize:MTLSizeMake(extent, extent, 1) toBuffer:depths[stage] destinationOffset:0
                destinationBytesPerRow:extent * 4 destinationBytesPerImage:pixel_count * 4 options:MTLBlitOptionDepthFromDepthStencil];
            [b copyFromTexture:depth sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0, 0, 0)
                sourceSize:MTLSizeMake(extent, extent, 1) toBuffer:stencils[stage] destinationOffset:0
                destinationBytesPerRow:256 destinationBytesPerImage:extent * 256 options:MTLBlitOptionStencilFromDepthStencil];
            [b endEncoding];
        }
        auto completed = dispatch_semaphore_create(0);
        [cb addCompletedHandler:^(id<MTLCommandBuffer>) { dispatch_semaphore_signal(completed); }]; [cb commit];
        REQUIRE(dispatch_semaphore_wait(completed, dispatch_time(DISPATCH_TIME_NOW, 30 * NSEC_PER_SEC)) == 0);
        INFO((cb.error ? cb.error.localizedDescription.UTF8String : "water contact composition completion"));
        REQUIRE(cb.status == MTLCommandBufferStatusCompleted);
        ContactStages result;
        for (unsigned stage = 0; stage < 4; ++stage)
        {
            std::memcpy(result[stage].color.data(), colors[stage].contents, sizeof(result[stage].color));
            std::memcpy(result[stage].depth.data(), depths[stage].contents, sizeof(result[stage].depth));
            for (unsigned y = 0; y < extent; ++y)
                std::memcpy(result[stage].stencil.data() + y * extent,
                    static_cast<const std::uint8_t*>(stencils[stage].contents) + y * 256, extent);
        }
        return result;
    }
};
}

TEST_CASE("Canonical contact depth composes different alpha and flat-water meshes without holes",
          "[almetal][water-clip-render][water-contact-composition]")
{
    @autoreleasepool
    {
        ContactGPU gpu;
        for (unsigned camera = 0; camera < 2; ++camera) for (bool jitter : {false, true})
            for (float offset : {-.001f, 0.f, .001f}) for (bool occluder : {false, true})
        {
            CAPTURE(camera, jitter, offset, occluder);
            WaterScene scene(camera, jitter);
            const auto image = gpu.renderContact(scene, offset, occluder);
            auto clips = scene.clips(); std::array<Screen, 4> outline;
            for (unsigned i = 0; i < 4; ++i) outline[i] = screen(clips[i]);
            const double winding = edge(outline[0], outline[1], outline[2]) > 0 ? 1 : -1;
            unsigned interior = 0, visible = 0, blocked = 0;
            for (unsigned y = 0; y < extent; ++y) for (unsigned x = 0; x < extent; ++x)
            {
                const Screen p{x + .5, y + .5}; double margin = 1e30;
                for (unsigned i = 0; i < 4; ++i) margin = std::min(margin,
                    winding * edge(outline[i], outline[(i + 1) % 4], p));
                if (margin <= 2.) continue;
                const unsigned pixel = y * extent + x; ++interior;
                const bool opaque_here = image[0].depth[pixel] > 0.f;
                CAPTURE(x, y, opaque_here);
                for (const auto& stage : image)
                {
                    CHECK(std::isfinite(stage.depth[pixel]));
                    for (unsigned c = 0; c < 4; ++c) CHECK(std::isfinite(stage.color[pixel * 4 + c]));
                }
                if (opaque_here)
                {
                    ++blocked;
                    CHECK(image[0].color[pixel * 4] == 1.f);
                    CHECK(image[0].color[pixel * 4 + 1] == 0.f);
                    CHECK(image[0].color[pixel * 4 + 2] == 0.f);
                    for (unsigned stage = 1; stage < 4; ++stage)
                    {
                        CHECK(image[stage].depth[pixel] == image[0].depth[pixel]);
                        CHECK(image[stage].stencil[pixel] == 0);
                        for (unsigned c = 0; c < 3; ++c) CHECK(image[stage].color[pixel * 4 + c] == image[0].color[pixel * 4 + c]);
                    }
                }
                else
                {
                    ++visible;
                    CHECK(image[2].stencil[pixel] == 2); CHECK(image[3].stencil[pixel] == 2);
                    CHECK(image[2].depth[pixel] > 0.f);
                    CHECK(image[3].depth[pixel] == image[2].depth[pixel]); // Ordinary post-alpha stays read-only.
                    CHECK(std::abs(image[2].color[pixel * 4]) < .000002f);
                    CHECK(std::abs(image[2].color[pixel * 4 + 1]) < .000002f);
                    CHECK(std::abs(image[2].color[pixel * 4 + 2] - 1.f) < .000002f);
                    if (offset == 0.f) CHECK(image[1].depth[pixel] == image[2].depth[pixel]); // Exact D32 tie across different triangles.
                    else if (offset < 0.f) CHECK(image[1].depth[pixel] == 0.f);
                    else CHECK(image[1].depth[pixel] < image[2].depth[pixel]);
                    const float alpha = offset > 0.f ? 0.f : 20.f / 255.f;
                    CHECK(std::abs(image[3].color[pixel * 4] - alpha) < .000002f);
                    CHECK(std::abs(image[3].color[pixel * 4 + 1] - alpha) < .000002f);
                    CHECK(std::abs(image[3].color[pixel * 4 + 2] - 1.f) < .000002f);
                }
            }
            CHECK(interior > 50); CHECK(visible > 20); if (occluder) CHECK(blocked > 20);
        }
    }
}

TEST_CASE("Contact water shader retains ordinary raster depth at a different cell height",
          "[almetal][water-clip-render][water-contact-composition]")
{
    @autoreleasepool
    {
        ContactGPU gpu;
        for (unsigned camera = 0; camera < 2; ++camera)
        {
            WaterScene scene(camera, true);
            const auto original = gpu.renderContact(scene, 0.f, true, 20.25f, false);
            const auto contact = gpu.renderContact(scene, 0.f, true, 20.25f, true);
            for (unsigned stage = 0; stage < 4; ++stage)
            {
                CHECK(original[stage].depth == contact[stage].depth);
                CHECK(original[stage].stencil == contact[stage].stencil);
                CHECK(original[stage].color == contact[stage].color);
            }
        }
    }
}
