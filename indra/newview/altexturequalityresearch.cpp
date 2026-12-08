/**
 * @file altexturequalityresearch.cpp
 * @brief Temporary bounded published-texture research; not a shipping feature.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "llviewerprecompiledheaders.h"
#include "altexturequalityresearch.h"
#include "llviewertexturelist.h"
#include "llviewertexture.h"
#include "llstartup.h"
#include "llagent.h"
#include "llappviewer.h"
#include "llviewerdisplay.h"
#include "llviewerregion.h"
#include "llworld.h"
#include "llenvironment.h"
#include "llversioninfo.h"
#include "../almetal/almetaldiagnostictelemetry.h"

#include <CommonCrypto/CommonDigest.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <fcntl.h>
#include <mutex>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <sys/qos.h>
#include <sys/stat.h>
#include <pthread.h>
#include <thread>
#include <unistd.h>
#include <vector>

namespace ALTextureQualityResearch
{
namespace
{
constexpr std::uint64_t Second = 1000000000;
constexpr std::uint64_t Duration = 300 * Second;
constexpr std::size_t MaxRows = 32768;
constexpr std::size_t MaxRecordBytes = 8 * 1024 * 1024;
constexpr std::size_t MaxQueuedBytes = 16 * 1024 * 1024;
constexpr std::size_t MaxQueuedRecords = 4;
constexpr std::uint64_t MaxFileBytes = 128 * 1024 * 1024;
constexpr std::uint64_t FooterReserve = 65536;
using Digest = std::array<unsigned char, CC_SHA256_DIGEST_LENGTH>;

enum Reason : unsigned
{
    Running, DurationEnded, Shutdown, TextureLimit = 10, DuplicateIdentity,
    RecordLimit, QueueFull, QueueContention, ObservationFailure, OutputFailure, FileLimit
};
const char* reasonName(unsigned reason) noexcept
{
    switch (reason)
    {
    case Running: return "running";
    case DurationEnded: return "duration_limit";
    case Shutdown: return "texture_list_shutdown";
    case TextureLimit: return "raw_texture_limit";
    case DuplicateIdentity: return "duplicate_hashed_identity";
    case RecordLimit: return "record_byte_limit";
    case QueueFull: return "writer_queue_limit";
    case QueueContention: return "writer_queue_contention";
    case ObservationFailure: return "observation_failure";
    case OutputFailure: return "output_failure";
    case FileLimit: return "file_byte_limit";
    default: return "unknown";
    }
}
std::uint64_t now() noexcept { return ALMetalDiagnosticTelemetry::machTimeNs(); }
std::uint64_t unixNs() noexcept
{
    const auto value = std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    return value > 0 ? static_cast<std::uint64_t>(value) : 0;
}
std::string hex(const Digest& digest)
{
    constexpr char digits[] = "0123456789abcdef";
    std::string result(64, '0');
    for (std::size_t i = 0; i < digest.size(); ++i)
    {
        result[i * 2] = digits[digest[i] >> 4]; result[i * 2 + 1] = digits[digest[i] & 15];
    }
    return result;
}
void integer(CC_SHA256_CTX& context, std::uint32_t value)
{
    const unsigned char bytes[4] = {static_cast<unsigned char>(value), static_cast<unsigned char>(value >> 8),
        static_cast<unsigned char>(value >> 16), static_cast<unsigned char>(value >> 24)};
    CC_SHA256_Update(&context, bytes, sizeof(bytes));
}
Digest identity(const LLViewerFetchedTexture& texture, S32 list_type)
{
    CC_SHA256_CTX context;
    CC_SHA256_Init(&context);
    constexpr char domain[] = "alchemy-issue68-texture-quality-identity-v1";
    CC_SHA256_Update(&context, domain, sizeof(domain));
    CC_SHA256_Update(&context, texture.getID().mData, UUID_BYTES);
    integer(context, static_cast<std::uint32_t>(list_type));
    Digest result{}; CC_SHA256_Final(result.data(), &context); return result;
}
Digest regionIdentity(std::string_view name)
{
    CC_SHA256_CTX context; CC_SHA256_Init(&context);
    constexpr char domain[] = "alchemy-issue68-texture-quality-region-v1";
    CC_SHA256_Update(&context, domain, sizeof(domain));
    CC_SHA256_Update(&context, name.data(), name.size());
    Digest result{}; CC_SHA256_Final(result.data(), &context); return result;
}

// Exact integer/bool observations, never a derived ready/not-ready verdict.
// All raw table entries enter this census before any downstream cohort filter.
struct Row
{
    Digest key{};
    // list type, fetch type, texture type, full width/height, desired discard,
    // published discard/components, boost, state/demand bits.
    std::array<std::int32_t, 10> values{};
    friend bool operator==(const Row& a, const Row& b) { return a.key == b.key && a.values == b.values; }
};
Digest censusDigest(const std::vector<Row>& rows)
{
    CC_SHA256_CTX context; CC_SHA256_Init(&context);
    constexpr char domain[] = "alchemy-issue68-texture-quality-census-v1";
    CC_SHA256_Update(&context, domain, sizeof(domain));
    for (const auto& row : rows)
    {
        CC_SHA256_Update(&context, row.key.data(), row.key.size());
        for (auto value : row.values) integer(context, static_cast<std::uint32_t>(value));
    }
    Digest result{}; CC_SHA256_Final(result.data(), &context); return result;
}
void append(std::string& line, std::string_view value)
{
    if (value.size() > MaxRecordBytes - line.size()) throw std::length_error("research record cap");
    line.append(value);
}
void number(std::string& line, std::int64_t value) { append(line, std::to_string(value)); }
void rowText(std::string& line, const Row& row)
{
    append(line, "[\""); append(line, hex(row.key)); append(line, "\"");
    for (auto value : row.values) { append(line, ","); number(line, value); }
    append(line, "]");
}
std::string quote(std::string_view value)
{
    std::string result = "\"";
    for (unsigned char c : value)
    {
        if (c == '\\' || c == '"') result += '\\';
        if (c < 32 || c > 126) result += '?'; else result += c;
    }
    return result + '"';
}
struct Tick
{
    std::uint64_t index = 0, begin = 0, end = 0;
    S32 startup = 0, teleport = 0, selected_environment = -1;
    bool has_region = false, disconnected = false, teleport_display = false;
    bool current_midday_known = false, current_midday = false;
    std::optional<Digest> region;
};
std::string deltaText(const Tick& tick, const std::vector<Row>& previous, const std::vector<Row>& rows)
{
    // Reserve for this delta, not the full maximum. An unchanged large cohort
    // needs only its census/digest line, while a large change remains capped.
    std::size_t estimated_bytes = 2048, prior = 0;
    for (const auto& row : rows)
    {
        while (prior < previous.size() && previous[prior].key < row.key)
        { estimated_bytes += 68; ++prior; }
        const bool present = prior < previous.size() && previous[prior].key == row.key;
        if (!present || !(previous[prior] == row)) estimated_bytes += 192;
        if (present) ++prior;
    }
    estimated_bytes += (previous.size() - prior) * 68;
    std::string line; line.reserve(std::min(estimated_bytes, MaxRecordBytes));
    append(line, "{\"event\":\"tick\",\"index\":"); number(line, tick.index);
    append(line, ",\"begin_mach_ns\":"); number(line, tick.begin);
    append(line, ",\"end_mach_ns\":"); number(line, tick.end);
    append(line, ",\"startup_state\":"); number(line, tick.startup);
    append(line, ",\"state_started\":"); append(line, tick.startup == STATE_STARTED ? "true" : "false");
    append(line, ",\"has_region\":"); append(line, tick.has_region ? "true" : "false");
    append(line, ",\"region_name_sha256\":");
    if (tick.region) { append(line, "\""); append(line, hex(*tick.region)); append(line, "\""); }
    else append(line, "null");
    append(line, ",\"disconnected\":"); append(line, tick.disconnected ? "true" : "false");
    append(line, ",\"teleport_display\":"); append(line, tick.teleport_display ? "true" : "false");
    append(line, ",\"teleport_state\":"); number(line, tick.teleport);
    append(line, ",\"selected_environment\":"); number(line, tick.selected_environment);
    append(line, ",\"current_midday_known\":"); append(line, tick.current_midday_known ? "true" : "false");
    append(line, ",\"current_midday\":"); append(line, tick.current_midday ? "true" : "false");
    append(line, ",\"raw_count\":"); number(line, rows.size());
    append(line, ",\"digest\":\""); append(line, hex(censusDigest(rows))); append(line, "\",\"upsert\":[");
    std::size_t old = 0, changed = 0, added = 0, removed = 0;
    bool separator = false;
    for (const auto& row : rows)
    {
        while (old < previous.size() && previous[old].key < row.key) ++old;
        const bool present = old < previous.size() && previous[old].key == row.key;
        if (present && previous[old] == row) continue;
        present ? ++changed : ++added;
        if (separator) append(line, ","); separator = true; rowText(line, row);
    }
    append(line, "],\"remove\":[");
    std::size_t current = 0; separator = false;
    for (const auto& row : previous)
    {
        while (current < rows.size() && rows[current].key < row.key) ++current;
        if (current < rows.size() && rows[current].key == row.key) continue;
        if (separator) append(line, ","); separator = true;
        append(line, "\""); append(line, hex(row.key)); append(line, "\""); ++removed;
    }
    append(line, "],\"added\":"); number(line, added);
    append(line, ",\"changed\":"); number(line, changed);
    append(line, ",\"removed\":"); number(line, removed); append(line, "}\n");
    return line;
}

struct State
{
    std::mutex mutex;
    std::condition_variable changed;
    std::uint64_t cutoff_mach_ns = 0; // Immutable before the writer starts.
    std::atomic<unsigned> reason{Running};
    std::atomic<bool> producer_active{false};
    std::deque<std::string> queue;
    std::size_t queue_bytes = 0;
    std::atomic<std::uint64_t> queue_peak{0}, attempted{0}, enqueued{0}, written{0}, dropped{0};
    std::atomic<std::uint64_t> io_errors{0}, bytes{0}, rows_peak{0}, observed_rows{0};
    std::atomic<std::uint64_t> scan_sum_ns{0}, scan_max_ns{0}, max_gap_ns{0}, last_scan_end_ns{0};
    std::string directory, header;
    std::thread writer;
    void signal() noexcept { changed.notify_all(); }
    void stop(unsigned value) noexcept
    {
        unsigned old = reason.load();
        while ((old == Running || (old < TextureLimit && value >= TextureLimit)) &&
               !reason.compare_exchange_weak(old, value)) {}
        signal();
    }
};
void maximum(std::atomic<std::uint64_t>& target, std::uint64_t value) noexcept
{
    auto old = target.load(std::memory_order_relaxed);
    while (old < value && !target.compare_exchange_weak(old, value, std::memory_order_relaxed)) {}
}
bool writeAll(int fd, std::string_view value) noexcept
{
    while (!value.empty())
    {
        const auto count = ::write(fd, value.data(), value.size());
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) return false;
        value.remove_prefix(static_cast<std::size_t>(count));
    }
    return true;
}
void writerMain(State& state) noexcept
{
    pthread_set_qos_class_self_np(QOS_CLASS_UTILITY, 0);
    int directory = -1, fd = -1;
    try
    {
        directory = ::open(state.directory.c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
        struct stat status{};
        if (directory < 0 || ::fstat(directory, &status) != 0 || !S_ISDIR(status.st_mode) ||
            status.st_uid != ::geteuid() || (status.st_mode & 0777) != 0700)
            throw std::runtime_error("private output directory");
        fd = ::openat(directory, "texture-quality.jsonl", O_CREAT | O_EXCL | O_WRONLY | O_NOFOLLOW | O_CLOEXEC, 0600);
        if (fd < 0 || !writeAll(fd, state.header)) throw std::runtime_error("research output create");
        state.bytes = state.header.size();
        for (;;)
        {
            if (now() >= state.cutoff_mach_ns) state.stop(DurationEnded);
            std::string line;
            {
                std::lock_guard lock(state.mutex);
                if (!state.queue.empty())
                {
                    line = std::move(state.queue.front()); state.queue.pop_front();
                    state.queue_bytes -= line.capacity() + 1;
                }
            }
            if (!line.empty())
            {
                if (line.size() > MaxFileBytes - FooterReserve - state.bytes.load())
                {
                    ++state.dropped; state.stop(FileLimit);
                    std::lock_guard lock(state.mutex);
                    state.dropped += state.queue.size(); state.queue.clear(); state.queue_bytes = 0;
                }
                else
                {
                    if (!writeAll(fd, line)) throw std::runtime_error("research output write");
                    state.bytes += line.size(); ++state.written;
                }
                continue;
            }
            if (state.reason.load() != Running)
            {
                if (state.producer_active.load())
                {
                    state.producer_active.wait(true);
                    continue;
                }
                break;
            }
            std::unique_lock lock(state.mutex);
            // Queue mutations hold this mutex. Stop is atomic/nonblocking on
            // main; a raced notification is bounded by the one-second wait.
            // This also enforces the cutoff without another viewer update.
            state.changed.wait_for(lock, std::chrono::seconds(1), [&state]
            {
                return !state.queue.empty() || state.reason.load() != Running;
            });
        }
        const auto reason = state.reason.load();
        const std::string footer = "{\"event\":\"footer\",\"stop_reason\":" + quote(reasonName(reason)) +
            ",\"censored\":" + (reason >= TextureLimit ? "true" : "false") +
            ",\"cutoff_mach_ns\":" + std::to_string(now()) +
            ",\"capture_deadline_mach_ns\":" + std::to_string(state.cutoff_mach_ns) +
            ",\"quality_completion_claimed\":false,\"ticks_attempted\":" + std::to_string(state.attempted.load()) +
            ",\"ticks_enqueued\":" + std::to_string(state.enqueued.load()) +
            ",\"ticks_written\":" + std::to_string(state.written.load()) +
            ",\"dropped_ticks\":" + std::to_string(state.dropped.load()) +
            ",\"io_errors\":" + std::to_string(state.io_errors.load()) +
            ",\"bytes_before_footer\":" + std::to_string(state.bytes.load()) +
            ",\"queue_peak_capacity_bytes\":" + std::to_string(state.queue_peak.load()) +
            ",\"raw_rows_peak\":" + std::to_string(state.rows_peak.load()) +
            ",\"raw_rows_observed\":" + std::to_string(state.observed_rows.load()) +
            ",\"scan_ns_sum\":" + std::to_string(state.scan_sum_ns.load()) +
            ",\"scan_ns_max\":" + std::to_string(state.scan_max_ns.load()) +
            ",\"maximum_observation_gap_ns\":" + std::to_string(state.max_gap_ns.load()) +
            ",\"last_scan_end_mach_ns\":" + std::to_string(state.last_scan_end_ns.load()) + "}\n";
        if (footer.size() > FooterReserve || !writeAll(fd, footer)) throw std::runtime_error("research footer write");
        state.bytes += footer.size();
    }
    catch (...)
    {
        ++state.io_errors; state.stop(OutputFailure);
        std::lock_guard lock(state.mutex);
        state.dropped += state.queue.size(); state.queue.clear(); state.queue_bytes = 0;
    }
    if (fd >= 0 && ::close(fd) != 0) { ++state.io_errors; state.stop(OutputFailure); }
    if (directory >= 0) ::close(directory);
}

struct Session
{
    bool initialized = false, reported = false;
    std::unique_ptr<State> state;
    std::uint64_t start = 0, next = 0, previous_begin = 0;
    std::vector<Row> previous;
    ~Session() { if (state) { state->stop(Shutdown); if (state->writer.joinable()) state->writer.join(); } }
};
Session& session() { static Session value; return value; }
std::string header(std::uint64_t before, std::uint64_t utc, std::uint64_t after)
{
    const auto& version = LLVersionInfo::instance();
    return "{\"event\":\"header\",\"schema\":1,\"temporary_research\":true,\"source_sha\":" +
        quote(version.getSourceRevision()) + ",\"build_id\":" + quote(version.getVersion()) +
        ",\"process_id\":" + std::to_string(::getpid()) +
        ",\"calibration_before_mach_ns\":" + std::to_string(before) +
        ",\"calibration_unix_ns\":" + std::to_string(utc) +
        ",\"calibration_after_mach_ns\":" + std::to_string(after) +
        ",\"sample_interval_ns\":1000000000,\"maximum_duration_ns\":300000000000,"
        "\"maximum_raw_rows\":32768,\"maximum_record_bytes\":8388608,\"maximum_file_bytes\":134217728,"
        "\"maximum_queue_capacity_bytes\":16777216,\"maximum_queue_records\":4,"
        "\"row_columns\":[\"sha256_uuid_listtype\",\"list_type\",\"fetch_type\",\"texture_type\",\"full_width\","
        "\"full_height\",\"desired_discard\",\"published_discard\",\"published_components\",\"boost\",\"flags\"],"
        "\"flag_bits\":{\"has_gpu\":1,\"missing\":2,\"create_pending\":4,\"needs_aux\":8,\"sculpt\":16,"
        "\"in_list\":32,\"fetching\":64,\"has_fetcher\":128,\"demand_nonzero\":256,\"get_bound_recently\":512},"
        "\"get_bound_recently_note\":\"10-second lifetime predicate refreshed by creation/upload and binding; not visibility\","
        "\"identity_domain\":\"alchemy-issue68-texture-quality-identity-v1 including NUL\","
        "\"region_identity_layout\":\"SHA256: alchemy-issue68-texture-quality-region-v1 including NUL, then exact UTF-8 current-region name bytes; null if absent/unnamed\","
        "\"census_domain\":\"alchemy-issue68-texture-quality-census-v1 including NUL\","
        "\"digest_layout\":\"sorted binary sha256 key followed by ten little-endian uint32 state fields\","
        "\"current_midday_definition\":\"resolved current sky asset equals built-in Midday asset; null or transition may be unconfirmed\","
        "\"interpretation\":\"raw fetched-texture table before filtering; no visibility or ready verdict; reconstruct only contiguous ticks and verify every digest\","
        "\"censoring_note\":\"footer censored means integrity cutoff/error; every finite quality observation remains right-censored without an independent completion predicate\"}\n";
}
}

void sample(const LLViewerTextureList& textures) noexcept
{
    auto& owner = session();
    if (!owner.initialized)
    {
        // Environment lookup is once, with no filesystem work on this thread.
        const char* directory = std::getenv("ALCHEMY_TEXTURE_QUALITY_RESEARCH_DIRECTORY");
        if (!directory || !*directory) { owner.initialized = true; return; }
        if (LLStartUp::getStartupState() != STATE_STARTED) return;
        owner.initialized = true;
        try
        {
            if (*directory != '/' || std::strlen(directory) > 4096) throw std::runtime_error("research output path");
            auto state = std::make_unique<State>(); state->directory = directory;
            const auto before = now(), utc = unixNs(), after = now();
            state->header = header(before, utc, after);
            owner.start = owner.next = after;
            state->cutoff_mach_ns = after + Duration;
            owner.state = std::move(state);
            owner.state->writer = std::thread(writerMain, std::ref(*owner.state));
        }
        catch (...) { if (owner.state) owner.state->stop(ObservationFailure); return; }
    }
    if (!owner.state) return;
    auto& state = *owner.state;
    if (state.reason.load() != Running) return;
    const auto begin = now();
    if (begin < owner.next) return;
    if (begin - owner.start >= Duration) { state.stop(DurationEnded); return; }
    owner.next = begin + Second;
    state.producer_active.store(true);
    struct Active
    {
        State& state;
        std::uint64_t begin;
        bool admitted = false;
        ~Active()
        {
            if (admitted)
            {
                const auto end = now(), cost = end - begin;
                state.scan_sum_ns += cost; maximum(state.scan_max_ns, cost); state.last_scan_end_ns = end;
            }
            state.producer_active.store(false); state.producer_active.notify_all(); state.signal();
        }
    } active{state, begin};
    // A writer may stop on its byte/error bound after our initial fast check.
    // Publish producer ownership, then recheck before changing any counters;
    // its footer either sees this producer or precedes a counter-free return.
    if (state.reason.load() != Running) return;
    active.admitted = true;
    ++state.attempted;
    try
    {
        const auto count = textures.end() - textures.begin();
        if (count < 0) throw std::runtime_error("invalid raw texture span");
        maximum(state.rows_peak, static_cast<std::uint64_t>(count));
        if (count < 0 || static_cast<std::size_t>(count) > MaxRows)
        { ++state.dropped; state.stop(TextureLimit); return; }
        std::vector<Row> rows; rows.reserve(static_cast<std::size_t>(count));
        for (const auto& reference : textures)
        {
            // Borrow only for this main-thread call; never copy an LLPointer.
            auto* image = reference.get();
            if (!image || rows.size() == MaxRows) throw std::runtime_error("incomplete raw texture table");
            Row row;
            const auto list_type = image->getTextureListType();
            row.key = identity(*image, list_type);
            const auto flags = (image->hasGPUTexture() ? 1 : 0) | (image->isMissingAsset() ? 2 : 0) |
                (image->mCreatePending ? 4 : 0) | (image->needsAux() ? 8 : 0) | (image->forSculpt() ? 16 : 0) |
                (image->isInImageList() ? 32 : 0) | (image->isFetching() ? 64 : 0) | (image->hasFetcher() ? 128 : 0) |
                (image->getMaxVirtualSize() > 0.f ? 256 : 0) | (image->getBoundRecently() ? 512 : 0);
            row.values = {list_type, image->getFTType(), image->getType(), image->getFullWidth(), image->getFullHeight(),
                image->getDesiredDiscardLevel(), image->getDiscardLevel(), image->getComponents(), image->getBoostLevel(), flags};
            rows.push_back(row);
        }
        if (rows.size() != static_cast<std::size_t>(count)) throw std::runtime_error("raw table count changed");
        std::sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { return a.key < b.key; });
        for (std::size_t i = 1; i < rows.size(); ++i)
            if (rows[i - 1].key == rows[i].key) { ++state.dropped; state.stop(DuplicateIdentity); return; }
        Tick tick;
        tick.index = state.attempted.load(); tick.begin = begin;
        tick.startup = LLStartUp::getStartupState(); tick.has_region = gAgent.getRegion() != nullptr;
        if (const auto* region = gAgent.getRegion())
        {
            const auto& name = region->getName();
            if (!name.empty()) tick.region = regionIdentity(name);
        }
        tick.teleport = gAgent.getTeleportState(); tick.disconnected = gDisconnected; tick.teleport_display = gTeleportDisplay;
        if (LLEnvironment::instanceExists())
        {
            auto& environment = LLEnvironment::instance();
            tick.selected_environment = environment.getSelectedEnvironment();
            if (environment.getCurrentEnvironmentInstance())
                if (const auto sky = environment.getCurrentSky())
                {
                    tick.current_midday_known = sky->getAssetId().notNull();
                    tick.current_midday = sky->getAssetId() == LLEnvironment::KNOWN_SKY_MIDDAY;
                }
        }
        tick.end = now();
        auto line = deltaText(tick, owner.previous, rows);
        state.observed_rows += rows.size();
        if (owner.previous_begin) maximum(state.max_gap_ns, begin - owner.previous_begin);
        owner.previous_begin = begin;
        std::unique_lock lock(state.mutex, std::try_to_lock);
        if (!lock.owns_lock()) { ++state.dropped; state.stop(QueueContention); return; }
        if (state.reason.load() != Running) { ++state.dropped; return; }
        const auto capacity = line.capacity() + 1;
        if (capacity > MaxQueuedBytes - state.queue_bytes || state.queue.size() >= MaxQueuedRecords)
        { ++state.dropped; state.stop(QueueFull); return; }
        state.queue.push_back(std::move(line)); state.queue_bytes += capacity;
        maximum(state.queue_peak, state.queue_bytes); ++state.enqueued;
        owner.previous = std::move(rows);
        state.signal();
    }
    catch (const std::length_error&) { ++state.dropped; state.stop(RecordLimit); }
    catch (...) { ++state.dropped; state.stop(ObservationFailure); }
}

void shutdown() noexcept
{
    auto& owner = session();
    owner.initialized = true;
    if (!owner.state) return;
    owner.state->stop(Shutdown);
    const auto join_begin = now();
    if (owner.state->writer.joinable()) owner.state->writer.join();
    if (!owner.reported)
    {
        owner.reported = true;
        try
        {
            LL_INFOS("TextureQualityResearch") << "Texture quality research final: reason="
                << reasonName(owner.state->reason.load()) << " ticks_written=" << owner.state->written.load()
                << " dropped=" << owner.state->dropped.load() << " io_errors=" << owner.state->io_errors.load()
                << " bytes=" << owner.state->bytes.load() << " scan_ns_sum=" << owner.state->scan_sum_ns.load()
                << " scan_ns_max=" << owner.state->scan_max_ns.load() << " join_wait_ns=" << now() - join_begin << LL_ENDL;
        }
        catch (...) {}
    }
}
}
