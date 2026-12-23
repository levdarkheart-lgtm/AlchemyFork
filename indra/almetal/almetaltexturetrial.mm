// SPDX-License-Identifier: LGPL-2.1-or-later
#include "almetaltexturetrial.h"
#include "almetaltexturestudy.h"
#include "almetaldevice.h"
#include "almetalresidencycensus.h"
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include <dispatch/dispatch.h>
#include <sys/sysctl.h>

namespace ALTextureTrial
{
namespace RP = ALMetalResourcePlanning;
namespace P = RP::TexturePolicy;
namespace RC = ALResidencyCensus;
namespace
{
dispatch_queue_t serial()
{
    static dispatch_queue_t q = dispatch_queue_create("org.alchemy.texture-trial", DISPATCH_QUEUE_SERIAL);
    return q;
}
struct Clock
{
    P::N start = RC::now(), thread = RC::cpu();
};
struct Run
{
    id<MTLDevice> device = nil;
    std::shared_ptr<RP::Plan> plan;
    std::shared_ptr<RP::TextureStudy> study;
    std::FILE* events = nullptr;
    std::FILE* candidates = nullptr;
    std::atomic<Stage> stage{Stage::learning};
    std::atomic<P::N> requests{}, attached{}, retained{}, bytes{};
    std::atomic<bool> closing{};
    std::weak_ptr<RP::TextureSet> set;
    P::N setBytes = 0;
    bool pending = false;
    ~Run()
    {
        if (events) std::fclose(events);
        if (candidates) std::fclose(candidates);
    }
    void event(const char* name, Clock t) const noexcept
    {
        if (!events) return;
        using U = unsigned long long;
        std::fprintf(events,"%s,%llu,%llu,%llu,%u,%u,%u,%u,%llu,%u,%llu,%llu,%llu,%u,%zu\n",name,
            U(t.start),U(RC::now()-t.start),U(RC::cpu()-t.thread),study->epoch,study->eligible,
            study->ranked,study->selection.count,U(study->selection.bytes),study->rejected,U(setBytes),
            U(requests.load()),U(attached.load()),study->failure.load(),sizeof(RP::TextureStudy));
        std::fflush(events);
    }
    // Only the serial queue releases the native owners. The immutable set
    // calls back here after the last reader, including abandoned commands.
    void finish() noexcept
    {
        if (pending || stage == Stage::off) return;
        if (!closing) { stage = Stage::retained; return; }
        Clock clock;
        for (auto& lease : study->leases) lease = {};
        retained = 0;
        bytes = 0;
        event("release",clock);
        stage = Stage::off;
    }
};
std::shared_ptr<Run> current; // access only from the viewer main owner

struct NativeSet final : RP::TextureSet
{
    std::shared_ptr<Run> run;
    id<MTLResidencySet> native = nil;
    bool requested = false;
    bool attach(void* command) noexcept override
    {
        id<MTLCommandBuffer> cb = (__bridge id<MTLCommandBuffer>)command;
        if (run->closing || run->study->failure.load()) return false;
        if (!requested || !cb || cb.device != run->device || ![cb respondsToSelector:@selector(useResidencySet:)])
        {
            run->study->invalidate(P::attachment);
            return false;
        }
        [cb useResidencySet:native];
        ++run->attached;
        return true;
    }
    ~NativeSet() override
    {
        auto owner = run;
        auto set = native;
        const bool end = requested;
        dispatch_async(serial(), ^{
            @autoreleasepool
            {
                Clock clock;
                if (end) [set endResidency];
                owner->event(end ? "end" : "discard",clock);
                owner->pending = false;
                owner->finish();
            }
        });
    }
};
void setup(const std::shared_ptr<Run>& owner) noexcept
{
    auto& run = *owner;
    auto& study = *run.study;
    if (run.closing || study.failure.load()) return;
    if (![run.device supportsFamily:MTLGPUFamilyApple6] ||
        ![run.device respondsToSelector:@selector(newResidencySetWithDescriptor:error:)])
    { study.invalidate(P::unsupported); return; }
    const auto guidance = run.device.recommendedMaxWorkingSetSize;
    if (guidance < P::budget || run.device.currentAllocatedSize > guidance-P::budget)
    { study.invalidate(P::memory); return; }
    std::shared_ptr<NativeSet> set;
    try { set = std::make_shared<NativeSet>(); }
    catch (...) { study.invalidate(P::setup); return; }
    run.pending = true;
    set->run = owner;
    Clock clock;
    auto* descriptor = [MTLResidencySetDescriptor new];
    descriptor.initialCapacity = study.selection.count;
    descriptor.label = @"Alchemy fixed probe images";
    NSError* error = nil;
    set->native = [run.device newResidencySetWithDescriptor:descriptor error:&error];
    run.event("create",clock);
    if (!set->native || error) { study.invalidate(P::setup); return; }
    __unsafe_unretained id<MTLAllocation> resources[P::members];
    for (unsigned i=0; i<study.selection.count; ++i)
    {
        __unsafe_unretained id<MTLTexture> tex = (__bridge id<MTLTexture>)study.leases[i].native;
        if (!tex || tex.device != run.device || tex.heap || tex.parentTexture || tex.buffer ||
            tex.usage != MTLTextureUsageShaderRead || tex.storageMode != MTLStorageModePrivate)
        { study.invalidate(P::device); return; }
        resources[i] = tex;
    }
    if (run.closing || study.failure.load()) return;
    clock = {};
    [set->native addAllocations:resources count:study.selection.count];
    run.event("add",clock);
    clock = {};
    [set->native commit];
    run.event("commit",clock);
    run.setBytes = set->native.allocatedSize;
    if (set->native.allocationCount != study.selection.count) { study.invalidate(P::setup); return; }
    if (run.closing || study.failure.load()) return;
    clock = {};
    [set->native requestResidency];
    set->requested = true;
    ++run.requests;
    run.event("request",clock);
    if (run.closing || !study.publish(*run.plan,set))
    { study.invalidate(P::cancelled); return; }
    run.set = set;
    run.stage = Stage::resident;
}
}
bool start(const ALMetalDevice& gpu, std::FILE* candidates, std::FILE* events) noexcept
{
    if (!candidates || !events || (current && current->stage != Stage::off))
    {
        if (candidates) std::fclose(candidates);
        if (events) std::fclose(events);
        return false;
    }
    std::shared_ptr<Run> run;
    try { run = std::make_shared<Run>(); }
    catch (...) { std::fclose(candidates); std::fclose(events); return false; }
    run->events = events;
    run->candidates = candidates;
    run->plan = gpu.resourcePlan();
    run->device = (__bridge id<MTLDevice>)gpu.nativeHandle();
    if (!run->plan || gpu.resourcePlanningMode() != ALMetalResourcePlanMode::enabled || !run->device) return false;
    try { run->study = std::make_shared<RP::TextureStudy>(gpu.nativeHandle()); }
    catch (...) { return false; }
    if (!run->study->start(*run->plan,run->study)) return false;
    std::fprintf(events,"event,start_ns,wall_ns,cpu_ns,epoch,eligible,candidates,selected,bytes,rejected,set_bytes,requests,attached,failure,metadata_bytes\n");
    current = run;
    tracking.store(true);
    return true;
}
void select(bool retain) noexcept
{
    auto run = current;
    if (!run || run->stage != Stage::learning) return;
    run->study->freeze(*run->plan);
    run->stage = Stage::selecting;
    dispatch_async(serial(), ^{
        @autoreleasepool
        {
            Clock clock;
            run->study->select(*run->plan,retain,run->candidates);
            std::fflush(run->candidates);
            run->event("selection",clock);
            if (retain)
            {
                run->retained = run->study->selection.count;
                run->bytes = run->study->selection.bytes;
            }
            if (!run->closing) run->stage = Stage::retained;
        }
    });
}
void prepare() noexcept
{
    auto run = current;
    if (!run || run->stage != Stage::retained || !run->retained || run->requests) return;
    run->stage = Stage::preparing;
    dispatch_async(serial(), ^{ @autoreleasepool { setup(run); } });
}
void drain() noexcept
{
    auto run = current;
    if (!run || run->stage != Stage::resident) return;
    run->stage = Stage::draining;
    run->study->stop(*run->plan,false);
}
void release(unsigned reason) noexcept
{
    auto run = current;
    if (!run || run->stage == Stage::off || run->closing.exchange(true)) return;
    if (reason) run->study->invalidate(reason);
    run->stage = Stage::releasing;
    tracking.store(false);
    run->study->stop(*run->plan,true);
    dispatch_async(serial(), ^{ @autoreleasepool { run->finish(); } });
}
Status status() noexcept
{
    auto run = current;
    if (!run) return {};
    auto stage = run->stage.load();
    auto generation = stage == Stage::resident || stage == Stage::draining ? run->set.lock() : nullptr;
    return {stage,run->study->failure.load(),run->study->epoch,
        generation ? generation->readers.load() : 0u,run->retained,run->bytes,run->requests,run->attached};
}
bool pressure() noexcept
{
    int level = 0;
    std::size_t size = sizeof(level);
    return sysctlbyname("kern.memorystatus_vm_pressure_level",&level,&size,nullptr,0) || level != 1;
}
unsigned thermal() noexcept { return unsigned([NSProcessInfo processInfo].thermalState); }
}
