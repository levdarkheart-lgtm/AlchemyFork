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

                if (!(exact_dof && exact_dynamic_exposure &&
                    (!needs_exposure_hint || exposure_texture) && capture.encodeRealMotion(scene,&temporal_error)))
                    capture.temporal_motion.reset();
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
