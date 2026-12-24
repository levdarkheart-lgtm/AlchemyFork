// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once
#include <cstdint>

// Main-owner state. No viewer or Metal references escape to the controller.
namespace ALFramePacingABA
{
using Ns = std::uint64_t;
inline constexpr Ns second = 1000000000;
enum Phase : unsigned
{
    idle, warmup, a1, drain, settleB, b, resume, a2,
    drain2, settleB2, b2, resume2, a3, tail, done, aborted,
    detail1, detail2, metal, profiler, recovery, settleNormal, baseline,
    fixOff, fixTrain, fixSelect, fixA1, fixPrepare, fixLead, fixB, fixDrain,
    fixWashout, fixA2, fixRelease, fixFinal, fixTraceA, fixTraceB,
    wsLeadA1, wsA1, wsLeadB1, wsB1, wsLeadA2, wsA2,
    wsLeadB2, wsB2, wsLeadA3, wsA3, wsLeadB3, wsB3,
    wsMoveLeadA, wsMoveA, wsMoveLeadB, wsMoveB,
    wsDetailA, wsDetailB, wsProfileA, wsProfileB,
    resourceLead, resourceNative = resourceLead + 22, resourceRestore = resourceNative + 5, resourceRewarm, reviewOriginal, reviewCandidate
};
struct Controller
{
    Phase phase = idle;
    Ns start = 0;
    bool replicate = false, degraded = false, forensic = false, residency = false;

    unsigned tier() const noexcept
    {
        if (!forensic || phase == idle || phase == baseline || phase == done || phase == aborted) return 0;
        if (phase == detail1 || phase == detail2 || phase == wsDetailA || phase == wsDetailB) return 2;
        if (phase >= resourceNative && phase < resourceRestore) return 3;
        if (phase == metal || phase == fixTraceA || phase == fixTraceB) return 3;
        if (phase == profiler) return 4;
        return 1;
    }

    static constexpr Ns measuredDuration = 90*second;

    // Check once at the decision boundary. An end-of-frame system sample can
    // rearm its own timer before the next iteration starts.
    bool checkReplication(Ns now) const noexcept
    {
        return !forensic && phase == a2 && !replicate && now - start >= measuredDuration;
    }

    bool freezing() const noexcept
    {
        return (phase >= drain && phase <= b) || (phase >= drain2 && phase <= b2);
    }
    void enter(Phase next, Ns now) noexcept { phase = next; start = now; }

    // Consume previous-iteration observations at a frame boundary. No waits
    // are introduced. A non-draining transaction times out into normal service.
    void advance(Ns now, bool stable, bool safe, bool drained, bool invalidate,
                 bool trace_finished = false) noexcept
    {
        const Ns t = now - start;
        const bool running = (phase >= warmup && phase < tail) || (phase >= detail1 && phase <= settleNormal);
        if (running && (invalidate || (freezing() && !safe)))
        {
            enter(aborted, now);
            return;
        }
        if (residency)
        {
            // Normal reflection policy throughout. No frozen or profiling arm.
            if (phase == a1 || phase == a2)
            {
                if (t >= 45*second) enter(phase == a1 ? detail1 : tail, now);
                return;
            }
            if (phase == detail1)
            {
                if (t >= 65*second) enter(metal, now);
                return;
            }
            if (phase == metal)
            {
                if (trace_finished || t >= 330*second) enter(a2, now);
                return;
            }
        }
        switch (phase)
        {
        case warmup:
            if (t >= 60*second && stable) enter(forensic ? baseline : a1, now);
            else if (t >= 240*second)
            {
                degraded = true;
                enter(safe ? (forensic ? baseline : a1) : aborted, now);
            }
            break;
        case settleNormal:
            if (t >= 3*second) enter(a1, now);
            break;
        case detail1: case detail2:
            if (t >= measuredDuration) enter(phase == detail1 ? drain : a2, now);
            break;
        case metal: case profiler:
            // External tools never hold a render-thread wait. A lost
            // coordinator leaves a finite, identifiable trace epoch.
            if (trace_finished || t >= (phase == metal ? 750 : 240)*second)
                enter(phase == metal ? profiler : recovery, now);
            break;
        case recovery:
            if (t >= 10*second) enter(tail, now);
            break;
        case a1: case a2: case a3:
            if (forensic)
            {
                if (t >= 120*second) enter(phase == a1 ? detail1 : metal, now);
                break;
            }
            if (t >= measuredDuration)
                enter(phase == a1 ? drain : phase == a2 && replicate ? drain2 : tail, now);
            break;
        case drain: case drain2:
            if (drained) enter(phase == drain ? settleB : settleB2, now);
            else if (t >= 30*second) enter(aborted, now);
            break;
        case settleB: case settleB2: case b: case b2:
            if (!drained) enter(aborted, now);
            else if ((phase == b || phase == b2) && t >= (forensic ? 45*second : measuredDuration))
                enter(phase == b ? resume : resume2, now);
            else if ((phase == settleB || phase == settleB2) && t >= 10*second)
                enter(phase == settleB ? b : b2, now);
            break;
        case resume: case resume2:
            if (t >= (forensic ? 15 : 10)*second && (stable || t >= 90*second))
            {
                if (!stable) degraded = true;
                enter(forensic ? detail2 : (phase == resume ? a2 : a3), now);
            }
            break;
        case tail:
            if (t >= 4*second) enter(done, now);
            break;
        default: break;
        }
    }
};
// Only enabled by the private working-set trial on the main owner.
inline float cameraYaw = 0.f;
// Isolated probe recordings may replay the same local eye after login.
// Set and cleared only by the main-thread session. Never move the agent.
struct ReferenceEye
{
    float values[7]{};
    const void* region = nullptr;
};
inline ReferenceEye referenceEye;
inline bool accountingTrial = false;
void configureAccounting(bool active, bool fast) noexcept;
void recordAccounting(Ns transaction = 0, Ns boundary = 0) noexcept;
bool freezeRequested() noexcept;
void probeState(bool quiescent, bool invalid) noexcept;
}
