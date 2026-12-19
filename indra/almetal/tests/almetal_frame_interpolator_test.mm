/**
 * @file almetal_frame_interpolator_test.mm
 * @brief Bounded physical MetalFX interpolation transaction and reset checks.
 * Copyright (C) 2026, Alchemy Viewer Project
 * SPDX-License-Identifier: LGPL-2.1-only
 */
#include "almetalframeinterpolator.h"
#include "alrenderresourceinputs.h"
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace
{
using Failure = ALMetalFrameInterpolatorFailure;

struct Fixture
{
    const unsigned input_width, input_height, output_width, output_height;
    const bool depth_reversed;
    static constexpr unsigned real_count = 6;
    std::string error;
    std::unique_ptr<ALMetalDevice> device;
    std::unique_ptr<ALMetalFrameInterpolator> interpolator;
    ALMetalFrameInterpolatorDescriptor descriptor;
    ALMetalFrameInterpolatorRequirements requirements;
    std::array<std::unique_ptr<ALMetalTexture>, real_count> colors, interfaces;
    std::unique_ptr<ALMetalTexture> depth, motion, output;

    explicit Fixture(unsigned input_w = 128, unsigned input_h = 72,
                     unsigned output_w = 256, unsigned output_h = 144,
                     bool reverse = false)
        : input_width(input_w), input_height(input_h),
          output_width(output_w), output_height(output_h), depth_reversed(reverse)
    {
        device = ALMetalDevice::create(&error, ALMetalResourcePlanMode::enabled);
        INFO(error);
        REQUIRE(device);
        if (!ALMetalFrameInterpolator::supported(*device))
            SKIP("Classic MetalFX frame interpolation is unsupported on this OS/device");
        interpolator = ALMetalFrameInterpolator::create(*device, &error);
        REQUIRE(interpolator);
        descriptor.input_width = input_width; descriptor.input_height = input_height;
        descriptor.output_width = output_width; descriptor.output_height = output_height;
        REQUIRE(interpolator->prepare(descriptor, requirements, &error));
        for (unsigned index = 0; index != real_count; ++index)
        {
            // Including output usage lets the output-alias control reach the
            // alias check instead of failing for an unrelated usage mismatch.
            colors[index] = texture(descriptor.color_format,
                requirements.color_usage | requirements.output_usage, true);
            interfaces[index] = texture(descriptor.color_format, requirements.ui_usage, true);
        }
        depth = texture(descriptor.depth_format, requirements.depth_usage, false);
        motion = texture(descriptor.motion_format, requirements.motion_usage, false);
        output = texture(descriptor.output_format, requirements.output_usage, true);
        initialize();
    }

    std::unique_ptr<ALMetalTexture> texture(ALMetalPixelFormat format,
        ALMetalTextureUsage usage, bool full_size)
    {
        ALMetalTextureDescriptor value;
        value.width = full_size ? output_width : input_width;
        value.height = full_size ? output_height : input_height;
        value.format = format;
        value.storage = ALMetalStorageMode::private_gpu;
        value.usage = usage | ALMetalTextureUsage::shader_read;
        value.label = "Frame interpolation transaction fixture";
        auto result = ALMetalTexture::create(*device, value, &error);
        INFO(error); REQUIRE(result);
        return result;
    }

    void initialize()
    {
        auto command = device->makeCommandBuffer("Initialize interpolation transaction fixture", &error);
        INFO(error); REQUIRE(command);
        const auto color_pixels = std::size_t(output_width) * output_height;
        std::vector<__fp16> pixels(color_pixels * 4), ui(color_pixels * 4);
        for (unsigned index = 0; index != real_count; ++index)
        {
            const auto feature_left = 48u + index * 4u;
            for (unsigned y = 0; y != output_height; ++y)
                for (unsigned x = 0; x != output_width; ++x)
                {
                    const bool feature = x >= feature_left && x < feature_left + 24 && y >= 48 && y < 96;
                    const bool highlight = x >= 208 && x < 232 && y >= 104 && y < 128;
                    const auto pixel = (std::size_t(y) * output_width + x) * 4;
                    const std::array<float, 4> color = highlight
                        ? std::array<float, 4>{3.f, 2.f, 1.5f, 1.f}
                        : feature ? std::array<float, 4>{.8f, .3f, .1f, 1.f}
                                  : std::array<float, 4>{.12f, .2f, .3f, 1.f};
                    for (unsigned channel = 0; channel != 4; ++channel)
                        pixels[pixel + channel] = ui[pixel + channel] = color[channel];
                    if (x >= 8 && x < 40 && y >= 8 && y < 24)
                    {
                        ui[pixel] = .05f; ui[pixel + 1] = .8f;
                        ui[pixel + 2] = .1f; ui[pixel + 3] = 1.f;
                    }
                }
            REQUIRE(colors[index]->upload(*command, 0, 0, {}, pixels.data(), output_width * 8, &error));
            REQUIRE(interfaces[index]->upload(*command, 0, 0, {}, ui.data(), output_width * 8, &error));
        }
        const auto input_pixels = std::size_t(input_width) * input_height;
        std::vector<float> depths(input_pixels, depth_reversed ? .25f : .75f);
        std::vector<__fp16> vectors(input_pixels * 2, 0.f);
        // The feature advances four output pixels. Use the actual rounded
        // input/output ratio, not the selected percentage or a fixed 2:1 scale.
        // Previous-minus-current motion is negative on that feature.
        // This is protocol input, not a universal midpoint-image oracle.
        for (unsigned y = 0; y < input_height; ++y)
            for (unsigned x = 0; x < input_width; ++x)
            {
                const float output_x = (float(x) + .5f) * output_width / input_width;
                const float output_y = (float(y) + .5f) * output_height / input_height;
                if (output_x >= 48.f && output_x < 96.f && output_y >= 48.f && output_y < 96.f)
                    vectors[(std::size_t(y) * input_width + x) * 2] =
                        -4.f * float(input_width) / output_width;
            }
        REQUIRE(depth->upload(*command, 0, 0, {}, depths.data(), input_width * 4, &error));
        REQUIRE(motion->upload(*command, 0, 0, {}, vectors.data(), input_width * 4, &error));
        REQUIRE(command->commitAndWait(&error)); INFO(error);
    }

    ALMetalFrameInterpolatorInputs inputs(unsigned current, unsigned previous) const
    {
        return {colors[current].get(), colors[previous].get(), depth.get(), motion.get(),
                interfaces[current].get(), output.get()};
    }

    ALMetalFrameInterpolatorFrame frame(std::uint64_t world, std::uint64_t previous,
        bool reset = false, std::uint64_t generation = 1) const
    {
        ALMetalFrameInterpolatorFrame value;
        value.context = {this, generation, 1, true};
        value.world_id = world; value.previous_world_id = previous;
        value.delta_seconds = .04f;
        value.near_plane = .1f; value.far_plane = 100.f;
        value.vertical_fov_degrees = 60.f;
        value.aspect_ratio = float(output_width) / output_height;
        value.depth_reversed = depth_reversed; value.reset = reset;
        return value;
    }

    void checkFiniteOutput()
    {
        std::vector<__fp16> pixels(std::size_t(output_width) * output_height * 4);
        REQUIRE(output->readback(*device, 0, 0, {}, pixels.data(), output_width * 8, &error));
        INFO(error);
        for (const auto channel : pixels) REQUIRE(std::isfinite(float(channel)));
    }
};
}

TEST_CASE("Frame interpolator seeds twice and preserves real-only transaction history",
          "[metal][frame-interpolator]")
{
    Fixture fixture;
    using Encoding = ALMetalFrameInterpolator::Encoding;
    const auto encode = [&](ALMetalCommandBuffer& command, unsigned current, unsigned previous,
                            const ALMetalFrameInterpolatorFrame& frame)
    {
        Encoding result;
        const auto committed = ALMetalDevice::committedCommandBufferCount();
        REQUIRE(fixture.interpolator->encode(command, fixture.descriptor,
            fixture.inputs(current, previous), frame, result, &fixture.error));
        INFO(fixture.error);
        REQUIRE(result.ticket != 0);
        CHECK_FALSE(command.isCommitted());
        CHECK(ALMetalDevice::committedCommandBufferCount() == committed);
        return result;
    };
    const auto submit = [&](ALMetalCommandBuffer& command, Encoding encoded)
    {
        REQUIRE(command.commit(&fixture.error));
        REQUIRE(fixture.interpolator->submitted(encoded.ticket, &fixture.error));
        REQUIRE(command.waitUntilCompleted(&fixture.error));
        INFO(fixture.error);
        CHECK(fixture.interpolator->stats().history_valid);
    };

    for (unsigned current = 0; current != 3; ++current)
    {
        CAPTURE(current);
        auto command = fixture.device->makeCommandBuffer("Real interpolation seed/ready packet", &fixture.error);
        REQUIRE(command);
        const auto encoded = encode(*command, current, current ? current - 1 : current,
            fixture.frame(current + 1, current, current == 0));
        CHECK(encoded.interpolation_ready == (current == 2));
        if (current == 0)
        {
            CHECK_FALSE(fixture.interpolator->submitted(encoded.ticket, &fixture.error));
            CHECK(fixture.interpolator->lastFailure() == Failure::invalid_transaction);
            CHECK_FALSE(fixture.interpolator->stats().history_valid);
            CHECK(fixture.interpolator->stats().submitted_calls == 0);
            CHECK_FALSE(fixture.interpolator->prepare(fixture.descriptor,
                fixture.requirements, &fixture.error));
            CHECK(fixture.interpolator->lastFailure() == Failure::transaction_pending);
        }
        submit(*command, encoded);
    }
    CHECK(fixture.interpolator->stats().encoded_calls == 3);
    CHECK(fixture.interpolator->stats().submitted_calls == 3);
    CHECK(fixture.interpolator->stats().reset_calls == 1);
    fixture.checkFiniteOutput();

    auto invalid_command = fixture.device->makeCommandBuffer("Interpolation alias negative controls", &fixture.error);
    REQUIRE(invalid_command);
    // Both aliases point to the last submitted real color. The previous
    // identity/world contract is therefore valid: only the new pair-alias
    // guard can reject falsely relabeling this same storage as world4.
    auto shared_current = ALMetalTexture::retainSharedBacking(*fixture.colors[2], &fixture.error);
    REQUIRE(shared_current);
    REQUIRE(shared_current.get() != fixture.colors[2].get());
    REQUIRE(shared_current->nativeHandle() == fixture.colors[2]->nativeHandle());
    auto aliased = fixture.inputs(2, 2);
    aliased.previous_color = shared_current.get();
    Encoding rejected{999, true};
    CHECK_FALSE(fixture.interpolator->encode(*invalid_command, fixture.descriptor,
        aliased, fixture.frame(4, 3), rejected, &fixture.error));
    CHECK(rejected.ticket == 0); CHECK_FALSE(rejected.interpolation_ready);
    CHECK(fixture.interpolator->lastFailure() == Failure::invalid_pair);
    aliased = fixture.inputs(3, 2); aliased.output = fixture.colors[3].get();
    CHECK_FALSE(fixture.interpolator->encode(*invalid_command, fixture.descriptor,
        aliased, fixture.frame(4, 3), rejected, &fixture.error));
    CHECK(rejected.ticket == 0);
    CHECK(fixture.interpolator->lastFailure() == Failure::incompatible_texture);
    CHECK(fixture.interpolator->stats().encoded_calls == 3);
    CHECK(fixture.interpolator->stats().submitted_calls == 3);
    CHECK_FALSE(invalid_command->isCommitted());
    invalid_command.reset();

    {
        auto command = fixture.device->makeCommandBuffer("Abandon a ready interpolation packet", &fixture.error);
        REQUIRE(command);
        const auto abandoned = encode(*command, 3, 2, fixture.frame(4, 3));
        REQUIRE(abandoned.interpolation_ready);
        fixture.interpolator->abandon(abandoned.ticket);
        CHECK_FALSE(fixture.interpolator->stats().history_valid);
        CHECK(fixture.interpolator->stats().submitted_calls == 3);
        CHECK(fixture.interpolator->stats().abandoned_calls == 1);
        CHECK_FALSE(fixture.interpolator->submitted(abandoned.ticket, &fixture.error));
        // Drop the unsubmitted command; its encoded GPU work never executes.
    }
    {
        auto command = fixture.device->makeCommandBuffer("Reseed interpolation after abandoned packet", &fixture.error);
        REQUIRE(command);
        const auto reseeded = encode(*command, 4, 2, fixture.frame(5, 3));
        CHECK_FALSE(reseeded.interpolation_ready);
        CHECK(fixture.interpolator->stats().reset_calls == 2);
        submit(*command, reseeded);
    }
    {
        auto command = fixture.device->makeCommandBuffer("Reset interpolation surface stream", &fixture.error);
        REQUIRE(command);
        const auto reset = encode(*command, 5, 4, fixture.frame(6, 5, true, 2));
        CHECK_FALSE(reset.interpolation_ready);
        CHECK(fixture.interpolator->stats().reset_calls == 3);
        submit(*command, reset);
    }
    fixture.checkFiniteOutput();
    const auto final = fixture.interpolator->stats();
    CHECK(final.creation_successes == 1);
    CHECK(final.encoded_calls == 6);
    CHECK(final.submitted_calls == 5);
    CHECK(final.abandoned_calls == 1);
    CHECK(final.gpu_failures == 0);
}

TEST_CASE("Spatial interpolation ratios generate at rounded odd extents and recover after cancellation",
          "[metal][frame-interpolator][spatial-interpolation-ratios]")
{
    @autoreleasepool
    {
        using Inputs = ALRenderResourceInputs;
        using Mode = Inputs::MainResolutionMode;
        const auto mode = GENERATE(Mode::MetalFX, Mode::MetalFX67, Mode::MetalFX75);
        const bool reverse = GENERATE(false, true);
        Inputs inputs;
        inputs.mWidth = 257; inputs.mHeight = 145; inputs.mMainResolutionMode = mode;
        const auto size = inputs.mainViewDimensions();
        CAPTURE(static_cast<unsigned>(mode), reverse, size.mSceneWidth, size.mSceneHeight);
        CHECK(size.mSceneWidth == (mode == Mode::MetalFX ? 129u : mode == Mode::MetalFX67 ? 172u : 193u));
        CHECK(size.mSceneHeight == (mode == Mode::MetalFX ? 73u : mode == Mode::MetalFX67 ? 97u : 109u));
        Fixture fixture(size.mSceneWidth, size.mSceneHeight, size.mOutputWidth, size.mOutputHeight, reverse);
        REQUIRE(fixture.descriptor.output_width == 257);
        REQUIRE(fixture.descriptor.output_height == 145);
        using Encoding = ALMetalFrameInterpolator::Encoding;
        const auto encode = [&](ALMetalCommandBuffer& command, unsigned current, unsigned previous,
                                const ALMetalFrameInterpolatorFrame& frame)
        {
            REQUIRE(frame.jitter_x == 0.f);
            REQUIRE(frame.jitter_y == 0.f);
            REQUIRE(frame.depth_reversed == reverse);
            const auto submissions = ALMetalDevice::committedCommandBufferCount();
            Encoding result;
            REQUIRE(fixture.interpolator->encode(command, fixture.descriptor,
                fixture.inputs(current, previous), frame, result, &fixture.error));
            INFO(fixture.error);
            REQUIRE(result.ticket != 0);
            CHECK_FALSE(command.isCommitted());
            CHECK(ALMetalDevice::committedCommandBufferCount() == submissions);
            return result;
        };
        const auto submit = [&](ALMetalCommandBuffer& command, Encoding encoded)
        {
            REQUIRE(command.commit(&fixture.error));
            REQUIRE(fixture.interpolator->submitted(encoded.ticket, &fixture.error));
            REQUIRE(command.waitUntilCompleted(&fixture.error));
            INFO(fixture.error);
            CHECK(fixture.interpolator->stats().history_valid);
        };
        for (unsigned current = 0; current != 3; ++current)
        {
            auto command = fixture.device->makeCommandBuffer("Spatial ratio seed and generated output", &fixture.error);
            REQUIRE(command);
            auto frame = fixture.frame(current + 1, current, current == 0);
            const auto encoded = encode(*command, current, current ? current - 1 : current, frame);
            CHECK(encoded.interpolation_ready == (current == 2));
            submit(*command, encoded);
        }
        fixture.checkFiniteOutput();
        {
            auto command = fixture.device->makeCommandBuffer("Cancel Spatial ratio generated packet", &fixture.error);
            REQUIRE(command);
            const auto encoded = encode(*command, 3, 2, fixture.frame(4, 3));
            REQUIRE(encoded.interpolation_ready);
            const auto submissions = ALMetalDevice::committedCommandBufferCount();
            fixture.interpolator->abandon(encoded.ticket);
            CHECK_FALSE(fixture.interpolator->stats().history_valid);
            CHECK_FALSE(fixture.interpolator->submitted(encoded.ticket, &fixture.error));
            CHECK(ALMetalDevice::committedCommandBufferCount() == submissions);
            // Destruction abandons the unsubmitted encoded command and its
            // retained resources; it does not manufacture a displayed frame.
        }
        auto retry = fixture.device->makeCommandBuffer("Reseed Spatial ratio after cancellation", &fixture.error);
        REQUIRE(retry);
        const auto reseeded = encode(*retry, 4, 2, fixture.frame(5, 3));
        CHECK_FALSE(reseeded.interpolation_ready);
        submit(*retry, reseeded);
        fixture.checkFiniteOutput();
        const auto final = fixture.interpolator->stats();
        CHECK(final.creation_successes == 1);
        CHECK(final.encoded_calls == 5);
        CHECK(final.submitted_calls == 4);
        CHECK(final.reset_calls == 2);
        CHECK(final.abandoned_calls == 1);
        CHECK(final.gpu_failures == 0);
        // Native encoding/submission and finite output are component proof.
        // This fixture has no Surface, presented callbacks or cadence claim.
    }
}
