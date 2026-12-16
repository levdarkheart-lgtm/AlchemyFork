/** Pure CPU operation ordering and lease ownership; no resource is dereferenced. */
#include "../almetalordereduireplay.h"
#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <variant>

namespace
{
using Journal = ALMetalOrderedUIReplay;
using Releases = std::array<unsigned, 8>;

// CPU identity stubs only. These pointers never identify constructed native
// resources and are never dereferenced or passed to a renderer/device. The
// deleter measures shared ownership of a hypothetical published generation.
template <typename Resource>
std::shared_ptr<const Resource> lease(std::uintptr_t identity, unsigned& released)
{
    return {reinterpret_cast<const Resource*>(identity),
            [&released](const Resource*) noexcept { ++released; }};
}

ALMetalUIBatch ui(Releases& releases)
{
    ALMetalUIBatch result;
    result.vertex_lease = lease<ALMetalBuffer>(0x1000, releases[0]);
    result.vertices = result.vertex_lease.get();
    result.texture_lease = lease<ALMetalTexture>(0x3000, releases[2]);
    result.texture = result.texture_lease.get();
    result.vertex_count = 6;
    result.target_width = 1920;
    result.target_height = 1080;
    result.viewport = {1., 2., 1918., 1076., .1, .9};
    result.scissor = {3, 4, 1900, 1000};
    return result;
}

ALMetalHUDIndexedBatch hud(Releases& releases)
{
    ALMetalHUDIndexedBatch result;
    result.vertex_lease = lease<ALMetalBuffer>(0x4000, releases[3]);
    result.index_lease = lease<ALMetalBuffer>(0x5000, releases[4]);
    result.vertices = result.vertex_lease.get();
    result.indices = result.index_lease.get();
    result.vertex_count = 8;
    result.index_count = 12;
    result.texture_count = 2;
    result.texture_leases[0] = lease<ALMetalTexture>(0x6000, releases[5]);
    result.texture_leases[1] = lease<ALMetalTexture>(0x7000, releases[6]);
    result.textures[0] = result.texture_leases[0].get();
    result.textures[1] = result.texture_leases[1].get();
    result.target_width = 1920;
    result.target_height = 1080;
    return result;
}

void checkSampler(const ALMetalSamplerDescriptor& actual,
                  const ALMetalSamplerDescriptor& expected)
{
    CHECK(actual.min_filter == expected.min_filter);
    CHECK(actual.mag_filter == expected.mag_filter);
    CHECK(actual.mip_filter == expected.mip_filter);
    CHECK(actual.address_s == expected.address_s);
    CHECK(actual.address_t == expected.address_t);
    CHECK(actual.address_r == expected.address_r);
    CHECK(actual.max_anisotropy == expected.max_anisotropy);
    CHECK(actual.normalized_coordinates == expected.normalized_coordinates);
    CHECK(actual.label.empty()); // Labels do not affect the native sampler.
}

void checkRaster(const ALMetalUIBlendState& actual,
                 const ALMetalUIBlendState& expected)
{
    CHECK(actual.enabled == expected.enabled);
    CHECK(actual.source_rgb == expected.source_rgb);
    CHECK(actual.destination_rgb == expected.destination_rgb);
    CHECK(actual.rgb_operation == expected.rgb_operation);
    CHECK(actual.source_alpha == expected.source_alpha);
    CHECK(actual.destination_alpha == expected.destination_alpha);
    CHECK(actual.alpha_operation == expected.alpha_operation);
    CHECK(actual.write_mask == expected.write_mask);
}

void checkDepth(const ALMetalUIDepthState& actual,
                const ALMetalUIDepthState& expected)
{
    CHECK(actual.enabled == expected.enabled);
    CHECK(actual.write_enabled == expected.write_enabled);
    CHECK(actual.reverse_z == expected.reverse_z);
    CHECK(actual.compare == expected.compare);
}
}

TEST_CASE("Ordered UI replay preserves interleaved draw and localized depth operations",
          "[ordered-ui-replay]")
{
    Releases releases{};
    Journal journal;
    auto first = ui(releases);
    first.index_lease = lease<ALMetalBuffer>(0x2000, releases[1]);
    first.indices = first.index_lease.get();
    first.position_offset = 16; first.texcoord_offset = 112; first.color_offset = 160;
    first.index_offset = 8; first.index_type = ALMetalIndexType::uint32; first.index_count = 9;
    first.shader = ALMetalUIShader::solid_color;
    first.primitive = ALMetalUIPrimitive::triangle_strip;
    first.sample_linear_storage = true;
    first.texture_premultiplied_color = true;
    first.text_shadow_mode = 2;
    first.minimum_alpha = .125f;
    first.solid_color[0] = .25f; first.solid_color[1] = .5f;
    first.solid_color[2] = .75f; first.solid_color[3] = .875f;
    first.depth = {true, true, true, ALMetalCompareFunction::greater_equal};
    first.depth_bias_slope = -1.25f; first.depth_bias_units = -.75f;
    first.cull_mode = ALMetalCullMode::back;
    first.blend.source_rgb = ALMetalBlendFactor::destination_color;
    first.blend.destination_rgb = ALMetalBlendFactor::one_minus_source_color;
    first.blend.rgb_operation = ALMetalBlendOperation::reverse_subtract;
    first.blend.source_alpha = ALMetalBlendFactor::one;
    first.blend.destination_alpha = ALMetalBlendFactor::destination_alpha;
    first.blend.alpha_operation = ALMetalBlendOperation::maximum;
    first.blend.write_mask = ALMetalColorWriteMask::rgb;
    first.sampler.min_filter = ALMetalSamplerFilter::nearest;
    first.sampler.mag_filter = ALMetalSamplerFilter::nearest;
    first.sampler.mip_filter = ALMetalSamplerMipFilter::none;
    first.sampler.address_s = ALMetalSamplerAddressMode::clamp_to_zero;
    first.sampler.address_t = ALMetalSamplerAddressMode::mirror_repeat;
    first.sampler.address_r = ALMetalSamplerAddressMode::clamp_to_edge;
    first.sampler.max_anisotropy = 8;
    first.sampler.normalized_coordinates = false;
    first.sampler.label = std::string(256, 'x');
    first.matrices.modelview[2] = 3.f;
    first.matrices.projection[5] = 7.f;
    first.matrices.modelview_projection[9] = 11.f;
    first.matrices.inverse_projection[12] = 13.f;
    first.matrices.texture0[14] = 17.f;
    first.matrices.normal[2][3] = 19.f;
    auto attachment = hud(releases);
    Journal::DepthRect clear{{4, 8, 24, 32}, false, 0.f, ALMetalCompareFunction::always};
    Journal::DepthRect restore{{4, 8, 24, 32}, true, .75f, ALMetalCompareFunction::less};

    REQUIRE(journal.record(first));
    REQUIRE(journal.record(clear));
    REQUIRE(journal.record(attachment));
    REQUIRE(journal.record(restore));
    CHECK(journal.complete()); CHECK(std::strlen(journal.reason()) == 0);
    REQUIRE(journal.operations().size() == 4);
    const auto& saved = std::get<ALMetalUIBatch>(journal.operations()[0]);
    CHECK(saved.vertices == first.vertices); CHECK(saved.vertex_lease.get() == first.vertices);
    CHECK(saved.indices == first.indices); CHECK(saved.index_lease.get() == first.indices);
    CHECK(saved.texture == first.texture); CHECK(saved.texture_lease.get() == first.texture);
    CHECK(saved.position_offset == first.position_offset);
    CHECK(saved.texcoord_offset == first.texcoord_offset); CHECK(saved.color_offset == first.color_offset);
    CHECK(saved.index_offset == first.index_offset); CHECK(saved.index_type == first.index_type);
    CHECK(saved.index_count == first.index_count); CHECK(saved.vertex_count == first.vertex_count);
    CHECK(saved.sample_linear_storage); CHECK(saved.texture_premultiplied_color);
    CHECK(saved.shader == first.shader); CHECK(saved.primitive == first.primitive);
    CHECK(saved.text_shadow_mode == first.text_shadow_mode); CHECK(saved.minimum_alpha == first.minimum_alpha);
    CHECK(std::equal(std::begin(saved.solid_color), std::end(saved.solid_color), first.solid_color));
    CHECK(std::memcmp(&saved.matrices, &first.matrices, sizeof(first.matrices)) == 0);
    CHECK(saved.depth_bias_slope == first.depth_bias_slope); CHECK(saved.depth_bias_units == first.depth_bias_units);
    CHECK(saved.cull_mode == first.cull_mode);
    CHECK(saved.viewport.x == 1.); CHECK(saved.viewport.y == 2.);
    CHECK(saved.viewport.width == 1918.); CHECK(saved.viewport.height == 1076.);
    CHECK(saved.viewport.near_depth == .1); CHECK(saved.viewport.far_depth == .9);
    CHECK(saved.scissor.x == 3); CHECK(saved.scissor.y == 4);
    CHECK(saved.scissor.width == 1900); CHECK(saved.scissor.height == 1000);
    CHECK(saved.target_width == first.target_width); CHECK(saved.target_height == first.target_height);
    checkSampler(saved.sampler, first.sampler); checkRaster(saved.blend, first.blend); checkDepth(saved.depth, first.depth);
    CHECK(first.sampler.label.size() == 256); // Recording did not mutate the real batch.
    const auto& saved_clear = std::get<Journal::DepthRect>(journal.operations()[1]);
    CHECK(saved_clear.rect.x == 4); CHECK(saved_clear.rect.y == 8);
    CHECK(saved_clear.rect.width == 24); CHECK(saved_clear.rect.height == 32);
    CHECK_FALSE(saved_clear.restore); CHECK(saved_clear.clear_depth == 0.f);
    CHECK(saved_clear.compare == ALMetalCompareFunction::always);
    CHECK(std::get<ALMetalHUDIndexedBatch>(journal.operations()[2]).vertices == attachment.vertices);
    const auto& saved_restore = std::get<Journal::DepthRect>(journal.operations()[3]);
    CHECK(saved_restore.restore); CHECK(saved_restore.clear_depth == .75f);
    CHECK(saved_restore.compare == ALMetalCompareFunction::less);
}

TEST_CASE("Ordered UI replay rejects borrowed or mismatched geometry generations",
          "[ordered-ui-replay]")
{
    Releases releases{};
    Journal journal;
    auto batch = ui(releases);
    SECTION("borrowed vertex") { batch.vertex_lease.reset(); }
    SECTION("different vertex generation") { batch.vertex_lease = lease<ALMetalBuffer>(0x1100, releases[1]); }
    SECTION("empty ownership alias")
    {
        batch.vertex_lease = std::shared_ptr<const ALMetalBuffer>(std::shared_ptr<int>{}, batch.vertices);
        REQUIRE(batch.vertex_lease.get() == batch.vertices);
        REQUIRE(batch.vertex_lease.use_count() == 0);
    }
    SECTION("borrowed index") { batch.indices = reinterpret_cast<const ALMetalBuffer*>(0x2000); }
    SECTION("different index generation")
    {
        batch.indices = reinterpret_cast<const ALMetalBuffer*>(0x2000);
        batch.index_lease = lease<ALMetalBuffer>(0x2100, releases[1]);
    }
    CHECK_FALSE(journal.record(batch)); CHECK_FALSE(journal.complete());
    CHECK_FALSE(journal.operations().size()); CHECK(std::strlen(journal.reason()) > 0);
}

TEST_CASE("Ordered UI replay requires texture ownership only for sampling UI programs",
          "[ordered-ui-replay]")
{
    Releases releases{};
    Journal journal;
    auto batch = ui(releases);
    batch.texture_lease.reset();
    for (const auto shader : {ALMetalUIShader::textured, ALMetalUIShader::solid_color,
                              ALMetalUIShader::alpha_mask_textured})
    {
        CAPTURE(shader);
        journal.reset(); batch.shader = shader;
        CHECK_FALSE(journal.record(batch)); CHECK_FALSE(journal.complete());
    }
    for (const auto shader : {ALMetalUIShader::vertex_color, ALMetalUIShader::uniform_color,
                              ALMetalUIShader::alpha_mask_solid})
    {
        CAPTURE(shader);
        journal.reset(); batch.shader = shader;
        REQUIRE(journal.record(batch)); CHECK(journal.complete());
    }
    journal.reset(); batch.shader = ALMetalUIShader::textured;
    batch.texture_lease = lease<ALMetalTexture>(0x3100, releases[2]);
    CHECK_FALSE(journal.record(batch)); CHECK_FALSE(journal.complete());
}

TEST_CASE("Ordered HUD replay owns every sampled ladder slot and emissive generation",
          "[ordered-ui-replay]")
{
    Releases releases{};
    Journal journal;
    auto batch = hud(releases);
    SECTION("missing last ladder lease") { batch.texture_leases[1].reset(); }
    SECTION("wrong ladder generation") { batch.texture_leases[1] = lease<ALMetalTexture>(0x7100, releases[6]); }
    SECTION("borrowed HUD geometry") { batch.index_lease.reset(); }
    SECTION("missing sampled texture") { batch.textures[1] = nullptr; }
    SECTION("excessive texture count") { batch.texture_count = ALMetalHUDIndexedBatch::max_textures + 1; }
    SECTION("missing PBR emissive") { batch.shader = ALMetalHUDShader::pbr_alpha; batch.texture_count = 1; }
    SECTION("borrowed PBR emissive")
    {
        batch.shader = ALMetalHUDShader::pbr_opaque; batch.texture_count = 1;
        batch.emissive_texture = reinterpret_cast<const ALMetalTexture*>(0x8000);
    }
    CHECK_FALSE(journal.record(batch)); CHECK_FALSE(journal.complete());
    CHECK(journal.operations().empty());
}

TEST_CASE("Ordered HUD replay snapshots exact static PBR state without palette aliases",
          "[ordered-ui-replay]")
{
    Releases releases{};
    Journal journal;
    auto batch = hud(releases);
    batch.shader = ALMetalHUDShader::pbr_opaque; batch.texture_count = 1;
    batch.emissive_lease = lease<ALMetalTexture>(0x8000, releases[7]);
    batch.emissive_texture = batch.emissive_lease.get();
    batch.position_offset = 16; batch.texcoord_offset = 160; batch.texcoord1_offset = 224;
    batch.color_offset = 288; batch.index_offset = 12; batch.index_type = ALMetalIndexType::uint32;
    batch.highlight_color[2] = .75f; batch.highlight_color[3] = .5f;
    batch.pbr_base_color_transform[6] = .25f;
    batch.pbr_emissive_transform[4] = .125f;
    batch.pbr_emissive_color[0] = 2.f; batch.pbr_emissive_color[3] = 3.f;
    batch.matrices.modelview_projection[5] = 7.f;
    batch.minimum_alpha = -1.f;
    batch.double_sided = true;
    batch.depth = {true, true, false, ALMetalCompareFunction::less_equal};
    batch.depth_bias_slope = 1.f; batch.depth_bias_units = 2.f;
    batch.viewport = {2., 4., 1800., 900., 0., 1.};
    batch.scissor = {3, 5, 1700, 800};
    batch.blend.enabled = false;
    batch.sampler.address_s = ALMetalSamplerAddressMode::clamp_to_zero;
    batch.sampler.label = std::string(128, 'h');
    REQUIRE(journal.record(batch));
    const auto& saved = std::get<ALMetalHUDIndexedBatch>(journal.operations()[0]);
    CHECK(saved.vertices == batch.vertices); CHECK(saved.indices == batch.indices);
    CHECK(saved.vertex_lease.get() == batch.vertices); CHECK(saved.index_lease.get() == batch.indices);
    CHECK(saved.textures == batch.textures); CHECK(saved.texture_leases == batch.texture_leases);
    CHECK(saved.texture_count == 1); CHECK(saved.emissive_texture == batch.emissive_texture);
    CHECK(saved.emissive_lease.get() == batch.emissive_texture);
    CHECK(saved.position_offset == 16); CHECK(saved.texcoord_offset == 160);
    CHECK(saved.texcoord1_offset == 224); CHECK(saved.color_offset == 288);
    CHECK(saved.vertex_count == 8); CHECK(saved.index_offset == 12);
    CHECK(saved.index_count == 12); CHECK(saved.index_type == ALMetalIndexType::uint32);
    CHECK(saved.skin_palette == nullptr); CHECK(saved.skin_palette_float_count == 0);
    CHECK(saved.skin_joint_count == 0); CHECK(saved.weight_offset == 0);
    CHECK(std::equal(std::begin(saved.highlight_color), std::end(saved.highlight_color), batch.highlight_color));
    CHECK(std::equal(std::begin(saved.pbr_base_color_transform), std::end(saved.pbr_base_color_transform), batch.pbr_base_color_transform));
    CHECK(std::equal(std::begin(saved.pbr_emissive_transform), std::end(saved.pbr_emissive_transform), batch.pbr_emissive_transform));
    CHECK(std::equal(std::begin(saved.pbr_emissive_color), std::end(saved.pbr_emissive_color), batch.pbr_emissive_color));
    CHECK(std::memcmp(&saved.matrices, &batch.matrices, sizeof(batch.matrices)) == 0);
    CHECK(saved.shader == batch.shader); CHECK(saved.minimum_alpha == -1.f); CHECK(saved.double_sided);
    CHECK(saved.depth_bias_slope == 1.f); CHECK(saved.depth_bias_units == 2.f);
    CHECK(saved.viewport.x == 2.); CHECK(saved.viewport.y == 4.);
    CHECK(saved.viewport.width == 1800.); CHECK(saved.viewport.height == 900.);
    CHECK(saved.scissor.x == 3); CHECK(saved.scissor.y == 5);
    CHECK(saved.scissor.width == 1700); CHECK(saved.scissor.height == 800);
    CHECK(saved.target_width == 1920); CHECK(saved.target_height == 1080);
    checkSampler(saved.sampler, batch.sampler); checkRaster(saved.blend, batch.blend); checkDepth(saved.depth, batch.depth);
}

TEST_CASE("Ordered HUD replay refuses every unsupported skinning representation",
          "[ordered-ui-replay]")
{
    Releases releases{};
    Journal journal;
    auto batch = hud(releases);
    SECTION("palette pointer") { batch.skin_palette = reinterpret_cast<const float*>(0x9000); }
    SECTION("palette count") { batch.skin_palette_float_count = 16; }
    SECTION("joint count") { batch.skin_joint_count = 1; }
    SECTION("weight binding") { batch.weight_offset = 16; }
    SECTION("skinned highlight shader") { batch.shader = ALMetalHUDShader::highlight_skinned; }
    SECTION("skinned debug shader") { batch.shader = ALMetalHUDShader::debug_skinned; }
    CHECK_FALSE(journal.record(batch)); CHECK_FALSE(journal.complete());
    CHECK(journal.operations().empty());
    CHECK(std::string(journal.reason()) == "Skinned HUD replay is not certified");
}

TEST_CASE("Ordered UI replay pins old generations across caller replacement until reset",
          "[ordered-ui-replay]")
{
    Releases releases{};
    Journal journal;
    auto batch = ui(releases);
    const auto* old_vertices = batch.vertices;
    const auto* old_texture = batch.texture;
    REQUIRE(journal.record(batch));
    batch.vertex_lease = lease<ALMetalBuffer>(0x1100, releases[1]);
    batch.texture_lease = lease<ALMetalTexture>(0x3100, releases[3]);
    batch.vertices = batch.vertex_lease.get(); batch.texture = batch.texture_lease.get();
    CHECK(releases[0] == 0); CHECK(releases[2] == 0);
    const auto& saved = std::get<ALMetalUIBatch>(journal.operations()[0]);
    CHECK(saved.vertices == old_vertices); CHECK(saved.texture == old_texture);
    CHECK(saved.vertices != batch.vertices); CHECK(saved.texture != batch.texture);
    journal.reset();
    CHECK(releases[0] == 1); CHECK(releases[2] == 1);
    CHECK(releases[1] == 0); CHECK(releases[3] == 0);
    CHECK(journal.complete()); CHECK(journal.operations().empty());
    REQUIRE(journal.record(batch));
    CHECK(std::get<ALMetalUIBatch>(journal.operations()[0]).vertices == batch.vertices);
}

TEST_CASE("Ordered UI replay retains fixed storage and fails closed at its operation limit",
          "[ordered-ui-replay]")
{
    Journal journal;
    const auto capacity = journal.operations().capacity();
    REQUIRE(capacity >= Journal::max_operations);
    for (std::size_t index = 0; index < Journal::max_operations; ++index)
        REQUIRE(journal.record(Journal::DepthRect{{0, 0, 8, 8}, index % 2 != 0, .5f,
                                                 ALMetalCompareFunction::always}));
    const auto* storage = journal.operations().data();
    CHECK(journal.complete()); CHECK(journal.operations().size() == Journal::max_operations);
    CHECK_FALSE(journal.record(Journal::DepthRect{})); CHECK_FALSE(journal.complete());
    CHECK(journal.operations().size() == Journal::max_operations);
    CHECK(journal.operations().data() == storage); CHECK(journal.operations().capacity() == capacity);
    CHECK(std::string(journal.reason()) == "UI replay operation limit exceeded");
    journal.reset();
    REQUIRE(journal.record(Journal::DepthRect{}));
    CHECK(journal.complete()); CHECK(journal.operations().size() == 1);
    CHECK(journal.operations().data() == storage); CHECK(journal.operations().capacity() == capacity);
}

TEST_CASE("Ordered UI replay never certifies a partial capture after an unsupported operation",
          "[ordered-ui-replay]")
{
    Releases releases{};
    Journal journal;
    auto batch = ui(releases);
    REQUIRE(journal.record(batch));
    REQUIRE(journal.record(Journal::DepthRect{{2, 4, 8, 16}, false, 0.f,
                                             ALMetalCompareFunction::always}));
    static constexpr char reason[] = "UI depth clear was only partially captured";
    journal.reject(reason);
    journal.reject("Later error must not hide the first incomplete operation");
    CHECK_FALSE(journal.complete()); CHECK(journal.reason() == reason);
    CHECK_FALSE(journal.record(batch)); CHECK_FALSE(journal.record(Journal::DepthRect{}));
    CHECK(journal.operations().size() == 2);
    journal.reset(); CHECK(journal.complete()); CHECK(journal.operations().empty());
    journal.reject(nullptr); CHECK_FALSE(journal.complete()); CHECK(std::strlen(journal.reason()) > 0);
}
