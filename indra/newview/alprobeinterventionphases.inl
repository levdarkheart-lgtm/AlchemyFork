// SPDX-License-Identifier: LGPL-2.1-or-later
// Main render owner only. Policy changes and measurement boundaries wait
// for the normal manager to finish. Nothing suppresses admission.
    using ResourceMode = ALProbeIntervention::Mode;
    ResourceMode resources = ResourceMode::invalid;
    bool intervention() const noexcept { return resources != ResourceMode::invalid; }

    bool probeReset = false;
    unsigned resets = 0;
    Phase restartLead = resourceLead;

    struct Window
    {
        ResourceMode mode;
        unsigned seconds;
    };
    static constexpr Window isolation[] = {
        {ResourceMode::baseline,121}, {ResourceMode::irradiance,121},
        {ResourceMode::baseline,121}, {ResourceMode::both,121},
        {ResourceMode::baseline,121}, {ResourceMode::radiance,91},
        {ResourceMode::declaration,91}, {ResourceMode::baseline,121},
        {ResourceMode::both,121}, {ResourceMode::irradiance,121}, {ResourceMode::baseline,121}
    };
    void noticeResources()
    {
        namespace PI = ALProbeIntervention;
        const unsigned p = unsigned(c.phase);
        const bool active = p >= resourceLead || c.phase == tail;
        const bool automatic = resources == ResourceMode::automatic;
        auto policy = ResourceMode::baseline;
        if (p >= resourceLead && p < resourceNative)
        {
            const unsigned index = (p-resourceLead)/2;
            policy = automatic ? isolation[index].mode : resources;
            trial = index >= 8 ? 2 : 1;
        }
        else if (p >= resourceNative && p < resourceRestore)
        {
            trial = 3;
            policy = ResourceMode(p-resourceNative);
        }
        PI::requested = policy;
        PI::recording.store(active);
        configureAccounting(active, false);
        ALTextureTrial::measuring.store(active);
        LL_INFOS("Metal") << "Probe resource trial=" << trial << " phase=" << p
            << " policy=" << unsigned(policy) << " tracking=" << ALTextureTrial::tracking.load()
            << " fast=" << fastAccounting() << LL_ENDL;
    }
    void advanceResources(Ns now)
    {
        const auto elapsed = now - c.start;
        const unsigned p = unsigned(c.phase);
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
        if (c.phase == warmup)
        {
            if (elapsed >= 60*second && readiness.admitted() && safe && quiescent) c.enter(baseline,now);
            else if (elapsed >= 480*second) c.enter(aborted,now);
            return;
        }
        if (probeReset)
        {
            probeReset = false;
            restartLead = Phase(resourceLead + 2*((p-resourceLead)/2));
            c.enter(++resets <= 3 ? resourceRewarm : aborted,now);
            return;
        }
        if (c.phase == resourceRewarm)
        {
            if (elapsed >= 10*second && readiness.admitted() && safe && quiescent)
                c.enter(restartLead,now);
            else if (elapsed >= 480*second) c.enter(aborted,now);
            return;
        }
        if (elapsed >= 330*second) { c.enter(aborted,now); return; }
        if (!quiescent) return;
        if (p >= resourceLead && p < resourceNative)
        {
            const unsigned index = (p-resourceLead)/2;
            const bool lead = (p-resourceLead)%2 == 0;
            if (elapsed < second * (lead ? 14 : isolation[index].seconds)) return;
            c.enter(!lead && resources != ResourceMode::automatic ? resourceRestore : Phase(p+1),now);
        }
        else if (p >= resourceNative && p < resourceRestore)
        {
            if (now < tracePoll) return;
            tracePoll = now + second/2;
            if (::access((dir+"/trace-"+std::to_string(p)).c_str(),F_OK)==0 || elapsed >= 300*second)
                c.enter(Phase(p+1),now);
        }
        else if (c.phase == resourceRestore)
        {
            if (elapsed >= 30*second) c.enter(tail,now);
        }
        else if (c.phase == tail)
        {
            if (elapsed >= 5*second) c.enter(done,now);
        }
        else c.enter(aborted,now);
    }
