// SPDX-License-Identifier: LGPL-2.1-or-later
// Included once by almetalresource.mm. The backing owns the slot. The
// registry holds no images alive during a pause or while awaiting recovery.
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
        if (state==State::ready) --stats.ready;
        if (state==State::pending) stats.pending-=charge;
        if (state==State::retiring) stats.retiring-=charge;
        state=next;
        if (state==State::ready) ++stats.ready;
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
    U generation = 0;
    std::weak_ptr<Copy> pending;
    std::shared_ptr<Copy> copy;
    // A weak link is published only on successful mip generation. Writes,
    // replacements and sensitive uses revoke it. Pressure alone preserves it.
    std::weak_ptr<ALMetalTexture> source;
    bool deferred = false;
    void defer(bool value) noexcept
    {
        if (deferred == value) return;
        deferred = value;
        if (value) ++stats.deferred;
        else --stats.deferred;
    }
    void invalidate(bool eviction=false, bool preserve_source=false)
    {
        std::lock_guard guard(lock);
        ++revision;
        if (!preserve_source) source.reset();
        defer(!blocked && !source.expired());
        if (copy || !pending.expired())
        {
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
    unsigned next = 0, cursor = 0;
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
        if (!tracking()) return {};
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
namespace
{
struct Policy
{
    Status status;
    U previous = 0, healthy_us = 0, last_attempt = 0;
    U last_seen = 0, last_use = 0;
};
Policy policy;

void evict(bool shutdown) noexcept
{
    headroom = 0;
    auto& r = registry();
    std::lock_guard guard(r.lock);
    for (auto& weak : r.slots)
    {
        if (auto slot = weak.lock()) slot->invalidate(true, !shutdown);
        if (shutdown) weak.reset();
    }
}

Reason pressure(const Memory& m) noexcept
{
    if (m.system_low || !m.free_kib || m.free_kib < m.minimum_mib * 1024) return Reason::system;
    if (m.free_kib == UINT32_MAX || !(m.target_mib > 0) || !(m.image_mib >= 0) ||
        !std::isfinite(m.target_mib - m.image_mib) || !(m.device_mib >= 0) ||
        !(m.recommended_mib > 0) || !std::isfinite(m.recommended_mib - m.device_mib))
        return Reason::unavailable;
    if (m.image_mib > m.target_mib) return Reason::image;
    if (m.device_mib > m.recommended_mib) return Reason::device;
    return Reason::none;
}
}

void configure(bool requested) noexcept
{
    // Called once, before device and worker startup.
    policy.last_seen = stats.encoders_using_copies.load();
    phase = requested ? Phase::active : Phase::off;
}

void release() noexcept
{
    if (phase.exchange(Phase::off) == Phase::off) return;
    evict(true);
    policy = {};
}

Status status() noexcept { return policy.status; }

bool update(U now, const Memory& m) noexcept
{
    const auto current = phase.load();
    if (current == Phase::off) return false;
    const auto reason = pressure(m);
    auto& p = policy;
    if (reason != Reason::none)
    {
        if (current != Phase::paused)
        {
            phase = Phase::paused;
            evict(false);
        }
        p = {};
        p.status.reason = reason;
        p.last_seen = stats.encoders_using_copies.load();
        return false;
    }

    const U elapsed = now >= p.previous ? now - p.previous : 0;
    const bool continuous = p.previous && elapsed <= 2000000 && now >= p.previous;
    p.previous = now;
    // Keep an extra margin below both the viewer's target and the allocator's
    // 75% Metal ceiling. Never count sleep or a sampling gap as healthy time.
    const bool comfortable = m.image_mib <= .90 * m.target_mib &&
        m.recommended_mib >= 8192 && m.device_mib <= .70 * m.recommended_mib &&
        m.free_kib >= (m.minimum_mib + 512) * 1024;
    if (current == Phase::paused)
    {
        if (!comfortable || stats.live.load())
        {
            p.previous = p.healthy_us = 0;
            p.status.seconds_remaining = 0;
            return false;
        }
        p.healthy_us = continuous ? p.healthy_us + elapsed : 0;
        if (p.healthy_us < stableSeconds * 1000000)
        {
            p.status.seconds_remaining = unsigned(stableSeconds - p.healthy_us / 1000000);
            return false;
        }
        p.status = {};
    }

    const U spare = U(std::min(m.target_mib - m.image_mib, 1048576.) * 1048576.);
    headroom = std::min(spare, m.free_kib * 1024);
    const U used = stats.encoders_using_copies.load(std::memory_order_relaxed);
    if (used != p.last_seen) { p.last_seen = used; p.last_use = now; }
    p.status.recently_used = p.last_use && now >= p.last_use && now - p.last_use <= 10000000;
    // A previously deferred upload can complete after the initial sweep.
    // The slot count bounds both the backlog and every scan of it.
    const bool waiting = stats.deferred.load() != 0;
    const bool pending = stats.pending.load() != 0;
    const auto next = waiting || (current == Phase::recovering && pending)
        ? Phase::recovering : Phase::active;
    if (current != next) phase = next;
    if (!waiting || !comfortable || pending) return false;
    if (p.last_attempt && now >= p.last_attempt && now - p.last_attempt < refillIntervalUs)
        return false;
    p.last_attempt = now;
    return true;
}

std::shared_ptr<ALMetalTexture> nextDeferred() noexcept
{
    auto& r = registry();
    std::lock_guard guard(r.lock);
    if (phase != Phase::recovering) return {};
    for (unsigned i = 0; i < 64; ++i)
    {
        const auto slot = r.slots[r.cursor++ % slotCount].lock();
        if (!slot) continue;
        std::lock_guard lock(slot->lock);
        if (!slot->deferred) continue;
        if (auto source = slot->source.lock())
        {
            if (!slot->blocked && slot->generation == source->resourceView().generation())
                return source;
        }
        slot->defer(false);
    }
    return {};
}
}
