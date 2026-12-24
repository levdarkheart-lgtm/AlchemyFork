// SPDX-License-Identifier: LGPL-2.1-or-later
// Producer and consumer commands each retain the copy independently. No
// completion token retains the upload command after its callback.
void ALMetalTexture::prepareProbeMips(const ALMetalDevice& device, ALMetalCommandBuffer& command) noexcept
{
    using namespace ALProbeMips;
    if (!enabled || !mImpl || !mImpl->probe_slot || command.isCommitted() ||
        nativeDevice()!=command.nativeDevice() || nativeDevice()!=device.nativeHandle()) return;
    const auto& d=mDescriptor;
    const unsigned skip=firstLevel(d.width,d.height,d.mipmap_level_count);
    if (!skip) return;
    const auto start=D::machTimeNs();
    ++stats.attempts;
    struct Timer
    {
        U begin;
        ~Timer() { stats.create_ns+=D::machTimeNs()-begin; }
    } timer{start};
    auto& s=*mImpl->probe_slot;
    U revision;
    {
        std::lock_guard guard(s.lock);
        if (s.copy || !s.pending.expired()) return;
        revision=s.revision;
    }
    try
    {
        const U recommended=device.info().recommended_working_set_size;
        const U budget=std::min<U>(capacity,recommended/48);
        if (!budget || device.currentAllocatedSize()>recommended*9/10)
        { s.reason=ALProbeConsumers::budget; ++stats.refused; return; }
        auto lease=std::make_shared<Copy>();
        auto desc=d;
        desc.width>>=skip;
        desc.height>>=skip;
        desc.mipmap_level_count-=skip;
        desc.label="Alchemy ordinary probe mip chain";
        const U provisional=desc.width==256 ? 524288 : 131072;
        if (!reserve(provisional,budget)) { s.reason=ALProbeConsumers::budget; ++stats.refused; return; }
        lease->charge=provisional;
        // These are real independent allocations. Keep them in image
        // accounting but never give the reduced destination its own slot.
        desc.image_source=false;
        auto out=ALMetalTexture::create(device,desc);
        if (!out || !out->resourceView().identity() ||
            out->resourceView().identity()==resourceView().identity())
        { ++stats.failed; return; }
        const U size=std::max<U>(out->mImpl->texture.allocatedSize,out->estimatedAllocationBytes());
        if (!size || size>provisional) { s.reason=ALProbeConsumers::budget; ++stats.refused; return; }
        stats.live-=provisional-size;
        lease->charge=size;
        out->mImpl->resource_view.markImageSource(nativeDevice());
        out->mDescriptor.image_source=true;
        lease->texture=std::move(out);
        if (!command.retainUntilCompletion(lease)) { ++stats.failed; return; }
        // One ordered blit encoder copies all already-generated mip levels.
        TransferResourcePass pass(command,RP::Pass::blit,nullptr);
        if (!pass || !pass.use(resourceView(),RP::Access::read) ||
            !pass.use(lease->texture->resourceView(),RP::Access::write))
        { ++stats.failed; return; }
        id<MTLCommandBuffer> cb=(__bridge id<MTLCommandBuffer>)command.nativeHandleForEncoding();
        pass.beginEncoder();
        id<MTLBlitCommandEncoder> blit=[cb blitCommandEncoder];
        if (!blit) { ++stats.failed; return; }
        [blit copyFromTexture:mImpl->texture sourceSlice:0 sourceLevel:skip
                    toTexture:lease->texture->mImpl->texture destinationSlice:0 destinationLevel:0
                   sliceCount:1 levelCount:desc.mipmap_level_count];
        [blit endEncoding];
        pass.endEncoder();
        // A validation layer may keep completion blocks even for commands
        // never submitted. Only the producer's owner list pins the pending
        // copy. Abandonment drops it without waiting for a callback.
        const std::weak_ptr<Copy> pending=lease;
        const std::weak_ptr<Slot> target=mImpl->probe_slot;
        [cb addCompletedHandler:^(id<MTLCommandBuffer> finished) {
            const bool success=finished.status==MTLCommandBufferStatusCompleted;
            if (!success) ++ALProbeMips::stats.failed;
            if (const auto slot=target.lock())
            {
                std::lock_guard guard(slot->lock);
                if (slot->revision!=revision || slot->pending.owner_before(pending) ||
                    pending.owner_before(slot->pending)) return;
                if (success && ALProbeMips::enabled) slot->copy=pending.lock();
                slot->pending.reset();
            }
        }];
        ++stats.created;
        stats.bytes+=size;
        std::lock_guard guard(s.lock);
        if (s.revision!=revision || !enabled || s.copy || !s.pending.expired()) return;
        s.generation=resourceView().generation();
        s.pending=pending;
    }
    catch (...) { ++stats.failed; }
}

const ALMetalTexture* ALMetalTexture::probeMips(ProbePins& pins, std::uint64_t* reason) const noexcept
{
    namespace FC=ALProbeConsumers;
    if (reason) *reason=mImpl && mImpl->slot_refused ? FC::capacity : FC::no_slot;
    if (!mImpl || !mImpl->probe_slot || !ALProbeMips::enabled || pins.command.isCommitted() ||
        nativeDevice()!=pins.command.nativeDevice()) return nullptr;
    auto& s=*mImpl->probe_slot;
    std::lock_guard guard(s.lock);
    if (reason)
    {
        *reason=FC::unavailable;
        if (!s.pending.expired()) *reason|=FC::pending;
        else if (!s.copy) *reason|=s.reason.load();
        else if (s.generation!=resourceView().generation()) *reason|=FC::mismatch;
    }
    if (!s.copy || s.generation!=resourceView().generation()) return nullptr;
    // A single retained list avoids a quadratic walk of all earlier owners.
    try
    {
        if (!pins.owners)
        {
            auto list=std::make_shared<std::vector<std::shared_ptr<const void>>>();
            if (!pins.command.retainUntilCompletion(list)) return nullptr;
            pins.owners=std::move(list);
        }
        pins.owners->push_back(s.copy);
    }
    catch (...) { return nullptr; }
    if (reason) *reason=0;
    return s.copy->texture.get();
}
