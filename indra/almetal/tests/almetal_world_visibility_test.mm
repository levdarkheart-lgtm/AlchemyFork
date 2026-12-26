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

#include "../almetalprobemips.h"
TEST_CASE("Guarded allocations reserve primary working set and viewer headroom", "[probe-guarded]")
{
    using namespace ALProbeMips;
    constexpr U GiB = 1ULL << 30;
    for (const U ram : {8, 16, 24, 32, 48, 64, 96, 128})
    {
        const U recommended = ram * GiB * 3 / 4;
        const U limit = budget(recommended, GiB, ram * GiB / 4);
        CHECK(limit <= (768ULL << 20));
        CHECK(limit <= recommended / 64);
        CHECK(budget(recommended, recommended, GiB) == 0);
        CHECK(budget(recommended, 0, 0) == 0);
        CHECK(budget(recommended, 0, 8 * 1024) <= 1024);
        CHECK((ram == 8 ? !limit : !!limit));
    }
    CHECK(budget(UINT64_MAX, UINT64_MAX, UINT64_MAX) == 0);
    CHECK(budget(0, 0, UINT64_MAX) == 0);
}

TEST_CASE("almetal: guarded secondary backing is generation scoped and preserves cutouts",
          "[almetal][probe-guarded]")
{
    using namespace PublishedCpuVisibilityTest;
    namespace M=ALProbeMips;
    static_assert(M::guardedLevel(1024,512,11)==2);
    static_assert(M::guardedLevel(512,1,10)==1);
    static_assert(!M::guardedLevel(1024,512,10));
    static_assert(!M::guardedLevel(768,256,10));
    static_assert(!M::guardedLevel(256,256,9));
    @autoreleasepool
    {
        Fixture f;
        if (f.device->resourcePlanningMode()==ALMetalResourcePlanMode::disabled)
            SKIP("Requires the owned resource plan");
        struct Cleanup { ~Cleanup() { M::release(); } } cleanup;
        const auto initial=M::stats.live.load();
        CHECK_FALSE(M::reserve(1,initial));
        CHECK_FALSE(M::reserve(65,64));
        M::headroom = 2ULL << 30;
        M::configure(true);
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
        { ALMetalTexture::ProbePins excluded(*cmd);
          CHECK(excluded.resolve(src.get()) == src.get()); }
        ALMetalTexture::ProbePins pins = [&] {
            M::Scope ordinary(true);
            return ALMetalTexture::ProbePins(*cmd);
        }();
        pins.protect = false;
        const auto* copy = pins.resolve(src.get());
        REQUIRE(copy != src.get());
        CHECK(pins.resolve(alias.get()) == copy);
        CHECK(copy->width()==256);
        CHECK(copy->height()==128);
        CHECK(copy->resourceView().identity()!=src->resourceView().identity());
        CHECK(copy->estimatedAllocationBytes()<src->estimatedAllocationBytes());
        CHECK(copy->nativeLinearHandle()!=nullptr);
        for (unsigned i=0;i<256;++i) CHECK(pins.resolve(alias.get())==copy);
        CHECK(std::count_if(pins.owners->begin(),pins.owners->end(),[](const auto& t){ return bool(t); })==1);
        for (unsigned level=0;level<9;++level)
        {
            const unsigned w=256>>level,h=std::max(1u,128u>>level);
            std::vector<unsigned char> original(w*h*4),small(w*h*4);
            REQUIRE(src->readback(*f.device,level+2,0,{},original.data(),w*4,&f.error));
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
        for (int repeat=0; repeat<2; ++repeat)
        {
            M::Scope ordinary(true);
            const auto after=render(f,scene);
            CHECK(after.pixels.depth==main.pixels.depth);
            CHECK(after.pixels.stencil==main.pixels.stencil);
        }
        CHECK(render(f,scene)==main);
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
        const auto masked=render(f,scene);
        for (int repeat=0; repeat<2; ++repeat)
        {
            M::Scope ordinary(true);
            CHECK(render(f,scene)==masked);
        }
        CHECK(pins.resolve(src.get())==src.get());
        CHECK(M::stats.retiring>0);
        CHECK(copy->width()==256);
        M::release();
        pins.owners.reset();
        REQUIRE(cmd->commitAndWait(&f.error));
        cmd.reset();
        REQUIRE(f.device->waitUntilIdle(&f.error));
        CHECK(M::stats.live==initial);
        CHECK(M::stats.pending==0);
        CHECK(M::stats.retiring==0);
    }
}

TEST_CASE("Guarded probe images require continuous independent headroom after pressure",
          "[probe-guarded][probe-recovery]")
{
    namespace M = ALProbeMips;
    struct Cleanup { ~Cleanup() { M::release(); } } cleanup;
    constexpr M::U second = 1000000;
    constexpr M::Memory good{800, 1000, 10000, 20000, 2048 * 1024, 512, false};
    M::U now = second;
    auto tick = [&](M::Memory memory) { return M::update(now += second, memory); };
    M::configure(false);
    CHECK_FALSE(tick(good));
    CHECK_FALSE(M::tracking());
    CHECK(M::headroom == 0);

    M::configure(true);
    CHECK_FALSE(tick(good));
    CHECK(M::headroom == (200ULL << 20));
    auto bad = good;
    SECTION("texture budget") { bad.image_mib = 1001; }
    SECTION("device overcommit") { bad.device_mib = 20001; }
    SECTION("low process or system memory") { bad.system_low = true; }
    SECTION("zero headroom") { bad.free_kib = 0; }
    SECTION("unknown headroom") { bad.free_kib = UINT32_MAX; }
    SECTION("invalid sample") { bad.target_mib = NAN; }
    CHECK_FALSE(tick(bad));
    CHECK(M::phase == M::Phase::paused);
    CHECK(M::status().reason != M::Reason::none);
    CHECK(M::headroom == 0);
    CHECK_FALSE(M::enabled());
    REQUIRE(M::tracking());

    for (unsigned i = 0; i < 30; ++i) tick(good);
    CHECK(M::status().seconds_remaining == 1);
    // Sampling gaps, marginal recovery in *any* scope and renewed pressure
    // restart the interval. No catch-up after sleep.
    now += 60 * second;
    tick(good);
    CHECK(M::status().seconds_remaining == 30);
    auto marginal = good;
    marginal.image_mib = 901;
    tick(marginal);
    CHECK(M::status().seconds_remaining == 0);
    tick(good);
    marginal = good;
    marginal.device_mib = 14001;
    tick(marginal);
    CHECK(M::status().seconds_remaining == 0);
    tick(good);
    marginal = good;
    marginal.free_kib = 1024 * 1024 - 1;
    tick(marginal);
    CHECK(M::status().seconds_remaining == 0);
    tick(good);
    tick(bad);
    CHECK(M::status().seconds_remaining == 0);
    for (unsigned i = 0; i < 30; ++i) tick(good);
    CHECK_FALSE(M::enabled());
    CHECK_FALSE(tick(good)); // Nothing queued.
    CHECK(M::phase == M::Phase::active);
    CHECK(M::headroom == (200ULL << 20));
    tick(bad);
    M::release();
    for (unsigned i = 0; i < 35; ++i) tick(good);
    CHECK_FALSE(M::tracking());
    CHECK(M::headroom == 0);
}
