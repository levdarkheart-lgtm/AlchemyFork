// SPDX-License-Identifier: LGPL-2.1-or-later
// Main-owner recording controller. Does not request probe freezes or residency.
    bool workingSet = false;

    bool fastAccounting() const noexcept
    {
        switch (c.phase)
        {
        case wsLeadB1: case wsB1: case wsLeadB2: case wsB2: case wsLeadB3: case wsB3:
        case wsMoveLeadB: case wsMoveB: case wsDetailB: case wsProfileB: case fixTraceB:
            return true;
        default: return false;
        }
    }

    void noticeAccounting(Ns now)
    {
        if (c.phase == wsDetailA && !ALResidencyCensus::openStream(openNew("census.bin")))
        {
            LL_WARNS("Metal") << "Cannot open the private working-set census" << LL_ENDL;
            c.enter(aborted, now);
        }
        if (c.phase != wsDetailA && c.phase != wsDetailB) ALResidencyCensus::closeStream();
        const bool active = c.phase >= fixTraceA || c.phase == tail;
        configureAccounting(active, fastAccounting());
        // Retain the existing face and draw tags only. Never start a texture study.
        ALTextureTrial::measuring.store(active);
        LL_INFOS("Metal") << "Working set trial=" << trial << " phase=" << unsigned(c.phase)
            << " fast=" << fastAccounting() << " tracking=" << ALTextureTrial::tracking.load() << LL_ENDL;
    }

    void advanceAccounting(Ns now)
    {
        const Ns t = now - c.start;
        cameraYaw = 0.f;
        if (invalidate || gTeleportDisplay || LLStartUp::getStartupState() < STATE_STARTED ||
            ALTextureTrial::tracking.load() || ALNativeFrameBudget::instance().snapshot().memory_pressure)
        {
            c.enter(aborted,now);
            return;
        }
        if (now >= safetyPoll)
        {
            safetyPoll = now + second/2;
            if (::access((dir+"/cancel").c_str(),F_OK)==0 || ALTextureTrial::pressure())
            {
                c.enter(aborted,now);
                return;
            }
        }
        const auto next = [&] { c.enter(static_cast<Phase>(unsigned(c.phase)+1),now); };
        switch (c.phase)
        {
        case warmup:
            if (t >= 60*second && readiness.admitted() && safe) c.enter(baseline,now);
            else if (t >= 480*second) c.enter(aborted,now);
            break;
        case wsLeadB2:
            if (t >= 60*second && readiness.admitted() && safe) next();
            else if (t >= 480*second) c.enter(aborted,now);
            break;
        case wsLeadA1: case wsLeadB1: case wsLeadA2: case wsLeadA3: case wsLeadB3:
        case wsMoveLeadA: case wsMoveLeadB:
            if (t >= 10*second) next();
            break;
        case wsA1: case wsB1: case wsA2: case wsB2: case wsA3: case wsB3:
            if (t >= 181*second)
            {
                if (c.phase == wsA2) ++trial;
                next();
            }
            break;
        case wsMoveA: case wsMoveB:
            // Three 10 second cycles, +/- 10 degrees. Always finish at zero.
            if (t >= 30*second) next();
            else cameraYaw = F32(0.1745329252 * std::sin(0.6283185307 * (double(t)/second)));
            break;
        case wsDetailA: case wsDetailB:
            if (t >= 20*second) next();
            break;
        case wsProfileA: case wsProfileB:
            if (t >= 22*second)
            {
                if (c.phase == wsProfileA) next();
                else c.enter(fixTraceA,now);
            }
            break;
        case fixTraceA: case fixTraceB:
            if (now >= tracePoll)
            {
                tracePoll = now + second/2;
                const auto& marker = c.phase == fixTraceA ? metalDone : profilerDone;
                if (::access(marker.c_str(),F_OK)==0 || t >= 300*second)
                    c.enter(c.phase == fixTraceA ? fixTraceB : tail,now);
            }
            break;
        case tail:
            if (t >= 5*second) c.enter(done,now);
            break;
        default: c.enter(aborted,now); break;
        }
    }
