/**
 * @file alpreparedtexturecache_test.cpp
 * @brief Synthetic derived-cache contracts; no viewer, GPU or owner-cache inputs.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "../alpreparedtexturecache.h"
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>
#include <fcntl.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <unistd.h>

namespace
{
namespace Cache = ALPreparedTextureCache;
namespace fs = std::filesystem;
using namespace std::chrono_literals;
constexpr std::uint64_t MiB = 1024ULL * 1024ULL;
constexpr std::uint64_t HeaderBytes = 256;

std::uint64_t fileSpan(Cache::Geometry geometry)
{
    // Frozen v1 contract: padded RGBA rows plus the fixed header.
    const auto pitch = ((std::uint64_t(geometry.width) * 4 + 255) / 256) * 256;
    return HeaderBytes + pitch * geometry.height;
}

template<class Predicate> bool eventually(Predicate predicate)
{
    const auto until = std::chrono::steady_clock::now() + 5s;
    do
    {
        if (predicate(Cache::snapshot())) return true;
        std::this_thread::sleep_for(1ms);
    } while (std::chrono::steady_clock::now() < until);
    return false;
}

bool idle(const Cache::Stats& stats)
{
    return stats.queuedBytes == 0 && stats.reservedBytes == 0 &&
        stats.transientBytes == 0 && stats.activeReads == 0 &&
        stats.activeWrites == 0 && stats.copyingWrites == 0 && stats.pendingWrites == 0;
}

struct Fixture
{
    fs::path root;
    fs::path directory;
    Fixture()
    {
        Cache::shutdown();
        char pattern[] = "/tmp/alchemy-prepared-storage-XXXXXX";
        const char* made = mkdtemp(pattern);
        if (!made) throw std::runtime_error("synthetic prepared-cache temporary directory");
        root = fs::canonical(made);
        directory = root / "derived";
    }
    ~Fixture()
    {
        Cache::shutdown();
        std::error_code error;
        fs::remove_all(root, error);
    }
    void start(std::uint64_t budget = 8 * MiB, bool purge = false)
    {
        Cache::configure(directory.string(), budget, purge);
        if (budget) REQUIRE(eventually([](auto stats) { return stats.ready; }));
    }
};

// Bytes are synthetic key input, not a decodable texture or a real asset.
std::vector<std::uint8_t> encoded(unsigned salt = 0)
{
    std::vector<std::uint8_t> result(128, 0x42);
    result[0] = 0xff; result[1] = 0x4f; result[2] = 0xff; result[3] = 0x51;
    result[64] = std::uint8_t(salt);
    result[126] = 0xff; result[127] = 0xd9;
    return result;
}

Cache::Key keyFor(Cache::Geometry geometry, unsigned salt = 0,
                  const std::string& identity = "synthetic-openht/archive-a;raw-transform-v1")
{
    const auto input = encoded(salt);
    auto key = Cache::makeKey(input.data(), input.size(), identity, geometry);
    REQUIRE(key.has_value());
    return *key;
}

std::vector<std::uint8_t> rawPixels(Cache::Geometry geometry)
{
    std::vector<std::uint8_t> result(std::size_t(geometry.width) * geometry.height * geometry.components);
    for (std::uint32_t y = 0; y < geometry.height; ++y)
        for (std::uint32_t x = 0; x < geometry.width; ++x)
            for (std::uint8_t component = 0; component < geometry.components; ++component)
                result[(std::size_t(y) * geometry.width + x) * geometry.components + component] =
                    component == 3 ? std::uint8_t(x * 17 + y * 31) :
                        std::uint8_t(x * 11 + y * 37 + component * 61);
    return result;
}

fs::path fileFor(const fs::path& directory, Cache::Key key)
{
    constexpr char digits[] = "0123456789abcdef";
    std::string name;
    for (auto byte : key.bytes)
    {
        name.push_back(digits[byte >> 4]);
        name.push_back(digits[byte & 15]);
    }
    return directory / (name + ".aptc");
}

std::size_t cacheFiles(const fs::path& directory)
{
    std::size_t result = 0;
    if (fs::exists(directory))
        for (const auto& entry : fs::directory_iterator(directory))
            result += entry.is_regular_file() && entry.path().extension() == ".aptc";
    return result;
}

void storeAndWait(Cache::Key key, Cache::Geometry geometry, const std::vector<std::uint8_t>& raw)
{
    const auto before = Cache::snapshot().writes;
    Cache::store(key, geometry, raw.data(), raw.size());
    REQUIRE(eventually([&](auto stats) { return stats.writes > before && idle(stats); }));
}

std::vector<std::uint8_t> readFile(const fs::path& path)
{
    std::ifstream input(path, std::ios::binary);
    REQUIRE(input.good());
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

void writeFile(const fs::path& path, const std::vector<std::uint8_t>& bytes)
{
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    REQUIRE(output.good());
    output.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
    output.close();
    REQUIRE(output.good());
}

struct JoinedThread
{
    std::thread thread;
    JoinedThread(std::thread value) : thread(std::move(value)) {}
    JoinedThread(JoinedThread&& other) noexcept : thread(std::move(other.thread)) {}
    JoinedThread(const JoinedThread&) = delete;
    JoinedThread& operator=(const JoinedThread&) = delete;
    ~JoinedThread() { if (thread.joinable()) thread.join(); }
};

struct TestFD
{
    int value;
    ~TestFD() { if (value >= 0) close(value); }
};
}

TEST_CASE_METHOD(Fixture, "Prepared-cache access is request scoped and nested scopes restore permission",
                 "[image][prepared-cache][permission]")
{
    start();
    CHECK_FALSE(Cache::permitted());
    const auto input = encoded();
    const Cache::Geometry geometry{17, 9, 3, 0};
    CHECK_FALSE(Cache::makeKey(input.data(), input.size(), "codec", geometry).has_value());
    {
        Cache::AccessScope allowed(true);
        REQUIRE(Cache::permitted());
        {
            Cache::AccessScope denied(false);
            CHECK_FALSE(Cache::permitted());
            CHECK_FALSE(Cache::makeKey(input.data(), input.size(), "codec", geometry).has_value());
        }
        CHECK(Cache::permitted());
        std::atomic<bool> inherited{true};
        JoinedThread other{std::thread([&] { inherited = Cache::permitted(); })};
        other.thread.join();
        CHECK_FALSE(inherited.load());
    }
    CHECK_FALSE(Cache::permitted());
}

TEST_CASE_METHOD(Fixture, "A zero prepared budget does not create a cache directory",
                 "[image][prepared-cache][disabled]")
{
    start(0);
    Cache::AccessScope allowed(true);
    CHECK_FALSE(Cache::permitted());
    CHECK_FALSE(Cache::snapshot().enabled);
    const auto input = encoded();
    CHECK_FALSE(Cache::makeKey(input.data(), input.size(), "codec", {17, 9, 3, 0}).has_value());
    Cache::shutdown();
    CHECK_FALSE(fs::exists(directory));
}

TEST_CASE_METHOD(Fixture, "Prepared cache honors an explicit working-set budget while retaining a finite maximum",
                 "[prepared-cache]")
{
    Cache::configure(directory.string());
    REQUIRE(eventually([](auto stats) { return stats.ready; }));
    REQUIRE(Cache::snapshot().budgetBytes == 4ULL * 1024 * MiB);
    start(8ULL * 1024 * MiB);
    REQUIRE(Cache::snapshot().budgetBytes == 8ULL * 1024 * MiB);
    start(std::numeric_limits<std::uint64_t>::max());
    REQUIRE(Cache::snapshot().budgetBytes == 8ULL * 1024 * MiB);
    REQUIRE(idle(Cache::shutdown()));
}

TEST_CASE_METHOD(Fixture, "Prepared keys include actual bytes decoder identity and complete geometry",
                 "[image][prepared-cache][identity]")
{
    start();
    Cache::AccessScope allowed(true);
    const Cache::Geometry shape{17, 9, 3, 0};
    const auto original = keyFor(shape);
    CHECK(keyFor(shape) == original);
    CHECK(keyFor(shape, 1) != original);
    CHECK(keyFor(shape, 0, "synthetic-openht/archive-b;raw-transform-v1") != original);
    CHECK(keyFor(shape, 0, "synthetic-openht/archive-a;raw-transform-v2") != original);
    CHECK(keyFor({18, 9, 3, 0}) != original);
    CHECK(keyFor({17, 10, 3, 0}) != original);
    CHECK(keyFor({17, 9, 4, 0}) != original);
    CHECK(keyFor({17, 9, 3, 1}) != original);
    const auto input = encoded();
    for (const Cache::Geometry bad : {Cache::Geometry{0, 9, 3, 0}, {17, 0, 3, 0},
                                     {17, 9, 2, 0}, {17, 9, 5, 0}, {17, 9, 3, 32}})
        CHECK_FALSE(Cache::makeKey(input.data(), input.size(), "codec", bad).has_value());
    CHECK_FALSE(Cache::makeKey(nullptr, input.size(), "codec", shape).has_value());
    CHECK_FALSE(Cache::makeKey(input.data(), 0, "codec", shape).has_value());
}

TEST_CASE_METHOD(Fixture, "Prepared RGB and RGBA hits preserve bottom-up rows and real alpha",
                 "[image][prepared-cache][pixels]")
{
    start();
    Cache::AccessScope allowed(true);
    for (std::uint8_t components : {3, 4})
    {
        const Cache::Geometry shape{17, 9, components, 2};
        const auto key = keyFor(shape);
        const auto expected = rawPixels(shape);
        storeAndWait(key, shape, expected);
        const auto file = fileFor(directory, key);
        REQUIRE(fs::exists(file));
        CHECK(fs::file_size(file) == fileSpan(shape));
        std::vector<std::uint8_t> actual(expected.size(), 0xa5);
        const auto before = Cache::snapshot().hits;
        REQUIRE(Cache::load(key, shape, actual.data(), actual.size()));
        CHECK(actual == expected);
        CHECK(Cache::snapshot().hits == before + 1);
        if (components == 4)
        {
            CHECK(actual[3] == 0);
            CHECK(actual[15 * 4 + 3] == 255);
        }
    }
}

TEST_CASE_METHOD(Fixture, "Prepared load rejects wrong sizes identities and corrupt files without altering raw output",
                 "[image][prepared-cache][failure]")
{
    for (const std::string mutation : {"short_output", "geometry", "key", "truncate", "magic", "version", "key_header", "checksum_header", "header_checksum", "payload"})
    {
        DYNAMIC_SECTION(mutation)
        {
            start();
            Cache::AccessScope allowed(true);
            const Cache::Geometry shape{17, 9, 4, 0};
            const auto key = keyFor(shape);
            const auto expected = rawPixels(shape);
            storeAndWait(key, shape, expected);
            Cache::Geometry requested = shape;
            auto requested_key = key;
            std::vector<std::uint8_t> actual(expected.size(), 0xa5);
            std::size_t size = actual.size();
            if (mutation == "short_output") --size;
            else if (mutation == "geometry") requested.discard = 1;
            else if (mutation == "key") requested_key.bytes[0] ^= 1;
            else
            {
                auto bytes = readFile(fileFor(directory, key));
                REQUIRE(bytes.size() > HeaderBytes);
                if (mutation == "truncate") bytes.pop_back();
                else
                {
                    const std::size_t offset = mutation == "magic" ? 0 : mutation == "version" ? 8 :
                        mutation == "key_header" ? 56 : mutation == "checksum_header" ? 88 :
                        mutation == "header_checksum" ? 120 : HeaderBytes + 1;
                    bytes[offset] ^= 1;
                }
                writeFile(fileFor(directory, key), bytes);
            }
            const auto untouched = actual;
            CHECK_FALSE(Cache::load(requested_key, requested, actual.data(), size));
            CHECK(actual == untouched);
        }
    }
}

TEST_CASE_METHOD(Fixture, "Prepared entries account the header in their disk budget and deduplicate stores",
                 "[image][prepared-cache][budget]")
{
    const Cache::Geometry shape{32, 16, 3, 0};
    const std::uint64_t file_bytes = fileSpan(shape);
    start(file_bytes * 2);
    Cache::AccessScope allowed(true);
    const auto raw = rawPixels(shape);
    const auto a = keyFor(shape, 1), b = keyFor(shape, 2), c = keyFor(shape, 3);
    storeAndWait(a, shape, raw);
    const auto first = Cache::snapshot();
    for (unsigned repeat = 0; repeat < 32; ++repeat) Cache::store(a, shape, raw.data(), raw.size());
    REQUIRE(eventually([](auto stats) { return idle(stats); }));
    CHECK(Cache::snapshot().writes == first.writes);
    CHECK(Cache::snapshot().duplicates > first.duplicates);
    storeAndWait(b, shape, raw);
    storeAndWait(c, shape, raw);
    const auto stats = Cache::snapshot();
    CHECK(stats.residentBytes + stats.reservedBytes <= file_bytes * 2);
    CHECK(stats.entries == 2);
    CHECK(stats.evictions >= 1);
    CHECK(cacheFiles(directory) == 2);
    unsigned hits = 0;
    for (auto key : {a, b, c})
    {
        auto out = std::vector<std::uint8_t>(raw.size(), 0xa5);
        if (Cache::load(key, shape, out.data(), out.size())) { ++hits; CHECK(out == raw); }
    }
    CHECK(hits == 2);
}

TEST_CASE_METHOD(Fixture, "The 64 MiB prepared payload limit permits a complete 4096 RGBA base plus header",
                 "[image][prepared-cache][payload-bound]")
{
    start(Cache::MaxEntryPayloadBytes + HeaderBytes);
    Cache::AccessScope allowed(true);
    const Cache::Geometry shape{4096, 4096, 4, 0};
    const auto key = keyFor(shape);
    auto expected = rawPixels(shape);
    REQUIRE(expected.size() == Cache::MaxEntryPayloadBytes);
    storeAndWait(key, shape, expected);
    CHECK(fs::file_size(fileFor(directory, key)) == Cache::MaxEntryPayloadBytes + HeaderBytes);
    std::vector<std::uint8_t> actual(expected.size(), 0xa5);
    REQUIRE(Cache::load(key, shape, actual.data(), actual.size()));
    CHECK(actual == expected);
    const auto input = encoded();
    CHECK_FALSE(Cache::makeKey(input.data(), input.size(), "codec", {4097, 4096, 4, 0}).has_value());
}

TEST_CASE_METHOD(Fixture, "Prepared entries survive shutdown and reopen with no retained active credits",
                 "[image][prepared-cache][lifecycle]")
{
    start();
    Cache::AccessScope allowed(true);
    const Cache::Geometry shape{17, 9, 3, 1};
    const auto key = keyFor(shape);
    const auto raw = rawPixels(shape);
    storeAndWait(key, shape, raw);
    const auto path = fileFor(directory, key);
    Cache::shutdown();
    const auto stopped = Cache::snapshot();
    CHECK(stopped.queuedBytes == 0);
    CHECK(stopped.transientBytes == 0);
    CHECK(stopped.activeReads == 0);
    CHECK(stopped.activeWrites == 0);
    CHECK(stopped.copyingWrites == 0);
    CHECK(stopped.activeJobs == 0);
    REQUIRE(fs::exists(path));
    start();
    std::vector<std::uint8_t> output(raw.size(), 0xa5);
    REQUIRE(Cache::load(key, shape, output.data(), output.size()));
    CHECK(output == raw);
}

TEST_CASE_METHOD(Fixture, "A held external prepared-cache lock fails closed without scanning or use",
                 "[image][prepared-cache][lock]")
{
    fs::create_directory(directory);
    TestFD lock{open((directory / ".alprepared.lock").c_str(), O_CREAT | O_RDWR, 0600)};
    REQUIRE(lock.value >= 0);
    REQUIRE(flock(lock.value, LOCK_EX | LOCK_NB) == 0);
    Cache::configure(directory.string(), 8 * MiB);
    const bool failed_closed = eventually([](auto stats) { return stats.errors > 0; });
    Cache::AccessScope allowed(true);
    const bool permitted = Cache::permitted();
    Cache::shutdown();
    flock(lock.value, LOCK_UN);
    CHECK(failed_closed);
    CHECK_FALSE(permitted);
}

TEST_CASE_METHOD(Fixture, "A disabled prepared cache preserves files until an explicit asynchronous purge",
                 "[image][prepared-cache][purge]")
{
    start();
    Cache::AccessScope allowed(true);
    const Cache::Geometry shape{17, 9, 4, 0};
    const auto key = keyFor(shape);
    const auto raw = rawPixels(shape);
    storeAndWait(key, shape, raw);
    const auto path = fileFor(directory, key);
    Cache::shutdown();
    start(0);
    REQUIRE(fs::exists(path));
    CHECK_FALSE(Cache::permitted());
    const auto purges = Cache::snapshot().purges;
    Cache::requestPurge();
    REQUIRE(eventually([&](auto stats) { return stats.purges > purges && !stats.purgePending && idle(stats); }));
    CHECK_FALSE(fs::exists(path));
    CHECK(cacheFiles(directory) == 0);
}

TEST_CASE_METHOD(Fixture, "Purge cancels an admitted store and cannot resurrect it after reopen",
                 "[image][prepared-cache][purge][concurrency]")
{
    start(32 * MiB);
    Cache::AccessScope allowed(true);
    const Cache::Geometry shape{1024, 1024, 4, 0};
    const auto key = keyFor(shape);
    const auto raw = rawPixels(shape);
    const auto before = Cache::snapshot();
    JoinedThread writer{std::thread([&] {
        Cache::AccessScope access(true);
        Cache::store(key, shape, raw.data(), raw.size());
    })};
    REQUIRE(eventually([&](auto stats) {
        return stats.copyingWrites || stats.queuedBytes || stats.activeWrites || stats.writes > before.writes;
    }));
    Cache::requestPurge();
    writer.thread.join();
    REQUIRE(eventually([&](auto stats) { return stats.purges > before.purges && !stats.purgePending && idle(stats); }));
    CHECK(cacheFiles(directory) == 0);
    Cache::shutdown();
    start(32 * MiB);
    CHECK(Cache::snapshot().entries == 0);
    auto output = std::vector<std::uint8_t>(raw.size(), 0xa5);
    const auto untouched = output;
    CHECK_FALSE(Cache::load(key, shape, output.data(), output.size()));
    CHECK(output == untouched);
}

TEST_CASE_METHOD(Fixture, "Concurrent reads eviction and shutdown preserve exact data or an unchanged miss buffer",
                 "[image][prepared-cache][concurrency]")
{
    const Cache::Geometry shape{128, 64, 4, 0};
    const auto file_bytes = fileSpan(shape);
    start(file_bytes);
    Cache::AccessScope allowed(true);
    const auto a = keyFor(shape, 1), b = keyFor(shape, 2);
    const auto raw = rawPixels(shape);
    storeAndWait(a, shape, raw);
    std::atomic<bool> begin{false}, correct{true};
    std::vector<JoinedThread> readers;
    readers.reserve(4);
    for (unsigned reader = 0; reader < 4; ++reader)
        readers.push_back({std::thread([&] {
            Cache::AccessScope access(true);
            while (!begin.load(std::memory_order_acquire)) std::this_thread::yield();
            for (unsigned repeat = 0; repeat < 32; ++repeat)
            {
                std::vector<std::uint8_t> output(raw.size(), 0xa5);
                const bool hit = Cache::load(a, shape, output.data(), output.size());
                const bool unchanged = std::all_of(output.begin(), output.end(), [](auto byte) { return byte == 0xa5; });
                if ((hit && output != raw) || (!hit && !unchanged)) correct = false;
            }
        })});
    begin.store(true, std::memory_order_release);
    Cache::store(b, shape, raw.data(), raw.size());
    Cache::shutdown();
    for (auto& reader : readers) reader.thread.join();
    CHECK(correct.load());
    const auto stopped = Cache::snapshot();
    CHECK(stopped.activeReads == 0);
    CHECK(stopped.activeWrites == 0);
    CHECK(stopped.queuedBytes == 0);
    CHECK(stopped.transientBytes == 0);
    CHECK(stopped.activeJobs == 0);
}

TEST_CASE_METHOD(Fixture, "Tiny stores retain a bounded pending-job population and settled shutdown statistics",
                 "[image][prepared-cache][pending-bound]")
{
    start(16 * MiB);
    Cache::AccessScope allowed(true);
    // The thin first image has a large padded product but a small raw copy.
    const Cache::Geometry thin{1, 16384, 3, 0};
    const auto thinRaw = rawPixels(thin);
    Cache::store(keyFor(thin, 1), thin, thinRaw.data(), thinRaw.size());
    const Cache::Geometry tiny{1, 1, 3, 0};
    const auto raw = rawPixels(tiny);
    for (unsigned index = 0; index < 512; ++index)
    {
        auto input = encoded();
        input[64] = std::uint8_t(index);
        input[65] = std::uint8_t(index >> 8);
        auto key = Cache::makeKey(input.data(), input.size(), "pending-job-bound", tiny);
        REQUIRE(key);
        Cache::store(*key, tiny, raw.data(), raw.size());
        const auto stats = Cache::snapshot();
        CHECK(stats.pendingWrites <= Cache::MaxPendingWrites);
        CHECK(stats.maxPendingWrites == Cache::MaxPendingWrites);
        CHECK(stats.queuedBytes <= Cache::MaxQueuedBytes);
        CHECK(stats.transientBytes <= Cache::MaxTransientBytes);
        Cache::Stats output;
        output.hits = 123456;
        if (!Cache::trySnapshot(output)) CHECK(output.hits == 123456);
    }
    const auto final = Cache::shutdown();
    CHECK(idle(final));
    CHECK(final.activeJobs == 0);
    CHECK_FALSE(final.enabled);
    CHECK_FALSE(final.ready);
    CHECK(final.maxPendingWrites == 256);
}

TEST_CASE_METHOD(Fixture, "Read recency survives a prepared-cache reopen",
                 "[image][prepared-cache][persisted-recency]")
{
    const Cache::Geometry shape{32, 16, 4, 0};
    start(fileSpan(shape) * 2);
    Cache::AccessScope allowed(true);
    const auto a = keyFor(shape, 1), b = keyFor(shape, 2), c = keyFor(shape, 3);
    const auto raw = rawPixels(shape);
    storeAndWait(a, shape, raw);
    storeAndWait(b, shape, raw);
    std::vector<std::uint8_t> output(raw.size());
    REQUIRE(Cache::load(a, shape, output.data(), output.size()));
    Cache::shutdown();
    start(fileSpan(shape) * 2);
    storeAndWait(c, shape, raw);
    CHECK(Cache::load(a, shape, output.data(), output.size()));
    CHECK_FALSE(Cache::load(b, shape, output.data(), output.size()));
    CHECK(Cache::load(c, shape, output.data(), output.size()));
}

TEST_CASE_METHOD(Fixture, "Migration purge isolates its directory from the currently configured owner",
                 "[image][prepared-cache][migration]")
{
    start();
    Cache::AccessScope allowed(true);
    const Cache::Geometry shape{17, 9, 3, 0};
    const auto key = keyFor(shape);
    const auto raw = rawPixels(shape);
    storeAndWait(key, shape, raw);
    Cache::shutdown();
    const auto old = directory;
    { std::ofstream marker(old / "unowned-marker"); marker << "untouched"; }
    directory = root / "new-derived";
    start();
    storeAndWait(key, shape, raw);
    REQUIRE(Cache::purgeDirectory(old.string()));
    CHECK(cacheFiles(old) == 0);
    CHECK(fs::exists(old / "unowned-marker"));
    CHECK_FALSE(Cache::purgeDirectory(directory.string())); // This live owner holds its own flock.
    std::vector<std::uint8_t> output(raw.size());
    REQUIRE(Cache::load(key, shape, output.data(), output.size()));
    CHECK(output == raw);
    CHECK(Cache::snapshot().ready);
    const auto absent = root / "absent-old-location";
    CHECK(Cache::purgeDirectory(absent.string()));
    CHECK_FALSE(fs::exists(absent));
}

TEST_CASE_METHOD(Fixture, "A restart with a smaller budget retains the most recent file regardless of enumeration order",
                 "[image][prepared-cache][persisted-recency][budget]")
{
    const Cache::Geometry shape{32, 16, 4, 0};
    start(fileSpan(shape) * 2);
    Cache::AccessScope allowed(true);
    const auto a = keyFor(shape, 1), b = keyFor(shape, 2);
    const auto raw = rawPixels(shape);
    storeAndWait(a, shape, raw);
    storeAndWait(b, shape, raw);
    Cache::shutdown();

    struct CloseDirectory
    {
        DIR* stream;
        ~CloseDirectory() { if (stream) closedir(stream); }
    };
    std::vector<fs::path> files;
    {
        CloseDirectory enumeration{opendir(directory.c_str())};
        REQUIRE(enumeration.stream);
        while (const auto* item = readdir(enumeration.stream))
        {
            const fs::path name(item->d_name);
            if (name.extension() == ".aptc") files.push_back(directory / name);
        }
    }
    REQUIRE(files.size() == 2);
    // Make the actual first directory entry newer. The old incremental scan
    // admitted it, then wrongly evicted it merely to admit the later old file.
    for (unsigned index = 0; index < files.size(); ++index)
    {
        const timespec times[2] = {{0, UTIME_OMIT},
            {index == 0 ? 1000000100 : 1000000000, 0}};
        TestFD fd{open(files[index].c_str(), O_RDONLY | O_CLOEXEC | O_NOFOLLOW)};
        REQUIRE(fd.value >= 0);
        REQUIRE(futimens(fd.value, times) == 0);
    }
    const auto recent = files.front() == fileFor(directory, a) ? a : b;
    const auto old = recent == a ? b : a;
    start(fileSpan(shape));
    CHECK(Cache::snapshot().entries == 1);
    CHECK(Cache::snapshot().residentBytes <= fileSpan(shape));
    std::vector<std::uint8_t> output(raw.size());
    REQUIRE(Cache::load(recent, shape, output.data(), output.size()));
    CHECK(output == raw);
    CHECK_FALSE(Cache::load(old, shape, output.data(), output.size()));
    CHECK(fs::exists(fileFor(directory, recent)));
    CHECK_FALSE(fs::exists(fileFor(directory, old)));
}
