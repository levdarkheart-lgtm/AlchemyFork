// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once
#include "../almetal/almetalprobemips.h"
#include <memory>
#include <new>

// One render owner. Entries retain no scene objects or buffer pointers.
// LLVertexBuffer::getContentStamp is process-unique across allocations
// and mutations. Only the exact published, current CPU stores are eligible.
namespace ALProbeFootprints
{
using ALProbeMips::U;
using ALProbeMips::Footprint;
struct Key
{
    U stamp, vertex_bytes, index_bytes, index_offset, count, stride, vertices;
    U position, uv0, uv1, uv2;
    bool operator==(const Key&) const = default;
    unsigned bucket() const noexcept
    {
        U x=stamp ^ (index_offset*0xd6e8feb86659fd93ULL) ^ (count<<21);
        x=(x^(x>>30))*0xbf58476d1ce4e5b9ULL;
        x=(x^(x>>27))*0x94d049bb133111ebULL;
        return unsigned((x^(x>>31))&4095);
    }
};
struct Counters
{
    U hits{}, misses{}, bypass{}, replaced{}, scan_ns{}, disallowed{}, invalid_hits{};
};
inline thread_local Counters stats;
struct Cache
{
    struct Entry { Key key{}; Footprint value{}; };
    struct Bucket { Entry entries[3]; unsigned next{}; };
    Bucket table[4096]{};
    U last_frame=0, spent=0;

    template<class Clock, class Scan>
    Footprint lookup(const Key& key,U frame,Clock now,Scan scan) noexcept
    {
        if (!key.stamp) { ++stats.disallowed; return {}; }
        auto& b=table[key.bucket()];
        for (const auto& e:b.entries)
        {
            if (e.key==key)
            {
                ++stats.hits;
                if (!e.value.units[0]) ++stats.invalid_hits;
                return e.value;
            }
        }
        ++stats.misses;
        if (last_frame!=frame) { last_frame=frame; spent=0; }
        // Never start another scan after this frame's allowance. A single
        // admitted range is indivisible, so also cap its triangle count.
        if (spent>=300000 || key.count>24576) { ++stats.bypass; return {}; }
        const U before=now();
        const auto bound=scan();
        const U elapsed=now()-before;
        spent+=elapsed;
        stats.scan_ns+=elapsed;
        auto& e=b.entries[b.next++ % 3];
        if (e.key.stamp) ++stats.replaced;
        e={key,bound};
        return bound;
    }
};
static_assert(sizeof(Cache)<=(2U<<20));
inline Cache* get() noexcept
{
    static thread_local std::unique_ptr<Cache> table(new(std::nothrow) Cache);
    return table.get();
}
}
