// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once
#include "../almetal/almetaldiagnostictelemetry.h"
#include <time.h>

namespace ALFramePacingABA
{
namespace D = ALMetalDiagnosticTelemetry;
inline std::uint64_t threadNs() noexcept
{
    timespec t{};
    if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t)) return 0;
    return std::uint64_t(t.tv_sec)*1000000000 + t.tv_nsec;
}
class Span
{
    const char* name;
    D::FrameTag tag;
    std::uint64_t start = 0, cpu = 0;
public:
    explicit Span(const char* label) noexcept : name(label)
    {
        if (!D::pacingEnabled()) return;
        tag = D::currentFrameTag();
        start = D::machTimeNs();
        cpu = threadNs();
    }
    ~Span()
    {
        if (!start) return;
        auto end = threadNs();
        D::recordMetrics(tag, name, {start, D::machTimeNs(), cpu && end >= cpu ? end - cpu : 0});
    }
};
}
