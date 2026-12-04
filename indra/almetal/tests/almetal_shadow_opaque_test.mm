/**
 * @file almetal_shadow_opaque_test.mm
 * @brief Selected opaque commands, direct fallback, data lifetime and cost gates.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "../almetalshadowprepare.h"
#include "../almetalshadowindirect.h"
#import <Metal/Metal.h>
#include <dispatch/dispatch.h>
#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

namespace
{
using Clock=std::chrono::steady_clock;
using Batch=ALMetalWorldSpotShadowBatch;
using Record=ALMetalShadowSourceRecord;
using Input=ALMetalShadowPrepareInput;
enum Mode { scalar,bulk,opaque_icb,mode_count };
struct Scenario {std::size_t draws;unsigned family;bool mixed;};
struct Sample
{
    double cpu=0,commit=0,release=0,wall=0,legacy_gpu=0;
    std::uint64_t commands=0;
    std::uint64_t stable_publications=0,stable_reuses=0,stable_fallbacks=0,stable_palettes=0,stable_bytes=0;
    std::uint64_t opaque_prepared=0,opaque_executed=0,opaque_runs=0,opaque_skipped=0;
};
double ms(Clock::time_point first,Clock::time_point last)
{return std::chrono::duration<double,std::milli>(last-first).count();}
bool enabled(const char* name)
{const char* value=std::getenv(name);return value&&*value&&std::strcmp(value,"0")!=0;}
double percentile(std::vector<double> values,double fraction)
{
    std::sort(values.begin(),values.end());
    return values[std::max<std::size_t>(1,std::size_t(std::ceil(values.size()*fraction)))-1];
}

struct Fixture
{
    static constexpr std::size_t width=48,height=48,views=6,pose_count=16,joints=110;
    static constexpr std::size_t weight_offset=48,uv_offset=96,color_offset=120;
    struct Packet
    {
        std::vector<Input> inputs;
        std::vector<std::shared_ptr<const ALMetalAttachmentPaletteRecord>> poses;
    };
    std::string error;
    std::unique_ptr<ALMetalDevice> device;
    std::unique_ptr<ALMetalWorldGBufferRenderer> renderer;
    std::shared_ptr<ALMetalWorldFrameData> arena;
    std::shared_ptr<const ALMetalBuffer> vertices,indices16,indices32;
    std::shared_ptr<const ALMetalTexture> texture;
    std::array<std::array<std::shared_ptr<const Record>,2>,3> sources;
    std::unique_ptr<ALMetalTexture> target;
    std::vector<Batch> outputs;
    std::uint64_t generation=0;
    std::array<std::uint64_t,views*2> last_queries{};

    Fixture()
    {
        device=ALMetalDevice::create(&error);REQUIRE(device);
        renderer=ALMetalWorldGBufferRenderer::create(*device,&error);INFO(error);REQUIRE(renderer);
        arena=ALMetalWorldFrameData::create(*device,&error);REQUIRE(arena);renderer->setFrameData(arena);
        const std::array<float,30> data{{
            -.75f,-.75f,0.f,1.f,.75f,-.75f,0.f,1.f,0.f,.75f,0.f,1.f,
            .5f,0.f,0.f,0.f,.5f,0.f,0.f,0.f,.5f,0.f,0.f,0.f,
            0.f,0.f,1.f,0.f,.5f,1.f}};
        std::array<std::uint8_t,132> bytes{};
        std::memcpy(bytes.data(),data.data(),sizeof(data));
        std::fill(bytes.begin()+color_offset,bytes.end(),255);
        ALMetalBufferDescriptor bd;bd.length=bytes.size();
        auto vb=ALMetalBuffer::create(*device,bd,&error);REQUIRE(vb);
        REQUIRE(vb->write(0,bytes.data(),bytes.size(),&error));vertices=std::move(vb);
        const std::array<std::uint16_t,3> i16{{0,1,2}};bd.length=sizeof(i16);
        auto ib16=ALMetalBuffer::create(*device,bd,&error);REQUIRE(ib16);
        REQUIRE(ib16->write(0,i16.data(),sizeof(i16),&error));indices16=std::move(ib16);
        const std::array<std::uint32_t,3> i32{{0,1,2}};bd.length=sizeof(i32);
        auto ib32=ALMetalBuffer::create(*device,bd,&error);REQUIRE(ib32);
        REQUIRE(ib32->write(0,i32.data(),sizeof(i32),&error));indices32=std::move(ib32);
        ALMetalTextureDescriptor td;td.width=td.height=4;td.format=ALMetalPixelFormat::rgba8_unorm;
        td.usage=ALMetalTextureUsage::shader_read;
        auto image=ALMetalTexture::create(*device,td,&error);REQUIRE(image);
        std::array<std::uint8_t,64> pixels{};
        for(std::size_t p=0;p<16;++p)
        {pixels[p*4]=pixels[p*4+1]=pixels[p*4+2]=255;pixels[p*4+3]=(p%4==0?0:255);}
        auto upload=device->makeCommandBuffer("Shadow direct cutout fixture",&error);REQUIRE(upload);
        REQUIRE(image->upload(*upload,0,0,{},pixels.data(),16,&error));REQUIRE(upload->commitAndWait(&error));
        texture=std::move(image);
        std::vector<float> pose(4+joints*12,0.f);
        for(std::size_t j=0;j<joints;++j){pose[4+j*12]=pose[9+j*12]=pose[14+j*12]=1.f;}
        auto palette=ALMetalAttachmentPaletteRecord::create(pose.data(),pose.size(),joints,&error);REQUIRE(palette);
        for(unsigned family=0;family<3;++family)
        for(unsigned wide=0;wide<2;++wide)
        {
            Batch prototype;prototype.vertices=vertices.get();prototype.indices=(wide?indices32:indices16).get();
            prototype.vertex_count=3;prototype.index_count=3;prototype.double_sided=true;
            prototype.index_type=wide?ALMetalIndexType::uint32:ALMetalIndexType::uint16;
            if(family)
            {
                prototype.weight_offset=weight_offset;prototype.skin_palette_record=palette;
                prototype.skin_palette=palette->data();prototype.skin_palette_float_count=palette->size();
                prototype.skin_joint_count=joints;
            }
            std::vector<std::shared_ptr<const ALMetalTexture>> textures;
            if(family==2)
            {
                prototype.coverage=ALMetalWorldSpotShadowCoverage::pbr_mask;
                prototype.texture_count=1;prototype.texcoord_offset=uv_offset;prototype.color_offset=color_offset;
                prototype.coverageData().textures[0]=texture.get();prototype.coverageData().alpha_cutoffs[0]=.5f;
                prototype.coverageData().pbr_base_color_transforms[0][0][0]=1.f;
                prototype.coverageData().pbr_base_color_transforms[0][0][1]=1.f;
                textures.push_back(texture);
            }
            sources[family][wide]=Record::create(1,prototype,vertices,wide?indices32:indices16,std::move(textures),&error);
            INFO(error);REQUIRE(sources[family][wide]);
        }
        td={};td.width=width;td.height=height;td.array_length=views;
        td.type=ALMetalTextureType::texture_2d_array;td.format=ALMetalPixelFormat::r32_float;
        td.usage=ALMetalTextureUsage::render_target|ALMetalTextureUsage::shader_read;
        target=ALMetalTexture::create(*device,td,&error);REQUIRE(target);
    }

    Sample frame(const Scenario& scenario,Mode mode,unsigned phase,
                 bool standalone=false)
    {
        Sample sample;
        const auto before=renderer->shadowIndirectStats();
        const auto commands_before=ALMetalDevice::committedCommandBufferCount();
        const auto started=Clock::now();
        Clock::time_point release_started;
        @autoreleasepool
        {
            // Retirement prepares the following generation. Reuse that same
            // generation here for consecutive rendered frames.
            const auto frame=generation?generation:++generation;arena->beginFrame(frame);
            auto packet=std::make_shared<Packet>();
            std::weak_ptr<const Packet> lifetime=packet;
            packet->inputs.resize(views*scenario.draws);
            if(scenario.family)
            {
                packet->poses.reserve(pose_count);
                for(std::size_t p=0;p<pose_count;++p)
                {
                    std::vector<float> pose(4+joints*12,0.f);
                    for(std::size_t j=0;j<joints;++j){pose[4+j*12]=pose[9+j*12]=pose[14+j*12]=1.f;}
                    pose[15]=float(p)*.002f+float(phase%7)*.003f;
                    auto record=ALMetalAttachmentPaletteRecord::create(pose.data(),pose.size(),joints,&error);
                    if(!record)throw std::runtime_error(error);
                    packet->poses.push_back(std::move(record));
                }
            }
            outputs.resize(views*scenario.draws);
            std::vector<std::shared_ptr<const ALMetalCommandCompletion>> completions;
            completions.reserve(views);
            std::array<std::shared_ptr<ALMetalVisibilityResultBatch>,views> query_results;
            std::array<ALMetalWorldVisibilityQuery,2> queries{};
            if(scenario.family==3)
            {
                for(std::size_t q=0;q<queries.size();++q)
                {
                    queries[q].batch_offset=q?2560:2048;queries[q].count_samples=1;
                    std::memcpy(queries[q].modelview_projection,alMetalShadowIdentity.data(),64);
                    queries[q].half_extent[0]=queries[q].half_extent[1]=queries[q].half_extent[2]=.3f;
                }
            }
            if(!standalone&&!renderer->beginShadowFrameBatch(frame,"Production shadow command full cost",&error))
                throw std::runtime_error(error);
            for(std::size_t view=0;view<views;++view)
            {
                if(standalone&&!renderer->beginShadowFrameBatch(frame,"Standalone native shadow view full cost",&error))
                    throw std::runtime_error(error);
                const auto offset=view*scenario.draws;
                for(std::size_t n=0;n<scenario.draws;++n)
                {
                    auto& input=packet->inputs[offset+n];
                    const unsigned family=scenario.family<3?scenario.family:(n<2048?0:n<2560?2:1);
                    input.source=sources[family][n%2];
                    input.source_generation=input.source->generation();input.epoch=frame;input.has_model=true;
                    input.model[0]=input.model[5]=.06f;
                    input.model[12]=scenario.mixed&&n%4==0?4.f:(float(n%16)-7.5f)*.11f;
                    input.model[13]=(float((n/16)%16)-7.5f)*.11f;
                    input.view[14]=float(view)*.015f+float(phase%7)*.004f;
                    if(family)input.palette=packet->poses[n%pose_count];

                }
                if(!alMetalPrepareShadowBatches(std::span<const Input>(packet->inputs).subspan(offset,scenario.draws),
                    std::span<Batch>(outputs).subspan(offset,scenario.draws),frame,nullptr,false,nullptr,&error))
                    throw std::runtime_error(error);
                ALMetalWorldSpotShadowScene scene;scene.source_owner=packet;
                scene.batches=outputs.data()+offset;scene.batch_count=scenario.draws;
                scene.width=width;scene.height=height;scene.depth_clamp=view<4;scene.reverse_z=view%2;
                scene.bulk_draws=mode!=scalar;
                scene.opaque_indirect_draws=mode==opaque_icb;
                if(scenario.family==3){scene.visibility_queries=queries.data();scene.visibility_query_count=queries.size();}
                if(!renderer->renderSpotShadow(*target,view,scene,&error,scenario.family==3?&query_results[view]:nullptr))throw std::runtime_error(error);
                if(standalone)
                {
                    completions.push_back(renderer->commandBatchCompletion());
                    const auto commit_started=Clock::now();
                    if(!renderer->commitCommandBatch(&error))throw std::runtime_error(error);
                    sample.commit+=ms(commit_started,Clock::now());
                }
            }
            if(!standalone)completions.push_back(renderer->commandBatchCompletion());
            for(const auto& completion:completions)
                if(!completion)throw std::runtime_error("Missing full-cost command completion");
            const auto encoded=Clock::now();sample.cpu=ms(started,encoded)-sample.commit;
            if(!standalone)
            {
                if(!renderer->commitCommandBatch(&error))throw std::runtime_error(error);
                sample.commit+=ms(encoded,Clock::now());
            }
            const auto committed=Clock::now();
            const auto deadline=committed+std::chrono::seconds(10);
            while(!std::all_of(completions.begin(),completions.end(),
                [](const auto& completion){return completion->isComplete();})&&Clock::now()<deadline)std::this_thread::yield();
            const auto completed=Clock::now();sample.wall=ms(started,completed);
            for(const auto& completion:completions)
            {
                if(!completion->isComplete())throw std::runtime_error("GPU full-cost completion timed out");
                ALMetalCommandGPUTime gpu;
                if(completion->gpuTime(gpu)!=ALMetalCommandTimingStatus::ready)
                    throw std::runtime_error("GPU full-cost timestamps failed");
                sample.legacy_gpu+=double(gpu.elapsed_nanoseconds)*1.e-6;
            }
            if(scenario.family==3)
            {
                for(std::size_t view=0;view<views;++view)
                for(std::size_t q=0;q<queries.size();++q)
                    if(!query_results[view]||!query_results[view]->result(q,last_queries[view*2+q]))
                        throw std::runtime_error("Mixed shadow query receipt failed");
            }
            const auto timed=renderer->shadowIndirectStats();
            sample.stable_publications=timed.stable_data_publications-before.stable_data_publications;
            sample.stable_reuses=timed.stable_data_reuses-before.stable_data_reuses;
            sample.stable_fallbacks=timed.stable_data_fallbacks-before.stable_data_fallbacks;
            sample.stable_palettes=timed.stable_palette_copies-before.stable_palette_copies;
            sample.stable_bytes=timed.stable_data_bytes-before.stable_data_bytes;
            sample.opaque_prepared=timed.opaque_indirect_prepared_draws-before.opaque_indirect_prepared_draws;
            sample.opaque_executed=timed.opaque_indirect_executed_draws-before.opaque_indirect_executed_draws;
            sample.opaque_runs=timed.opaque_indirect_runs-before.opaque_indirect_runs;
            sample.opaque_skipped=timed.opaque_indirect_skipped_draws-before.opaque_indirect_skipped_draws;
            release_started=Clock::now();packet.reset();
            for(auto& output:outputs)output.clearInputOwnership();
            arena->beginFrame(++generation);completions.clear();
            while(!lifetime.expired()&&Clock::now()<deadline)std::this_thread::yield();
            if(!lifetime.expired())throw std::runtime_error("Native packet retirement timed out");
        }
        sample.release=ms(release_started,Clock::now());
        sample.commands=ALMetalDevice::committedCommandBufferCount()-commands_before;
        if(sample.commands!=(standalone?views:1))throw std::runtime_error("Native shadow submission arm did not activate");
        const bool opaque_only=mode==opaque_icb;
        const auto stable_expected=opaque_only&&scenario.draws>=2048&&scenario.family!=2
            ? views*(scenario.family==3?2:1):0;
        if(sample.stable_publications!=stable_expected||sample.stable_fallbacks)
            throw std::runtime_error("Completion-owned stable shadow data arm did not activate");
        if(sample.stable_palettes!=(stable_expected&&scenario.family?views*pose_count:0))
            throw std::runtime_error("Completion-owned certified palette publication did not activate");
        if(scenario.family==3&&(sample.opaque_prepared!=(opaque_only?views*4096:0)||
            sample.opaque_executed!=sample.opaque_prepared||sample.opaque_runs!=(opaque_only?views*2:0)||
            sample.opaque_skipped))
            throw std::runtime_error("Selective opaque admission changed mixed covered paths or failed activation");
        return sample;
    }

    std::vector<float> pixels()
    {
        std::vector<float> result(width*height*views);
        for(std::uint32_t view=0;view<views;++view)
            REQUIRE(target->readback(*device,0,view,{},result.data()+view*width*height,width*sizeof(float),&error));
        return result;
    }

    void preflight()
    {
        for(unsigned family=0;family<3;++family)
        for(const auto draws:{32u,256u,2048u})
        for(const bool mixed:{false,true})
        {
            CAPTURE(family,draws,mixed);
            const Scenario scenario{draws,family,mixed};
            frame(scenario,scalar,0);const auto reference=pixels();
            REQUIRE(std::all_of(reference.begin(),reference.end(),[](float value){return std::isfinite(value);}));
            REQUIRE(std::any_of(reference.begin(),reference.begin()+width*height,[](float value){return value<.99f;}));
            for(unsigned mode=1;mode<mode_count;++mode)
            {CAPTURE(mode);frame(scenario,Mode(mode),0);CHECK(pixels()==reference);}
            frame(scenario,scalar,1);CHECK(pixels()!=reference);
        }
    }
};
}

TEST_CASE("almetal: selected opaque and direct fixture preserves production pixels",
          "[almetal][shadow-opaque-fixture-parity]")
{@autoreleasepool {Fixture fixture;fixture.preflight();}}

TEST_CASE("almetal: opaque slabs observe current pose while covered direct reads current texture content",
          "[almetal][shadow-opaque-data-parity]")
{
    @autoreleasepool
    {
        Fixture fixture;
        const Scenario opaque_scenario{2048,1,false};
        fixture.frame(opaque_scenario,scalar,0);const auto first=fixture.pixels();
        fixture.frame(opaque_scenario,opaque_icb,0);CHECK(fixture.pixels()==first);
        fixture.frame(opaque_scenario,scalar,1);const auto changed_pose=fixture.pixels();CHECK(changed_pose!=first);
        fixture.frame(opaque_scenario,opaque_icb,1);CHECK(fixture.pixels()==changed_pose);
        const auto hot=fixture.frame(opaque_scenario,opaque_icb,1);
        CHECK(hot.stable_reuses==Fixture::views);CHECK(hot.stable_palettes==Fixture::views*Fixture::pose_count);
        const auto slots=fixture.renderer->shadowIndirectStats().stable_data_slots;
        REQUIRE(fixture.renderer->reloadShaders(&fixture.error));
        CHECK(fixture.renderer->shadowIndirectStats().stable_data_slots==slots);
        const auto reloaded=fixture.frame(opaque_scenario,opaque_icb,1);
        CHECK(reloaded.stable_reuses==Fixture::views);CHECK(fixture.pixels()==changed_pose);

        ALMetalTextureDescriptor td;td.width=td.height=1;td.format=ALMetalPixelFormat::rgba8_unorm;
        td.usage=ALMetalTextureUsage::shader_read;
        std::shared_ptr<ALMetalTexture> image=ALMetalTexture::create(*fixture.device,td,&fixture.error);REQUIRE(image);
        const auto upload_alpha=[&](std::uint8_t alpha) {
            const std::array<std::uint8_t,4> bytes{{255,255,255,alpha}};
            auto command=fixture.device->makeCommandBuffer("Mutable covered material content control",&fixture.error);REQUIRE(command);
            REQUIRE(image->upload(*command,0,0,{},bytes.data(),4,&fixture.error));REQUIRE(command->commitAndWait(&fixture.error));
        };
        std::vector<float> pose(4+Fixture::joints*12,0.f);
        for(std::size_t j=0;j<Fixture::joints;++j){pose[4+j*12]=pose[9+j*12]=pose[14+j*12]=1.f;}
        auto palette=ALMetalAttachmentPaletteRecord::create(pose.data(),pose.size(),Fixture::joints,&fixture.error);REQUIRE(palette);
        for(std::size_t wide=0;wide<2;++wide)
        {
            auto prototype=fixture.sources[2][wide]->prototype();
            prototype.coverageData().textures[0]=image.get();
            prototype.skin_palette_record=palette;prototype.skin_palette=palette->data();
            prototype.skin_palette_float_count=palette->size();prototype.skin_joint_count=palette->jointCount();
            auto source=Record::create(2,prototype,fixture.vertices,wide?fixture.indices32:fixture.indices16,{image},&fixture.error);
            INFO(fixture.error);REQUIRE(source);fixture.sources[2][wide]=std::move(source);
        }
        const Scenario covered_scenario{256,2,false};
        upload_alpha(0);
        const auto transparent_stats=fixture.frame(covered_scenario,opaque_icb,1);
        CHECK(transparent_stats.opaque_prepared==0);CHECK(transparent_stats.stable_publications==0);
        const auto transparent=fixture.pixels();
        CHECK(std::all_of(transparent.begin(),transparent.begin()+Fixture::width*Fixture::height,
            [](float value){return value==1.f;}));
        upload_alpha(255); // Same exact native view, changed pixel content.
        fixture.frame(covered_scenario,opaque_icb,1);
        const auto opaque=fixture.pixels();CHECK(opaque!=transparent);
        fixture.frame(covered_scenario,scalar,1);CHECK(fixture.pixels()==opaque);
    }
}

TEST_CASE("almetal: selected opaque slab reuse follows actual render completion and cancellation",
          "[almetal][shadow-opaque-data-parity]")
{
    @autoreleasepool
    {
        Fixture fixture;
        id<MTLDevice> native=(__bridge id<MTLDevice>)fixture.device->nativeHandle();
        id<MTLSharedEvent> event=[native newSharedEvent];REQUIRE(event);
        struct ReleaseGate
        {
            id<MTLSharedEvent> event;
            std::shared_ptr<std::atomic<int>> state=std::make_shared<std::atomic<int>>(0);
            explicit ReleaseGate(id<MTLSharedEvent> value):event(value)
            {
                const auto phase=state;id<MTLSharedEvent> retained=event;
                dispatch_after(dispatch_time(DISPATCH_TIME_NOW,5*NSEC_PER_SEC),
                    dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{
                        int expected=0;if(phase->compare_exchange_strong(expected,2))retained.signaledValue=1;
                    });
            }
            void release(){int expected=0;state->compare_exchange_strong(expected,1);event.signaledValue=1;}
            bool tripped()const{return state->load()==2;}
            ~ReleaseGate(){release();}
        } gate(event);
        auto blocker=fixture.device->makeCommandBuffer("Hold stable slab readers",&fixture.error);REQUIRE(blocker);
        id<MTLCommandBuffer> blocking_command=(__bridge id<MTLCommandBuffer>)blocker->nativeHandle();
        [blocking_command encodeWaitForEvent:event value:1];
        id<MTLBuffer> positions=(__bridge id<MTLBuffer>)fixture.vertices->nativeHandle();
        CHECK(positions.hazardTrackingMode==MTLHazardTrackingModeTracked);
        id<MTLBuffer> staging=[native newBufferWithBytes:positions.contents length:positions.length options:MTLResourceStorageModeShared];
        REQUIRE(staging);
        auto blit=[blocking_command blitCommandEncoder];REQUIRE(blit);
        [blit copyFromBuffer:staging sourceOffset:0 toBuffer:positions destinationOffset:0 size:positions.length];
        [blit endEncoding];
        REQUIRE(blocker->commit(&fixture.error));
        fixture.arena->beginFrame(1);
        std::vector<Batch> output(2048);
        const auto packet=[&](float z) {
            auto result=std::make_shared<std::vector<Input>>(output.size());
            std::vector<float> values(4+Fixture::joints*12,0.f);
            for(std::size_t j=0;j<Fixture::joints;++j){values[4+j*12]=values[9+j*12]=values[14+j*12]=1.f;}
            values[15]=z;
            auto pose=ALMetalAttachmentPaletteRecord::create(values.data(),values.size(),Fixture::joints,&fixture.error);REQUIRE(pose);
            for(std::size_t i=0;i<result->size();++i)
            {auto& input=(*result)[i];input.source=fixture.sources[1][i%2];input.source_generation=1;input.epoch=1;input.palette=pose;}
            return result;
        };
        const auto encode=[&](const auto& inputs,std::uint32_t slice) {
            REQUIRE(alMetalPrepareShadowBatches(*inputs,output,1));
            ALMetalWorldSpotShadowScene scene;scene.source_owner=inputs;
            scene.batches=output.data();scene.batch_count=output.size();scene.width=Fixture::width;scene.height=Fixture::height;
            scene.opaque_indirect_draws=true;
            REQUIRE(fixture.renderer->renderSpotShadow(*fixture.target,slice,scene,&fixture.error));
        };
        auto first=packet(.2f),second=packet(.3f);
        std::weak_ptr<const void> first_lifetime=first,second_lifetime=second;
        REQUIRE(fixture.renderer->beginShadowFrameBatch(1,"Two pending immutable shadow slabs",&fixture.error));
        auto completion=fixture.renderer->commandBatchCompletion();REQUIRE(completion);
        encode(first,0);encode(second,1);
        CHECK(fixture.renderer->shadowIndirectStats().stable_data_slots==2);
        REQUIRE(fixture.renderer->commitCommandBatch(&fixture.error));
        first.reset();second.reset();CHECK_FALSE(first_lifetime.expired());CHECK_FALSE(second_lifetime.expired());
        CHECK_FALSE(completion->isComplete());
        // Completed-reload transfer/reuse is tested separately above. Reload
        // submits synchronous lookup uploads, so placing it behind this gated
        // writer would make the test wait for its own gate (PPD-104).
        auto cancelled=packet(.4f);std::weak_ptr<const void> cancelled_lifetime=cancelled;
        REQUIRE(fixture.renderer->beginShadowFrameBatch(2,"Cancelled stable slab reader",&fixture.error));
        encode(cancelled,2);cancelled.reset();CHECK_FALSE(cancelled_lifetime.expired());
        CHECK(fixture.renderer->shadowIndirectStats().stable_data_slots==3);
        fixture.renderer->cancelCommandBatch();CHECK(cancelled_lifetime.expired());
        auto retry=packet(.5f);
        REQUIRE(fixture.renderer->beginShadowFrameBatch(2,"Abandoned slab can be reused",&fixture.error));
        const auto reuses=fixture.renderer->shadowIndirectStats().stable_data_reuses;
        encode(retry,2);CHECK(fixture.renderer->shadowIndirectStats().stable_data_reuses==reuses+1);
        fixture.renderer->cancelCommandBatch();retry.reset();
        CHECK_FALSE(gate.tripped());CHECK_FALSE(completion->isComplete());
        CHECK_FALSE(first_lifetime.expired());CHECK_FALSE(second_lifetime.expired());
        fixture.renderer.reset(); // Submitted commands independently own slabs.
        CHECK_FALSE(gate.tripped());CHECK_FALSE(completion->isComplete());
        CHECK_FALSE(first_lifetime.expired());CHECK_FALSE(second_lifetime.expired());
        gate.release();
        REQUIRE(fixture.device->waitUntilIdle(&fixture.error));REQUIRE(completion->isComplete());
        const auto deadline=Clock::now()+std::chrono::seconds(2);
        while((!first_lifetime.expired()||!second_lifetime.expired())&&Clock::now()<deadline)std::this_thread::yield();
        CHECK(first_lifetime.expired());CHECK(second_lifetime.expired());
        std::array<float,Fixture::width*Fixture::height> first_pixels{},second_pixels{};
        REQUIRE(fixture.target->readback(*fixture.device,0,0,{},first_pixels.data(),Fixture::width*sizeof(float),&fixture.error));
        REQUIRE(fixture.target->readback(*fixture.device,0,1,{},second_pixels.data(),Fixture::width*sizeof(float),&fixture.error));
        const auto center=Fixture::height/2*Fixture::width+Fixture::width/2;
        CHECK(std::abs(first_pixels[center]-.6f)<1.e-6f);CHECK(std::abs(second_pixels[center]-.65f)<1.e-6f);
    }
}

TEST_CASE("almetal: selective opaque commands preserve mixed covered pixels and query boundaries",
          "[almetal][shadow-opaque-only-parity]")
{
    @autoreleasepool
    {
        Fixture fixture;
        for(const bool mixed:{false,true})
        for(unsigned phase=0;phase<2;++phase)
        {
            CAPTURE(mixed,phase);
            const Scenario scenario{4608,3,mixed};
            fixture.frame(scenario,bulk,phase,true);const auto reference=fixture.pixels();
            const auto queries=fixture.last_queries;
            const auto diagnostic_before=fixture.renderer->shadowIndirectStats();
            const auto candidate=fixture.frame(scenario,opaque_icb,phase,true);
            const auto diagnostic_after=fixture.renderer->shadowIndirectStats();
            CHECK(fixture.pixels()==reference);CHECK(fixture.last_queries==queries);
            CHECK(candidate.opaque_prepared==Fixture::views*4096);
            CHECK(candidate.opaque_executed==Fixture::views*4096);CHECK(candidate.opaque_runs==Fixture::views*2);
            CHECK(candidate.stable_publications==Fixture::views*2);CHECK(candidate.stable_palettes==Fixture::views*16);
            CHECK(diagnostic_after.indirect_supported);
            const auto& old_diagnostic=diagnostic_before.opaque_diagnostics;
            const auto& diagnostic=diagnostic_after.opaque_diagnostics;
            CHECK(diagnostic.active_views-old_diagnostic.active_views==Fixture::views);
            CHECK(diagnostic.completed_views-old_diagnostic.completed_views==Fixture::views);
            CHECK(diagnostic.excluded_draws[0]-old_diagnostic.excluded_draws[0]==Fixture::views*512);
            for(std::size_t family=0;family<2;++family)
            {
                CHECK(diagnostic.input_draws[family]-old_diagnostic.input_draws[family]==Fixture::views*2048);
                CHECK(diagnostic.selected_runs[family]-old_diagnostic.selected_runs[family]==Fixture::views);
                CHECK(diagnostic.attempted_packets[family]-old_diagnostic.attempted_packets[family]==Fixture::views);
                CHECK(diagnostic.prepared_packets[family]-old_diagnostic.prepared_packets[family]==Fixture::views);
                CHECK(diagnostic.executed_draws[family]-old_diagnostic.executed_draws[family]==Fixture::views*2048);
                CHECK(diagnostic.run_buckets[family][4]-old_diagnostic.run_buckets[family][4]==Fixture::views);
                CHECK(diagnostic_after.opaque_last_view.run_max[family]==2048);
            }
        }
        for(unsigned family=0;family<3;++family)
        {
            const Scenario scenario{32,family,false};
            fixture.frame(scenario,bulk,0,true);const auto reference=fixture.pixels();
            const auto candidate=fixture.frame(scenario,opaque_icb,0,true);
            CHECK(fixture.pixels()==reference);CHECK(candidate.opaque_prepared==0);CHECK(candidate.stable_publications==0);
            CHECK(fixture.renderer->shadowIndirectStats().opaque_last_view.no_candidate_views==1);
        }
    }
}

TEST_CASE("almetal: selective opaque limits and missing certification preserve every direct caster",
          "[almetal][shadow-opaque-only-parity]")
{
    @autoreleasepool
    {
        Fixture fixture;std::uint64_t frame=0;
        for(unsigned kind=0;kind<3;++kind)
        {
            CAPTURE(kind);
            const std::size_t count=kind==0?16385:2048;
            std::vector<Batch> batches(count,fixture.sources[kind==2?1:0][0]->prototype());
            std::array<float,16> pose{};pose[4]=pose[9]=pose[14]=1.f;pose[15]=.2f;
            for(std::size_t n=0;n<count;++n)
            {
                auto& batch=batches[n];std::memcpy(batch.modelview_projection,alMetalShadowIdentity.data(),64);
                if(kind==0)batch.modelview_projection[14]=n+1==count?-.5f:.5f;
                if(kind==2){batch.skin_palette=pose.data();batch.skin_palette_float_count=pose.size();batch.skin_joint_count=1;}
            }
            ALMetalWorldVisibilityQuery query;query.batch_offset=1024;query.count_samples=1;
            std::memcpy(query.modelview_projection,alMetalShadowIdentity.data(),64);
            query.half_extent[0]=query.half_extent[1]=query.half_extent[2]=.3f;
            ALMetalWorldSpotShadowScene scene;scene.batches=batches.data();scene.batch_count=count;
            scene.width=Fixture::width;scene.height=Fixture::height;
            if(kind==1){scene.visibility_queries=&query;scene.visibility_query_count=1;}
            std::array<std::vector<float>,2> pixels;
            std::array<std::uint64_t,2> samples{};
            for(unsigned candidate=0;candidate<2;++candidate)
            {
                fixture.arena->beginFrame(++frame);scene.opaque_indirect_draws=candidate;
                const auto before=fixture.renderer->shadowIndirectStats();
                std::shared_ptr<ALMetalVisibilityResultBatch> results;
                REQUIRE(fixture.renderer->renderSpotShadow(*fixture.target,candidate,scene,&fixture.error,&results));
                pixels[candidate].resize(Fixture::width*Fixture::height);
                REQUIRE(fixture.target->readback(*fixture.device,0,candidate,{},pixels[candidate].data(),Fixture::width*sizeof(float),&fixture.error));
                if(kind==1){REQUIRE(results);REQUIRE(results->wait(0,samples[candidate],&fixture.error));CHECK(samples[candidate]>0);}
                const auto after=fixture.renderer->shadowIndirectStats();
                CHECK(after.encoded_records-before.encoded_records==count);
                CHECK(after.opaque_indirect_prepared_draws==before.opaque_indirect_prepared_draws);
                CHECK(after.stable_data_publications==before.stable_data_publications);
                CHECK(after.opaque_indirect_skipped_draws-before.opaque_indirect_skipped_draws==(candidate?count:0));
                if(candidate)
                {
                    const auto& diagnostic=after.opaque_last_view;
                    CHECK(diagnostic.active_views==1);CHECK(diagnostic.completed_views==1);
                    CHECK(diagnostic.no_candidate_views==1);CHECK(diagnostic.fallback_views==0);
                    CHECK(diagnostic.attempted_packets[0]==0);CHECK(diagnostic.attempted_packets[1]==0);
                    if(kind==0)
                    {
                        CHECK(diagnostic.run_max[0]==16385);
                        CHECK(diagnostic.run_buckets[0][5]==1);
                        CHECK(diagnostic.rejected_oversize_runs[0]==1);
                    }
                    else if(kind==1)
                    {
                        CHECK(diagnostic.run_max[0]==1024);
                        CHECK(diagnostic.run_buckets[0][3]==2);
                        CHECK(diagnostic.rejected_small_runs[0]==2);
                        CHECK(diagnostic.run_splits[0]==1);
                    }
                    else CHECK(diagnostic.excluded_draws[3]==2048);
                }
            }
            CHECK(pixels[0]==pixels[1]);CHECK(samples[0]==samples[1]);
            const auto center=Fixture::height/2*Fixture::width+Fixture::width/2;
            CHECK(std::abs(pixels[1][center]-(kind==0?.25f:kind==2?.6f:.5f))<1.e-6f);
        }
    }
}

TEST_CASE("almetal: opaque preparation failures retain direct pixels, queries and typed diagnostics",
          "[almetal][shadow-opaque-only-parity][shadow-opaque-diagnostics]")
{
    @autoreleasepool
    {
        Fixture fixture;
        std::uint64_t frame=0;
        constexpr std::array failures{
            ALMetalShadowPrepareFailure::unavailable,
            ALMetalShadowPrepareFailure::completion_tracking,
            ALMetalShadowPrepareFailure::validation,
            ALMetalShadowPrepareFailure::retention,
            ALMetalShadowPrepareFailure::native_allocation,
            ALMetalShadowPrepareFailure::host_allocation};
        constexpr std::array reasons{
            ALMetalOpaqueIndirectFallback::prepare_unavailable,
            ALMetalOpaqueIndirectFallback::prepare_completion,
            ALMetalOpaqueIndirectFallback::prepare_validation,
            ALMetalOpaqueIndirectFallback::prepare_retention,
            ALMetalOpaqueIndirectFallback::prepare_native_allocation,
            ALMetalOpaqueIndirectFallback::host_allocation};
        for(std::size_t family=0;family<2;++family)
        {
            CAPTURE(family);
            std::vector<Batch> batches(2048,fixture.sources[family][0]->prototype());
            // A retained source deliberately excludes the changing pose.
            // Supply the current certified pose just as production preparation
            // does, rather than submitting an unposed rigged prototype.
            std::shared_ptr<const ALMetalAttachmentPaletteRecord> current_pose;
            if(family)
            {
                std::vector<float> pose(4+Fixture::joints*12,0.f);
                for(std::size_t joint=0;joint<Fixture::joints;++joint)
                    pose[4+joint*12]=pose[9+joint*12]=pose[14+joint*12]=1.f;
                current_pose=ALMetalAttachmentPaletteRecord::create(
                    pose.data(),pose.size(),Fixture::joints,&fixture.error);
                INFO(fixture.error);REQUIRE(current_pose);
            }
            for(auto& batch:batches)
            {
                std::memcpy(batch.modelview_projection,alMetalShadowIdentity.data(),64);
                if(current_pose)
                {
                    batch.skin_palette_record=current_pose;
                    batch.skin_palette=current_pose->data();
                    batch.skin_palette_float_count=current_pose->size();
                    batch.skin_joint_count=current_pose->jointCount();
                }
            }
            std::array<ALMetalWorldVisibilityQuery,2> queries{};
            for(std::size_t q=0;q<queries.size();++q)
            {
                queries[q].batch_offset=q?batches.size():0;
                queries[q].count_samples=1;
                std::memcpy(queries[q].modelview_projection,alMetalShadowIdentity.data(),64);
                queries[q].half_extent[0]=queries[q].half_extent[1]=queries[q].half_extent[2]=.3f;
            }
            ALMetalWorldSpotShadowScene scene;
            scene.batches=batches.data();scene.batch_count=batches.size();
            scene.width=Fixture::width;scene.height=Fixture::height;
            scene.visibility_queries=queries.data();scene.visibility_query_count=queries.size();
            const auto draw=[&](unsigned slice)
            {
                fixture.arena->beginFrame(++frame);
                std::shared_ptr<ALMetalVisibilityResultBatch> result;
                const bool rendered=fixture.renderer->renderSpotShadow(
                    *fixture.target,slice,scene,&fixture.error,&result);
                INFO(fixture.error);REQUIRE(rendered);
                REQUIRE(result);
                std::array<std::uint64_t,2> samples{};
                for(std::size_t q=0;q<queries.size();++q)
                    REQUIRE(result->wait(q,samples[q],&fixture.error));
                std::vector<float> pixels(Fixture::width*Fixture::height);
                REQUIRE(fixture.target->readback(*fixture.device,0,slice,{},pixels.data(),Fixture::width*sizeof(float),&fixture.error));
                return std::pair{std::move(pixels),samples};
            };
            const auto reference=draw(0);
            scene.opaque_indirect_draws=true;
            for(std::size_t stage=0;stage<=failures.size();++stage)
            {
                CAPTURE(stage);
                const bool publication=stage==failures.size();
                const auto expected=publication?ALMetalOpaqueIndirectFallback::data_publication:reasons[stage];
                const auto before=fixture.renderer->shadowIndirectStats();
                if(publication)fixture.renderer->failNextOpaqueIndirectPublicationForTesting();
                else fixture.renderer->failNextOpaqueIndirectPreparationForTesting(failures[stage]);
                fixture.error="stale optional failure";
                const auto fallback=draw(1);
                CHECK(fixture.error.empty());
                CHECK(fallback==reference);
                const auto after=fixture.renderer->shadowIndirectStats();
                const auto& diagnostic=after.opaque_last_view;
                CHECK(diagnostic.active_views==1);CHECK(diagnostic.completed_views==1);
                CHECK(diagnostic.no_candidate_views==0);CHECK(diagnostic.fallback_views==1);
                CHECK(diagnostic.selected_runs[family]==1);
                CHECK(diagnostic.attempted_packets[family]==1);
                CHECK(diagnostic.attempted_draws[family]==2048);
                CHECK(diagnostic.prepared_packets[family]==0);
                CHECK(diagnostic.executed_draws[family]==0);
                CHECK(diagnostic.last_fallback==expected);
                CHECK(diagnostic.last_fallback_family==family);
                CHECK(diagnostic.fallback_reasons[static_cast<std::size_t>(expected)]==1);
                CHECK(after.opaque_indirect_fallbacks==before.opaque_indirect_fallbacks+1);
                CHECK(after.opaque_indirect_prepared_draws==before.opaque_indirect_prepared_draws);
                CHECK(after.encoded_records-before.encoded_records==2048);
                CHECK(draw(2)==reference); // The injected fault is one-shot.
                const auto& recovered=fixture.renderer->shadowIndirectStats().opaque_last_view;
                CHECK(recovered.fallback_views==0);CHECK(recovered.prepared_packets[family]==1);
                CHECK(recovered.executed_runs[family]==1);CHECK(recovered.executed_draws[family]==2048);
            }
        }
        const auto before_reload=fixture.renderer->shadowIndirectStats().opaque_diagnostics;
        REQUIRE(fixture.renderer->reloadShaders(&fixture.error));
        const auto after_reload=fixture.renderer->shadowIndirectStats().opaque_diagnostics;
        CHECK(after_reload.views==before_reload.views);
        CHECK(after_reload.attempted_packets==before_reload.attempted_packets);
        CHECK(after_reload.fallback_reasons==before_reload.fallback_reasons);
        CHECK(after_reload.last_fallback==before_reload.last_fallback);
    }
}

TEST_CASE("almetal: opaque diagnostics distinguish disabled, missing-arena and packet-budget selection",
          "[almetal][shadow-opaque-only-parity][shadow-opaque-diagnostics]")
{
    @autoreleasepool
    {
        Fixture fixture;std::uint64_t frame=0;
        std::vector<Batch> batches(32,fixture.sources[0][0]->prototype());
        for(auto& batch:batches)std::memcpy(batch.modelview_projection,alMetalShadowIdentity.data(),64);
        ALMetalWorldSpotShadowScene scene;scene.batches=batches.data();scene.batch_count=batches.size();
        scene.width=Fixture::width;scene.height=Fixture::height;
        const auto draw=[&]
        {
            fixture.arena->beginFrame(++frame);
            REQUIRE(fixture.renderer->renderSpotShadow(*fixture.target,0,scene,&fixture.error));
            REQUIRE(fixture.device->waitUntilIdle(&fixture.error));
            return fixture.renderer->shadowIndirectStats();
        };
        auto stats=draw();CHECK(stats.indirect_supported);
        CHECK(stats.opaque_last_view.gate_views[0]==1);
        scene.opaque_indirect_draws=true;
        fixture.renderer->setFrameData({});
        stats=draw();CHECK(stats.opaque_last_view.gate_views[2]==1);
        CHECK(stats.opaque_last_view.active_views==0);
        CHECK(stats.opaque_last_view.attempted_packets[0]==0);
        fixture.renderer->setFrameData(fixture.arena);

        // Preserve PPD112's current bounded selection policy, but make the
        // missed 2k run observable instead of confusing it with API failure.
        batches.assign(16*1024+2048,fixture.sources[0][0]->prototype());
        for(auto& batch:batches)std::memcpy(batch.modelview_projection,alMetalShadowIdentity.data(),64);
        scene.batches=batches.data();scene.batch_count=batches.size();
        std::array<ALMetalWorldVisibilityQuery,16> queries{};
        for(std::size_t q=0;q<queries.size();++q)
        {
            queries[q].batch_offset=(q+1)*1024;
            std::memcpy(queries[q].modelview_projection,alMetalShadowIdentity.data(),64);
            queries[q].half_extent[0]=queries[q].half_extent[1]=queries[q].half_extent[2]=.1f;
        }
        scene.visibility_queries=queries.data();scene.visibility_query_count=queries.size();
        stats=draw();const auto& diagnostic=stats.opaque_last_view;
        CHECK(diagnostic.completed_views==1);CHECK(diagnostic.no_candidate_views==1);
        CHECK(diagnostic.run_count[0]==17);CHECK(diagnostic.run_max[0]==2048);
        CHECK(diagnostic.run_buckets[0][3]==16);CHECK(diagnostic.run_buckets[0][4]==1);
        CHECK(diagnostic.rejected_small_runs[0]==16);
        CHECK(diagnostic.rejected_budget_runs[0]==1);CHECK(diagnostic.rejected_budget_draws[0]==2048);
        CHECK(diagnostic.selected_runs[0]==0);CHECK(diagnostic.attempted_packets[0]==0);
        CHECK(diagnostic.run_splits[0]==16);CHECK(diagnostic.fallback_views==0);
    }
}

TEST_CASE("almetal: opt-in complete mixed selective opaque command cost",
          "[.][almetal][shadow-opaque-only-cost]")
{
    @autoreleasepool
    {
        if(!enabled("ALCHEMY_METAL_SHADOW_OPAQUE_ONLY_BENCHMARK"))
            SKIP("Set ALCHEMY_METAL_SHADOW_OPAQUE_ONLY_BENCHMARK=1 for the isolated mixed opaque gate");
#ifndef NDEBUG
        SKIP("Native mixed opaque timing requires Release");
#endif
        REQUIRE_FALSE(enabled("MTL_DEBUG_LAYER"));REQUIRE_FALSE(enabled("MTL_SHADER_VALIDATION"));
        REQUIRE_FALSE(enabled("MTL_CAPTURE_ENABLED"));REQUIRE_FALSE(enabled("MTL_HUD_ENABLED"));
        std::array<std::unique_ptr<Fixture>,2> fixtures{{std::make_unique<Fixture>(),std::make_unique<Fixture>()}};
        std::cout<<std::setprecision(12)<<"SHADOW_OPAQUE_ONLY_COST source="
            <<(std::getenv("ALCHEMY_BENCHMARK_SOURCE")?std::getenv("ALCHEMY_BENCHMARK_SOURCE"):"unspecified")
            <<" build=Release counts=2048_static_opaque_512_rigged_PBR_2048_rigged_opaque views=6_streamed"
              " queries=2_original_boundaries_per_view quality=identical_rendering caches=independent_per_arm"
              " control=unchanged_bulk_direct selected=CPU_opaque_ICB"
              " includes=packet_pose_seal_serial_prepare_validation_encode_all_commits_retirement\n";
        unsigned sample_id=0;
        for(const bool mixed:{false,true})
        {
            const Scenario scenario{4608,3,mixed};
            for(unsigned phase=0;phase<2;++phase)
            {
                fixtures[0]->frame(scenario,bulk,phase,true);const auto pixels=fixtures[0]->pixels();
                const auto queries=fixtures[0]->last_queries;
                fixtures[1]->frame(scenario,opaque_icb,phase,true);
                REQUIRE(fixtures[1]->pixels()==pixels);REQUIRE(fixtures[1]->last_queries==queries);
            }
            for(unsigned warm=0;warm<4;++warm)
            {fixtures[0]->frame(scenario,bulk,warm,true);fixtures[1]->frame(scenario,opaque_icb,warm,true);}
            std::array<std::vector<double>,2> cpu,wall,gpu;
            for(unsigned block=0;block<10;++block)
            for(unsigned repetition=0;repetition<5;++repetition)
            {
                const std::array<bool,4> order=block%2?std::array<bool,4>{{true,false,false,true}}:
                    std::array<bool,4>{{false,true,true,false}};
                for(unsigned position=0;position<order.size();++position)
                {
                    const bool candidate=order[position];
                    const auto sample=fixtures[candidate]->frame(scenario,candidate?opaque_icb:bulk,block*5+repetition,true);
                    const double total=sample.cpu+sample.commit+sample.release;
                    cpu[candidate].push_back(total);wall[candidate].push_back(sample.wall+sample.release);gpu[candidate].push_back(sample.legacy_gpu);
                    std::cout<<"SHADOW_OPAQUE_ONLY_SAMPLE sample="<<sample_id++<<" candidate="<<candidate
                        <<" visibility="<<(mixed?"mixed_25percent_offscreen":"all_visible")
                        <<" block="<<block<<" repetition="<<repetition<<" position="<<position
                        <<" cpu_total_ms="<<total<<" prepare_encode_ms="<<sample.cpu<<" commit_ms="<<sample.commit
                        <<" release_ms="<<sample.release<<" wall_completed_release_ms="<<sample.wall+sample.release
                        <<" legacy_gpu_sum_ms="<<sample.legacy_gpu<<" native_commands="<<sample.commands
                        <<" opaque_prepared="<<sample.opaque_prepared<<" opaque_executed="<<sample.opaque_executed
                        <<" opaque_runs="<<sample.opaque_runs<<" opaque_skipped="<<sample.opaque_skipped
                        <<" stable_publications="<<sample.stable_publications<<" stable_palettes="<<sample.stable_palettes
                        <<" stable_fallbacks="<<sample.stable_fallbacks<<'\n';
                }
            }
            for(unsigned candidate=0;candidate<2;++candidate)
            {
                REQUIRE(cpu[candidate].size()==100);
                std::cout<<"SHADOW_OPAQUE_ONLY_SUMMARY visibility="<<(mixed?"mixed_25percent_offscreen":"all_visible")
                    <<" candidate="<<candidate<<" frames="<<cpu[candidate].size()
                    <<" p50_cpu_total_ms="<<percentile(cpu[candidate],.5)<<" p95_cpu_total_ms="<<percentile(cpu[candidate],.95)
                    <<" p50_wall_ms="<<percentile(wall[candidate],.5)<<" p95_wall_ms="<<percentile(wall[candidate],.95)
                    <<" p50_gpu_sum_ms="<<percentile(gpu[candidate],.5)<<" p95_gpu_sum_ms="<<percentile(gpu[candidate],.95)<<'\n';
            }
        }
        std::cout<<"SHADOW_OPAQUE_ONLY_LIMIT headless_mechanism_only;not_live_FPS;R32_parity_not_private_D32;"
            "sum_of_overlapping_GPU_envelopes_is_not_GPU_busy_or_frame_span\n";
    }
}

