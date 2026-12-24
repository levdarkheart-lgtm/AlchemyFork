// SPDX-License-Identifier: LGPL-2.1-or-later
#include "../almetalprobepreparation.h"
#include <catch2/catch_test_macros.hpp>
#include <array>
#include <random>
#include <thread>

namespace
{
namespace P = ALProbePreparation;
using P::U;
using Matrix = std::array<float, 16>;
using Vertex = std::array<float, 4>;
constexpr Matrix eye{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
constexpr P::Box unit{{-1,-1,-1}, {1,1,1}, true};
struct Reset { ~Reset() { P::configure(false); } };

template<class Vertices, class Indices>
P::Box measure(P::Key key, const Vertices& v, const Indices& i)
{
    return P::measure(key, reinterpret_cast<const unsigned char*>(v.data()), sizeof(v),
                      reinterpret_cast<const unsigned char*>(i.data()), sizeof(i));
}

// Independent reference: transform each indexed triangle, then clip the
// polygon against each homogeneous side plane. Ignore depth so that even
// a depth-clamped triangle must be excluded before we can prune the range.
using Clip = std::array<double, 4>;
bool intersects(const Matrix& m, const Vertex& a, const Vertex& b, const Vertex& c)
{
    std::array<Clip, 8> polygon, next;
    unsigned n = 0;
    for (const auto* vertex : {&a, &b, &c})
    {
        Clip& clip = polygon[n++];
        for (U r = 0; r < 4; ++r)
            clip[r] = double(m[r]) * (*vertex)[0] + double(m[4+r]) * (*vertex)[1] +
                      double(m[8+r]) * (*vertex)[2] + double(m[12+r]);
        clip[1] = -clip[1];
    }
    for (U plane = 0; plane < 4; ++plane)
    {
        const auto distance = [plane](const Clip& p) {
            return p[3] + (plane % 2 ? -p[plane / 2] : p[plane / 2]);
        };
        U count = 0;
        for (U i = 0; i < n; ++i)
        {
            const auto& from = polygon[i];
            const auto& to = polygon[(i+1) % n];
            const double d0 = distance(from), d1 = distance(to);
            if (d0 >= 0) next[count++] = from;
            if ((d0 < 0) != (d1 < 0))
            {
                const double t = d0 / (d0 - d1);
                for (U j = 0; j < 4; ++j)
                    next[count][j] = from[j] + t * (to[j] - from[j]);
                ++count;
            }
        }
        if (!count) return false;
        std::copy_n(next.begin(), count, polygon.begin());
        n = count;
    }
    return true;
}

Matrix faceProjection(const Matrix& model, U direction)
{
    // Six 90-degree cameras with near=.1, far=100. Each row selects a
    // signed camera axis. The fourth row supplies the perspective W.
    constexpr int axes[6][3]{
        {-3,-2,1}, {3,-2,-1}, {1,3,2}, {1,-3,-2}, {1,-2,3}, {-1,-2,-3}
    };
    Matrix m{};
    for (U j = 0; j < 16; j += 4)
    {
        const auto component = [&](int axis) {
            return model[j + std::abs(axis) - 1] * (axis > 0 ? 1.f : -1.f);
        };
        m[j] = component(axes[direction][0]);
        m[j+1] = component(axes[direction][1]);
        m[j+3] = component(axes[direction][2]);
        m[j+2] = (100.f * m[j+3] - 10.f * model[j+3]) / 99.9f;
    }
    return m;
}
}

TEST_CASE("Only the ordinary face can use bounds and a live glow prefix", "[probe-preparation]")
{
    Reset reset;
    P::configure(false);
    REQUIRE_FALSE(P::table());
    {
        P::Face off(true, 256);
        REQUIRE_FALSE(P::current);
        REQUIRE(P::slots(1, 32) == 32);
    }
    P::configure(true);
    REQUIRE(P::table());
    REQUIRE_FALSE(P::current);
    P::Face capture(true, 256);
    for (unsigned n = 1; n <= 32; ++n) REQUIRE(P::slots(n, 32) == n);
    for (unsigned n = 1; n <= 8; ++n) REQUIRE(P::slots(n, 8) == n);
    REQUIRE(P::slots(0, 8) == 8);
    REQUIRE(P::slots(9, 8) == 8);
    {
        P::Face hero(false, 128);
        REQUIRE_FALSE(P::current);
        REQUIRE(P::slots(1, 32) == 32);
        REQUIRE_FALSE(capture.reject({{2,0,0},{3,0,0},true}, eye.data()));
        REQUIRE_FALSE(capture.bounds({1,1,1,1,0,3,0,3,2,0,2}, [] { return unit; }));
        P::Face unknown(true, 0);
        REQUIRE_FALSE(P::current);
    }
    REQUIRE(P::current == &capture);
    bool separate = false;
    std::thread worker([&] {
        separate = !P::current && !P::table() && !P::enabled;
        P::configure(true);
        separate &= P::table() != nullptr;
        P::configure(false);
    });
    worker.join();
    REQUIRE(separate);
    REQUIRE(P::current == &capture);
    REQUIRE(P::table());
}

TEST_CASE("No depth-only, ambiguous or common-edge rejection", "[probe-preparation]")
{
    for (U row : {0, 1})
    {
        for (float sign : {-1.f, 1.f})
        {
            Matrix m = eye;
            m[12 + row] = 2 * sign;
            CHECK_FALSE(P::outside(unit, m.data()));
            m[12 + row] = std::nextafter(2 * sign, 3 * sign);
            CHECK_FALSE(P::outside(unit, m.data()));
            m[12 + row] = 2.01f * sign;
            CHECK(P::outside(unit, m.data()));
            m[15] = 0;
            m[11] = 1;
            CHECK_FALSE(P::outside(unit, m.data()));
        }
    }
    for (float z : {-1000.f, -1.f, 0.f, 1.f, 1000.f})
    {
        Matrix m = eye;
        m[14] = z;
        CHECK_FALSE(P::outside(unit, m.data()));
    }
    Matrix m = eye;
    m[15] = -1;
    CHECK(P::outside(unit, m.data()));
    m[15] = -1e-8f;
    CHECK_FALSE(P::outside(unit, m.data()));
    m[12] = 500;
    m[15] = 1e-8f;
    CHECK_FALSE(P::outside(unit, m.data()));
    m[15] = 1;
    CHECK_FALSE(P::outside({}, m.data()));
    CHECK_FALSE(P::outside(unit, nullptr));
    for (auto bad : {std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity(),
                     std::numeric_limits<float>::denorm_min(), std::numeric_limits<float>::max()})
    {
        m[6] = bad;
        CHECK_FALSE(P::outside(unit, m.data()));
    }
    // A huge triangle without any corner in the face still covers its center.
    CHECK(intersects(eye, {-40,-40,0,1}, {40,-40,0,1}, {0,40,0,1}));
    CHECK_FALSE(P::outside({{-40,-40,0},{40,40,0},true}, eye.data()));
    CHECK_FALSE(P::outside({{1,0,0},{1,0,0},true}, eye.data()));
    CHECK_FALSE(P::outside({{0,0,0},{.00001f,.00001f,0},true}, eye.data()));
    CHECK_FALSE(P::outside({{1,-1,0},{-1,1,0},true}, eye.data()));
    m = eye;
    m[0] = 1e25f;
    m[12] = -1e25f;
    CHECK_FALSE(P::outside({{1,0,0},{1,0,0},true}, m.data()));
}

TEST_CASE("Triangle addressing honors overlapping packed ranges and rejects malformed spans", "[probe-preparation]")
{
    std::array<Vertex, 5> v{{{0,0,0,1}, {0,0,0,1}, {2,0,0,0}, {3,1,1,0}, {4,0,0,0}}};
    v[2][3] = std::numeric_limits<float>::quiet_NaN();
    std::array<std::uint16_t, 6> i{{0,1,2,1,2,3}};
    const P::Key k{19,123,72,86,16,4,3,3,2,1,3};
    CHECK(P::outside(measure(k, v, i), eye.data()));
    auto other = k;
    other.first = 0;
    other.start = 0;
    CHECK(measure(other, v, i).valid);
    CHECK_FALSE(P::outside(measure(other, v, i), eye.data()));
    other.position = 0;
    other.first = 3;
    CHECK_FALSE(P::outside(measure(other, v, i), eye.data()));

    const auto* vertices = reinterpret_cast<const unsigned char*>(v.data());
    const auto* indices = reinterpret_cast<const unsigned char*>(i.data());
    CHECK_FALSE(P::measure(k, nullptr, sizeof(v), indices, sizeof(i)).valid);
    CHECK_FALSE(P::measure(k, vertices, sizeof(v), nullptr, sizeof(i)).valid);
    CHECK_FALSE(P::measure(k, vertices, sizeof(v)-1, indices, sizeof(i)).valid);
    CHECK_FALSE(P::measure(k, vertices, sizeof(v), indices, sizeof(i)-1).valid);
    for (auto field : {&P::Key::id, &P::Key::stamp, &P::Key::vertex, &P::Key::index})
    {
        auto stale = k;
        stale.*field = 0;
        CHECK_FALSE(measure(stale, v, i).valid);
    }
    for (auto field : {&P::Key::first, &P::Key::count, &P::Key::vertices, &P::Key::position,
                       &P::Key::stride, &P::Key::start, &P::Key::end})
    {
        auto bad = k;
        bad.*field = ~0u;
        CHECK_FALSE(measure(bad, v, i).valid);
    }
    for (U count : {0, 1, 2, 4})
    {
        other = k;
        other.count = count;
        CHECK_FALSE(measure(other, v, i).valid);
        CHECK_FALSE(P::mayFilter(true, count, false, false, false));
    }
    for (U stride : {0, 1, 3, 8})
    {
        other = k;
        other.stride = stride;
        CHECK_FALSE(measure(other, v, i).valid);
    }
    other = k;
    other.end = 2;
    CHECK_FALSE(measure(other, v, i).valid);
    other = k;
    other.start = 2;
    CHECK_FALSE(measure(other, v, i).valid);
    i.back() = 65535;
    CHECK_FALSE(measure(k, v, i).valid);
    other = k;
    other.stride = 4;
    std::array<U, 6> wide{{0,1,2,1,2,~0u}};
    CHECK_FALSE(measure(other, v, wide).valid);
    wide.back() = 3;
    CHECK(P::outside(measure(other, v, wide), eye.data()));
    v[2][0] = std::numeric_limits<float>::infinity();
    CHECK_FALSE(measure(other, v, wide).valid);
}

TEST_CASE("The 16-bit restart sentinel stays unqualified even in an addressable range", "[probe-preparation]")
{
    const auto v = std::make_unique<std::array<Vertex, 65536>>();
    std::array<std::uint16_t, 3> i{0, 1, 65535};
    P::Key k{19,123,72,86,0,65536,0,3,2,0,65535};
    REQUIRE_FALSE(measure(k, *v, i).valid);
    i.back() = 65534;
    REQUIRE(measure(k, *v, i).valid);
    std::array<U, 3> wide{0, 1, 65535};
    k.stride = 4;
    REQUIRE(measure(k, *v, wide).valid);
}

TEST_CASE("Both publication revisions and the entire geometry key invalidate local bounds", "[probe-preparation]")
{
    Reset reset;
    P::configure(true);
    P::Key k{19,123,72,86,0,6,0,3,2,0,4};
    std::array<Vertex, 6> v{{{2,0,0,0}, {3,1,1,0}, {0,0,0,0}}};
    std::array<std::uint16_t, 3> i{0,1,2};
    U builds = 0;
    {
        P::Face face(true, 256);
        auto resolve = [&] {
            auto* b = face.bounds(k, [&]{ ++builds; return measure(k, v, i); });
            return b && face.reject(*b, eye.data());
        };
        REQUIRE_FALSE(resolve());
        ++k.index;
        i[2] = 0;
        REQUIRE(resolve());
        ++k.vertex;
        v[0][0] = 0;
        REQUIRE_FALSE(resolve());
        ++k.stamp;
        v[0][0] = 3;
        REQUIRE(resolve());
        ++k.id;
        i[0] = 7;
        REQUIRE_FALSE(resolve());
        REQUIRE_FALSE(resolve());
        REQUIRE(builds == 5);
        // Same address, layout, stamp and bucket. No revision aliases another.
        i[0] = 0;
        for (U n = 0; n < 1000; ++n)
        {
            ++k.vertex;
            v[0][0] = n % 2 ? 3.f : 0.f;
            REQUIRE(resolve() == bool(n % 2));
        }
        REQUIRE(builds == 1005);
        k.index = std::numeric_limits<P::N>::max();
        REQUIRE(resolve());
        ++k.index;
        REQUIRE_FALSE(resolve());
        REQUIRE(builds == 1006);
        ++k.index;
        REQUIRE(resolve());
        face.budget = 0;
        REQUIRE(resolve());
        ++k.stamp;
        REQUIRE_FALSE(resolve());
        REQUIRE(builds == 1007);
    }

    auto make = [&] { ++builds; return unit; };
    for (auto field : {&P::Key::position, &P::Key::vertices, &P::Key::first, &P::Key::count,
                       &P::Key::stride, &P::Key::start, &P::Key::end})
    {
        P::Face face(true, 256);
        REQUIRE(face.bounds(k, make));
        auto changed = k;
        changed.*field += field == &P::Key::position ? 16 : field == &P::Key::count ? 3 :
                          field == &P::Key::stride ? 2 : 1;
        const auto before = builds;
        REQUIRE(face.bounds(changed, make));
        REQUIRE(builds == before + 1);
    }
    P::clear();
    REQUIRE(P::enabled);
    P::Face next(true, 256);
    const auto before = builds;
    REQUIRE(next.bounds(k, make));
    REQUIRE(builds == before + 1);
    auto large = k;
    large.count = 300000;
    REQUIRE_FALSE(next.bounds(large, make));
    REQUIRE(next.budget == 299997);
}

TEST_CASE("A collision stream cannot evict the reused entry or exceed a face budget", "[probe-preparation]")
{
    Reset reset;
    P::configure(true);
    P::Key key{1,1,1,1,0,3,0,3000,2,0,2};
    const auto hot = key;
    U scanned = 0;
    for (U round = 0; round < 4; ++round)
    {
        P::Face face(true, 128);
        const auto begin = scanned;
        auto make = [&] { scanned += key.count; return unit; };
        REQUIRE(face.bounds(hot, make));
        for (U n = 0; n < 180; ++n)
        {
            ++key.vertex;
            face.bounds(key, make);
        }
        REQUIRE(scanned - begin == 300000);
        REQUIRE(face.budget == 0);
        REQUIRE(face.bounds(hot, make));
    }
}

TEST_CASE("Every pruned indexed draw misses the independently clipped cubemap face", "[probe-preparation]")
{
    Reset reset;
    P::configure(true);
    std::mt19937 rng(140);
    // Fixed conversion rather than implementation-defined distribution algorithms.
    auto sample = [&] { return float(int(rng() >> 8) - 8388608) / 8388608.f; };
    U cases = 0, optimized = 0, reference = 0, false_rejections = 0, fallbacks = 0;
    for (U n = 0; n < 20000; ++n)
    {
        const U first = rng() % 9;
        const U count = 3 * (1 + rng() % 4);
        const U offset = rng() % 4;
        const U vertices = 4 + rng() % 12;
        const U start = rng() % 3;
        const bool wide = n % 2;
        P::Key k{19, n+1, 1+n/2, 1+n/3, offset*16, vertices, first,
                 count, wide ? 4u : 2u, start, vertices-1};
        std::array<Vertex, 18> v{};
        std::array<U, 20> i{};
        std::array<std::uint16_t, 20> small{};
        for (auto& vertex : v)
            vertex = {sample(), sample(), sample(), 42.f};
        for (U j = first; j < first+count; ++j)
            i[j] = small[j] = start + rng() % (vertices - start);

        Matrix model = eye;
        const float angle = sample() * 3.14f;
        const float x = sample()*8, y = sample()*8;
        model[0] = x*std::cos(angle);
        model[1] = x*std::sin(angle);
        model[4] = -y*std::sin(angle);
        model[5] = y*std::cos(angle);
        model[8] = sample(); // shear
        model[10] = sample()*8;
        const float extent = n % 11 == 0 ? 1e9f : n % 7 == 0 ? .001f : 20.f;
        for (U axis = 0; axis < 3; ++axis) model[12+axis] = sample() * extent;
        if (n % 13 == 0) model[12] = model[14]; // face seam

        for (U side = 0; side < 6; ++side)
        {
            P::Face face(true, 256);
            const auto* box = face.bounds(k, [&] {
                return wide ? measure(k, v, i) : measure(k, v, small);
            });
            if (!box || !box->valid) FAIL("valid geometry unexpectedly unsupported");
            const auto m = faceProjection(model, side);
            bool visible = false;
            for (U at = first; at < first+count; at += 3)
                visible |= intersects(m, v[offset+i[at]], v[offset+i[at+1]], v[offset+i[at+2]]);
            const bool culled = face.reject(*box, m.data());
            ++cases;
            optimized += culled;
            reference += !visible;
            false_rejections += culled && visible;
        }

        // Failed CPU input must never authorize pruning, even when the
        // preceding valid generation of this same allocation was outside.
        ++k.index;
        i[first] = small[first] = vertices;
        P::Face face(true, 256);
        const auto* bad = face.bounds(k, [&] {
            return wide ? measure(k, v, i) : measure(k, v, small);
        });
        fallbacks += bad && !bad->valid && !face.reject(*bad, eye.data());
    }
    const U conservative = reference - optimized;
    CAPTURE(cases, optimized, reference, false_rejections, conservative, fallbacks);
    REQUIRE(cases == 120000);
    REQUIRE(optimized > cases / 4);
    REQUIRE(reference < cases);
    REQUIRE(false_rejections == 0);
    REQUIRE(fallbacks == 20000);
}
