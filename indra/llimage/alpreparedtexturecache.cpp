/**
 * @file alpreparedtexturecache.cpp
 * @brief Disposable, bounded prepared pixels with worker-only filesystem ownership.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "alpreparedtexturecache.h"

#include <CommonCrypto/CommonDigest.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/qos.h>
#include <fcntl.h>
#include <dirent.h>
#include <pthread.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <chrono>
#include <cstring>
#include <deque>
#include <limits>
#include <memory>
#include <mutex>
#include <thread>
#include <stdexcept>
#include <utility>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace ALPreparedTextureCache
{
namespace
{
constexpr std::size_t HeaderBytes = 256;
constexpr std::uint32_t Version = 1;
constexpr std::uint64_t MaxScanNames = 65536;
constexpr char Suffix[] = ".aptc";
constexpr char LockName[] = ".alprepared.lock";
constexpr std::uint8_t Magic[8] = {'A','L','P','T','C','0','0','1'};
using Digest = std::array<std::uint8_t, 32>;
using Header = std::array<std::uint8_t, HeaderBytes>;
thread_local bool accessAllowed = false;

struct Layout
{
    std::uint64_t raw = 0, pitch = 0, payload = 0, file = 0;
};

bool layout(Geometry g, Layout& out) noexcept
{
    if (!g.width || !g.height || g.width > 16384 || g.height > 16384 ||
        (g.components != 3 && g.components != 4) || g.discard > 31) return false;
    out.pitch = (std::uint64_t(g.width) * 4 + 255) & ~std::uint64_t(255);
    out.payload = out.pitch * g.height;
    out.raw = std::uint64_t(g.width) * g.height * g.components;
    out.file = HeaderBytes + out.payload;
    return out.payload <= MaxEntryPayloadBytes;
}

bool sameGeometry(Geometry a, Geometry b) noexcept
{
    return a.width == b.width && a.height == b.height &&
        a.components == b.components && a.discard == b.discard;
}

Digest digest(const void* bytes, std::size_t size) noexcept
{
    Digest result{};
    CC_SHA256(bytes, static_cast<CC_LONG>(size), result.data());
    return result;
}

void put32(std::uint8_t* p, std::uint32_t value) noexcept
{
    for (unsigned i = 0; i < 4; ++i) p[i] = std::uint8_t(value >> (i * 8));
}
void put64(std::uint8_t* p, std::uint64_t value) noexcept
{
    for (unsigned i = 0; i < 8; ++i) p[i] = std::uint8_t(value >> (i * 8));
}
std::uint32_t get32(const std::uint8_t* p) noexcept
{
    std::uint32_t value = 0;
    for (unsigned i = 0; i < 4; ++i) value |= std::uint32_t(p[i]) << (i * 8);
    return value;
}
std::uint64_t get64(const std::uint8_t* p) noexcept
{
    std::uint64_t value = 0;
    for (unsigned i = 0; i < 8; ++i) value |= std::uint64_t(p[i]) << (i * 8);
    return value;
}

Header header(Key key, Geometry geometry, Layout bytes, Digest payload) noexcept
{
    Header out{};
    std::copy(std::begin(Magic), std::end(Magic), out.begin());
    put32(out.data() + 8, Version);
    put32(out.data() + 12, HeaderBytes);
    put32(out.data() + 16, geometry.width);
    put32(out.data() + 20, geometry.height);
    out[24] = geometry.components;
    out[25] = geometry.discard;
    out[26] = 1; // Bottom-up straight RGBA8, original RGB alpha is exactly 255.
    out[27] = 1; // Transform version; no gamma or premultiply conversion.
    put64(out.data() + 32, bytes.pitch);
    put64(out.data() + 40, bytes.payload);
    put64(out.data() + 48, bytes.raw);
    std::copy(key.bytes.begin(), key.bytes.end(), out.begin() + 56);
    std::copy(payload.begin(), payload.end(), out.begin() + 88);
    const auto checksum = digest(out.data(), out.size());
    std::copy(checksum.begin(), checksum.end(), out.begin() + 120);
    return out;
}

bool decodeHeader(const Header& in, Key& key, Geometry& geometry,
                  Layout& bytes, Digest& payload) noexcept
{
    geometry = {get32(in.data() + 16), get32(in.data() + 20), in[24], in[25]};
    if (!layout(geometry, bytes)) return false;
    std::copy_n(in.begin() + 56, key.bytes.size(), key.bytes.begin());
    std::copy_n(in.begin() + 88, payload.size(), payload.begin());
    // Rebuilding checks version, flags, padding, span, key and header checksum.
    return in == header(key, geometry, bytes, payload);
}

std::string filename(Key key)
{
    static constexpr char Hex[] = "0123456789abcdef";
    std::string name(64, '0');
    for (std::size_t i = 0; i < key.bytes.size(); ++i)
    {
        name[i * 2] = Hex[key.bytes[i] >> 4];
        name[i * 2 + 1] = Hex[key.bytes[i] & 15];
    }
    name += Suffix;
    return name;
}

bool parseName(const char* name, Key& key, bool& temporary) noexcept
{
    const std::size_t size = std::strlen(name);
    temporary = size == 73 && std::memcmp(name + 64, ".aptc.tmp", 9) == 0;
    if (!temporary && !(size == 69 && std::memcmp(name + 64, Suffix, 5) == 0)) return false;
    for (std::size_t i = 0; i < key.bytes.size(); ++i)
    {
        auto hex = [](char c) -> int
        {
            if (c >= '0' && c <= '9') return c - '0';
            if (c >= 'a' && c <= 'f') return c - 'a' + 10;
            return -1;
        };
        const int hi = hex(name[i * 2]), lo = hex(name[i * 2 + 1]);
        if (hi < 0 || lo < 0) return false;
        key.bytes[i] = std::uint8_t((hi << 4) | lo);
    }
    return true;
}

struct KeyHash
{
    std::size_t operator()(const Key& key) const noexcept
    {
        std::size_t value = 0;
        for (std::size_t i = 0; i < sizeof(value); ++i) value = value * 131 + key.bytes[i];
        return value;
    }
};

struct FD
{
    int value = -1;
    explicit FD(int descriptor = -1) noexcept : value(descriptor) {}
    ~FD() { if (value >= 0) ::close(value); }
    FD(const FD&) = delete;
    FD& operator=(const FD&) = delete;
    int release() noexcept { const int result = value; value = -1; return result; }
};

bool readAll(int fd, void* bytes, std::size_t size, std::uint64_t offset) noexcept
{
    auto* out = static_cast<std::uint8_t*>(bytes);
    while (size)
    {
        const auto count = ::pread(fd, out, size, static_cast<off_t>(offset));
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) return false;
        out += count; size -= static_cast<std::size_t>(count); offset += count;
    }
    return true;
}

bool writeAll(int fd, const void* bytes, std::size_t size) noexcept
{
    const auto* in = static_cast<const std::uint8_t*>(bytes);
    while (size)
    {
        const auto count = ::write(fd, in, size);
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) return false;
        in += count; size -= static_cast<std::size_t>(count);
    }
    return true;
}

struct Entry
{
    Key key;
    Geometry geometry;
    Layout bytes;
    dev_t device = 0;
    ino_t inode = 0;
    std::uint64_t touched = 0;
    std::mutex touchMutex;
    std::uint32_t pins = 0;
    bool retired = false;
};
struct Job
{
    Key key;
    Geometry geometry;
    Layout bytes;
    std::uint64_t epoch = 0;
    std::vector<std::uint8_t> raw;
};
struct State
{
    std::mutex mutex;
    std::condition_variable changed;
    std::atomic<std::uint64_t> wake{0};
    std::atomic<bool> purgeSignal{false}, running{false};
    void signal() noexcept
    {
        wake.fetch_add(1, std::memory_order_release); wake.notify_all(); changed.notify_all();
    }
    std::string directory;
    Stats stats;
    bool stopping = false, failed = false, initialized = false, purge = false;
    std::uint64_t epoch = 1, clock = 0;
    int directoryFD = -1, lockFD = -1;
    std::unordered_map<Key, std::shared_ptr<Entry>, KeyHash> entries;
    std::unordered_set<Key, KeyHash> pending;
    std::deque<std::shared_ptr<Job>> queue;
    std::thread owner;
};
std::mutex lifecycleMutex;
std::shared_ptr<State> current;

std::shared_ptr<State> state() noexcept
{
    return std::atomic_load_explicit(&current, std::memory_order_acquire);
}

std::uint64_t wallTime() noexcept
{
    const auto value = std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    return value > 0 ? static_cast<std::uint64_t>(value) : 1;
}
std::uint64_t modificationTime(const struct stat& status) noexcept
{
    if (status.st_mtimespec.tv_sec < 0 || status.st_mtimespec.tv_nsec < 0 ||
        static_cast<std::uint64_t>(status.st_mtimespec.tv_sec) >
            (std::numeric_limits<std::uint64_t>::max() - 999999999) / 1000000000) return 0;
    return static_cast<std::uint64_t>(status.st_mtimespec.tv_sec) * 1000000000 +
        static_cast<std::uint64_t>(status.st_mtimespec.tv_nsec);
}
bool persistTime(int fd, std::uint64_t value) noexcept
{
    const timespec times[2] = {{0, UTIME_OMIT},
        {static_cast<time_t>(value / 1000000000), static_cast<long>(value % 1000000000)}};
    return ::futimens(fd, times) == 0;
}
std::uint64_t touchLocked(State& s) noexcept
{
    const auto incremented = s.clock == std::numeric_limits<std::uint64_t>::max() ? s.clock : s.clock + 1;
    s.clock = std::max(incremented, wallTime());
    return s.clock;
}

void failLocked(State& s) noexcept
{
    ++s.stats.errors;
    s.failed = true;
    s.stats.ready = false;
    s.stats.enabled = false;
    s.signal();
}

// Only names generated by this owner are ever unlinked. Never follow a symlink.
bool unlinkName(State& s, const std::string& name) noexcept
{
    if (::unlinkat(s.directoryFD, name.c_str(), 0) == 0 || errno == ENOENT) return true;
    return false;
}

bool retireLocked(State& s, std::shared_ptr<Entry> entry, bool eviction)
{
    if (entry->retired) return true;
    const auto name = filename(entry->key);
    struct stat status{};
    if (::fstatat(s.directoryFD, name.c_str(), &status, AT_SYMLINK_NOFOLLOW) == 0)
    {
        if (status.st_dev != entry->device || status.st_ino != entry->inode)
        {
            // An unaccounted external replacement cannot acquire disk credits.
            failLocked(s);
            return false;
        }
        if (!unlinkName(s, name)) { failLocked(s); return false; }
    }
    else if (errno != ENOENT) { failLocked(s); return false; }
    entry->retired = true;
    const auto found = s.entries.find(entry->key);
    if (found != s.entries.end() && found->second == entry) s.entries.erase(found);
    if (!entry->pins) s.stats.residentBytes -= entry->bytes.file;
    s.stats.entries = s.entries.size();
    if (eviction) ++s.stats.evictions;
    return true;
}

bool roomLocked(State& s, std::uint64_t required)
{
    if (required > s.stats.budgetBytes) return false;
    while (s.stats.residentBytes + s.stats.reservedBytes > s.stats.budgetBytes - required ||
           s.entries.size() >= MaxEntries)
    {
        std::shared_ptr<Entry> oldest;
        for (const auto& pair : s.entries)
            if (!pair.second->pins && (!oldest || pair.second->touched < oldest->touched)) oldest = pair.second;
        // Pinned, unlinked generations keep their credits until read retirement.
        if (!oldest || !retireLocked(s, oldest, true)) return false;
    }
    return true;
}

// Walk every directory component with O_NOFOLLOW; creation happens only on owner.
int openDirectory(const std::string& path, bool create)
{
    if (path.empty() || path.front() != '/' || path.find('\0') != std::string::npos || path.size() > 4096) { errno = EINVAL; return -1; }
    FD parent(::open("/", O_RDONLY | O_DIRECTORY | O_CLOEXEC));
    if (parent.value < 0) return -1;
    std::size_t start = 1;
    while (start < path.size())
    {
        const auto end = path.find('/', start);
        const auto part = path.substr(start, end == std::string::npos ? std::string::npos : end - start);
        start = end == std::string::npos ? path.size() : end + 1;
        if (part.empty()) continue;
        if (part == "." || part == "..") { errno = EINVAL; return -1; }
        int next = ::openat(parent.value, part.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW);
        if (next < 0 && errno == ENOENT && create)
        {
            if (::mkdirat(parent.value, part.c_str(), 0700) != 0 && errno != EEXIST) return -1;
            next = ::openat(parent.value, part.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW);
        }
        if (next < 0) return -1;
        ::close(parent.value); parent.value = next;
    }
    struct stat status{};
    if (::fstat(parent.value, &status) != 0) return -1;
    if (status.st_uid != ::geteuid() || (status.st_mode & 0022)) { errno = EACCES; return -1; }
    return parent.release();
}

bool openOwner(State& s, bool create)
{
    s.directoryFD = openDirectory(s.directory, create);
    if (s.directoryFD < 0) return !create && errno == ENOENT;
    s.lockFD = ::openat(s.directoryFD, LockName, O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK, 0600);
    struct stat status{};
    if (s.lockFD < 0 || ::fstat(s.lockFD, &status) != 0 || !S_ISREG(status.st_mode) ||
        status.st_nlink != 1 || status.st_uid != ::geteuid() || (status.st_mode & 0022) ||
        ::flock(s.lockFD, LOCK_EX | LOCK_NB) != 0) return false;
    s.initialized = true;
    return true;
}

void closeOwner(State& s) noexcept
{
    if (s.lockFD >= 0) { ::close(s.lockFD); s.lockFD = -1; }
    if (s.directoryFD >= 0) { ::close(s.directoryFD); s.directoryFD = -1; }
    s.initialized = false;
}

struct Directory
{
    DIR* stream = nullptr;
    explicit Directory(int fd)
    {
        const int duplicate = ::openat(fd, ".", O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW);
        if (duplicate >= 0) { stream = ::fdopendir(duplicate); if (!stream) ::close(duplicate); }
    }
    ~Directory() { if (stream) ::closedir(stream); }
};

struct ScanCandidate
{
    Key key;
    Geometry geometry;
    Layout bytes;
    dev_t device = 0;
    ino_t inode = 0;
    std::uint64_t touched = 0;
};
constexpr std::uint64_t MaxScanMetadataBytes = 8ULL * 1024 * 1024;
constexpr std::uint64_t MaxScanCandidates =
    std::min<std::uint64_t>(MaxScanNames, MaxScanMetadataBytes / sizeof(ScanCandidate));
static_assert(MaxScanCandidates > 0);

bool scan(State& s)
{
    Directory directory(s.directoryFD);
    if (!directory.stream) return false;
    // Reserve the fixed metadata ceiling once: no payloads or unbounded vector
    // growth are needed to select restart survivors independently of readdir.
    std::vector<ScanCandidate> candidates;
    candidates.reserve(static_cast<std::size_t>(MaxScanCandidates));
    std::uint64_t count = 0;
    for (;;)
    {
        errno = 0;
        auto* item = ::readdir(directory.stream);
        if (!item) { if (errno) return false; break; }
        if (++count > MaxScanNames) return false;
        {
            std::lock_guard lock(s.mutex);
            if (s.stopping || s.failed || s.purge || s.purgeSignal.load(std::memory_order_acquire)) return true;
        }
        Key nameKey; bool temporary = false;
        if (!parseName(item->d_name, nameKey, temporary)) continue;
        const std::string name(item->d_name);
        if (temporary) { if (!unlinkName(s, name)) return false; continue; }
        struct stat listed{};
        if (::fstatat(s.directoryFD, name.c_str(), &listed, AT_SYMLINK_NOFOLLOW) != 0) return false;
        if (!S_ISREG(listed.st_mode) || listed.st_nlink != 1 || listed.st_uid != ::geteuid())
        {
            if (!unlinkName(s, name)) return false;
            std::lock_guard lock(s.mutex); ++s.stats.rejected;
            continue;
        }
        FD fd(::openat(s.directoryFD, name.c_str(), O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK));
        Header bytes{}; Key key; Geometry geometry; Layout shape; Digest checksum{};
        struct stat opened{};
        const bool valid = S_ISREG(listed.st_mode) && listed.st_nlink == 1 && listed.st_uid == ::geteuid() &&
            fd.value >= 0 && ::fstat(fd.value, &opened) == 0 && listed.st_dev == opened.st_dev &&
            listed.st_ino == opened.st_ino && readAll(fd.value, bytes.data(), bytes.size(), 0) &&
            decodeHeader(bytes, key, geometry, shape, checksum) && key == nameKey &&
            opened.st_size >= 0 && std::uint64_t(opened.st_size) == shape.file;
        if (!valid)
        {
            if (!unlinkName(s, name)) return false;
            std::lock_guard lock(s.mutex); ++s.stats.rejected;
            continue;
        }
        if (candidates.size() >= MaxScanCandidates) return false;
        candidates.push_back({key, geometry, shape, opened.st_dev, opened.st_ino, modificationTime(opened)});
    }
    std::sort(candidates.begin(), candidates.end(), [](const auto& a, const auto& b)
    {
        if (a.touched != b.touched) return a.touched > b.touched;
        return a.key.bytes < b.key.bytes;
    });
    for (const auto& candidate : candidates)
    {
        std::lock_guard lock(s.mutex);
        if (s.stopping || s.failed || s.purge || s.purgeSignal.load(std::memory_order_acquire)) return true;
        // Newest candidates have already been admitted. Never evict one to
        // replace it with an older candidate solely because it appeared later.
        if (candidate.bytes.file > s.stats.budgetBytes || s.entries.size() >= MaxEntries ||
            s.stats.residentBytes + s.stats.reservedBytes > s.stats.budgetBytes - candidate.bytes.file)
        {
            if (!unlinkName(s, filename(candidate.key))) return false;
            ++s.stats.rejected; ++s.stats.evictions;
            continue;
        }
        auto entry = std::make_shared<Entry>();
        entry->key = candidate.key; entry->geometry = candidate.geometry; entry->bytes = candidate.bytes;
        entry->device = candidate.device; entry->inode = candidate.inode; entry->touched = candidate.touched;
        s.clock = std::max(s.clock, entry->touched);
        const auto inserted = s.entries.emplace(entry->key, entry);
        if (!inserted.second) return false;
        s.stats.residentBytes += entry->bytes.file;
        s.stats.entries = s.entries.size();
    }
    return true;
}

// Purge scans names, not payloads. Symlinks with our exact owned filename are unlinked, never followed.
bool purgeFiles(State& s)
{
    if (s.directoryFD < 0) return true;
    {
        std::lock_guard lock(s.mutex);
        while (!s.entries.empty())
            if (!retireLocked(s, s.entries.begin()->second, false)) return false;
    }
    Directory directory(s.directoryFD);
    if (!directory.stream) return false;
    std::uint64_t count = 0;
    for (;;)
    {
        errno = 0; auto* item = ::readdir(directory.stream);
        if (!item) return errno == 0;
        if (++count > MaxScanNames) return false;
        Key key; bool temporary = false;
        if (parseName(item->d_name, key, temporary) && !unlinkName(s, item->d_name)) return false;
    }
}

void discardOne(State& s, std::shared_ptr<Job> job)
{
    // Actual memory goes away before its credit can be reused.
    const Key key = job->key; const auto raw = job->bytes.raw;
    job.reset();
    std::lock_guard lock(s.mutex);
    s.stats.queuedBytes -= raw; s.stats.transientBytes -= raw;
    s.pending.erase(key); s.stats.pendingWrites = s.pending.size();
    s.signal();
}

void process(State& s, const std::shared_ptr<Job>& job)
{
    bool memory = false, disk = false, temporaryExists = false, published = false;
    const std::string name = filename(job->key), temporary = name + ".tmp";
    try
    {
        {
            std::lock_guard lock(s.mutex);
            if (s.stopping || s.failed || s.purge || s.purgeSignal.load(std::memory_order_acquire) || job->epoch != s.epoch) return;
            if (job->bytes.payload > MaxTransientBytes - s.stats.transientBytes || !roomLocked(s, job->bytes.file))
            { ++s.stats.rejected; return; }
            s.stats.transientBytes += job->bytes.payload; memory = true;
            s.stats.reservedBytes += job->bytes.file; disk = true;
        }
        {
            std::vector<std::uint8_t> rgba(static_cast<std::size_t>(job->bytes.payload), 0);
            for (std::uint32_t y = 0; y < job->geometry.height; ++y)
            {
                const auto* source = job->raw.data() + std::size_t(y) * job->geometry.width * job->geometry.components;
                auto* target = rgba.data() + std::size_t(y) * job->bytes.pitch;
                for (std::uint32_t x = 0; x < job->geometry.width; ++x)
                {
                    target[x * 4] = source[x * job->geometry.components];
                    target[x * 4 + 1] = source[x * job->geometry.components + 1];
                    target[x * 4 + 2] = source[x * job->geometry.components + 2];
                    target[x * 4 + 3] = job->geometry.components == 3 ? 255 : source[x * 4 + 3];
                }
            }
            const auto payload = digest(rgba.data(), rgba.size());
            const auto metadata = header(job->key, job->geometry, job->bytes, payload);
            FD fd(::openat(s.directoryFD, temporary.c_str(), O_CREAT | O_EXCL | O_WRONLY | O_CLOEXEC | O_NOFOLLOW, 0600));
            if (fd.value < 0) throw std::runtime_error("prepared temporary open");
            temporaryExists = true;
            if (!writeAll(fd.value, metadata.data(), metadata.size()) || !writeAll(fd.value, rgba.data(), rgba.size()) ||
                ::fsync(fd.value) != 0) throw std::runtime_error("prepared write");
            struct stat status{};
            if (::fstat(fd.value, &status) != 0 || status.st_size < 0 || std::uint64_t(status.st_size) != job->bytes.file)
                throw std::runtime_error("prepared span");
            auto entry = std::make_shared<Entry>();
            entry->key = job->key; entry->geometry = job->geometry; entry->bytes = job->bytes;
            entry->device = status.st_dev; entry->inode = status.st_ino;
            entry->touched = wallTime();
            if (!persistTime(fd.value, entry->touched)) { std::lock_guard lock(s.mutex); ++s.stats.errors; }
            {
                std::lock_guard lock(s.mutex);
                if (!s.stopping && !s.failed && !s.purge && !s.purgeSignal.load(std::memory_order_acquire) && job->epoch == s.epoch)
                {
                    // Reserve the index node before the atomic file handoff.
                    s.clock = std::max(s.clock, entry->touched);
                    const auto inserted = s.entries.emplace(job->key, entry);
                    if (!inserted.second) throw std::runtime_error("prepared duplicate generation");
                    if (::renameat(s.directoryFD, temporary.c_str(), s.directoryFD, name.c_str()) != 0)
                    { s.entries.erase(inserted.first); throw std::runtime_error("prepared rename"); }
                    temporaryExists = false; published = true;
                    s.stats.reservedBytes -= job->bytes.file; disk = false;
                    s.stats.residentBytes += job->bytes.file; s.stats.entries = s.entries.size();
                    ++s.stats.writes; s.stats.writeBytes += job->bytes.file;
                }
            }
            if (published && ::fsync(s.directoryFD) != 0)
            { std::lock_guard lock(s.mutex); ++s.stats.errors; }
        }
    }
    catch (...)
    {
        std::lock_guard lock(s.mutex); ++s.stats.errors;
    }
    if (temporaryExists && !unlinkName(s, temporary))
    {
        std::lock_guard lock(s.mutex);
        // Keep a conservative charge for an orphan and stop adding files.
        if (disk) { s.stats.reservedBytes -= job->bytes.file; s.stats.residentBytes += job->bytes.file; disk = false; }
        failLocked(s);
    }
    std::lock_guard lock(s.mutex);
    if (memory) s.stats.transientBytes -= job->bytes.payload;
    if (disk) s.stats.reservedBytes -= job->bytes.file;
}

void runJob(State& s, std::shared_ptr<Job> job)
{
    const Key key = job->key;
    const auto raw = job->bytes.raw;
    try { process(s, job); }
    catch (...) { std::lock_guard lock(s.mutex); ++s.stats.errors; }
    job.reset();
    std::lock_guard lock(s.mutex);
    s.stats.activeWrites = 0;
    s.stats.queuedBytes -= raw; s.stats.transientBytes -= raw;
    s.pending.erase(key); s.stats.pendingWrites = s.pending.size(); s.signal();
}

void run(const std::shared_ptr<State>& shared) noexcept
{
    State& s = *shared;
    (void)::pthread_set_qos_class_self_np(QOS_CLASS_UTILITY, 0);
    try
    {
        for (;;)
        {
            const auto observedWake = s.wake.load(std::memory_order_acquire);
            std::shared_ptr<Job> job;
            bool purge = false, initialize = false;
            {
                std::unique_lock lock(s.mutex);
                if (s.purgeSignal.exchange(false, std::memory_order_acq_rel))
                {
                    ++s.epoch; s.purge = true; s.stats.purgePending = true; s.stats.ready = false;
                }
                if ((s.stopping || s.failed || s.purge || s.purgeSignal.load(std::memory_order_acquire)) && !s.queue.empty())
                {
                    job = std::move(s.queue.front()); s.queue.pop_front();
                    lock.unlock(); discardOne(s, std::move(job)); continue;
                }
                if (s.stopping || s.failed)
                {
                    s.changed.wait(lock, [&] { return !s.stats.activeReads && !s.stats.copyingWrites; });
                    break;
                }
                if (s.purge)
                {
                    s.changed.wait(lock, [&] { return !s.stats.copyingWrites || s.stopping; });
                    if (s.stopping) continue;
                    purge = true;
                }
                else if (!s.initialized && s.stats.budgetBytes) initialize = true;
                else if (!s.queue.empty())
                {
                    job = std::move(s.queue.front()); s.queue.pop_front(); s.stats.activeWrites = 1;
                }
                else { lock.unlock(); s.wake.wait(observedWake, std::memory_order_acquire); continue; }
            }
            if (purge)
            {
                bool okay = true;
                if (!s.initialized) okay = openOwner(s, s.stats.budgetBytes != 0);
                if (okay) okay = purgeFiles(s);
                std::lock_guard lock(s.mutex);
                s.purge = false; s.stats.purgePending = false;
                if (!okay) failLocked(s);
                else
                {
                    ++s.stats.purges;
                    s.stats.enabled = s.stats.budgetBytes != 0;
                    s.stats.ready = s.stats.enabled && s.initialized && !s.stopping && !s.purgeSignal.load(std::memory_order_acquire);
                }
                if (!s.stats.budgetBytes) closeOwner(s);
                s.signal();
            }
            else if (initialize)
            {
                bool okay = openOwner(s, true);
                if (okay) okay = scan(s);
                std::lock_guard lock(s.mutex);
                if (!okay) failLocked(s);
                else if (!s.purge && !s.stopping && !s.purgeSignal.load(std::memory_order_acquire)) s.stats.ready = true;
                s.signal();
            }
            else if (job)
            {
                runJob(s, std::move(job));
            }
        }
    }
    catch (...)
    {
        std::unique_lock lock(s.mutex); failLocked(s);
        while (!s.queue.empty())
        {
            auto job = std::move(s.queue.front()); s.queue.pop_front();
            lock.unlock(); discardOne(s, std::move(job)); lock.lock();
        }
        s.changed.wait(lock, [&] { return !s.stats.activeReads && !s.stats.copyingWrites; });
    }
    closeOwner(s);
    std::lock_guard lock(s.mutex);
    s.stats.ready = false; s.stats.enabled = false; s.stats.purgePending = false;
    s.purgeSignal.store(false, std::memory_order_release); s.running.store(false, std::memory_order_release);
}

void stop(const std::shared_ptr<State>& s)
{
    if (!s) return;
    s->running.store(false, std::memory_order_release);
    {
        std::lock_guard lock(s->mutex);
        s->stopping = true; ++s->epoch; s->stats.ready = false; s->stats.enabled = false;
        s->signal();
    }
    if (s->owner.joinable()) s->owner.join();
}

struct CopyReservation
{
    std::shared_ptr<State> owner;
    Key key;
    std::uint64_t bytes = 0;
    bool armed = true;
    ~CopyReservation() noexcept
    {
        if (!armed) return;
        try
        {
            std::lock_guard lock(owner->mutex);
            owner->stats.queuedBytes -= bytes; owner->stats.transientBytes -= bytes;
            --owner->stats.copyingWrites; owner->pending.erase(key);
            owner->stats.pendingWrites = owner->pending.size(); owner->signal();
        }
        catch (...) {}
    }
};

struct ReadLease
{
    std::shared_ptr<State> owner;
    std::shared_ptr<Entry> entry;
    int fd = -1;
    ~ReadLease() noexcept
    {
        if (fd >= 0) ::close(fd);
        try
        {
            std::lock_guard lock(owner->mutex);
            --entry->pins; --owner->stats.activeReads; owner->stats.transientBytes -= entry->bytes.payload;
            if (entry->retired && !entry->pins) owner->stats.residentBytes -= entry->bytes.file;
            owner->signal();
        }
        catch (...) {}
    }
};

struct ExitGuard { ~ExitGuard() { shutdown(); } } exitGuard;
}

AccessScope::AccessScope(bool allowed) noexcept : mPrevious(accessAllowed) { accessAllowed = allowed; }
AccessScope::~AccessScope() noexcept { accessAllowed = mPrevious; }

void configure(const std::string& directory, std::uint64_t budgetBytes, bool purgeOnStart) noexcept
{
    try
    {
        std::lock_guard lifecycle(lifecycleMutex);
        stop(state());
        auto next = std::make_shared<State>();
        next->directory = directory;
        next->stats.budgetBytes = std::min(budgetBytes, DefaultBudgetBytes);
        next->stats.enabled = next->stats.budgetBytes != 0;
        next->purge = purgeOnStart; next->stats.purgePending = purgeOnStart;
        next->running.store(true, std::memory_order_release);
        std::atomic_store_explicit(&current, next, std::memory_order_release);
        try { next->owner = std::thread([next] { run(next); }); }
        catch (...) { std::lock_guard lock(next->mutex); next->purge = false; next->stats.purgePending = false; next->running.store(false, std::memory_order_release); failLocked(*next); }
    }
    catch (...) {}
}

Stats shutdown() noexcept
{
    try
    {
        std::lock_guard lifecycle(lifecycleMutex);
        auto s = state(); stop(s); if (!s) return {};
        std::lock_guard lock(s->mutex);
        Stats result = s->stats;
        result.activeJobs = result.activeReads + result.activeWrites + result.copyingWrites;
        result.purgePending = result.purgePending || s->purgeSignal.load(std::memory_order_acquire);
        if (result.purgePending) result.ready = false;
        return result;
    }
    catch (...) { return {}; }
}

bool purgeDirectory(const std::string& directory) noexcept
{
    try
    {
        State isolated;
        isolated.directory = directory;
        struct Close { State& state; ~Close() { closeOwner(state); } } close{isolated};
        return openOwner(isolated, false) && purgeFiles(isolated);
    }
    catch (...) { return false; }
}

void requestPurge() noexcept
{
    // Atomic shared-owner capture and notification never wait for filesystem-backed state locks.
    auto s = state();
    if (!s || !s->running.load(std::memory_order_acquire)) return;
    s->purgeSignal.store(true, std::memory_order_release);
    s->signal();
}

Stats snapshot() noexcept
{
    try
    {
        auto s = state(); if (!s) return {};
        std::lock_guard lock(s->mutex);
        Stats result = s->stats;
        result.activeJobs = result.activeReads + result.activeWrites + result.copyingWrites;
        result.purgePending = result.purgePending || s->purgeSignal.load(std::memory_order_acquire);
        if (result.purgePending) result.ready = false;
        return result;
    }
    catch (...) { return {}; }
}

bool trySnapshot(Stats& output) noexcept
{
    try
    {
        auto s = state();
        if (!s) { output = {}; return true; }
        std::unique_lock stateLock(s->mutex, std::try_to_lock);
        if (!stateLock.owns_lock()) return false;
        Stats result = s->stats;
        result.activeJobs = result.activeReads + result.activeWrites + result.copyingWrites;
        result.purgePending = result.purgePending || s->purgeSignal.load(std::memory_order_acquire);
        if (result.purgePending) result.ready = false;
        output = result;
        return true;
    }
    catch (...) { return false; }
}

bool permitted() noexcept
{
    if (!accessAllowed) return false;
    try
    {
        auto s = state(); if (!s) return false;
        std::lock_guard lock(s->mutex);
        return s->stats.enabled && s->stats.ready && !s->stopping && !s->failed && !s->purge && !s->purgeSignal.load(std::memory_order_acquire);
    }
    catch (...) { return false; }
}

std::optional<Key> makeKey(const std::uint8_t* encoded, std::size_t encodedSize,
                          std::string_view codecIdentity, Geometry geometry) noexcept
{
    if (!permitted() || !encoded || !encodedSize || encodedSize > MaxEntryPayloadBytes ||
        codecIdentity.empty() || codecIdentity.size() > 4096) return std::nullopt;
    Layout bytes; if (!layout(geometry, bytes)) return std::nullopt;
    static constexpr char Domain[] = "Alchemy prepared pixels v1 bottom-up straightRGBA8 padded256";
    std::array<std::uint8_t, 26> fields{};
    put64(fields.data(), encodedSize); put64(fields.data() + 8, codecIdentity.size());
    put32(fields.data() + 16, geometry.width); put32(fields.data() + 20, geometry.height);
    fields[24] = geometry.components; fields[25] = geometry.discard;
    CC_SHA256_CTX hash;
    CC_SHA256_Init(&hash); CC_SHA256_Update(&hash, Domain, sizeof(Domain));
    CC_SHA256_Update(&hash, fields.data(), fields.size());
    CC_SHA256_Update(&hash, codecIdentity.data(), static_cast<CC_LONG>(codecIdentity.size()));
    CC_SHA256_Update(&hash, encoded, static_cast<CC_LONG>(encodedSize));
    Key result; CC_SHA256_Final(result.bytes.data(), &hash); return result;
}

bool load(Key key, Geometry geometry, std::uint8_t* raw, std::size_t rawSize) noexcept
{
    if (!permitted()) return false;
    bool copied = false;
    std::shared_ptr<State> admitted;
    try
    {
        auto s = state(); if (!s) return false;
        admitted = s;
        Layout shape;
        if (!raw || !layout(geometry, shape) || rawSize != shape.raw)
        { std::lock_guard lock(s->mutex); ++s->stats.rejected; ++s->stats.misses; return false; }
        std::shared_ptr<Entry> entry; int descriptor = -1; std::uint64_t epoch = 0;
        {
            std::lock_guard lock(s->mutex);
            if (!s->stats.ready || !s->stats.enabled || s->stopping || s->failed || s->purge || s->purgeSignal.load(std::memory_order_acquire))
            { ++s->stats.misses; return false; }
            const auto found = s->entries.find(key);
            if (found == s->entries.end()) { ++s->stats.misses; return false; }
            entry = found->second;
            if (!sameGeometry(entry->geometry, geometry) || shape.payload > MaxTransientBytes - s->stats.transientBytes)
            { ++s->stats.rejected; ++s->stats.misses; return false; }
            const auto name = filename(key);
            descriptor = ::openat(s->directoryFD, name.c_str(), O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
            struct stat status{};
            if (descriptor < 0 || ::fstat(descriptor, &status) != 0 || !S_ISREG(status.st_mode) ||
                status.st_nlink != 1 || status.st_dev != entry->device || status.st_ino != entry->inode ||
                status.st_size < 0 || std::uint64_t(status.st_size) != shape.file)
            {
                if (descriptor >= 0) ::close(descriptor);
                ++s->stats.errors; ++s->stats.misses; retireLocked(*s, entry, false); return false;
            }
            ++entry->pins; ++s->stats.activeReads; s->stats.transientBytes += shape.payload; epoch = s->epoch;
        }
        ReadLease lease{s, entry, descriptor};
        std::vector<std::uint8_t> rgba(static_cast<std::size_t>(shape.payload));
        Header metadata{}; Key storedKey; Geometry storedGeometry; Layout storedShape; Digest payload{};
        bool valid = readAll(descriptor, metadata.data(), metadata.size(), 0) &&
            decodeHeader(metadata, storedKey, storedGeometry, storedShape, payload) && storedKey == key &&
            sameGeometry(storedGeometry, geometry) && readAll(descriptor, rgba.data(), rgba.size(), HeaderBytes) &&
            digest(rgba.data(), rgba.size()) == payload;
        struct stat finished{};
        valid = valid && ::fstat(descriptor, &finished) == 0 && finished.st_size >= 0 &&
            std::uint64_t(finished.st_size) == shape.file;
        if (valid)
        {
            for (std::uint32_t y = 0; valid && y < geometry.height; ++y)
            {
                const auto* row = rgba.data() + std::size_t(y) * shape.pitch;
                if (geometry.components == 3)
                    for (std::uint32_t x = 0; x < geometry.width; ++x) if (row[x * 4 + 3] != 255) { valid = false; break; }
                for (std::uint64_t pad = std::uint64_t(geometry.width) * 4; valid && pad < shape.pitch; ++pad)
                    if (row[pad] != 0) valid = false;
            }
        }
        {
            std::lock_guard lock(s->mutex);
            s->stats.readBytes += shape.file;
            if (!valid)
            { ++s->stats.errors; ++s->stats.misses; retireLocked(*s, entry, false); return false; }
            if (s->stopping || s->failed || s->purge || s->purgeSignal.load(std::memory_order_acquire) || s->epoch != epoch)
            { ++s->stats.misses; return false; }
            entry->touched = touchLocked(*s);
        }
        // The generation check linearizes this admitted read. Purge may unlink its
        // old file now; this pinned, verified payload still safely completes.
        for (std::uint32_t y = 0; y < geometry.height; ++y)
        {
            const auto* source = rgba.data() + std::size_t(y) * shape.pitch;
            auto* target = raw + std::size_t(y) * geometry.width * geometry.components;
            if (geometry.components == 4) std::memcpy(target, source, std::size_t(geometry.width) * 4);
            else for (std::uint32_t x = 0; x < geometry.width; ++x)
            {
                target[x * 3] = source[x * 4]; target[x * 3 + 1] = source[x * 4 + 1]; target[x * 3 + 2] = source[x * 4 + 2];
            }
        }
        copied = true;
        {
            // Serialize only this entry's optional recency write. No filesystem
            // operation here holds the owner mutex used by main-frame telemetry.
            std::lock_guard touch(entry->touchMutex);
            std::uint64_t recency = 0;
            { std::lock_guard lock(s->mutex); recency = entry->touched; }
            if (!persistTime(descriptor, recency)) { std::lock_guard lock(s->mutex); ++s->stats.errors; }
        }
        { std::lock_guard lock(s->mutex); ++s->stats.hits; }
        return true;
    }
    catch (...)
    {
        if (!copied && admitted)
        {
            try { std::lock_guard lock(admitted->mutex); ++admitted->stats.errors; ++admitted->stats.misses; }
            catch (...) {}
        }
        return copied;
    }
}

void store(Key key, Geometry geometry, const std::uint8_t* raw, std::size_t rawSize) noexcept
{
    if (!permitted()) return;
    try
    {
        auto s = state(); if (!s) return;
        Layout shape;
        if (!raw || !layout(geometry, shape) || rawSize != shape.raw)
        { std::lock_guard lock(s->mutex); ++s->stats.rejected; return; }
        std::uint64_t epoch = 0;
        {
            std::lock_guard lock(s->mutex);
            if (!s->stats.ready || !s->stats.enabled || s->stopping || s->failed || s->purge || s->purgeSignal.load(std::memory_order_acquire))
            { ++s->stats.rejected; return; }
            if (s->entries.find(key) != s->entries.end() || s->pending.find(key) != s->pending.end())
            { ++s->stats.duplicates; return; }
            if (s->pending.size() >= MaxPendingWrites || shape.file > s->stats.budgetBytes || shape.raw > MaxQueuedBytes - s->stats.queuedBytes ||
                shape.raw > MaxTransientBytes - s->stats.transientBytes)
            { ++s->stats.rejected; return; }
            s->pending.insert(key); s->stats.pendingWrites = s->pending.size();
            s->stats.queuedBytes += shape.raw; s->stats.transientBytes += shape.raw; ++s->stats.copyingWrites;
            epoch = s->epoch;
        }
        CopyReservation reservation{s, key, shape.raw};
        auto job = std::make_shared<Job>();
        job->key = key; job->geometry = geometry; job->bytes = shape; job->epoch = epoch;
        job->raw.assign(raw, raw + rawSize);
        {
            std::lock_guard lock(s->mutex);
            if (s->stopping || s->failed || s->purge || s->purgeSignal.load(std::memory_order_acquire) || s->epoch != epoch) return;
            s->queue.push_back(std::move(job)); --s->stats.copyingWrites; reservation.armed = false;
            s->signal();
        }
    }
    catch (...)
    {
        try { auto s = state(); if (s) { std::lock_guard lock(s->mutex); ++s->stats.errors; } }
        catch (...) {}
    }
}
}
