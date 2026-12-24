// SPDX-License-Identifier: LGPL-2.1-or-later
// Included once by llappviewer.cpp after viewer and frame-clock declarations.
#include "../almetal/almetalprobepreparation.h"
#include "alframepacingaba.h"
#include "../almetal/almetalprobeintervention.h"
#include "../almetal/almetalprobeconsumers.h"
#include "../almetal/almetalproberecording.h"
#include "../almetal/almetalprobemips.h"
#include "alprobevisualreview.h"
#include "alprobefootprintcache.h"
#include "../almetal/almetaltexturetrial.h"
#include "../almetal/almetaltexturestudy.h"
#include "../almetal/almetalresidencycensus.h"
#include "alpacingspan.h"
#include "alprobereadiness.h"
#include "../almetal/almetalpacingbaseline.h"
#include "../almetal/almetalsurface.h"
#include <sys/stat.h>
#include <libproc.h>
#include <unistd.h>
#include <fcntl.h>
#include <os/signpost.h>
#include <bit>
#include <ctime>

namespace ALFramePacingABA
{
namespace Baseline = ALMetalPacingBaseline;
namespace
{
struct Settings final : LLControlGroup::ApplyFunctor
{
    std::FILE* file = nullptr;
    std::vector<boost::signals2::scoped_connection> links;
    std::atomic<Ns> changes{};
    void apply(const std::string& name, LLControlVariable* var) override
    {
        if (var->type() > TYPE_BOOLEAN) return;
        const std::string_view n(name);
        if (!n.starts_with("Render") && !n.starts_with("AlchemyRender") &&
            !n.starts_with("Avatar") && !n.starts_with("Terrain") &&
            !n.starts_with("Texture") && !n.starts_with("Metal") &&
            !n.starts_with("FSAA") && !n.starts_with("WindLight") &&
            !n.starts_with("FullScreen") && !n.starts_with("Shadow") &&
            !n.starts_with("DebugSession") && !n.starts_with("MaxParticle") &&
            n != "VSync" && n != "YieldTime" && n != "AutoTuneFPS" &&
            n != "WindowedMode" && n != "UseOcclusion" && n != "UseFSAA" &&
            n != "StatsFrametimeEventThreshold" && n != "ShowStatusBarFPS" &&
            n != "MainWorkTime" && n != "TargetFPS" && n != "FramePerSecondLimit" && n != "MaxFPS") return;
        std::fprintf(file, "%s\t%.17g\n", name.c_str(), double(var->getValue().asReal()));
        const auto index = links.size();
        links.emplace_back(var->getCommitSignal()->connect(
            [this,index](LLControlVariable*, const LLSD& val, const LLSD&)
            {
                ++changes;
                if (D::pacingEnabled()) D::recordMetrics(D::currentFrameTag(), "aba_setting",
                    {index, std::bit_cast<Ns>(double(val.asReal()))});
            }));
    }
};
struct Session
{
    Controller c;
    Settings settings;
    ALProbeReadiness::Gate gate;
    ALProbeReadiness::Status readiness;
    std::string dir, trigger, replicate, metalDone, profilerDone;
    Ns tracePoll = 0;
    Ns poll = 0, controlStart = 0, controlEnd = 0, nextSystem = 0, changes = 0;
    Ns display = 0, surfaceGeneration = 0;
    Ns interval = 0, priorCpu = 0, optionalCpu = 0, lastSummary = 0;
    Ns overhead = 0, ownerCPUStart = 0;
    const LLViewerRegion* region = nullptr;
    std::array<F32, 10> camera{};
    bool armed = false, finished = false, quiescent = false, invalid = false;
    bool safe = false, invalidate = false, observed = false;
    bool first = true;
    unsigned control = 1;
    os_log_t signposts = nullptr;
#include "altexturetrialphases.inl"
#include "alworkingsetphases.inl"
#include "alprobeinterventionphases.inl"
    Session()
    {
        const char* directory = ::getenv("ALCHEMY_METAL_FRAME_PACING_ABA");
        if (const char* forensic = ::getenv("ALCHEMY_METAL_PROBE_FORENSICS"))
        {
            if (directory) return;
            directory = forensic;
            c.forensic = true;
        }
        if (const char* residency = ::getenv("ALCHEMY_METAL_RESIDENCY"))
        {
            if (directory) return;
            directory = residency;
            c.forensic = c.residency = true;
        }
        if (const char* mode = ::getenv("ALCHEMY_METAL_TEXTURE_RESIDENCY_EXPERIMENT");
            mode && std::string_view(mode)!="off")
        {
            const std::string_view requested(mode);
            if (directory || (requested!="automatic" && requested!="observe" &&
                requested!="resident" && requested!="retain"))
            {
                LL_WARNS("Metal") << "Texture experiment off, conflicting or unknown mode" << LL_ENDL;
                return;
            }
            directory = ::getenv("ALCHEMY_METAL_TEXTURE_TRIAL_DIRECTORY");
            if (!directory || *directory!='/')
            {
                LL_WARNS("Metal") << "Texture experiment off, private directory required" << LL_ENDL;
                return;
            }
            experiment = requested;
            c.forensic = true;
        }
        if (const char* path = ::getenv("ALCHEMY_METAL_WORKING_SET_TRIAL"))
        {
            if (directory) return;
            directory = path;
            workingSet = c.forensic = true;
        }
        if (const char* mode = ::getenv("ALCHEMY_METAL_PROBE_RESOURCE_EXPERIMENT"))
        {
            if (directory) return;
            resources = ALProbeIntervention::parse(mode);
            if (!intervention()) return;
            directory = ::getenv("ALCHEMY_METAL_PROBE_RESOURCE_DIRECTORY");
            workingSet = c.forensic = true;
        }
        if (!directory || *directory != '/') return;
        struct stat st{};
        if (::lstat(directory, &st) || !S_ISDIR(st.st_mode) || st.st_uid != ::geteuid() ||
            (st.st_mode & 0777) != 0700 || ::getenv("ALCHEMY_METAL_DIAGNOSTIC_DIRECTORY")) return;
        dir = directory;
        if (intervention())
        {
            ALProbeIntervention::storage().reset(new (std::nothrow) ALProbeIntervention::Audit);
            if (!ALProbeIntervention::storage()) { dir.clear(); return; }
            pilot=isolated() && ::access((dir+"/pilot").c_str(),F_OK)==0;
            nativeWindow=isolated() && ::access((dir+"/native").c_str(),F_OK)==0;
            ALProbeIntervention::isolation=isolated();
            const char* cpu=::getenv("ALCHEMY_METAL_PROBE_CPU_EXPERIMENT");
            cpuTrial=isolated() && cpu && (std::string_view(cpu)=="off" || ALProbePreparation::options(cpu));
            if (cpuTrial)
            {
                ALProbePreparation::configure(true,cpu);
                cpuOptions=ALProbePreparation::enabled;
                cpuStudy=pilot && (cpuOptions==ALProbePreparation::all ||
                    cpuOptions==ALProbePreparation::prepared) &&
                    ::access((dir+"/cpu-study").c_str(),F_OK)==0;
                LL_INFOS("Metal") << "Ordinary probe CPU trial " << cpu << LL_ENDL;
            }
            ALProbeMips::guarded=resources==ResourceMode::guarded;
            ALProbeMips::enabled=resources==ResourceMode::candidate || resources==ResourceMode::feasibility ||
                resources==ResourceMode::guarded;
            if (resources==ResourceMode::guarded) ALProbeIntervention::requested=ResourceMode::guarded;
            LL_INFOS("Metal") << "Probe resource trial armed, fixes 1 and 2 off" << LL_ENDL;
        }
        else if (workingSet) LL_INFOS("Metal") << "Working set trial armed, predictive residency off" << LL_ENDL;
        if (c.residency) ALResidencyCensus::enabled.store(true);
        if (!experiment.empty()) LL_INFOS("Metal") << "TextureResidency trial armed mode="
            << std::string(experiment) << " effective=off" << LL_ENDL;
        trigger = dir + "/start";
        replicate = dir + "/replicate";
        metalDone = dir + "/metal_done";
        profilerDone = dir + "/profile_done";
        signposts = os_log_create("org.alchemy.viewer", "MetalFramePacingABA");
        LL_INFOS("Metal") << (c.residency ? "MetalResidencyCensus" : c.forensic ? "MetalProbeForensics" : "MetalFramePacingABA")
            << " waiting for owner. No collection yet." << LL_ENDL;
    }
    std::FILE* openNew(const std::string& name)
    {
        int fd = ::open((dir + "/" + name).c_str(), O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0600);
        if (fd < 0) return nullptr;
        auto* f = ::fdopen(fd, "w");
        if (!f) ::close(fd);
        return f;
    }
    void notice(Ns now)
    {
        if (intervention())
        {
            auto& audit = *ALProbeIntervention::storage();
            if (c.phase == resourceLead && !audit.output) audit.output = openNew("material.bin");
            // One detail traversal for the first lead of each distinct mode.
            audit.lead = !isolated() && resources!=ResourceMode::candidate && resources!=ResourceMode::feasibility && (c.phase == resourceLead || c.phase == resourceLead+2 ||
                          c.phase == resourceLead+6 || c.phase == resourceLead+10 ||
                          c.phase == resourceLead+12) && audit.detail_rows < 1500000;
            audit.detail_tx = 0;
            noticeResources();
        }
        else if (workingSet) noticeAccounting(now);
        if (c.residency && c.phase == detail1 &&
            !ALResidencyCensus::openStream(openNew("census.bin")))
        {
            LL_WARNS("Metal") << "Cannot open the private resource census" << LL_ENDL;
            c.enter(aborted, now);
        }
        if (c.residency && c.phase != detail1 && c.phase != metal) ALResidencyCensus::closeStream();
        if (!experiment.empty())
        {
            ALTextureTrial::measuring.store(c.phase >= fixOff);
            const auto s = ALTextureTrial::status();
            LL_INFOS("Metal") << "TextureResidency trial=" << trial << " phase=" << unsigned(c.phase)
                << " stage=" << unsigned(s.stage) << " epoch=" << s.epoch << " retained=" << s.retained
                << " bytes=" << s.bytes << " requests=" << s.requests << " attached=" << s.attached
                << " readers=" << s.readers << " failure=" << s.failure << LL_ENDL;
        }
        if (c.forensic) D::setForensicsTier(c.tier());
        LL_INFOS("Metal") << "MetalFramePacingABA phase=" << unsigned(c.phase) << " mach_ns=" << now
            << " ready=" << readiness.consecutive_ready_frames << " degraded=" << c.degraded
            << " outstanding=" << D::ordinaryOutstanding() << LL_ENDL;
        os_signpost_event_emit(signposts, OS_SIGNPOST_ID_EXCLUSIVE, "ABA phase", "phase=%u", unsigned(c.phase));
        D::recordMetrics({}, "aba_transition", {unsigned(c.phase), now, c.degraded, experiment.empty() && !workingSet ? unsigned(c.replicate) : trial});
    }
    void finish()
    {
        Baseline::active.store(0);
        if (!experiment.empty())
        {
            ALTextureTrial::measuring.store(false);
            ALTextureTrial::release();
        }
        if (workingSet)
        {
            if (intervention())
            {
                ALProbeConsumers::close();
                ALProbeIntervention::requested = ResourceMode::baseline;
                ALProbeIntervention::recording.store(false);
                ALProbeIntervention::isolation=false;
                if (cpuTrial) ALProbePreparation::configure(false,{});
                if (auto* a = ALProbeIntervention::storage().get(); a && a->output)
                {
                    if (std::fclose(a->output) || a->errors)
                        LL_WARNS("Metal") << "Probe resource detail incomplete" << LL_ENDL;
                }
                ALProbeIntervention::storage().reset();
                if (isolated() || resources==ResourceMode::candidate || resources==ResourceMode::feasibility)
                {
                    ALProbeMips::release();
                    auto& v=ALProbeReview::review;
                    if (v.output)
                    {
                        if (std::fclose(v.output)) ++v.failures;
                        v.output=nullptr;
                        LL_INFOS("Metal") << "Probe review bytes=" << v.bytes << " errors=" << v.failures << LL_ENDL;
                    }
                }
            }
            cameraYaw = 0.f;
            referenceEye = {};
            configureAccounting(false, false);
            ALTextureTrial::measuring.store(false);
            ALResidencyCensus::closeStream();
        }
        settings.links.clear();
        ALProbeReadiness::requestObservation(false);
        // A private owner-created request can close this unattended run
        // normally, after writers and controls are deactivated.
        if (armed && intervention() && ::access((dir+"/quit-when-finished").c_str(),F_OK)==0)
            LLAppViewer::instance()->requestQuit();
        finished = true;
    }
    bool beginCapture(bool prepare = false)
    {
        D::Config cfg;
        cfg.pacing = true;
        cfg.path = dir + (prepare ? "/warmup.jsonl" : "/diagnostic.jsonl");
        const auto& version = LLVersionInfo::instance();
        cfg.source_sha = version.getSourceRevision();
        cfg.build_id = version.getVersion() + "-" + version.getBuildConfig();
        cfg.max_duration_seconds = workingSet || !experiment.empty() ? 2600 : c.forensic ? 2000 : 1200;
        cfg.max_bytes = (workingSet || !experiment.empty() ? 14ULL : 8ULL) << 30;
        std::string error;
        if (intervention()) ALProbeIntervention::configureRecording(cfg);
        if (!D::start(cfg, &error))
        {
            LL_WARNS("Metal") << "MetalFramePacingABA start failed " << error << LL_ENDL;
            return false;
        }
        ALProbeReadiness::requestObservation(true);
        c.enter(prepare || !c.forensic ? warmup : intervention() ? resourceLead : workingSet ? wsLeadA1 : experiment.empty() ? settleNormal : fixOff, D::machTimeNs());
        notice(c.start);
        return true;
    }
    void reference(Ns now)
    {
        if (!controlStart)
        {
            if (!gFocusMgr.getAppHasFocus() || !gViewerWindow || !gAgent.getRegion() || gTeleportDisplay ||
                !gViewerWindow->getWindow() || gViewerWindow->getWindow()->getMinimized() ||
                LLStartUp::getStartupState() < STATE_STARTED) return;
            if (control == 1)
            {
                settings.file = openNew("runtime.tsv");
                if (!settings.file) { finish(); return; }
                gSavedSettings.applyToAll(&settings);
                std::fclose(settings.file);
                settings.file = nullptr;
            }
            controlStart = now;
            Baseline::active.store(control);
            LL_INFOS("Metal") << "MetalFramePacingABA minimal control " << control << LL_ENDL;
        }
        if (!controlEnd && now-controlStart >= (workingSet || c.residency || !experiment.empty() ? 8 : c.forensic ? 45 : 30)*second)
        {
            Baseline::active.store(0);
            controlEnd = now;
        }
        if (!controlEnd || now-controlEnd < 2*second) return;
        auto& w = Baseline::windows[control-1];
        const unsigned n = w.next.load();
        if (auto* f = openNew("control" + std::to_string(control) + ".csv"))
        {
            std::fprintf(f, "start_ns,end_ns,reserved,slot,presented_seconds\n");
            for (unsigned i=0; i<n && i<w.times.size(); ++i)
                std::fprintf(f,"%llu,%llu,%u,%u,%.17g\n", (unsigned long long)controlStart,
                    (unsigned long long)controlEnd, n, i, w.times[i].load());
            std::fclose(f);
        }
        else LL_WARNS("Metal") << "MetalFramePacingABA control write failed" << LL_ENDL;
        if (control == 1 && beginCapture()) return;
        finish();
        LL_INFOS("Metal") << "MetalFramePacingABA collection ended" << LL_ENDL;
    }
    void begin()
    {
        if (dir.empty() || finished) return;
        const Ns now = D::machTimeNs();
        if (!armed)
        {
            if (now < poll) return;
            poll = now + second/2;
            if (::access(trigger.c_str(), F_OK) != 0) return;
            armed = true;
            poll = now + 3*second;
        }
        if (now < poll) return;
        if (c.phase == idle && c.forensic)
        {
            if (!gFocusMgr.getAppHasFocus() || !gViewerWindow || !gAgent.getRegion() || gTeleportDisplay ||
                !gViewerWindow->getWindow() || gViewerWindow->getWindow()->getMinimized() ||
                LLStartUp::getStartupState() < STATE_STARTED) return;
            if (isolated() && ::access((dir+"/eye.bin").c_str(),F_OK)==0)
            {
                ReferenceEye bookmark;
                auto* file=std::fopen((dir+"/eye.bin").c_str(),"rb");
                bool valid=file && std::fread(bookmark.values,sizeof(float),7,file)==7 &&
                    std::fgetc(file)==EOF && !std::ferror(file);
                if (file) std::fclose(file);
                const auto& v=bookmark.values;
                for (auto value:v) valid=valid && std::isfinite(value);
                const auto& eye=LLViewerCamera::instance();
                const auto delta=eye.getOrigin()-LLVector3(v[0],v[1],v[2]);
                if (!valid || !delta.isFinite() || delta.lengthSquared()>48.f*48.f ||
                    std::abs(LLVector3(v[3],v[4],v[5]).lengthSquared()-1.f)>1.e-5f ||
                    std::abs(v[5])>.999f || std::abs(v[6]-eye.getView())>.0001f)
                {
                    LL_WARNS("Metal") << "Invalid or distant probe review eye" << LL_ENDL;
                    finish();
                    return;
                }
                bookmark.region=gAgent.getRegion();
                referenceEye=bookmark;
                LL_INFOS("Metal") << "Probe review eye armed" << LL_ENDL;
            }
            if (!beginCapture(true)) finish();
            return;
        }
        if (c.phase == idle || c.phase == baseline || control == 2) { reference(now); return; }
        if (!D::pacingEnabled())
        {
            c.enter(aborted, now);
            notice(now);
            D::stop();
            finish();
            return;
        }
        if (c.checkReplication(now))
            c.replicate = ::access(replicate.c_str(), F_OK) == 0;
        const auto before = c.phase;
        if (c.residency && before == metal && now-c.start >= 45*second)
            ALResidencyCensus::closeStream();
        bool trace_finished = false;
        if ((before == metal || before == profiler) && now >= tracePoll)
        {
            tracePoll = now + second;
            trace_finished = ::access((before == metal ? metalDone : profilerDone).c_str(), F_OK) == 0;
        }
        if (intervention()) advanceResources(now);
        else if (workingSet) advanceAccounting(now);
        else if (!experiment.empty()) advanceTexture(now);
        else c.advance(now, readiness.admitted(), safe, quiescent && D::ordinaryOutstanding()==0,
                  invalidate, trace_finished);
        if (before != c.phase) notice(now);
        if (c.phase == baseline)
        {
            ALProbeReadiness::requestObservation(false);
            D::stop();
            poll = now + 2*second;
            return;
        }
        if (c.phase == aborted || c.phase == done)
        {
            ALProbeReadiness::requestObservation(false);
            D::stop();
            control = 2;
            controlStart = controlEnd = 0;
            poll = now + 2*second;
            if (c.phase == aborted) finish();
            return;
        }
        if (workingSet) ownerCPUStart = clock_gettime_nsec_np(CLOCK_THREAD_CPUTIME_ID);
        observed = quiescent = invalid = false;
        overhead = D::machTimeNs() - now;
    }
    void end(const D::FrameRecord& f)
    {
        if (c.phase == idle || c.phase == done || c.phase == aborted || c.phase == baseline || !D::pacingEnabled()) return;
        const Ns now = D::machTimeNs();
        const D::FrameTag tag{gFrameCount, D::ViewKind::main, -1};
        if (workingSet && accountingTrial)
        {
            const Ns ownerCPUEnd = clock_gettime_nsec_np(CLOCK_THREAD_CPUTIME_ID);
            rusage_info_v2 usage{};
            const bool valid = ::proc_pid_rusage(::getpid(), RUSAGE_INFO_V2,
                reinterpret_cast<rusage_info_t*>(&usage)) == 0;
            auto* window = gViewerWindow ? gViewerWindow->getWindow() : nullptr;
            const auto* gpu = window ? window->getMetalDevice() : nullptr;
            D::recordMetrics(tag,"fx2_owner",{f.iteration_id,ownerCPUStart,ownerCPUEnd,valid,
                usage.ri_phys_footprint,usage.ri_resident_size,gpu ? gpu->currentAllocatedSize() : 0,
                ALNativeFrameBudget::instance().snapshot().memory_pressure});
        }
        const auto* regionNow = gAgent.getRegion();
        const auto& res = gPipeline.getMetalMainResolutionStatus();
        const auto& out = gPipeline.getMetalDisplayOutputStatus();
        const auto* surface = gGL.getMetalPresentationSurface();
        const auto info = surface ? surface->info() : ALMetalSurfaceInfo{};
        const auto r = ALProbeReadiness::observe(gFrameCount);
        readiness = gate.observe(gFrameCount, r ? &*r : nullptr);
        auto& eye = LLViewerCamera::instance();
        const auto a = eye.getOrigin(), v = eye.getAtAxis(), u = eye.getUpAxis();
        const std::array<F32,10> current{a.mV[0],a.mV[1],a.mV[2], v.mV[0],v.mV[1],v.mV[2],
            u.mV[0],u.mV[1],u.mV[2],eye.getView()};
        if (first)
        {
            first = false;
            display = out.display_id;
            surfaceGeneration = info.generation;
            region = regionNow;
            camera = current;
            changes = settings.changes.load();
        }
        bool drift = false;
        Ns hash = 14695981039346656037ull;
        for (size_t i=0;i<current.size();++i)
        {
            hash = (hash ^ std::bit_cast<std::uint32_t>(current[i])) * 1099511628211ull;
            drift |= std::abs(camera[i]-current[i]) > (i < 3 ? 0.02f : 0.001f);
        }
        const bool changed = changes != settings.changes.load();
        const bool lostWorld = !regionNow || region != regionNow || !f.native_exact ||
            (f.end_flags & (4|8|16|32)) || f.end_teleport_state != LLAgent::TELEPORT_NONE;
        const bool displayChange = out.display_id != display || info.generation != surfaceGeneration;
        const bool modeChange = !res.known || res.requested != 4 || res.effective != 2 ||
            gPipeline.isMetalFrameInterpolationEnabled();
        safe = r && readiness.valid && r->enabled && r->layout_ready && r->default_ready && !r->reset &&
               !r->paused && !invalid && observed && !lostWorld && !modeChange;
        // An ordinary probe reset can occur without a surface, scene or user
        // setting change. In a clean diagnostic interval, retain the incomplete
        // window and require a fresh warm-up and a full new window. Never
        // continue over a changed configuration or a native trace boundary.
        probeReset = intervention() && r && r->reset &&
            ((c.phase >= resourceLead && c.phase < resourceNative) ||
             (comparePixels && c.phase==reviewOriginal));
        const bool rebuilding = intervention() && (probeReset || c.phase == resourceRewarm);
        invalidate = (c.freezing() && !safe) || (c.phase != warmup &&
            (modeChange || region != regionNow || displayChange || (!rebuilding && r && r->reset)));
        if (workingSet && accountingTrial)
        {
            const auto s = ALTextureTrial::status();
            D::recordMetrics(tag,"fx2_status",{trial,fastAccounting(),ALTextureTrial::tracking.load(),
                unsigned(s.stage),s.retained,s.requests,s.attached,std::bit_cast<std::uint32_t>(cameraYaw)});
            if (intervention())
                D::recordMetrics(tag, "fx3_phase", {unsigned(resources), unsigned(ALProbeIntervention::requested),
                    unsigned(c.phase), trial, unsigned(quiescent), unsigned(safe), unsigned(fastAccounting()), unsigned(s.stage)});
            if (isolated() || resources==ResourceMode::candidate || resources==ResourceMode::feasibility)
            {
                const auto& cache=ALProbeFootprints::stats;
                D::recordMetrics(tag,"fx3_proofs",{cache.hits,cache.misses,cache.bypass,cache.replaced,
                    cache.scan_ns,cache.disallowed,cache.invalid_hits,sizeof(ALProbeFootprints::Cache)});
                const auto& m=ALProbeMips::stats;
                if (isolated())
                    D::recordMetrics(tag,"fx4_budget",{m.pending.load(),m.retiring.load(),m.slots.load(),
                        m.tables.load(),m.protected_slots.load(),m.preparation_cpu.load(),m.metadata_cpu.load(),pilot});
                D::recordMetrics(tag,"fx3_mips",{m.live.load(),m.high.load(),m.created.load(),
                    m.refused.load(),m.retired.load(),m.invalidated.load(),m.evicted.load(),m.failed.load()});
                D::recordMetrics(tag,"fx3_mip_cost",{m.attempts.load(),m.bytes.load(),m.create_ns.load(),
                    m.qualified.load(),m.geometry_ns.load(),unsigned(c.phase),ALProbeMips::enabled.load(),
                    std::bit_cast<U32>(cameraYaw)});
                if (ALProbeReview::review.on() || referenceEye.region)
                {
                    D::recordMetrics(tag,"fx3_camera",{ALProbeReview::review.bookmark,
                        std::bit_cast<U32>(current[0]),std::bit_cast<U32>(current[1]),std::bit_cast<U32>(current[2]),
                        std::bit_cast<U32>(current[3]),std::bit_cast<U32>(current[4]),std::bit_cast<U32>(current[5]),
                        std::bit_cast<U32>(current[9])});
                }
            }
            recordAccounting();
            invalidate |= changed || gTeleportDisplay || f.end_teleport_state != LLAgent::TELEPORT_NONE ||
                s.stage != ALTextureTrial::Stage::off || ALTextureTrial::tracking.load() || s.attached;
        }
        if (!experiment.empty() && c.phase >= fixOff)
        {
            const auto s = ALTextureTrial::status();
            D::recordMetrics(tag,"fx1_status",{trial,unsigned(s.stage),s.epoch,s.failure,s.readers,s.retained,s.bytes,s.attached});
            invalidate |= changed || gTeleportDisplay || f.end_teleport_state != LLAgent::TELEPORT_NONE;
        }
        const auto stats = D::statistics();
        const Ns dropped = stats.dropped_budget + stats.dropped_contention + stats.dropped_full;
        const Ns flags = Ns(quiescent) | Ns(invalid || !observed)<<1 | Ns(readiness.admitted())<<2 |
            Ns(readiness.membership_changed)<<3 | Ns(c.freezing())<<4 | Ns(bool(f.end_flags & 2))<<5 |
            Ns(bool(f.end_flags & 512))<<6 | Ns(drift)<<7 | Ns(changed || modeChange)<<8 |
            Ns(lostWorld)<<9 | Ns(r && r->reset)<<10 | Ns(dropped || stats.io_errors)<<11 |
            Ns(c.degraded)<<12 | Ns(displayChange)<<13;
        D::recordMetrics(tag,"aba_phase",{unsigned(c.phase),c.start, f.start_mach_ns-c.start,
            gFrameCount,f.iteration_id,flags,D::ordinaryOutstanding(),readiness.consecutive_ready_frames});
        D::recordMetrics(tag,"aba_camera",{hash, regionNow != region, info.width,info.height,
            res.scene_width,res.scene_height,Ns(std::max(0,gObjectList.getAvatarCount())),
            Ns(std::max(0,LLVOAvatar::sNumVisibleAvatars))});
        D::recordMetrics(tag,"aba_mode",{Ns(res.requested),Ns(res.effective),res.known,
            gPipeline.isMetalFrameInterpolationEnabled(),out.edr,info.display_sync_enabled,
            info.maximum_drawable_count,info.generation});
        if (r) D::recordMetrics(tag,"aba_ready",{r->assigned,r->incomplete,r->unpublished_pairs,
            r->fading,r->main_visible,r->default_ready,r->layout_ready,r->reset});
        const auto bgt = ALNativeFrameBudget::instance().snapshot();
        D::recordMetrics(tag,"aba_load",{bgt.optional_views_this_frame,bgt.optional_views_in_flight,
            bgt.uploads_this_frame,bgt.upload_bytes_this_frame,bgt.scene_publications_this_frame,
            bgt.maintenance_this_frame,bgt.streaming.queued_requests,bgt.streaming.pressure_requests});
        D::recordMetrics(tag,"aba_work",{bgt.frame,optionalCpu,priorCpu,bgt.required_main_cpu_ns,
            bgt.scene_bytes_this_frame,bgt.maintenance_bytes_this_frame,gMainloopWork.size(),bgt.uploads_in_flight});
        if (now >= nextSystem)
        {
            nextSystem = now + second;
            if (workingSet || !experiment.empty()) D::recordMetrics(tag,"fx1_thermal",{ALTextureTrial::thermal()});
            const auto memory = LLMemory::getMemoryBudgetSnapshot();
            if (auto* fetch = LLAppViewer::getTextureFetch())
                D::recordMetrics(tag,"aba_stream",{Ns(fetch->getNumRequests()),Ns(fetch->getNumHTTPRequests()),
                    Ns(gTextureList.getNumImages()),std::bit_cast<std::uint32_t>(LLViewerTexture::sDesiredDiscardBias),
                    gMessageSystem ? Ns(gMessageSystem->mTotalBytesIn) : 0,
                    gViewerWindow && gViewerWindow->getWindow() && gViewerWindow->getWindow()->getFullscreen(),
                    Ns(gObjectList.getNumObjects()),Ns(out.output_epoch)});
            D::recordMetrics(tag,"aba_system",{memory.os_available_kb.value(),memory.process_headroom_kb.value(),
                bgt.native_driver_allocated_bytes,bgt.native_budget_bytes,LLMemory::getAllocatedMemKB().value(),
                Ns(out.headroom*1000),Ns(out.potential_headroom*1000),info.extended_dynamic_range});
            if (now >= lastSummary + 15*second)
            {
                lastSummary = now;
                LL_INFOS("Metal") << "MetalFramePacingABA progress phase=" << unsigned(c.phase)
                    << " elapsed=" << (now-c.start)/second << " ready=" << readiness.consecutive_ready_frames
                    << " flags=" << flags << " drops=" << dropped << " bytes=" << stats.bytes_written
                    << " main=" << res.scene_width << "x" << res.scene_height << " output="
                    << info.width << "x" << info.height << " effective=" << res.effective << LL_ENDL;
            }
        }
        D::recordMetrics(tag,"aba_monitor",{overhead,D::machTimeNs()-now,dropped,stats.io_errors,
            stats.queued,stats.written,stats.bytes_written,stats.attempted});
    }
};
Session& session() { static Session s; return s; }
}
bool freezeRequested() noexcept
{
    return D::pacingEnabled() && session().c.freezing();
}
void probeState(bool quiet, bool bad) noexcept
{
    auto& s = session();
    s.observed = true;
    s.quiescent = quiet;
    s.invalid |= bad;
}
void queue(unsigned boundary)
{
    if (!D::pacingEnabled() || !gViewerWindow || !gViewerWindow->getWindow()) return;
    if (auto* scheduler = gViewerWindow->getWindow()->getMetalFrameScheduler())
    {
        auto stats = scheduler->stats();
        D::recordMetrics(D::currentFrameTag(),"aba_queue",{boundary,scheduler->lastSubmittedSerial(),
            stats.in_flight,stats.maximum_in_flight,gPipeline.maxFramesAhead(),stats.completed,stats.failed});
    }
}
}
