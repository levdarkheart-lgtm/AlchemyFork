/**
 * @file almetaloriginalframes.h
 * @brief Confirm final-world submissions in source order without a GPU wait.
 * SPDX-License-Identifier: LGPL-2.1-only
 */
#pragma once

#include <array>
#include <cmath>
#include <cstdint>
#include <utility>

// One owner. A token observes the final world command, never the later UI or
// drawable copy. A presentation failure cannot revoke a completed original.
template<typename Token>
class ALMetalOriginalFrames final
{
public:
    enum class Result { pending, failed, completed };

    bool submitted(std::uint32_t source, double host_time, Token token, bool foreground) noexcept
    {
        if (!token || !std::isfinite(host_time) || host_time <= last_time ||
            (have_source && static_cast<std::int32_t>(source - last_source) <= 0) ||
            count == slots.size()) return false;
        have_source = true;
        last_source = source;
        last_time = host_time;
        slots[(head + count++) % slots.size()] = {std::move(token), host_time, foreground};
        return true;
    }

    // Only the fresh source may register its presentation. An ordinary
    // retained redraw, including a retry of the same source, is ineligible.
    bool claimDisplay(std::uint32_t source, std::uint64_t background) noexcept
    {
        if (!have_source || source != last_source || background != source ||
            (have_claim && claimed == source)) return false;
        have_claim = true;
        claimed = source;
        return true;
    }

    template<typename Poll, typename Record>
    void drain(Poll poll, Record record)
    {
        while (count)
        {
            auto& item = slots[head];
            const auto outcome = poll(item.token);
            if (outcome == Result::pending) break;
            if (outcome == Result::completed) record(item.time, item.foreground);
            item = {};
            head = (head + 1) % slots.size();
            --count;
        }
    }

private:
    struct Entry { Token token; double time; bool foreground; };
    std::array<Entry, 16> slots{};
    std::size_t head = 0, count = 0;
    bool have_source = false, have_claim = false;
    std::uint32_t last_source = 0, claimed = 0;
    double last_time = 0.;
};
