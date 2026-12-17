/**
 * @file almetalshadowhandoff.h
 * @brief Allocation-free retirement of an owner-side deferred shadow invocation.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once

#include "almetalshadowcpu.h"
#include <algorithm>

namespace ALMetalShadowCPU
{
// Only the submission owner touches this record. The original scope supplies
// its measured work at handoff; later settlements add their own measured work,
// never the intervening main-thread work or time spent waiting in a queue.
// A zero CPU token is valid: rendering handoff must not depend on diagnostics.
class DeferredOwner final
{
public:
    struct Completed
    {
        Token token = 0;
        Timing owner;
        bool canceled = false;
    };

    bool active() const noexcept { return mActive; }
    Token token() const noexcept { return mActive ? mCompleted.token : 0; }
    Timing measurement() const noexcept { return mCompleted.owner; }

    bool defer(Token token, Timing captured_owner) noexcept
    {
        if (mActive) return false;
        mCompleted = {token, captured_owner, false};
        mActive = true;
        return true;
    }

    void settled(Token token, const Timing& before, Timing measured_owner, bool canceled) noexcept
    {
        if (!mActive || token != mCompleted.token) return;
        auto& total = mCompleted.owner;
        // An owner callback may reenter settlement. Its inclusive duration is
        // already recorded by the inner call: subtract that delta once here.
        const auto nested_wall = total.wall_ns >= before.wall_ns ? total.wall_ns - before.wall_ns : 0;
        const auto nested_cpu = total.cpu_ns >= before.cpu_ns ? total.cpu_ns - before.cpu_ns : 0;
        measured_owner.wall_ns -= std::min(measured_owner.wall_ns, nested_wall);
        measured_owner.cpu_ns -= std::min(measured_owner.cpu_ns, nested_cpu);
        total.cpu_valid = total.wall_ns ? total.cpu_valid && measured_owner.cpu_valid
                                        : measured_owner.cpu_valid;
        total.wall_ns += measured_owner.wall_ns;
        total.cpu_ns += measured_owner.cpu_ns;
        mCompleted.canceled = mCompleted.canceled || canceled;
    }

    bool take(bool all_settled, Completed& output) noexcept
    {
        if (!mActive || !all_settled) return false;
        output = mCompleted;
        mActive = false;
        mCompleted = {};
        return true;
    }

private:
    bool mActive = false;
    Completed mCompleted;
};
}
