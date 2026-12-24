// SPDX-License-Identifier: LGPL-2.1-or-later
// Included once by almetalresource.mm. The backing owns the slot. The
// registry is weak and only exists for prompt cancellation on pressure.
namespace ALProbeMips
{
struct Copy
{
    std::unique_ptr<ALMetalTexture> texture;
    U charge = 0, source = 0, generation = 0, revision = 0;
    enum class State { creating, pending, ready, retiring };
    State state=State::creating;
    // Serialize transitions through the source slot. Unpublished copies
    // are owned by the producer. Published consumers only read identity.
    void transition(State next) noexcept
    {
        if (state==State::pending) stats.pending-=charge;
        if (state==State::retiring) stats.retiring-=charge;
        state=next;
        if (state==State::pending) stats.pending+=charge;
        if (state==State::retiring) stats.retiring+=charge;
    }
    ~Copy()
    {
        texture.reset();
        transition(State::creating);
        if (charge) { stats.live -= charge; ++stats.retired; }
    }
};

struct Slot
{
    std::mutex lock;
    unsigned index=0;
    std::atomic<U> revision{0};
    std::atomic<bool> blocked{false};
    Slot() { ++stats.slots; }
    ~Slot() { invalidate(); --stats.slots; }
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
        if (auto work=pending.lock()) work->transition(Copy::State::retiring);
        if (copy) copy->transition(Copy::State::retiring);
        pending.reset();
        copy.reset();
    }
};

struct Registry
{
    std::mutex lock;
    std::array<std::weak_ptr<Slot>,slotCount> slots;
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
            slot->index=r.next++ % slotCount;
            auto& at=r.slots[slot->index];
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
    guarded=false;
    auto& r=registry();
    std::lock_guard guard(r.lock);
    for (auto& weak : r.slots)
    {
        if (auto slot=weak.lock()) slot->invalidate(true);
        weak.reset();
    }
}
}
