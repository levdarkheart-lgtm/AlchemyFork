/** HDR Temporal reconstructs after reduced-resolution DoF, before bloom/display transfer. */
            if (capture.temporal_effective)
            {
                const F32 exposure_scale = tone_exposure_active ? static_exposure : 1.f;
                const bool needs_exposure_hint = exposure_scale != 1.f || adapted_exposure;
                std::string temporal_error;
                std::unique_ptr<ALMetalRenderTarget> exposure_hint;
                if (!exact_dynamic_exposure)
                {
                    temporal_error = "Current display exposure is unavailable";
                }
                else if (needs_exposure_hint)
                {
                    exposure_hint = capture.renderer->prepareTemporalExposure(
                        exposure_scale, adapted_exposure, &temporal_error);
                }
                const auto* exposure_texture = exposure_hint ? exposure_hint->colorTexture(0) : nullptr;

                ALMetalWorldTemporalMotionScene motion;
                motion.opaque_scene = capture.temporal_opaque_inputs ? &capture.temporal_opaque_inputs->scene() : nullptr;
                motion.forward_scene = &scene;
                // The ray sky is captured independently of the haze/sky-behind consumer.
                // Motion/rejection must use the sky that actually produced this world's background.
                motion.modern_sky = capture.modern_sky_valid && capture.modern_sky_drawn
                    ? &capture.modern_sky.scene : nullptr;
                motion.reject_sky_history = capture.stageTemporalSky(motion.modern_sky);
                motion.depth = capture.target ? capture.target->depthStencilTexture() : nullptr;
                motion.opaque_depth = capture.temporal_opaque_depth ? capture.temporal_opaque_depth->colorTexture(0) : nullptr;
                const auto& previous_opaque=capture.temporal_history.previousOpaque();
                const auto& previous_forward=capture.temporal_history.previousForward();
                motion.previous_opaque=previous_opaque.data(); motion.previous_opaque_count=previous_opaque.size();
                motion.previous_forward=previous_forward.data(); motion.previous_forward_count=previous_forward.size();
                std::copy(capture.temporal_history.clipToPrevious().begin(),capture.temporal_history.clipToPrevious().end(),motion.clip_to_previous_clip);
                std::copy(capture.temporal_jitter.begin(),capture.temporal_jitter.end(),motion.jitter_pixels);
                motion.width=capture.width; motion.height=capture.height;
                motion.reverse_z=capture.reverse_z; motion.reset=capture.temporal_history.resetRequired();
                motion.animated_alpha_stabilization = capture.animated_alpha_stabilization_active;
                motion.animated_alpha_parallax_history = capture.animated_alpha_parallax_history_active;
                motion.animated_alpha_reactivity = capture.animated_alpha_reactivity;
                if (motion.animated_alpha_stabilization)
                {
                    U32 filtered = 0, matrix_only = 0;
                    for (std::size_t i = 0; i < scene.batch_count; ++i)
                    {
                        if (!scene.batches[i].temporal_animated_alpha_filtering) continue;
                        ++filtered;
                        if (i < previous_forward.size() && previous_forward[i].valid &&
                            previous_forward[i].matrix_only_reactive) ++matrix_only;
                    }
                    static F64 last_animated_alpha_report = -10.;
                    const F64 now = LLFrameTimer::getTotalSeconds();
                    if (now - last_animated_alpha_report >= 5.)
                    {
                        LL_INFOS("Metal") << "Animated alpha stabilization experiment: Temporal75 reverse-Z main HDR; "
                            << "filtered_draws=" << filtered << ", matrix_only_draws=" << matrix_only
                            << ", reactive_scale=" << motion.animated_alpha_reactivity
                            << ", parallax_history=" << (motion.animated_alpha_parallax_history ? "ON (quality trade)" : "OFF")
                            << (motion.animated_alpha_parallax_history
                                ? "; mismatched-layer history may ghost; depth/water/hard-rejection gates apply"
                                : "; per-pixel same-motion/depth/water gates still apply") << LL_ENDL;
                        last_animated_alpha_report = now;
                    }
                }
                LLMatrix4a inverse_projection;
                inverse_projection.setInverse(LLViewerCamera::getCurrent().getProjection());
                std::copy_n(inverse_projection.getF32ptr(),16,motion.inverse_projection);
                if (scene.water_surface)
                {
                    motion.reject_water=true;
                    motion.water_inputs=capture.temporal_water_inputs.get();
                    std::copy_n(scene.water_surface->field.water_plane,4,motion.eye_water_plane);
                    motion.water_rejection_margin=scene.water_surface->waves ?
                        std::abs(scene.water_surface->wave_reach_amplitude[1]) : 0.f;
                }
                capture.temporal_motion = exact_dof && motion.opaque_scene &&
                    exact_dynamic_exposure && (!needs_exposure_hint || exposure_texture)
                    ? capture.renderer->renderTemporalMotion(motion,&temporal_error,std::move(capture.temporal_motion)) : nullptr;
                ALMetalTemporalScalerFrame temporal_frame;
                temporal_frame.jitter_x=capture.temporal_jitter[0]; temporal_frame.jitter_y=capture.temporal_jitter[1];
                temporal_frame.depth_reversed=capture.reverse_z;
                temporal_frame.reset=capture.temporal_history.resetRequired();
                bool reconstructed=false;
                if (capture.aurora_selected)
                {
                    ALMetalAuroraFrame aurora_frame;
                    static LLCachedControl<S32> aurora_sharpness(
                        gSavedSettings, "RenderAuroraSharpness", 80);
                    aurora_frame.sharpness = F32(llclamp(aurora_sharpness(), 0, 100)) / 100.f;
                    aurora_frame.jitter_x=capture.temporal_jitter[0];
                    aurora_frame.jitter_y=capture.temporal_jitter[1];
                    aurora_frame.reset=capture.temporal_history.resetRequired();
                    aurora_frame.jitter_phase_count=capture.temporal_history.jitterPhaseCount();
                    alMetalAuroraSetViewerCamera(aurora_frame,
                        LLViewerCamera::getCurrent().getProjection().getF32ptr(),
                        capture.temporal_history.clipToPrevious().data());
                    reconstructed=capture.temporal_motion && capture.temporal_resolved_output &&
                        capture.aurora_opaque_color &&
                        capture.renderer->encodeAuroraUpscale(*capture.aurora_reconstructor,capture.aurora_descriptor,
                            *post_source->colorTexture(0),*capture.aurora_opaque_color->colorTexture(0),
                            *capture.temporal_motion,*capture.temporal_resolved_output,aurora_frame,
                            capture.aurora_ticket,&temporal_error,exposure_texture);
                }
                else
                {
                    static LLCachedControl<S32> temporal_sharpness(
                        gSavedSettings, "RenderMetalFXTemporalSharpness", 0);
                    const F32 output_sharpness = F32(llclamp(temporal_sharpness(), 0, 100)) / 100.f;
                    reconstructed=capture.temporal_motion && capture.temporal_raw_output &&
                        capture.temporal_resolved_output &&
                        capture.renderer->encodeTemporalUpscale(*capture.temporal_scaler,capture.temporal_descriptor,
                            *post_source->colorTexture(0),*capture.temporal_motion,*capture.temporal_raw_output,
                            temporal_frame,capture.temporal_ticket,&temporal_error,exposure_texture) &&
                        capture.renderer->resolveTemporalColor(*post_source,*capture.temporal_raw_output,
                            *capture.temporal_resolved_output,&temporal_error,capture.temporal_jitter.data(),
                            output_sharpness);
                }
                if (!reconstructed)
                {
                    cancel_incomplete_temporal_post();
                    LL_WARNS("Metal") << "Temporal world publication canceled; retaining the previous display: "
                        << temporal_error << LL_ENDL;
                    return;
                }
                capture.temporal_encoded=true;
                post_source=capture.temporal_resolved_output.get();
            }
