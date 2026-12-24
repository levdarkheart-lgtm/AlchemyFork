// SPDX-License-Identifier: LGPL-2.1-or-later
// Included once by almetalresource.mm. The backing owns the slot. The
// registry is weak and only exists for prompt cancellation on pressure.
namespace ALProbeMips
{
struct Copy
{
    std::unique_ptr<ALMetalTexture> texture;
    U charge = 0;
    ~Copy()
    {
        texture.reset();
        if (charge) { stats.live -= charge; ++stats.retired; }
    }
};

struct Slot
{
    std::mutex lock;
    U revision = 0;
    std::atomic<U> reason{0};
    U generation = 0;
    std::weak_ptr<Copy> pending;
    std::shared_ptr<Copy> copy;
    void invalidate(bool eviction=false)
    {
        std::lock_guard guard(lock);
        ++revision;
        if (copy || !pending.expired())
        {
            reason=ALProbeConsumers::invalidated;
            ++stats.invalidated;
            if (eviction) ++stats.evicted;
        }
        pending.reset();
        copy.reset();
    }
};

struct Registry
{
    std::mutex lock;
    std::array<std::weak_ptr<Slot>,8192> slots;
    unsigned next = 0;
};
inline Registry& registry()
{
    static Registry r;
    return r;
}
inline std::shared_ptr<Slot> admit() noexcept
{
    try
    {
        auto slot=std::make_shared<Slot>();
        auto& r=registry();
        std::lock_guard guard(r.lock);
        if (!enabled) return {};
        for (unsigned i=0;i<r.slots.size();++i)
        {
            auto& at=r.slots[r.next++ % r.slots.size()];
            if (at.expired()) { at=slot; return slot; }
        }
    }
    catch (...) {}
    ++stats.refused;
    return {};
}
void release() noexcept
{
    enabled=false;
    auto& r=registry();
    std::lock_guard guard(r.lock);
    for (auto& weak : r.slots)
    {
        if (auto slot=weak.lock()) slot->invalidate(true);
        weak.reset();
    }
}
}
