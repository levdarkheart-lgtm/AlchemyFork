// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>

class ALMetalTexture;

// Opt-in only. A complete unmodified suffix of the image mip chain is
// copied on upload or paced texture maintenance, never on a probe capture.
namespace ALProbeMips
{
using U = std::uint64_t;
enum class Phase { off, active, paused, recovering };
inline std::atomic<Phase> phase{Phase::off};
inline bool tracking() noexcept { return phase.load() != Phase::off; }
inline bool enabled() noexcept
{
    const auto p = phase.load();
    return p == Phase::active || p == Phase::recovering;
}
inline constexpr U copyReservation = 524288;
inline constexpr unsigned slotCount = 8192;
// Do not compete for the last quarter of the recommended device budget.
// Reservation includes pending and retiring allocations. The viewer publishes
// its remaining texture headroom independently of the Metal heap measurement.
inline std::atomic<U> headroom{0};
constexpr U budget(U recommended, U allocated, U spare) noexcept
{
    const U ceiling = recommended - recommended / 4;
    if (recommended < (8ULL << 30) || allocated >= ceiling) return 0;
    return std::min({U(768) << 20, recommended / 64, (ceiling - allocated) / 4, spare / 8});
}
inline thread_local bool ordinary = false;
struct Scope
{
    const bool previous = ordinary;
    // Keep material discovery active across a pause, even though no
    // reduced textures may be allocated or bound until recovery.
    explicit Scope(bool eligible) { ordinary = eligible && tracking(); }
    ~Scope() { ordinary = previous; }
    Scope(const Scope&) = delete;
};
struct Counters
{
    std::atomic<U> ready{}, deferred{}, encoders_using_copies{};
    std::atomic<U> pending{}, retiring{}, slots{}, tables{}, protected_slots{};
    std::atomic<U> live{}, high{}, created{}, refused{}, retired{}, invalidated{}, evicted{}, failed{};
};
inline Counters stats;

inline bool reserve(U bytes, U budget) noexcept
{
    auto prior = stats.live.load();
    if (!bytes || bytes > budget) return false;
    do
    {
        if (prior > budget - bytes) return false;
    } while (!stats.live.compare_exchange_weak(prior, prior + bytes));
    auto high = stats.high.load();
    while (high < prior + bytes && !stats.high.compare_exchange_weak(high, prior + bytes)) {}
    return true;
}

constexpr unsigned guardedLevel(unsigned w, unsigned h, unsigned levels) noexcept
{
    const unsigned side=std::max(w,h);
    if (side<512 || !std::has_single_bit(w) || !std::has_single_bit(h) ||
        levels!=std::bit_width(side)) return 0;
    return levels-9; // longest side 256, including rectangular mip chains
}
// Any sensitive slot conservatively protects the whole batch. No vertex or
// index inspection. Use const authored or sealed material data in both stages.
template<class Batch>
inline bool sensitive(const Batch& b) noexcept
{
    if (b.alpha_mask || b.material_alpha_mode || b.temporal_animated_alpha_filtering ||
        b.pre_water_alpha || b.post_water_alpha || b.avatar_alpha || b.post_water_glow ||
        b.legacy_glow || b.pbr_glow || b.pre_water_fullbright || b.avatar_skinning ||
        b.avatar_cloth || b.avatar_rigid || b.impostor || b.terrain || b.normal_texture ||
        b.material_slot_count>Batch::max_material_slots || b.pbr_slot_count>Batch::max_material_slots)
        return true;
    for (unsigned i=0;i<b.material_slot_count;++i)
        if (b.materialSlots()[i].fullbright>0) return true;
    for (unsigned i=0;i<b.pbr_slot_count;++i)
    {
        const auto& m=b.pbrSlots()[i];
        if (m.alpha_cutoff>=0 || m.emissive_color[0]>0 || m.emissive_color[1]>0 || m.emissive_color[2]>0)
            return true;
    }
    return false;
}

// Only the viewer main thread advances the policy and reads the status.
// Upload workers and Metal callbacks observe phase and headroom atomically.
enum class Reason { none, system, image, device, unavailable };
struct Memory
{
    double image_mib, target_mib, device_mib, recommended_mib;
    U free_kib, minimum_mib;
    bool system_low;
};
struct Status
{
    Reason reason = Reason::none;
    unsigned seconds_remaining = 0;
    bool recently_used = false;
};
inline constexpr U stableSeconds = 30;
inline constexpr U refillIntervalUs = 50000;
void configure(bool requested) noexcept;
Status status() noexcept;
// Returns true only for a paced attempt to restore one eligible image.
bool update(U now_us, const Memory& sample) noexcept;
std::shared_ptr<ALMetalTexture> nextDeferred() noexcept;
void release() noexcept;
}
