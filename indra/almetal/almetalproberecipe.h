// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once
#include <array>
#include <cstring>
#include <utility>
#include <cstdint>
#include <memory>
#include <vector>

// Immutable CPU description only. No publisher, scene object, resource or
// command owner can be kept resident by this table.
namespace ALProbePreparation
{
// Single-entry, capture-local. A failed inverse never publishes a key.
// texture_matrix, skinning, time and draw decorators are evaluated separately.
template<class Matrix> struct Transforms
{
    Matrix eye, projection, model, view, inverse, clip;
    bool valid = false, modeled = false;

    template<class Build>
    bool resolve(const Matrix& camera, const Matrix& lens, const Matrix* object,
                 Matrix& mv, Matrix& inv, Matrix& mvp, Build build)
    {
        const auto same = [](const Matrix& a, const Matrix& b) {
            return std::memcmp(a.getF32ptr(), b.getF32ptr(), 16 * sizeof(float)) == 0;
        };
        if (valid && modeled == bool(object) && same(eye, camera) &&
            same(projection, lens) && (!object || same(model, *object)))
        {
            mv = view;
            inv = inverse;
            mvp = clip;
            return true;
        }
        valid = false;
        if (!build()) return false;
        modeled = object != nullptr;
        if (object) model = *object;
        eye = camera;
        projection = lens;
        view = mv;
        inverse = inv;
        clip = mvp;
        valid = true;
        return true;
    }
};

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
