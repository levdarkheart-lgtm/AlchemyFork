// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once
#include "../almetal/almetalprobeprofile.h"
#include <os/signpost.h>

namespace ALProbeForensics
{
namespace D = ALMetalDiagnosticTelemetry;
using Word = std::uint64_t;
using Scope = ALMetalProbeProfile::Scope;

// Collect recursive visits without allocating a timer per object or node.
// Scopes on other threads cannot write to the current thread's totals.
struct Visits
{
    using Counts = Scope::Counters;
    inline static thread_local Counts *octree = nullptr, *drawable = nullptr;
    Counts*& value;
    Counts* prior;
    Visits(Counts*& slot, Scope& scope) noexcept : value(slot), prior(slot)
    {
        value = scope.active() ? &scope.count : nullptr;
    }
    ~Visits() { value = prior; }
};

inline void mark(unsigned kind, Word transaction = 0, Word probe = 0,
                 Word face = 0, Word radiance = 0, Word phase = 0) noexcept
{
    if (D::forensicsTier() < 3) return;
    static os_log_t log = os_log_create("org.alchemy.viewer", "MetalForensics");
    const auto tag = D::currentFrameTag();
    const auto host = D::machTimeNs();
    os_signpost_event_emit(log, os_signpost_id_t(host), "ViewBoundary",
        "host=%{public}llu frame=%{public}llu kind=%{public}u transaction=%{public}llu probe=%{public}llu face=%{public}llu radiance=%{public}llu phase=%{public}llu",
        host, tag.frame_id, kind, transaction, probe, face, radiance, phase);
    D::recordMetrics(tag, "fx_marker", {host,host,kind,transaction,probe,face,radiance,phase});
}
}
