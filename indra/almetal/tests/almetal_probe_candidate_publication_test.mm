/**
 * @file almetal_probe_candidate_publication_test.mm
 * @brief Native candidate publication, readiness, admission and lifetime.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "../almetalworld.h"
#include "../almetalprobecandidates.h"
#include "../almetalresource.h"
#include <catch2/catch_test_macros.hpp>
#import <Metal/Metal.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <thread>
#include <utility>
#include <vector>

namespace
{
using Result = ALMetalProbeCandidatePreparation;
using Binding = ALMetalProbeCandidateBinding;
using Reason = ALMetalProbeCandidateReason;

struct Fixture
{
    std::string error;
    std::unique_ptr<ALMetalDevice> device;
    std::shared_ptr<ALMetalWorldFrameData> data;
    std::shared_ptr<const ALMetalShaderLibrary> library;
    std::unique_ptr<ALMetalComputePipeline> pipeline;
    ALMetalProbeCandidatePacket packet;
    ALMetalWorldReflectionProbeConstants probes;
    std::array<float,16> projection{}, inverse{};
    std::uint64_t library_epoch = 0;
    bool reverse_z = false;
    explicit Fixture(ALMetalResourcePlanMode mode = ALMetalResourcePlanMode::automatic)
        : device(ALMetalDevice::create(&error, mode))
    {
        INFO(error); REQUIRE(device);
        data = ALMetalWorldFrameData::create(*device, &error); REQUIRE(data);
        library = data->builtinLibrary(&error); INFO(error); REQUIRE(library);
        library_epoch = data->builtinLibraryEpoch();
        REQUIRE(library->hasFunction("almetal_world_probe_candidate_tiles"));
        ALMetalComputePipelineDescriptor descriptor;
        descriptor.library = library.get();
        descriptor.function = "almetal_world_probe_candidate_tiles";
        descriptor.label = "Probe publication correctness kernel";
        pipeline = ALMetalComputePipeline::create(*device, descriptor, &error);
        INFO(error); REQUIRE(pipeline);
        std::printf("probe_candidate_publication pipeline_validation=%ld\n",
            long([(__bridge id<MTLComputePipelineState>)pipeline->nativeHandle() shaderValidation]));
        data->beginFrame(1);
        packet.config[0] = 3; packet.config[1] = 65; packet.config[2] = 33; packet.config[3] = 1;
        packet.bounds[0] = {0,0,65,33};
        packet.bounds[1] = {0,0,16,16};
        packet.bounds[2] = {0,0,65,33};
        probes.config[0] = 3.f;
        probes.ref_index[2][3] = 1; // manual: always present in every tile
        for (unsigned i : {0u,5u,10u,15u}) projection[i] = inverse[i] = 1.f;
    }
    ~Fixture() { if (device) device->waitUntilIdle(); }
    auto command()
    {
        auto result = device->makeCommandBuffer("Probe publication correctness command", &error);
        INFO(error); REQUIRE(result); return result;
    }
    Result prepare(ALMetalCommandBuffer& command, Binding& binding)
    {
        return data->prepareProbeCandidates(command, pipeline.get(), library,
            library_epoch, packet, probes, projection, inverse, reverse_z, binding, &error);
    }
    void key(unsigned value)
    {
        REQUIRE(value < 34);
        // Distinct actual kernel inputs, including the 33rd/34th resident
        // requests. SH scale is not a mask dependency and must permit reuse.
        packet.bounds[1] = {value,0,value+16,16};
    }
    void resize(std::uint32_t width, std::uint32_t height)
    {
        packet.config[1] = width; packet.config[2] = height;
        packet.bounds[0] = packet.bounds[2] = {0,0,width,height};
    }
    std::unique_ptr<ALMetalBuffer> copyMasks(ALMetalCommandBuffer& command, const Binding& binding)
    {
        REQUIRE(binding.masks);
        ALMetalBufferDescriptor descriptor;
        descriptor.length = binding.masks->length();
        descriptor.storage = ALMetalStorageMode::shared;
        auto readback = ALMetalBuffer::create(*device, descriptor, &error); REQUIRE(readback);
        id<MTLBlitCommandEncoder> blit = [(__bridge id<MTLCommandBuffer>)command.nativeHandle() blitCommandEncoder];
        REQUIRE(blit);
        [blit copyFromBuffer:(__bridge id<MTLBuffer>)binding.masks->nativeHandle() sourceOffset:0
            toBuffer:(__bridge id<MTLBuffer>)readback->nativeHandle() destinationOffset:0 size:descriptor.length];
        [blit endEncoding];
        return readback;
    }
};

void checkDeclineReasons(const Fixture& fixture,
    std::initializer_list<std::pair<Reason,std::uint64_t>> counts = {})
{
    std::array<std::uint64_t,alMetalProbeCandidateReasonCount> expected{};
    std::uint64_t total = 0;
    for (const auto& [reason,count] : counts)
    {
        expected[static_cast<std::size_t>(reason)] = count;
        total += count;
    }
    const auto stats = fixture.data->stats();
    // Each unavailable attempt has one cause. Ready/reused work and fatal
    // native-prefix failures must not populate these decline buckets.
    CHECK(stats.candidate_decline_reasons == expected);
    CHECK(stats.candidate_declines == total);
}

template<class Predicate> bool eventually(Predicate predicate)
{
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    do { if (predicate()) return true; std::this_thread::yield(); }
    while (std::chrono::steady_clock::now() < deadline);
    return predicate();
}
}

TEST_CASE("Tight probe tiles retain actual reconstructed receivers and summarize every manual index",
          "[almetal][probe-candidate-publication][probe-direct-walk]")
{
    @autoreleasepool
    {
        Fixture f;
        REQUIRE(f.library->hasFunction("almetal_world_probe_candidate_tiles_tight"));
        ALMetalComputePipelineDescriptor descriptor;
        descriptor.library = f.library.get();
        descriptor.function = "almetal_world_probe_candidate_tiles_tight";
        descriptor.label = "Tight probe tile conservative coverage";
        auto pipeline = ALMetalComputePipeline::create(*f.device, descriptor, &f.error);
        INFO(f.error); REQUIRE(pipeline);
        // Independent wire-layout oracle, rather than copying the producer's
        // type: this input exceeds Metal's inline setBytes limit.
        struct alignas(16) TightInput
        {
            float inverse[16]{};
            float config[4]{};
            std::uint32_t manual[8]{};
            float sphere[256][4]{};
        };
        static_assert(sizeof(TightInput) == 4208);
        static_assert(offsetof(TightInput, manual) == 80);
        static_assert(offsetof(TightInput, sphere) == 112);
        struct View {unsigned width, height; float tangent;};
        for (const auto view : {View{65,33,1.f}, View{40,40,10.f}, View{17,19,30.f}})
            for (const bool reverse : {false,true})
                for (const bool manual_default : {false,true})
                {
                    CAPTURE(view.width,view.height,view.tangent,reverse,manual_default);
                    TightInput tight;
                    tight.inverse[0] = tight.inverse[5] = view.tangent;
                    tight.inverse[11] = reverse ? 10.f : -5.f;
                    tight.inverse[14] = -1.f;
                    tight.inverse[15] = reverse ? 0.f : 5.f;
                    tight.config[0] = 2.f; tight.config[1] = 256.f;
                    if (manual_default) tight.manual[0] |= 1u;
                    tight.manual[1] |= 1u; // index32: outside the first word
                    tight.manual[7] |= 1u << 31; // index255: last possible probe
                    ALMetalProbeCandidatePacket packet;
                    packet.config[0]=256; packet.config[1]=view.width;
                    packet.config[2]=view.height; packet.config[3]=1;
                    for (auto& rectangle : packet.bounds)
                        rectangle={0,0,view.width,view.height};
                    for (unsigned index=1;index<256;++index)
                    {
                        auto* sphere=tight.sphere[index];
                        const float x=(float(index%15)+.5f)/15.f*2.f-1.f;
                        const float y=(float(index/15)+.5f)/18.f*2.f-1.f;
                        sphere[0]=x*2.f*view.tangent; sphere[1]=y*2.f*view.tangent;
                        sphere[2]=-2.f; sphere[3]=.12f;
                    }
                    // Inside-eye volumes, a wholly behind-eye volume, and the
                    // exact extreme-FOV receiver that the revision2 cone lost.
                    tight.sphere[1][0]=tight.sphere[1][1]=tight.sphere[1][2]=0.f;
                    tight.sphere[1][3]=5.f;
                    tight.sphere[2][0]=tight.sphere[2][1]=0.f;
                    tight.sphere[2][2]=3.f; tight.sphere[2][3]=.5f;
                    tight.sphere[32][0]=tight.sphere[32][1]=0.f;
                    tight.sphere[32][2]=-2.f; tight.sphere[32][3]=.2f;
                    const float witness_x=std::min(16.5f,float(view.width)-.5f);
                    const float witness_y=std::min(16.5f,float(view.height)-.5f);
                    tight.sphere[255][0]=(witness_x/view.width*2.f-1.f)*view.tangent*.1f;
                    tight.sphere[255][1]=(witness_y/view.height*2.f-1.f)*view.tangent*.1f;
                    tight.sphere[255][2]=-.1f; tight.sphere[255][3]=.001f;

                    const std::array<std::uint32_t,4> grid{
                        1u+(view.width-1u)/16u,1u+(view.height-1u)/16u,view.width,view.height};
                    const auto make_buffer=[&](const void* input,std::size_t bytes)
                    {
                        ALMetalBufferDescriptor d;d.length=bytes;d.storage=ALMetalStorageMode::shared;
                        auto buffer=ALMetalBuffer::create(*f.device,d,&f.error);REQUIRE(buffer);
                        if(input)REQUIRE(buffer->write(0,input,bytes,&f.error));
                        return buffer;
                    };
                    auto input=make_buffer(&tight,sizeof(tight));
                    auto rectangles=make_buffer(&packet,sizeof(packet));
                    const std::size_t words=std::size_t(grid[0])*grid[1]*8u;
                    auto output=make_buffer(nullptr,words*sizeof(std::uint32_t));
                    const auto dispatch=[&]()
                    {
                        auto command=f.command();
                        auto encoder=ALMetalComputeEncoder::begin(*command,"Tight probe coverage",&f.error);
                        REQUIRE(encoder); REQUIRE(encoder->setPipeline(*pipeline,&f.error));
                        REQUIRE(encoder->setBuffer(0,*rectangles,0,&f.error));
                        REQUIRE(encoder->setBuffer(1,*output,0,&f.error));
                        REQUIRE(encoder->setBytes(2,grid.data(),sizeof(grid),&f.error));
                        REQUIRE(encoder->setBuffer(3,*input,0,&f.error));
                        REQUIRE(encoder->dispatch(grid[0],grid[1],1,8,1,1,&f.error));
                        REQUIRE(encoder->end(&f.error)); REQUIRE(command->commitAndWait(&f.error));
                        std::vector<std::uint32_t> masks(words);
                        REQUIRE(output->read(0,masks.data(),words*sizeof(masks[0]),&f.error));
                        return masks;
                    };
                    const auto masks=dispatch();
                    for(std::size_t tile=0;tile<words/8;++tile)
                    {
                        const bool flagged=(masks[tile*8]&1u)!=0;
                        const bool manual=manual_default || (masks[tile*8+1]&1u) ||
                            (masks[tile*8+7]&(1u<<31));
                        CHECK(flagged==manual);
                    }
                    unsigned covered=0,high_manual=0;
                    for(unsigned y=0;y<view.height;++y)for(unsigned x=0;x<view.width;++x)
                        for(const float distance : {.1f,2.f,20.f})
                        {
                            const float depth=reverse ? .1f/distance : 1.f-.1f/distance;
                            const float q[4]{(x+.5f)/view.width*2.f-1.f,
                                (y+.5f)/view.height*2.f-1.f,reverse ? depth : depth*2.f-1.f,1.f};
                            float eye[4]{};
                            for(unsigned row=0;row<4;++row)for(unsigned column=0;column<4;++column)
                                eye[row]=std::fma(tight.inverse[column*4+row],q[column],eye[row]);
                            for(unsigned row=0;row<3;++row)eye[row]/=std::max(eye[3],.000001f);
                            const auto offset=(std::size_t(y/16)*grid[0]+x/16)*8;
                            for(unsigned index=1;index<256;++index)
                            {
                                float square=0;
                                for(unsigned row=0;row<3;++row)
                                {const float d=eye[row]-tight.sphere[index][row];square=std::fma(d,d,square);}
                                if(square>tight.sphere[index][3]*tight.sphere[index][3])continue;
                                ++covered; high_manual+=index==255;
                                REQUIRE((masks[offset+index/32]&(1u<<(index&31)))!=0);
                                if(index==32||index==255)REQUIRE((masks[offset]&1u)!=0);
                            }
                        }
                    CHECK(covered>0); CHECK(high_manual>0);
                    packet.config[3]=0;
                    REQUIRE(rectangles->write(0,&packet,sizeof(packet),&f.error));
                    const auto invalid=dispatch();
                    CHECK(std::all_of(invalid.begin(),invalid.end(),
                        [](std::uint32_t word){return word==0xffffffffu;}));
                }
    }
}

namespace
{
ALMetalProbeCandidateTight publicationTight(Fixture& f)
{
    f.probes={};f.probes.config[0]=3.f;
    f.probes.ref_sphere[0][3]=100.f;f.probes.ref_index[0][1]=-1;
    f.probes.ref_sphere[1][2]=-2.f;f.probes.ref_sphere[1][3]=.5f;
    f.probes.ref_sphere[2][2]=-4.f;f.probes.ref_sphere[2][3]=1.f;
    f.probes.ref_index[1][1]=f.probes.ref_index[2][1]=-1;f.probes.ref_index[2][3]=1;
    f.probes.ref_params[1][3]=1.5f;f.probes.ref_params[2][3]=3.f;
    for(auto& bucket:f.probes.ref_bucket)bucket[0]=1;
    f.projection={};f.inverse={};f.reverse_z=true;
    f.projection[0]=f.projection[5]=1.f;f.projection[11]=-1.f;f.projection[14]=.1f;
    f.inverse[0]=f.inverse[5]=1.f;f.inverse[11]=10.f;f.inverse[14]=-1.f;
    ALMetalProbeCandidateView view;view.width=65;view.height=33;view.raster_mapping_certified=true;
    std::copy(f.projection.begin(),f.projection.end(),view.projection);
    std::array<ALMetalProbeCandidateSphere,3> spheres{};
    for(unsigned index=0;index<3;++index)
    {
        std::copy_n(f.probes.ref_sphere[index],4,spheres[index].center_radius);
        spheres[index].priority=f.probes.ref_index[index][3];
    }
    f.packet=alMetalBuildProbeCandidates(spheres,3.f,view);
    ALMetalProbeCandidateTight tight;
    REQUIRE(alMetalBuildProbeCandidateTight(f.probes,f.inverse,2.,tight)==ALMetalProbeDirectWalkReason::admitted);
    return tight;
}
std::unique_ptr<ALMetalComputePipeline> tightPublicationPipeline(Fixture& f)
{
    ALMetalComputePipelineDescriptor descriptor;descriptor.library=f.library.get();
    descriptor.function="almetal_world_probe_candidate_tiles_tight";descriptor.label="Tight publication identity";
    auto pipeline=ALMetalComputePipeline::create(*f.device,descriptor,&f.error);INFO(f.error);REQUIRE(pipeline);
    return pipeline;
}
}

TEST_CASE("Tight probe publication keys every producer input and retains the immutable buffer",
          "[almetal][probe-candidate-publication][probe-direct-walk]")
{
    @autoreleasepool
    {
        Fixture f;auto tight=publicationTight(f);auto pipeline=tightPublicationPipeline(f);
        auto command=f.command();Binding ordinary,first;
        REQUIRE(f.prepare(*command,ordinary)==Result::ready);
        const auto prepare=[&](Binding& binding)
        {
            return f.data->prepareProbeCandidates(*command,pipeline.get(),f.library,f.library_epoch,
                f.packet,f.probes,f.projection,f.inverse,true,binding,&f.error,&tight);
        };
        REQUIRE(prepare(first)==Result::ready);REQUIRE(first.tight_buffer);REQUIRE(first.owner);
        CHECK(first.owner!=ordinary.owner);CHECK(first.masks!=ordinary.masks);
        ALMetalProbeCandidateTight stored;
        REQUIRE(first.tight_buffer->read(first.tight_offset,&stored,sizeof(stored),&f.error));
        CHECK(std::memcmp(&stored,&tight,sizeof(tight))==0);
        Binding hit;const auto allocations=alMetalResourceAllocationStats().buffers_created;
        REQUIRE(prepare(hit)==Result::ready);CHECK(hit.owner==first.owner);CHECK(hit.tight_buffer==first.tight_buffer);
        CHECK(alMetalResourceAllocationStats().buffers_created==allocations);
        const auto original=tight;
        const auto original_projection=f.projection;
        for(unsigned mutation=0;mutation<4;++mutation)
        {
            CAPTURE(mutation);tight=original;f.projection=original_projection;
            f.probes.ref_index[0][3]=0;std::copy_n(original.inverse_projection,16,f.inverse.begin());
            if(mutation==0)
            {tight.inverse_projection[0]*=1.125f;f.inverse[0]=tight.inverse_projection[0];f.projection[0]=1.f/f.inverse[0];}
            if(mutation==1)tight.sphere[1][3]+=.00001f; // still conservative; the larger manual probe sets the guard
            if(mutation==2){tight.manual[0]|=1u;f.probes.ref_index[0][3]=1;}
            if(mutation==3)tight.config[2]*=2.f;
            Binding changed;REQUIRE(prepare(changed)==Result::ready);
            CHECK(changed.owner!=first.owner);CHECK(changed.masks!=first.masks);
            CHECK(changed.tight_buffer!=first.tight_buffer);
        }
        tight=original;f.projection=original_projection;f.probes.ref_index[0][3]=0;
        std::copy_n(original.inverse_projection,16,f.inverse.begin());
        Binding restored;REQUIRE(prepare(restored)==Result::ready);CHECK(restored.owner==first.owner);
        Binding ordinary_again;REQUIRE(f.prepare(*command,ordinary_again)==Result::ready);
        CHECK(ordinary_again.owner==ordinary.owner);CHECK_FALSE(ordinary_again.tight_buffer);
        std::weak_ptr<const void> lifetime=first.owner;
        ordinary={};ordinary_again={};first={};hit={};restored={};f.data.reset();
        CHECK_FALSE(lifetime.expired());REQUIRE(command->commitAndWait(&f.error));command.reset();
        CHECK(eventually([&]{return lifetime.expired();}));
    }
}

TEST_CASE("Tight producer input mutations during reentrant admission cannot publish stale masks",
          "[almetal][probe-candidate-publication][probe-direct-walk]")
{
    @autoreleasepool
    {
        for(unsigned mutation=0;mutation<4;++mutation)
        {
            CAPTURE(mutation);Fixture f;auto tight=publicationTight(f);auto pipeline=tightPublicationPipeline(f);
            auto command=f.command();unsigned callbacks=0;
            f.data->setSourcePublicationAdmission([&](const ALMetalWorldSourcePublicationWork& work)->std::shared_ptr<const void>
            {
                ++callbacks;CHECK(work.allocation_bytes>=sizeof(ALMetalProbeCandidateTight));
                if(mutation==0)tight.inverse_projection[0]*=1.125f;
                if(mutation==1)tight.sphere[1][0]+=.01f;
                if(mutation==2)tight.manual[0]|=1u;
                if(mutation==3)tight.config[2]*=2.f;
                return std::make_shared<int>(42);
            });
            Binding binding;
            CHECK(f.data->prepareProbeCandidates(*command,pipeline.get(),f.library,f.library_epoch,
                f.packet,f.probes,f.projection,f.inverse,true,binding,&f.error,&tight)==Result::unavailable);
            CHECK(callbacks==1);CHECK(binding.reason==Reason::inputs_changed);
            CHECK_FALSE(binding.masks);CHECK_FALSE(binding.tight_buffer);CHECK_FALSE(binding.owner);CHECK_FALSE(binding.native_prefix);
            CHECK(f.data->stats().candidate_preparations==0);CHECK(f.data->stats().candidate_failures==0);
            REQUIRE(command->commitAndWait(&f.error));
        }
    }
}

TEST_CASE("Probe publication declines before native work for missing or unusable inputs",
          "[almetal][probe-candidate-publication]")
{
    @autoreleasepool
    {
        Fixture f; auto command = f.command();
        const auto buffers = alMetalResourceAllocationStats().buffers_created;
        const auto commits = ALMetalDevice::committedCommandBufferCount();
        Binding binding;
        CHECK(f.data->prepareProbeCandidates(*command, nullptr, f.library,
            f.data->builtinLibraryEpoch(), f.packet, f.probes, f.projection, f.inverse,
            false, binding, &f.error) == Result::unavailable);
        CHECK(binding.reason == Reason::unsupported_inputs);
        CHECK_FALSE(binding.masks); CHECK_FALSE(binding.owner); CHECK_FALSE(binding.native_prefix);
        auto original = f.packet;
        f.packet.config[3] = 0;
        CHECK(f.prepare(*command,binding) == Result::unavailable);
        CHECK(binding.reason == Reason::unsupported_inputs);
        f.packet = original; f.packet.config[0] = 257;
        CHECK(f.prepare(*command,binding) == Result::unavailable);
        CHECK(binding.reason == Reason::unsupported_inputs);
        f.packet = original; f.packet.bounds[0].x_min = 1;
        CHECK(f.prepare(*command,binding) == Result::unavailable);
        CHECK(binding.reason == Reason::invalid_bounds);
        f.packet = original; f.packet.bounds[1] = f.packet.bounds[0];
        CHECK(f.prepare(*command,binding) == Result::unavailable); // all full
        CHECK(binding.reason == Reason::all_full);
        f.packet = original; f.packet.bounds[2] = {0,0,1,1};
        CHECK(f.prepare(*command,binding) == Result::unavailable); // manual cannot be bounded
        CHECK(binding.reason == Reason::invalid_bounds);
        f.packet = original; f.resize(65536,65536);
        CHECK(f.prepare(*command,binding) == Result::unavailable); // per-record byte cap
        CHECK(binding.reason == Reason::byte_budget);
        CHECK_FALSE(binding.masks); CHECK_FALSE(binding.owner); CHECK_FALSE(binding.native_prefix);
        CHECK(f.error.empty());
        CHECK(f.data->stats().candidate_preparations == 0);
        CHECK(f.data->stats().candidate_failures == 0);
        checkDeclineReasons(f, {{Reason::unsupported_inputs,3}, {Reason::invalid_bounds,2},
            {Reason::all_full,1}, {Reason::byte_budget,1}});
        CHECK(alMetalResourceAllocationStats().buffers_created == buffers);
        CHECK(ALMetalDevice::committedCommandBufferCount() == commits);
    }
}

TEST_CASE("Probe publication reuses one command and retains output through completion",
          "[almetal][probe-candidate-publication]")
{
    @autoreleasepool
    {
        Fixture f; auto command = f.command();
        std::weak_ptr<const void> credit;
        unsigned admissions = 0;
        f.data->setSourcePublicationAdmission([&](const ALMetalWorldSourcePublicationWork& work)
            ->std::shared_ptr<const void>
        {
            ++admissions; CHECK(work.allocation_bytes > 0);
            CHECK(work.copied_bytes > 0); CHECK(work.encoded_bytes == 480);
            auto owner = std::make_shared<int>(42); credit = owner; return owner;
        });
        const auto commits = ALMetalDevice::committedCommandBufferCount();
        Binding first;
        REQUIRE(f.prepare(*command,first) == Result::ready);
        CHECK(first.reason == Reason::none);
        REQUIRE(first.masks); REQUIRE(first.owner); CHECK(first.native_prefix);
        CHECK((first.grid == std::array<std::uint32_t,4>{5,3,65,33}));
        CHECK(first.masks->length() == 480);
        CHECK_FALSE(credit.expired());
        const auto buffers = alMetalResourceAllocationStats().buffers_created;
        Binding second;
        REQUIRE(f.prepare(*command,second) == Result::ready);
        CHECK(second.reason == Reason::none);
        CHECK(second.masks == first.masks); CHECK(second.owner == first.owner); CHECK(second.native_prefix);
        CHECK(admissions == 1);
        CHECK(f.data->stats().candidate_preparations == 1);
        CHECK(f.data->stats().candidate_reuses == 1);
        checkDeclineReasons(f);
        CHECK(alMetalResourceAllocationStats().buffers_created == buffers);
        CHECK(ALMetalDevice::committedCommandBufferCount() == commits);
        auto readback = f.copyMasks(*command, first);
        std::weak_ptr<const void> publication = first.owner;
        first = {}; second = {}; f.data.reset();
        CHECK_FALSE(publication.expired()); // only the command now owns publication/credit
        CHECK_FALSE(credit.expired());
        REQUIRE(command->commitAndWait(&f.error));
        CHECK(command->completionToken()->status() == ALMetalCommandStatus::completed);
        std::array<std::uint32_t,120> words{};
        REQUIRE(readback->read(0, words.data(), sizeof(words), &f.error));
        for (unsigned tile = 0; tile < 15; ++tile)
            for (unsigned word = 0; word < 8; ++word)
                CHECK(words[tile*8+word] == (word ? 0u : (tile ? 5u : 7u)));
        command.reset();
        CHECK(eventually([&] { return publication.expired() && credit.expired(); }));
    }
}

TEST_CASE("Probe publication rejects another pending producer and reuses completed output",
          "[almetal][probe-candidate-publication]")
{
    @autoreleasepool
    {
        Fixture f;
        auto first_command = f.command(); Binding first;
        REQUIRE(f.prepare(*first_command,first) == Result::ready);
        CHECK(first.reason == Reason::none);
        auto pending_command = f.command(); Binding pending;
        REQUIRE(f.prepare(*pending_command,pending) == Result::ready);
        CHECK(pending.reason == Reason::none);
        CHECK(pending.owner != first.owner); CHECK(pending.masks != first.masks);
        CHECK(pending.native_prefix);
        CHECK(f.data->stats().candidate_preparations == 2);
        CHECK(f.data->stats().candidate_reuses == 0);
        REQUIRE(first_command->commitAndWait(&f.error));
        pending_command.reset(); // abandon the duplicate producer, retaining its binding
        f.data->beginFrame(2);
        auto consumer = f.command(); Binding completed;
        const auto allocations = alMetalResourceAllocationStats().buffers_created;
        REQUIRE(f.prepare(*consumer,completed) == Result::ready);
        CHECK(completed.reason == Reason::none);
        CHECK(completed.owner == first.owner); CHECK(completed.masks == first.masks);
        CHECK_FALSE(completed.native_prefix);
        CHECK(f.data->stats().candidate_preparations == 2);
        CHECK(f.data->stats().candidate_reuses == 1);
        checkDeclineReasons(f);
        CHECK(alMetalResourceAllocationStats().buffers_created == allocations);
        REQUIRE(consumer->commitAndWait(&f.error));
    }
}

TEST_CASE("Abandoned probe publication is never certified by generic completion",
          "[almetal][probe-candidate-publication]")
{
    @autoreleasepool
    {
        Fixture f; auto abandoned = f.command(); Binding old;
        REQUIRE(f.prepare(*abandoned,old) == Result::ready);
        CHECK(old.reason == Reason::none);
        const auto token = abandoned->completionToken();
        abandoned.reset();
        CHECK(token->isComplete());
        CHECK(token->status() == ALMetalCommandStatus::unknown);
        auto replacement = f.command(); Binding fresh;
        REQUIRE(f.prepare(*replacement,fresh) == Result::ready);
        CHECK(fresh.reason == Reason::none);
        CHECK(fresh.owner != old.owner); CHECK(fresh.masks != old.masks);
        CHECK(fresh.native_prefix);
        CHECK(f.data->stats().candidate_preparations == 2);
        CHECK(f.data->stats().candidate_reuses == 0);
        checkDeclineReasons(f);
        REQUIRE(replacement->commitAndWait(&f.error));
    }
}

TEST_CASE("Probe publication denial preserves generic work and completed hits need no admission",
          "[almetal][probe-candidate-publication]")
{
    @autoreleasepool
    {
        Fixture f; auto producer = f.command(); Binding original;
        REQUIRE(f.prepare(*producer,original) == Result::ready);
        REQUIRE(producer->commitAndWait(&f.error));
        unsigned admissions = 0;
        f.data->setSourcePublicationAdmission([&](const ALMetalWorldSourcePublicationWork&)
            ->std::shared_ptr<const void> { ++admissions; return {}; });
        auto consumer = f.command(); Binding hit;
        const auto allocations = alMetalResourceAllocationStats().buffers_created;
        REQUIRE(f.prepare(*consumer,hit) == Result::ready);
        CHECK(hit.reason == Reason::none);
        CHECK(hit.owner == original.owner); CHECK_FALSE(hit.native_prefix);
        CHECK(admissions == 0);
        CHECK(alMetalResourceAllocationStats().buffers_created == allocations);
        f.key(1); Binding denied;
        CHECK(f.prepare(*consumer,denied) == Result::unavailable);
        CHECK(denied.reason == Reason::admission_denied);
        CHECK_FALSE(denied.masks); CHECK_FALSE(denied.owner); CHECK_FALSE(denied.native_prefix);
        CHECK(admissions == 1); CHECK(f.error.empty());
        CHECK(alMetalResourceAllocationStats().buffers_created == allocations);
        CHECK(f.data->stats().candidate_preparations == 1);
        CHECK(f.data->stats().candidate_reuses == 1);
        CHECK(f.data->stats().candidate_failures == 0);
        checkDeclineReasons(f, {{Reason::admission_denied,1}});
        REQUIRE(consumer->commitAndWait(&f.error));
    }
}

TEST_CASE("Completed probe masks reuse exact derived inputs across current lighting and view changes",
          "[almetal][probe-candidate-publication]")
{
    @autoreleasepool
    {
        Fixture f; auto producer = f.command(); Binding original;
        REQUIRE(f.prepare(*producer,original) == Result::ready);
        auto original_readback = f.copyMasks(*producer,original);
        REQUIRE(producer->commitAndWait(&f.error));
        const auto packet = f.packet;
        // The publication API receives a caller-certified packet. Its GPU
        // output must not depend on the old view/lighting metadata retained
        // by an earlier producer. Receiver certification is tested separately.
        f.probes.ref_params[1][0] = .75f; // SH scale
        f.probes.ref_params[1][1] = .625f; // radiance scale
        f.probes.ref_params[1][2] = .5f; // fade/distance weight
        f.probes.ref_params[1][3] = 2.f; // ordered-walk depth boundary
        f.probes.ref_index[1][0] = 1; // current radiance/SH layer
        f.probes.ref_index[1][1] = 0; f.probes.ref_index[1][2] = 1;
        f.probes.ref_neighbor[0] = 2;
        for (auto& bucket : f.probes.ref_bucket) bucket[0] = 1;
        f.probes.env_matrix[0][0] = 0.f; f.probes.env_matrix[0][1] = 1.f;
        f.probes.env_matrix[1][0] = -1.f; f.probes.env_matrix[1][1] = 0.f;
        f.probes.ref_index[2][3] = -1; // a manual box remains full-view
        for (unsigned i : {0u,5u,10u,15u}) f.probes.ref_box[2][i] = 1.f;
        f.projection[0] = 2.f; f.inverse[0] = .5f;
        f.reverse_z = true;
        CHECK(std::memcmp(&packet,&f.packet,sizeof(packet)) == 0);
        unsigned admissions = 0;
        f.data->setSourcePublicationAdmission([&](const ALMetalWorldSourcePublicationWork&)
            ->std::shared_ptr<const void> { ++admissions; return {}; });
        auto consumer = f.command(); Binding reused;
        const auto allocations = alMetalResourceAllocationStats().buffers_created;
        REQUIRE(f.prepare(*consumer,reused) == Result::ready);
        CHECK(reused.reason == Reason::none);
        CHECK(reused.owner == original.owner); CHECK(reused.masks == original.masks);
        CHECK_FALSE(reused.native_prefix); CHECK(admissions == 0);
        CHECK(alMetalResourceAllocationStats().buffers_created == allocations);
        CHECK(f.data->stats().candidate_preparations == 1);
        CHECK(f.data->stats().candidate_reuses == 1);
        // A matching cache key cannot bypass current input validation.
        f.probes.ref_index[1][3] = 1; Binding rejected;
        CHECK(f.prepare(*consumer,rejected) == Result::unavailable);
        CHECK(rejected.reason == Reason::invalid_bounds);
        CHECK_FALSE(rejected.owner); CHECK_FALSE(rejected.native_prefix);
        f.probes.ref_index[1][3] = 0;
        f.probes.config[0] = 4.f;
        CHECK(f.prepare(*consumer,rejected) == Result::unavailable);
        CHECK(rejected.reason == Reason::unsupported_inputs);
        CHECK_FALSE(rejected.owner); CHECK_FALSE(rejected.native_prefix);
        f.probes.config[0] = 3.f; f.packet.config[3] = 0;
        CHECK(f.prepare(*consumer,rejected) == Result::unavailable);
        CHECK(rejected.reason == Reason::unsupported_inputs);
        CHECK_FALSE(rejected.owner); CHECK_FALSE(rejected.native_prefix);
        f.packet = packet;
        CHECK(admissions == 0);
        CHECK(alMetalResourceAllocationStats().buffers_created == allocations);
        auto reused_readback = f.copyMasks(*consumer,reused);
        REQUIRE(consumer->commitAndWait(&f.error));
        std::array<std::uint32_t,120> before{}, after{};
        REQUIRE(original_readback->read(0,before.data(),sizeof(before),&f.error));
        REQUIRE(reused_readback->read(0,after.data(),sizeof(after),&f.error));
        CHECK(after == before);
        for (unsigned tile = 0; tile < 15; ++tile)
            for (unsigned word = 0; word < 8; ++word)
                CHECK(after[tile*8+word] == (word ? 0u : (tile ? 5u : 7u)));
        CHECK(f.data->stats().candidate_failures == 0);
        checkDeclineReasons(f, {{Reason::invalid_bounds,1}, {Reason::unsupported_inputs,2}});
    }
}

TEST_CASE("Probe mask publications remain isolated by actual library identity and epoch",
          "[almetal][probe-candidate-publication]")
{
    @autoreleasepool
    {
        Fixture f; auto producer = f.command(); Binding original;
        REQUIRE(f.prepare(*producer,original) == Result::ready);
        REQUIRE(producer->commitAndWait(&f.error));
        const auto old_library = f.library;
        const auto old_epoch = f.library_epoch;
        auto old_pipeline = std::move(f.pipeline);
        SECTION("same native library with a new publication epoch")
        {
            ++f.library_epoch;
            f.pipeline = std::move(old_pipeline);
        }
        SECTION("distinct actual bundled library with the same epoch")
        {
            f.library = ALMetalShaderLibrary::loadBuiltin(*f.device,&f.error);
            INFO(f.error); REQUIRE(f.library);
            REQUIRE(f.library->nativeHandle() != old_library->nativeHandle());
            ALMetalComputePipelineDescriptor descriptor;
            descriptor.library = f.library.get();
            descriptor.function = "almetal_world_probe_candidate_tiles";
            descriptor.label = "Probe publication replacement library";
            f.pipeline = ALMetalComputePipeline::create(*f.device,descriptor,&f.error);
            INFO(f.error); REQUIRE(f.pipeline);
        }
        auto command = f.command(); Binding replacement;
        REQUIRE(f.prepare(*command,replacement) == Result::ready);
        CHECK(replacement.reason == Reason::none);
        CHECK(replacement.owner != original.owner); CHECK(replacement.masks != original.masks);
        CHECK(replacement.native_prefix);
        auto readback = f.copyMasks(*command,replacement);
        REQUIRE(command->commitAndWait(&f.error));
        std::array<std::uint32_t,120> words{};
        REQUIRE(readback->read(0,words.data(),sizeof(words),&f.error));
        for (unsigned tile = 0; tile < 15; ++tile)
            for (unsigned word = 0; word < 8; ++word)
                CHECK(words[tile*8+word] == (word ? 0u : (tile ? 5u : 7u)));
        CHECK(f.data->stats().candidate_preparations == 2);
        CHECK(f.data->stats().candidate_reuses == 0);
        // Returning to an earlier epoch/library must not resurrect an idle
        // cache entry invalidated by the coherent library switch.
        if (old_pipeline) f.pipeline = std::move(old_pipeline);
        f.library = old_library; f.library_epoch = old_epoch;
        auto returned_command = f.command(); Binding returned;
        REQUIRE(f.prepare(*returned_command,returned) == Result::ready);
        CHECK(returned.reason == Reason::none);
        CHECK(returned.owner != original.owner); CHECK(returned.owner != replacement.owner);
        CHECK(returned.native_prefix);
        CHECK(f.data->stats().candidate_preparations == 3);
        CHECK(f.data->stats().candidate_reuses == 0);
        checkDeclineReasons(f);
        REQUIRE(returned_command->commitAndWait(&f.error));
    }
}

TEST_CASE("Probe publication rechecks full borrowed input snapshots after miss admission",
          "[almetal][probe-candidate-publication]")
{
    @autoreleasepool
    {
        for (unsigned mutation = 0; mutation < 4; ++mutation)
            for (bool nested_prefix : {false,true})
            {
                CAPTURE(mutation,nested_prefix);
                Fixture f; auto command = f.command();
                auto nested_packet = f.packet; nested_packet.bounds[1] = {16,0,32,16};
                const auto nested_probes = f.probes;
                const auto nested_projection = f.projection, nested_inverse = f.inverse;
                Binding nested; Result nested_result = Result::unavailable;
                bool inside_callback = false;
                unsigned admissions = 0;
                f.data->setSourcePublicationAdmission([&](const ALMetalWorldSourcePublicationWork&)
                    ->std::shared_ptr<const void>
                {
                    ++admissions;
                    if (inside_callback) return std::make_shared<int>(1);
                    inside_callback = true;
                    if (nested_prefix)
                        nested_result = f.data->prepareProbeCandidates(*command,f.pipeline.get(),f.library,
                            f.library_epoch,nested_packet,nested_probes,nested_projection,nested_inverse,
                            false,nested,&f.error);
                    // Even a non-mask lighting field must remain guarded for
                    // this in-progress request; the persistent key is separate.
                    if (mutation == 0) f.packet.bounds[1].x_max = 15;
                    if (mutation == 1) f.probes.ref_params[1][0] = .75f;
                    if (mutation == 2) f.projection[0] = 2.f;
                    if (mutation == 3) f.inverse[0] = .5f;
                    inside_callback = false;
                    return std::make_shared<int>(2);
                });
                const auto allocations = alMetalResourceAllocationStats().buffers_created;
                const auto commits = ALMetalDevice::committedCommandBufferCount();
                Binding outer;
                CHECK(f.prepare(*command,outer) == (nested_prefix ? Result::failed : Result::unavailable));
                CHECK(outer.reason == (nested_prefix ? Reason::native_failure : Reason::inputs_changed));
                CHECK_FALSE(outer.masks); CHECK_FALSE(outer.owner);
                CHECK(outer.native_prefix == nested_prefix);
                CHECK(admissions == (nested_prefix ? 2u : 1u));
                CHECK(f.data->stats().candidate_preparations == (nested_prefix ? 1u : 0u));
                CHECK(f.data->stats().candidate_failures == (nested_prefix ? 1u : 0u));
                if (nested_prefix) checkDeclineReasons(f);
                else checkDeclineReasons(f, {{Reason::inputs_changed,1}});
                CHECK(alMetalResourceAllocationStats().buffers_created == allocations+(nested_prefix ? 2u : 0u));
                CHECK(ALMetalDevice::committedCommandBufferCount() == commits);
                CHECK_FALSE(command->isCommitted());
                if (nested_prefix)
                {
                    REQUIRE(nested_result == Result::ready);
                    CHECK(nested.reason == Reason::none);
                    REQUIRE(nested.owner); REQUIRE(nested.masks); CHECK(nested.native_prefix);
                }
                const auto token = command->completionToken();
                command.reset(); // Never execute these intentionally invalidated requests.
                CHECK(token->status() == ALMetalCommandStatus::unknown);
                nested = {}; f.data->beginFrame(2);
            }
    }
}

TEST_CASE("Reentrant probe publication makes outer denial fatal after a native prefix",
          "[almetal][probe-candidate-publication]")
{
    @autoreleasepool
    {
        Fixture f; auto command = f.command();
        auto nested_packet = f.packet;
        nested_packet.bounds[1] = {16,0,32,16}; // valid, distinct immutable key
        auto nested_probes = f.probes;
        nested_probes.ref_params[1][0] = 99.f;
        Binding nested;
        Result nested_result = Result::unavailable;
        bool inside_callback = false;
        unsigned admissions = 0;
        f.data->setSourcePublicationAdmission([&](const ALMetalWorldSourcePublicationWork&)
            ->std::shared_ptr<const void>
        {
            ++admissions;
            if (inside_callback) return std::make_shared<int>(1);
            inside_callback = true;
            nested_result = f.data->prepareProbeCandidates(*command, f.pipeline.get(), f.library,
                f.data->builtinLibraryEpoch(), nested_packet, nested_probes,
                f.projection, f.inverse, false, nested, &f.error);
            inside_callback = false;
            return {}; // Outer admission denied AFTER nested encoding on the same command.
        });
        const auto commits = ALMetalDevice::committedCommandBufferCount();
        Binding outer;
        const auto result = f.prepare(*command,outer);
        REQUIRE(nested_result == Result::ready);
        CHECK(nested.reason == Reason::none);
        REQUIRE(nested.masks); REQUIRE(nested.owner); CHECK(nested.native_prefix);
        CHECK(admissions == 2);
        CHECK(result == Result::failed);
        CHECK(outer.reason == Reason::native_failure);
        CHECK(outer.native_prefix); // Generic replay could duplicate the existing native prefix.
        CHECK_FALSE(command->isCommitted());
        CHECK(ALMetalDevice::committedCommandBufferCount() == commits);
        CHECK(f.data->stats().candidate_preparations == 1);
        CHECK(f.data->stats().candidate_failures == 1);
        checkDeclineReasons(f);
        const auto token = command->completionToken();
        command.reset(); // This negative case never executes the GPU prefix.
        CHECK(token->status() == ALMetalCommandStatus::unknown);
        nested = {};
        f.data->beginFrame(2);
    }
}

TEST_CASE("Probe publication pressure preserves an already known command prefix without failure",
          "[almetal][probe-candidate-publication]")
{
    @autoreleasepool
    {
        Fixture f; auto command = f.command(); Binding original;
        const auto commits = ALMetalDevice::committedCommandBufferCount();
        REQUIRE(f.prepare(*command,original) == Result::ready);
        REQUIRE(original.masks); REQUIRE(original.owner); CHECK(original.native_prefix);
        const auto allocations = alMetalResourceAllocationStats().buffers_created;
        unsigned admissions = 0;
        f.data->setSourcePublicationAdmission([&](const ALMetalWorldSourcePublicationWork&)
            ->std::shared_ptr<const void> { ++admissions; return {}; });
        f.key(1); // A distinct mask request after the caller's existing prefix.
        Binding denied;
        CHECK(f.prepare(*command,denied) == Result::unavailable);
        CHECK(denied.reason == Reason::admission_denied);
        CHECK(denied.native_prefix); // Preserve the prefix; ordinary same-command generic work remains valid.
        CHECK_FALSE(denied.masks); CHECK_FALSE(denied.owner);
        CHECK(admissions == 1);
        CHECK(f.data->stats().candidate_preparations == 1);
        CHECK(f.data->stats().candidate_failures == 0);
        checkDeclineReasons(f, {{Reason::admission_denied,1}});
        CHECK(alMetalResourceAllocationStats().buffers_created == allocations);
        CHECK_FALSE(command->isCommitted());
        CHECK(ALMetalDevice::committedCommandBufferCount() == commits);
        const auto token = command->completionToken();
        command.reset();
        CHECK(token->status() == ALMetalCommandStatus::unknown);
    }
}

TEST_CASE("Probe publication resident bounds include cache-evicted command and binding owners",
          "[almetal][probe-candidate-publication]")
{
    @autoreleasepool
    {
        Fixture f;
        SECTION("32 resident records remain charged through abandonment and external bindings")
        {
            auto producer = f.command();
            std::vector<Binding> held(32);
            for (unsigned i = 0; i < held.size(); ++i)
            {
                f.key(i);
                REQUIRE(f.prepare(*producer,held[i]) == Result::ready);
                REQUIRE(held[i].owner); REQUIRE(held[i].native_prefix);
                if (i) CHECK(held[i].owner != held[i-1].owner);
            }
            CHECK(f.data->stats().candidate_preparations == 32);
            const auto allocations = alMetalResourceAllocationStats().buffers_created;
            f.key(32); Binding denied;
            CHECK(f.prepare(*producer,denied) == Result::unavailable);
            CHECK(denied.reason == Reason::residency);
            CHECK(alMetalResourceAllocationStats().buffers_created == allocations);
            // The failed room request can evict every idle-cache entry, but
            // the original command and external bindings still own 32 records.
            held[0] = {};
            CHECK(f.prepare(*producer,denied) == Result::unavailable);
            CHECK(denied.reason == Reason::residency);
            checkDeclineReasons(f, {{Reason::residency,2}});
            CHECK(alMetalResourceAllocationStats().buffers_created == allocations);
            producer.reset();
            // One record now expires; the other31 remain externally retained.
            auto next = f.command(); Binding admitted;
            REQUIRE(f.prepare(*next,admitted) == Result::ready);
            CHECK(admitted.reason == Reason::none);
            CHECK(f.data->stats().candidate_preparations == 33);
            CHECK(alMetalResourceAllocationStats().buffers_created == allocations + 2);
            f.key(33);
            CHECK(f.prepare(*next,denied) == Result::unavailable);
            CHECK(denied.reason == Reason::residency);
            checkDeclineReasons(f, {{Reason::residency,3}});
            CHECK(alMetalResourceAllocationStats().buffers_created == allocations + 2);
            REQUIRE(next->commitAndWait(&f.error));
        }
        SECTION("resident bytes cannot be hidden by evicting externally held large records")
        {
            f.resize(8192,8192); // 8MiB mask per record plus packet/key bookkeeping
            auto producer = f.command(); std::array<Binding,3> held;
            for (unsigned i = 0; i < held.size(); ++i)
            {
                f.key(i); REQUIRE(f.prepare(*producer,held[i]) == Result::ready);
                REQUIRE(held[i].masks); CHECK(held[i].masks->length() == 8u*1024u*1024u);
            }
            const auto allocations = alMetalResourceAllocationStats().buffers_created;
            f.key(3); Binding denied;
            CHECK(f.prepare(*producer,denied) == Result::unavailable);
            CHECK(denied.reason == Reason::residency);
            checkDeclineReasons(f, {{Reason::residency,1}});
            CHECK(denied.native_prefix); // Earlier preparations on this same command remain intact.
            CHECK(alMetalResourceAllocationStats().buffers_created == allocations);
            CHECK(f.data->stats().candidate_preparations == 3);
            producer.reset(); // No GPU dispatch execution needed to prove resident accounting.
        }
    }
}

TEST_CASE("Managed probe preparation preserves completed target reuse and explicit native escapes",
          "[almetal][probe-candidate-publication][probe-command-owner]")
{
    @autoreleasepool
    {
        // The helper and pool are the actual production owners. Each arm starts
        // with one GPU-used, completed, uniquely owned target in the same pool.
        for (unsigned arm = 0; arm != 4; ++arm)
        {
            CAPTURE(arm);
            Fixture f(ALMetalResourcePlanMode::enabled);
            REQUIRE(f.device->resourcePlanningMode() == ALMetalResourcePlanMode::enabled);
            auto pool = ALMetalRenderTargetPool::create(*f.device, 1u << 20);
            REQUIRE(pool);
            ALMetalRenderTargetDescriptor descriptor;
            descriptor.width = descriptor.height = 8;
            descriptor.colors[0].format = ALMetalPixelFormat::rgba8_unorm;
            descriptor.label = "Probe owner exact completed target";
            const auto clear = [&](ALMetalRenderTarget& target, ALMetalCommandBuffer& command,
                                   ALMetalClearColor color)
            {
                ALMetalRenderPassConfig config;
                config.colors[0].load = ALMetalLoadAction::clear;
                config.colors[0].store = ALMetalStoreAction::store;
                config.colors[0].clear = color;
                auto pass = target.makeRenderPass(config, &f.error); REQUIRE(pass);
                auto encoder = ALMetalRenderEncoder::begin(command, *pass,
                    "Probe owner actual target clear", &f.error);
                INFO(f.error); REQUIRE(encoder); REQUIRE(encoder->end(&f.error));
            };
            auto seed = pool->acquire(descriptor, &f.error); REQUIRE(seed);
            const auto backing = seed->colorTexture(0)->nativeHandle();
            const auto identity = seed->colorTexture(0)->resourceView().identity();
            const auto generation = seed->colorTexture(0)->resourceView().generation();
            auto seed_command = f.command();
            clear(*seed, *seed_command, {1, 0, 1, 1});
            REQUIRE(seed_command->commitAndWait(&f.error));
            REQUIRE(seed_command->completionToken()->status() == ALMetalCommandStatus::completed);
            seed.reset();
            REQUIRE(pool->stats().cached_targets == 1);

            Binding completed;
            if (arm == 2)
            {
                auto producer = f.command();
                REQUIRE(f.prepare(*producer, completed) == Result::ready);
                REQUIRE(producer->commitAndWait(&f.error));
                f.data->beginFrame(2);
            }
            auto command = f.command();
            auto plan = command->resourceUsePlan(); REQUIRE(plan);
            CHECK_FALSE(plan->stats().opaque);
            CHECK(f.device->uniqueResourceStats().opaque_uncommitted_commands == 0);
            if (arm == 0 || arm == 3) f.packet.bounds[1] = f.packet.bounds[0];
            if (arm == 3) REQUIRE(command->nativeHandle()); // A real external escape stays conservative.
            const auto preparation_before = f.data->stats();
            Binding binding;
            const auto result = f.prepare(*command, binding);
            if (arm == 0 || arm == 3)
            {
                REQUIRE(result == Result::unavailable);
                CHECK(binding.reason == Reason::all_full);
                CHECK_FALSE(binding.native_prefix); CHECK_FALSE(binding.masks);
                CHECK(f.data->stats().candidate_preparations == preparation_before.candidate_preparations);
            }
            else
            {
                REQUIRE(result == Result::ready); REQUIRE(binding.masks);
                CHECK(binding.native_prefix == (arm == 1));
                CHECK(f.data->stats().candidate_preparations == preparation_before.candidate_preparations + (arm == 1));
                CHECK(f.data->stats().candidate_reuses == preparation_before.candidate_reuses + (arm == 2));
                if (arm == 2) CHECK(binding.owner == completed.owner);
            }
            CHECK(plan->stats().valid);
            CHECK(plan->stats().opaque == (arm == 3));
            CHECK(plan->stats().active_pass == 0);
            const auto before = pool->stats();
            const auto textures = alMetalResourceAllocationStats().textures_created;
            auto target = pool->acquire(descriptor, &f.error, plan);
            INFO(f.error); REQUIRE(target);
            const auto after = pool->stats();
            CHECK(after.acquisitions == before.acquisitions + 1);
            CHECK(after.reuses == before.reuses + (arm != 3));
            CHECK(after.dependency_deferrals == before.dependency_deferrals + (arm == 3));
            CHECK(alMetalResourceAllocationStats().textures_created == textures + (arm == 3));
            if (arm == 3) CHECK(target->colorTexture(0)->nativeHandle() != backing);
            else
            {
                CHECK(target->colorTexture(0)->nativeHandle() == backing);
                CHECK(target->colorTexture(0)->resourceView().identity() == identity);
                CHECK(target->colorTexture(0)->resourceView().generation() == generation + 1);
            }
            clear(*target, *command, {0, 1, 0, 1});
            // This existing raw readback bridge deliberately escapes only AFTER
            // the reuse witness. Its opaque classification remains required.
            auto masks = binding.masks ? f.copyMasks(*command, binding) : nullptr;
            if (masks) CHECK(plan->stats().opaque);
            REQUIRE(command->commitAndWait(&f.error));
            CHECK(command->completionToken()->status() == ALMetalCommandStatus::completed);
            std::array<std::uint8_t, 8 * 8 * 4> pixels{};
            REQUIRE(target->colorTexture(0)->readback(*f.device, 0, 0, {},
                pixels.data(), 8 * 4, &f.error));
            for (std::size_t offset = 0; offset < pixels.size(); offset += 4)
                CHECK((std::array<std::uint8_t, 4>{pixels[offset], pixels[offset+1], pixels[offset+2], pixels[offset+3]} ==
                    std::array<std::uint8_t, 4>{0, 255, 0, 255}));
            if (masks)
            {
                std::array<std::uint32_t, 120> words{};
                REQUIRE(masks->read(0, words.data(), sizeof(words), &f.error));
                for (unsigned tile = 0; tile != 15; ++tile)
                    for (unsigned word = 0; word != 8; ++word)
                        CHECK(words[tile*8+word] == (word ? 0u : (tile ? 5u : 7u)));
            }
        }
    }
}
