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
        if (s.copy) return;
        revision=s.revision;
    }
    try
    {
        const U recommended=device.info().recommended_working_set_size;
        const U budget=std::min<U>(capacity,recommended/48);
        if (!budget || device.currentAllocatedSize()>recommended*9/10)
        { ++stats.refused; return; }
        auto lease=std::make_shared<Copy>();
        auto desc=d;
        desc.width>>=skip;
        desc.height>>=skip;
        desc.mipmap_level_count-=skip;
        desc.label="Alchemy ordinary probe mip chain";
        const U provisional=desc.width==256 ? 524288 : 131072;
        if (!reserve(provisional,budget)) { ++stats.refused; return; }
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
        [cb addCompletedHandler:^(id<MTLCommandBuffer> finished) {
            if (finished.status==MTLCommandBufferStatusCompleted)
                lease->ready.store(true,std::memory_order_release);
            else ++ALProbeMips::stats.failed;
        }];
        ++stats.created;
        stats.bytes+=size;
        std::lock_guard guard(s.lock);
        if (s.revision!=revision || !enabled || s.copy) return;
        s.generation=resourceView().generation();
        s.copy=std::move(lease);
    }
    catch (...) { ++stats.failed; }
}

const ALMetalTexture* ALMetalTexture::probeMips(ProbePins& pins) const noexcept
{
    if (!mImpl || !mImpl->probe_slot || !ALProbeMips::enabled || pins.command.isCommitted() ||
        nativeDevice()!=pins.command.nativeDevice()) return nullptr;
    auto& s=*mImpl->probe_slot;
    std::lock_guard guard(s.lock);
    if (!s.copy || s.generation!=resourceView().generation() ||
        !s.copy->ready.load(std::memory_order_acquire)) return nullptr;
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
    return s.copy->texture.get();
}
