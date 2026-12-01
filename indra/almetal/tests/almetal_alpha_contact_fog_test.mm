/**
 * @file almetal_alpha_contact_fog_test.mm
 * @brief Source-selected fog on a perspective water contact (PPD-737).
 * SPDX-License-Identifier: LGPL-2.1-or-later
 *
 * Synthetic camera/geometry/environment only. No account or captured inputs.
 * Production vertices/fragments run unchanged. The RGB oracle independently
 * intersects world-space camera rays with the authored horizontal surface and
 * evaluates the water-fog integral in double, without interpolated eye positions.
 */
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include <dispatch/dispatch.h>
#include "almetalworld.h"
#include "almetalworlddraws.h"
#include "almetalwaterclip.h"
#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace
{
constexpr unsigned width = 128, height = 96, pixels = width * height;
constexpr float water_height = 20.f, alpha = 20.f / 255.f;
constexpr std::array<double, 3> background{.125, .25, .5};
constexpr std::array<double, 3> fog_color{.02, .12, .30};
constexpr double density = 1.75, light_scale = 1.25;
// Float transforms/plane publication at world coordinates <= 256 introduce
// position errors of order1e-4m. The smooth fog integral here has bounded
// denominator >= density-light_scale=.5, and alpha attenuates its RGB error.
// 5e-5 linear RGB allows that float arithmetic/pow/blend budget while remaining
// far below a sky/water branch discontinuity. Set before GPU observations.
constexpr double rgb_bound = .00005;
struct alignas(16) F4 { float x, y, z, w; };
struct alignas(16) U4 { std::uint32_t x, y, z, w; };
struct alignas(16) World
{
    ALMetalWorldViewMatrices view;
    U4 config{1, 1, 0, 1};
    F4 wind{}, sine{}, gravity{}, cloth{}, mirror{}, source_plane{0, 0, 1, -water_height};
};
static_assert(sizeof(World) == 400 && offsetof(World, source_plane) == 384);
static_assert(sizeof(ALMetalWorldAlphaEnvironment) == 352);
using M4 = std::array<double, 16>;
using D3 = std::array<double, 3>;
using D4 = std::array<double, 4>;
struct XY { double x, y; };
M4 unit() { M4 m{}; m[0] = m[5] = m[10] = m[15] = 1.; return m; }
M4 multiply(const M4& a, const M4& b)
{
    M4 m{};
    for (unsigned c = 0; c < 4; ++c) for (unsigned r = 0; r < 4; ++r)
        for (unsigned k = 0; k < 4; ++k) m[c * 4 + r] += a[k * 4 + r] * b[c * 4 + k];
    return m;
}
double edge(XY a, XY b, XY p)
{
    return ((b.x-a.x)*(p.y-a.y)-(b.y-a.y)*(p.x-a.x)) / std::hypot(b.x-a.x,b.y-a.y);
}
float pixelDepth(const float* plane, unsigned x, unsigned y)
{
#pragma clang fp contract(off) reassociate(off)
    // The target's global -ffp-contract=fast can fuse this helper after
    // inlining even with contract(off), differently in the vectorized seed
    // and scalar checker. Materialize the same float rounding steps as the
    // production MSL contact helper, whose local contract mode is disabled.
    const volatile float x_term = (x + .5f) * plane[0];
    const volatile float y_term = (y + .5f) * plane[1];
    const volatile float xy = x_term + y_term;
    return xy + plane[2];
}

struct Scene
{
    World world;
    D3 camera;
    M4 rotation;
    std::array<F4, 4> vertices;
    std::array<float, 2> jitter;
    ALMetalWorldAlphaEnvironment environment{};
    explicit Scene(unsigned view, bool jittered)
    {
        constexpr std::array<D3, 3> cameras{{{128., -64., 10.}, {-96., 48., 9.}, {64., 96., 11.}}};
        constexpr double yaw[]{.20, -.31, .17}, pitch[]{-.13, .27, .11};
        camera = cameras[view];
        auto rx = unit(), ry = unit(), flip = unit(), translation = unit();
        rx[5] = rx[10] = std::cos(pitch[view]); rx[6] = std::sin(pitch[view]); rx[9] = -rx[6];
        ry[0] = ry[10] = std::cos(yaw[view]); ry[8] = std::sin(yaw[view]); ry[2] = -ry[8];
        flip[10] = -1.; rotation = multiply(multiply(rx, ry), flip);
        for (unsigned r = 0; r < 3; ++r) translation[12 + r] = -camera[r];
        const auto mv = multiply(rotation, translation);
        M4 projection{}; projection[0] = .9; projection[5] = 1.2;
        projection[10] = .1 / 999.9; projection[11] = -1.; projection[14] = 100. / 999.9;
        const auto mvp = multiply(projection, mv);
        for (unsigned i = 0; i < 16; ++i)
        { world.view.modelview[i] = float(mv[i]); world.view.modelview_projection[i] = float(mvp[i]); }
        jitter = jittered ? std::array<float, 2>{.3125f, -.4375f} : std::array<float, 2>{0, 0};
        for (unsigned c = 0; c < 4; ++c)
        {
            world.view.modelview_projection[c*4] += (2.f*jitter[0]/width)*world.view.modelview_projection[c*4+3];
            world.view.modelview_projection[c*4+1] += (2.f*jitter[1]/height)*world.view.modelview_projection[c*4+3];
        }
        for (unsigned c = 0; c < 3; ++c) for (unsigned r = 0; r < 3; ++r)
            world.view.normal_matrix[c][r] = world.view.rigged_normal_matrix[c][r] = float(rotation[c*4+r]);
        vertices = {{{float(camera[0]-6), float(camera[1]-6), water_height, 0},
                     {float(camera[0]+6), float(camera[1]-6), water_height, 0},
                     {float(camera[0]+6), float(camera[1]+6), water_height, 0},
                     {float(camera[0]-6), float(camera[1]+6), water_height, 0}}};
        // Same plane construction as a point and transformed normal: rounding
        // the eye-space representation must not redefine authored source Z20.
        float normal[3]{float(rotation[8]), float(rotation[9]), float(rotation[10])};
        const float length = std::sqrt(normal[0]*normal[0]+normal[1]*normal[1]+normal[2]*normal[2]);
        float eye_point[3]{};
        for (unsigned r = 0; r < 3; ++r)
        {
            normal[r] /= length;
            environment.water_plane[r] = normal[r];
            eye_point[r] = world.view.modelview[8+r]*water_height + world.view.modelview[12+r];
        }
        environment.water_plane[3] = -(normal[0]*eye_point[0]+normal[1]*eye_point[1]+normal[2]*eye_point[2]);
        environment.agent_water_plane[2] = 1; environment.agent_water_plane[3] = -water_height;
        environment.water_fog[0] = float(light_scale); environment.water_fog[1] = float(density);
        environment.water_fog[2] = 1; environment.water_fog[3] = .004f;
        for (unsigned c = 0; c < 3; ++c)
        {
            environment.eye_to_sky[c][c] = 1;
            environment.water_fog_color[c] = float(fog_color[c]);
            environment.atmos_amblit[c] = 1;
        }
        environment.atmos_sunlit[3] = environment.atmos_sunlit_linear[3] = 1;
        environment.atmospheric[1] = environment.atmospheric[3] = 1;
        environment.glow_max_y[0] = environment.glow_max_y[2] = 1; environment.glow_max_y[3] = 1000;
        environment.environment_config[0] = 1; // Known unit legacy ambient, no directional/local lights.
        REQUIRE(alMetalWaterContactDepthPlane(world.view.modelview_projection, water_height, true,
            width, height, environment.contact_depth_plane));
    }
    D3 ray(unsigned x, unsigned y) const
    {
        // Invert the ideal perspective camera analytically, independently of
        // the shader's float MVP, interpolation, depth and eye-plane dot.
        const D3 eye{(2.*(x+.5-jitter[0])/width-1.)/.9,
                     (2.*(y+.5-jitter[1])/height-1.)/1.2, -1.};
        D3 world_ray{};
        for (unsigned r = 0; r < 3; ++r) for (unsigned k = 0; k < 3; ++k)
            world_ray[r] += rotation[r*4+k]*eye[k];
        REQUIRE(world_ray[2] > 0.);
        return world_ray;
    }
    D3 waterFog(unsigned x, unsigned y, double surface_height, D3 color, bool neutral) const
    {
        const auto direction = ray(x, y);
        const double ray_length = std::sqrt(direction[0]*direction[0]+direction[1]*direction[1]+direction[2]*direction[2]);
        const double distance = (surface_height-camera[2])*ray_length/direction[2];
        const double eye_surface = -direction[2]/ray_length, eye_depth = water_height-camera[2];
        const double rho = neutral ? 0. : density, base = .98;
        const double t1 = -rho*std::pow(base,light_scale*eye_depth);
        const double t2 = rho+light_scale*eye_surface;
        const double t3 = std::pow(base,t2*std::max(distance,.1))-1.;
        const double light = std::pow(std::min(t1/t2*t3,1.),1./1.7);
        const double transmission = std::pow(base,std::max(distance,.1)*rho);
        for (unsigned c = 0; c < 3; ++c) color[c] = color[c]*transmission+fog_color[c]*light;
        return color;
    }
    bool interior(unsigned x, unsigned y) const
    {
        std::array<XY,4> outline{}; XY center{};
        for (unsigned i = 0; i < 4; ++i)
        {
            const D4 point{vertices[i].x,vertices[i].y,vertices[i].z,1}; D4 clip{};
            for (unsigned r = 0; r < 4; ++r) for (unsigned c = 0; c < 4; ++c)
                clip[r] += double(world.view.modelview_projection[c*4+r])*point[c];
            outline[i] = {(clip[0]/clip[3]+1)*width/2.,(clip[1]/clip[3]+1)*height/2.};
            center.x += outline[i].x/4; center.y += outline[i].y/4;
        }
        std::sort(outline.begin(),outline.end(),[&](XY a,XY b){return std::atan2(a.y-center.y,a.x-center.x)<std::atan2(b.y-center.y,b.x-center.x);});
        for (unsigned i = 0; i < 4; ++i) if (edge(outline[i],outline[(i+1)%4],{x+.5,y+.5}) <= 1.5) return false;
        return true;
    }
};
struct Image
{
    std::array<float,pixels*4> color{};
    std::array<float,pixels> depth{};
    std::array<std::uint8_t,pixels> stencil{};
};
struct Buffers { id<MTLBuffer> color, depth, stencil; };
struct Result { Image final, opaque; };

struct GPU
{
    id<MTLDevice> device; id<MTLCommandQueue> queue;
    std::array<std::array<id<MTLRenderPipelineState>,2>,2> pipelines{};
    id<MTLRenderPipelineState> opaque_pipeline;
    id<MTLDepthStencilState> write, read_only;
    id<MTLTexture> color, depth, white, cube, cube_array, irradiance;
    id<MTLBuffer> indices, probes; id<MTLSamplerState> sampling;
    GPU()
    {
        NSString* path = nil;
#ifdef AL_METAL_BUILTIN_LIBRARY_PATH
        path = @AL_METAL_BUILTIN_LIBRARY_PATH;
#else
        FAIL("Alpha contact fog test requires an offline production metallib");
#endif
        device = MTLCreateSystemDefaultDevice(); REQUIRE(device); queue = [device newCommandQueue]; REQUIRE(queue);
        NSError* error = nil; auto library = [device newLibraryWithURL:[NSURL fileURLWithPath:path] error:&error];
        INFO((error ? error.localizedDescription.UTF8String : "production metallib")); REQUIRE(library);
        const auto pipeline = [&](bool simple, bool contact, bool opaque)
        {
            auto d = [MTLRenderPipelineDescriptor new]; d.vertexFunction = [library newFunctionWithName:@"almetal_world_shiny_vertex"];
            NSString* name = simple ? @"almetal_world_pre_water_simple_fragment" : @"almetal_world_pre_water_fullbright_fragment";
            if (contact) name = [name stringByAppendingString:@"_contact"];
            auto fragment = [library newFunctionWithName:name]; REQUIRE(fragment);
            auto values = [MTLFunctionConstantValues new];
            if (simple) { bool pair = true; [values setConstantValue:&pair type:MTLDataTypeBool atIndex:4]; }
            if (fragment.functionConstantsDictionary.count || simple)
                fragment = [library newFunctionWithName:name constantValues:values error:&error];
            REQUIRE(fragment); d.fragmentFunction = fragment;
            auto attachment = d.colorAttachments[0]; attachment.pixelFormat = MTLPixelFormatRGBA32Float;
            attachment.writeMask = MTLColorWriteMaskRed|MTLColorWriteMaskGreen|MTLColorWriteMaskBlue;
            attachment.blendingEnabled = !opaque; attachment.sourceRGBBlendFactor = MTLBlendFactorSourceAlpha;
            attachment.destinationRGBBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
            d.depthAttachmentPixelFormat = d.stencilAttachmentPixelFormat = MTLPixelFormatDepth32Float_Stencil8;
            auto value = [device newRenderPipelineStateWithDescriptor:d error:&error];
            INFO((error ? error.localizedDescription.UTF8String : name.UTF8String)); REQUIRE(value); return value;
        };
        for (unsigned family = 0; family < 2; ++family) for (unsigned contact = 0; contact < 2; ++contact)
            pipelines[family][contact] = pipeline(family != 0,contact != 0,false);
        opaque_pipeline = pipeline(false,false,true);
        auto ds = [MTLDepthStencilDescriptor new]; ds.depthCompareFunction = MTLCompareFunctionGreaterEqual;
        ds.depthWriteEnabled = YES; write = [device newDepthStencilStateWithDescriptor:ds];
        ds.depthWriteEnabled = NO; read_only = [device newDepthStencilStateWithDescriptor:ds]; REQUIRE(write); REQUIRE(read_only);
        const auto target = [&](MTLPixelFormat format)
        {
            auto d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:width height:height mipmapped:NO];
            d.storageMode = MTLStorageModePrivate; d.usage = MTLTextureUsageRenderTarget;
            auto value = [device newTextureWithDescriptor:d]; REQUIRE(value); return value;
        };
        color = target(MTLPixelFormatRGBA32Float); depth = target(MTLPixelFormatDepth32Float_Stencil8);
        const auto image = [&](MTLPixelFormat format, MTLTextureType type)
        {
            auto d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:1 height:1 mipmapped:NO];
            d.textureType = type; d.storageMode = MTLStorageModeShared; d.usage = MTLTextureUsageShaderRead;
            auto value = [device newTextureWithDescriptor:d]; REQUIRE(value); return value;
        };
        white = image(MTLPixelFormatRGBA8Unorm_sRGB,MTLTextureType2D); const std::uint32_t all = 0xffffffff;
        [white replaceRegion:MTLRegionMake2D(0,0,1,1) mipmapLevel:0 withBytes:&all bytesPerRow:4];
        cube = image(MTLPixelFormatRGBA16Float,MTLTextureTypeCube); cube_array = image(MTLPixelFormatRGBA16Float,MTLTextureTypeCubeArray);
        irradiance = image(MTLPixelFormatRGBA32Uint,MTLTextureType2D);
        const std::uint16_t zero_half[4]{}; for (unsigned face = 0; face < 6; ++face) for (auto texture : {cube,cube_array})
            [texture replaceRegion:MTLRegionMake2D(0,0,1,1) mipmapLevel:0 slice:face withBytes:zero_half bytesPerRow:8 bytesPerImage:8];
        const std::uint32_t zero_uint[4]{}; [irradiance replaceRegion:MTLRegionMake2D(0,0,1,1) mipmapLevel:0 withBytes:zero_uint bytesPerRow:16];
        auto sd = [MTLSamplerDescriptor new]; sd.minFilter = sd.magFilter = MTLSamplerMinMagFilterLinear;
        sd.sAddressMode = sd.tAddressMode = MTLSamplerAddressModeClampToEdge;
        sampling = [device newSamplerStateWithDescriptor:sd]; REQUIRE(sampling);
        const std::uint16_t triangles[6]{0,1,2,0,2,3}; indices = [device newBufferWithBytes:triangles length:sizeof(triangles) options:MTLResourceStorageModeShared];
        ALMetalWorldReflectionProbeConstants empty{}; probes = [device newBufferWithBytes:&empty length:sizeof(empty) options:MTLResourceStorageModeShared];
        REQUIRE(indices); REQUIRE(probes);
    }
    Result render(const Scene& scene, unsigned family, float offset, bool post, bool source, bool neutral, bool opaque)
    {
        auto world = scene.world; world.config.w = source ? 1 : 0;
        auto env = scene.environment; env.water_fog[2] = post ? -1.f : 1.f;
        if (neutral) env.water_fog[1] = 0;
        auto positions = scene.vertices; for (auto& p : positions) p.z += offset;
        const std::array<F4,4> normals{{{0,0,-1,0},{0,0,-1,0},{0,0,-1,0},{0,0,-1,0}}};
        const std::array<std::array<float,2>,4> uv{};
        const std::array<std::uint32_t,4> colors{{0x14ffffff,0x14ffffff,0x14ffffff,0x14ffffff}};
        const std::array<std::uint32_t,4> green{{0xff00ff00,0xff00ff00,0xff00ff00,0xff00ff00}};
        auto command = [queue commandBuffer]; REQUIRE(command);
        std::array<float,pixels> seed{};
        if (post)
        {
            for (unsigned y = 0; y < height; ++y) for (unsigned x = 0; x < width; ++x)
                seed[y*width+x] = pixelDepth(env.contact_depth_plane,x,y);
            auto upload = [device newBufferWithBytes:seed.data() length:sizeof(seed) options:MTLResourceStorageModeShared]; REQUIRE(upload);
            auto b = [command blitCommandEncoder]; REQUIRE(b);
            [b copyFromBuffer:upload sourceOffset:0 sourceBytesPerRow:width*4 sourceBytesPerImage:pixels*4 sourceSize:MTLSizeMake(width,height,1)
                toTexture:depth destinationSlice:0 destinationLevel:0 destinationOrigin:MTLOriginMake(0,0,0) options:MTLBlitOptionDepthFromDepthStencil]; [b endEncoding];
        }
        const auto begin = [&](bool clear)
        {
            auto pass = [MTLRenderPassDescriptor renderPassDescriptor]; auto a = pass.colorAttachments[0];
            a.texture = color; a.loadAction = clear ? MTLLoadActionClear : MTLLoadActionLoad; a.storeAction = MTLStoreActionStore;
            a.clearColor = MTLClearColorMake(background[0],background[1],background[2],0);
            pass.depthAttachment.texture = depth; pass.depthAttachment.loadAction = clear && !post ? MTLLoadActionClear : MTLLoadActionLoad;
            pass.depthAttachment.storeAction = MTLStoreActionStore; pass.depthAttachment.clearDepth = 0;
            pass.stencilAttachment.texture = depth; pass.stencilAttachment.loadAction = clear ? MTLLoadActionClear : MTLLoadActionLoad;
            pass.stencilAttachment.storeAction = MTLStoreActionStore; pass.stencilAttachment.clearStencil = post && !opaque ? 2 : 0;
            auto e = [command renderCommandEncoderWithDescriptor:pass]; REQUIRE(e);
            [e setViewport:MTLViewport{0,0,width,height,0,1}]; [e setCullMode:MTLCullModeNone]; return e;
        };
        const auto draw = [&](id<MTLRenderCommandEncoder> e, const std::array<F4,4>& p, const World& w,
                              const ALMetalWorldAlphaEnvironment& environment, bool blocker)
        {
            [e setRenderPipelineState:blocker ? opaque_pipeline : pipelines[family][source ? 1 : 0]];
            [e setDepthStencilState:blocker || !post ? write : read_only];
            [e setVertexBytes:p.data() length:sizeof(p) atIndex:0]; [e setVertexBytes:normals.data() length:sizeof(normals) atIndex:1];
            [e setVertexBytes:uv.data() length:sizeof(uv) atIndex:2];
            [e setVertexBytes:blocker ? green.data() : colors.data() length:sizeof(colors) atIndex:3];
            [e setVertexBytes:&w length:sizeof(w) atIndex:4]; [e setFragmentBytes:&environment length:sizeof(environment) atIndex:0];
            [e setFragmentBuffer:probes offset:0 atIndex:1]; ALMetalWorldLegacyAlphaLighting lights{};
            [e setFragmentBytes:&lights length:sizeof(lights) atIndex:2]; F4 material{};
            [e setFragmentBytes:&material length:sizeof(material) atIndex:10];
            for (unsigned i = 0; i < 32; ++i) [e setFragmentTexture:white atIndex:i];
            [e setFragmentTexture:cube_array atIndex:32]; [e setFragmentTexture:irradiance atIndex:37]; [e setFragmentTexture:cube atIndex:39];
            [e setFragmentSamplerState:sampling atIndex:0]; [e setFragmentSamplerState:sampling atIndex:1];
            [e drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:6 indexType:MTLIndexTypeUInt16 indexBuffer:indices indexBufferOffset:0];
        };
        const auto read = [&]()
        {
            Buffers out{[device newBufferWithLength:pixels*16 options:MTLResourceStorageModeShared],
                        [device newBufferWithLength:pixels*4 options:MTLResourceStorageModeShared],
                        [device newBufferWithLength:height*256 options:MTLResourceStorageModeShared]};
            REQUIRE(out.color); REQUIRE(out.depth); REQUIRE(out.stencil); auto b = [command blitCommandEncoder]; REQUIRE(b);
            [b copyFromTexture:color sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0) sourceSize:MTLSizeMake(width,height,1)
                toBuffer:out.color destinationOffset:0 destinationBytesPerRow:width*16 destinationBytesPerImage:pixels*16];
            [b copyFromTexture:depth sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0) sourceSize:MTLSizeMake(width,height,1)
                toBuffer:out.depth destinationOffset:0 destinationBytesPerRow:width*4 destinationBytesPerImage:pixels*4 options:MTLBlitOptionDepthFromDepthStencil];
            [b copyFromTexture:depth sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0) sourceSize:MTLSizeMake(width,height,1)
                toBuffer:out.stencil destinationOffset:0 destinationBytesPerRow:256 destinationBytesPerImage:height*256 options:MTLBlitOptionStencilFromDepthStencil];
            [b endEncoding]; return out;
        };
        auto encoder = begin(true); Buffers opaque_buffers{};
        if (opaque)
        {
            auto front = scene.vertices; for (auto& p : front) p.z = 19.5f;
            auto w = world; w.config.w = 0; auto e = env; e.water_fog[2] = -1;
            draw(encoder,front,w,e,true); [encoder endEncoding]; opaque_buffers = read(); encoder = begin(false);
        }
        draw(encoder,positions,world,env,false); [encoder endEncoding]; const auto final_buffers = read();
        auto completed = dispatch_semaphore_create(0);
        [command addCompletedHandler:^(id<MTLCommandBuffer>){dispatch_semaphore_signal(completed);}]; [command commit];
        REQUIRE(dispatch_semaphore_wait(completed,dispatch_time(DISPATCH_TIME_NOW,30*NSEC_PER_SEC)) == 0);
        INFO((command.error ? command.error.localizedDescription.UTF8String : "alpha contact fog completion"));
        REQUIRE(command.status == MTLCommandBufferStatusCompleted);
        const auto decode = [](const Buffers& b, Image& image)
        {
            std::memcpy(image.color.data(),b.color.contents,sizeof(image.color));
            std::memcpy(image.depth.data(),b.depth.contents,sizeof(image.depth));
            for (unsigned y = 0; y < height; ++y)
                std::memcpy(image.stencil.data()+y*width,static_cast<const std::uint8_t*>(b.stencil.contents)+y*256,width);
        };
        Result out; decode(final_buffers,out.final); if (opaque) decode(opaque_buffers,out.opaque); return out;
    }
};

void checkScene(GPU& gpu, const Scene& scene, unsigned family, float offset, bool post,
                bool source = true, bool neutral = false, bool opaque = false)
{
    const auto result = gpu.render(scene,family,offset,post,source,neutral,opaque);
    unsigned domain = 0, rgb_bad = 0, depth_bad = 0, stencil_bad = 0, finite_bad = 0;
    double maximum_error = 0.;
    const bool visible = post ? offset <= 0 : offset >= 0;
    for (unsigned y = 0; y < height; ++y) for (unsigned x = 0; x < width; ++x)
    {
        const unsigned p = y*width+x;
        for (unsigned c = 0; c < 4; ++c) finite_bad += !std::isfinite(result.final.color[p*4+c]);
        finite_bad += !std::isfinite(result.final.depth[p]);
        if (!scene.interior(x,y)) continue; ++domain;
        D3 expected = background;
        if (opaque) expected = scene.waterFog(x,y,19.5,{0,1,0},neutral);
        else if (visible)
        {
            D3 color{1,1,1};
            if (offset <= 0) color = scene.waterFog(x,y,water_height+offset,color,neutral);
            for (unsigned c = 0; c < 3; ++c) expected[c] = background[c]*(1.-double(alpha))+double(alpha)*color[c];
        }
        double error = 0.;
        for (unsigned c = 0; c < 3; ++c) error = std::max(error,std::abs(double(result.final.color[p*4+c])-expected[c]));
        maximum_error = std::max(maximum_error,error); rgb_bad += error > rgb_bound;
        const float plane_depth = pixelDepth(scene.environment.contact_depth_plane,x,y), d = result.final.depth[p];
        stencil_bad += result.final.stencil[p] != (post && !opaque ? 2 : 0);
        if (opaque)
        {
            depth_bad += !(d > plane_depth) || std::bit_cast<std::uint32_t>(d) != std::bit_cast<std::uint32_t>(result.opaque.depth[p]);
            for (unsigned c = 0; c < 4; ++c) rgb_bad += result.final.color[p*4+c] != result.opaque.color[p*4+c];
        }
        else if (post || (visible && offset == 0 && source))
            depth_bad += std::bit_cast<std::uint32_t>(d) != std::bit_cast<std::uint32_t>(plane_depth);
        else if (!visible) depth_bad += d != 0.f;
        else depth_bad += !(d > 0.f && d < plane_depth);
    }
    CAPTURE(family,offset,post,source,neutral,opaque,domain,maximum_error,rgb_bound,rgb_bad,depth_bad,stencil_bad,finite_bad);
    REQUIRE(domain > 200); CHECK(finite_bad == 0); CHECK(depth_bad == 0); CHECK(stencil_bad == 0);
    CHECK(maximum_error <= rgb_bound); CHECK(rgb_bad == 0);
}
}

TEST_CASE("Source-selected water fog is continuous across perspective contact and jitter",
          "[almetal][alpha-contact-fog]")
{
    @autoreleasepool
    {
        GPU gpu;
        for (unsigned camera = 0; camera < 3; ++camera) for (bool jitter : {false,true})
        {
            CAPTURE(camera,jitter); Scene scene(camera,jitter);
            for (unsigned family = 0; family < 2; ++family) for (float offset : {-.001f,0.f,.001f})
                for (bool post : {false,true}) checkScene(gpu,scene,family,offset,post);
        }
    }
}

TEST_CASE("Contact fog retains neutral colour opaque occlusion and unselected source scope",
          "[almetal][alpha-contact-fog]")
{
    @autoreleasepool
    {
        GPU gpu; Scene scene(0,true);
        for (unsigned family = 0; family < 2; ++family) for (bool post : {false,true})
        {
            checkScene(gpu,scene,family,0.f,post,true,true,false);
            checkScene(gpu,scene,family,0.f,post,true,false,true);
            // With source validity off, robust nonzero eye-space controls must
            // retain the inherited pre/post clip and fog classification.
            checkScene(gpu,scene,family,-.001f,post,false);
            checkScene(gpu,scene,family,.001f,post,false);
        }
    }
}
