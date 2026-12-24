// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <new>
#include <string_view>

// Isolated ordinary probe trials. A cache entry describes immutable local
// positions, never visibility, a drawable, a lease, a command or a texture.
namespace ALProbePreparation
{
using N = std::uint64_t;
using U = std::uint32_t;
enum : U { filter=1, reuse=2, prefix=4, all=7, recipes=8, prepared=15 };
constexpr U options(std::string_view name) noexcept
{
    return name=="prepared" ? prepared : name=="all" ? all : name=="filter" ? filter :
        name=="reuse" ? reuse : name=="prefix" ? prefix : 0;
}
// Forward decorators may already have registered a shared shadow pack.
// Dropping its last user would leave an invalid render description.
constexpr bool mayFilter(U mask, bool rigid, U count, bool forward, bool alpha, bool glow) noexcept
{
    return (mask&filter) && rigid && count && !forward && !alpha && !glow;
}
struct Key
{
    N id, stamp, vertex, index;
    U position, vertices, first, count, stride;
    bool operator==(const Key&) const = default;
    N bucket() const noexcept
    {
        return ((stamp ^ (N(first)<<32) ^ (N(count)<<16) ^ id*31) * 11400714819323198485ull) >> 50;
    }
};
struct Box
{
    float lo[3]{}, hi[3]{};
    bool valid=false;
};
inline bool normalOrZero(float x) noexcept
{
    const auto bits=std::bit_cast<U>(x)&0x7fffffffu;
    return !bits || (bits>=0x800000u && bits<0x7f800000u);
}
inline Box measure(const Key& k, const unsigned char* v, N bytes,
                   const unsigned char* indices, N length) noexcept
{
    Box b;
    if (!v || !indices || !k.id || !k.stamp || !k.count || !k.vertices ||
        (k.stride!=2 && k.stride!=4) || N(k.position)+16ull*k.vertices>bytes ||
        (N(k.first)+k.count)*k.stride>length) return b;
    // The entire indexed range is one unit. Never rely on a caller's
    // advisory min/max indices, or interpret packed texture indices as W.
    for (U i=0;i<k.count;++i)
    {
        const auto* at=indices+(N(k.first)+i)*k.stride;
        U j;
        if (k.stride==4) std::memcpy(&j,at,4);
        else { std::uint16_t x; std::memcpy(&x,at,2); j=x; }
        if (j>=k.vertices) return {};
        float p[3];
        std::memcpy(p,v+k.position+16ull*j,sizeof(p));
        for (U a=0;a<3;++a)
        {
            if (!normalOrZero(p[a])) return {};
            if (!i) b.lo[a]=b.hi[a]=p[a];
            else { b.lo[a]=std::min(b.lo[a],p[a]); b.hi[a]=std::max(b.hi[a],p[a]); }
        }
    }
    b.valid=true;
    return b;
}
struct Entry { Key key{}; Box box; };
struct Table { Entry slots[16384][2]; };
inline std::unique_ptr<Table>& table() noexcept
{
    static thread_local std::unique_ptr<Table> storage;
    return storage;
}
inline thread_local U enabled=0;
inline thread_local void (*releaseRecipes)()=nullptr;
inline thread_local bool trial=false, allocated=false;
inline void configure(bool isolated, std::string_view name) noexcept
{
    if (releaseRecipes)
    {
        releaseRecipes();
        releaseRecipes=nullptr;
    }
    if (allocated) table().reset();
    allocated=false;
    trial=isolated;
    enabled=isolated ? options(name) : 0u;
    if (enabled&filter)
    {
        table().reset(new(std::nothrow) Table{});
        allocated=bool(table());
    }
}
struct Result { bool outside=false; double pixels=1e30; };
inline Result project(const Box& box, const float* m, U edge) noexcept
{
    if (!box.valid || !m || !edge) return {};
    // Outward error envelope for a float4 dot product even with severe
    // cancellation, subnormal flushing or fused multiply-add. The Y flip
    // preserves both side planes. Ignore Z for rejection (depth clamping).
    double lo[4], hi[4];
    for (U r=0;r<4;++r)
    {
        if (!normalOrZero(m[12+r])) return {};
        double l=m[12+r], h=l, magnitude=std::abs(l);
        for (U a=0;a<3;++a)
        {
            const float coefficient=m[4*a+r];
            if (!normalOrZero(coefficient)) return {};
            const double x=double(coefficient)*box.lo[a], y=double(coefficient)*box.hi[a];
            l+=std::min(x,y); h+=std::max(x,y);
            magnitude+=std::max(std::abs(x),std::abs(y));
        }
        if (magnitude>std::numeric_limits<float>::max()/4) return {};
        const double err=(1+magnitude)*(64*std::numeric_limits<float>::epsilon());
        lo[r]=l-err; hi[r]=h+err;
    }
    if (hi[3]<0) return {true,0};
    if (lo[3]<=0) return {};
    if (lo[0]>hi[3] || lo[1]>hi[3] || hi[0]<-hi[3] || hi[1]<-hi[3]) return {true,0};
    // Only estimate projected area away from either clip-depth boundary.
    // These bins are diagnostic. Even a subpixel in-frustum union survives.
    if (lo[2]<=-lo[3] || hi[2]>=lo[3]) return {};
    const auto span=[&](U i) {
        return std::max(0.,std::min(1.,hi[i]/(hi[i]>0 ? lo[3] : hi[3]))-
                           std::max(-1.,lo[i]/(lo[i]<0 ? lo[3] : hi[3])))*edge*.5;
    };
    return {false,span(0)*span(1)};
}
struct Stats
{
    U mask=0, edge=0, budget=300000;
    N groups=0, accepted=0, infos=0, rejected=0, indices=0, removed=0, opaque=0, outOpaque=0;
    N hits=0, builds=0, invalid=0, deferred=0, collisions=0, transformed=0, shared=0, avoided=0;
    N rigid=0, dynamic=0, rigged=0, masked=0, alpha=0, glow=0, fullbright=0, pbr=0;
    N lookups=0, warm=0, retains=0, constants=0, pipelines=0, changes=0, textures=0, buffers=0;
    N uses=0, boundConstants=0, draws=0, requested=0, qualified=0, bins[5]{};
    N probes=0, stored=0, recovered=0, stale=0, expired=0, replacements=0, leases=0;
    N directCPU=0, postCPU=0, gCPU=0, fCPU=0, queried=0, attempted=0, locks=0, weak=0;
    template<class Factory>
    const Box* bounds(const Key& key, Factory make) noexcept
    {
        if (!table() || !key.stamp || !key.id) return nullptr;
        auto& row=table()->slots[key.bucket()];
        for (auto& e:row)
            if (e.key==key) { ++hits; return &e.box; }
        if (key.count>budget) { ++deferred; return nullptr; }
        budget-=key.count;
        ++builds;
        if (row[1].key.id) ++collisions;
        row[1]=row[0];
        row[0]={key,make()};
        return &row[0].box;
    }
    bool reject(const Box& b, const float* m, U count, bool front) noexcept
    {
        if (!b.valid) { ++invalid; return false; }
        ++qualified;
        const auto r=project(b,m,edge);
        if (!r.outside)
        {
            for (U i=0;i<5;++i) bins[i]+=r.pixels<=.25*(1u<<i);
            return false;
        }
        ++rejected;
        outOpaque+=front;
        removed+=count;
        return true;
    }
};
inline thread_local Stats* current=nullptr;
struct Face
{
    Stats* previous=current;
    Stats stats;
    Face(bool ordinary, U edge) noexcept
    {
        stats.mask=enabled;
        stats.edge=edge;
        current=ordinary && trial ? &stats : nullptr;
    }
    ~Face() { current=previous; }
    Face(const Face&)=delete;
};
inline U slots(U count, U maximum, U maps) noexcept
{
    if (current && (current->mask&prefix) && count && count<=maximum)
    {
        current->avoided+=maps*(maximum-count);
        return count;
    }
    return maximum;
}
}
