// SPDX-License-Identifier: LGPL-2.1-or-later
// Host stress for the real registry, budget, cancellation and ownership.
// No Objective-C or GPU dependencies. The release fixture covers Metal.
#include "../almetalprobemips.h"
#include "../almetalprobeconsumers.h"
#include <cassert>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>
class ALMetalTexture {};
#include "../almetalprobemips_native.inl"

int main()
{
    using namespace ALProbeMips;
    constexpr U size=96*1024, budget=4*size;
    enabled=true;
    guarded=true;
    auto cancelled=admit();
    assert(cancelled);
    auto owner=std::make_shared<Copy>();
    assert(reserve(size,budget));
    owner->charge=size;
    owner->transition(Copy::State::pending);
    cancelled->pending=owner;
    const auto revision=cancelled->revision.load();
    cancelled->invalidate();
    assert(cancelled->pending.expired() && cancelled->revision!=revision);
    assert(stats.pending==0 && stats.retiring==size && stats.live==size);
    owner.reset();
    assert(stats.live==0 && stats.retiring==0);
    {
        std::vector<std::shared_ptr<Slot>> held;
        for (unsigned i=1;i<slotCount;++i) held.push_back(admit());
        assert(!admit());
        held.pop_back();
        assert(admit());
    }
    cancelled.reset();
    std::atomic<unsigned> ready{};
    std::vector<std::thread> writers;
    for (unsigned i=0;i<8;++i)
        writers.emplace_back([&]{
            ++ready;
            while (ready!=8) std::this_thread::yield();
            for (unsigned j=0;j<8000;++j)
            {
                auto s=admit();
                if (!s || !reserve(size,budget)) continue;
                auto lease=std::make_shared<Copy>();
                lease->charge=size;
                lease->transition(Copy::State::pending);
                assert(stats.live<=budget);
                {
                    std::lock_guard guard(s->lock);
                    if (enabled)
                    {
                        s->copy=lease;
                        lease->transition(Copy::State::ready);
                    }
                }
                if (j%3==0) s->invalidate();
                assert(stats.live<=budget);
            }
        });
    while (stats.retired<500) std::this_thread::yield();
    // Pressure and shutdown use the same path. A late creator must
    // see disabled state before publishing any more readers.
    release();
    for (auto& t:writers) t.join();
    assert(!enabled && !guarded && !admit());
    assert(!stats.live && !stats.pending && !stats.retiring && !stats.slots);
    assert(stats.high<=budget);
}
