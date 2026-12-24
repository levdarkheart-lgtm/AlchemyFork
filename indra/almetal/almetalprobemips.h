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

// Opt-in only. A complete unmodified suffix of the image mip chain is
// copied on the existing upload command, never on a probe capture.
namespace ALProbeMips
{
using U = std::uint64_t;
inline std::atomic<bool> enabled{false};
// Only enabled by the isolated trial. Disabled in normal builds and the clean control.
inline std::atomic<bool> guarded{false};
inline constexpr unsigned slotCount = 8192;
inline constexpr U capacity = 768ULL << 20;
struct Counters
{
    std::atomic<U> pending{}, retiring{}, slots{}, tables{}, protected_slots{}, preparation_cpu{}, metadata_cpu{};
    std::atomic<U> live{}, high{}, created{}, refused{}, retired{}, invalidated{}, evicted{};
    std::atomic<U> create_ns{}, bytes{}, qualified{}, geometry_ns{}, attempts{}, failed{};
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

constexpr unsigned firstLevel(unsigned w, unsigned h, unsigned mips) noexcept
{
    // Only the measured square POT family. Preserve both axes and every
    // remaining level, including the 1x1 endpoint. Never resample a texel.
    if (w != h || !std::has_single_bit(w) || mips != std::bit_width(w)) return 0;
    return w == 2048 ? 3 : (w == 1024 || w == 512) ? 2 : 0;
}

constexpr unsigned guardedLevel(unsigned w, unsigned h, unsigned levels) noexcept
{
    const unsigned side=std::max(w,h);
    if (side<512 || !std::has_single_bit(w) || !std::has_single_bit(h) ||
        levels!=std::bit_width(side)) return 0;
    return levels-8; // longest side 128, including rectangular mip chains
}
inline unsigned level(unsigned w, unsigned h, unsigned levels) noexcept
{
    return guarded.load(std::memory_order_relaxed) ? guardedLevel(w,h,levels) : firstLevel(w,h,levels);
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

void release() noexcept;

// Conservative upper bound on the number of local-space units spanned by
// one unit of UV. One certificate per immutable, unskinned triangle range.
// No vertex or index scan during rendering.
struct Footprint
{
    float minimum[3]{}, maximum[3]{};
    float units[3]{};
};

inline Footprint certify(const void* vertices, std::size_t length, const void* indices,
                         std::size_t index_bytes, unsigned stride, unsigned count,
                         unsigned vertex_count, std::size_t position,
                         std::array<std::size_t,3> uv) noexcept
{
    if (!vertices || !indices || (stride != 2 && stride != 4) || !count || count%3 ||
        !vertex_count || count > index_bytes/stride || position > length || vertex_count > (length-position)/16)
        return {};
    bool ok[3]{};
    Footprint f;
    for (unsigned k=0;k<3;++k)
    {
        ok[k] = (k==0 || uv[k]) && uv[k]<=length && vertex_count <= (length-uv[k])/8;
        f.minimum[k] = std::numeric_limits<float>::max();
        f.maximum[k] = -f.minimum[k];
    }
    const auto* v = static_cast<const std::byte*>(vertices);
    const auto* i = static_cast<const std::byte*>(indices);
    for (unsigned t=0;t<count;t+=3)
    {
        std::uint32_t idx[3]{};
        float p[3][3];
        for (unsigned a=0;a<3;++a)
        {
            std::memcpy(&idx[a],i+std::size_t(t+a)*stride,stride);
            if (idx[a]>=vertex_count) return {};
            std::memcpy(p[a],v+position+std::size_t(idx[a])*16,12);
            for (unsigned k=0;k<3;++k)
            {
                if (!std::isfinite(p[a][k])) return {};
                f.minimum[k]=std::min(f.minimum[k],p[a][k]);
                f.maximum[k]=std::max(f.maximum[k],p[a][k]);
            }
        }
        // Repeated indices produce no fragments.
        if (idx[0]==idx[1] || idx[0]==idx[2] || idx[1]==idx[2]) continue;
        for (unsigned plane=0;plane<3;++plane)
        {
            if (!ok[plane]) continue;
            float u[3][2];
            for (unsigned a=0;a<3;++a)
                std::memcpy(u[a],v+uv[plane]+std::size_t(idx[a])*8,8);
            const double a=double(u[1][0])-u[0][0], b=double(u[2][0])-u[0][0];
            const double c=double(u[1][1])-u[0][1], d=double(u[2][1])-u[0][1];
            const double det=a*d-b*c;
            if (!(std::abs(det)>1.e-12)) { ok[plane]=false; continue; }
            double squared=0;
            for (unsigned k=0;k<3;++k)
            {
                const double x=double(p[1][k])-p[0][k], y=double(p[2][k])-p[0][k];
                const double du=x*d-y*c, dv=y*a-x*b;
                squared+=du*du+dv*dv;
            }
            const double bound=std::sqrt(squared)/std::abs(det);
            if (!(bound>0 && bound<1.e8)) { ok[plane]=false; continue; }
            f.units[plane]=std::max(f.units[plane],float(bound));
        }
    }
    for (unsigned k=0;k<3;++k) if (!ok[k]) f.units[k]=0;
    return f;
}

inline float projection(const Footprint& f, const float* m, const float* tex,
                        unsigned width, unsigned height, float bias) noexcept
{
    if (!m || !tex || !width || !height || !(f.units[0]>0) ||
        !std::isfinite(bias) || bias < -1.f) return 0;
    // No animated texture transform. Static glTF scaling is handled per
    // role. Rotations, flips and translations preserve the derivative norm.
    if (tex[0]!=1 || tex[1]!=0 || tex[4]!=0 || tex[5]!=1 || tex[12]!=0 || tex[13]!=0) return 0;
    double near_w=m[15], xx=0, yy=0;
    for (unsigned k=0;k<3;++k)
    {
        const double w=m[k*4+3];
        near_w+=std::min(w*f.minimum[k],w*f.maximum[k]);
        // d(clip.xy/w) over the visible face, including a helper-pixel margin.
        const double x=std::abs(m[k*4])+1.05*std::abs(w);
        const double y=std::abs(m[k*4+1])+1.05*std::abs(w);
        xx+=x*x;
        yy+=y*y;
    }
    if (!(near_w>.01)) return 0;
    const double scale=.5*std::sqrt(xx*width*width+yy*height*height)/near_w;
    return float(scale*std::exp2(-std::min(0.f,bias)));
}

inline bool fits(float scale, float units, float repeat, unsigned tail,
                 bool sharp) noexcept
{
    // More than one level of margin for sharp responses, at least half a
    // level for diffuse. Bound the largest screen stretch, including the
    // narrow texture footprint of an anisotropically filtered sample.
    return scale>0 && units>0 && repeat>0 && repeat<=1024 &&
           double(scale)*units*(sharp ? 2.25 : 1.5) <= double(tail)*repeat;
}
}
