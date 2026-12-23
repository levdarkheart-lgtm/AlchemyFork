// SPDX-License-Identifier: LGPL-2.1-or-later
// Included in the main loop observer. Never enters a probe-freezing phase.
    std::string_view experiment;
    unsigned trial = 1;
    const ALMetalDevice* trialDevice = nullptr;
    Ns safetyPoll = 0;
    void advanceTexture(Ns now)
    {
        namespace Trial = ALTextureTrial;
        namespace P = ALMetalResourcePlanning::TexturePolicy;
        using S = Trial::Stage;
        const Ns t = now-c.start;
        const auto status = Trial::status();
        auto* window = gViewerWindow ? gViewerWindow->getWindow() : nullptr;
        const auto* gpu = window ? window->getMetalDevice() : nullptr;
        const auto abortTrial = [&](unsigned reason) {
            Trial::release(reason);
            LL_WARNS("Metal") << "Texture residency trial " << trial << " disabled, reason="
                << reason << " phase=" << unsigned(c.phase) << LL_ENDL;
            c.enter(aborted,now);
        };
        if (status.failure) return abortTrial(status.failure);
        if (!gpu || (trialDevice && gpu != trialDevice)) return abortTrial(P::device);
        if (invalidate || gTeleportDisplay || gAgent.getRegion()!=region ||
            LLStartUp::getStartupState() < STATE_STARTED) return abortTrial(P::scene);
        if (now >= safetyPoll)
        {
            safetyPoll = now + second/2;
            if (::access((dir+"/cancel").c_str(),F_OK)==0) return abortTrial(P::cancelled);
            const auto memory = LLMemory::getMemoryBudgetSnapshot();
            if (memory.os_available_kb.value() < 1024*1024 ||
                memory.process_headroom_kb.value() < 1024*1024 ||
                Trial::pressure()) return abortTrial(P::memory);
        }
        if (ALNativeFrameBudget::instance().snapshot().memory_pressure) return abortTrial(P::memory);
        if (t > 360*second && c.phase != warmup) return abortTrial(P::timeout);
        const auto prepareSet = [&] { Trial::prepare(); c.enter(fixPrepare,now); };
        const auto endSet = [&] { Trial::drain(); c.enter(fixDrain,now); };
        const auto releaseAll = [&] { Trial::release(); c.enter(fixRelease,now); };
        switch (c.phase)
        {
        case warmup:
            if (t >= 60*second && readiness.admitted() && safe) c.enter(baseline,now);
            else if (t >= 480*second) abortTrial(P::timeout);
            break;
        case fixOff:
            if (t >= 60*second)
            {
                trialDevice = gpu;
                const auto suffix = std::to_string(trial)+".csv";
                if (!Trial::start(*gpu,openNew("candidates"+suffix),openNew("events"+suffix)))
                    return abortTrial(P::setup);
                c.enter(fixTrain,now);
            }
            break;
        case fixTrain:
            if (t >= 50*second)
            {
                Trial::select(experiment!="observe");
                c.enter(fixSelect,now);
            }
            break;
        case fixSelect:
            if (status.stage == S::retained)
            {
                if (experiment=="observe") releaseAll();
                else if (experiment=="resident") prepareSet();
                else c.enter(fixA1,now);
            }
            break;
        case fixA1:
            if (t >= 120*second)
            {
                if (experiment=="retain") releaseAll();
                else if (trial==2) c.enter(fixTraceA,now);
                else prepareSet();
            }
            break;
        case fixTraceA: case fixTraceB:
            if (now >= tracePoll)
            {
                tracePoll = now + second/2;
                if (::access((c.phase==fixTraceA ? metalDone : profilerDone).c_str(),F_OK)==0)
                {
                    if (c.phase==fixTraceA) prepareSet();
                    else endSet();
                }
            }
            break;
        case fixPrepare:
            if (status.stage == S::resident && status.requests==1) c.enter(fixLead,now);
            break;
        case fixLead:
            if (t >= 5*second) c.enter(fixB,now);
            break;
        case fixB:
            if (t >= 120*second)
            {
                if (!status.attached) return abortTrial(P::attachment);
                if (trial==2) c.enter(fixTraceB,now);
                else endSet();
            }
            break;
        case fixDrain:
            if (status.stage == S::retained) c.enter(fixWashout,now);
            break;
        case fixWashout:
            if (t >= 15*second)
            {
                if (experiment=="resident") releaseAll();
                else c.enter(fixA2,now);
            }
            break;
        case fixA2:
            if (t >= 120*second) releaseAll();
            break;
        case fixRelease:
            if (status.stage == S::off && !status.readers && !status.retained) c.enter(fixFinal,now);
            break;
        case fixFinal:
            if (t >= 60*second)
            {
                if (trial==1 && experiment=="automatic" && ::access(replicate.c_str(),F_OK)==0)
                { ++trial; c.enter(fixOff,now); }
                else c.enter(tail,now);
            }
            break;
        case tail:
            if (t >= 4*second) c.enter(done,now);
            break;
        default: abortTrial(P::lost); break;
        }
    }
