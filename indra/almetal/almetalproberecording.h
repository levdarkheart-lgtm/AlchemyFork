// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once

#include "almetaldiagnostictelemetry.h"

namespace ALProbeIntervention
{
// Both files get a fresh writer. Stay within its one-hour validation limit
// even when repeating a window after an unrelated probe layout reset.
inline void configureRecording(ALMetalDiagnosticTelemetry::Config& cfg) noexcept
{
    cfg.pacing = true;
    cfg.max_duration_seconds = 3500;
    cfg.max_bytes = 32ULL << 30;
}
}
