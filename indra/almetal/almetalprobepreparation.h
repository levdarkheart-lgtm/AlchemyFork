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

namespace ALProbePreparation
{
using N = std::uint64_t;
using U = std::uint32_t;

// Forward decorators can register a shared shadow pack before appending
// their batches. Never drop the last consumer after this side effect.
constexpr bool mayFilter(bool rigid, U count, bool forward, bool alpha, bool glow) noexcept
{
    return rigid && count && count % 3 == 0 && !forward && !alpha && !glow;
}

// Only the native rigid triangle-list contract is eligible. Position is a
// byte offset into the float4 plane, first an element offset into the index
// store. Indices address the plane directly (base vertex zero). The buffer's
// identity, CPU content stamp and BOTH publication revisions must be current.
struct Key
{
    N id, stamp, vertex, index;
    U position, vertices, first, count, stride, start, end;

    bool operator==(const Key&) const = default;
    bool valid() const noexcept
    {
        return id && stamp && vertex && index && position % 16 == 0 &&
            start <= end && end < vertices && count && count % 3 == 0 &&
            (stride == 2 || stride == 4) && first <= std::numeric_limits<U>::max() - count;
    }

    N bucket() const noexcept
    {
        // Placement only. Even in a collision all fields must compare equal.
        const N seed = stamp ^ (N(first) << 32) ^ (N(count) << 16) ^ id * 31;
        return (seed * 11400714819323198485ull) >> 50;
    }
};

struct Box
{
    float lo[3]{}, hi[3]{};
    bool valid = false;
};

inline bool normalOrZero(float x) noexcept
{
    const U bits = std::bit_cast<U>(x) & 0x7fffffffu;
    return !bits || (bits >= 0x800000u && bits < 0x7f800000u);
}

inline Box measure(const Key& key, const unsigned char* vertices, N bytes,
                   const unsigned char* indices, N length) noexcept
{
    // All nonconstant operands are at most 32 bits. Widen before any
    // addition or multiplication and validate the full span before reading.
    if (!vertices || !indices || !key.valid() ||
        N(key.position) + 16ull * key.vertices > bytes ||
        (N(key.first) + key.count) * key.stride > length)
        return {};

    Box box;
    const U restart = key.stride == 2 ? 0xffffu : 0xffffffffu;
    for (U i = 0; i < key.count; ++i)
    {
        const auto* at = indices + (N(key.first) + i) * key.stride;
        U index;
        if (key.stride == 4)
            std::memcpy(&index, at, sizeof(index));
        else
        {
            std::uint16_t element;
            std::memcpy(&element, at, sizeof(element));
            index = element;
        }
        if (index == restart || index < key.start || index > key.end) return {};

        // Vertex shaders read xyz and force w=1. The fourth lane can
        // contain encoded texture indices, including non-float bit patterns.
        float point[3];
        std::memcpy(point, vertices + key.position + 16ull * index, sizeof(point));
        for (U axis = 0; axis < 3; ++axis)
        {
            const float p = point[axis];
            if (!normalOrZero(p)) return {};
            box.lo[axis] = i ? std::min(p, box.lo[axis]) : p;
            box.hi[axis] = i ? std::max(p, box.hi[axis]) : p;
        }
    }
    box.valid = true;
    return box;
}

inline bool outside(const Box& box, const float* mvp) noexcept
{
    if (!box.valid || !mvp) return false;
    for (U axis = 0; axis < 3; ++axis)
        if (!normalOrZero(box.lo[axis]) || !normalOrZero(box.hi[axis]) ||
            box.lo[axis] > box.hi[axis]) return false;

    // Enclose every float4 dot product with the actual column-major shader
    // matrix. Inflate by absolute term magnitudes, even under cancellation,
    // FMA contraction and underflow. Overflow risk falls back to rendering.
    double lo[4], hi[4];
    for (U row = 0; row < 4; ++row)
    {
        if (!normalOrZero(mvp[12 + row])) return false;
        double lower = mvp[12 + row], upper = lower, magnitude = std::abs(lower);
        for (U axis = 0; axis < 3; ++axis)
        {
            const float coefficient = mvp[4 * axis + row];
            if (!normalOrZero(coefficient)) return false;
            const double x = double(coefficient) * box.lo[axis];
            const double y = double(coefficient) * box.hi[axis];
            lower += std::min(x, y);
            upper += std::max(x, y);
            magnitude += std::max(std::abs(x), std::abs(y));
        }
        if (magnitude > std::numeric_limits<float>::max() / 4) return false;
        const double error = (1 + magnitude) * (64 * std::numeric_limits<float>::epsilon());
        lo[row] = lower - error;
        hi[row] = upper + error;
    }

    // One strict separating half-space must exclude the ENTIRE box. No
    // perspective divide, pixel threshold or depth assumption. Mirroring Y
    // interchanges the two Y planes. The depth remap leaves X, Y, W intact.
    if (hi[3] < 0) return true;
    if (lo[3] <= 0) return false;
    return lo[0] > hi[3] || lo[1] > hi[3] || hi[0] < -hi[3] || hi[1] < -hi[3];
}

// Only local extents are reusable. No material, transform, visibility,
// scene pointer, drawable, allocation or command can outlive its owner here.
struct Entry { Key key{}; Box box; };
struct Table { Entry slots[16384][2]; };
inline std::unique_ptr<Table>& table() noexcept
{
    static thread_local std::unique_ptr<Table> storage;
    return storage;
}

inline thread_local bool enabled = false;
inline thread_local void (*releaseRecipes)() = nullptr;

// Render-owner setup/reset only, outside any capture.
inline void clear() noexcept
{
    if (releaseRecipes)
    {
        releaseRecipes();
        releaseRecipes = nullptr;
    }
    if (table())
        for (auto& row : table()->slots)
            for (auto& entry : row)
                entry.key.id = 0;
}

inline void configure(bool active) noexcept
{
    clear();
    enabled = active;
    if (!active) table().reset();
    else if (!table()) table().reset(new(std::nothrow) Table{});
}

struct Face;
inline thread_local Face* current = nullptr;

struct Face
{
    Face* previous = current;
    U budget = 300000;

    Face(bool ordinary, U edge) noexcept
    {
        current = ordinary && edge && enabled ? this : nullptr;
    }
    ~Face() { current = previous; }
    Face(const Face&) = delete;

    template<class Factory>
    const Box* bounds(const Key& key, Factory make) noexcept
    {
        if (current != this || !table() || !key.valid()) return nullptr;
        auto& row = table()->slots[key.bucket()];
        if (row[0].key == key) return &row[0].box;
        if (row[1].key == key)
        {
            std::swap(row[0], row[1]);
            return &row[0].box;
        }
        if (key.count > budget) return nullptr;
        budget -= key.count;
        // A stream of colliding misses cannot evict the last reused range.
        // Store invalid measurements too, to avoid repeatedly rescanning them.
        Entry& entry = row[row[0].key.id ? 1 : 0];
        entry = {key, make()};
        return &entry.box;
    }

    bool reject(const Box& box, const float* mvp) const noexcept
    {
        return current == this && outside(box, mvp);
    }
};

inline U slots(U count, U maximum) noexcept
{
    return current && count && count <= maximum ? count : maximum;
}
}
