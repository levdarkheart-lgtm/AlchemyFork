// SPDX-License-Identifier: LGPL-2.1-or-later
// Private one-shot scalar stream. No native pointers, names, leases or waits.
#pragma once
#include <algorithm>
#include <cstdint>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <mach/mach_time.h>
#include <new>
#include <thread>

namespace ALResidencyCensus
{
using N = std::uint64_t;
struct Row { N kind, a, b, c, d, e, f, g; };
static_assert(sizeof(Row) == 64);
inline N now() noexcept
{
    static const auto scale = [] { mach_timebase_info_data_t t{}; mach_timebase_info(&t); return t; }();
    return static_cast<N>((static_cast<__uint128_t>(mach_absolute_time()) * scale.numer) / scale.denom);
}
inline N cpu() noexcept
{
    timespec t{};
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);
    return N(t.tv_sec)*1000000000 + t.tv_nsec;
}
inline std::atomic<bool> enabled{}, active{};
struct Stream
{
    static constexpr N capacity = 1u << 19;
    alignas(64) std::atomic<N> reserved{}, dropped{}, peak{}, submitCPU{};
    alignas(64) std::atomic<N> drained{};
    std::atomic<bool> closing{};
    std::atomic<unsigned> ready[capacity]{};
    Row data[capacity];
    // Single file consumer. Only publish complete packets in reservation order.
    void drain(std::FILE* file) noexcept
    {
        const auto start = cpu();
        unsigned empty = 0;
        N i = 0;
        for (;;)
        {
            auto& flag = ready[i % capacity];
            const unsigned size = flag.load(std::memory_order_acquire);
            if (!size)
            {
                if (closing.load() && (++empty > 100 || i == reserved.load())) break;
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
                continue;
            }
            empty = 0;
            const N first = std::min<N>(size,capacity - i % capacity);
            if (std::fwrite(data + i % capacity, sizeof(Row), first, file) != first ||
                (size > first && std::fwrite(data,sizeof(Row),size-first,file) != size-first)) break;
            flag.store(0,std::memory_order_relaxed);
            i += size;
            drained.store(i,std::memory_order_release);
        }
        const Row end{99, i, reserved.load(), dropped.load(), peak.load(), cpu()-start, submitCPU.load(), sizeof(Stream)};
        std::fwrite(&end,sizeof(end),1,file);
        std::fclose(file);
    }
};
// Keep numeric storage alive through late completions. No producer teardown race.
inline Stream* stream = nullptr;
inline bool openStream(std::FILE* file) noexcept
{
    if (!file) return false;
    stream = new (std::nothrow) Stream;
    if (stream)
    {
        try
        {
            std::thread([file] { stream->drain(file); }).detach();
            active.store(true, std::memory_order_release);
            return true;
        }
        catch (...) { delete stream; stream = nullptr; }
    }
    std::fclose(file);
    return false;
}
inline void closeStream() noexcept
{
    if (active.exchange(false)) stream->closing.store(true);
}
struct Packet
{
    N start = 0;
    unsigned size = 0;
    Stream* const target;
    explicit Packet(N n) noexcept : Packet(n,active.load(std::memory_order_acquire) ? stream : nullptr) {}
    Packet(N n,Stream* sink) noexcept : target(sink)
    {
        if (!target) return;
        start = target->reserved.load(std::memory_order_relaxed);
        for (;;)
        {
            const N depth = start - target->drained.load(std::memory_order_acquire);
            if (depth > Stream::capacity)
            {
                start = target->reserved.load();
                continue;
            }
            if (n > Stream::capacity - depth)
            {
                target->dropped.fetch_add(n);
                return;
            }
            if (target->reserved.compare_exchange_weak(start, start+n, std::memory_order_relaxed))
            {
                size = static_cast<unsigned>(n);
                auto high = target->peak.load();
                while (high < depth+n && !target->peak.compare_exchange_weak(high,depth+n)) {}
                return;
            }
        }
    }
    Packet(const Packet&) = delete;
    explicit operator bool() const noexcept { return size != 0; }
    Row& operator[](N i) noexcept { return target->data[(start+i)%Stream::capacity]; }
    ~Packet()
    {
        if (size) target->ready[start%Stream::capacity].store(size,std::memory_order_release);
    }
};
inline bool emit(Row row) noexcept
{
    Packet p(1);
    if (!p) return false;
    p[0] = row;
    return true;
}
}
