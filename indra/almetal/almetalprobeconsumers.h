// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once
#include "almetalresidencycensus.h"
#include <bit>

// Feasibility only. Keep the legacy residency census off. Reuse its bounded
// numeric writer, with an independent one-shot stream and no scene pointers.
namespace ALProbeConsumers
{
namespace RC = ALResidencyCensus;
using N = RC::N;
inline std::atomic<RC::Stream*> writer{nullptr};
inline bool open(std::FILE* file) noexcept
{
    if (!file) return false;
    auto* out = new (std::nothrow) RC::Stream;
    if (out)
    {
        try
        {
            std::thread([out,file] { out->drain(file); }).detach();
            writer.store(out);
            return true;
        }
        catch (...) { delete out; }
    }
    std::fclose(file);
    return false;
}
inline void close() noexcept
{
    if (auto* p=writer.exchange(nullptr)) p->closing.store(true);
}
inline auto* active() noexcept
{
    auto* p=writer.load(std::memory_order_acquire);
    if (p && p->reserved.load(std::memory_order_relaxed)>=(N(1)<<27))
    {
        p->dropped.fetch_add(1);
        return static_cast<RC::Stream*>(nullptr);
    }
    return p;
}
inline void emit(RC::Row row) noexcept
{
    RC::Packet packet(1,active());
    if (packet) packet[0]=row;
}
enum Flag : N
{
    forward=1, alpha=2, mask=4, glow=8, emissive=16, rigged=32, avatar=64,
    animated=128, terrain=256, bump=512, impostor=1024, legacy=2048, pbr=4096,
    footprint_unknown=8192, projection=16384, repeat=32768, too_large=65536,
    other=131072, eligible=262144, pending=524288, unavailable=1048576,
    mismatch=2097152, budget=4194304, fullbright=8388608, invalidated=16777216,
    no_slot=33554432, coordinates=67108864, capacity=134217728
};
struct Draw
{
    N command=0, index=0, flags=0, publication=0;
};
inline thread_local Draw draw;
template<class Batch>
inline void identify(N command, N index, const Batch& b, bool isForward, bool skin) noexcept
{
    const auto flag=[](bool on, Flag f)->N { return on ? N(f) : 0; };
    draw={command,index,
        flag(isForward,forward)|flag(b.pre_water_alpha||b.post_water_alpha||b.avatar_alpha,alpha)|
        flag(b.alpha_mask,mask)|flag(b.post_water_glow||b.legacy_glow||b.pbr_glow,glow)|
        flag(skin,rigged)|flag(b.avatar_rigid||b.avatar_skinning||b.avatar_cloth||b.avatar_alpha,avatar)|
        flag(b.temporal_animated_alpha_filtering,animated)|flag(b.terrain,terrain)|
        flag(b.impostor,impostor)|flag(b.pbr_slot_count,pbr)|flag(b.material_slot_count,legacy)|
        flag(b.pre_water_fullbright,fullbright),b.temporal_instance_id};
    emit({10,command,index,draw.flags,b.temporal_instance_id,b.temporal_generation,
          b.temporal_material_revision,b.index_count});
}
constexpr unsigned levels(unsigned w,unsigned h,unsigned count,unsigned cap) noexcept
{
    const auto side=std::max(w,h);
    if (!w || !h || !cap || side<=cap || count!=std::bit_width(side)) return 0;
    unsigned level=0;
    while ((side>>level)>cap) ++level;
    return level<count ? level : 0;
}
}
