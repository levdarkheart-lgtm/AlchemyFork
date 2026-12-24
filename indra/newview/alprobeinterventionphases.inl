// SPDX-License-Identifier: LGPL-2.1-or-later
// Main render owner only. Policy changes and measurement boundaries wait
// for the normal manager to finish. Nothing suppresses admission.
    using ResourceMode = ALProbeIntervention::Mode;
    ResourceMode resources = ResourceMode::invalid;
    bool intervention() const noexcept { return resources != ResourceMode::invalid; }

    bool isolated() const noexcept { return resources==ResourceMode::guarded || resources==ResourceMode::clean; }
    unsigned cpuOptions=0;
    bool cpuStudy=false, cpuTrial=false, pilot=false, nativeWindow=false;
    // Optional pixel comparison only. Never count these observations as
    // clean timing. The producer stays on for the entire guarded process.
    bool comparePixels=false;
    Ns pixelStart=0;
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
    static constexpr Window validation[] = {
        {ResourceMode::baseline,181}, {ResourceMode::candidate,181}, {ResourceMode::baseline,181},
        {ResourceMode::candidate,181}, {ResourceMode::baseline,181}, {ResourceMode::candidate,181},
        {ResourceMode::baseline,40}, {ResourceMode::candidate,40}
    };
    // Separate discovery run only. Phase 58 collects all consumers of the
    // old candidate for 150 s before any paired image readback. The other
    // reductions are sampling experiments on the same backing.
    static constexpr ResourceMode curve[] = {
        ResourceMode::baseline, ResourceMode::candidate, ResourceMode::preview256,
        ResourceMode::preview128, ResourceMode::preview64, ResourceMode::protect,
        ResourceMode::baseline
    };
    bool capturedConsumers=false;
    bool consumerError=false;
    void noticeResources()
    {
        namespace PI = ALProbeIntervention;
        const unsigned p = unsigned(c.phase);
        const bool active = p >= resourceLead || c.phase == tail;
        const bool automatic = resources == ResourceMode::automatic;
        const bool validate=resources==ResourceMode::candidate;
        auto policy = ResourceMode::baseline;
        cameraYaw=0.f;
        auto& visual=ALProbeReview::review;
        visual.phase=p;
        if (validate && (p==reviewOriginal || p==reviewCandidate))
        {
            if (!visual.output) visual.output=openNew("visual.bin");
            visual.seen=visual.bookmark=0;
            visual.take_main=false;
            visual.transactions={};
            trial=3;
            if (p==reviewCandidate) policy=ResourceMode::candidate;
        }
        if (p >= resourceLead && p < resourceNative)
        {
            const unsigned index = (p-resourceLead)/2;
            policy = validate ? validation[index].mode : automatic ? isolation[index].mode : resources;
            trial = validate ? (index>=3 ? 2 : 1) : (index>=8 ? 2 : 1);
        }
        else if (p >= resourceNative && p < resourceRestore)
        {
            trial = 3;
            policy = validate && p!=resourceNative ? ResourceMode::candidate : ResourceMode(p-resourceNative);
        }
        if (resources==ResourceMode::feasibility)
        {
            auto& census=*PI::storage();
            census.tracing=false;
            policy=ResourceMode::baseline;
            visual.curve=true;
            visual.sample=visual.repeat=visual.take_main=false;
            if (p>=resourceLead && p<resourceLead+std::size(curve))
            {
                policy=curve[p-resourceLead];
                if (!visual.output) visual.output=openNew("visual.bin");
                visual.seen=visual.bookmark=0;
                visual.transactions={};
                visual.second={};
                if (p==resourceLead+1 && !capturedConsumers)
                {
                    if (!ALProbeConsumers::open(openNew("consumers.bin"))) consumerError=true;
                    census.tracing=true;
                    capturedConsumers=true;
                }
            }
        }
        if (isolated())
        {
            // Fixed from process startup. A clean process never enables
            // preparation. Do not mix representations within a refresh.
            policy=resources==ResourceMode::guarded && p!=resourceRestore && c.phase!=tail &&
                c.phase!=aborted && c.phase!=done ? ResourceMode::guarded : ResourceMode::baseline;
            visual.curve=true;
            visual.sample=visual.repeat=visual.take_main=false;
            if (p==reviewOriginal)
            {
                comparePixels=(resources==ResourceMode::guarded || cpuOptions) && pilot &&
                    ::access((dir+"/pair-images").c_str(),F_OK)==0;
                pixelStart=c.start;
                if (!visual.output) visual.output=openNew("visual.bin");
                visual.seen=visual.bookmark=0;
                visual.transactions={};
                visual.second={};
            }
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
        if (isolated())
        {
            // No repeated windows after an interruption. Preserve the
            // partial session and let the offline comparison reject it.
            if (probeReset || elapsed>330*second) { c.enter(aborted,now); return; }
            if (p==resourceLead+2)
                cameraYaw=elapsed<(cpuTrial ? 60 : 40)*second ? float(.1745329252*std::sin(.6283185307*(double(elapsed)/second))) : 0.f;
            if (p==reviewOriginal)
            {
                auto& v=ALProbeReview::review;
                if (!v.output) { c.enter(aborted,now); return; }
                if (comparePixels)
                {
                    const auto age=now-pixelStart;
                    v.sample=age>=8*second;
                    if (v.seen<2 && age>=(63+v.seen*10)*second)
                    {
                        v.bookmark=v.seen;
                        v.take_main=true;
                    }
                    if (age<78*second || !quiescent || !safe) return;
                    if (v.seen!=2 || v.failures) { c.enter(aborted,now); return; }
                    if (v.phase==88) { c.enter(resourceRestore,now); return; }
                    // Ordinary updates latch the choice for all twelve faces.
                    // Keep the same anonymous probe IDs in all three windows.
                    ++v.phase;
                    ALProbeIntervention::requested=v.phase==87 || resources==ResourceMode::clean ?
                        ResourceMode::baseline : ResourceMode::guarded;
                    // Picture-only crossover at a completed transaction.
                    // Measured windows never change the process policy.
                    if (cpuTrial) ALProbePreparation::enabled=v.phase==87 ? 0u : cpuOptions;
                    pixelStart=now;
                    v.seen=v.bookmark=0;
                    v.sample=v.take_main=v.repeat=false;
                    v.transactions={};
                    v.second={};
                    return;
                }
                v.sample=elapsed>=3*second;
                if (v.seen<2 && elapsed>=(54+v.seen*10)*second)
                {
                    v.bookmark=v.seen;
                    v.take_main=true;
                }
            }
            if (!quiescent) return;
            if (cpuStudy && p==resourceLead)
            {
                // Optional ablations confined to the unmeasured lead. No
                // representation or diagnostic output bank switches here.
                // Latch only with no ordinary update in flight.
                namespace AP=ALProbePreparation;
                if (!safe) return;
                constexpr unsigned controls[]{0,AP::filter,AP::reuse,AP::prefix,AP::recipes};
                const unsigned step=unsigned(elapsed/(30*second));
                AP::enabled=step<std::size(controls) ? controls[step]&cpuOptions : cpuOptions;
                if (elapsed>=168*second) c.enter(Phase(p+1),now);
                return;
            }
            if (p==resourceLead && elapsed>=12*second) c.enter(Phase(p+1),now);
            else if (p==resourceLead+1 && elapsed>=(pilot ? 101 : 181)*second) c.enter(Phase(p+1),now);
            else if (p==resourceLead+2 && elapsed>=(cpuTrial ? 60 : 40)*second) c.enter(Phase(p+1),now);
            else if (p==resourceLead+3 && elapsed>=(cpuTrial ? 15 : 10)*second)
                c.enter(nativeWindow ? Phase(resourceNative+(resources==ResourceMode::guarded)) :
                         pilot ? reviewOriginal : resourceRestore,now);
            else if (p==resourceNative || p==resourceNative+1)
            {
                if (now<tracePoll) return;
                tracePoll=now+second/2;
                if (::access((dir+"/trace-"+std::to_string(p)).c_str(),F_OK)==0 || elapsed>=300*second)
                    c.enter(pilot ? reviewOriginal : resourceRestore,now);
            }
            else if (p==reviewOriginal && elapsed>=68*second) c.enter(resourceRestore,now);
            else if (p==resourceRestore && elapsed>=8*second) c.enter(tail,now);
            else if (c.phase==tail && elapsed>=5*second) c.enter(done,now);
            return;
        }
        if (resources==ResourceMode::feasibility && p>=resourceLead && p<resourceLead+std::size(curve))
        {
            if (consumerError || !ALProbeReview::review.output || elapsed>330*second)
            {
                c.enter(aborted,now);
                return;
            }
            if (probeReset)
            {
                // Keep the observed event and exclude interrupted refreshes
                // offline. No restarts or duplicate output keys.
                probeReset=false;
                ++resets;
            }
            auto& v=ALProbeReview::review;
            const auto delay=p==resourceLead+1 ? 150*second : 0;
            if (elapsed<delay) return;
            if (auto* a=ALProbeIntervention::storage().get(); a && a->tracing)
            {
                if (!quiescent) return;
                a->tracing=false;
                ALProbeConsumers::close();
            }
            const auto sampleTime=elapsed-delay;
            v.sample=sampleTime>=4*second;
            if (v.seen<2 && sampleTime>=(112+v.seen*10)*second)
            {
                v.bookmark=v.seen;
                v.take_main=true;
            }
            if (quiescent && sampleTime>=126*second)
                c.enter(p+1==resourceLead+std::size(curve) ? resourceRestore : Phase(p+1),now);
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
        const bool validate=resources==ResourceMode::candidate;
        if (validate && (p==resourceLead+13 || p==resourceLead+15))
        {
            cameraYaw=elapsed<40*second ? float(.1745329252*std::sin(.6283185307*(double(elapsed)/second))) : 0.f;
        }
        if (validate && (p==reviewOriginal || p==reviewCandidate))
        {
            auto& v=ALProbeReview::review;
            // Keep the owner's position and FOV fixed. Six relative headings
            // use the same timeline twice. The original heading is restored.
            static constexpr float offsets[]{0.f,-.35f,.35f,-.7f,.7f,1.05f};
            if (elapsed>=55*second && elapsed<121*second)
            {
                const auto t=unsigned(elapsed/second)-55;
                const auto index=t/11;
                cameraYaw=offsets[index];
                if (v.bookmark!=index) { v.bookmark=index; v.take_main=false; }
                if (t%11>=6 && v.seen<=index) v.take_main=true;
            }
            else cameraYaw=0.f;
        }
        if (!quiescent) return;
        if (p >= resourceLead && p < resourceNative)
        {
            const unsigned index = (p-resourceLead)/2;
            const bool lead = (p-resourceLead)%2 == 0;
            if (elapsed < second * (lead ? 14 : validate ? validation[index].seconds : isolation[index].seconds)) return;
            if (validate)
            {
                c.enter(p==resourceLead+15 ? resourceNative : Phase(p+1),now);
                return;
            }
            c.enter(!lead && resources != ResourceMode::automatic ? resourceRestore : Phase(p+1),now);
        }
        else if (p >= resourceNative && p < resourceRestore)
        {
            if (now < tracePoll) return;
            tracePoll = now + second/2;
            if (::access((dir+"/trace-"+std::to_string(p)).c_str(),F_OK)==0 || elapsed >= 300*second)
                c.enter(validate && p==resourceNative+1 ? reviewOriginal : Phase(p+1),now);
        }
        else if (validate && (p==reviewOriginal || p==reviewCandidate))
        {
            if (elapsed>=128*second) c.enter(p==reviewOriginal ? reviewCandidate : resourceRestore,now);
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
