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
 * High and Ultra use the qualified Issue167 correction. Low and Medium keep
 * the original filter and its explicitly retained perspective limitations.
 * The oracle is geometric visibility, never a second copy of the filter/bias.
 */
#include "../almetalworld.h"
#import <Metal/Metal.h>
#include <CommonCrypto/CommonDigest.h>
#include <simd/simd.h>
#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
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

struct Fixture
{
    std::string error, shader_hash;
    std::unique_ptr<ALMetalDevice> owner;
    std::unique_ptr<ALMetalShaderLibrary> library, original_library;
    id<MTLDevice> device;
    id<MTLCommandQueue> queue;
    id<MTLRenderPipelineState> plane_map, map, geometry, plane_receiver, sphere_receiver;
    id<MTLRenderPipelineState> original_plane_receiver = nil, original_sphere_receiver = nil;
    id<MTLDepthStencilState> less, greater;
    explicit Fixture(bool with_original_reference = false)
    {
        owner=ALMetalDevice::create(&error); INFO(error); REQUIRE(owner);
        device=(__bridge id<MTLDevice>)owner->nativeHandle(); REQUIRE(device);
        queue=[device newCommandQueue]; REQUIRE(queue);
        const auto source_path=std::filesystem::path(__FILE__).parent_path().parent_path()/"shaders/almetal_builtin.metal";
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
        if (with_original_reference)
        {
            // Force just the production quality-dispatch guard to its retained
            // original helper. No filter arithmetic or baseline file is copied.
            std::string original_source=source;
            const auto begin=original_source.find("static float almetal_shadow_map_filter(");
            REQUIRE(begin!=std::string::npos);
            const auto end=original_source.find("\nstatic float almetal_directional_shadow(",begin);
            REQUIRE(end!=std::string::npos);
            const std::string guard="if (almetal_shadow_quality(shadows) < 2u)";
            const auto at=original_source.find(guard,begin);
            REQUIRE(at!=std::string::npos); REQUIRE(at<end);
            REQUIRE(original_source.find(guard,at+guard.size())>=end);
            original_source.replace(at,guard.size(),"if (true)");
            REQUIRE(hash(original_source)!=shader_hash);
            auto selected=std::move(library);
            library=ALMetalShaderLibrary::compileSource(*owner,original_source+Wrappers,
                "Shadow policy reference using retained original filter",&error);
            INFO(error); REQUIRE(library);
            original_plane_receiver=pipeline("i14_fullscreen","i14_plane_receiver",{MTLPixelFormatRGBA32Float},false);
            original_sphere_receiver=pipeline("i14_fullscreen","i14_sphere_receiver",{MTLPixelFormatRGBA32Float},false);
            original_library=std::move(library);
            library=std::move(selected);
        }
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
        id<MTLTexture> maps,id<MTLTexture> positions=nil,id<MTLTexture> normals=nil,bool original=false)
    {
        auto output=texture(unsigned(p.args[1]),MTLPixelFormatRGBA32Float);
        auto command=[queue commandBuffer]; auto encoder=[command renderCommandEncoderWithDescriptor:pass(output)]; REQUIRE(encoder);
        const auto program=positions ? (original ? original_sphere_receiver : sphere_receiver)
                                     : (original ? original_plane_receiver : plane_receiver);
        REQUIRE(program); [encoder setRenderPipelineState:program];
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

ALMetalWorldDirectionalShadowConstants constants(const Parameters& p,float bias,unsigned quality,bool sphere)
{
    ALMetalWorldDirectionalShadowConstants result;
    for (auto& matrix:result.shadow_matrix) std::memcpy(matrix,&p.to_map,sizeof(matrix));
    const float clip[4]{10,20,30,100}; std::copy_n(clip,4,result.shadow_clip);
    result.resolution[0]=result.resolution[1]=p.args[0];
    result.resolution[2]=result.resolution[3]=p.args[1];
    result.parameters[0]=p.flags[0]?bias:-bias; result.parameters[1]=sphere?.01f:0.f;
    result.parameters[2]=200; result.parameters[3]=p.args[1];
    result.config[0]=4; result.config[2]=p.flags[0]; result.config[3]=quality;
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
void report(const std::string& name,const Counts& c,unsigned side)
{
    std::ostringstream out;
    out<<std::setprecision(9)<<"{\"cell\":\""<<name<<"\",\"side\":"<<side
       <<",\"nonfinite\":"<<c.nonfinite<<",\"out_of_range\":"<<c.range
       <<",\"minimum\":"<<c.minimum<<",\"maximum\":"<<c.maximum
       <<",\"lit_population\":"<<c.lit<<",\"dark_lit\":"<<c.dark_lit
       <<",\"occluded_population\":"<<c.occluded<<",\"light_occluded\":"<<c.light_occluded
       <<",\"occluded_sum\":"<<c.occluded_sum<<"}\n";
    std::cout<<out.str();
}
}

TEST_CASE("almetal: actual shadow filters preserve lit planes facets and nearby contact shadows",
          "[almetal][shadow-bias-render]")
{
    @autoreleasepool
    {
        Fixture f;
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
                    CAPTURE(name); report(name,c,PlaneOut); ++cells;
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
                CAPTURE(name); report(name,c,PlaneOut); ++cells;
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
                    CAPTURE(name); report(name,c,SphereOut); ++cells;
                    CHECK(c.nonfinite==0); CHECK(c.range==0); CHECK(c.lit>30000);
                    if (geometry<2 && quality<2) CHECK(c.dark_lit*200>c.lit);
                    else CHECK(c.dark_lit*200<c.lit);
                    if (geometry==2)
                    { CHECK(c.occluded>1000); CHECK(c.light_occluded==0); CHECK(c.occluded_sum<.02*c.occluded); }
                }
            }
        }
        // 224 plane cells + 44 sphere cells. No adverse cell is dropped.
        CHECK(cells==268);
    }
}

TEST_CASE("almetal: High and Ultra correct the preserved perspective self-shadow counterexample",
          "[almetal][shadow-bias-control]")
{
    @autoreleasepool
    {
        Fixture f(true);
        // Both programs use the same maps, mesh and constant buffers. The
        // reference forces only the dispatch guard to the actual old helper.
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
                const auto shadows=constants(p,.002f,quality,true);
                const auto original=classify(f.receive(p,shadows,scene.maps,scene.positions,scene.normals,true),true);
                const auto corrected=classify(f.receive(p,shadows,scene.maps,scene.positions,scene.normals),true);
                CAPTURE(reverse,quality,original.lit,original.dark_lit,corrected.lit,corrected.dark_lit);
                CHECK(original.nonfinite==0); CHECK(original.range==0); CHECK(original.lit>30000);
                CHECK(corrected.nonfinite==0); CHECK(corrected.range==0); CHECK(corrected.lit>30000);
                CHECK(original.dark_lit*200>original.lit);
                CHECK(corrected.dark_lit*200<corrected.lit);
            }
        }
    }
}

TEST_CASE("almetal: Low and Medium preserve original receiver output byte for byte",
          "[almetal][shadow-bias-reference-parity]")
{
    @autoreleasepool
    {
        Fixture f(true);
        for (bool reverse : {false,true}) for (bool projector : {false,true})
        {
            Parameters p;
            const auto light=simd_normalize(simd_float3{1,.6f,.2f});
            p.to_map=fit(light,2.f,.028f,reverse);
            p.light={light.x,light.y,light.z,0};
            p.args={float(SphereMap),float(SphereOut),0,0};
            p.flags={unsigned(reverse),0,1,unsigned(projector)};
            const auto scene=f.scene(p);
            for (unsigned quality : {0u,1u})
            {
                const auto shadows=constants(p,.002f,quality,true);
                const auto actual=f.receive(p,shadows,scene.maps,scene.positions,scene.normals);
                const auto expected=f.receive(p,shadows,scene.maps,scene.positions,scene.normals,true);
                CAPTURE(reverse,projector,quality,f.shader_hash);
                REQUIRE(actual.size()==expected.size());
                CHECK(std::memcmp(actual.data(),expected.data(),actual.size()*sizeof(Pixel))==0);
            }
        }
    }
}

TEST_CASE("almetal: differing shadow footprints retain smooth receivers across cascade transitions",
          "[almetal][shadow-bias-transitions]")
{
    @autoreleasepool
    {
        Fixture f(true);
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
                if (quality>=2) CHECK(c.dark_lit*200<c.lit);
                else
                {
                    const auto original=f.receive(p,shadows,geometry.maps,geometry.positions,geometry.normals,true);
                    REQUIRE(pixels.size()==original.size());
                    CHECK(std::memcmp(pixels.data(),original.data(),pixels.size()*sizeof(Pixel))==0);
                }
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
