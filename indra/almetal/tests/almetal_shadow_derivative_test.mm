/**
 * @file almetal_shadow_derivative_test.mm
 * @brief Analytic projective jets against source-extracted native PCSS derivatives.
 * Copyright (C) 2026, Alchemy Viewer Project
 * SPDX-License-Identifier: LGPL-2.1-only
 */
#include "../almetalpipeline.h"
#include "../almetalworld.h"
#import <Foundation/Foundation.h>
#include <CommonCrypto/CommonDigest.h>
#include <catch2/catch_test_macros.hpp>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

namespace
{
using Pair = std::array<double, 2>;
struct alignas(16) Jet
{
    std::array<float, 4> position, dx, dy, policy;
};
static_assert(sizeof(Jet) == 64);
struct Case
{
    Jet jet;
    std::string name;
    Pair expected;
    double reference, determinant;
};

std::string hash(const std::string& value)
{
    unsigned char digest[CC_SHA256_DIGEST_LENGTH];
    CC_SHA256(value.data(), static_cast<CC_LONG>(value.size()), digest);
    std::ostringstream result;
    for (unsigned char byte : digest)
        result << std::hex << std::setw(2) << std::setfill('0') << unsigned(byte);
    return result.str();
}

std::size_t unique(const std::string& source, const std::string& marker,
                   std::size_t begin, std::size_t end)
{
    const auto at = source.find(marker, begin);
    INFO(marker);
    REQUIRE(at != std::string::npos); REQUIRE(at < end);
    const auto next = source.find(marker, at + marker.size());
    REQUIRE((next == std::string::npos || next >= end));
    return at;
}

std::string extractedKernel(const std::string& source, std::string& extracted_hash)
{
    const auto function = unique(source, "static float almetal_filter_directional_shadow_corrected(", 0, source.size());
    const auto end = unique(source, "\nstatic float almetal_shadow_map_filter(", function, source.size());
    REQUIRE(end > function); REQUIRE(end - function <= 8192);
    const auto prefix_begin = unique(source, "    const float inverse_w =", function, end);
    const auto prefix_end = unique(source, "    const uint quality =", prefix_begin, end);
    REQUIRE(prefix_end > prefix_begin); REQUIRE(prefix_end - prefix_begin <= 2048);
    const auto branch = unique(source, "    if (quality >= 3u)", prefix_end, end);
    const auto derivative_begin = unique(source, "        const float2 duvdx =", branch, end);
    const auto derivative_end = unique(source, "        return almetal_shadow_pcss(", derivative_begin, end);
    REQUIRE(derivative_end > derivative_begin); REQUIRE(derivative_end - derivative_begin <= 4096);
    unique(source, "const float2 dz_texel =", derivative_begin, derivative_end);
    unique(source, "almetal_shadow_receiver_plane_bias_corrected(", derivative_begin, derivative_end);
    // Capture the complete actual prefix, including any future unbiased
    // projected-position declaration. Never duplicate the expression under test.
    const auto prefix = source.substr(prefix_begin, prefix_end - prefix_begin);
    const auto derivatives = source.substr(derivative_begin, derivative_end - derivative_begin);
    extracted_hash = hash(prefix + derivatives);
    return std::string(R"metal(
struct I14DerivativeJet { float4 position, dx, dy, policy; };
kernel void i14_actual_pcss_derivatives(
    device const I14DerivativeJet* jets [[buffer(0)]],
    constant ALMetalWorldDirectionalShadowConstants& shadows [[buffer(1)]],
    device float4* output [[buffer(2)]], constant uint& count [[buffer(3)]],
    uint id [[thread_position_in_grid]])
{
    if (id >= count) return;
    const float4 light_position = jets[id].position;
    const float4 light_dx = jets[id].dx;
    const float4 light_dy = jets[id].dy;
    const float constant_bias = jets[id].policy.x;
)metal") + prefix + derivatives + R"metal(
    output[id] = float4(dz_texel, uvz.z,
        duvdx.x * duvdy.y - duvdx.y * duvdy.x);
}
)metal";
}

Case jet(const std::string& name, Pair uv_dx, Pair uv_dy, Pair slope,
         double w_dx, double w_dy, double bias, bool reverse, bool singular)
{
    // A projective first-order jet at u=v=.5,w=2. The independent analytic
    // plane is z=.4 + slope.u*(u-.5) + slope.v*(v-.5), reflected for reverse Z.
    // For L=w*(u,v,z,1), dL=w*d(u,v,z,0)+(u,v,z,1)*dw. This constructs
    // inputs; it does not reproduce the shader's quotient-derivative solve.
    constexpr double u = .5, v = .5, w = 2;
    const double sign = reverse ? -1 : 1;
    const double z = reverse ? .6 : .4;
    const auto differential = [&](Pair uv, double dw)
    {
        const double dz = sign * (slope[0] * uv[0] + slope[1] * uv[1]);
        return std::array<float, 4>{float(w * uv[0] + u * dw),
            float(w * uv[1] + v * dw), float(w * dz + z * dw), float(dw)};
    };
    Case result;
    result.jet = {{float(w*u), float(w*v), float(w*z), float(w)},
        differential(uv_dx, w_dx), differential(uv_dy, w_dy), {float(bias),0,0,0}};
    result.name = name + (reverse ? "_reverse" : "_forward") + "_bias" + std::to_string(bias);
    result.expected = singular ? Pair{0,0} : Pair{sign*slope[0]/128, sign*slope[1]/256};
    result.reference = z + bias;
    result.determinant = uv_dx[0]*uv_dy[1] - uv_dx[1]*uv_dy[0];
    return result;
}

std::vector<Case> cases()
{
    std::vector<Case> result;
    for (bool reverse : {false,true})
    for (bool sloped : {false,true})
    for (double bias : {0.,-.001,.001,-.004,.004})
    {
        const Pair slope = sloped ? Pair{.2,-.15} : Pair{0,0};
        const std::string plane = sloped ? "_known_plane" : "_constant_depth";
        result.push_back(jet("perspective"+plane,{.05,0},{0,.06},slope,.3,-.2,bias,reverse,false));
        result.push_back(jet("orthographic"+plane,{.05,0},{0,.06},slope,0,0,bias,reverse,false));
        // A fixed absolute determinant floor would incorrectly suppress this
        // regular tiny footprint. The accepted relative determinant gate must not.
        result.push_back(jet("tiny_regular"+plane,{.00000005,0},{0,.00000006},slope,0,0,bias,reverse,false));
        result.push_back(jet("rank_one"+plane,{.05,0},{.1,0},slope,0,0,bias,reverse,true));
        result.push_back(jet("near_rank_one"+plane,{.05,0},{.1,.00001},slope,0,0,bias,reverse,true));
        result.push_back(jet("tiny_near_rank_one"+plane,{.000005,0},{.00001,.000000001},slope,0,0,bias,reverse,true));
        // The determinant ratio is .01 here, safely above the .001 gate.
        result.push_back(jet("thin_regular"+plane,{.05,0},{.1,.001},slope,0,0,bias,reverse,false));
    }
    REQUIRE(result.size() == 140);
    return result;
}
}

TEST_CASE("almetal: PCSS projective plane derivatives are independent of constant comparison bias",
          "[almetal][shadow-derivatives]")
{
    @autoreleasepool
    {
        std::string error;
        auto device = ALMetalDevice::create(&error); INFO(error); REQUIRE(device);
        const auto path = std::filesystem::path(__FILE__).parent_path().parent_path() /
            "shaders/almetal_builtin.metal";
        REQUIRE(std::filesystem::file_size(path) <= 4u*1024u*1024u);
        std::ifstream input(path); REQUIRE(input.good());
        const std::string source{std::istreambuf_iterator<char>(input),{}};
        REQUIRE(source.size() <= 4u*1024u*1024u);
        std::string extracted_hash;
        const auto kernel = extractedKernel(source, extracted_hash);
        auto library = ALMetalShaderLibrary::compileSource(*device, source+kernel,
            "Actual PCSS quotient derivatives against analytic projective jets", &error);
        INFO(error); REQUIRE(library);
        ALMetalComputePipelineDescriptor descriptor;
        descriptor.library = library.get(); descriptor.function = "i14_actual_pcss_derivatives";
        auto pipeline = ALMetalComputePipeline::create(*device, descriptor, &error);
        INFO(error); REQUIRE(pipeline);

        const auto rows = cases();
        const auto count = static_cast<std::uint32_t>(rows.size());
        std::vector<Jet> jets; jets.reserve(rows.size());
        for (const auto& row : rows) jets.push_back(row.jet);
        auto buffer = [&](std::size_t length)
        {
            ALMetalBufferDescriptor desc; desc.length = length; desc.storage = ALMetalStorageMode::shared;
            auto result = ALMetalBuffer::create(*device, desc, &error); INFO(error); REQUIRE(result); return result;
        };
        auto inputs = buffer(jets.size()*sizeof(Jet));
        REQUIRE(inputs->write(0, jets.data(), jets.size()*sizeof(Jet), &error));
        std::vector<std::array<float,4>> actual(rows.size());
        for (auto& row : actual) row.fill(std::numeric_limits<float>::quiet_NaN());
        auto output = buffer(actual.size()*sizeof(actual[0]));
        REQUIRE(output->write(0, actual.data(), actual.size()*sizeof(actual[0]), &error));
        ALMetalWorldDirectionalShadowConstants shadows;
        shadows.resolution[0] = 128; shadows.resolution[1] = 256;
        shadows.config[3] = 3u | ALMetalWorldDirectionalShadowConstants::projection_normal_bias;
        auto command = device->makeCommandBuffer("Analytic PCSS projective derivative control", &error); REQUIRE(command);
        auto encoder = ALMetalComputeEncoder::begin(*command,"Actual extracted PCSS derivatives",&error); REQUIRE(encoder);
        REQUIRE(encoder->setPipeline(*pipeline,&error));
        REQUIRE(encoder->setBuffer(0,*inputs,0,&error));
        REQUIRE(encoder->setBytes(1,&shadows,sizeof(shadows),&error));
        REQUIRE(encoder->setBuffer(2,*output,0,&error));
        REQUIRE(encoder->setBytes(3,&count,sizeof(count),&error));
        REQUIRE(encoder->dispatch(count,1,1,64,1,1,&error));
        REQUIRE(encoder->end(&error));
        REQUIRE(command->commitAndWait(&error)); INFO(error);
        REQUIRE(output->read(0,actual.data(),actual.size()*sizeof(actual[0]),&error));
        std::cout << "issue14_derivatives source_sha256=" << hash(source)
            << " extracted_sha256=" << extracted_hash << " cases=" << count
            << " scope=analytic_local_projective_jets_no_raster_visibility_claim\n";
        unsigned mismatches = 0;
        for (std::size_t i=0;i<rows.size();++i)
        {
            const auto& row = rows[i]; const auto& value = actual[i];
            CAPTURE(row.name,row.expected[0],row.expected[1],value[0],value[1]);
            bool matches = true;
            for (unsigned axis=0;axis<2;++axis)
            {
                const double tolerance = 5e-8 + 3e-5*std::abs(row.expected[axis]);
                const bool valid = std::isfinite(value[axis]) &&
                    std::abs(double(value[axis])-row.expected[axis]) <= tolerance;
                CHECK(valid); matches = matches && valid;
            }
            CHECK(std::isfinite(value[2])); CHECK(std::abs(double(value[2])-row.reference) <= 2e-7);
            CHECK(std::isfinite(value[3]));
            CHECK(std::abs(double(value[3])-row.determinant) <= 1e-12+3e-5*std::abs(row.determinant));
            mismatches += !matches;
            std::cout << "issue14_derivative_cell name=" << row.name << " expected_u=" << row.expected[0]
                << " expected_v=" << row.expected[1] << " actual_u=" << value[0] << " actual_v=" << value[1]
                << " comparison_z=" << value[2] << " determinant=" << value[3] << " match=" << matches << '\n';
        }
        std::cout << "issue14_derivative_summary cases=" << count << " mismatches=" << mismatches << '\n';
    }
}
