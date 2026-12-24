// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once
#include <array>
#include <cstdio>
#include <atomic>
#include <cstdint>
#include <memory>
#include <string_view>

namespace ALProbeIntervention
{
using N = std::uint64_t;
enum class Mode : unsigned { baseline, irradiance, both, radiance, declaration, candidate, automatic, feasibility, preview256, preview128, preview64, protect, guarded, clean, invalid };
constexpr Mode parse(std::string_view value) noexcept
{
    if (value=="guarded") return Mode::guarded;
    if (value=="clean") return Mode::clean;
    constexpr std::string_view names[] = {"baseline", "irr_texture_substitution", "both_texture_substitution",
        "rad_texture_substitution", "declaration_control", "candidate", "automatic", "feasibility"};
    for (unsigned i = 0; i <= unsigned(Mode::feasibility); ++i)
        if (names[i] == value) return Mode(i);
    return Mode::invalid;
}
enum class Pass : unsigned { other, irradiance, radiance };
struct Policy
{
    Mode mode = Mode::baseline;
    Pass pass = Pass::other;
    constexpr unsigned previewLimit(unsigned role) const noexcept
    {
        if (pass==Pass::other) return 0;
        switch (mode)
        {
            case Mode::preview256:return 256;
            case Mode::preview128:return 128;
            case Mode::preview64:return 64;
            case Mode::protect:return role==0 ? 128 : 256;
            default:return 0;
        }
    }
    constexpr bool substitute() const noexcept
    {
        return pass != Pass::other && (mode == Mode::both ||
            (pass == Pass::irradiance && mode == Mode::irradiance) ||
            (pass == Pass::radiance && mode == Mode::radiance));
    }
    constexpr bool simplify() const noexcept
    {
        return pass == Pass::irradiance && mode == Mode::declaration;
    }
};
constexpr Policy admitted(Mode mode, bool scheduled, bool environment, bool realtime, bool radiance) noexcept
{
    return scheduled && !environment && !realtime ?
        Policy{mode, radiance ? Pass::radiance : Pass::irradiance} : Policy{};
}

// The manager takes a copy at admission, including retries. No frame ID,
// profiling tag or global cube-snapshot bit authorizes a material change.
inline thread_local Mode requested = Mode::baseline;
inline thread_local Policy current;
struct Capture
{
    const Policy previous = current;
    explicit Capture(Policy p) noexcept { current = p; }
    ~Capture() { current = previous; }
    Capture(const Capture&) = delete;
};
enum Role : unsigned { base, normal, specular, orm, emissive, roles };
enum Step : unsigned { selected = roles, substituted, replacement, bound, planned, retained, partial, steps };
struct Count { N n = 0, bytes = 0; };

// Synchronous render-owner audit. No native references and no admissions.
// Deduplicate aliases independently at each observation point, across both
// the G-buffer and forward encoders. Overflow invalidates the comparison.
struct Audit
{
    struct Key { N id = 0, generation = 0, epoch = 0; unsigned seen = 0; };
    static constexpr unsigned capacity = 32768;
    std::array<Key, capacity> slots{};
    std::array<Count,steps> counts{};
    // At most one complete ordinary traversal per lead window. No detail
    // writes during timing. File records contain only anonymous numeric IDs.
    std::FILE* output = nullptr;
    N detail_tx = 0, detail_rows = 0, errors = 0, command = 0, logical = 0;
    bool lead = false, detail = false, tracing = false;
    N resolution_cpu=0, timed=0, shielded=0;
    N preview_requests=0, preview_hits=0, preview_failed=0;
    N tail_requests=0, tail_eligible=0, tail_hits=0, tail_misses=0, tail_unsupported=0;
    void emit(const std::array<N,8>& row) noexcept
    {
        if (!detail) return;
        if (++detail_rows > 2000000 || std::fwrite(row.data(), sizeof(row), 1, output) != 1)
        {
            detail = false;
            ++errors;
        }
    }
    N epoch = 0, overflow = 0, fallbacks = 0, transaction = 0;
    void reset(N tx) noexcept
    {
        if (lead && !detail_tx) detail_tx = tx;
        detail = lead && tx == detail_tx && output;
        command = logical = 0;
        resolution_cpu=timed=shielded=0;
        preview_requests=preview_hits=preview_failed=0;
        ++epoch;
        transaction = tx;
        counts = {};
        tail_requests=tail_eligible=tail_hits=tail_misses=tail_unsupported=0;
        fallbacks = overflow = 0;
    }
    Key* entry(N id, N generation) noexcept
    {
        if (!id || !generation) { ++overflow; return nullptr; }
        const unsigned index = unsigned(id * 2654435761u);
        for (unsigned i = 0; i < 128; ++i)
        {
            auto& key = slots[(index+i) & (capacity-1)];
            if (key.epoch != epoch) key = {id, generation, epoch, 0};
            if (key.id == id && key.generation == generation) return &key;
        }
        ++overflow;
        return nullptr;
    }
    // Entries stay in place until the next reset. A binding can update
    // several counters without repeating the same physical lookup.
    void note(Key* key, N bytes, unsigned step) noexcept
    {
        if (!key) return;
        if (step >= steps || key->epoch != epoch) { ++overflow; return; }
        const auto mask = 1u << step;
        if (key->seen & mask) return;
        if ((step==planned && (key->seen & (1u<<substituted))) ||
            (step==substituted && (key->seen & (1u<<planned))))
        {
            ++counts[partial].n;
            counts[partial].bytes+=bytes;
        }
        key->seen |= mask;
        ++counts[step].n;
        counts[step].bytes += bytes;
    }
    void add(N id, N generation, N bytes, unsigned step) noexcept
    {
        note(entry(id,generation),bytes,step);
    }
};
inline std::unique_ptr<Audit>& storage() noexcept
{
    static thread_local std::unique_ptr<Audit> value;
    return value;
}
inline thread_local Audit* audit = nullptr;
inline std::atomic<bool> recording{false}, isolation{false};
struct Observe
{
    Audit* previous = audit;
    explicit Observe(N tx) noexcept
    {
        audit = tx && current.pass != Pass::other ? storage().get() : nullptr;
        if (audit) audit->reset(tx);
    }
    ~Observe() { audit = previous; }
    Observe(const Observe&) = delete;
};
}
