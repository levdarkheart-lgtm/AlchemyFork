#include "almetalframeinterpolationbridge.h"
#include <algorithm>
#include <cmath>
#include <mutex>

struct ALMetalFrameInterpolationBridge::Impl
{
    struct Counters
    {
        std::mutex mutex;
        ALMetalFrameInterpolationStatus value;
        std::uint64_t epoch = 0;
        bool pairing_failed = false;
    };
    struct Consumers
    {
        ALMetalFrameInterpolationPacket current;
        ALMetalRetainedBackground::Lease previous;
        std::shared_ptr<const ALMetalRenderTarget> output;
        double generated_time = 0., real_time = 0.;
        double desired_interval = 0.;
        std::uint64_t epoch = 0;
    };
    const ALMetalDevice& device;
    std::unique_ptr<ALMetalFrameInterpolator> effect;
    std::shared_ptr<ALMetalRenderTargetPool> pool;
    ALMetalRetainedBackground::Lease previous_color;
    std::uint64_t previous_world = 0;
    double previous_time = 0., minimum_duration = 0.;
    std::shared_ptr<Consumers> consumers;
    std::shared_ptr<Counters> counters = std::make_shared<Counters>();
    ALMetalFrameInterpolator::Encoding encoding;
    std::uint64_t gpu_failures = 0;
    bool encoding_attempted = false;
    explicit Impl(const ALMetalDevice& d) : device(d) {}
    void suspend(const char* reason, bool invalidate = true)
    {
        if (invalidate)
        {
            if (effect) effect->invalidate();
            previous_color.reset(); previous_world = 0; previous_time = 0.;
        }
        std::lock_guard lock(counters->mutex);
        if (invalidate) ++counters->epoch;
        counters->value.state = counters->value.requested ? "suspended" : "off";
        counters->value.reason = reason;
    }
};

ALMetalFrameInterpolationBridge::ALMetalFrameInterpolationBridge(const ALMetalDevice& d)
    : mImpl(std::make_unique<Impl>(d)) {}
ALMetalFrameInterpolationBridge::~ALMetalFrameInterpolationBridge() { settle(false); }

bool ALMetalFrameInterpolationBridge::encode(ALMetalCommandBuffer& command,
    const ALMetalTexture& ui, const ALMetalFrameInterpolationPacket* packet, std::string* error)
try
{
    auto& p = *mImpl;
    settle(false);
    p.encoding_attempted = false;
    {
        std::lock_guard lock(p.counters->mutex);
        p.counters->value.requested = packet && packet->requested;
        if (!packet || !packet->requested) p.counters->pairing_failed = false;
    }
    if (!packet || !packet->requested) { p.suspend(""); return true; }
    bool pairing_failed = false;
    { std::lock_guard lock(p.counters->mutex); pairing_failed = p.counters->pairing_failed; }
    if (pairing_failed)
    { p.suspend("paired presentation failed; toggle off/on to retry"); return true; }
    if (packet->retained_ui_redraw && packet->color_owner && p.previous_color &&
        packet->color_owner->context == p.previous_color->context &&
        packet->color_owner->source_frame == p.previous_color->source_frame &&
        packet->color_owner->colorTexture()->nativeHandle() == p.previous_color->colorTexture()->nativeHandle())
    { p.suspend("UI redraw: no new real world", false); return true; }
    if (!packet->suspension.empty()) { p.suspend(packet->suspension.c_str()); return true; }
    if (!packet->color_owner || !packet->motion_owner || !packet->generation_credit ||
        !packet->color_owner->colorTexture() || !packet->motion_owner->colorTexture(0) ||
        !packet->motion_owner->colorTexture(2))
    { p.suspend("no coherent admitted real Temporal packet"); return true; }
    // A real stream may restart its world serial. Only the exact retained
    // backing check above identifies a UI redraw; an ID collision alone must
    // not suppress a new stream's reset/epoch transaction.
    std::string local;
    if (!p.effect) p.effect = ALMetalFrameInterpolator::create(p.device, &local);
    if (!p.effect) { p.suspend(local.c_str()); return true; }
    const auto* color = packet->color_owner->colorTexture();
    const auto* motion = packet->motion_owner->colorTexture(0);
    const auto* depth = packet->motion_owner->colorTexture(2);
    ALMetalFrameInterpolatorDescriptor descriptor;
    descriptor.input_width = motion->width(); descriptor.input_height = motion->height();
    descriptor.output_width = color->width(); descriptor.output_height = color->height();
    descriptor.color_format = descriptor.output_format = color->descriptor().format;
    descriptor.depth_format = depth->descriptor().format;
    ALMetalFrameInterpolatorRequirements requirements;
    if (!p.effect->prepare(descriptor, requirements, &local)) { p.suspend(local.c_str()); return true; }
    if (p.effect->stats().gpu_failures != p.gpu_failures)
    {
        p.gpu_failures = p.effect->stats().gpu_failures;
        p.suspend("previous interpolation command failed");
    }
    if (!p.pool) p.pool = ALMetalRenderTargetPool::create(p.device, 256ULL*1024*1024);
    if (!p.pool) { p.suspend("generated target pool unavailable"); return true; }
    ALMetalRenderTargetDescriptor target;
    target.width = descriptor.output_width; target.height = descriptor.output_height;
    target.colors[0].format = descriptor.output_format;
    target.colors[0].shader_read = true;
    target.colors[0].shader_write = alMetalHasUsage(requirements.output_usage, ALMetalTextureUsage::shader_write);
    target.label = target.colors[0].label = "Alchemy experimental interpolated display frame";
    std::shared_ptr<const ALMetalRenderTarget> output = p.pool->acquire(target, &local, command.resourceUsePlan());
    if (!output) { p.suspend(local.c_str()); return true; }
    auto frame = packet->camera;
    const bool reset = frame.reset || !p.previous_color ||
        p.previous_color->context != packet->color_owner->context ||
        frame.previous_world_id != p.previous_world;
    frame.reset = reset;
    const auto previous = reset ? packet->color_owner : p.previous_color;
    if (!reset) frame.delta_seconds = float(packet->world_time_seconds - p.previous_time);
    if (!std::isfinite(frame.delta_seconds) || frame.delta_seconds <= 0.f || frame.delta_seconds > .2f)
    { p.suspend("real-world time discontinuity"); return true; }
    auto consumers = std::make_shared<Impl::Consumers>();
    consumers->current = *packet; consumers->previous = previous; consumers->output = output;
    if (!command.retainUntilCompletion(consumers, &local)) { p.suspend(local.c_str()); return true; }
    ALMetalFrameInterpolatorInputs inputs{color, previous->colorTexture(), depth, motion, &ui,
        output->colorTexture(0)};
    p.encoding_attempted = true;
    if (!p.effect->encode(command, descriptor, inputs, frame, p.encoding, &local))
    {
        p.suspend(local.c_str());
        if (error) *error = local;
        // These failures are explicit pre-encode rejection paths. Unsupported
        // packets remain real-only. A partially encoded/opaque native failure
        // must instead abandon this complete UI command.
        switch (p.effect->lastFailure())
        {
        case ALMetalFrameInterpolatorFailure::unsupported_device:
        case ALMetalFrameInterpolatorFailure::invalid_descriptor:
        case ALMetalFrameInterpolatorFailure::unsupported_format:
        case ALMetalFrameInterpolatorFailure::creation_failed:
        case ALMetalFrameInterpolatorFailure::unsupported_usage:
        case ALMetalFrameInterpolatorFailure::incompatible_texture:
        case ALMetalFrameInterpolatorFailure::invalid_pair:
        case ALMetalFrameInterpolatorFailure::retention_failed:
            return true;
        default: return false;
        }
    }
    p.consumers = std::move(consumers);
    p.minimum_duration = p.encoding.interpolation_ready ? double(frame.delta_seconds)*.5 : 0.;
    {
        std::lock_guard lock(p.counters->mutex);
        if (reset) ++p.counters->epoch;
        p.consumers->epoch = p.counters->epoch;
        p.consumers->desired_interval = p.minimum_duration;
        p.counters->value.state = p.encoding.interpolation_ready ? "awaiting presentation" : "warmup";
        p.counters->value.reason = p.encoding.interpolation_ready ? "" : "two real-only seed calls after reset";
    }
    return true;
}
catch (const std::bad_alloc&)
{
    mImpl->suspend("allocation failure");
    if (error) *error = "Interpolation OOM";
    return !mImpl->encoding_attempted;
}

const ALMetalTexture* ALMetalFrameInterpolationBridge::generated() const noexcept
{
    return mImpl->encoding.interpolation_ready && mImpl->consumers
        ? mImpl->consumers->output->colorTexture(0) : nullptr;
}
double ALMetalFrameInterpolationBridge::previousMinimumDuration() const noexcept { return mImpl->minimum_duration; }

std::function<void(double)> ALMetalFrameInterpolationBridge::presentedHandler(bool generated)
{
    auto owner = mImpl->consumers;
    if (!owner) return {};
    auto counters = mImpl->counters;
    return [owner, counters, generated](double time) {
        std::lock_guard lock(counters->mutex);
        auto& value = counters->value;
        const bool current_epoch = owner->epoch == counters->epoch;
        if (!std::isfinite(time) || time <= 0.)
        {
            ++value.dropped;
            if (current_epoch && owner->desired_interval > 0.) counters->pairing_failed = true;
            return;
        }
        if (generated)
        {
            ++value.generated_presented;
            if (current_epoch) value.last_generated_time = owner->generated_time = time;
        }
        else { ++value.real_presented; if (current_epoch) value.last_real_time = owner->real_time = time; }
        if (current_epoch && owner->generated_time > 0. && owner->real_time > 0.)
        {
            value.last_pair_interval = owner->real_time - owner->generated_time;
            value.desired_pair_interval = owner->desired_interval;
            value.state = value.last_pair_interval > 0. ? "active (pacing unverified)" : "suspended";
            value.reason = value.last_pair_interval > 0. ? "" : "paired drawable order failed";
            if (value.last_pair_interval <= 0.) counters->pairing_failed = true;
        }
    };
}

void ALMetalFrameInterpolationBridge::settle(bool committed) noexcept
{
    auto& p = *mImpl;
    if (!p.encoding.ticket) return;
    if (committed && p.effect->submitted(p.encoding.ticket))
    {
        p.previous_color = p.consumers->current.color_owner;
        p.previous_world = p.consumers->current.camera.world_id;
        p.previous_time = p.consumers->current.world_time_seconds;
        std::lock_guard lock(p.counters->mutex);
        ++p.counters->value.real_submitted;
        if (p.encoding.interpolation_ready) ++p.counters->value.generated_submitted;
    }
    else
    {
        p.effect->abandon(p.encoding.ticket);
        p.suspend("interpolation/UI command did not commit");
    }
    p.encoding = {}; p.consumers.reset(); p.minimum_duration = 0.;
}
ALMetalFrameInterpolationStatus ALMetalFrameInterpolationBridge::status() const
{
    std::lock_guard lock(mImpl->counters->mutex); return mImpl->counters->value;
}
