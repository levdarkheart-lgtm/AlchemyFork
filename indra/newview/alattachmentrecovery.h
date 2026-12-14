/** PPD-837: bounded recovery policy owned by avatar/region lifetimes. */
#ifndef AL_ATTACHMENT_RECOVERY_H
#define AL_ATTACHMENT_RECOVERY_H

#include <cstdint>

namespace ALAttachmentRecovery
{
constexpr double POLL_SECONDS = 5.0;
constexpr double MISSING_SECONDS = 30.0;
constexpr double REGION_COOLDOWN_SECONDS = 120.0;
constexpr double GLOBAL_COOLDOWN_SECONDS = 60.0;
constexpr unsigned MAX_ATTEMPTS = 2;

// Key is LLUUID in the viewer. Fixed storage: polling never allocates.
template<typename Key> struct MissingRoot
{
    double nextPoll = 0.0;
    double since = 0.0;
    Key owner{};
    Key witness{};

    bool poll(double now) noexcept
    {
        if (now < nextPoll) return false;
        nextPoll = now + POLL_SECONDS;
        return true;
    }
    void clear()
    {
        owner = Key{};
        witness = Key{};
        since = 0.0;
    }
    bool observe(double now, const Key& region, const Key& missing)
    {
        if (region == Key{} || missing == Key{})
        {
            clear();
            return false;
        }
        if (owner != region || witness != missing)
        {
            owner = region;
            witness = missing;
            since = now;
        }
        return now - since >= MISSING_SECONDS;
    }
};

struct RegionGate
{
    unsigned attempts = 0;
    std::uint64_t sequence = 0;
    bool inFlight = false;
    double nextAttempt = 0.0;

    bool eligible(double now, double globalNext) const noexcept
    {
        return !inFlight && attempts < MAX_ATTEMPTS && now >= nextAttempt && now >= globalNext;
    }
    std::uint64_t begin(double now, double& globalNext) noexcept
    {
        if (!eligible(now, globalNext)) return 0;
        ++attempts;
        ++sequence;
        inFlight = true;
        nextAttempt = now + REGION_COOLDOWN_SECONDS;
        globalNext = now + GLOBAL_COOLDOWN_SECONDS;
        return sequence;
    }
    bool finish(std::uint64_t attempt) noexcept
    {
        if (!inFlight || sequence != attempt) return false;
        inFlight = false;
        return true;
    }
    void cancel() noexcept
    {
        ++sequence;
        inFlight = false;
    }
    void manual(double now, double& globalNext) noexcept
    {
        cancel();
        if (nextAttempt < now + REGION_COOLDOWN_SECONDS) nextAttempt = now + REGION_COOLDOWN_SECONDS;
        if (globalNext < now + GLOBAL_COOLDOWN_SECONDS) globalNext = now + GLOBAL_COOLDOWN_SECONDS;
    }
};
}
#endif
