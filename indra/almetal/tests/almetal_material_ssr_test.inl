/**
 * @file almetal_material_ssr_test.inl
 * @brief Manual frozen-library production material SSR parity/cost (PPD-328).
 * SPDX-License-Identifier: LGPL-2.1-or-later
 *
 * Included by the transparency fixture owner, never a default CTest suite.
 * Original contract: 1eb44bbd1b, class3/deferred/reflectionProbeF.glsl,
 * legacyProbeFinish: one sample, independent lobe mixes, then hero finishes.
 * A timing difference does not establish generated CSE or viewer FPS.
 */
#include <CommonCrypto/CommonDigest.h>
#include <sstream>

namespace material_ssr_test
{
using Clock = std::chrono::steady_clock;
constexpr Pixel seed{0x2800,0x2c00,0x3000,0x3800};
constexpr unsigned warmups=4, repeats=12;

std::string requiredFile(const char* key)
{
    const char* value=std::getenv(key); INFO(key);
    REQUIRE(value); REQUIRE(*value); REQUIRE(std::filesystem::is_regular_file(value));
    return value;
}
std::string libraryHash(const std::string& path)
{
    std::ifstream input(path,std::ios::binary); REQUIRE(input.good());
    CC_SHA256_CTX context; REQUIRE(CC_SHA256_Init(&context));
    std::array<char,65536> bytes{};
    while(input)
    {
        input.read(bytes.data(),bytes.size());
        REQUIRE(CC_SHA256_Update(&context,bytes.data(),static_cast<CC_LONG>(input.gcount())));
    }
    REQUIRE(input.eof());
    std::array<unsigned char,CC_SHA256_DIGEST_LENGTH> digest{};
    REQUIRE(CC_SHA256_Final(digest.data(),&context));
    std::ostringstream result; result<<std::hex<<std::setfill('0');
    for(auto byte:digest)result<<std::setw(2)<<unsigned(byte);
    return result.str();
}
bool enabled(const char* key)
{ const char* value=std::getenv(key);return value&&*value&&std::strcmp(value,"0")!=0; }
double ms(Clock::time_point first,Clock::time_point last)
{ return std::chrono::duration<double,std::milli>(last-first).count(); }
std::uint64_t threadCPU()
{
    timespec value{};REQUIRE(clock_gettime(CLOCK_THREAD_CPUTIME_ID,&value)==0);
    return std::uint64_t(value.tv_sec)*1000000000ull+std::uint64_t(value.tv_nsec);
}
float half(std::uint16_t value)
{
    const unsigned exponent=(value>>10)&31u,mantissa=value&1023u;
    const float magnitude=exponent?std::ldexp(float(1024u+mantissa),int(exponent)-25)
                                  :std::ldexp(float(mantissa),-24);
    return value&0x8000u?-magnitude:magnitude;
}

// Every arm uses the exact same authored resources, independently cleared
// destinations and its own renderer/frame arena. Neither library is compiled
// from a test wrapper, and builtin/runtime source fallback is not used.
struct Pair
{
    std::string error;
    std::array<std::string,2> paths{
        requiredFile("ALCHEMY_MATERIAL_SSR_BASELINE_LIBRARY"),
        requiredFile("ALCHEMY_MATERIAL_SSR_CANDIDATE_LIBRARY")};
    std::array<std::string,2> hashes{libraryHash(paths[0]),libraryHash(paths[1])};
    std::shared_ptr<ALMetalDevice> device;
    std::unique_ptr<Fixture> f;
    std::unique_ptr<ALMetalWorldGBufferRenderer> candidate;
    std::shared_ptr<ALMetalWorldFrameData> candidate_data;
    std::uint64_t generation=2;
    Pair()
    {
        REQUIRE(hashes[0]!=hashes[1]);
        device=ALMetalDevice::create(&error,ALMetalResourcePlanMode::enabled);
        INFO(error); REQUIRE(device);
        REQUIRE(device->resourcePlanningMode()==ALMetalResourcePlanMode::enabled);
        std::shared_ptr<const ALMetalShaderLibrary> baseline=ALMetalShaderLibrary::loadFile(*device,paths[0],&error);
        INFO(error); REQUIRE(baseline);
        std::shared_ptr<const ALMetalShaderLibrary> selected=ALMetalShaderLibrary::loadFile(*device,paths[1],&error);
        INFO(error); REQUIRE(selected);
        f=std::make_unique<Fixture>(device,baseline);
        candidate=ALMetalWorldGBufferRenderer::create(*device,1,selected,&error);
        INFO(error); REQUIRE(candidate);
        candidate_data=ALMetalWorldFrameData::create(*device,&error);REQUIRE(candidate_data);
        candidate->setFrameData(candidate_data);
        std::cout<<"material_ssr_libraries baseline="<<paths[0]<<" baseline_sha256="<<hashes[0]
                 <<" candidate="<<paths[1]<<" candidate_sha256="<<hashes[1]
                 <<" resource_planning=enabled production_material_PSO=1 CSE=unknown\n";
    }
    struct Result
    {
        Planes planes;
        double gpu_ms=0,encode_commit_wall_ms=0,completion_wall_ms=0,thread_cpu_ms=0;
        ALMetalCommandGPUTime timestamps;
    };
    Result render(Inputs& input,unsigned arm,bool readback=true)
    {
        REQUIRE(arm<2);
        auto& owner=arm?*candidate:*f->renderer;
        auto& arena=arm?*candidate_data:*f->data;
        // Upload, seed/readback, PSO creation and file IO are outside timing.
        auto gbuffer=input.seeded(true,input.scene.water_haze!=nullptr),composed=input.seeded(false);
        auto scene=input.scene;scene.gbuffer=gbuffer.get();scene.composed_lighting=composed.get();
        // Material does not select prepared simple-alpha pipelines.
        scene.forward_probe_projection_valid=false;
        arena.beginFrame(generation++);
        const auto cpu_start=threadCPU();const auto start=Clock::now();
        REQUIRE(owner.beginCommandBatch("Frozen-library production material SSR owner",&error));
        auto output=owner.renderOpaquePostDeferred(scene,&error);INFO(error);REQUIRE(output);
        auto completion=owner.commandBatchCompletion();REQUIRE(completion);
        REQUIRE(owner.commitCommandBatch(&error));const auto committed=Clock::now();
        REQUIRE(device->waitUntilIdle(&error));INFO(error);REQUIRE(completion->isComplete());
        Result result;
        REQUIRE(completion->gpuTime(result.timestamps)==ALMetalCommandTimingStatus::ready);
        const auto finished=Clock::now();const auto cpu_end=threadCPU();
        result.gpu_ms=result.timestamps.elapsed_nanoseconds/1e6;
        result.encode_commit_wall_ms=ms(start,committed);
        result.completion_wall_ms=ms(start,finished);
        result.thread_cpu_ms=(cpu_end-cpu_start)/1e6;
        if(readback)
        {
            result.planes=f->read(*output);
            const auto retained=f->read(*gbuffer);
            const auto far=std::bit_cast<std::uint32_t>(input.cell.reverse?0.f:1.f);
            CHECK(std::all_of(retained.depth.begin(),retained.depth.end(),[far](auto v){return v==far;}));
            CHECK(std::all_of(retained.stencil.begin(),retained.stencil.end(),[](auto v){return v==0x5a;}));
        }
        return result;
    }
};

enum class Lobes { both, gloss, environment, neither, mixed };
constexpr const char* lobeName(Lobes value)
{
    switch(value)
    {
        case Lobes::both:return "both";case Lobes::gloss:return "gloss-only";
        case Lobes::environment:return "environment-only";case Lobes::neither:return "neither";
        case Lobes::mixed:return "mixed-neighbors";
    }
    return "invalid";
}
struct History
{
    Fixture& f;
    std::unique_ptr<ALMetalTexture> color,depth,hero_cube,normal,specular,diffuse;
    ALMetalWorldScreenSpaceReflections ssr;
    ALMetalWorldHeroProbe hero;
    explicit History(Inputs& input,Lobes lobes,unsigned phase=0):f(input.f)
    {
        input.family(1);
        input.scene.batch_count=1; // One real material draw; no helper PSO.
        // Canonical UVs, retaining production position/skin/tangent streams.
        const std::array<std::array<float,2>,8> uv{{{{0,0}},{{1,0}},{{1,1}},{{0,1}},
                                                   {{0,0}},{{1,0}},{{1,1}},{{0,1}}}};
        REQUIRE(input.vertices->write(input.batches[0].texcoord_offset,uv.data(),sizeof(uv),&f.error));
        for(auto& batch:input.batches)
        {
            // Production ordinary material alpha threshold (PPD-751). The
            // renderer deliberately accepts only its defined pool cutoffs.
            batch.pre_water_minimum_alpha=.004f;
            for(unsigned slot=0;slot<2;++slot)
            {
                auto& material=batch.materialSlots()[slot];
                material.specular_color[3]=.9f;material.env_intensity=.65f;
            }
        }
        // Isolate reflected color from ordinary radiance without changing the
        // actual SSR marcher. SH ambient remains a genuine production input.
        for(auto& p:input.probes.constants.ref_params)p[1]=0.f;
        for(unsigned c=0;c<3;++c)input.environment.atmos_sunlit_linear[c]=0.f;

        auto upload=f.device->makeCommandBuffer("Authored material SSR history and sampled lobe masks",&f.error);REQUIRE(upload);
        const auto texture=[&](ALMetalPixelFormat format,unsigned width,unsigned height)
        {
            ALMetalTextureDescriptor d;d.format=format;d.width=width;d.height=height;
            d.usage=ALMetalTextureUsage::shader_read;
            auto result=ALMetalTexture::create(*f.device,d,&f.error);INFO(f.error);REQUIRE(result);return result;
        };
        // Match the existing accepted material SSR oracle and the production
        // history validator: RGBA8 (or packed RGB HDR), never RGBA16 here.
        color=texture(ALMetalPixelFormat::rgba8_unorm,1,2);
        depth=texture(ALMetalPixelFormat::r32_float,1,2);
        // Lower-row-first red history and dark upper row, as in the existing
        // production material positive oracle (almetal_gpu_test.mm:14870).
        const std::array<std::array<std::uint8_t,4>,2> colors{{{{255,0,0,255}},{{0,0,0,255}}}};
        REQUIRE(color->upload(*upload,0,0,{},colors.data(),4,&f.error));
        ALMetalTextureDescriptor cube;cube.type=ALMetalTextureType::texture_cube;
        cube.format=ALMetalPixelFormat::rgba8_unorm;
        hero_cube=ALMetalTexture::create(*f.device,cube,&f.error);REQUIRE(hero_cube);
        const std::array<std::uint8_t,4> black{0,0,0,255};
        for(unsigned face=0;face<6;++face)
            REQUIRE(hero_cube->upload(*upload,0,face,{},black.data(),4,&f.error));
        hero.radiance_texture=hero_cube.get();hero.constants.clip_plane[3]=1.f;hero.constants.config[1]=1;

        constexpr unsigned size=16;
        normal=texture(ALMetalPixelFormat::rgba8_unorm,size,size);
        specular=texture(ALMetalPixelFormat::rgba8_unorm,size,size);
        diffuse=texture(ALMetalPixelFormat::rgba8_unorm_srgb,size,size);
        std::array<std::array<std::uint8_t,4>,size*size> normals{},speculars{},diffuses{};
        std::array<unsigned,4> authored_guards{};
        for(unsigned y=0;y<size;++y)for(unsigned x=0;x<size;++x)
        {
            const bool gloss=lobes==Lobes::both||lobes==Lobes::gloss||
                (lobes==Lobes::mixed&&(((x+phase)/4)&1u));
            const bool environment=lobes==Lobes::both||lobes==Lobes::environment||
                (lobes==Lobes::mixed&&(((y+phase)/4)&1u));
            ++authored_guards[unsigned(gloss)+2u*unsigned(environment)];
            const auto index=y*size+x;
            // RGB stays constant while alpha changes the two fragment guards.
            // Linear sampling at edges is intentional, including shifted cells.
            normals[index]={128,128,0,std::uint8_t(gloss?255:0)};
            speculars[index]={128,96,64,std::uint8_t(environment?255:0)};
            diffuses[index]={224,128,64,std::uint8_t(lobes==Lobes::mixed&&x<4?0:208)};
        }
        if(lobes==Lobes::mixed)for(auto count:authored_guards)REQUIRE(count>0);
        REQUIRE(normal->upload(*upload,0,0,{},normals.data(),size*4,&f.error));
        REQUIRE(specular->upload(*upload,0,0,{},speculars.data(),size*4,&f.error));
        REQUIRE(diffuse->upload(*upload,0,0,{},diffuses.data(),size*4,&f.error));
        REQUIRE(upload->commitAndWait(&f.error));
        for(auto& batch:input.batches)for(unsigned slot=0;slot<2;++slot)
        {
            auto& material=batch.materialSlots()[slot];
            material.normal_texture=normal.get();material.specular_texture=specular.get();
            batch.diffuse_textures[slot]=diffuse.get();
        }
        std::copy_n(input.scene.forward_probe_projection,16,ssr.constants.projection);
        identity(ssr.constants.inverse_projection);identity(ssr.constants.inverse_modelview_delta);
        ssr.constants.screen[0]=float(input.cell.width);ssr.constants.screen[1]=ssr.constants.screen[2]=float(input.cell.height);
        ssr.constants.trace[0]=24.f;ssr.constants.trace[1]=.1f;ssr.constants.trace[2]=.25f;ssr.constants.trace[3]=.001f;
        ssr.constants.sampling[0]=1.f;ssr.constants.sampling[1]=1.6f;
        ssr.constants.config[0]=input.cell.reverse;ssr.constants.config[1]=1;
        ssr.scene_color=color.get();ssr.scene_depth=depth.get();
        input.scene.screen_space_reflections=&ssr;
        setHit(input,true);
    }
    void setHit(const Inputs& input,bool hit)
    {
        auto upload=f.device->makeCommandBuffer("Matched material SSR hit/miss depth",&f.error);REQUIRE(upload);
        const std::array<float,2> raw{.5f,.5f};
        REQUIRE(depth->upload(*upload,0,0,{},raw.data(),sizeof(float),&f.error));
        REQUIRE(upload->commitAndWait(&f.error));
        // This is authored history, not a copied implementation of the tracer.
        // Surface eye Z is -4: depth3.8 is reachable; depth32 is a miss.
        ssr.constants.inverse_projection[14]=-(hit?3.8f:32.f)-(input.cell.reverse?.5f:0.f);
    }
};

void exact(const Planes& baseline,const Planes& candidate,bool reverse,bool writes_depth=true,
           bool water_stencil=false)
{
    REQUIRE(baseline.color.size()==candidate.color.size());
    // Includes glare/coverage alpha, every RGBA16 bit and exact D32/S8 planes.
    CHECK(candidate==baseline);
    for(const auto* planes:{&baseline,&candidate})
    {
        std::size_t changed=0,finite_failures=0,positive_rgb=0;
        for(const auto& pixel:planes->color)
        {
            changed+=pixel!=seed;
            bool rgb=false;
            for(unsigned channel=0;channel<4;++channel)
            {
                const auto value=pixel[channel];finite_failures+=(value&0x7c00u)==0x7c00u;
                if(channel<3)rgb|=(value&0x8000u)==0&&(value&0x7fffu)!=0;
            }
            positive_rgb+=pixel!=seed&&rgb;
        }
        CHECK(finite_failures==0);CHECK(changed>planes->color.size()/10);CHECK(positive_rgb>planes->color.size()/10);
        if(water_stencil)
        {
            // The real underwater surface retains its WATER bit. Alpha keeps
            // that stencil; it does not restore the no-water all-zero plane.
            CHECK(std::all_of(planes->stencil.begin(),planes->stencil.end(),[](auto value){return value==0||value==2;}));
            CHECK(std::any_of(planes->stencil.begin(),planes->stencil.end(),[](auto value){return value==2;}));
        }
        else CHECK(std::all_of(planes->stencil.begin(),planes->stencil.end(),[](auto value){return value==0;}));
        CHECK(std::all_of(planes->depth.begin(),planes->depth.end(),[](auto value){return std::isfinite(std::bit_cast<float>(value));}));
        const auto far=std::bit_cast<std::uint32_t>(reverse?0.f:1.f);
        if(writes_depth)
            CHECK(std::any_of(planes->depth.begin(),planes->depth.end(),[far](auto value){return value!=far;}));
        else CHECK(std::all_of(planes->depth.begin(),planes->depth.end(),[far](auto value){return value==far;}));
    }
    std::size_t alphaMismatch=0;
    for(std::size_t index=0;index<candidate.color.size();++index)
        alphaMismatch+=candidate.color[index][3]!=baseline.color[index][3];
    CHECK(alphaMismatch==0);
}
void reflected(const Planes& inactive,const Planes& active,bool glare_alpha=true)
{
    REQUIRE(inactive.color.size()==active.color.size());
    unsigned red=0,alpha=0;
    for(std::size_t i=0;i<active.color.size();++i)
    {
        red+=half(active.color[i][0])>half(inactive.color[i][0]);
        alpha+=active.color[i][3]!=inactive.color[i][3];
    }
    INFO("SSR-positive pixels red="<<red<<" coverage-alpha="<<alpha);
    CHECK(red>0);if(glare_alpha)CHECK(alpha>0);
}

void mixedCoverage(const Inputs& input,const Planes& planes,unsigned phase)
{
    // Independent affine raster/UV oracle for the first, constant-eye-Z=-4
    // card. The production vertex preserves GL lower-row storage by flipping
    // clip Y. Count only interior texels whose four linear-filter taps have
    // equal alpha, avoiding an invented branch oracle at interpolation edges.
    std::array<unsigned,4> represented{};
    const auto far=std::bit_cast<std::uint32_t>(input.cell.reverse?0.f:1.f);
    for(unsigned y=0;y<input.cell.height;++y)for(unsigned x=0;x<input.cell.width;++x)
    {
        const float u=((2.f*(x+.5f)/input.cell.width-1.f)+.85f)/1.2f;
        const float v=((2.f*(y+.5f)/input.cell.height-1.f)+.65f)/1.3f;
        if(u<=.05f||v<=.05f||u>=.95f||v>=.95f)continue;
        const int tx=int(std::floor(u*16.f-.5f)),ty=int(std::floor(v*16.f-.5f));
        if(tx<0||ty<0||tx>=15||ty>=15)continue;
        const bool gloss=((unsigned(tx)+phase)/4)&1u,environment=((unsigned(ty)+phase)/4)&1u;
        if(gloss!=bool(((unsigned(tx)+1+phase)/4)&1u)||
           environment!=bool(((unsigned(ty)+1+phase)/4)&1u))continue;
        const auto pixel=std::size_t(y)*input.cell.width+x;
        if(planes.depth[pixel]!=far)++represented[unsigned(gloss)+2u*unsigned(environment)];
    }
    INFO("Actual retained-depth coverage in authored sampled-guard plateaus "
         <<represented[0]<<','<<represented[1]<<','<<represented[2]<<','<<represented[3]);
    for(auto count:represented)CHECK(count>0);
    // This verifies covered sampled inputs; it is not a shader branch counter
    // or proof about generated duplicate SSR execution/CSE.
}

// Real underwater-boundary production selection, outside every cost cell.
// A source-water receiver exactly on authored Z=-4 selects the material
// contact fragment; haze/surface markers supply the renderer-owned plane.
struct Contact
{
    std::unique_ptr<ALMetalTexture> cells,normal;
    ALMetalWorldWaterHaze haze;
    ALMetalWorldWaterSurface water;
    std::array<ALMetalWorldSimpleBatch,3> batches;
    explicit Contact(Inputs& input)
    {
        auto& f=input.f;
        ALMetalTextureDescriptor d;d.format=ALMetalPixelFormat::rg32_float;
        cells=ALMetalTexture::create(*f.device,d,&f.error);REQUIRE(cells);
        d.format=ALMetalPixelFormat::rgba16_float;
        normal=ALMetalTexture::create(*f.device,d,&f.error);REQUIRE(normal);
        auto upload=f.device->makeCommandBuffer("Authored material contact boundary",&f.error);REQUIRE(upload);
        const std::array<float,2> height{-4.f,1.f};const Pixel flat{0x3800,0x3800,0x3c00,0x3c00};
        REQUIRE(cells->upload(*upload,0,0,{},height.data(),8,&f.error));
        REQUIRE(normal->upload(*upload,0,0,{},flat.data(),8,&f.error));
        REQUIRE(upload->commitAndWait(&f.error));
        auto& field=water.field;field.cell_map=cells.get();field.above_water=true;
        std::copy_n(input.scene.forward_probe_projection,16,field.modelview_projection);
        field.cell_square[0]=field.cell_square[1]=-4.f;field.cell_square[2]=8.f;field.cell_square[3]=1.f;
        field.default_height[0]=-4.f;field.rings[0]=4.f;field.rings[1]=1.f;field.rings[2]=4.f;
        field.water_plane[2]=1.f;field.water_plane[3]=4.f;field.fog[0]=1.f;
        field.draws[0]={0u,4u,1u,true};field.draws[1]={1u,9u,12u,false};field.draws[2]={2u,9u,4u,false};field.draw_count=3;
        identity(water.modelview);water.eye_position[2]=0.f;
        water.normal_maps={normal.get(),normal.get()};water.water_far[0]=10000.f;water.parameters[2]=1.f;
        water.underwater=true;
        // Underwater haze is a fullscreen depth consumer, not a second field
        // draw. Its producer contract forbids a cell map or field draw list.
        haze=field;haze.above_water=false;haze.cell_map=nullptr;haze.draw_count=0;
        identity(haze.inverse_projection);
        batches[0].water_haze=true;batches[1].water_surface=true;batches[2]=input.batches[0];
        auto& material=batches[2];material.pre_water_alpha=false;material.post_water_alpha=true;
        material.source_water_clip=true;material.source_water_plane[2]=1.f;material.source_water_plane[3]=4.f;
        input.environment.agent_water_plane[2]=1.f;input.environment.agent_water_plane[3]=4.f;
        input.environment.water_plane[2]=1.f;input.environment.water_plane[3]=4.f;
        input.environment.water_fog[2]=1.f;
        input.scene.water_haze=&haze;input.scene.water_surface=&water;
        input.scene.batches=batches.data();input.scene.batch_count=batches.size();
    }
};

struct MotionPlanes
{
    Planes color;
    std::vector<std::array<std::uint16_t,2>> motion;
    std::vector<std::uint8_t> reactive;
    std::vector<std::uint32_t> represented_depth;
    bool operator==(const MotionPlanes&) const=default;
};
MotionPlanes motion(Pair& pair,Inputs& input,unsigned arm,bool moving)
{
    auto& owner=arm?*pair.candidate:*pair.f->renderer;
    auto& arena=arm?*pair.candidate_data:*pair.f->data;
    auto& f=*pair.f;
    auto gbuffer=input.seeded(true,true),composed=input.seeded(false);
    auto opaque_depth=owner.prepareTemporalOpaqueDepth(input.cell.width,input.cell.height,&f.error);
    INFO(f.error);REQUIRE(opaque_depth);
    auto forward=input.scene;forward.gbuffer=gbuffer.get();forward.composed_lighting=composed.get();
    forward.forward_probe_projection_valid=false;
    // Request the same retained shader-readable final depth consumed by live
    // temporal reconstruction. No exposure pass is encoded by this owner.
    forward.exposure_depth=true;
    ALMetalWorldGBufferScene opaque;
    opaque.width=input.cell.width;opaque.height=input.cell.height;opaque.reverse_z=input.cell.reverse;opaque.hdr=input.cell.hdr;
    std::vector<ALMetalWorldTemporalPreviousDraw> previous(forward.batch_count);
    for(unsigned index=0;index<previous.size();++index)
    {
        const auto& batch=forward.batches[index];auto& p=previous[index];p.valid=true;
        std::copy_n(batch.modelview_projection,16,p.modelview_projection);
        std::copy_n(batch.texture_matrix,16,p.texture_matrix);
        if(moving)p.modelview_projection[12]+=.125f;
        p.skin_joint_count=batch.skin_joint_count;
        if(batch.skin_palette&&batch.skin_palette_float_count)
            p.skin_palette.assign(batch.skin_palette,batch.skin_palette+batch.skin_palette_float_count);
    }
    arena.beginFrame(pair.generation++);
    REQUIRE(owner.beginCommandBatch("Frozen production material SSR motion coverage",&f.error));
    REQUIRE(owner.captureTemporalOpaqueDepth(*gbuffer->depthStencilTexture(),*opaque_depth,&f.error));
    auto colored=owner.renderOpaquePostDeferred(forward,&f.error);INFO(f.error);REQUIRE(colored);
    ALMetalWorldTemporalMotionScene request;
    request.width=input.cell.width;request.height=input.cell.height;request.reverse_z=input.cell.reverse;
    request.opaque_scene=&opaque;request.forward_scene=&forward;
    request.depth=colored->depthStencilTexture();request.opaque_depth=opaque_depth->colorTexture(0);
    request.previous_forward=previous.data();request.previous_forward_count=previous.size();request.reset=false;
    identity(request.clip_to_previous_clip);identity(request.inverse_projection);
    auto output=owner.renderTemporalMotion(request,&f.error);INFO(f.error);REQUIRE(output);
    auto completion=owner.commandBatchCompletion();REQUIRE(completion);
    REQUIRE(owner.commitCommandBatch(&f.error));REQUIRE(completion->waitUntilCompleted(&f.error));
    MotionPlanes result;result.color=f.read(*colored);
    const auto pixels=std::size_t(input.cell.width)*input.cell.height;
    result.motion.resize(pixels);result.reactive.resize(pixels);result.represented_depth.resize(pixels);
    REQUIRE(output->colorTexture(0)->readback(*pair.device,0,0,{},result.motion.data(),input.cell.width*4,&f.error));
    REQUIRE(output->colorTexture(1)->readback(*pair.device,0,0,{},result.reactive.data(),input.cell.width,&f.error));
    REQUIRE(output->colorTexture(2)->readback(*pair.device,0,0,{},result.represented_depth.data(),input.cell.width*4,&f.error));
    const auto far=std::bit_cast<std::uint32_t>(input.cell.reverse?0.f:1.f);
    CHECK(std::any_of(result.represented_depth.begin(),result.represented_depth.end(),[far](auto v){return v!=far;}));
    if(moving)
        CHECK(std::any_of(result.motion.begin(),result.motion.end(),[](auto p){return (p[0]&0x7fffu)||(p[1]&0x7fffu);}));
    CHECK(std::all_of(result.motion.begin(),result.motion.end(),[](auto p)
        {return (p[0]&0x7c00u)!=0x7c00u&&(p[1]&0x7c00u)!=0x7c00u;}));
    CHECK(std::all_of(result.represented_depth.begin(),result.represented_depth.end(),[](auto v)
        {return std::isfinite(std::bit_cast<float>(v));}));
    return result;
}
}

TEST_CASE("Frozen production material SSR preserves lobes, mixed guards and coverage",
          "[.material-ssr-parity][almetal]")
{
    using namespace material_ssr_test;
    @autoreleasepool
    {
        Pair pair;
        const std::array<Cell,4> cells{{
            {false,false,false,false,true,97,65},{true,true,true,false,true,97,65},
            {false,true,true,true,true,97,65},{true,false,false,false,false,97,65}}};
        for(const auto& cell:cells)
        for(const auto lobes:{Lobes::both,Lobes::gloss,Lobes::environment,Lobes::neither,Lobes::mixed})
        for(unsigned phase=0;phase<(lobes==Lobes::mixed?2u:1u);++phase)
        {
            INFO("lobe="<<lobeName(lobes)<<" phase="<<phase<<" rigged="<<cell.skinned
                 <<" shadow="<<cell.shadow<<" reverse="<<cell.reverse<<" hdr="<<cell.hdr);
            Inputs input(*pair.f,cell);History history(input,lobes,phase);
            input.batches[0].pre_water_alpha_writes_coverage=phase!=0;
            std::array<Planes,2> without;
            input.scene.screen_space_reflections=nullptr;
            for(unsigned arm=0;arm<2;++arm)without[arm]=pair.render(input,arm).planes;
            exact(without[0],without[1],cell.reverse);
            input.scene.screen_space_reflections=&history.ssr;
            for(bool hit:{true,false})
            {
                history.setHit(input,hit);
                const auto baseline=pair.render(input,0).planes,candidate=pair.render(input,1).planes;
                exact(baseline,candidate,cell.reverse);
                if(lobes==Lobes::mixed)mixedCoverage(input,baseline,phase);
                if(hit&&(lobes==Lobes::both||lobes==Lobes::gloss||lobes==Lobes::mixed))
                    reflected(without[0],baseline,lobes!=Lobes::gloss);
                if(!hit||lobes==Lobes::neither||lobes==Lobes::environment)
                    CHECK(baseline==without[0]);
            }
            history.setHit(input,true);
            input.scene.hero_probe=&history.hero;
            auto heroBaseline=pair.render(input,0).planes,heroCandidate=pair.render(input,1).planes;
            exact(heroBaseline,heroCandidate,cell.reverse);
            if(lobes==Lobes::both)
            {
                input.scene.hero_probe=nullptr;
                CHECK(heroBaseline!=pair.render(input,0).planes);
            }
            // Production chooses exactly one environment. Legacy sky has no
            // simultaneous probe/hero/SSR pack; exercise its valid consumer,
            // rather than inventing a legacy+SSR state rejected at preflight.
            input.scene.hero_probe=nullptr;input.scene.reflection_probes=nullptr;
            input.scene.screen_space_reflections=nullptr;
            input.scene.legacy_environment=history.hero_cube.get();
            const auto legacyBaseline=pair.render(input,0).planes,legacyCandidate=pair.render(input,1).planes;
            exact(legacyBaseline,legacyCandidate,cell.reverse);
        }
        for(bool reverse:{false,true})
        {
            // Source-water planes are published only for rigid alpha. Rigged
            // material remains covered independently in the matrix above.
            Inputs input(*pair.f,{false,true,reverse,false,true,97,65});
            History history(input,Lobes::mixed,1);Contact contact(input);
            const auto baseline=pair.render(input,0).planes,candidate=pair.render(input,1).planes;
            exact(baseline,candidate,reverse,true,true);
            input.scene.screen_space_reflections=nullptr;
            reflected(pair.render(input,0).planes,baseline);
        }
        for(bool reverse:{false,true})for(const auto lobes:{Lobes::both,Lobes::mixed})
        {
            INFO("post-water material DoF depth-only reverse="<<reverse<<" lobe="<<lobeName(lobes));
            Inputs input(*pair.f,{false,false,reverse,false,true,97,65});
            History history(input,lobes,1);input.postWaterOnly();
            // Production depth replay follows a rigid post-water color draw.
            // Source-water/contact and coverage-alpha writes are not selected.
            REQUIRE_FALSE(input.batches[0].skin_palette);
            REQUIRE_FALSE(input.batches[0].source_water_clip);
            const auto colorBaseline=pair.render(input,0).planes,colorCandidate=pair.render(input,1).planes;
            exact(colorBaseline,colorCandidate,reverse,false);
            std::array<ALMetalWorldSimpleBatch,2> batches{input.batches[0],input.batches[0]};
            auto& depth=batches[1];depth.post_water_depth_only=true;
            depth.pre_water_alpha_writes_coverage=false;depth.pre_water_minimum_alpha=.004f;
            input.scene.batches=batches.data();input.scene.batch_count=batches.size();
            // Selects post_water_depth_pipelines.material (world.cpp:22643),
            // whose unchanged production material fragment has a zero color
            // write mask (world.cpp:7366). Its coverage/discards still decide
            // which hardware depth values the DoF owner receives.
            const auto depthBaseline=pair.render(input,0).planes,depthCandidate=pair.render(input,1).planes;
            exact(depthBaseline,depthCandidate,reverse,true);
            CHECK(depthBaseline.color==colorBaseline.color);
            CHECK(depthBaseline.stencil==colorBaseline.stencil);
        }
    }
}

TEST_CASE("Frozen material SSR preserves actual temporal motion and reactive coverage",
          "[.material-ssr-motion-parity][almetal]")
{
    using namespace material_ssr_test;
    @autoreleasepool
    {
        Pair pair;
        for(bool rigged:{false,true})
        for(const auto lobes:{Lobes::both,Lobes::gloss,Lobes::environment,Lobes::neither,Lobes::mixed})
        for(bool hit:{true,false})for(bool moving:{false,true})
        {
            INFO("temporal material lobe="<<lobeName(lobes)<<" rigged="<<rigged<<" hit="<<hit<<" moving="<<moving);
            Inputs input(*pair.f,{rigged,true,true,false,true,97,65});History history(input,lobes,1);
            history.setHit(input,hit);
            const auto baseline=motion(pair,input,0,moving),candidate=motion(pair,input,1,moving);
            CHECK(candidate==baseline);exact(baseline.color,candidate.color,true);
            input.scene.hero_probe=&history.hero;
            const auto heroBaseline=motion(pair,input,0,moving),heroCandidate=motion(pair,input,1,moving);
            CHECK(heroCandidate==heroBaseline);exact(heroBaseline.color,heroCandidate.color,true);
        }
    }
}

TEST_CASE("Frozen production material SSR bounded ABBA/BAAB command GPU cost",
          "[.material-ssr-cost][almetal]")
{
    using namespace material_ssr_test;
#ifndef NDEBUG
    FAIL("Material SSR cost requires optimized Release test objects and libraries");
#endif
    REQUIRE_FALSE(enabled("MTL_DEBUG_LAYER"));REQUIRE_FALSE(enabled("MTL_SHADER_VALIDATION"));
    REQUIRE_FALSE(enabled("MTL_CAPTURE_ENABLED"));REQUIRE_FALSE(enabled("MTL_HUD_ENABLED"));
    REQUIRE_FALSE(ALMetalDevice::commandTimingEnabled());
    const char* output=std::getenv("ALCHEMY_MATERIAL_SSR_OUTPUT");REQUIRE(output);REQUIRE(*output);
    std::filesystem::create_directories(output);
    REQUIRE_FALSE(std::filesystem::exists(std::filesystem::path(output)/"material-ssr-cost.csv"));
    REQUIRE_FALSE(std::filesystem::exists(std::filesystem::path(output)/"scope.txt"));
    std::ofstream csv(std::filesystem::path(output)/"material-ssr-cost.csv");REQUIRE(csv.good());
    csv<<std::setprecision(12)<<"cell,phase,block,order,sequence,arm,width,height,command_gpu_ms,encode_commit_wall_ms,call_through_completion_wall_ms,calling_thread_cpu_ms,gpu_start_seconds,gpu_end_seconds\n";
    @autoreleasepool
    {
        Pair pair;
        std::ofstream scope(std::filesystem::path(output)/"scope.txt");REQUIRE(scope.good());
        scope<<"baseline_library="<<pair.paths[0]<<"\nbaseline_sha256="<<pair.hashes[0]
             <<"\ncandidate_library="<<pair.paths[1]<<"\ncandidate_sha256="<<pair.hashes[1]
             <<"\ndevice="<<pair.device->info().name<<"\nregistry_id="<<pair.device->info().registry_id
             <<"\napple_family="<<pair.device->info().highest_apple_family
             <<"\nresource_planning=enabled\nproduction_PSO=almetal_world_pre_water_material_fragment"
               "\nwidth=1024\nheight=576\nwarmup_blocks="<<warmups<<"\nmeasured_blocks="<<repeats
             <<"\nblock_sequences=even_ABBA_odd_BAAB"
             <<"\ninputs=synthetic_same_resources_per_pair_one_rigid_unshadowed_material_draw"
               "\nSSR_history=production_supported_RGBA8_lower_row_red1_upper_row_black_R32_depth"
               "\ncommand_gpu_ms=exact_production_command_batch_completion_timestamps"
               "\nGPU_scope=post_deferred_owner_including_retained_depth_color_copy_and_material_draw"
               "\nwall_scope=begin_batch_render_encode_commit_idle_barrier_and_completion_wait"
               "\ncalling_thread_cpu_ms=actual_CLOCK_THREAD_CPUTIME_ID_in_wall_scope"
               "\nexcluded=uploads_seed_readback_library_load_renderer_PSO_creation_file_IO_output_retirement"
               "\nvalidation=off\ncapture=off\nHUD=off\nCSE=unknown\nviewer_FPS=not_measured"
               "\nspeed_threshold_assertions=none\n";
        REQUIRE(scope.good());
        for(const auto lobes:{Lobes::both,Lobes::mixed})for(bool hit:{true,false})
        {
            Inputs input(*pair.f,{false,false,true,false,true,1024,576});History history(input,lobes,1);
            history.setHit(input,hit);
            const std::string cell=std::string(lobeName(lobes))+(hit?"-hit":"-miss");
            // Untimed exact parity/active work gate; no readback in cost rows.
            const auto baseline=pair.render(input,0).planes,candidate=pair.render(input,1).planes;
            exact(baseline,candidate,true);
            if(hit)
            {
                input.scene.screen_space_reflections=nullptr;
                reflected(pair.render(input,0).planes,baseline);
                input.scene.screen_space_reflections=&history.ssr;
            }
            for(unsigned block=0;block<warmups+repeats;++block)
            for(unsigned order=0;order<4;++order)
            {
                // Rotate both nesting positions: even A-B-B-A, odd B-A-A-B.
                // Physical order, actual arm and sequence remain explicit.
                const bool baab=(block&1u)!=0;
                const unsigned arm=(order==0||order==3?0u:1u)^unsigned(baab);
                const auto result=pair.render(input,arm,false);
                csv<<cell<<','<<(block<warmups?"warmup":"measured")<<','<<block<<','<<order<<','
                   <<(baab?"BAAB":"ABBA")<<','
                   <<(arm?'B':'A')<<",1024,576,"<<result.gpu_ms<<','<<result.encode_commit_wall_ms<<','
                   <<result.completion_wall_ms<<','<<result.thread_cpu_ms<<','<<result.timestamps.start_seconds
                   <<','<<result.timestamps.end_seconds<<'\n';
                REQUIRE(csv.good());
            }
        }
    }
    csv.close();REQUIRE(csv.good());
}
