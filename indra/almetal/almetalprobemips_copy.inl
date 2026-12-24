// SPDX-License-Identifier: LGPL-2.1-or-later
// Producer and consumer commands each retain the copy independently. No
// completion token retains the upload command after its callback.
void ALMetalTexture::prepareProbeMips(const ALMetalDevice& device, ALMetalCommandBuffer& command) noexcept
{
    using namespace ALProbeMips;
    if (!enabled || !mImpl || !mImpl->probe_slot || command.isCommitted() ||
        nativeDevice()!=command.nativeDevice() || nativeDevice()!=device.nativeHandle()) return;
    const auto& d=mDescriptor;
    const unsigned skip=guardedLevel(d.width,d.height,d.mipmap_level_count);
    if (!skip) return;
    auto& s=*mImpl->probe_slot;
    U revision;
    {
        std::lock_guard guard(s.lock);
        if (s.blocked || s.copy || !s.pending.expired()) return;
        revision=s.revision;
    }
    try
    {
        const U recommended=device.info().recommended_working_set_size;
        const U limit = budget(recommended, device.currentAllocatedSize(), headroom.load());
        if (!limit)
        { ++stats.refused; return; }
        auto lease=std::make_shared<Copy>();
        auto desc=d;
        desc.width=std::max(1u,d.width>>skip);
        desc.height=std::max(1u,d.height>>skip);
        desc.mipmap_level_count-=skip;
        desc.label="Alchemy ordinary probe mip chain";
        // Charge before allocation. Reserve the entire square upper bound
        // for non-square suffixes too, refunding only after Metal reports it.
        const U provisional=524288;
        if (!reserve(provisional,limit)) { ++stats.refused; return; }
        lease->charge=provisional;
        // These are real independent allocations. Keep them in image
        // accounting but never give the reduced destination its own slot.
        desc.image_source=false;
        auto out=ALMetalTexture::create(device,desc);
        if (!out || !out->resourceView().identity() ||
            out->resourceView().identity()==resourceView().identity())
        { ++stats.failed; return; }
        const U size=std::max<U>(out->mImpl->texture.allocatedSize,out->estimatedAllocationBytes());
        if (!size || size>provisional) { ++stats.refused; return; }
        stats.live-=provisional-size;
        lease->charge=size;
        lease->source=resourceView().identity();
        lease->generation=resourceView().generation();
        lease->revision=revision;
        lease->transition(Copy::State::pending);
        lease->texture=std::move(out);
        if (!command.retainUntilCompletion(lease)) { ++stats.failed; return; }
        // One ordered blit encoder copies all already-generated mip levels.
        TransferResourcePass pass(command,RP::Pass::blit,nullptr);
        if (!pass || !pass.use(resourceView(),RP::Access::read) ||
            !pass.use(lease->texture->resourceView(),RP::Access::write))
        { ++stats.failed; return; }
        id<MTLCommandBuffer> cb=(__bridge id<MTLCommandBuffer>)command.nativeHandleForEncoding();
        id<MTLBlitCommandEncoder> blit=[cb blitCommandEncoder];
        if (!blit) { ++stats.failed; return; }
        [blit copyFromTexture:mImpl->texture sourceSlice:0 sourceLevel:skip
                    toTexture:lease->texture->mImpl->texture destinationSlice:0 destinationLevel:0
                   sliceCount:1 levelCount:desc.mipmap_level_count];
        [blit endEncoding];
        if (!pass.end()) { ++stats.failed; return; }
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
                if (auto result=pending.lock())
                {
                    if (success && ALProbeMips::enabled && !slot->blocked)
                    {
                        result->transition(Copy::State::ready);
                        slot->copy=std::move(result);
                    }
                    else result->transition(Copy::State::retiring);
                }
                slot->pending.reset();
            }
        }];
        ++stats.created;
        std::lock_guard guard(s.lock);
        if (s.revision!=revision || !enabled || s.blocked || s.copy || !s.pending.expired())
        {
            lease->transition(Copy::State::retiring);
            return;
        }
        s.generation=resourceView().generation();
        s.pending=pending;
    }
    catch (...) { ++stats.failed; }
}

void ALMetalTexture::protectProbeSource() const noexcept
{
    if (!mImpl || !mImpl->probe_slot) return;
    auto& slot=*mImpl->probe_slot;
    if (!slot.blocked.load(std::memory_order_acquire) && !slot.blocked.exchange(true))
    {
        ++ALProbeMips::stats.protected_slots;
        slot.invalidate();
    }
}
ALMetalTexture::ProbePins::ProbePins(ALMetalCommandBuffer& owner) noexcept
{
    if (!ALProbeMips::ordinary || owner.isCommitted()) return;
    try
    {
        auto pins = std::make_shared<std::vector<std::shared_ptr<const void>>>(ALProbeMips::slotCount);
        if (!owner.retainUntilCompletion(pins)) return;
        device = owner.nativeDevice();
        owners = std::move(pins);
    }
    catch (const std::bad_alloc&) {} // No copy is used without a command pin.
}

const ALMetalTexture* ALMetalTexture::ProbePins::select(const ALMetalTexture* source) noexcept
{
    if (!source || !source->mImpl || !source->mImpl->probe_slot) return source;
    auto& slot = *source->mImpl->probe_slot;
    if (protect)
    {
        source->protectProbeSource();
        return source;
    }
    if (slot.blocked.load(std::memory_order_acquire) || source->nativeDevice() != device)
        return source;
    auto& owner = (*owners)[slot.index];
    const auto& view = source->resourceView();
    if (!owner)
    {
        std::lock_guard guard(slot.lock);
        if (!slot.copy || slot.blocked || slot.generation != view.generation()) return source;
        owner = slot.copy;
    }
    const auto& copy = *static_cast<const ALProbeMips::Copy*>(owner.get());
    if (copy.source != view.identity() || copy.generation != view.generation() ||
        copy.revision != slot.revision.load(std::memory_order_acquire)) return source;
    return copy.texture.get();
}
