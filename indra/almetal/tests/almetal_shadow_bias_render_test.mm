/**
 * @file almetal_shadow_bias_render_test.mm
 * @brief Geometric lit/contact-shadow counterexamples against actual native filters.
 * Copyright (C) 2026, Rye <rye@alchemyviewer.org>
 * Copyright (C) 2026, Alchemy Viewer Project
 * SPDX-License-Identifier: LGPL-2.1-only
 *
 * Geometry/expectations adapted from upstream shadowutil_gl_test.cpp at
 * 9efd4c8d061996886c52ac242d785bca26b6e309, without its GL plumbing;
 * proposed-default policy from 65c9493c71cc330953bc99aba5833e85490a9a4d.
 * Retried for Issue167 with an explicit optional projection-normal-bias flag;
 * the ordinary renderer path remains a separate known-limitation control.
 * The oracle is geometric visibility, never a second copy of the filter/bias.
 */
#include "../almetalworld.h"
#import <Metal/Metal.h>
#include <CommonCrypto/CommonDigest.h>
#include <simd/simd.h>
#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <array>
#include <chrono>
#include <cerrno>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <initializer_list>
#include <sstream>
#include <string>
#include <utility>
#include <vector>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

namespace
{
using Pixel = std::array<float, 4>;
constexpr unsigned PlaneMap = 512, PlaneOut = 128, SphereMap = 1024, SphereOut = 512;
constexpr unsigned Stacks = 8, Slices = 12;
constexpr float Radius = .12f, Distance = .5f;
struct alignas(16) Vertex { simd_float4 position, normal; };
struct alignas(16) Parameters
{
    simd_float4x4 to_map{};
    simd_float4 light{}, occluder{}, args{}; // map size, output size, plane step, gap/tag
    simd_uint4 flags{}; // reverse, silhouette, sphere, projector
};
static_assert(sizeof(Vertex) == 32 && sizeof(Parameters) == 128);

// Test-only rasterization produces the shadow map and receiver geometry. Only
// these last two fragments call production shadow helpers. The raw footprint
// oracle in almetal_shadow_gather_test.mm stays independent and unchanged.
constexpr const char* Wrappers = R"metal(
struct I14Parameters {
    float4x4 to_map;
    float4 light, occluder, args;
    uint4 flags;
};
struct I14Vertex { float4 position, normal; };
vertex float4 i14_fullscreen(uint id [[vertex_id]]) {
    const float2 p[3] = { float2(-1,-1), float2(3,-1), float2(-1,3) };
    return float4(p[id], 0, 1);
}
fragment float i14_plane_map(float4 at [[position]], constant I14Parameters& p [[buffer(0)]]) {
    return clamp(0.5 + p.args.w + p.args.z * (at.y - 0.5 * p.args.x), 0.0, 1.0);
}
struct I14MapVarying {
    float4 position [[position]];
    float raw_depth [[center_no_perspective]];
};
vertex I14MapVarying i14_map_vertex(uint id [[vertex_id]],
    constant I14Vertex* v [[buffer(0)]], constant I14Parameters& p [[buffer(1)]]) {
    const float4 t = p.to_map * v[id].position;
    // Row zero is uv.y==0, the retained raw-map coordinate convention.
    return { float4(2*t.x-t.w, t.w-2*t.y, 0.5*t.w, t.w), t.z/t.w };
}
struct I14MapPixel { float color [[color(0)]]; float depth [[depth(any)]]; };
fragment I14MapPixel i14_map_fragment(I14MapVarying v [[stage_in]]) {
    const float d = clamp(v.raw_depth, 0.0, 1.0);
    return { d, d };
}
struct I14GeometryVarying {
    float4 position [[position]];
    float3 eye, normal;
};
vertex I14GeometryVarying i14_geometry_vertex(uint id [[vertex_id]],
    constant I14Vertex* v [[buffer(0)]]) {
    const float3 eye = v[id].position.xyz;
    const float f = 1.0 / tan(20.0 * 3.14159265358979323846 / 180.0);
    return { float4(f*eye.x, -f*eye.y, -0.5*eye.z, -eye.z), eye, v[id].normal.xyz };
}
struct I14GeometryPixel {
    float4 position [[color(0)]], normal [[color(1)]];
    float depth [[depth(any)]];
};
fragment I14GeometryPixel i14_geometry_fragment(I14GeometryVarying v [[stage_in]],
    constant I14Parameters& p [[buffer(0)]]) {
    float3 facet = normalize(cross(dfdx(v.eye), dfdy(v.eye)));
    if (dot(facet,v.eye)>0) facet=-facet;
    const float depth = (-v.eye.z - 0.05) / 20.0;
    return { float4(v.eye,p.args.w), float4(normalize(v.normal),dot(facet,p.light.xyz)),
             p.flags.x ? 1.0-depth : depth };
}
static float i14_visibility(texture2d_array<float> maps,
    constant ALMetalWorldDirectionalShadowConstants& shadows,
    constant I14Parameters& p, float3 eye, float3 normal, float2 screen) {
    // The production deferred caller's existing surfaceDerivatives boundary
    // guard, not part of the filter under test. Never feed an unrelated plane
    // across a silhouette to the RPDB solve and call that a filter failure.
    float3 dx=dfdx(eye), dy=dfdy(eye);
    const float3 plane=cross(dx,dy);
    const float along=dot(plane,normal);
    if (along*along<0.25*dot(plane,plane)*dot(normal,normal)) { dx=0; dy=0; }
    return p.flags.w
        ? almetal_projector_shadow(maps,shadows,eye,normal,dx,dy,0u,screen)
        : almetal_directional_shadow(maps,shadows,eye,normal,dx,dy,screen,p.light.xyz);
}
fragment float4 i14_plane_receiver(float4 at [[position]],
    texture2d_array<float> maps [[texture(0)]],
    constant I14Parameters& p [[buffer(0)]],
    constant ALMetalWorldDirectionalShadowConstants& shadows [[buffer(1)]]) {
    const float2 uv = (0.5*p.args.x + (at.xy/p.args.y-0.5)*4.0)/p.args.x;
    const float behind = p.flags.y && at.x>65.0 ? 0.2 : 0.0;
    const float3 eye = float3(uv-0.5, p.args.z*p.args.x*(uv.y-0.5)+behind);
    const float toward = p.flags.x ? 1.0 : -1.0;
    const float3 normal = p.flags.y ? float3(0,0,toward)
        : normalize(float3(0,-p.args.z*p.args.x,1))*toward;
    const float cls = p.flags.y && at.x>65.0 ? 0.0 : (p.args.w!=0 ? 2.0 : 1.0);
    return float4(i14_visibility(maps,shadows,p,eye,normal,at.xy/p.args.y),1,1,cls);
}
fragment float4 i14_sphere_receiver(float4 at [[position]],
    texture2d_array<float> maps [[texture(0)]], texture2d<float> positions [[texture(1)]],
    texture2d<float> normals [[texture(2)]], constant I14Parameters& p [[buffer(0)]],
    constant ALMetalWorldDirectionalShadowConstants& shadows [[buffer(1)]]) {
    const float4 eye=positions.read(uint2(at.xy));
    const float4 normal=normals.read(uint2(at.xy));
    // Derivatives must be evaluated uniformly before selecting the geometric mask.
    const float sun=i14_visibility(maps,shadows,p,eye.xyz,normal.xyz,at.xy/p.args.y);
    if (eye.w<0.5 || eye.w>1.5) return float4(1,0,0,0);
    float cls=0;
    if (eye.w>0.5 && eye.w<1.5) {
        const float3 to=p.occluder.xyz-eye.xyz;
        const float along=dot(to,p.light.xyz);
        const float miss=length(to-p.light.xyz*along);
        // Independent ray/sphere regions with a 15% geometric boundary margin.
        // The soft penumbra is not asserted binary at the contact boundary.
        cls=(p.occluder.w<=0 || along<=0 || miss>1.15*p.occluder.w) ? 1.0
            : (miss<0.85*p.occluder.w ? 2.0 : 3.0);
    }
    return float4(sun,dot(normal.xyz,p.light.xyz),normal.w,cls);
}
)metal";

std::string hash(const std::string& value)
{
    unsigned char bytes[CC_SHA256_DIGEST_LENGTH];
    CC_SHA256(value.data(), static_cast<CC_LONG>(value.size()), bytes);
    std::ostringstream out;
    for (unsigned char byte : bytes) out << std::hex << std::setw(2) << std::setfill('0') << unsigned(byte);
    return out.str();
}

// Optional synthetic exports only. No ordinary profile/cache/app path is read.
struct Exports
{
    std::filesystem::path directory;
    std::uint64_t bytes = 0;
    explicit Exports(const std::string& shader_hash)
    {
        const char* path = std::getenv("AL_METAL_SHADOW_BIAS_OUTPUT_DIR");
        if (!path || !*path) return;
        directory = path;
        REQUIRE(directory.is_absolute()); REQUIRE(std::filesystem::is_directory(directory));
        const std::string manifest = "{\"schema\":1,\"shader_source_sha256\":\"" + shader_hash +
            "\",\"upstream\":\"9efd4c8d061996886c52ac242d785bca26b6e309\","
            "\"format\":\"little-endian float32 RGBA: visibility,shading_nl,facet_nl,geometric_class\","
            "\"orientation\":\"native storage rows, y=0 at top\","
            "\"class\":\"0 background/unasserted;1 geometric lit;2 deep geometric occlusion;3 boundary\"}\n";
        write("manifest.json",manifest.data(),manifest.size());
    }
    void write(const std::string& name, const void* data, std::size_t length)
    {
        if (directory.empty()) return;
        REQUIRE(bytes + length <= 256ull*1024*1024);
        const int fd=::open((directory/name).c_str(),O_WRONLY|O_CREAT|O_EXCL,0600);
        REQUIRE(fd>=0);
        const auto* cursor=static_cast<const unsigned char*>(data);
        std::size_t remaining=length;
        while (remaining)
        {
            const auto count=::write(fd,cursor,remaining);
            if (count<=0) { ::close(fd); FAIL("synthetic shadow export write failed"); }
            cursor+=count; remaining-=std::size_t(count);
        }
        REQUIRE(::close(fd)==0); bytes+=length;
    }
    void image(const std::string& name,const std::vector<Pixel>& pixels)
    { write(name+".rgba32f",pixels.data(),pixels.size()*sizeof(Pixel)); }
};

struct Fixture
{
    std::string error, shader_hash;
    std::unique_ptr<ALMetalDevice> owner;
    std::unique_ptr<ALMetalShaderLibrary> library;
    id<MTLDevice> device;
    id<MTLCommandQueue> queue;
    id<MTLRenderPipelineState> plane_map, map, geometry, plane_receiver, sphere_receiver;
    id<MTLDepthStencilState> less, greater;
    explicit Fixture(std::filesystem::path source_path = {})
    {
        owner=ALMetalDevice::create(&error); INFO(error); REQUIRE(owner);
        device=(__bridge id<MTLDevice>)owner->nativeHandle(); REQUIRE(device);
        queue=[device newCommandQueue]; REQUIRE(queue);
        if (source_path.empty())
            source_path=std::filesystem::path(__FILE__).parent_path().parent_path()/"shaders/almetal_builtin.metal";
        std::ifstream input(source_path); REQUIRE(input.good());
        const std::string source{std::istreambuf_iterator<char>(input),{}};
        shader_hash=hash(source);
        library=ALMetalShaderLibrary::compileSource(*owner,source+Wrappers,"Issue14 actual shadow filter counterexamples",&error);
        INFO(error); REQUIRE(library);
        plane_map=pipeline("i14_fullscreen","i14_plane_map",{MTLPixelFormatR32Float},false);
        map=pipeline("i14_map_vertex","i14_map_fragment",{MTLPixelFormatR32Float},true);
        geometry=pipeline("i14_geometry_vertex","i14_geometry_fragment",
                          {MTLPixelFormatRGBA32Float,MTLPixelFormatRGBA32Float},true);
        plane_receiver=pipeline("i14_fullscreen","i14_plane_receiver",{MTLPixelFormatRGBA32Float},false);
        sphere_receiver=pipeline("i14_fullscreen","i14_sphere_receiver",{MTLPixelFormatRGBA32Float},false);
        MTLDepthStencilDescriptor* depth=[[MTLDepthStencilDescriptor alloc] init];
        depth.depthWriteEnabled=YES; depth.depthCompareFunction=MTLCompareFunctionLess;
        less=[device newDepthStencilStateWithDescriptor:depth]; REQUIRE(less);
        depth.depthCompareFunction=MTLCompareFunctionGreater;
        greater=[device newDepthStencilStateWithDescriptor:depth]; REQUIRE(greater);
    }
    id<MTLRenderPipelineState> pipeline(const char* vertex,const char* fragment,
        std::initializer_list<MTLPixelFormat> colors,bool depth)
    {
        auto native=(__bridge id<MTLLibrary>)library->nativeHandle();
        MTLRenderPipelineDescriptor* pd=[[MTLRenderPipelineDescriptor alloc] init];
        pd.vertexFunction=[native newFunctionWithName:[NSString stringWithUTF8String:vertex]];
        // The real shadow helper references optional function constants. Match
        // the production loader even when no specialization values are selected.
        MTLFunctionConstantValues* values=[[MTLFunctionConstantValues alloc] init];
        NSError* specialization_error=nil;
        pd.fragmentFunction=[native newFunctionWithName:[NSString stringWithUTF8String:fragment]
            constantValues:values error:&specialization_error];
        INFO((specialization_error ? specialization_error.localizedDescription.UTF8String : "specialization"));
        REQUIRE(pd.vertexFunction); REQUIRE(pd.fragmentFunction);
        unsigned slot=0; for (const auto format:colors) pd.colorAttachments[slot++].pixelFormat=format;
        if (depth) pd.depthAttachmentPixelFormat=MTLPixelFormatDepth32Float;
        NSError* failure=nil;
        auto result=[device newRenderPipelineStateWithDescriptor:pd error:&failure];
        INFO((failure ? failure.localizedDescription.UTF8String : "pipeline")); REQUIRE(result); return result;
    }
    id<MTLTexture> texture(unsigned side,MTLPixelFormat format,unsigned layers=1)
    {
        auto td=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:side height:side mipmapped:NO];
        if (layers>1) { td.textureType=MTLTextureType2DArray; td.arrayLength=layers; }
        td.storageMode=MTLStorageModePrivate; td.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;
        auto result=[device newTextureWithDescriptor:td]; REQUIRE(result); return result;
    }
    MTLRenderPassDescriptor* pass(id<MTLTexture> color, bool reverse=false,id<MTLTexture> depth=nil)
    {
        auto rp=[MTLRenderPassDescriptor renderPassDescriptor];
        rp.colorAttachments[0].texture=color; rp.colorAttachments[0].loadAction=MTLLoadActionClear;
        rp.colorAttachments[0].storeAction=MTLStoreActionStore;
        rp.colorAttachments[0].clearColor=MTLClearColorMake(0,0,0,0);
        if (depth)
        {
            rp.depthAttachment.texture=depth; rp.depthAttachment.loadAction=MTLLoadActionClear;
            rp.depthAttachment.storeAction=MTLStoreActionDontCare; rp.depthAttachment.clearDepth=reverse?0:1;
        }
        return rp;
    }
    static void complete(id<MTLCommandBuffer> command)
    {
        REQUIRE(command); [command commit]; [command waitUntilCompleted];
        INFO((command.error ? command.error.localizedDescription.UTF8String : "command"));
        REQUIRE(command.status==MTLCommandBufferStatusCompleted);
    }
    std::vector<Pixel> read(id<MTLTexture> image)
    {
        const std::size_t row=image.width*sizeof(Pixel), bytes=row*image.height;
        REQUIRE(row%256==0);
        auto buffer=[device newBufferWithLength:bytes options:MTLResourceStorageModeShared]; REQUIRE(buffer);
        auto command=[queue commandBuffer]; auto blit=[command blitCommandEncoder]; REQUIRE(blit);
        [blit copyFromTexture:image sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0)
            sourceSize:MTLSizeMake(image.width,image.height,1) toBuffer:buffer destinationOffset:0
            destinationBytesPerRow:row destinationBytesPerImage:bytes];
        [blit endEncoding]; complete(command);
        const auto* data=static_cast<const Pixel*>(buffer.contents);
        return {data,data+image.width*image.height};
    }
    id<MTLTexture> plane(Parameters p)
    {
        auto image=texture(PlaneMap,MTLPixelFormatR32Float,4);
        auto command=[queue commandBuffer]; REQUIRE(command);
        for (unsigned slice=0;slice<4;++slice)
        {
            auto rp=pass(image); rp.colorAttachments[0].slice=slice;
            auto encoder=[command renderCommandEncoderWithDescriptor:rp]; REQUIRE(encoder);
            [encoder setRenderPipelineState:plane_map]; [encoder setFragmentBytes:&p length:sizeof(p) atIndex:0];
            [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3]; [encoder endEncoding];
        }
        complete(command); return image;
    }
    std::vector<Pixel> receive(Parameters p,const ALMetalWorldDirectionalShadowConstants& shadows,
        id<MTLTexture> maps,id<MTLTexture> positions=nil,id<MTLTexture> normals=nil)
    {
        auto output=texture(unsigned(p.args[1]),MTLPixelFormatRGBA32Float);
        auto command=[queue commandBuffer]; auto encoder=[command renderCommandEncoderWithDescriptor:pass(output)]; REQUIRE(encoder);
        [encoder setRenderPipelineState:positions ? sphere_receiver : plane_receiver];
        [encoder setFragmentTexture:maps atIndex:0];
        if (positions) { [encoder setFragmentTexture:positions atIndex:1]; [encoder setFragmentTexture:normals atIndex:2]; }
        [encoder setFragmentBytes:&p length:sizeof(p) atIndex:0];
        [encoder setFragmentBytes:&shadows length:sizeof(shadows) atIndex:1];
        [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3]; [encoder endEncoding];
        complete(command); return read(output);
    }
    std::pair<id<MTLBuffer>,id<MTLBuffer>> sphere(simd_float3 centre,float radius)
    {
        std::vector<Vertex> vertices; std::vector<std::uint16_t> indices;
        constexpr float pi=3.14159265358979323846f;
        for (unsigned i=0;i<=Stacks;++i) for (unsigned j=0;j<=Slices;++j)
        {
            const float polar=pi*float(i)/Stacks, around=2*pi*float(j)/Slices;
            const simd_float3 n{std::sin(polar)*std::cos(around),std::cos(polar),std::sin(polar)*std::sin(around)};
            const simd_float3 pos=centre+n*radius;
            vertices.push_back({{pos[0],pos[1],pos[2],1},{n[0],n[1],n[2],0}});
        }
        for (unsigned i=0;i<Stacks;++i) for (unsigned j=0;j<Slices;++j)
        {
            const auto a=std::uint16_t(i*(Slices+1)+j), b=std::uint16_t(a+Slices+1);
            for (auto v:{a,b,std::uint16_t(a+1),std::uint16_t(a+1),b,std::uint16_t(b+1)}) indices.push_back(v);
        }
        auto vb=[device newBufferWithBytes:vertices.data() length:vertices.size()*sizeof(Vertex) options:MTLResourceStorageModeShared];
        auto ib=[device newBufferWithBytes:indices.data() length:indices.size()*sizeof(std::uint16_t) options:MTLResourceStorageModeShared];
        REQUIRE(vb); REQUIRE(ib); return {vb,ib};
    }
    struct SphereScene { id<MTLTexture> maps, positions, normals; };
    SphereScene scene(Parameters p)
    {
        const auto body=sphere({0,0,-Distance},Radius);
        auto occluder=p.occluder[3]>0 ? sphere(p.occluder.xyz,p.occluder[3]) : std::pair<id<MTLBuffer>,id<MTLBuffer>>{};
        auto draw=[&](id<MTLRenderCommandEncoder> encoder,bool tags)
        {
            for (unsigned which=0;which<(occluder.first?2u:1u);++which)
            {
                const auto& mesh=which?occluder:body;
                Parameters current=p; current.args[3]=float(which+1);
                [encoder setVertexBuffer:mesh.first offset:0 atIndex:0];
                [encoder setVertexBytes:&current length:sizeof(current) atIndex:1];
                if (tags) [encoder setFragmentBytes:&current length:sizeof(current) atIndex:0];
                [encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:Stacks*Slices*6
                    indexType:MTLIndexTypeUInt16 indexBuffer:mesh.second indexBufferOffset:0];
            }
        };
        SphereScene result{texture(SphereMap,MTLPixelFormatR32Float,4),
                           texture(SphereOut,MTLPixelFormatRGBA32Float),texture(SphereOut,MTLPixelFormatRGBA32Float)};
        auto command=[queue commandBuffer]; REQUIRE(command);
        auto map_depth=texture(SphereMap,MTLPixelFormatDepth32Float);
        auto rp=pass(result.maps,p.flags[0],map_depth);
        const double far=p.flags[0]?0:1; rp.colorAttachments[0].clearColor=MTLClearColorMake(far,0,0,0);
        auto encoder=[command renderCommandEncoderWithDescriptor:rp]; REQUIRE(encoder);
        [encoder setRenderPipelineState:map]; [encoder setDepthStencilState:p.flags[0]?greater:less];
        [encoder setCullMode:MTLCullModeNone]; draw(encoder,false); [encoder endEncoding];
        auto blit=[command blitCommandEncoder]; REQUIRE(blit);
        for (unsigned slice=1;slice<4;++slice)
            [blit copyFromTexture:result.maps sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0)
                sourceSize:MTLSizeMake(SphereMap,SphereMap,1) toTexture:result.maps destinationSlice:slice
                destinationLevel:0 destinationOrigin:MTLOriginMake(0,0,0)];
        [blit endEncoding];
        auto depth=texture(SphereOut,MTLPixelFormatDepth32Float);
        rp=pass(result.positions,p.flags[0],depth); rp.colorAttachments[1].texture=result.normals;
        rp.colorAttachments[1].loadAction=MTLLoadActionClear; rp.colorAttachments[1].storeAction=MTLStoreActionStore;
        rp.colorAttachments[1].clearColor=MTLClearColorMake(0,0,0,0);
        encoder=[command renderCommandEncoderWithDescriptor:rp]; REQUIRE(encoder);
        [encoder setRenderPipelineState:geometry]; [encoder setDepthStencilState:p.flags[0]?greater:less];
        [encoder setCullMode:MTLCullModeNone]; draw(encoder,true); [encoder endEncoding];
        complete(command); return result;
    }
};

ALMetalWorldDirectionalShadowConstants constants(const Parameters& p,float bias,unsigned quality,bool sphere,
                                                 bool projection_normal_bias=true)
{
    ALMetalWorldDirectionalShadowConstants result;
    for (auto& matrix:result.shadow_matrix) std::memcpy(matrix,&p.to_map,sizeof(matrix));
    const float clip[4]{10,20,30,100}; std::copy_n(clip,4,result.shadow_clip);
    result.resolution[0]=result.resolution[1]=p.args[0];
    result.resolution[2]=result.resolution[3]=p.args[1];
    result.parameters[0]=p.flags[0]?bias:-bias; result.parameters[1]=sphere?.01f:0.f;
    result.parameters[2]=200; result.parameters[3]=p.args[1];
    result.config[0]=4; result.config[2]=p.flags[0]; result.config[3]=quality;
    if (projection_normal_bias)
        result.config[3] |= ALMetalWorldDirectionalShadowConstants::projection_normal_bias;
    return result;
}
simd_float4x4 fit(simd_float3 light,float ys,float clearance,bool reverse)
{
    simd_float3 axis{0,0,-1}; axis=simd_normalize(axis-light*simd_dot(axis,light));
    const simd_float3 across=simd_normalize(simd_cross(axis,light));
    const simd_float3 origin=simd_float3{0,0,-Distance}-axis*ys;
    const float fx=2*ys/4.f, fz=(1-2*clearance)*10.f/3.f;
    const float a=10.1f/9.9f,b=-2.f/9.9f,dz=(reverse?.5f:-.5f)*fz,w0=simd_dot(axis,origin);
    simd_float4x4 result{};
    auto row=[&](unsigned r,simd_float3 v,float c)
    { for (unsigned k=0;k<3;++k) result.columns[k][r]=v[k]; result.columns[3][r]=c; };
    row(0,across*(.5f*fx)+axis*.5f,-.5f*fx*simd_dot(across,origin)-.5f*w0);
    row(1,axis*(.5f*a+.5f),-(.5f*a+.5f)*w0+.5f*b);
    row(2,light*dz+axis*.5f,-dz*simd_dot(light,origin)-.5f*w0); row(3,axis,-w0);
    return result;
}
struct Counts
{
    std::size_t nonfinite=0,range=0,lit=0,dark_lit=0,occluded=0,light_occluded=0;
    float minimum=1,maximum=0; double occluded_sum=0;
};
Counts classify(const std::vector<Pixel>& pixels,bool sphere)
{
    Counts result;
    for (const auto& px:pixels)
    {
        if (!std::isfinite(px[0])) { ++result.nonfinite; continue; }
        result.range+=px[0]<-.00001f || px[0]>1.00001f;
        result.minimum=std::min(result.minimum,px[0]); result.maximum=std::max(result.maximum,px[0]);
        if (px[3]==1 && (!sphere || (px[1]>.2f && px[2]>.05f)))
        { ++result.lit; result.dark_lit+=px[0]<(sphere?.95f:.999f); }
        if (px[3]==2 && (!sphere || px[1]>.05f))
        { ++result.occluded; result.light_occluded+=px[0]>(sphere?.25f:.001f); result.occluded_sum+=px[0]; }
    }
    return result;
}
void report(const std::string& name,const Counts& c,unsigned side,Exports& exports,const std::vector<Pixel>& pixels)
{
    std::ostringstream out;
    out<<std::setprecision(9)<<"{\"cell\":\""<<name<<"\",\"side\":"<<side
       <<",\"nonfinite\":"<<c.nonfinite<<",\"out_of_range\":"<<c.range
       <<",\"minimum\":"<<c.minimum<<",\"maximum\":"<<c.maximum
       <<",\"lit_population\":"<<c.lit<<",\"dark_lit\":"<<c.dark_lit
       <<",\"occluded_population\":"<<c.occluded<<",\"light_occluded\":"<<c.light_occluded
       <<",\"occluded_sum\":"<<c.occluded_sum<<"}\n";
    const auto text=out.str();
    std::cout<<text; exports.image(name,pixels); exports.write(name+".json",text.data(),text.size());
}
}

TEST_CASE("almetal: actual shadow filters preserve lit planes facets and nearby contact shadows",
          "[almetal][shadow-bias-render]")
{
    @autoreleasepool
    {
        Fixture f; Exports exports(f.shader_hash);
        std::cout<<"issue14 production_shader_sha256="<<f.shader_hash<<"\n";
        unsigned cells=0;
        // Explicit old/default and proposed/default pairs. Upstream's sphere
        // hardcodes .028; .022 additionally exercises the actual proposed fit.
        for (unsigned policy=0;policy<2;++policy) for (bool reverse:{false,true})
        {
            const float bias=policy?.0005f:.002f,clearance=policy?.022f:.028f;
            const std::string prefix="policy"+std::to_string(policy)+"_z"+std::to_string(reverse);
            for (unsigned kind=0;kind<6;++kind)
            {
                const float step=kind==0||kind==2||kind==5?0.f:(kind==1||kind==3?.003f:.009f);
                // kinds: self-flat,self-shallow,occluded-flat,occluded-shallow,
                // occluded-steep,silhouette. Self-steep is covered separately below.
                for (unsigned quality=0;quality<4;++quality) for (bool projector:{false,true})
                {
                    Parameters p; p.to_map=matrix_identity_float4x4;
                    p.to_map.columns[3]={.5f,.5f,.5f,1};
                    const float toward=reverse?1.f:-1.f;
                    p.light={0,0,toward,0}; p.args={float(PlaneMap),float(PlaneOut),step,0};
                    p.flags={unsigned(reverse),unsigned(kind==5),0,unsigned(projector)};
                    if (kind>=2&&kind<=4)
                    {
                        // Width2/4/6 reaches1.5/2.5/3.5 texels (including
                        // phase). Put the blocker beyond twice that reach plus
                        // one texel along the normal:4/6/8 for Low/Medium/High.
                        // Upstream's fixed6 applies to its default4-wide tier.
                        const float deep_texels=2.f*(float(quality)+1.5f)+1.f;
                        p.args[3]=toward*(quality==3?.006f:deep_texels/PlaneMap*
                            std::sqrt(1+step*PlaneMap*step*PlaneMap));
                    }
                    auto maps=f.plane(p);
                    const auto pixels=f.receive(p,constants(p,bias,quality,false),maps);
                    const auto c=classify(pixels,false);
                    const auto name=prefix+"_plane"+std::to_string(kind)+"_q"+std::to_string(quality)+"_projector"+std::to_string(projector);
                    CAPTURE(name); report(name,c,PlaneOut,exports,pixels); ++cells;
                    CHECK(c.nonfinite==0); CHECK(c.range==0);
                    if (kind>=2&&kind<=4) { CHECK(c.occluded==PlaneOut*PlaneOut); CHECK(c.light_occluded==0); }
                    else { CHECK(c.lit==(kind==5?65u*PlaneOut:PlaneOut*PlaneOut)); CHECK(c.dark_lit==0); }
                }
            }
            // Same magnified receiver at the steeper upstream slope, no occluder.
            for (unsigned quality=0;quality<4;++quality) for (bool projector:{false,true})
            {
                Parameters p; p.to_map=matrix_identity_float4x4; p.to_map.columns[3]={.5f,.5f,.5f,1};
                p.light={0,0,reverse?1.f:-1.f,0}; p.args={float(PlaneMap),float(PlaneOut),.009f,0};
                p.flags={unsigned(reverse),0,0,unsigned(projector)};
                auto maps=f.plane(p); const auto pixels=f.receive(p,constants(p,bias,quality,false),maps);
                const auto c=classify(pixels,false);
                const auto name=prefix+"_plane_self_steep_q"+std::to_string(quality)+"_projector"+std::to_string(projector);
                CAPTURE(name); report(name,c,PlaneOut,exports,pixels); ++cells;
                CHECK(c.nonfinite==0); CHECK(c.range==0); CHECK(c.lit==PlaneOut*PlaneOut); CHECK(c.dark_lit==0);
            }
            for (unsigned geometry=0;geometry<3;++geometry)
            {
                Parameters p; const auto light=simd_normalize(simd_float3{1,.6f,.2f});
                const float ys=geometry==0?2.f:(geometry==1?5.f:.5f);
                p.to_map=fit(light,ys,clearance,reverse); p.light={light[0],light[1],light[2],0};
                p.args={float(SphereMap),float(SphereOut),0,0}; p.flags={unsigned(reverse),0,1,0};
                if (geometry==2)
                {
                    const auto centre=simd_float3{0,0,-Distance}+light*(Radius+.06f+.02f);
                    p.occluder={centre[0],centre[1],centre[2],.06f};
                }
                auto scene=f.scene(p);
                // Upstream intentionally does not impose a binary contact-edge
                // oracle on PCSS, which legitimately broadens this penumbra.
                for (unsigned quality=0;quality<(geometry==2?3u:4u);++quality)
                {
                    const auto pixels=f.receive(p,constants(p,bias,quality,true),scene.maps,scene.positions,scene.normals);
                    const auto c=classify(pixels,true);
                    const auto name=prefix+"_sphere"+std::to_string(geometry)+"_q"+std::to_string(quality);
                    CAPTURE(name); report(name,c,SphereOut,exports,pixels); ++cells;
                    CHECK(c.nonfinite==0); CHECK(c.range==0); CHECK(c.lit>30000); CHECK(c.dark_lit*200<c.lit);
                    if (geometry==2)
                    { CHECK(c.occluded>1000); CHECK(c.light_occluded==0); CHECK(c.occluded_sum<.02*c.occluded); }
                }
            }
        }
        // 224 plane cells + 44 sphere cells. No adverse cell is dropped.
        CHECK(cells==268);
    }
}

TEST_CASE("almetal: optional shadow normal bias retains the inherited control path",
          "[almetal][shadow-bias-control]")
{
    @autoreleasepool
    {
        Fixture f;
        // The same maps and smooth-shaded mesh exercise both dispatch branches.
        // This is the preserved perspective self-shadow counterexample, not an
        // assertion about the cause of the owner's un-captured avatar artifact.
        for (bool reverse : {false,true})
        {
            Parameters p;
            const auto light=simd_normalize(simd_float3{1,.6f,.2f});
            p.to_map=fit(light,2.f,.028f,reverse);
            p.light={light.x,light.y,light.z,0};
            p.args={float(SphereMap),float(SphereOut),0,0};
            p.flags={unsigned(reverse),0,1,0};
            const auto scene=f.scene(p);
            for (unsigned quality : {2u,3u})
            {
                const auto off=constants(p,.002f,quality,true,false);
                const auto on=constants(p,.002f,quality,true,true);
                REQUIRE(off.config[3]==quality);
                REQUIRE(on.config[3]==(quality|ALMetalWorldDirectionalShadowConstants::projection_normal_bias));
                const auto original=classify(f.receive(p,off,scene.maps,scene.positions,scene.normals),true);
                const auto candidate=classify(f.receive(p,on,scene.maps,scene.positions,scene.normals),true);
                CAPTURE(reverse,quality,original.lit,original.dark_lit,candidate.lit,candidate.dark_lit);
                CHECK(original.nonfinite==0); CHECK(original.range==0); CHECK(original.lit>30000);
                CHECK(candidate.nonfinite==0); CHECK(candidate.range==0); CHECK(candidate.lit>30000);
                // The old fixed-PCF/RPDB path remains the original algorithm.
                CHECK(original.dark_lit*200>original.lit);
                CHECK(candidate.dark_lit*200<candidate.lit);
            }
        }
    }
}

TEST_CASE("almetal: optional shadow bias OFF matches a frozen reference shader",
          "[almetal][shadow-bias-reference-parity]")
{
    const char* reference=std::getenv("ALCHEMY_SHADOW_BIAS_REFERENCE_SOURCE");
    if (!reference || !*reference)
        SKIP("Explicit frozen reference source is required for OFF parity");
    @autoreleasepool
    {
        Fixture current;
        Fixture baseline(reference);
        REQUIRE(current.shader_hash != baseline.shader_hash);
        for (bool reverse : {false,true})
        {
            Parameters p;
            const auto light=simd_normalize(simd_float3{1,.6f,.2f});
            p.to_map=fit(light,2.f,.028f,reverse);
            p.light={light.x,light.y,light.z,0};
            p.args={float(SphereMap),float(SphereOut),0,0};
            p.flags={unsigned(reverse),0,1,0};
            const auto scene=current.scene(p);
            for (unsigned quality=0;quality<4;++quality)
            {
                const auto off=constants(p,.002f,quality,true,false);
                const auto actual=current.receive(p,off,scene.maps,scene.positions,scene.normals);
                // Resources from current's MTLDevice cannot cross an owner
                // device object: build the identical frozen-reference scene.
                const auto reference_scene=baseline.scene(p);
                const auto expected=baseline.receive(p,off,reference_scene.maps,
                    reference_scene.positions,reference_scene.normals);
                CAPTURE(reverse,quality,current.shader_hash,baseline.shader_hash);
                REQUIRE(actual.size()==expected.size());
                CHECK(std::memcmp(actual.data(),expected.data(),actual.size()*sizeof(Pixel))==0);
            }
        }
    }
}

namespace shadow_bias_cost
{
using Clock = std::chrono::steady_clock;
constexpr unsigned Warmups = 30, Measured = 300, Workloads = 6, Legs = 3, Qualities = 4;
constexpr std::uint64_t MaxLogBytes = 16ull * 1024 * 1024;
std::string setting(const char* key)
{ const char* value=std::getenv(key); return value ? value : ""; }
bool sha256(const std::string& value)
{
    return value.size()==64 && std::all_of(value.begin(),value.end(),[](char c)
        { return (c>='0'&&c<='9') || (c>='a'&&c<='f'); });
}
struct Source
{
    std::filesystem::path path;
    std::string bytes, digest;
    struct stat identity{};
    explicit Source(const char* path_key,const char* hash_key)
    {
        path=setting(path_key); const auto expected=setting(hash_key);
        REQUIRE(path.is_absolute()); REQUIRE(sha256(expected));
        const int fd=::open(path.c_str(),O_RDONLY|O_NOFOLLOW); REQUIRE(fd>=0);
        struct stat before{},after{};
        if (::fstat(fd,&before)!=0 || !S_ISREG(before.st_mode) || before.st_size<=0 || before.st_size>4*1024*1024)
        { ::close(fd); FAIL("bounded regular shader source required"); }
        bytes.resize(std::size_t(before.st_size)); std::size_t done=0;
        while (done<bytes.size())
        {
            const auto count=::read(fd,bytes.data()+done,bytes.size()-done);
            if (count<0 && errno==EINTR) continue;
            if (count<=0) { ::close(fd); FAIL("short shader source read"); }
            done+=std::size_t(count);
        }
        const bool observed=::fstat(fd,&after)==0; const bool closed=::close(fd)==0;
        REQUIRE(observed); REQUIRE(closed); REQUIRE(same(before,after)); identity=after;
        digest=hash(bytes); REQUIRE(digest==expected); stable();
    }
    static bool same(const struct stat& a,const struct stat& b)
    {
        return a.st_dev==b.st_dev && a.st_ino==b.st_ino && a.st_size==b.st_size &&
            a.st_mtimespec.tv_sec==b.st_mtimespec.tv_sec && a.st_mtimespec.tv_nsec==b.st_mtimespec.tv_nsec &&
            a.st_ctimespec.tv_sec==b.st_ctimespec.tv_sec && a.st_ctimespec.tv_nsec==b.st_ctimespec.tv_nsec;
    }
    void stable() const
    {
        struct stat now{}; REQUIRE(::lstat(path.c_str(),&now)==0);
        REQUIRE(S_ISREG(now.st_mode)); REQUIRE(same(identity,now));
    }
};
struct Log
{
    int fd=-1;
    std::uint64_t bytes=0;
    Log()
    {
        const std::filesystem::path directory=setting("AL_METAL_SHADOW_BIAS_COST_OUTPUT_DIR");
        REQUIRE(directory.is_absolute());
        struct stat info{}; REQUIRE(::lstat(directory.c_str(),&info)==0);
        REQUIRE(S_ISDIR(info.st_mode)); REQUIRE(info.st_uid==::geteuid());
        REQUIRE((info.st_mode&0077)==0);
        fd=::open((directory/"samples.jsonl").c_str(),O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW,0600);
        REQUIRE(fd>=0);
    }
    ~Log() { if (fd>=0) ::close(fd); }
    void row(const std::string& value)
    {
        REQUIRE(value.size()+bytes+1<=MaxLogBytes);
        const std::string line=value+"\n"; std::size_t done=0;
        while (done<line.size())
        {
            const auto count=::write(fd,line.data()+done,line.size()-done);
            if (count<0 && errno==EINTR) continue;
            REQUIRE(count>0); done+=std::size_t(count);
        }
        bytes+=line.size();
    }
    void finish()
    { REQUIRE(::fsync(fd)==0); const int value=fd; fd=-1; REQUIRE(::close(value)==0); }
};
struct Programs { id<MTLRenderPipelineState> plane, sphere; };
Programs programs(Fixture& f,std::unique_ptr<ALMetalShaderLibrary>& source)
{
    // Reuse the exact fixture pipeline descriptor/specialization routine. Both
    // libraries and both resulting PSOs remain alive through all three legs.
    auto current=std::move(f.library); f.library=std::move(source);
    Programs result{f.pipeline("i14_fullscreen","i14_plane_receiver",{MTLPixelFormatRGBA32Float},false),
                    f.pipeline("i14_fullscreen","i14_sphere_receiver",{MTLPixelFormatRGBA32Float},false)};
    source=std::move(f.library); f.library=std::move(current); return result;
}
struct Workload
{
    std::string name;
    bool sphere=false;
    Parameters parameters;
    id<MTLTexture> maps, positions=nil, normals=nil, output;
    MTLRenderPassDescriptor* pass;
    id<MTLBuffer> parameter_buffer;
    std::array<id<MTLBuffer>,Qualities> shadow_buffers;
    std::array<std::string,Qualities> recipe_hashes;
};
std::vector<Workload> workloads(Fixture& f)
{
    std::vector<Workload> result; result.reserve(Workloads);
    for (unsigned shape=0;shape<3;++shape) for (bool projector:{false,true})
    {
        Workload w{}; w.sphere=shape==2;
        w.name=(shape==0?"flat_shadowed":(shape==1?"slope_shadowed":"perspective_sphere"))+
            std::string(projector?"_projector":"_directional");
        auto& p=w.parameters;
        // All legs use identical proposed-default inputs. This isolates source
        // cost, not the quality effect of switching the application's default.
        p.flags={1,0,unsigned(w.sphere),unsigned(projector)};
        p.args={float(w.sphere?SphereMap:PlaneMap),float(SphereOut),shape==1?.009f:0.f,.05f};
        if (w.sphere)
        {
            const auto light=simd_normalize(simd_float3{1,.6f,.2f});
            p.light={light[0],light[1],light[2],0}; p.args[3]=0;
            p.to_map=fit(light,2.f,.022f,true);
            const auto scene=f.scene(p); w.maps=scene.maps; w.positions=scene.positions; w.normals=scene.normals;
        }
        else
        {
            p.to_map=matrix_identity_float4x4; p.to_map.columns[3]={.5f,.5f,.5f,1};
            p.light={0,0,1,0}; w.maps=f.plane(p);
        }
        w.output=f.texture(SphereOut,MTLPixelFormatRGBA32Float); w.pass=f.pass(w.output);
        w.parameter_buffer=[f.device newBufferWithBytes:&p length:sizeof(p) options:MTLResourceStorageModeShared];
        REQUIRE(w.parameter_buffer);
        for (unsigned quality=0;quality<Qualities;++quality)
        {
            const auto shadows=constants(p,.0005f,quality,w.sphere);
            w.shadow_buffers[quality]=[f.device newBufferWithBytes:&shadows length:sizeof(shadows) options:MTLResourceStorageModeShared];
            REQUIRE(w.shadow_buffers[quality]);
            std::string recipe(reinterpret_cast<const char*>(&p),sizeof(p));
            recipe.append(reinterpret_cast<const char*>(&shadows),sizeof(shadows));
            w.recipe_hashes[quality]=hash(recipe);
        }
        // Initial output residency/clear is outside every timed command.
        auto command=[f.queue commandBuffer]; auto encoder=[command renderCommandEncoderWithDescriptor:w.pass];
        REQUIRE(encoder); [encoder endEncoding]; Fixture::complete(command);
        result.push_back(std::move(w));
    }
    REQUIRE(result.size()==Workloads); return result;
}
struct Sample
{
    double gpu_start_s=0,gpu_end_s=0,gpu_ns=0;
    double encode_wall_ns=0,commit_wait_wall_ns=0,encode_to_completion_wall_ns=0;
};
double elapsed(Clock::time_point a,Clock::time_point b)
{ return std::chrono::duration<double,std::nano>(b-a).count(); }
Sample sample(Fixture& f,const Workload& w,const Programs& p,unsigned quality,
              dispatch_semaphore_t completion,Clock::time_point deadline)
{
    const auto begin=Clock::now();
    auto command=[f.queue commandBuffer]; REQUIRE(command);
    command.label=@"Issue14 single shadow receiver pass";
    auto encoder=[command renderCommandEncoderWithDescriptor:w.pass]; REQUIRE(encoder);
    [encoder setRenderPipelineState:w.sphere?p.sphere:p.plane];
    [encoder setFragmentTexture:w.maps atIndex:0];
    if (w.sphere) { [encoder setFragmentTexture:w.positions atIndex:1]; [encoder setFragmentTexture:w.normals atIndex:2]; }
    [encoder setFragmentBuffer:w.parameter_buffer offset:0 atIndex:0];
    [encoder setFragmentBuffer:w.shadow_buffers[quality] offset:0 atIndex:1];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3]; [encoder endEncoding];
    [command addCompletedHandler:^(id<MTLCommandBuffer>) { dispatch_semaphore_signal(completion); }];
    const auto encoded=Clock::now(); REQUIRE(encoded<deadline);
    const auto remaining=std::chrono::duration_cast<std::chrono::nanoseconds>(deadline-encoded).count();
    const auto timeout=std::min<std::int64_t>(5*NSEC_PER_SEC,remaining);
    [command commit];
    const auto wait=dispatch_semaphore_wait(completion,dispatch_time(DISPATCH_TIME_NOW,timeout));
    const auto completed=Clock::now();
    REQUIRE(wait==0); INFO((command.error?command.error.localizedDescription.UTF8String:"cost completion"));
    REQUIRE(command.status==MTLCommandBufferStatusCompleted); REQUIRE_FALSE(command.error);
    Sample result; result.gpu_start_s=command.GPUStartTime; result.gpu_end_s=command.GPUEndTime;
    REQUIRE(std::isfinite(result.gpu_start_s)); REQUIRE(std::isfinite(result.gpu_end_s));
    REQUIRE(result.gpu_start_s>0); REQUIRE(result.gpu_end_s>result.gpu_start_s);
    result.gpu_ns=(result.gpu_end_s-result.gpu_start_s)*1e9;
    result.encode_wall_ns=elapsed(begin,encoded); result.commit_wait_wall_ns=elapsed(encoded,completed);
    result.encode_to_completion_wall_ns=elapsed(begin,completed); return result;
}
double quantile(std::vector<double> values,double fraction)
{
    REQUIRE(values.size()==Measured); std::sort(values.begin(),values.end());
    const double position=(values.size()-1)*fraction; const auto lo=std::size_t(position);
    const auto hi=std::min(lo+1,values.size()-1); return values[lo]+(values[hi]-values[lo])*(position-lo);
}
}

TEST_CASE("almetal: opt-in matched shadow receiver command GPU cost",
          "[.][shadow-bias-cost]")
{
    using namespace shadow_bias_cost;
#if !defined(NDEBUG)
    FAIL("Shadow receiver cost requires an optimized build");
#endif
    REQUIRE(setting("AL_METAL_SHADOW_BIAS_COST")=="1");
    REQUIRE(setting("AL_METAL_SHADOW_BIAS_COST_QUALITY_GATE")=="passed");
    REQUIRE(setting("MTL_DEBUG_LAYER")=="0"); REQUIRE(setting("MTL_SHADER_VALIDATION")=="0");
    for (const char* key:{"MTL_CAPTURE_ENABLED","MTL_HUD_ENABLED","MTL_HUD_INSIGHTS_ENABLED"})
        REQUIRE((setting(key).empty() || setting(key)=="0"));
    REQUIRE(setting("ALCHEMY_METAL_DIAGNOSTIC_DIRECTORY").empty());
    REQUIRE_FALSE(ALMetalDevice::commandTimingEnabled());
    @autoreleasepool
    {
        REQUIRE_FALSE([MTLCaptureManager sharedCaptureManager].isCapturing);
        Source baseline("AL_METAL_SHADOW_BIAS_COST_BASELINE_SHADER","AL_METAL_SHADOW_BIAS_COST_BASELINE_SHA256");
        Source candidate("AL_METAL_SHADOW_BIAS_COST_CANDIDATE_SHADER","AL_METAL_SHADOW_BIAS_COST_CANDIDATE_SHA256");
        const auto production=std::filesystem::path(__FILE__).parent_path().parent_path()/"shaders/almetal_builtin.metal";
        REQUIRE(std::filesystem::canonical(candidate.path)==std::filesystem::canonical(production));
        REQUIRE(baseline.digest!=candidate.digest);
        Log log;
        Fixture f; REQUIRE(f.shader_hash==candidate.digest);
        auto baseline_library=ALMetalShaderLibrary::compileSource(*f.owner,baseline.bytes+Wrappers,
            "Issue14 frozen baseline shadow cost",&f.error); INFO(f.error); REQUIRE(baseline_library);
        const auto baseline_programs=programs(f,baseline_library);
        const Programs candidate_programs{f.plane_receiver,f.sphere_receiver};
        auto inputs=workloads(f);
        const auto completion=dispatch_semaphore_create(0); REQUIRE(completion);
        const std::array<const char*,Legs> legs{"baseline","candidate","restored"};
        log.row("{\"event\":\"header\",\"schema\":1,\"baseline_shader_sha256\":\""+baseline.digest+
            "\",\"candidate_shader_sha256\":\""+candidate.digest+"\",\"wrapper_sha256\":\""+hash(Wrappers)+
            "\",\"warmups_per_cell\":30,\"measured_per_cell\":300,\"workloads\":6,\"qualities\":4,\"legs\":3,"
            "\"expected_sample_rows\":23760,\"maximum_log_bytes\":16777216,\"measurement_loop_deadline_seconds\":180,"
            "\"per_command_completion_timeout_seconds\":5,\"quality_gate\":\"external_root_assertion_only\","
            "\"gpu_scope\":\"native GPUStartTime to GPUEndTime: clear plus one receiver fragment pass plus store\","
            "\"cpu_scope\":\"encode wall includes native CB/encoder creation and completion-handler registration; commit_wait is separate wall, not CPU thread time\","
            "\"excluded_costs\":\"source compilation,PSO/input/output/constant-buffer allocation,map generation,readback,logging,teardown\","
            "\"inputs\":\"identical reverse-Z512-square resources;bias0.0005,perspective-clearance0.022 across all legs\","
            "\"not_claimed\":\"isolated fragment duration,viewer frame time,FPS,cold-storage behavior,full owner cost,quality validation\"}");
        std::cout<<"issue14 cost baseline_shader_sha256="<<baseline.digest<<" candidate_shader_sha256="<<candidate.digest<<"\n";
        std::uint64_t rows=0,measured_rows=0,warmup_rows=0,cells=0;
        const auto deadline=Clock::now()+std::chrono::seconds(180);
        for (unsigned leg=0;leg<Legs;++leg) for (unsigned quality=0;quality<Qualities;++quality)
            for (const auto& w:inputs)
        {
            baseline.stable(); candidate.stable();
            const auto& selected=leg==1?candidate_programs:baseline_programs;
            const auto& digest=leg==1?candidate.digest:baseline.digest;
            std::vector<double> gpu,encode,settled; gpu.reserve(Measured); encode.reserve(Measured); settled.reserve(Measured);
            for (unsigned index=0;index<Warmups+Measured;++index)
            {
                @autoreleasepool
                {
                    REQUIRE(Clock::now()<deadline);
                    CAPTURE(leg,quality,w.name,index);
                    const auto value=sample(f,w,selected,quality,completion,deadline);
                    const bool warmup=index<Warmups;
                    std::ostringstream row; row<<std::setprecision(17)
                        <<"{\"event\":\"sample\",\"leg\":\""<<legs[leg]<<"\",\"shader_sha256\":\""<<digest
                        <<"\",\"workload\":\""<<w.name<<"\",\"quality\":"<<quality<<",\"sample\":"<<index
                        <<",\"warmup\":"<<(warmup?"true":"false")<<",\"gpu_start_s\":"<<value.gpu_start_s
                        <<",\"gpu_end_s\":"<<value.gpu_end_s<<",\"gpu_ns\":"<<value.gpu_ns
                        <<",\"encode_wall_ns\":"<<value.encode_wall_ns<<",\"commit_wait_wall_ns\":"<<value.commit_wait_wall_ns
                        <<",\"encode_to_completion_wall_ns\":"<<value.encode_to_completion_wall_ns<<"}";
                    log.row(row.str()); ++rows;
                    if (warmup) ++warmup_rows;
                    else { ++measured_rows; gpu.push_back(value.gpu_ns); encode.push_back(value.encode_wall_ns);
                           settled.push_back(value.commit_wait_wall_ns); }
                }
            }
            baseline.stable(); candidate.stable();
            std::ostringstream summary; summary<<std::setprecision(17)
                <<"{\"event\":\"cell_summary\",\"leg\":\""<<legs[leg]<<"\",\"shader_sha256\":\""<<digest
                <<"\",\"workload\":\""<<w.name<<"\",\"quality\":"<<quality
                <<",\"recipe_sha256\":\""<<w.recipe_hashes[quality]<<"\",\"width\":512,\"height\":512,\"reverse_z\":true"
                <<",\"warmups\":30,\"measured\":300,\"gpu_p50_ns\":"<<quantile(gpu,.5)
                <<",\"gpu_p95_ns\":"<<quantile(gpu,.95)<<",\"gpu_p99_ns\":"<<quantile(gpu,.99)
                <<",\"encode_wall_p50_ns\":"<<quantile(encode,.5)<<",\"commit_wait_wall_p50_ns\":"<<quantile(settled,.5)<<"}";
            log.row(summary.str()); std::cout<<summary.str()<<"\n"; ++cells;
        }
        REQUIRE(rows==23760); REQUIRE(measured_rows==21600); REQUIRE(warmup_rows==2160); REQUIRE(cells==72);
        baseline.stable(); candidate.stable(); REQUIRE_FALSE(ALMetalDevice::commandTimingEnabled());
        REQUIRE_FALSE([MTLCaptureManager sharedCaptureManager].isCapturing);
        log.row("{\"event\":\"footer\",\"complete\":true,\"sample_rows\":23760,\"measured_rows\":21600,"
                "\"warmup_rows\":2160,\"cells\":72,\"source_files_stable\":true}");
        log.finish();
    }
}

TEST_CASE("almetal: differing shadow footprints retain smooth receivers across cascade transitions",
          "[almetal][shadow-bias-transitions]")
{
    @autoreleasepool
    {
        Fixture f;
        unsigned cells=0;
        for (bool reverse : {false,true}) for (bool contact : {false,true})
        {
            Parameters p;
            const auto light=simd_normalize(simd_float3{1,.6f,.2f});
            p.light={light.x,light.y,light.z,0};
            p.args={float(SphereMap),float(SphereOut),0,0};
            p.flags={unsigned(reverse),0,1,0};
            if (contact)
            {
                const auto centre=simd_float3{0,0,-Distance}+light*(Radius+.06f+.02f);
                p.occluder={centre.x,centre.y,centre.z,.06f};
            }
            // Every map is rasterized independently with a distinct physical
            // perspective fit. All fits resolve this close contact; the separate
            // 2m/5m counterexamples exercise much longer perspective texels.
            constexpr std::array<float,4> origins{.45f,.46f,.48f,.5f};
            std::array<simd_float4x4,4> matrices{};
            p.to_map=fit(light,origins[0],.022f,reverse);
            auto geometry=f.scene(p);
            for (unsigned cascade=0;cascade<4;++cascade)
            {
                // The authored fit must contain the entire analytic sphere,
                // as generateSunShadow's fitted bounds do. For light/axis
                // orthogonal, max(D/W)=R/sqrt(ys^2-R^2). Enforce clearance
                // independently of the raster output before testing a filter.
                const double ys=origins[cascade], r=Radius, clearance=.022;
                const double fz=(1-2*clearance)*10/3;
                const double minimum=.5-.5*fz*r/std::sqrt(ys*ys-r*r);
                CAPTURE(cascade,ys,minimum);
                REQUIRE(minimum>=clearance);
                p.to_map=matrices[cascade]=fit(light,origins[cascade],.022f,reverse);
                const auto source=f.scene(p);
                auto command=[f.queue commandBuffer];
                auto blit=[command blitCommandEncoder]; REQUIRE(blit);
                [blit copyFromTexture:source.maps sourceSlice:0 sourceLevel:0
                    sourceOrigin:MTLOriginMake(0,0,0) sourceSize:MTLSizeMake(SphereMap,SphereMap,1)
                    toTexture:geometry.maps destinationSlice:cascade destinationLevel:0
                    destinationOrigin:MTLOriginMake(0,0,0)];
                [blit endEncoding]; Fixture::complete(command);
            }
            for (unsigned cascades : {2u,4u})
            for (float first_split : {.14f,.20f,.30f,.45f,.70f})
            for (unsigned quality=0;quality<(contact?3u:4u);++quality)
            {
                auto shadows=constants(p,.0005f,quality,true);
                shadows.config[0]=cascades;
                const std::array<float,4> clips=cascades==2u
                    ? std::array<float,4>{first_split,3,4,10}
                    : std::array<float,4>{first_split,first_split*2,first_split*3,10};
                std::copy(clips.begin(),clips.end(),shadows.shadow_clip);
                for (unsigned cascade=0;cascade<4;++cascade)
                    std::memcpy(shadows.shadow_matrix[cascade],&matrices[cascade],sizeof(matrices[cascade]));
                const auto pixels=f.receive(p,shadows,geometry.maps,geometry.positions,geometry.normals);
                const auto c=classify(pixels,true);
                CAPTURE(reverse,contact,cascades,first_split,quality,c.dark_lit,c.lit,c.light_occluded,c.occluded);
                CHECK(c.nonfinite==0); CHECK(c.range==0); CHECK(c.lit>30000);
                CHECK(c.dark_lit*200<c.lit);
                if (contact)
                {
                    CHECK(c.occluded>1000); CHECK(c.light_occluded==0);
                    CHECK(c.occluded_sum<.02*c.occluded);
                }
                std::cout<<"issue14_cascade_cell reverse="<<reverse<<" contact="<<contact
                    <<" cascades="<<cascades<<" first_split="<<first_split<<" quality="<<quality
                    <<" lit="<<c.lit<<" false_dark="<<c.dark_lit<<" occluded="<<c.occluded
                    <<" false_lit="<<c.light_occluded<<" occluded_sum="<<c.occluded_sum<<'\n';
                ++cells;
            }
        }
        CHECK(cells==140);
    }
}

TEST_CASE("almetal: actual clamped caster outside the receiving camera retains its shadow",
          "[almetal][shadow-bias-offscreen-caster]")
{
    @autoreleasepool
    {
        Fixture f;
        // The fixture owns the library longer than this renderer; keep the exact
        // source+wrapper library without silently loading another bundled build.
        const std::shared_ptr<const ALMetalShaderLibrary> library(
            f.library.get(),[](const ALMetalShaderLibrary*){});
        auto renderer=ALMetalWorldGBufferRenderer::create(*f.owner,1,library,&f.error);
        INFO(f.error); REQUIRE(renderer);
        auto arena=ALMetalWorldFrameData::create(*f.owner,&f.error); REQUIRE(arena);
        renderer->setFrameData(arena);
        ALMetalTextureDescriptor td;
        td.type=ALMetalTextureType::texture_2d_array; td.array_length=4;
        td.width=td.height=PlaneMap; td.format=ALMetalPixelFormat::r32_float;
        td.usage=ALMetalTextureUsage::shader_read|ALMetalTextureUsage::render_target;
        auto maps=ALMetalTexture::create(*f.owner,td,&f.error); REQUIRE(maps);
        ALMetalBufferDescriptor bd;
        bd.storage=ALMetalStorageMode::shared; bd.length=4*sizeof(simd_float4);
        auto vertices=ALMetalBuffer::create(*f.owner,bd,&f.error); REQUIRE(vertices);
        const std::array<std::uint16_t,6> indices{0,1,2,2,1,3};
        bd.length=sizeof(indices);
        auto index_buffer=ALMetalBuffer::create(*f.owner,bd,&f.error); REQUIRE(index_buffer);
        REQUIRE(index_buffer->write(0,indices.data(),sizeof(indices),&f.error));
        std::uint64_t frame=0;
        for (bool reverse : {false,true}) for (bool clamp : {false,true})
        {
            // A main receiver camera containing |z|<=.1 cannot see this caster
            // at |z|=2. The shadow fit's near clip excludes it as well. Only the
            // real native depth-clamp path can preserve the admitted shadow.
            const float caster_z=reverse?2.f:-2.f;
            const std::array<simd_float4,4> positions{{
                {-.1f,-.1f,caster_z,1},{.1f,-.1f,caster_z,1},
                {-.1f,.1f,caster_z,1},{.1f,.1f,caster_z,1}}};
            for (const auto& position:positions) CHECK(std::abs(position.z*10)>1);
            REQUIRE(vertices->write(0,positions.data(),sizeof(positions),&f.error));
            ALMetalWorldSpotShadowBatch batch;
            batch.vertices=vertices.get(); batch.vertex_count=4;
            batch.indices=index_buffer.get(); batch.index_count=6; batch.double_sided=true;
            batch.modelview_projection[0]=batch.modelview_projection[5]=2;
            batch.modelview_projection[10]=reverse?1.f:2.f;
            batch.modelview_projection[14]=reverse?.5f:0.f;
            batch.modelview_projection[15]=1;
            ALMetalWorldSpotShadowScene scene;
            scene.batches=&batch; scene.batch_count=1; scene.width=scene.height=PlaneMap;
            scene.reverse_z=reverse; scene.depth_clamp=clamp;
            arena->beginFrame(++frame);
            REQUIRE(renderer->renderSpotShadow(*maps,0,scene,&f.error)); INFO(f.error);
            REQUIRE(f.owner->waitUntilIdle(&f.error));
            float centre=-1;
            REQUIRE(maps->readback(*f.owner,0,0,{PlaneMap/2,PlaneMap/2,1,1},&centre,4,&f.error));
            CHECK(centre==(clamp?(reverse?1.f:0.f):(reverse?0.f:1.f)));
            for (unsigned quality=0;quality<4;++quality) for (bool projector : {false,true})
            {
                Parameters p; p.to_map=matrix_identity_float4x4;
                p.to_map.columns[3]={.5f,.5f,.5f,1};
                p.args={float(PlaneMap),float(PlaneOut),0,0};
                p.flags={unsigned(reverse),0,0,unsigned(projector)};
                p.light={0,0,reverse?1.f:-1.f,0};
                auto shadows=constants(p,projector?.0002f:.0005f,quality,false);
                shadows.config[1]=0xe;
                shadows.parameters[1]=projector?.04f:.01f;
                const auto pixels=f.receive(p,shadows,(__bridge id<MTLTexture>)maps->nativeHandle());
                const auto c=classify(pixels,false);
                CAPTURE(reverse,clamp,quality,projector,centre,c.minimum,c.maximum);
                CHECK(c.nonfinite==0); CHECK(c.range==0);
                for (const auto& pixel:pixels)
                    CHECK((clamp?pixel[0]<.001f:pixel[0]>.999f));
                std::cout<<"issue14_offscreen_caster reverse="<<reverse<<" clamp="<<clamp
                    <<" quality="<<quality<<" projector="<<projector
                    <<" min="<<c.minimum<<" max="<<c.maximum<<'\n';
            }
        }
    }
}
