/** Published CPU visibility and scalar native rendering contracts. */
#include "almetal_world_inputs_fixture.h"
#include "../almetalworldvisibility.h"
#include "../almetalworldcohort.h"
#include "../almetalworldmaterialdata.h"
#include "../almetalresource.h"
#include <bit>

namespace
{
ALMetalWorldConservativeBounds triangleBounds(bool qualified=true)
{
    ALMetalWorldConservativeBounds b;b.minimum[0]=b.minimum[1]=-.8f;
    b.maximum[0]=b.maximum[1]=.8f;b.minimum[2]=b.maximum[2]=.25f;b.qualified=qualified;return b;
}
struct VisibilityCohortCpu {std::vector<ALMetalWorldSimpleBatch> sources;};
ALMetalWorldViewMatrices visibilityMatrices(const ALMetalWorldSimpleBatch& source)
{
    ALMetalWorldViewMatrices result;
    std::memcpy(result.modelview_projection,source.modelview_projection,64);
    std::memcpy(result.modelview,source.modelview,64);
    std::memcpy(result.normal_matrix,source.normal_matrix,48);
    std::memcpy(result.rigged_normal_matrix,source.rigged_normal_matrix,48);
    return result;
}
ALMetalWorldSimpleBatch withVisibilityMatrices(ALMetalWorldSimpleBatch source,const ALMetalWorldViewMatrices& view)
{
    std::memcpy(source.modelview_projection,view.modelview_projection,64);
    std::memcpy(source.modelview,view.modelview,64);
    std::memcpy(source.normal_matrix,view.normal_matrix,48);
    std::memcpy(source.rigged_normal_matrix,view.rigged_normal_matrix,48);
    return source; // Fixed source UV is deliberately independent of the view.
}
struct RetainedVisibilityFixture : Fixture
{
    ALMetalWorldMaterialDataCache material_cache;
    std::shared_ptr<VisibilityCohortCpu> cpu=std::make_shared<VisibilityCohortCpu>();
    std::shared_ptr<Resources> native;
    std::vector<std::shared_ptr<const ALMetalWorldCohortSource>> records;
    std::shared_ptr<const ALMetalWorldSourceCohort> cohort;
    explicit RetainedVisibilityFixture(unsigned family):material_cache(*device)
    {
        const std::array<std::uint8_t,16> pattern{255,30,20,255,20,255,30,255,30,20,255,255,220,180,30,255};
        auto diffuse=texture(ALMetalPixelFormat::rgba8_unorm_srgb,2,pattern.data(),8);
        auto alternate=pattern;std::swap_ranges(alternate.begin(),alternate.begin()+8,alternate.begin()+8);
        auto indexed_diffuse=texture(ALMetalPixelFormat::rgba8_unorm_srgb,2,alternate.data(),8);
        cpu->sources.reserve(3);records.reserve(3);
        for(unsigned row=0;row<3;++row)
        {
            auto mesh=geometry;
            for(unsigned corner=0;corner<4;++corner)
            {
                mesh.positions[corner][0]+=row==1?4.f:0.f;
                mesh.positions[corner][3]=std::bit_cast<float>(family?1u:0u);
                mesh.uv[corner][0]=corner==1?.8f:.1f;mesh.uv[corner][1]=corner==2?.8f:.1f;
            }
            auto source=batch(family);source.vertices=buffer(&mesh,sizeof(mesh));
            source.texcoord1_offset=source.texcoord2_offset=offsetof(Geometry,uv);
            source.diffuse_textures[0]=diffuse;source.texture_matrix[12]=row*.125f;
            if(family)
            {
                source.texture_count=2;source.diffuse_textures[1]=indexed_diffuse;
                if(family==1)
                {source.material_slot_count=2;const auto slot=source.materialSlots()[0];source.materialSlots()[1]=slot;source.material_alpha_mode=2;}
                else
                {source.pbr_slot_count=2;const auto slot=source.pbrSlots()[0];source.pbrSlots()[1]=slot;source.pbrSlots()[1].roughness_factor=.7f;source.alpha_mask=true;}
                source.alpha_cutoff=.2f;
                REQUIRE(ALMetalWorldMaterialSource::publish(*device,source,material_cache,&error));
                for(const auto& buffer:{source.native_material_source->materialLease(),source.native_material_source->pbrLease(false),source.native_material_source->pbrLease(true)})
                    if(buffer)resources->buffers.push_back(buffer);
            }
            cpu->sources.push_back(std::move(source));
            auto bounds=triangleBounds();bounds.minimum[0]+=row==1?4.f:0.f;bounds.maximum[0]+=row==1?4.f:0.f;
            auto record=ALMetalWorldCohortSource::seal({{100+row,family,1},&cpu->sources.back()},&error,row==2?nullptr:&bounds);
            INFO(error);REQUIRE(record);records.push_back(std::move(record));
        }
        native=std::make_shared<Resources>(*resources);
        cohort=ALMetalWorldSourceCohort::seal(records,cpu,native,7,&error);INFO(error);REQUIRE(cohort);
        CHECK(records[0]->hasBoundsPublication());CHECK_FALSE(records[2]->hasBoundsPublication());
    }
    ALMetalWorldSourceCohortView view() const
    {
        ALMetalWorldSourceCohortView value;value.cohort=cohort;value.cpu_owner=cpu;value.native_owner=native;
        value.view=visibilityMatrices(cpu->sources.front());return value;
    }
};
}

#include "almetal_world_published_cpu_visibility_test.inl"
#include "almetal_world_cpu_bound_intervals_test.inl"

TEST_CASE("almetal: ordinary probe material controls leave every excluded view byte exact",
          "[almetal][world-published-cpu-visibility][probe-intervention]")
{
    using namespace PublishedCpuVisibilityTest;
    namespace PI = ALProbeIntervention;
    @autoreleasepool
    {
        const auto* mode = std::getenv("ALCHEMY_METAL_PROBE_RESOURCE_EXPERIMENT");
        const bool available = mode && PI::parse(mode) != PI::Mode::invalid;
        Fixture f;
        const std::uint8_t pixel[4]{225,70,20,255};
        const auto* image = f.texture(ALMetalPixelFormat::rgba8_unorm_srgb,1,pixel,4,true);
        struct Cleanup { ~Cleanup() { PI::storage().reset(); } } cleanup;
        PI::storage() = std::make_unique<PI::Audit>();
        for (const unsigned family : {0u,1u,2u,3u,4u})
        {
            CAPTURE(family,available);
            auto b = f.batch(family);
            b.diffuse_textures[0] = image;
            b.alpha_mask = family == 0;
            b.alpha_cutoff = family == 0 ? 0.4f : 0.f;
            auto scene = f.scene();
            scene.source_owner = f.resources;
            scene.batch_count = 1;
            scene.batches = &b;
            const auto prior = render(f,scene);
            REQUIRE(render(f,scene)==prior);
            for (auto policy : {PI::Mode::baseline,PI::Mode::irradiance,PI::Mode::both,
                                PI::Mode::radiance,PI::Mode::declaration})
            for (bool rad : {false,true})
            {
                const auto p = PI::admitted(policy,true,false,false,rad);
                PI::Capture capture(p);
                PI::Observe observation(1);
                scene.probe_policy = p;
                auto result = render(f,scene);
                CHECK(result.pixels.depth==prior.pixels.depth);
                CHECK(result.pixels.stencil==prior.pixels.stencil);
                if (f.device->resourcePlanningMode()!=ALMetalResourcePlanMode::disabled)
                {
                    CHECK(PI::audit->counts[PI::selected].n==1);
                    CHECK(PI::audit->counts[PI::substituted].n==unsigned(available && p.substitute()));
                    CHECK(PI::audit->counts[PI::bound].n==unsigned(!available || !p.substitute()));
                }
                if (p.simplify() || (p.substitute() && available))
                    CHECK(result.pixels.colors[0]!=prior.pixels.colors[0]);
                else CHECK(result==prior);
            }
            scene.probe_policy = {};
            CHECK(render(f,scene)==prior);
        }
    }
}

TEST_CASE("almetal: independent probe levels retain exact data and only substitute eligible opaque draws",
          "[almetal][probe-mips]")
{
    using namespace PublishedCpuVisibilityTest;
    namespace PI=ALProbeIntervention;
    namespace M=ALProbeMips;
    @autoreleasepool
    {
        Fixture f;
        if (f.device->resourcePlanningMode()==ALMetalResourcePlanMode::disabled)
            SKIP("Requires the owned resource plan");
        struct Cleanup
        {
            ~Cleanup() { M::release(); PI::storage().reset(); }
        } cleanup;
        PI::storage()=std::make_unique<PI::Audit>();
        M::enabled=true;
        const auto initial=M::stats.live.load();
        ALMetalTextureDescriptor d;
        d.width=d.height=512;
        d.format=ALMetalPixelFormat::rgba8_unorm_srgb;
        d.mipmap_level_count=10;
        d.image_source=true;
        auto src=ALMetalTexture::create(*f.device,d,&f.error);
        REQUIRE(src);
        std::vector<std::uint8_t> data(512*512*4);
        for (unsigned y=0;y<512;++y)
            for (unsigned x=0;x<512;++x)
            {
                auto* v=&data[(512*y+x)*4];
                v[0]=x/2; v[1]=y/2; v[2]=((x^y)&32)?210:16; v[3]=255;
            }
        const auto prepare=[&](bool commit) {
            auto producer=f.device->makeCommandBuffer("Probe mip producer",&f.error);
            REQUIRE(producer);
            REQUIRE(src->upload(*producer,0,0,{},data.data(),2048,&f.error));
            REQUIRE(src->generateMipmaps(*producer,&f.error));
            src->prepareProbeMips(*f.device,*producer);
            auto earlier=f.device->makeCommandBuffer("Earlier consumer",&f.error);
            REQUIRE(earlier);
            ALMetalTexture::ProbePins pins(*earlier);
            CHECK_FALSE(src->probeMips(pins));
            if (commit) REQUIRE(producer->commitAndWait(&f.error));
        };
        prepare(false);
        CHECK(M::stats.live.load()==initial);
        auto cmd=f.device->makeCommandBuffer("Probe mip consumer",&f.error);
        REQUIRE(cmd);
        ALMetalTexture::ProbePins pins(*cmd);
        CHECK_FALSE(src->probeMips(pins));
        prepare(true);
        const auto* copy=src->probeMips(pins);
        REQUIRE(copy);
        CHECK(copy->resourceView().identity()!=src->resourceView().identity());
        CHECK(copy->descriptor().format==d.format);
        CHECK(copy->width()==128);
        CHECK(copy->descriptor().mipmap_level_count==8);
        CHECK(copy->nativeLinearHandle()!=nullptr);
        CHECK(M::stats.live>initial);
        CHECK(M::stats.live<=M::capacity);
        auto alias=ALMetalTexture::retainSharedBacking(*src,&f.error);
        REQUIRE(alias);
        CHECK(alias->probeMips(pins)==copy);
        for (unsigned level=0;level<8;++level)
        {
            const unsigned w=128>>level;
            std::vector<unsigned char> original(w*w*4),small(w*w*4);
            REQUIRE(src->readback(*f.device,level+2,0,{},original.data(),w*4,&f.error));
            REQUIRE(copy->readback(*f.device,level,0,{},small.data(),w*4,&f.error));
            CHECK(original==small);
        }

        f.geometry.uv[1][0]=4.f;
        f.geometry.uv[2][1]=4.f;
        f.vertices=f.buffer(&f.geometry,sizeof(f.geometry));
        const std::uint16_t indices[]{0,1,2};
        for (unsigned family : {0u,1u,2u})
        {
            auto batch=f.batch(family);
            batch.diffuse_textures[0]=src.get();
            batch.probe_footprint=M::certify(&f.geometry,sizeof(f.geometry),indices,sizeof(indices),2,3,4,0,
                                            {batch.texcoord_offset,0,0});
            REQUIRE(batch.probe_footprint.units[0]>0);
            auto scene=f.scene();
            scene.source_owner=f.resources;
            scene.batch_count=1;
            scene.batches=&batch;
            const auto prior=render(f,scene);
            REQUIRE(render(f,scene)==prior);
            for (bool rad : {false,true})
            {
                scene.probe_policy=PI::admitted(PI::Mode::candidate,true,false,false,rad);
                PI::Capture cap(scene.probe_policy);
                PI::Observe observe(2);
                const auto after=render(f,scene);
                CHECK(PI::audit->tail_hits>=1);
                CHECK(PI::audit->counts[PI::replacement].n==1);
                CHECK(PI::audit->counts[PI::bound].bytes<src->resourceView().backingBytes());
                CHECK(after==prior);
            }
            scene.probe_policy={};
            CHECK(render(f,scene)==prior);
            if (family==0)
            {
                batch.alpha_mask=true;
                batch.alpha_cutoff=.5f;
                const auto masked=render(f,scene);
                scene.probe_policy=PI::admitted(PI::Mode::candidate,true,false,false,false);
                PI::Capture cap(scene.probe_policy);
                PI::Observe observe(3);
                CHECK(render(f,scene)==masked);
                CHECK(PI::audit->tail_hits==0);
            }
        }
        // Invalidate through a second wrapper. The first reader still owns
        // the old smaller texture until its command retires.
        auto write=f.device->makeCommandBuffer("Replace aliased probe source",&f.error);
        REQUIRE(write);
        REQUIRE(alias->upload(*write,0,0,{},data.data(),2048,&f.error));
        CHECK_FALSE(src->probeMips(pins));
        CHECK(copy->width()==128);
        REQUIRE(write->commitAndWait(&f.error));
        prepare(true);
        CHECK(src->probeMips(pins)!=copy);
        M::release();
        CHECK_FALSE(src->probeMips(pins));
        CHECK(copy->width()==128);
        pins.owners.reset();
        REQUIRE(cmd->commitAndWait(&f.error));
        cmd.reset();
        REQUIRE(f.device->waitUntilIdle(&f.error));
        CHECK(M::stats.live.load()==initial);
    }
}

TEST_CASE("almetal: probe-only quality control preserves original backing and main bindings",
          "[almetal][probe-curve]")
{
    using namespace PublishedCpuVisibilityTest;
    namespace PI=ALProbeIntervention;
    namespace M=ALProbeMips;
    @autoreleasepool
    {
        Fixture f;
        if (f.device->resourcePlanningMode()==ALMetalResourcePlanMode::disabled)
            SKIP("Requires the owned resource plan");
        struct Cleanup { ~Cleanup() { PI::storage().reset(); } } cleanup;
        PI::storage()=std::make_unique<PI::Audit>();
        REQUIRE_FALSE(M::enabled.load());
        const auto created=M::stats.created.load();
        const auto scans=M::stats.geometry_ns.load();
        ALMetalTextureDescriptor d;
        d.width=d.height=512;
        d.format=ALMetalPixelFormat::rgba8_unorm_srgb;
        d.mipmap_level_count=10;
        d.image_source=true;
        auto src=ALMetalTexture::create(*f.device,d,&f.error);
        REQUIRE(src);
        std::vector<std::uint8_t> data(512*512*4);
        for (unsigned y=0;y<512;++y)
        for (unsigned x=0;x<512;++x)
        {
            auto* v=&data[(512*y+x)*4];
            v[0]=x/2;
            v[1]=y/2;
            v[2]=((x^y)&8)?240:12;
            v[3]=255;
        }
        auto cmd=f.device->makeCommandBuffer("Probe quality controls",&f.error);
        REQUIRE(cmd);
        REQUIRE(src->upload(*cmd,0,0,{},data.data(),2048,&f.error));
        REQUIRE(src->generateMipmaps(*cmd,&f.error));
        src->prepareProbeMips(*f.device,*cmd);
        REQUIRE(cmd->commitAndWait(&f.error));
        REQUIRE_FALSE(src->probePreview(0));
        REQUIRE_FALSE(src->probePreview(10));
        auto alias=ALMetalTexture::retainSharedBacking(*src,&f.error);
        REQUIRE(alias);
        for (auto k : {1u,2u,3u})
        {
            const auto* v=alias->probePreview(k);
            REQUIRE(v);
            CHECK(v->nativeHandle()!=src->nativeHandle());
            CHECK(v->nativeLinearHandle()!=src->nativeLinearHandle());
            CHECK(v->resourceView().identity()==src->resourceView().identity());
            CHECK(v->resourceView().generation()==src->resourceView().generation());
            CHECK(v->resourceView().backingBytes()==src->resourceView().backingBytes());
            CHECK(v->descriptor().width==(512u>>k));
            CHECK(v->descriptor().mipmap_level_count==10-k);
            CHECK(v==alias->probePreview(k));
        }
        for (auto family : {0u,1u,2u})
        for (auto scale : {4.f,.2f,.05f})
        {
            f.geometry.uv[1][0]=scale;
            f.geometry.uv[2][1]=scale;
            f.vertices=f.buffer(&f.geometry,sizeof(f.geometry));
            auto batch=f.batch(family);
            batch.diffuse_textures[0]=src.get();
            auto scene=f.scene();
            scene.source_owner=f.resources;
            scene.batch_count=1;
            scene.batches=&batch;
            const auto prior=render(f,scene);
            REQUIRE(render(f,scene)==prior);
            for (auto policy : {PI::Mode::preview256,PI::Mode::preview128,PI::Mode::preview64,PI::Mode::protect})
            {
                for (bool rad : {false,true})
                {
                    scene.probe_policy=PI::admitted(policy,true,false,false,rad);
                    PI::Capture cap(scene.probe_policy);
                    PI::Observe observe(2);
                    const auto after=render(f,scene);
                    CHECK(PI::audit->preview_hits>=1);
                    CHECK(PI::audit->preview_failed==0);
                    CHECK(PI::audit->counts[PI::bound].bytes>=src->resourceView().backingBytes());
                    CHECK(after.pixels.depth==prior.pixels.depth);
                    CHECK(after.pixels.stencil==prior.pixels.stencil);
                    CHECK(render(f,scene)==after);
                }
                scene.probe_policy={};
                CHECK(render(f,scene)==prior);
            }
        }
        CHECK(M::stats.created.load()==created);
        CHECK(M::stats.geometry_ns.load()==scans);
    }
}

TEST_CASE("almetal: guarded secondary backing is generation scoped and preserves cutouts",
          "[almetal][probe-guarded]")
{
    using namespace PublishedCpuVisibilityTest;
    namespace PI=ALProbeIntervention;
    namespace M=ALProbeMips;
    static_assert(M::guardedLevel(1024,512,11)==3);
    static_assert(M::guardedLevel(512,1,10)==2);
    static_assert(!M::guardedLevel(1024,512,10));
    static_assert(!M::guardedLevel(768,256,10));
    static_assert(!M::guardedLevel(256,256,9));
    static_assert(PI::parse("guarded")==PI::Mode::guarded && PI::parse("clean")==PI::Mode::clean);
    @autoreleasepool
    {
        Fixture f;
        if (f.device->resourcePlanningMode()==ALMetalResourcePlanMode::disabled)
            SKIP("Requires the owned resource plan");
        struct Cleanup { ~Cleanup() { M::release(); PI::storage().reset(); } } cleanup;
        const auto initial=M::stats.live.load();
        const auto tables=M::stats.tables.load();
        CHECK_FALSE(M::reserve(1,initial));
        CHECK_FALSE(M::reserve(M::capacity+1,M::capacity));
        PI::storage()=std::make_unique<PI::Audit>();
        M::guarded=true;
        M::enabled=true;
        const auto scans=M::stats.geometry_ns.load();
        const auto created=M::stats.created.load();
        ALMetalTextureDescriptor d;
        d.width=1024;
        d.height=512;
        d.format=ALMetalPixelFormat::rgba8_unorm_srgb;
        d.mipmap_level_count=11;
        d.image_source=true;
        auto src=ALMetalTexture::create(*f.device,d,&f.error);
        REQUIRE(src);
        std::vector<std::uint8_t> data(1024*512*4);
        for (unsigned y=0;y<512;++y)
        for (unsigned x=0;x<1024;++x)
        {
            auto* p=&data[4*(1024*y+x)];
            p[0]=x/4; p[1]=y/2; p[2]=(x^y)&32 ? 240 : 12;
            p[3]=(x+3*y)%13<5 ? 255 : 0;
        }
        auto publish=[&](bool commit)
        {
            auto producer=f.device->makeCommandBuffer("Guarded producer",&f.error);
            REQUIRE(producer);
            REQUIRE(src->upload(*producer,0,0,{},data.data(),4096,&f.error));
            REQUIRE(src->generateMipmaps(*producer,&f.error));
            src->prepareProbeMips(*f.device,*producer);
            CHECK(M::stats.pending>0);
            if (commit) REQUIRE(producer->commitAndWait(&f.error));
        };
        publish(false);
        CHECK(M::stats.live==initial);
        CHECK(M::stats.pending==0);
        publish(true);
        CHECK(M::stats.created==created+2);
        auto cmd=f.device->makeCommandBuffer("Guarded reader",&f.error);
        REQUIRE(cmd);
        auto alias=ALMetalTexture::retainSharedBacking(*src,&f.error);
        REQUIRE(alias);
        ALMetalTexture::ProbePins pins(*cmd);
        bool fresh=true;
        CHECK_FALSE(src->probeMips(pins,nullptr,&fresh));
        CHECK_FALSE(fresh);
        pins.remember(17,4);
        CHECK_FALSE(pins.blocked(17,4));
        pins.prepare();
        pins.remember(17,4);
        CHECK(pins.blocked(17,4));
        CHECK_FALSE(pins.blocked(17,5));
        pins.remember(17+256,4);
        CHECK_FALSE(pins.blocked(17,4));
        CHECK(pins.blocked(17+256,4));
        pins.remember(0,0);
        CHECK_FALSE(pins.blocked(0,0));
        const auto* copy=src->probeMips(pins,nullptr,&fresh);
        REQUIRE(copy);
        CHECK(fresh);
        CHECK(alias->probeMips(pins,nullptr,&fresh)==copy);
        CHECK_FALSE(fresh);
        CHECK(copy->width()==128);
        CHECK(copy->height()==64);
        CHECK(copy->resourceView().identity()!=src->resourceView().identity());
        CHECK(copy->resourceView().backingBytes()<src->resourceView().backingBytes());
        CHECK(copy->nativeLinearHandle()!=nullptr);
        for (unsigned i=0;i<256;++i) CHECK(alias->probeMips(pins)==copy);
        CHECK(std::count_if(pins.owners->begin(),pins.owners->end(),[](const auto& t){ return bool(t); })==1);
        for (unsigned level=0;level<8;++level)
        {
            const unsigned w=128>>level,h=std::max(1u,64u>>level);
            std::vector<unsigned char> original(w*h*4),small(w*h*4);
            REQUIRE(src->readback(*f.device,level+3,0,{},original.data(),w*4,&f.error));
            REQUIRE(copy->readback(*f.device,level,0,{},small.data(),w*4,&f.error));
            CHECK(original==small);
        }

        auto batch=f.batch(0);
        batch.diffuse_textures[0]=src.get();
        auto scene=f.scene();
        scene.source_owner=f.resources;
        scene.batches=&batch;
        scene.batch_count=1;
        const auto main=render(f,scene);
        for (bool rad:{false,true})
        {
            scene.probe_policy=PI::admitted(PI::Mode::guarded,true,false,false,rad);
            PI::Capture cap(scene.probe_policy);
            PI::Observe observe(2);
            const auto after=render(f,scene);
            CHECK(after.pixels.depth==main.pixels.depth);
            CHECK(after.pixels.stencil==main.pixels.stencil);
            CHECK(PI::audit->tail_hits>=1);
            CHECK(PI::audit->counts[PI::substituted].n==1);
            CHECK(PI::audit->counts[PI::replacement].n==1);
            CHECK(PI::audit->counts[PI::partial].n==0);
            CHECK(PI::audit->counts[PI::bound].bytes<src->resourceView().backingBytes());
        }
        for (const auto& policy:{PI::admitted(PI::Mode::guarded,false,false,false,true),
                                 PI::admitted(PI::Mode::guarded,true,true,false,false),
                                 PI::admitted(PI::Mode::guarded,true,false,true,true)})
        {
            CHECK(policy.pass==PI::Pass::other);
            scene.probe_policy=policy;
            CHECK(render(f,scene)==main);
        }
        for (auto flag:{&ALMetalWorldSimpleBatch::alpha_mask,&ALMetalWorldSimpleBatch::pre_water_alpha,
                        &ALMetalWorldSimpleBatch::post_water_alpha,&ALMetalWorldSimpleBatch::post_water_glow,
                        &ALMetalWorldSimpleBatch::legacy_glow,&ALMetalWorldSimpleBatch::pbr_glow,
                        &ALMetalWorldSimpleBatch::temporal_animated_alpha_filtering})
        {
            batch.*flag=true;
            CHECK(M::sensitive(batch));
            batch.*flag=false;
        }
        batch.alpha_mask=true;
        batch.alpha_cutoff=.5f;
        batch.alpha_cutoff_bias=false;
        batch.diffuse_textures[0]=alias.get();
        f.geometry.uv[1][0]=.05f;
        f.geometry.uv[2][1]=.05f;
        f.vertices=f.buffer(&f.geometry,sizeof(f.geometry));
        batch.vertices=f.vertices;
        scene.probe_policy={};
        const auto masked=render(f,scene);
        for (bool rad:{false,true})
        {
            scene.probe_policy=PI::admitted(PI::Mode::guarded,true,false,false,rad);
            PI::Capture cap(scene.probe_policy);
            PI::Observe observe(3);
            CHECK(render(f,scene)==masked);
            CHECK(PI::audit->tail_hits==0);
            CHECK(PI::audit->shielded>0);
        }
        CHECK_FALSE(src->probeMips(pins));
        CHECK(M::stats.retiring>0);
        CHECK(copy->width()==128);
        M::release();
        pins.owners.reset();
        REQUIRE(cmd->commitAndWait(&f.error));
        cmd.reset();
        REQUIRE(f.device->waitUntilIdle(&f.error));
        CHECK(M::stats.live==initial);
        CHECK(M::stats.pending==0);
        CHECK(M::stats.retiring==0);
        CHECK(M::stats.tables==tables);
        CHECK(M::stats.geometry_ns==scans);
    }
}
