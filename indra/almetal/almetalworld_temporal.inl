/** Main-world Temporal integration. Included only by almetalworld.cpp. */
std::optional<ALMetalWorldTemporalPostTargets>
ALMetalWorldGBufferRenderer::prepareTemporalPostTargets(
    const ALMetalWorldTemporalPostConfig& config, std::string* error)
{
    if (!mImpl || !mImpl->device || !config.width || !config.height ||
        !config.presentation_width || !config.presentation_height ||
        (config.bloom_mip_count == 0 && config.cross_filter) ||
        mImpl->command_batch_temporal_encoded)
    {
        setError(error, "Temporal post targets require a valid active plan before native Temporal encoding");
        return std::nullopt;
    }
    ALMetalWorldTemporalPostTargets result;
    if (config.bloom_mip_count)
    {
        auto descriptors = bloomTargetDescriptors(config.width, config.height, config.bloom_mip_count,
            config.bloom_resolution_scale, config.bloom_halation, config.cross_filter);
        if (!descriptors)
        {
            setError(error, "Temporal post bloom target plan is invalid");
            return std::nullopt;
        }
        for (const auto& descriptor : descriptors->levels)
        {
            auto target = mImpl->makeRenderTarget(*mImpl->device, descriptor, error);
            if (!target) return std::nullopt;
            result.bloom.levels.push_back(std::move(target));
        }
        if (descriptors->cross_filter)
            for (auto& target : result.bloom.cross_filter)
            {
                target = mImpl->makeRenderTarget(*mImpl->device, *descriptors->cross_filter, error);
                if (!target) return std::nullopt;
            }
    }
    const auto display_descriptor = postTargetDescriptor(config.width, config.height,
        config.edr_output ? ALMetalPixelFormat::rgba16_float :
            (config.hdr ? ALMetalPixelFormat::rgb10a2_unorm : ALMetalPixelFormat::rgba8_unorm),
        "Alchemy native world display-post target");
    result.display = mImpl->makeRenderTarget(*mImpl->device, display_descriptor, error);
    if (!result.display) return std::nullopt;
    const auto presentation_descriptor = postTargetDescriptor(config.presentation_width, config.presentation_height,
        config.edr_output ? ALMetalPixelFormat::rgba16_float : ALMetalPixelFormat::bgra8_unorm,
        "Alchemy native world final-presentation target");
    result.presentation = mImpl->makeRenderTarget(*mImpl->device, presentation_descriptor, error);
    if (!result.presentation) return std::nullopt;
    if (config.reference_capture)
    {
        const auto descriptor = postTargetDescriptor(config.width, config.height,
            config.edr_output ? ALMetalPixelFormat::rgba16_float : ALMetalPixelFormat::rgb10a2_unorm,
            "Alchemy native final-presentation reference target");
        result.reference = mImpl->makeRenderTarget(*mImpl->device, descriptor, error);
        if (!result.reference) return std::nullopt;
    }
    return result;
}

std::unique_ptr<ALMetalRenderTarget>
ALMetalWorldGBufferRenderer::prepareTemporalTarget(std::uint32_t width,
    std::uint32_t height, bool shader_write, std::string* error)
{
    if (!mImpl || !mImpl->device || !width || !height) return nullptr;
    if (!mImpl->temporal_resolve_pipeline)
    {
        ALMetalRenderPipelineDescriptor pipeline;
        pipeline.library = mImpl->library.get();
        pipeline.vertex_function = "almetal_resample_vertex";
        pipeline.fragment_function = "almetal_world_temporal_color_fragment";
        pipeline.colors[0].format = ALMetalPixelFormat::rgba16_float;
        pipeline.label = "Alchemy Temporal RGB and world glow-alpha resolve";
        mImpl->temporal_resolve_pipeline = ALMetalRenderPipeline::create(*mImpl->device, pipeline, error);
        if (!mImpl->temporal_resolve_pipeline) return nullptr;
    }
    ALMetalRenderTargetDescriptor descriptor;
    descriptor.width = width;
    descriptor.height = height;
    descriptor.colors[0].format = ALMetalPixelFormat::rgba16_float;
    descriptor.colors[0].shader_write = shader_write;
    descriptor.label = "Alchemy main-world Temporal HDR output";
    return mImpl->makeRenderTarget(*mImpl->device, descriptor, error);
}

std::unique_ptr<ALMetalRenderTarget> ALMetalWorldGBufferRenderer::prepareTemporalExposure(
    float static_exposure, const ALMetalTexture* adapted_exposure, std::string* error)
{
    Impl::GBufferFailureScope transaction(mImpl.get(), error);
    if (!mImpl || !mImpl->command_batch || !mImpl->command_batch_valid ||
        !std::isfinite(static_exposure) || static_exposure < 0x1p-14f || static_exposure > 65504.f)
    {
        setError(error, "Temporal exposure requires a valid batch and representable positive static exposure");
        return nullptr;
    }
    if (adapted_exposure)
    {
        const auto& adapted = adapted_exposure->descriptor();
        if (adapted.width != 1 || adapted.height != 1 ||
            adapted.sample_count != 1 || adapted.array_length != 1 || adapted.mipmap_level_count != 1 ||
            adapted.format != ALMetalPixelFormat::rgba16_float || !sampleableTexture(adapted_exposure))
        {
            setError(error, "Temporal adapted exposure texture is incompatible");
            return nullptr;
        }
    }

    ALMetalRenderTargetDescriptor descriptor;
    descriptor.width = descriptor.height = 1;
    descriptor.colors[0].format = ALMetalPixelFormat::r16_float;
    // Use one descriptor across static/dynamic transitions to reuse the pool.
    descriptor.colors[0].shader_write = true;
    descriptor.colors[0].label = "Alchemy temporal exposure hint";
    descriptor.label = "Alchemy temporal exposure input";
    auto output = mImpl->makeRenderTarget(*mImpl->device, descriptor, error);
    if (!output)
    {
        return nullptr;
    }
    auto& command = *mImpl->command_batch;
    if (adapted_exposure)
    {
        auto encoder = ALMetalComputeEncoder::begin(command, "Alchemy pack adapted temporal exposure", error);
        transaction.succeeded = encoder &&
            encoder->setPipeline(*mImpl->temporal_exposure_pipeline, error) &&
            encoder->setTexture(0, adapted_exposure, error) &&
            encoder->setTexture(1, output->colorTexture(0), error) &&
            encoder->setBytes(0, &static_exposure, sizeof(static_exposure), error) &&
            encoder->dispatch(1, 1, 1, 1, 1, 1, error) &&
            encoder->end(error);
    }
    else
    {
        ALMetalRenderPassConfig config;
        config.colors[0].clear = {static_exposure, 0., 0., 0.};
        auto pass = output->makeRenderPass(config, error);
        auto encoder = pass ? ALMetalRenderEncoder::begin(command, *pass, "Alchemy static temporal exposure", error)
                            : nullptr;
        transaction.succeeded = encoder && encoder->end(error);
    }
    if (!transaction.succeeded)
    {
        return nullptr;
    }
    return output;
}

bool ALMetalWorldGBufferRenderer::encodeTemporalUpscale(ALMetalTemporalScaler& scaler,
    const ALMetalTemporalScalerDescriptor& descriptor, const ALMetalTexture& color,
    const ALMetalRenderTarget& motion, ALMetalRenderTarget& output,
    const ALMetalTemporalScalerFrame& frame, ALMetalTemporalScaler::Ticket& ticket,
    std::string* error, const ALMetalTexture* exposure)
{
    Impl::GBufferFailureScope transaction(mImpl.get(), error);
    // Main Temporal always joins the enclosing required-world post transaction.
    // A standalone encode could advance native history before publication fails.
    if (!mImpl || !mImpl->command_batch || !mImpl->command_batch_valid)
    {
        setError(error, "Temporal reconstruction requires an active valid main-world transaction");
        return false;
    }
    ALMetalTemporalScalerInputs inputs;
    inputs.color = &color;
    inputs.motion = motion.colorTexture(0);
    inputs.reactive = motion.colorTexture(1);
    inputs.depth = motion.colorTexture(2);
    inputs.output = output.colorTexture(0);
    inputs.exposure = exposure;
    const bool encoded = scaler.encode(*mImpl->command_batch, descriptor, inputs, frame, ticket, error);
    if (encoded) mImpl->command_batch_temporal_encoded=true;
    transaction.succeeded = encoded;
    return encoded;
}

bool ALMetalWorldGBufferRenderer::encodeAuroraUpscale(ALMetalAuroraReconstructor& reconstructor,
    const ALMetalAuroraDescriptor& descriptor, const ALMetalTexture& color,
    const ALMetalTexture& opaque, const ALMetalRenderTarget& motion,
    ALMetalRenderTarget& output, const ALMetalAuroraFrame& frame,
    ALMetalAuroraReconstructor::Ticket& ticket, std::string* error, const ALMetalTexture* exposure)
{
    Impl::GBufferFailureScope transaction(mImpl.get(), error);
    if (!mImpl || !mImpl->command_batch || !mImpl->command_batch_valid)
    { setError(error, "Aurora reconstruction requires the active main-world transaction"); return false; }
    ALMetalAuroraInputs inputs;
    inputs.color = &color;
    inputs.opaque = &opaque;
    inputs.motion = motion.colorTexture(0);
    inputs.history_unsafe = motion.colorTexture(1);
    inputs.depth = motion.colorTexture(2);
    inputs.output = output.colorTexture(0);
    inputs.exposure = exposure;
    reconstructor.setFrameData(mImpl->frame_data);
    const bool encoded = reconstructor.encode(*mImpl->command_batch, descriptor, inputs, frame, ticket, error);
    if (encoded) mImpl->command_batch_temporal_encoded = true;
    transaction.succeeded = encoded;
    return encoded;
}

bool ALMetalWorldGBufferRenderer::resolveTemporalColor(const ALMetalRenderTarget& original,
    const ALMetalRenderTarget& reconstructed, ALMetalRenderTarget& output,
    std::string* error, const float* jitter_pixels, float output_sharpness)
{
    Impl::GBufferFailureScope transaction(mImpl.get(), error);
    if (!mImpl || !mImpl->command_batch || !mImpl->command_batch_valid ||
        !mImpl->temporal_resolve_pipeline || !original.colorTexture(0) ||
        !reconstructed.colorTexture(0) || !output.colorTexture(0) ||
        output.descriptor().colors[0].format != ALMetalPixelFormat::rgba16_float ||
        output.descriptor().width != reconstructed.descriptor().width ||
        output.descriptor().height != reconstructed.descriptor().height)
    {
        setError(error, "Temporal color resolve requires complete matching preallocated HDR outputs");
        return false;
    }
    if (!std::isfinite(output_sharpness) || output_sharpness < 0.f || output_sharpness > 1.f)
    {
        setError(error, "Temporal output sharpening strength must be finite and in [0,1]");
        return false;
    }
    const auto& input_descriptor=original.descriptor();
    // Reuse the existing resolve constants/target/pass. Only the displayed HDR
    // resolve is filtered; the vendor output and its internal history are read-only.
    const std::array<float,4> alpha_offset{
        jitter_pixels ? jitter_pixels[0]/float(input_descriptor.width) : 0.f,
        jitter_pixels ? jitter_pixels[1]/float(input_descriptor.height) : 0.f,
        output_sharpness > 0.f ? -1.f / (8.f - 3.f * output_sharpness) : 0.f, 65504.f};
    if (!std::isfinite(alpha_offset[0]) || !std::isfinite(alpha_offset[1]))
    { setError(error,"Temporal glow-alpha jitter must be finite"); return false; }
    ALMetalRenderPassConfig config;
    config.colors[0].load = ALMetalLoadAction::dont_care;
    auto pass = output.makeRenderPass(config, error);
    auto encoder = pass ? ALMetalRenderEncoder::begin(*mImpl->command_batch, *pass,
        output_sharpness > 0.f ? "Alchemy Temporal RGB sharpening with original glow alpha"
            : "Alchemy Temporal RGB with original glow alpha", error) : nullptr;
    const auto& desc = output.descriptor();
    const ALMetalViewport viewport{0.,0.,double(desc.width),double(desc.height),0.,1.};
    const ALMetalScissorRect scissor{0,0,desc.width,desc.height};
    const bool encoded = encoder && encoder->setViewport(viewport,error) &&
        encoder->setScissor(scissor,error) && encoder->setCullMode(ALMetalCullMode::none,error) &&
        encoder->setPipeline(*mImpl->temporal_resolve_pipeline,error) &&
        encoder->setFragmentTexture(0,reconstructed.colorTexture(0),error) &&
        encoder->setFragmentTexture(1,original.colorTexture(0),error) &&
        encoder->setFragmentSampler(0,mImpl->linear_clamp_sampler.get(),error) &&
        encoder->setFragmentBytes(0,alpha_offset.data(),sizeof(alpha_offset),error) &&
        encoder->draw(ALMetalPrimitiveType::triangle,0,3,1,error);
    const bool ended = encoder && encoder->end(error);
    transaction.succeeded = encoded && ended;
    return transaction.succeeded;
}
