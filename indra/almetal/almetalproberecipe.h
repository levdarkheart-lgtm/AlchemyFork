// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once
#include <array>
#include <cstdint>
#include <memory>
#include <vector>

// Immutable CPU description only. No publisher, scene object, resource or
// command owner can be kept resident by this table.
namespace ALProbePreparation
{
struct Producer
{
    std::uint64_t id, revision, layout, flavor, buffer, stamp, vertices, indices;
    std::uint32_t first, count;
    bool operator==(const Producer&) const = default;
    std::size_t bucket() const noexcept
    {
        return ((id^(flavor*0x85ebca77ULL))*11400714819323198485ULL)>>50;
    }
};
template<class Batch> struct Recipe
{
    Producer from;
    Batch prototype;
    std::vector<std::weak_ptr<const void>> inputs;
    static constexpr unsigned limit=34; // vertex, index, at most 32 distinct maps
    template<class Retain>
    bool restore(const Producer& now, Retain&& retain) const
    {
        if (from!=now || inputs.size()<2 || inputs.size()>limit) return false;
        // Pin *every* original owner before any raw binding can be read.
        std::array<std::shared_ptr<const void>,limit> owners;
        for (std::size_t i=0;i<inputs.size();++i)
            if (!(owners[i]=inputs[i].lock())) return false;
        for (std::size_t i=0;i<inputs.size();++i) retain(std::move(owners[i]));
        return true;
    }
};
}
