/** One ordinary main-world Temporal stream; included inside MetalWorldSimpleCapture. */
    std::unique_ptr<ALMetalTemporalScaler> temporal_scaler;
    std::unique_ptr<ALMetalAuroraReconstructor> aurora_reconstructor;
    ALMetalAuroraDescriptor aurora_descriptor;
    ALMetalAuroraReconstructor::Ticket aurora_ticket = 0;
    bool aurora_selected = false;
    std::unique_ptr<ALMetalRenderTarget> aurora_opaque_color;

    void invalidateReconstruction() noexcept
    {
        if (temporal_scaler) temporal_scaler->invalidate();
        if (aurora_reconstructor) aurora_reconstructor->invalidate();
    }
    bool submitReconstruction(std::string* error)
    {
        if (aurora_selected)
        {
            if (!aurora_reconstructor || !aurora_ticket || !aurora_reconstructor->submitted(aurora_ticket,error)) return false;
            aurora_ticket = 0;
            return true;
        }
        if (!temporal_scaler || !temporal_ticket || !temporal_scaler->submitted(temporal_ticket,error)) return false;
        temporal_ticket = 0;
        return true;
    }
    ALMetalTemporalScalerStats reconstructionStats() const noexcept
    {
        if (aurora_selected && aurora_reconstructor)
        {
            const auto source=aurora_reconstructor->stats();
            ALMetalTemporalScalerStats result;
            result.creation_successes=source.creation_successes;
            result.prepare_reuses=source.prepare_reuses;
            result.encoded_calls=source.encoded_calls;
            result.submitted_calls=source.submitted_calls;
            result.abandoned_calls=source.abandoned_calls;
            result.reset_calls=source.reset_calls;
            result.gpu_failures=source.gpu_failures;
            result.pending_submissions=source.pending_submissions;
            result.history_valid=source.history_valid;
            return result;
        }
        return temporal_scaler ? temporal_scaler->stats() : ALMetalTemporalScalerStats{};
    }
    ALMetalTemporalWorldHistory temporal_history;
    ALMetalTemporalScalerDescriptor temporal_descriptor;
    std::shared_ptr<const ALMetalWorldViewInputs> temporal_opaque_inputs;
    std::unique_ptr<ALMetalRenderTarget> temporal_raw_output, temporal_resolved_output, temporal_motion;
    // Forward alpha-depth is allowed to update the G-buffer attachment. Keep
    // the original opaque visibility for matching composite motion afterward.
    std::unique_ptr<ALMetalRenderTarget> temporal_opaque_depth;
    std::unique_ptr<ALMetalRenderTarget> temporal_water_inputs;
    ALMetalTemporalScaler::Ticket temporal_ticket = 0;
    std::array<F32, 2> temporal_jitter{};
    U64 temporal_world_serial = 0, temporal_gpu_failures = 0;
    bool temporal_effective = false, temporal_encoded = false, temporal_submitted = false, temporal_stream_selected = false;
    bool spatial_interpolation_effective = false, spatial_motion_encoded = false, spatial_motion_submitted = false;
    ALNativeFrameBudget::Lease spatial_generation_credit;
    struct SpatialMotionPredecessor
    {
        U64 world = 0;
        std::array<U32,4> dimensions{};
        std::array<F64,3> origin{};
        bool reverse_z = true, underwater = false;
        ALMetalRetainedBackground::Context context;
    };
    std::optional<SpatialMotionPredecessor> spatial_motion_predecessor, spatial_motion_pending;
    bool spatial_generation_budget_skipped = false, spatial_generation_display_skipped = false;
    bool motionHistoryActive() const noexcept { return temporal_effective || spatial_interpolation_effective; }
    bool submittedMotionWorld() const noexcept { return temporal_submitted || spatial_motion_submitted; }
    std::vector<std::shared_ptr<const ALMetalCommandCompletion>> motion_world_completions;
    bool pollMotionWorlds()
    {
        bool failed = false;
        std::size_t keep = 0;
        for (const auto& completion : motion_world_completions)
        {
            if (completion->status() == ALMetalCommandStatus::error ||
                completion->status() == ALMetalCommandStatus::unknown) failed = true;
            else if (!completion->isComplete()) motion_world_completions[keep++] = completion;
        }
        motion_world_completions.resize(keep);
        if (failed) { temporal_history.invalidate(); spatial_motion_predecessor.reset(); interpolation_last_real_time = 0.; }
        return !failed;
    }
    std::string temporal_fallback;
    LLVector3 temporal_camera_position, temporal_previous_camera_position;
    LLVector3 temporal_camera_direction, temporal_previous_camera_direction;
    bool temporal_previous_camera_valid = false;
    struct AnimatedAlphaConfiguration
    {
        bool enabled = true;
        S32 strength = 0;
        bool parallax_history = true;
        bool operator==(const AnimatedAlphaConfiguration&) const = default;
    };
    std::optional<AnimatedAlphaConfiguration> animated_alpha_configuration;
    bool animated_alpha_stabilization_active = false;
    bool animated_alpha_parallax_history_active = false;
    F32 animated_alpha_reactivity = 0.f;
    ALMetalFrameInterpolatorFrame interpolation_camera;
    F64 interpolation_world_time = 0., interpolation_last_real_time = 0.;
    ALNativeFrameBudget::Frame interpolation_budget_frame = 0;

    // Only discontinuous sky inputs belong here. Camera matrices, cloud scroll,
    // time and the frame-owned star attachment must not invalidate a static dome.
    struct TemporalSkyIdentity
    {
        bool visible = false;
        std::array<U32, 2> layers{};
        std::array<std::pair<U64, U64>, 10> maps{};
        std::array<F32, 12> hdri_rotation{};
        F32 hdri_split = 0.f;
        bool operator==(const TemporalSkyIdentity&) const = default;
    };
    std::optional<TemporalSkyIdentity> temporal_previous_sky, temporal_pending_sky;

    bool stageTemporalSky(const ALMetalWorldModernSkyScene* sky)
    {
        TemporalSkyIdentity current;
        if (sky)
        {
            current.visible = true;
            current.layers = {sky->constants.config[0], sky->constants.config[1]};
            const ALMetalTexture* maps[] = {sky->rainbow_texture, sky->halo_texture, sky->hdri_texture,
                sky->sun_texture, sky->sun_next_texture, sky->moon_texture, sky->bloom_texture,
                sky->bloom_next_texture, sky->cloud_texture, sky->cloud_next_texture};
            const auto& c = sky->constants;
            const bool hdri = (c.config[0] & 128u) != 0u;
            const bool dome = !hdri || c.transfer[1] < 1.f;
            const bool active[] = {dome && c.dome.optics[0] != 0.f, dome && c.dome.optics[2] != 0.f,
                hdri && c.transfer[1] > 0.f,
                !hdri && (c.config[0] & 4u), !hdri && (c.config[0] & 4u) && c.body[0] > 0.f,
                !hdri && (c.config[0] & 8u),
                !hdri && (c.config[0] & 2u), !hdri && (c.config[0] & 2u) && c.body[3] > 0.f,
                !hdri && (c.config[0] & 64u), !hdri && (c.config[0] & 64u) && c.clouds.parameters[2] > 0.f};
            for (std::size_t i = 0; i < current.maps.size(); ++i)
                if (active[i] && maps[i]) current.maps[i] = {maps[i]->resourceView().identity(), maps[i]->resourceView().generation()};
            if (sky->constants.config[0] & 128u)
            {
                std::copy_n(&sky->constants.hdri_rotation[0][0], current.hdri_rotation.size(), current.hdri_rotation.begin());
                current.hdri_split = sky->constants.transfer[1];
            }
        }
        const bool changed = !temporal_previous_sky || *temporal_previous_sky != current;
        temporal_pending_sky = current;
        return changed;
    }

    bool encodeRealMotion(const ALMetalWorldOpaquePostDeferredScene& scene, std::string* error)
    {
        ALMetalWorldTemporalMotionScene motion;
        motion.opaque_scene = temporal_opaque_inputs ? &temporal_opaque_inputs->scene() : nullptr;
        motion.forward_scene = &scene;
        motion.modern_sky = modern_sky_valid && modern_sky_drawn ? &modern_sky.scene : nullptr;
        motion.reject_sky_history = stageTemporalSky(motion.modern_sky);
        motion.depth = target ? target->depthStencilTexture() : nullptr;
        motion.opaque_depth = temporal_opaque_depth ? temporal_opaque_depth->colorTexture(0) : nullptr;
        const auto& opaque = temporal_history.previousOpaque();
        const auto& forward = temporal_history.previousForward();
        motion.previous_opaque = opaque.data(); motion.previous_opaque_count = opaque.size();
        motion.previous_forward = forward.data(); motion.previous_forward_count = forward.size();
        std::copy(temporal_history.clipToPrevious().begin(),temporal_history.clipToPrevious().end(),motion.clip_to_previous_clip);
        std::copy(temporal_jitter.begin(),temporal_jitter.end(),motion.jitter_pixels);
        motion.width=width; motion.height=height; motion.reverse_z=reverse_z;
        motion.reset=temporal_history.resetRequired();
        motion.animated_alpha_stabilization = animated_alpha_stabilization_active;
        motion.animated_alpha_parallax_history = animated_alpha_parallax_history_active;
        motion.animated_alpha_reactivity = animated_alpha_reactivity;
        LLMatrix4a inverse_projection;
        inverse_projection.setInverse(LLViewerCamera::getCurrent().getProjection());
        std::copy_n(inverse_projection.getF32ptr(),16,motion.inverse_projection);
        if (scene.water_surface)
        {
            motion.reject_water=true; motion.water_inputs=temporal_water_inputs.get();
            std::copy_n(scene.water_surface->field.water_plane,4,motion.eye_water_plane);
            motion.water_rejection_margin=scene.water_surface->waves
                ? std::abs(scene.water_surface->wave_reach_amplitude[1]) : 0.f;
        }
        temporal_motion = motion.opaque_scene
            ? renderer->renderTemporalMotion(motion,error,std::move(temporal_motion)) : nullptr;
        return temporal_motion != nullptr;
    }

    void abandonTemporalFrame() noexcept
    {
        if (temporal_scaler && temporal_ticket) temporal_scaler->abandon(temporal_ticket);
        if (aurora_reconstructor && aurora_ticket) aurora_reconstructor->abandon(aurora_ticket);
        aurora_ticket = 0;
        temporal_ticket = 0;
        temporal_history.abandon();
        temporal_encoded = false;
        spatial_motion_encoded = false;
        temporal_opaque_inputs.reset();
        temporal_pending_sky.reset();
        spatial_motion_pending.reset();
    }

    bool prepareTemporalFrame(const ALRenderResourceInputs& inputs,
        const ALRenderResourceInputs::MainViewDimensions& dimensions, bool ordinary,
        const std::string& ineligible, const LLViewerCamera& camera, std::string* error)
    {
        spatial_generation_budget_skipped = false; spatial_generation_display_skipped = false;
        static LLCachedControl<bool> animated_alpha_enabled(
            gSavedSettings, "RenderMetalAnimatedAlphaStabilization", true);
        static LLCachedControl<S32> animated_alpha_strength(
            gSavedSettings, "RenderMetalAnimatedAlphaReactivity", 0);
        static LLCachedControl<bool> animated_alpha_parallax(
            gSavedSettings, "RenderMetalAnimatedAlphaParallaxHistory", true);
        const AnimatedAlphaConfiguration animated_configuration{
            bool(animated_alpha_enabled()), llclamp(animated_alpha_strength(), 0, 99),
            bool(animated_alpha_parallax())};
        const bool animated_configuration_changed = animated_alpha_configuration &&
            *animated_alpha_configuration != animated_configuration;
        animated_alpha_configuration = animated_configuration;
        animated_alpha_reactivity = F32(animated_configuration.strength) / 100.f;
        animated_alpha_stabilization_active = false;
        animated_alpha_parallax_history_active = false;
        // Spatial75 gets a genuine unjittered pose/motion stream only for the
        // owner-selected interpolation experiment. Its color reconstruction,
        // AA, sampling bias and source routing remain the ordinary Spatial path.
        const bool spatial_motion = inputs.mMainResolutionMode == ALRenderResourceInputs::MainResolutionMode::MetalFX75 &&
            gSavedSettings.getBOOL("RenderMetalFrameInterpolation");
        if (!inputs.mainResolutionPolicy().usesTemporal() && !spatial_motion && !temporal_stream_selected)
        { temporal_effective=false; spatial_interpolation_effective=false; temporal_jitter={}; return false; }
        abandonTemporalFrame();
        if (animated_configuration_changed)
        {
            temporal_history.invalidate(); invalidateReconstruction();
            spatial_motion_predecessor.reset();
            temporal_previous_camera_valid = false;
        }
        temporal_effective = false;
        spatial_interpolation_effective = false;
        spatial_motion_submitted = false;
        spatial_generation_credit.reset();
        temporal_submitted = false;
        temporal_jitter = {};
        temporal_raw_output.reset(); temporal_resolved_output.reset(); temporal_motion.reset();
        temporal_opaque_depth.reset(); temporal_water_inputs.reset(); aurora_opaque_color.reset();
        temporal_fallback.clear();
        if (!inputs.mainResolutionPolicy().usesTemporal() && !spatial_motion)
        {
            temporal_history.invalidate();
            temporal_scaler.reset(); aurora_reconstructor.reset(); aurora_selected=false;
            temporal_stream_selected=false;
            temporal_previous_camera_valid = false;
            temporal_previous_sky.reset();
            spatial_motion_predecessor.reset();
            return false;
        }
        temporal_stream_selected=true;
        const auto fail = [&](const std::string& reason)
        {
            temporal_fallback = reason.empty() ? "Temporal preparation is unavailable" : reason;
            temporal_history.invalidate();
            invalidateReconstruction();
            spatial_motion_predecessor.reset();
            return false;
        };
        if (!ordinary || !ineligible.empty()) return fail(ineligible.empty()
            ? "This independent view does not use main-world Temporal history" : ineligible);
        pollMotionWorlds();
        if (motion_world_completions.size() >= 8)
            return fail("Real motion completion retirement is full");
        try { motion_world_completions.reserve(8); }
        catch (const std::bad_alloc&) { return fail("Real motion completion storage is unavailable"); }
        std::optional<ALMetalRetainedBackground::Context> spatial_context;
        if (spatial_motion)
        {
            if (!ALMetalFrameInterpolator::supported(*device))
                return fail("Native frame interpolation is unsupported on this device/OS");
            if (gUseWireframe || RlvActions::hasBehaviour(RLV_BHVR_SETSPHERE))
                return fail("Spatial motion unsupported in wireframe or restricted vision");
            const auto* surface = gGL.getMetalPresentationSurface();
            if (!surface) return fail("Spatial motion waits for a presentation surface");
            const auto visibility = surface->presentationVisibility();
            if (!visibility.known || !visibility.visible)
                return fail("Spatial motion waits for a visible presentation surface");
            const auto& info = surface->info();
            spatial_context = ALMetalRetainedBackground::Context{device,surface,info.generation,
                info.width,info.height,LLRender::sReverseZ,
                info.extended_dynamic_range ? ALMetalPixelFormat::rgba16_float : ALMetalPixelFormat::bgra8_unorm,
                info.extended_dynamic_range,gPipeline.getMetalDisplayOutputStatus().output_epoch};
            const auto skip_optional_generation = [&](const std::string& reason_text, bool display_pressure)
            {
                // Transient budget or display pressure may omit this optional motion
                // transaction. Keep the last ADMITTED pose/camera/time, not the
                // immediately preceding displayed real world. The next admitted
                // motion must refer to the same color predecessor as MetalFX.
                const auto now=F64(LLFrameTimer::getTotalTime())*1.e-6;
                std::array<F64,3> origin{};
                if (gAgent.getRegion())
                    std::copy_n(gAgent.getRegion()->getOriginGlobal().mdV,3,origin.begin());
                const auto elapsed=now-interpolation_last_real_time;
                const bool coherent=spatial_motion_predecessor && temporal_previous_camera_valid &&
                    spatial_motion_predecessor->world==temporal_history.committedWorld() &&
                    spatial_motion_predecessor->dimensions==std::array<U32,4>{width,height,
                        dimensions.mOutputWidth,dimensions.mOutputHeight} &&
                    spatial_motion_predecessor->origin==origin &&
                    spatial_motion_predecessor->reverse_z==LLRender::sReverseZ &&
                    spatial_motion_predecessor->underwater==camera.cameraUnderWater() &&
                    spatial_motion_predecessor->context==*spatial_context &&
                    gAgent.getTeleportState()==LLAgent::TELEPORT_NONE &&
                    (camera.getOrigin()-temporal_previous_camera_position).lengthSquared()<=4096.f &&
                    camera.getAtAxis()*temporal_previous_camera_direction>=0.3f &&
                    std::isfinite(elapsed) && elapsed>0.;
                if (coherent)
                {
                    // This route encodes no motion or MetalFX. An aged time
                    // predecessor expires generation in Bridge, without turning
                    // a compatible real snapshot into a Surface cancellation.
                    temporal_fallback=reason_text;
                    spatial_generation_budget_skipped=!display_pressure;
                    spatial_generation_display_skipped=display_pressure;
                    interpolation_world_time=now;
                    interpolation_camera={};
                    interpolation_camera.previous_world_id=spatial_motion_predecessor->world;
                    interpolation_camera.delta_seconds=F32(elapsed);
                    interpolation_camera.depth_reversed=LLRender::sReverseZ;
                    return false;
                }
                return fail(reason_text);
            };
            if (!surface->deferredPresentationHasCapacity())
            {
                static const std::string reason="Deferred display full; optional Spatial generation skipped";
                return skip_optional_generation(reason,true);
            }
            const auto bytes = U64(dimensions.mOutputWidth)*U64(dimensions.mOutputHeight)*
                (surface->info().extended_dynamic_range ? 8ULL : 4ULL);
            auto admission = ALNativeFrameBudget::instance().tryAcquire(
                ALNativeFrameBudget::Work::frame_interpolation,bytes,
                ALNativeFrameBudget::instance().snapshot().frame);
            if (!admission)
            {
                const char* reason="unknown";
                switch (admission.reason)
                {
                case ALNativeFrameBudget::Reason::admitted: reason="admitted without lease"; break;
                case ALNativeFrameBudget::Reason::progress: reason="progress without lease"; break;
                case ALNativeFrameBudget::Reason::frame_work: reason="frame work"; break;
                case ALNativeFrameBudget::Reason::in_flight: reason="in-flight"; break;
                case ALNativeFrameBudget::Reason::memory_pressure: reason="memory pressure"; break;
                case ALNativeFrameBudget::Reason::draining: reason="draining"; break;
                case ALNativeFrameBudget::Reason::invalid_budget: reason="invalid budget"; break;
                }
                const auto budget=ALNativeFrameBudget::instance().snapshot();
                const auto reason_text=llformat("Outer frame budget denied Spatial motion/generation: %s "
                    "(active %u, this frame %u, in-flight bytes %llu, memory pressure %u)",reason,
                    budget.frame_interpolations_in_flight,budget.frame_interpolations_this_frame,
                    static_cast<unsigned long long>(budget.frame_interpolation_bytes_in_flight),
                    unsigned(budget.memory_pressure));
                if (admission.reason==ALNativeFrameBudget::Reason::in_flight ||
                    admission.reason==ALNativeFrameBudget::Reason::frame_work)
                    return skip_optional_generation(reason_text,false);
                return fail(reason_text);
            }
            spatial_generation_credit=std::move(admission.credit);
            try { if (world_resources) world_resources->retain(spatial_generation_credit); }
            catch (const std::bad_alloc&) { spatial_generation_credit.reset(); return fail("Spatial motion lease retention failed"); }
        }
        const bool wants_aurora = inputs.mainResolutionPolicy().usesAurora();
        if (aurora_selected != wants_aurora)
        {
            temporal_history.invalidate(); invalidateReconstruction();
            temporal_scaler.reset(); aurora_reconstructor.reset();
            temporal_previous_camera_valid=false; temporal_previous_sky.reset();
        }
        aurora_selected = wants_aurora;
        bool output_shader_write = false;
        if (spatial_motion)
        {
            // No temporal upscaler is admitted, encoded or substituted here.
            temporal_scaler.reset(); aurora_reconstructor.reset();
        }
        else if (aurora_selected)
        {
            const auto* p=camera.getProjection().getF32ptr();
            const bool perspective=std::all_of(p,p+16,[](F32 v){return std::isfinite(v);}) &&
                std::abs(p[11]+1.f)<1.e-4f && std::abs(p[15])<1.e-6f && p[14]>0.f;
            if (!LLRender::sReverseZ || !perspective)
                return fail("Aurora requires reverse-Z perspective depth");
            if (!aurora_reconstructor) aurora_reconstructor = ALMetalAuroraReconstructor::create(*device,error);
            if (!aurora_reconstructor) return fail(error ? *error : "Aurora preparation failed");
            aurora_descriptor = {width,height,dimensions.mOutputWidth,dimensions.mOutputHeight};
            if (!aurora_reconstructor->prepare(aurora_descriptor,error))
                return fail(error ? *error : "Aurora resources are unavailable");
            aurora_opaque_color=renderer->prepareTemporalTarget(width,height,false,error);
            if (!aurora_opaque_color) return fail(error ? *error : "Aurora opaque HDR preservation is unavailable");
        }
        else
        {
            if (!temporal_scaler) temporal_scaler = ALMetalTemporalScaler::create(*device, error);
            if (!temporal_scaler) return fail(error ? *error : "Temporal is unsupported on this device");
            temporal_descriptor = {width, height, dimensions.mOutputWidth, dimensions.mOutputHeight};
            ALMetalTemporalScalerRequirements requirements;
            if (!temporal_scaler->prepare(temporal_descriptor, requirements, error))
                return fail(error ? *error : "Temporal resources are unavailable");
            output_shader_write=alMetalHasUsage(requirements.output_usage,ALMetalTextureUsage::shader_write);
        }
        if (!renderer->prepareTemporalMotion(error)) return fail(error ? *error : "Temporal motion is unavailable");
        if (reconstructionStats().gpu_failures != temporal_gpu_failures)
        {
            temporal_gpu_failures = reconstructionStats().gpu_failures;
            temporal_history.invalidate();
        }
        if (!spatial_motion && !aurora_selected)
            temporal_raw_output = renderer->prepareTemporalTarget(dimensions.mOutputWidth,
                dimensions.mOutputHeight,output_shader_write,error);
        if (!spatial_motion)
            temporal_resolved_output = renderer->prepareTemporalTarget(dimensions.mOutputWidth,
                dimensions.mOutputHeight,false,error);
        temporal_motion=renderer->prepareTemporalMotionTarget(width,height,error);
        temporal_opaque_depth=renderer->prepareTemporalOpaqueDepth(width,height,error);
        if ((!spatial_motion && ((!aurora_selected && !temporal_raw_output) || !temporal_resolved_output)) ||
            !temporal_motion || !temporal_opaque_depth)
            return fail(error ? *error : "Temporal frame-input/output allocation failed");
        ALMetalTemporalWorldHistory::FrameInput frame;
        frame.world_id = ++temporal_world_serial;
        frame.input_width = width; frame.input_height = height;
        frame.output_width = dimensions.mOutputWidth; frame.output_height = dimensions.mOutputHeight;
        frame.mode = static_cast<U32>(inputs.mMainResolutionMode);
        frame.jitter_enabled = !spatial_motion;
        if (aurora_selected)
        {
            const F32 ratio=F32(dimensions.mOutputWidth)/F32(width);
            frame.jitter_phase_count=std::clamp(U32(8.f*ratio*ratio),1u,128u);
        }
        frame.reverse_z = LLRender::sReverseZ;
        // Match the camera-side selection used by the native water surface.
        // The history owner commits crossings only with a submitted world.
        frame.underwater = camera.cameraUnderWater();
        LLMatrix4a camera_mvp;
        camera_mvp.setMul(camera.getModelview(),camera.getProjection());
        std::copy_n(camera_mvp.getF32ptr(),16,frame.camera_mvp);
        if (gAgent.getRegion())
        {
            const auto& origin = gAgent.getRegion()->getOriginGlobal();
            for (U32 i=0;i<3;++i) frame.origin[i]=origin.mdV[i];
        }
        temporal_camera_position = camera.getOrigin();
        temporal_camera_direction = camera.getAtAxis();
        frame.force_reset = gAgent.getTeleportState() != LLAgent::TELEPORT_NONE ||
            (temporal_previous_camera_valid &&
             ((temporal_camera_position-temporal_previous_camera_position).lengthSquared()>4096.f ||
              temporal_camera_direction*temporal_previous_camera_direction < 0.3f));
        if (!temporal_history.beginFrame(frame,error)) return fail(error ? *error : "Temporal camera history is invalid");
        if (spatial_motion)
            spatial_motion_pending=SpatialMotionPredecessor{frame.world_id,
                {frame.input_width,frame.input_height,frame.output_width,frame.output_height},frame.origin,
                frame.reverse_z,frame.underwater,*spatial_context};
        else spatial_motion_predecessor.reset();
        temporal_jitter = temporal_history.jitterPixels();
        const auto policy = inputs.mainResolutionPolicy();
        // Native RG16 target rounding is physically qualified on this device.
        // Other GPUs retain the reference until their conversion is certified.
        animated_alpha_stabilization_active = animated_configuration.enabled && ordinary &&
            device->info().name == "Apple M1 Max" &&
            policy.usesMetalFXTemporal() && policy.numerator == 3 && policy.denominator == 4 &&
            LLRender::sReverseZ;
        animated_alpha_parallax_history_active = animated_alpha_stabilization_active &&
            animated_configuration.parallax_history;
        interpolation_world_time = F64(LLFrameTimer::getTotalTime())*1.e-6;
        interpolation_budget_frame = ALNativeFrameBudget::instance().snapshot().frame;
        interpolation_camera = {};
        if (gSavedSettings.getBOOL("RenderMetalFrameInterpolation"))
        {
            auto& current = interpolation_camera;
            current.world_id = frame.world_id;
            current.previous_world_id = temporal_history.committedWorld();
            current.delta_seconds = interpolation_last_real_time > 0.
                ? F32(interpolation_world_time-interpolation_last_real_time) : 0.f;
            current.jitter_x = temporal_jitter[0]; current.jitter_y = temporal_jitter[1];
            current.near_plane = camera.getNear(); current.far_plane = camera.getProjectionFar();
            current.vertical_fov_degrees = camera.getView()*RAD_TO_DEG;
            current.aspect_ratio = F32(dimensions.mOutputWidth)/F32(dimensions.mOutputHeight);
            current.depth_reversed = LLRender::sReverseZ;
            current.reset = temporal_history.resetRequired();
            current.camera_matrices = true;
            std::copy_n(camera.getModelview().getF32ptr(),16,current.world_to_view.begin());
            const auto* projection = camera.getProjection().getF32ptr();
            std::copy_n(projection,16,current.view_to_clip.begin());
            for (U32 column=0;column<4;++column)
            {
                current.view_to_clip[column*4+1] = -projection[column*4+1];
                if (!LLRender::sReverseZ)
                    current.view_to_clip[column*4+2] = .5f*(projection[column*4+2]+projection[column*4+3]);
            }
            if (LLRender::sReverseZ && std::abs(projection[10])<1.e-12f &&
                std::abs(projection[11]+1.f)<1.e-6f && std::abs(projection[15])<1.e-6f)
                current.far_plane = std::numeric_limits<F32>::infinity();
        }
        temporal_effective = !spatial_motion;
        spatial_interpolation_effective = spatial_motion;
        return temporal_effective;
    }
