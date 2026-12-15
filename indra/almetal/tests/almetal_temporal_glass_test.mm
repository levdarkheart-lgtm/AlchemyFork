/** Stationary transparent panes through actual color/motion/reconstruction.
 * SPDX-License-Identifier: LGPL-2.1-only
 */
#include "almetal_world_inputs_fixture.h"
#include "../almetalauroraconventions.h"
#include "../almetaltemporalworldhistory.h"
#include <bit>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <numeric>
#include <simd/simd.h>

namespace
{
constexpr unsigned GW = 128, GH = 64, GOW = 192, GOH = 96, GPhases = 18, GWarm = 108, GStable = 54;
using GColor = std::array<float, 4>;
using GHalf  = std::array<__fp16, 4>;
enum class GlassFamily
{
    legacy,
    pbr_single,
    pbr_multi
};
const char* familyName(GlassFamily family)
{
    switch (family)
    {
        case GlassFamily::legacy:
            return "legacy";
        case GlassFamily::pbr_single:
            return "pbr-single";
        case GlassFamily::pbr_multi:
            return "pbr-multi";
    }
    return "unknown";
}
struct GlassSettings
{
    float camera_x = 0.f, camera_yaw = 0.f, pane_x = 0.f, wall_x = 0.f;
    float uv_shift = 0.f;
    bool  overlap = false, invalid_previous = false, zero_alpha = false, glare = false;
    // Independent lower-level controls keep sampling fixed while testing the
    // reactive-only policy. Production selects both through its qualified route.
    bool  animated_alpha_filtering = false, animated_alpha_stabilization = false;
    bool  animated_alpha_parallax_history = false;
    float animated_alpha_reactivity = .9f;
    bool  reset_history = false;
    float water_input_depth = 0.f;
};
struct GlassPixels
{
    std::vector<GColor>                color, opaque, output;
    std::vector<float>                 depth;
    std::vector<std::array<__fp16, 2>> motion;
    std::vector<std::uint8_t>          actual_rejection, used_rejection, generated_reactivity;
    std::array<float, 2>               jitter{};
    unsigned                           phase = 0, valid_previous = 0, identical_previous_forward_mvp = 0;
    unsigned                           matrix_only_previous_forward = 0;
};
template<class T>
void glassRaw(const std::filesystem::path& path, const std::vector<T>& pixels)
{
    std::ofstream f(path, std::ios::binary);
    REQUIRE(f.good());
    f.write(reinterpret_cast<const char*>(pixels.data()), pixels.size() * sizeof(T));
    REQUIRE(f.good());
}
std::vector<GColor> glassColors(const ALMetalTexture& t, const ALMetalDevice& device, std::string& error)
{
    REQUIRE(t.descriptor().format == ALMetalPixelFormat::rgba16_float);
    std::vector<GHalf> half(std::size_t(t.width()) * t.height());
    REQUIRE(t.readback(device, 0, 0, {}, half.data(), t.width() * 8, &error));
    INFO(error);
    std::vector<GColor> out(half.size());
    for (std::size_t p = 0; p < out.size(); ++p)
        for (unsigned c = 0; c < 4; ++c)
            out[p][c] = half[p][c];
    return out;
}
struct GlassFixture : Fixture
{
    struct Geometry
    {
        float        positions[8][4]{}, normals[8][4]{}, uv[8][2]{};
        std::uint8_t colors[8][4]{};
        float        tangents[8][4]{}, weights[8][4]{}, cloth[8][4]{};
    };
    ALMetalTemporalWorldHistory                 history;
    std::unique_ptr<ALMetalAuroraReconstructor> aurora;
    std::unique_ptr<ALMetalTemporalScaler>      metalfx;
    std::unique_ptr<ALMetalRenderTarget>        hdr, opaque_color, opaque_depth, reconstructed, resolved;
    std::unique_ptr<ALMetalTexture>             rejection_snapshot;
    ALMetalWorldAlphaEnvironment                environment;
    ALMetalWorldLegacyAlphaLighting             lighting;
    const ALMetalTexture *neutral_cube = nullptr, *bright_cube = nullptr, *wall_texture = nullptr, *pane_texture = nullptr,
                         *white = nullptr;
    ALMetalWorldSimpleBatch wall, pane, second, glare_pane;
    GlassFamily             family;
    bool                    use_metalfx = false, reverse_z = true;
    unsigned                resolution_mode = 6, output_width = GOW, output_height = GOH;
    unsigned                jitter_phase_count = GPhases;
    float                   opacity     = .35f;
    GlassSettings           previous_settings{};
    bool                    has_previous_settings = false;
    std::filesystem::path   output_dir;
    std::uint64_t           world_id = 0;

    static std::array<float, 16> projection(bool reverse = true)
    {
        std::array<float, 16> p{};
        p[0]  = .5f;
        p[5]  = 1.f;
        p[11] = -1.f;
        p[14] = .1f;
        if (!reverse)
        {
            // Forward depth follows the viewer's GL clip convention before
            // the owned vertex path converts it to Metal [0,1] raster depth.
            constexpr float near = .1f, far = 100.f;
            p[10] = -(far + near) / (far - near);
            p[14] = -2.f * far * near / (far - near);
        }
        return p;
    }
    explicit GlassFixture(GlassFamily f, bool mfx = false, float alpha = .35f,
                          unsigned mode = 6, bool reverse = true)
        : family(f), use_metalfx(mfx), reverse_z(reverse), resolution_mode(mfx ? mode : 8), opacity(alpha)
    {
        if (use_metalfx)
        {
            REQUIRE(mode >= 5);
            REQUIRE(mode <= 7);
            // Keep the existing 128x64 source/insets. Each output produces
            // exactly that source under the production rational ceil policy.
            output_width = mode == 5 ? 256u : mode == 6 ? 192u : 170u;
            output_height = mode == 5 ? 128u : mode == 6 ? 96u : 85u;
        }
        if (const char* p = std::getenv("ALCHEMY_TEMPORAL_GLASS_OUTPUT"))
            output_dir = p;
        aurora = ALMetalAuroraReconstructor::create(*device, &error);
        REQUIRE(aurora);
        INFO(error);
        aurora->setFrameData(data);
        ALMetalAuroraDescriptor ad{ GW, GH, output_width, output_height };
        REQUIRE(aurora->prepare(ad, &error));
        if (use_metalfx)
        {
            metalfx = ALMetalTemporalScaler::create(*device, &error);
            REQUIRE(metalfx);
            ALMetalTemporalScalerRequirements r;
            REQUIRE(metalfx->prepare({ GW, GH, output_width, output_height }, r, &error));
        }
        hdr           = renderer->prepareTemporalTarget(GW, GH, false, &error);
        opaque_color  = renderer->prepareTemporalTarget(GW, GH, false, &error);
        opaque_depth  = renderer->prepareTemporalOpaqueDepth(GW, GH, &error);
        reconstructed = renderer->prepareTemporalTarget(output_width, output_height, use_metalfx, &error);
        resolved      = renderer->prepareTemporalTarget(output_width, output_height, false, &error);
        REQUIRE(hdr);
        REQUIRE(opaque_color);
        REQUIRE(opaque_depth);
        REQUIRE(reconstructed);
        REQUIRE(resolved);
        ALMetalTextureDescriptor rd;
        rd.width           = GW;
        rd.height          = GH;
        rd.format          = ALMetalPixelFormat::r8_unorm;
        rd.usage           = ALMetalTextureUsage::shader_read;
        rejection_snapshot = ALMetalTexture::create(*device, rd, &error);
        REQUIRE(rejection_snapshot);
        environment.water_plane[2] = 1.f;
        environment.water_plane[3] = -100.f;
        environment.water_fog[0] = environment.water_fog[2] = 1.f;
        environment.glow_max_y[0]                           = 1.f;
        environment.glow_max_y[2]                           = -1.f;
        environment.glow_max_y[3]                           = 1.f;
        environment.light_direction[2]                      = 1.f;
        environment.atmospheric[1] = environment.atmospheric[2] = environment.atmospheric[3] = 1.f;
        environment.atmos_sunlit[3] = environment.atmos_sunlit_linear[3] = 1.f;
        environment.environment[0]                                       = 1.f;
        for (unsigned i = 0; i < 3; ++i)
        {
            environment.eye_to_sky[i][i]       = 1.f;
            environment.atmos_sunlit[i]        = .25f;
            environment.atmos_sunlit_linear[i] = .2f;
        }
        lighting.sun_direction[2] = 1.f;
        lighting.parameters[0]    = 128.f;
        lighting.parameters[1]    = .004f;
        lighting.parameters[2]    = 1.f;
        neutral_cube              = cube({ 0, 0, 0, 255 });
        bright_cube               = cube({ 255, 230, 210, 255 });
        const std::uint8_t w[4]{ 255, 255, 255, 255 };
        white            = texture(ALMetalPixelFormat::rgba8_unorm, 1, w, 4);
        wall_texture     = detail();
        pane_texture     = patternedPane(alpha);
        wall             = card(901, 0, -4.f, -7.9f, 7.9f, -3.9f, 3.9f, wall_texture, false);
        const unsigned n = family == GlassFamily::legacy ? 1 : 2;
        pane             = card(902, n, -2.f, -3.2f, .8f, -1.6f, 1.6f, pane_texture, true, family == GlassFamily::pbr_multi);
        if (family == GlassFamily::legacy)
            glare_pane = card(902, 1, -2.f, -3.2f, .8f, -1.6f, 1.6f, flatColor({ .13f, .4f, .6f, 0 }), true, false, 128);
        second = card(903, 0, -2.5f, -2.2f, .2f, -1.4f, 1.4f, flatColor({ .65f, .12f, .1f, .35f }), true);
    }
    ~GlassFixture()
    {
        renderer->cancelCommandBatch();
        device->waitUntilIdle();
    }
    const ALMetalTexture* cube(std::array<std::uint8_t, 4> value)
    {
        ALMetalTextureDescriptor d;
        d.type                            = ALMetalTextureType::texture_cube;
        d.format                          = ALMetalPixelFormat::rgba8_unorm;
        d.usage                           = ALMetalTextureUsage::shader_read;
        std::shared_ptr<ALMetalTexture> t = ALMetalTexture::create(*device, d, &error);
        REQUIRE(t);
        auto c = device->makeCommandBuffer("Glass authored neutral/specular environment", &error);
        REQUIRE(c);
        for (unsigned face = 0; face < 6; ++face)
            REQUIRE(t->upload(*c, 0, face, {}, value.data(), 4, &error));
        REQUIRE(c->commitAndWait(&error));
        resources->textures.push_back(t);
        return t.get();
    }
    const ALMetalTexture* flatColor(GColor value)
    {
        GHalf half;
        std::copy(value.begin(), value.end(), half.begin());
        return texture(ALMetalPixelFormat::rgba16_float, 1, half.data(), 8);
    }
    const ALMetalTexture* patternedPane(float alpha)
    {
        std::vector<GHalf> pixels(32 * 32);
        for (unsigned y = 0; y < 32; ++y)
            for (unsigned x = 0; x < 32; ++x)
            {
                const float t = .5f + .5f * std::sin(x * .37f + y * .13f);
                auto&       p = pixels[y * 32 + x];
                p[0]          = .1f + .06f * t;
                p[1]          = .32f + .12f * t;
                p[2]          = .5f + .12f * t;
                p[3]          = alpha * (.85f + .15f * t);
            }
        return texture(ALMetalPixelFormat::rgba16_float, 32, pixels.data(), 32 * 8);
    }
    const ALMetalTexture* detail()
    {
        std::vector<std::array<std::uint8_t, 4>> pixels(256 * 256);
        for (unsigned y = 0; y < 256; ++y)
            for (unsigned x = 0; x < 256; ++x)
            {
                const float a       = .5f + .32f * std::sin(x * .73f + y * .19f) * std::cos(y * .53f);
                pixels[y * 256 + x] = { std::uint8_t(255 * a), std::uint8_t(255 * (.2f + .6f * a)), std::uint8_t(255 * (.8f - .6f * a)),
                                        255 };
            }
        ALMetalTextureDescriptor d;
        d.width = d.height                = 256;
        d.format                          = ALMetalPixelFormat::rgba8_unorm;
        d.mipmap_level_count              = 9;
        d.usage                           = ALMetalTextureUsage::shader_read;
        std::shared_ptr<ALMetalTexture> t = ALMetalTexture::create(*device, d, &error);
        REQUIRE(t);
        auto c = device->makeCommandBuffer("Glass independently authored background mip chain", &error);
        REQUIRE(c);
        unsigned extent = 256;
        for (unsigned level = 0; level < 9; ++level)
        {
            REQUIRE(t->upload(*c, level, 0, {}, pixels.data(), extent * 4, &error));
            if (extent == 1)
                break;
            std::vector<std::array<std::uint8_t, 4>> next(extent * extent / 4);
            for (unsigned y = 0; y < extent / 2; ++y)
                for (unsigned x = 0; x < extent / 2; ++x)
                    for (unsigned k = 0; k < 4; ++k)
                    {
                        unsigned sum = 0;
                        for (unsigned dy = 0; dy < 2; ++dy)
                            for (unsigned dx = 0; dx < 2; ++dx)
                                sum += pixels[(2 * y + dy) * extent + 2 * x + dx][k];
                        next[y * (extent / 2) + x][k] = (sum + 2) / 4;
                    }
            pixels = std::move(next);
            extent /= 2;
        }
        REQUIRE(c->commitAndWait(&error));
        resources->textures.push_back(t);
        return t.get();
    }
    ALMetalWorldSimpleBatch card(unsigned id, unsigned material, float z, float l, float r, float b, float t, const ALMetalTexture* image,
                                 bool blend, bool multi = false, std::uint8_t vertex_alpha = 255)
    {
        Geometry       g;
        const unsigned rectangles = multi ? 2 : 1;
        for (unsigned rect = 0; rect < rectangles; ++rect)
        {
            const float left = rect ? (.5f * (l + r)) : l, right = multi && !rect ? (.5f * (l + r)) : r;
            const float xy[4][2]{ { left, b }, { right, b }, { right, t }, { left, t } };
            for (unsigned v = 0; v < 4; ++v)
            {
                const auto i      = rect * 4 + v;
                g.positions[i][0] = xy[v][0];
                g.positions[i][1] = xy[v][1];
                g.positions[i][2] = z;
                g.positions[i][3] = std::bit_cast<float>(std::int32_t(rect));
                g.normals[i][2]   = 1.f;
                g.uv[i][0]        = (v == 1 || v == 2);
                g.uv[i][1]        = v >= 2;
                std::fill_n(g.colors[i], 4, std::uint8_t(255));
                g.colors[i][3]   = vertex_alpha;
                g.tangents[i][0] = g.tangents[i][3] = 1.f;
            }
        }
        const std::array<std::uint16_t, 12> indices{ 0, 1, 2, 0, 2, 3, 4, 5, 6, 4, 6, 7 };
        auto                                value = batch(material);
        value.vertices                            = buffer(&g, sizeof(g));
        value.indices                             = buffer(indices.data(), rectangles * 6 * 2);
        value.vertex_count                        = rectangles * 4;
        value.index_count                         = rectangles * 6;
        value.normal_offset                       = offsetof(Geometry, normals);
        value.texcoord_offset                     = offsetof(Geometry, uv);
        value.color_offset                        = offsetof(Geometry, colors);
        value.tangent_offset                      = offsetof(Geometry, tangents);
        value.weight_offset                       = 0;
        value.cloth_offset                        = 0;
        value.texture_count                       = rectangles;
        for (unsigned s = 0; s < rectangles; ++s)
            value.diffuse_textures[s] = image;
        value.temporal_instance_id = id;
        value.temporal_generation  = 1;
        identity(value.texture_matrix);
        value.post_water_alpha        = blend;
        value.pre_water_fullbright    = blend && !material;
        value.pre_water_material      = blend && material == 1;
        value.pre_water_pbr           = blend && material == 2;
        value.pre_water_minimum_alpha = .004f;
        if (material == 1)
        {
            value.material_alpha_mode = 1;
            auto& s                   = value.materialSlots()[0];
            s.alpha_cutoff            = -1.f;
            s.fullbright              = 1.f;
            s.env_intensity           = 0;
            std::fill_n(s.specular_color, 4, 0.f);
        }
        if (material == 2)
        {
            value.pbr_slot_count = rectangles;
            for (unsigned slot = 0; slot < rectangles; ++slot)
            {
                auto& s            = value.pbrSlots()[slot];
                s                  = value.pbrSlots()[0];
                s.alpha_cutoff     = -1.f;
                s.metallic_factor  = 0.f;
                s.roughness_factor = 1.f;
                s.emissive_texture = image;
                for (unsigned c = 0; c < 3; ++c)
                    s.emissive_color[c] = .8f;
                if (slot)
                {
                    s.texture_transform[0][0] = 1.3f;
                    s.texture_transform[0][1] = .75f;
                    s.texture_transform[0][4] = .19f;
                    s.texture_transform[0][5] = -.07f;
                }
            }
        }
        return value;
    }
    void transform(ALMetalWorldSimpleBatch& value, float x, float camera, float yaw = 0.f) const
    {
        identity(value.modelview);
        value.modelview[12] = x - camera;
        const auto p        = projection(reverse_z);
        std::copy(p.begin(), p.end(), value.modelview_projection);
        value.modelview_projection[12] = p[0] * (x - camera);
        if (yaw != 0.f)
        {
            // Actual camera rotation, shared by every draw and camera history.
            // Keep the original zero-yaw fixture path byte-identical.
            const float c = std::cos(yaw), s = std::sin(yaw);
            simd_float4x4 rotation = matrix_identity_float4x4;
            rotation.columns[0] = {c, 0.f, -s, 0.f};
            rotation.columns[2] = {s, 0.f, c, 0.f};
            simd_float4x4 modelview, projection_matrix;
            std::memcpy(&modelview, value.modelview, sizeof(modelview));
            std::memcpy(&projection_matrix, p.data(), sizeof(projection_matrix));
            modelview = simd_mul(rotation, modelview);
            const auto mvp = simd_mul(projection_matrix, modelview);
            std::memcpy(value.modelview, &modelview, sizeof(modelview));
            std::memcpy(value.modelview_projection, &mvp, sizeof(mvp));
        }
    }
    GlassPixels render(GlassSettings settings = {}, bool diagnostic_composition_zero = false)
    {
        ++world_id;
        data->beginFrame(world_id);
        std::unique_ptr<ALMetalRenderTarget> motion_water_inputs;
        if (settings.water_input_depth > 0.f)
        {
            // Fixture-only actual-depth/coverage inputs isolate the unchanged
            // native-water safeguard; this is not a displayed water scene.
            motion_water_inputs = renderer->prepareTemporalWaterInputs(GW, GH, &error);
            REQUIRE(motion_water_inputs);
            std::vector<float> depths(GW * GH, settings.water_input_depth);
            std::vector<std::uint8_t> coverage(GW * GH, 255);
            auto upload = device->makeCommandBuffer("Animated-alpha fixture water safeguard inputs", &error);
            REQUIRE(upload);
            REQUIRE(const_cast<ALMetalTexture*>(motion_water_inputs->colorTexture(0))
                        ->upload(*upload, 0, 0, {}, depths.data(), GW * 4, &error));
            REQUIRE(const_cast<ALMetalTexture*>(motion_water_inputs->colorTexture(1))
                        ->upload(*upload, 0, 0, {}, coverage.data(), GW, &error));
            REQUIRE(upload->commitAndWait(&error));
        }
        auto opaque_draw = wall;
        auto glass       = settings.glare && family == GlassFamily::legacy ? glare_pane : pane;
        auto layer       = second;
        transform(opaque_draw, settings.wall_x, settings.camera_x, settings.camera_yaw);
        transform(glass, settings.pane_x, settings.camera_x, settings.camera_yaw);
        transform(layer, 0, settings.camera_x, settings.camera_yaw);
        glass.texture_matrix[12] = settings.uv_shift;
        glass.temporal_animated_alpha_filtering = settings.animated_alpha_filtering;
        if (settings.zero_alpha)
        {
            const auto* zero = flatColor({ .13f, .4f, .6f, 0 });
            for (unsigned slot = 0; slot < glass.texture_count; ++slot)
                glass.diffuse_textures[slot] = zero;
        }
        if (settings.glare && glass.material_slot_count)
        {
            glass.materialSlots()[0].fullbright    = 0;
            glass.materialSlots()[0].env_intensity = 1.f;
            std::fill_n(glass.materialSlots()[0].specular_color, 4, 1.f);
        }
        std::vector<ALMetalWorldSimpleBatch> forwards;
        if (settings.overlap)
            forwards.push_back(layer);
        forwards.push_back(glass);
        auto g              = scene();
        g.width             = GW;
        g.height            = GH;
        g.hdr               = true;
        g.reverse_z         = reverse_z;
        g.batches           = &opaque_draw;
        g.batch_count       = 1;
        g.material_mip_bias = std::log2(float(GW) / output_width) - 1.f;
        g.source_owner      = resources;
        ALMetalWorldOpaquePostDeferredScene f;
        f.width              = GW;
        f.height             = GH;
        f.hdr                = true;
        f.reverse_z          = reverse_z;
        f.batches            = forwards.data();
        f.batch_count        = forwards.size();
        f.material_mip_bias  = g.material_mip_bias;
        f.alpha_environment  = &environment;
        f.alpha_lighting     = &lighting;
        f.legacy_environment = settings.glare ? bright_cube : neutral_cube;
        f.source_owner       = resources;
        ALMetalTemporalWorldHistory::FrameInput hi;
        hi.world_id           = world_id;
        hi.input_width        = GW;
        hi.input_height       = GH;
        hi.output_width       = output_width;
        hi.output_height      = output_height;
        hi.mode               = resolution_mode;
        hi.reverse_z          = reverse_z;
        hi.jitter_phase_count = jitter_phase_count;
        hi.force_reset        = settings.reset_history;
        const auto p          = projection(reverse_z);
        std::copy(p.begin(), p.end(), hi.camera_mvp);
        hi.camera_mvp[12] = -p[0] * settings.camera_x;
        if (settings.camera_yaw != 0.f)
        {
            auto camera = wall;
            transform(camera, 0.f, settings.camera_x, settings.camera_yaw);
            std::copy_n(camera.modelview_projection, 16, hi.camera_mvp);
        }
        REQUIRE(history.beginFrame(hi, &error));
        REQUIRE(history.stage(g, f, &error));
        const auto  jitter = history.jitterPixels();
        GlassPixels result;
        result.jitter               = jitter;
        result.phase                = history.stats().jitter_phase;
        result.valid_previous       = history.stats().valid_previous_draws;
        g.temporal_jitter_pixels[0] = jitter[0];
        g.temporal_jitter_pixels[1] = jitter[1];
        ALMetalWorldTemporalPostConfig post;
        post.width = post.presentation_width = output_width;
        post.height = post.presentation_height = output_height;
        auto targets                           = renderer->prepareTemporalPostTargets(post, &error);
        REQUIRE(targets);
        REQUIRE(renderer->beginCommandBatch("Glass production color and Temporal input preparation", &error));
        auto gbuffer = renderer->render(g, &error);
        INFO(error);
        REQUIRE(gbuffer);
        REQUIRE(renderer->captureTemporalOpaqueDepth(*gbuffer->depthStencilTexture(), *opaque_depth, &error));
        REQUIRE(renderer->resolveTemporalColor(*gbuffer, *gbuffer, *hdr, &error));
        auto colors = forwards;
        for (auto& draw : colors)
            alMetalApplyTemporalJitter(draw.modelview_projection, jitter[0], jitter[1], GW, GH);
        auto descriptor                      = hdr->descriptor();
        descriptor.colors[0].texture         = hdr->colorTexture(0);
        descriptor.depth_stencil_format      = gbuffer->descriptor().depth_stencil_format;
        descriptor.depth_stencil_shader_read = true;
        descriptor.depth_stencil_texture     = gbuffer->depthStencilTexture();
        auto continuation                    = ALMetalRenderTarget::create(*device, descriptor, &error);
        REQUIRE(continuation);
        auto colored                  = f;
        colored.batches               = colors.data();
        colored.gbuffer               = gbuffer.get();
        colored.composed_lighting     = continuation.get();
        colored.reconstruction_opaque = opaque_color.get();
        auto final                    = renderer->renderOpaquePostDeferred(colored, std::move(continuation), &error);
        INFO(error);
        REQUIRE(final);
        ALMetalWorldTemporalMotionScene m;
        m.width                 = GW;
        m.height                = GH;
        m.reverse_z             = reverse_z;
        m.opaque_scene          = &g;
        m.forward_scene         = &f;
        m.depth                 = gbuffer->depthStencilTexture();
        m.opaque_depth          = opaque_depth->colorTexture(0);
        m.previous_opaque       = history.previousOpaque().data();
        m.previous_opaque_count = history.previousOpaque().size();
        auto previous_forward   = history.previousForward();
        if (settings.invalid_previous && !previous_forward.empty())
            previous_forward.back().valid = false;
        m.previous_forward       = previous_forward.data();
        m.previous_forward_count = previous_forward.size();
        for (unsigned i = 0; i < std::min(forwards.size(), previous_forward.size()); ++i)
        {
            result.identical_previous_forward_mvp +=
                previous_forward[i].valid && std::memcmp(previous_forward[i].modelview_projection, forwards[i].modelview_projection,
                                                        sizeof(forwards[i].modelview_projection)) == 0;
            result.matrix_only_previous_forward += previous_forward[i].valid && previous_forward[i].matrix_only_reactive;
        }
        m.reset                  = history.resetRequired();
        m.animated_alpha_stabilization = settings.animated_alpha_stabilization;
        m.animated_alpha_parallax_history = settings.animated_alpha_parallax_history;
        m.animated_alpha_reactivity = settings.animated_alpha_reactivity;
        m.water_inputs = motion_water_inputs.get();
        m.reject_water = motion_water_inputs != nullptr;
        std::copy(jitter.begin(), jitter.end(), m.jitter_pixels);
        std::copy(history.clipToPrevious().begin(), history.clipToPrevious().end(), m.clip_to_previous_clip);
        simd_float4x4 matrix;
        std::memcpy(&matrix, p.data(), sizeof(matrix));
        const auto inverse = simd_inverse(matrix);
        std::memcpy(m.inverse_projection, &inverse, sizeof(inverse));
        auto motion = renderer->renderTemporalMotion(m, &error);
        INFO(error);
        REQUIRE(motion);
        // Preserve the real policy result before the sole test-only diagnostic.
        REQUIRE(renderer->commitCommandBatch(&error));
        auto diagnostic = device->makeCommandBuffer("Glass fixture preserve original rejection and optional localized diagnostic", &error);
        REQUIRE(diagnostic);
        REQUIRE(rejection_snapshot->copyFrom(*diagnostic, *motion->colorTexture(1), {}, &error));
        const bool stationary = has_previous_settings && settings.camera_x == previous_settings.camera_x &&
                                settings.camera_yaw == previous_settings.camera_yaw &&
                                settings.pane_x == previous_settings.pane_x && settings.wall_x == previous_settings.wall_x &&
                                settings.uv_shift == previous_settings.uv_shift && settings.overlap == previous_settings.overlap &&
                                !settings.invalid_previous && !settings.glare && !settings.zero_alpha;
        if (diagnostic_composition_zero && stationary && !history.resetRequired())
        {
            std::vector<std::uint8_t> zero(48 * 40, 0);
            REQUIRE(const_cast<ALMetalTexture*>(motion->colorTexture(1))
                        ->upload(*diagnostic, 0, 0, { 20, 12, 48, 40 }, zero.data(), 48, &error));
        }
        REQUIRE(diagnostic->commitAndWait(&error)); // Fixture-only observation boundary, never a production wait.
        REQUIRE(renderer->beginMainFrameBatch(world_id, "Glass native reconstruction and final presentation", &error));
        ALMetalAuroraReconstructor::Ticket at = 0;
        ALMetalTemporalScaler::Ticket      mt = 0;
        if (use_metalfx)
        {
            ALMetalTemporalScalerFrame frame;
            frame.jitter_x = jitter[0];
            frame.jitter_y = jitter[1];
            frame.depth_reversed = reverse_z;
            frame.reset    = history.resetRequired();
            REQUIRE(renderer->encodeTemporalUpscale(*metalfx, { GW, GH, output_width, output_height }, *final->colorTexture(0), *motion, *reconstructed, frame,
                                                    mt, &error));
            REQUIRE(renderer->resolveTemporalColor(*final, *reconstructed, *resolved, &error, jitter.data()));
        }
        else
        {
            ALMetalAuroraFrame frame;
            alMetalAuroraSetViewerCamera(frame, p.data(), history.clipToPrevious().data());
            frame.jitter_x           = jitter[0];
            frame.jitter_y           = jitter[1];
            frame.jitter_phase_count = jitter_phase_count;
            frame.reset              = history.resetRequired();
            REQUIRE(renderer->encodeAuroraUpscale(*aurora, { GW, GH, output_width, output_height }, *final->colorTexture(0), *opaque_color->colorTexture(0),
                                                  *motion, *resolved, frame, at, &error));
        }
        ALMetalWorldDisplayPostScene display;
        display.source = resolved.get();
        display.hdr    = true;
        auto displayed = renderer->renderDisplayPost(display, &error, std::move(targets->display));
        REQUIRE(displayed);
        ALMetalWorldPresentationScene presentation;
        presentation.source        = displayed.get();
        presentation.output_width  = output_width;
        presentation.output_height = output_height;
        auto presented             = renderer->renderPresentationPost(presentation, &error, std::move(targets->presentation));
        REQUIRE(presented);
        const auto completed = renderer->commandBatchCompletion();
        REQUIRE(completed);
        REQUIRE(renderer->observeCommandBatchSettlement(
            [&](bool submitted)
            {
                if (submitted)
                {
                    if (use_metalfx)
                        REQUIRE(metalfx->submitted(mt, &error));
                    else
                        REQUIRE(aurora->submitted(at, &error));
                    REQUIRE(history.commit(world_id, &error));
                }
                else
                {
                    if (use_metalfx)
                        metalfx->abandon(mt);
                    else
                        aurora->abandon(at);
                    history.abandon();
                }
            },
            &error));
        REQUIRE(renderer->commitCommandBatch(&error));
        REQUIRE(completed->waitUntilCompleted(&error));
        INFO(error);
        result.color  = glassColors(*final->colorTexture(0), *device, error);
        result.opaque = glassColors(*opaque_color->colorTexture(0), *device, error);
        result.output = glassColors(*resolved->colorTexture(0), *device, error);
        result.actual_rejection.resize(GW * GH);
        result.used_rejection.resize(GW * GH);
        result.depth.resize(GW * GH);
        result.motion.resize(GW * GH);
        REQUIRE(rejection_snapshot->readback(*device, 0, 0, {}, result.actual_rejection.data(), GW, &error));
        REQUIRE(motion->colorTexture(1)->readback(*device, 0, 0, {}, result.used_rejection.data(), GW, &error));
        REQUIRE(motion->colorTexture(2)->readback(*device, 0, 0, {}, result.depth.data(), GW * 4, &error));
        REQUIRE(motion->colorTexture(0)->readback(*device, 0, 0, {}, result.motion.data(), GW * 4, &error));
        if (!use_metalfx)
        {
            result.generated_reactivity.resize(GW * GH);
            REQUIRE(aurora->generatedReactive()->readback(*device, 0, 0, {}, result.generated_reactivity.data(), GW, &error));
        }
        previous_settings     = settings;
        has_previous_settings = true;
        return result;
    }
};
double glassVariation(const std::vector<GColor>& a, const std::vector<GColor>& b, bool covered)
{
    double   sum   = 0;
    unsigned count = 0;
    for (unsigned y = 18; y < 78; ++y)
        for (unsigned x = covered ? 36 : 150; x < (covered ? 94 : 186); ++x)
            for (unsigned c = 0; c < 3; ++c)
            {
                sum += std::abs(a[y * GOW + x][c] - b[y * GOW + x][c]);
                ++count;
            }
    return sum / count;
}
double glassInputDifference(const std::vector<GColor>& a, const std::vector<GColor>& b)
{
    REQUIRE(a.size() == GW * GH);
    REQUIRE(b.size() == a.size());
    double difference = 0;
    for (std::size_t i = 0; i < a.size(); ++i)
        for (unsigned c = 0; c < 3; ++c)
            difference += std::abs(a[i][c] - b[i][c]);
    return difference / (a.size() * 3);
}
double glassEdgeEnergy(const std::vector<GColor>& a, bool covered)
{
    double   sum   = 0;
    unsigned count = 0;
    for (unsigned y = 18; y < 78; ++y)
        for (unsigned x = covered ? 36 : 150; x < (covered ? 94 : 186); ++x)
            for (unsigned c = 0; c < 3; ++c)
            {
                sum += std::abs(a[y * GOW + x][c] - a[y * GOW + x + 1][c]);
                ++count;
            }
    return sum / count;
}
double glassMaskMean(const std::vector<std::uint8_t>& mask, bool covered)
{
    double   sum   = 0;
    unsigned count = 0;
    for (unsigned y = 12; y < 52; ++y)
        for (unsigned x = covered ? 24 : 102; x < (covered ? 62 : 122); ++x)
        {
            sum += mask[y * GW + x] / 255.;
            ++count;
        }
    return sum / count;
}
struct GlassSequence
{
    std::vector<GlassPixels> frames;
    double                   variation = 0, uncovered_variation = 0, detail = 0, rejection = 0, generated_reactivity = 0;
};
GlassSequence glassSequence(GlassFamily family, bool diagnostic = false, bool metalfx = false)
{
    GlassFixture  fixture(family, metalfx);
    GlassSequence out;
    const auto    total = GWarm + GStable + 18 + 36;
    out.frames.reserve(total);
    for (unsigned frame = 0; frame < total; ++frame)
    {
        GlassSettings settings;
        if (frame >= GWarm + GStable)
        {
            const auto moving = std::min(frame - (GWarm + GStable) + 1, 18u);
            settings.camera_x = .0125f * moving;
        }
        auto pixels = fixture.render(settings, diagnostic);
        if (frame == 0)
        {
            double foreground_contribution = 0, background_detail = 0;
            for (unsigned y = 12; y < 52; ++y)
                for (unsigned x = 24; x < 62; ++x)
                    for (unsigned c = 0; c < 3; ++c)
                        foreground_contribution += std::abs(pixels.color[y * GW + x][c] - pixels.opaque[y * GW + x][c]);
            for (unsigned y = 12; y < 52; ++y)
                for (unsigned x = 102; x < 121; ++x)
                    for (unsigned c = 0; c < 3; ++c)
                        background_detail += std::abs(pixels.opaque[y * GW + x][c] - pixels.opaque[y * GW + x + 1][c]);
            INFO("Actual input foreground contribution=" << foreground_contribution
                                                         << " uncovered background detail=" << background_detail);
            REQUIRE(foreground_contribution > 1.f);
            REQUIRE(background_detail > 1.f); // A culled/flat fixture must never qualify a history policy.
        }
        if (frame >= GWarm && frame < GWarm + GStable)
        {
            REQUIRE(pixels.valid_previous == 2);
            out.variation += glassVariation(pixels.output, out.frames.back().output, true) / GStable;
            out.uncovered_variation += glassVariation(pixels.output, out.frames.back().output, false) / GStable;
            out.detail += glassEdgeEnergy(pixels.output, true) / GStable;
            out.rejection += glassMaskMean(pixels.actual_rejection, true) / GStable;
            if (!metalfx)
                out.generated_reactivity += glassMaskMean(pixels.generated_reactivity, true) / GStable;
        }
        if (!fixture.output_dir.empty())
        {
            auto directory = fixture.output_dir / (std::string(familyName(family)) + (metalfx      ? "-metalfx"
                                                                                      : diagnostic ? "-diagnostic"
                                                                                                   : "-production"));
            std::filesystem::create_directories(directory);
            std::ostringstream name;
            name << "world-" << std::setw(3) << std::setfill('0') << frame;
            glassRaw(directory / (name.str() + "-output.rgba32f"), pixels.output);
            if (frame >= GWarm && frame < GWarm + GPhases)
            {
                glassRaw(directory / (name.str() + "-color.rgba32f"), pixels.color);
                glassRaw(directory / (name.str() + "-opaque.rgba32f"), pixels.opaque);
                glassRaw(directory / (name.str() + "-rejection.r8"), pixels.actual_rejection);
                glassRaw(directory / (name.str() + "-generated.r8"), pixels.generated_reactivity);
                glassRaw(directory / (name.str() + "-depth.r32f"), pixels.depth);
                glassRaw(directory / (name.str() + "-motion.rg16f"), pixels.motion);
            }
        }
        out.frames.push_back(std::move(pixels));
    }
    if (!fixture.output_dir.empty())
    {
        const auto    name = std::string(familyName(family)) + (metalfx ? "-metalfx" : diagnostic ? "-diagnostic" : "-production");
        std::ofstream f(fixture.output_dir / (name + "-metrics.json"));
        f << std::setprecision(17) << "{\"family\":\"" << familyName(family) << "\",\"diagnostic\":" << (diagnostic ? "true" : "false")
          << ",\"metalfx\":" << (metalfx ? "true" : "false") << ",\"warm\":" << GWarm << ",\"stationary\":" << GStable
          << ",\"moving\":18,\"stopped\":36,\"phase_count\":18,\"variation\":" << out.variation
          << ",\"uncovered_variation\":" << out.uncovered_variation << ",\"detail\":" << out.detail << ",\"rejection\":" << out.rejection
          << ",\"generated_reactivity\":" << out.generated_reactivity << "}\n";
        REQUIRE(f.good());
    }
    return out;
}
void glassOverlapContract(const GlassPixels& actual, const GlassPixels& without, bool unsafe)
{
    CHECK(actual.phase == without.phase);
    CHECK(actual.jitter == without.jitter);
    unsigned contributing = 0, uncovered = 0, wrong_contributing = 0, wrong_uncovered = 0, wrong_depth = 0;
    unsigned             rejected = 0, nonzero_motion = 0;
    std::array<float, 2> lo{ 1.e30f, 1.e30f }, hi{ -1.e30f, -1.e30f };
    for (unsigned y = 12; y < 52; ++y)
        for (unsigned x = 24; x < 62; ++x)
        {
            const auto i          = y * GW + x;
            float      difference = 0;
            for (unsigned c = 0; c < 3; ++c)
                difference += std::abs(actual.color[i][c] - without.color[i][c]);
            if (difference > 1.e-5f)
            {
                ++contributing;
                wrong_contributing += actual.actual_rejection[i] != (unsafe ? 255 : 0);
                rejected += actual.actual_rejection[i] == 255;
                nonzero_motion += actual.motion[i][0] != 0 || actual.motion[i][1] != 0;
                for (unsigned c = 0; c < 2; ++c)
                {
                    lo[c] = std::min(lo[c], float(actual.motion[i][c]));
                    hi[c] = std::max(hi[c], float(actual.motion[i][c]));
                }
            }
            else
            {
                ++uncovered;
                wrong_uncovered += actual.actual_rejection[i] != without.actual_rejection[i];
            }
            wrong_depth += std::abs(actual.depth[i] - without.depth[i]) > 1.e-6f;
        }
    INFO("unsafe=" << unsafe << " Actually contributing overlap pixels=" << contributing << " unchanged pixels=" << uncovered
                    << " rejected=" << rejected << " nonzero_motion=" << nonzero_motion << " motion_lo=" << lo[0] << ',' << lo[1]
                    << " motion_hi=" << hi[0] << ',' << hi[1]);
    REQUIRE(contributing > 100);
    REQUIRE(uncovered > 100);
    CHECK(wrong_contributing == 0);
    CHECK(wrong_uncovered == 0);
    CHECK(wrong_depth == 0);
}

struct GlassBackgroundFixture : Fixture
{
    struct Result
    {
        std::vector<std::array<__fp16, 2>> motion;
        std::vector<std::uint8_t>          rejection;
        std::vector<float>                 depth;
        unsigned                           valid_previous = 0;
        bool                               reset = true;
    };
    ALMetalTemporalWorldHistory history;
    ALMetalWorldSimpleBatch     surface;
    ALMetalWorldModernSkyScene  sky;
    std::unique_ptr<ALMetalRenderTarget> opaque_depth;
    unsigned                   width, height;
    bool                       glass;
    std::uint64_t              world = 0;

    GlassBackgroundFixture(unsigned w, unsigned h, bool partial_glass) : width(w), height(h), glass(partial_glass)
    {
        opaque_depth = renderer->prepareTemporalOpaqueDepth(width, height, &error);
        REQUIRE(opaque_depth);
        const auto projection = GlassFixture::projection();
        simd_float4x4 p;
        std::memcpy(&p, projection.data(), sizeof(p));
        const auto inverse = simd_inverse(p);
        sky.width          = width;
        sky.height         = height;
        auto& c            = sky.constants;
        std::memcpy(c.inverse_projection, &inverse, sizeof(inverse));
        for (unsigned axis = 0; axis < 3; ++axis)
            c.eye_to_sky[axis][axis] = c.hdri_rotation[axis][axis] = 1.f;
        c.config[1] = c.config[2] = 1;
        c.dome.camera_local[3]    = 15000.f;
        c.dome.light_density[1]   = 1.f;
        c.dome.light_density[3]   = .001f;
        c.dome.glow[0]            = 1.f;
        c.dome.glow[2]            = -1.f;
        c.dome.glow[3]            = 1000.f;
        surface                  = batch(0);
        Geometry authored        = geometry;
        const float positions[3][3]{ { -1.6f, -.8f, -2.f }, { 1.6f, -.8f, -2.f }, { 0.f, .8f, -2.f } };
        for (unsigned vertex = 0; vertex < 3; ++vertex)
            std::copy_n(positions[vertex], 3, authored.positions[vertex]);
        surface.vertices = buffer(&authored, sizeof(authored));
        const std::uint8_t rgba[4]{ 90, 150, 190, 128 };
        surface.diffuse_textures[0] = texture(ALMetalPixelFormat::rgba8_unorm, 1, rgba, 4);
        surface.temporal_instance_id = 911;
        surface.temporal_generation = 1;
        surface.pre_water_fullbright = surface.post_water_alpha = true;
        surface.pre_water_minimum_alpha = .004f;
    }

    Result render(float yaw = .031f, bool dynamic_sky = false)
    {
        data->beginFrame(++world);
        const auto projection = GlassFixture::projection();
        std::array<float, 16> view{}, mvp{};
        identity(view.data());
        view[0] = view[10] = std::cos(yaw);
        view[8] = std::sin(yaw);
        view[2] = -std::sin(yaw);
        view[12] = -.1f;
        view[13] = .13f;
        for (unsigned column = 0; column < 4; ++column)
            for (unsigned row = 0; row < 4; ++row)
                for (unsigned k = 0; k < 4; ++k)
                    mvp[column * 4 + row] += projection[k * 4 + row] * view[column * 4 + k];
        auto draw = surface;
        std::copy(mvp.begin(), mvp.end(), draw.modelview_projection);
        std::copy(view.begin(), view.end(), draw.modelview);
        auto g        = scene();
        g.width       = width;
        g.height      = height;
        g.reverse_z   = true;
        g.batches     = nullptr;
        g.batch_count = 0;
        ALMetalWorldOpaquePostDeferredScene forward;
        forward.width       = width;
        forward.height      = height;
        forward.reverse_z   = true;
        forward.batches     = glass ? &draw : nullptr;
        forward.batch_count = glass ? 1 : 0;
        ALMetalTemporalWorldHistory::FrameInput input;
        input.world_id = world;
        input.input_width = width;
        input.input_height = height;
        input.output_width = GOW;
        input.output_height = GOH;
        input.mode = 8;
        input.reverse_z = true;
        input.jitter_phase_count = GPhases;
        std::copy(mvp.begin(), mvp.end(), input.camera_mvp);
        REQUIRE(history.beginFrame(input, &error));
        REQUIRE(history.stage(g, forward, &error));
        REQUIRE(renderer->beginCommandBatch("Stationary sky fixture color-depth and motion inputs", &error));
        auto gbuffer = renderer->render(g, &error);
        INFO(error);
        REQUIRE(gbuffer);
        REQUIRE(renderer->captureTemporalOpaqueDepth(*gbuffer->depthStencilTexture(), *opaque_depth, &error));
        ALMetalWorldTemporalMotionScene motion;
        motion.width = width;
        motion.height = height;
        motion.reverse_z = true;
        motion.opaque_scene = &g;
        motion.forward_scene = glass ? &forward : nullptr;
        motion.depth = gbuffer->depthStencilTexture();
        motion.opaque_depth = opaque_depth->colorTexture(0);
        motion.modern_sky = &sky;
        motion.reject_sky_history = dynamic_sky;
        motion.reset = history.resetRequired();
        const auto previous = history.previousForward();
        motion.previous_forward = previous.data();
        motion.previous_forward_count = previous.size();
        const auto jitter = history.jitterPixels();
        std::copy(jitter.begin(), jitter.end(), motion.jitter_pixels);
        std::copy(history.clipToPrevious().begin(), history.clipToPrevious().end(), motion.clip_to_previous_clip);
        std::copy(sky.constants.inverse_projection, sky.constants.inverse_projection + 16, motion.inverse_projection);
        auto rendered = renderer->renderTemporalMotion(motion, &error);
        INFO(error);
        REQUIRE(rendered);
        const auto completion = renderer->commandBatchCompletion();
        REQUIRE(completion);
        REQUIRE(renderer->commitCommandBatch(&error));
        REQUIRE(completion->waitUntilCompleted(&error)); // Fixture-only observation boundary.
        Result out;
        out.motion.resize(width * height);
        out.rejection.resize(width * height);
        out.depth.resize(width * height);
        out.valid_previous = history.stats().valid_previous_draws;
        out.reset = motion.reset;
        REQUIRE(rendered->colorTexture(0)->readback(*device, 0, 0, {}, out.motion.data(), width * 4, &error));
        REQUIRE(rendered->colorTexture(1)->readback(*device, 0, 0, {}, out.rejection.data(), width, &error));
        REQUIRE(rendered->colorTexture(2)->readback(*device, 0, 0, {}, out.depth.data(), width * 4, &error));
        REQUIRE(history.commit(world, &error));
        return out;
    }
};
} // namespace

namespace
{
void animatedFlatPane(GlassFixture& fixture, float alpha)
{
    const auto* image = fixture.flatColor({.13f, .4f, .6f, alpha});
    for (unsigned slot = 0; slot < fixture.pane.texture_count; ++slot)
        fixture.pane.diffuse_textures[slot] = image;
}

void sameAnimatedInputs(const GlassPixels& reference, const GlassPixels& experiment)
{
    REQUIRE(reference.color.size() == experiment.color.size());
    REQUIRE(reference.motion.size() == experiment.motion.size());
    REQUIRE(reference.depth.size() == experiment.depth.size());
    CHECK(reference.phase == experiment.phase);
    CHECK(reference.jitter == experiment.jitter);
    CHECK(std::memcmp(reference.color.data(), experiment.color.data(), reference.color.size() * sizeof(GColor)) == 0);
    CHECK(std::memcmp(reference.motion.data(), experiment.motion.data(),
                      reference.motion.size() * sizeof(reference.motion[0])) == 0);
    CHECK(std::memcmp(reference.depth.data(), experiment.depth.data(), reference.depth.size() * sizeof(float)) == 0);
}

void animatedInteriorMask(const GlassPixels& pixels, int expected)
{
    // Both material slots and all jitter phases remain inside this pane inset.
    // Depth proves that a culled/missing pane cannot satisfy the mask assertion.
    unsigned contributors = 0;
    for (unsigned y = 16; y < 48; ++y)
        for (unsigned x = 26; x < 60; ++x)
        {
            const auto i = y * GW + x;
            REQUIRE(pixels.depth[i] > .04f);
            CHECK(std::abs(int(pixels.actual_rejection[i]) - expected) <= 1);
            ++contributors;
        }
    REQUIRE(contributors > 100);
}
} // namespace

TEST_CASE("Qualified animated PBR history covers all MetalFX Temporal modes and depth conventions",
          "[metal][temporal-glass][animated-alpha][animated-alpha-production]")
{
    for (unsigned mode : {5u, 6u, 7u})
        for (bool reverse : {false, true})
            for (auto family : {GlassFamily::pbr_single, GlassFamily::pbr_multi})
            {
                CAPTURE(mode, reverse, familyName(family));
                GlassFixture strict(family, true, .75f, mode, reverse),
                             production(family, true, .75f, mode, reverse),
                             background(family, true, 0.f, mode, reverse);
                for (auto* fixture : {&strict, &production, &background})
                {
                    // Exercise the same dimension-derived history phases as
                    // production, keeping older fixtures' explicit18 default.
                    fixture->jitter_phase_count = 0;
                    animatedFlatPane(*fixture, fixture == &background ? 0.f : .75f);
                }
                GlassSettings reference;
                reference.animated_alpha_filtering = reference.animated_alpha_stabilization = true;
                reference.animated_alpha_reactivity = 0.f;
                auto promoted = reference;
                promoted.animated_alpha_parallax_history = true;
                strict.render(reference);
                production.render(promoted);
                background.render(promoted);
                CHECK(production.history.jitterPhaseCount() ==
                      ALMetalTemporalWorldHistory::recommendedJitterPhaseCount(
                          GW, GH, production.output_width, production.output_height));
                const auto p = GlassFixture::projection(reverse);
                const float pane_clip_depth = (-2.f * p[10] + p[14]) / 2.f;
                const float pane_depth = reverse ? pane_clip_depth : pane_clip_depth * .5f + .5f;
                for (unsigned phase = 0; phase != 2; ++phase)
                {
                    CAPTURE(phase);
                    // Phase0 changes the atlas tile; phase1 holds that tile
                    // while real camera translation keeps layer parallax.
                    reference.camera_x = promoted.camera_x = .01f * float(phase + 1);
                    reference.uv_shift = promoted.uv_shift = .125f;
                    const auto before = strict.render(reference), after = production.render(promoted),
                               under = background.render(promoted);
                    REQUIRE(after.valid_previous == 2);
                    REQUIRE(after.matrix_only_previous_forward == (phase == 0 ? 1 : 0));
                    sameAnimatedInputs(before, after);
                    unsigned different = 0;
                    for (unsigned y = 16; y < 48; ++y)
                        for (unsigned x = 26; x < 60; ++x)
                        {
                            const auto i = y * GW + x;
                            // Real pane depth distinguishes coverage from a
                            // missing/culled pane in either depth convention.
                            REQUIRE(std::abs(after.depth[i] - pane_depth) < .000001f);
                            REQUIRE(under.actual_rejection[i] == 0);
                            different += after.motion[i][0] != under.motion[i][0] ||
                                         after.motion[i][1] != under.motion[i][1];
                            CHECK(before.actual_rejection[i] == 255);
                            CHECK(after.actual_rejection[i] == 0);
                        }
                    REQUIRE(different > 100);
                    REQUIRE(after.output.size() == std::size_t(production.output_width) * production.output_height);
                    CHECK(std::all_of(after.output.begin(), after.output.end(), [](const GColor& pixel)
                        { return std::all_of(pixel.begin(), pixel.end(), [](float value) { return std::isfinite(value); }); }));
                    for (unsigned y = 16; y < 48; ++y)
                        for (unsigned x = 104; x < 120; ++x)
                        {
                            const auto i = y * GW + x;
                            CHECK(after.actual_rejection[i] == before.actual_rejection[i]);
                            CHECK(after.actual_rejection[i] == 0);
                        }
                }

                // The accepted parallax route cannot override a real reset or
                // missing predecessor. Existing full hard-guard cases remain.
                promoted.reset_history = true;
                promoted.uv_shift = .25f;
                const auto reset = production.render(promoted);
                promoted.reset_history = false;
                promoted.invalid_previous = true;
                const auto invalid = production.render(promoted);
                for (unsigned y = 16; y < 48; ++y)
                    for (unsigned x = 26; x < 60; ++x)
                    {
                        const auto i = y * GW + x;
                        CHECK(reset.actual_rejection[i] == 255);
                        CHECK(invalid.actual_rejection[i] == 255);
                    }

                // Retain a strict control with real half-subnormal motion.
                // No epsilon or flushing-to-zero may turn distinct layer
                // reprojections into permission to reuse their history.
                GlassFixture half_guard(family, true, .75f, mode, reverse);
                half_guard.jitter_phase_count = 0;
                animatedFlatPane(half_guard, .75f);
                GlassSettings tiny = reference;
                tiny.camera_x = tiny.uv_shift = 0.f;
                half_guard.render(tiny);
                tiny.camera_x = .000001f;
                tiny.uv_shift = .125f;
                const auto half = half_guard.render(tiny);
                unsigned subnormal = 0;
                for (unsigned y = 16; y < 48; ++y)
                    for (unsigned x = 26; x < 60; ++x)
                    {
                        const auto i = y * GW + x;
                        REQUIRE(std::abs(half.depth[i] - pane_depth) < .000001f);
                        CHECK(half.actual_rejection[i] == 255);
                        const float motion = std::abs(float(half.motion[i][0]));
                        subnormal += motion > 0.f && motion < std::ldexp(1.f, -14);
                    }
                REQUIRE(subnormal > 100);
            }
}

TEST_CASE("Animated PBR opacity stabilization is opt-in and changes only the qualified rejection at fixed sampling",
          "[metal][temporal-glass][animated-alpha]")
{
    for (auto family : {GlassFamily::pbr_single, GlassFamily::pbr_multi})
        for (float scale : {0.f, .5f, .9f})
        {
            CAPTURE(familyName(family), scale);
            GlassFixture reference(family, true), experiment(family, true);
            constexpr float opacity = .75f;
            animatedFlatPane(reference, opacity);
            animatedFlatPane(experiment, opacity);
            GlassSettings off;
            // Hold C fixed on both sides: this case isolates the mask change.
            off.animated_alpha_filtering = true;
            off.animated_alpha_reactivity = scale;
            auto on = off;
            on.animated_alpha_stabilization = true;
            reference.render(off);
            experiment.render(on);
            off.uv_shift = on.uv_shift = .125f;
            const auto before = reference.render(off), after = experiment.render(on);
            REQUIRE(before.valid_previous == 2);
            REQUIRE(after.valid_previous == 2);
            sameAnimatedInputs(before, after);
            animatedInteriorMask(before, 255);
            animatedInteriorMask(after, int(std::lround(255.f * opacity * scale)));
            for (unsigned y = 16; y < 48; ++y)
                for (unsigned x = 104; x < 120; ++x)
                {
                    const auto i = y * GW + x;
                    CHECK(after.actual_rejection[i] == before.actual_rejection[i]);
                    CHECK(after.actual_rejection[i] == 0);
                }
        }
}

TEST_CASE("Animated PBR stabilization preserves zero contribution full replacement and held-phase behavior",
          "[metal][temporal-glass][animated-alpha]")
{
    for (bool parallax_history : {false, true})
    for (unsigned control = 0; control != 3; ++control)
    {
        CAPTURE(control, parallax_history);
        GlassFixture reference(GlassFamily::pbr_single, true), experiment(GlassFamily::pbr_single, true);
        animatedFlatPane(reference, control == 0 ? 0.f : control == 1 ? 1.f : .75f);
        animatedFlatPane(experiment, control == 0 ? 0.f : control == 1 ? 1.f : .75f);
        GlassSettings off;
        off.animated_alpha_filtering = true;
        auto on = off;
        on.animated_alpha_stabilization = true;
        on.animated_alpha_parallax_history = parallax_history;
        reference.render(off);
        experiment.render(on);
        if (control != 2) off.uv_shift = on.uv_shift = .125f;
        const auto before = reference.render(off), after = experiment.render(on);
        sameAnimatedInputs(before, after);
        CHECK(before.actual_rejection == after.actual_rejection);
        if (control == 1) animatedInteriorMask(after, 255);
        if (control == 2) animatedInteriorMask(after, 0);
    }
}

TEST_CASE("Animated PBR stabilization follows real shared camera rotation and rejects represented motion disagreement",
          "[metal][temporal-glass][animated-alpha][animated-alpha-rotation]")
{
    for (auto family : {GlassFamily::pbr_single, GlassFamily::pbr_multi})
        for (float scale : {0.f, .9f})
        {
            CAPTURE(familyName(family), scale);
            GlassFixture reference(family, true), experiment(family, true), background(family, true);
            constexpr float opacity = .75f;
            animatedFlatPane(reference, opacity);
            animatedFlatPane(experiment, opacity);
            // A real zero-contribution layer exposes the composed background
            // vector and rejection without fabricating a desired motion input.
            animatedFlatPane(background, 0.f);
            GlassSettings off;
            off.animated_alpha_filtering = true;
            off.animated_alpha_reactivity = scale;
            auto on = off;
            on.animated_alpha_stabilization = true;
            reference.render(off);
            experiment.render(on);
            background.render(on);
            for (float yaw : {.01f, -.015f})
            {
                off.camera_yaw = on.camera_yaw = yaw;
                off.uv_shift += .125f;
                on.uv_shift = off.uv_shift;
                const auto before = reference.render(off), after = experiment.render(on), under = background.render(on);
                REQUIRE(after.valid_previous == 2);
                REQUIRE(after.identical_previous_forward_mvp == 0);
                REQUIRE(after.matrix_only_previous_forward == 1);
                sameAnimatedInputs(before, after);
                unsigned moving = 0, shared = 0;
                for (unsigned y = 16; y < 48; ++y)
                    for (unsigned x = 26; x < 60; ++x)
                    {
                        const auto i = y * GW + x;
                        REQUIRE(after.depth[i] > .04f);
                        CHECK(before.actual_rejection[i] == 255);
                        moving += after.motion[i][0] != 0 || after.motion[i][1] != 0;
                        // Match shader numeric equality, including +0 == -0.
                        const bool agrees = after.motion[i][0] == under.motion[i][0] &&
                                             after.motion[i][1] == under.motion[i][1] && under.actual_rejection[i] == 0;
                        shared += agrees;
                        const int expected = agrees ? int(std::lround(255.f * opacity * scale)) : 255;
                        if (std::abs(int(after.actual_rejection[i]) - expected) > 1)
                        {
                            CAPTURE(yaw, x, y, agrees, expected, int(after.actual_rejection[i]),
                                    float(after.motion[i][0]), float(after.motion[i][1]),
                                    float(under.motion[i][0]), float(under.motion[i][1]), int(under.actual_rejection[i]));
                            REQUIRE(std::abs(int(after.actual_rejection[i]) - expected) <= 1);
                        }
                        CHECK(std::abs(int(after.actual_rejection[i]) - expected) <= 1);
                    }
                REQUIRE(moving > 100);
                REQUIRE(shared > 100); // Real nonzero camera motion reaches the experiment.
                for (unsigned y = 16; y < 48; ++y)
                    for (unsigned x = 104; x < 120; ++x)
                    {
                        const auto i = y * GW + x;
                        CHECK(after.actual_rejection[i] == before.actual_rejection[i]);
                    }
            }
            // A stopped camera returns to the exact-zero agreement path while
            // authored texture animation continues. No reset/history shortcut.
            off.uv_shift += .125f;
            on.uv_shift = off.uv_shift;
            const auto before = reference.render(off), after = experiment.render(on);
            REQUIRE(after.identical_previous_forward_mvp == 1);
            sameAnimatedInputs(before, after);
            animatedInteriorMask(after, int(std::lround(255.f * opacity * scale)));
        }
}

TEST_CASE("Animated PBR opacity stabilization cannot override parallax invalid reset material or native-water history",
          "[metal][temporal-glass][animated-alpha][animated-alpha-hard-gates]")
{
    for (unsigned guard = 0; guard != 11; ++guard)
    {
        CAPTURE(guard);
        GlassFixture fixture(GlassFamily::pbr_single, true);
        animatedFlatPane(fixture, .75f);
        GlassSettings settings;
        settings.animated_alpha_filtering = settings.animated_alpha_stabilization = true;
        fixture.render(settings);
        settings.uv_shift = .125f;
        switch (guard)
        {
            case 0: settings.camera_x = .0001f; break;
            case 1: settings.pane_x = .0001f; break;
            case 2: settings.wall_x = .0001f; break;
            case 3: settings.invalid_previous = true; break;
            case 4: settings.reset_history = true; break;
            case 5: ++fixture.pane.temporal_material_revision; break;
            case 6: settings.animated_alpha_filtering = false; break;
            case 7: settings.water_input_depth = .075f; break; // Actual water is in front of the pane.
            case 8: settings.water_input_depth = .04f; break; // Behind pane: underlying hard rejection must propagate.
            case 9: fixture.pane.pbrSlots()[0].texture_transform[0][4] += .125f; break;
            case 10: settings.camera_x = .000001f; break; // Distinct half-subnormal motion must not collapse to zero.
        }
        const auto pixels = fixture.render(settings);
        // Front water can own the depth instead of the pane; both must reject.
        if (guard == 7)
        {
            for (unsigned y = 16; y < 48; ++y)
                for (unsigned x = 26; x < 60; ++x)
                    CHECK(pixels.actual_rejection[y * GW + x] == 255);
        }
        else animatedInteriorMask(pixels, 255);
    }
}

TEST_CASE("Animated alpha parallax history is a separate trade for changed and held atlas phases",
          "[metal][temporal-glass][animated-alpha][animated-alpha-parallax]")
{
    for (auto family : {GlassFamily::pbr_single, GlassFamily::pbr_multi})
        for (float scale : {0.f, .9f})
            for (unsigned movement = 0; movement != 3; ++movement)
            {
                CAPTURE(familyName(family), scale, movement);
                GlassFixture strict(family, true), relaxed(family, true), background(family, true);
                constexpr float opacity = .75f;
                animatedFlatPane(strict, opacity);
                animatedFlatPane(relaxed, opacity);
                animatedFlatPane(background, 0.f);
                GlassSettings reference;
                reference.animated_alpha_filtering = reference.animated_alpha_stabilization = true;
                reference.animated_alpha_reactivity = scale;
                auto experiment = reference;
                experiment.animated_alpha_parallax_history = true;
                strict.render(reference);
                relaxed.render(experiment);
                background.render(experiment);
                for (unsigned phase = 0; phase != 2; ++phase)
                {
                    CAPTURE(phase);
                    // A real translation creates different layer/background
                    // screen motion. Also document the trade's consequence for
                    // independently moving panes and moving backgrounds.
                    const float x = .01f * float(phase + 1);
                    if (movement == 0) reference.camera_x = experiment.camera_x = x;
                    if (movement == 1) reference.pane_x = experiment.pane_x = x;
                    if (movement == 2) reference.wall_x = experiment.wall_x = x;
                    reference.uv_shift = experiment.uv_shift = .125f; // Phase1 holds UV while moving.
                    const auto before = strict.render(reference), after = relaxed.render(experiment),
                               under = background.render(experiment);
                    REQUIRE(after.valid_previous == 2);
                    REQUIRE(after.matrix_only_previous_forward == (phase == 0 ? 1 : 0));
                    sameAnimatedInputs(before, after);
                    unsigned different = 0;
                    for (unsigned y = 16; y < 48; ++y)
                        for (unsigned x = 26; x < 60; ++x)
                        {
                            const auto i = y * GW + x;
                            REQUIRE(after.depth[i] > .04f);
                            REQUIRE(under.actual_rejection[i] == 0);
                            different += after.motion[i][0] != under.motion[i][0] ||
                                         after.motion[i][1] != under.motion[i][1];
                            CHECK(before.actual_rejection[i] == 255);
                            const int expected = phase == 0 ? int(std::lround(255.f * opacity * scale)) : 0;
                            CHECK(std::abs(int(after.actual_rejection[i]) - expected) <= 1);
                        }
                    REQUIRE(different > 100); // Cannot pass by accidentally using shared/zero motion.
                    for (unsigned y = 16; y < 48; ++y)
                        for (unsigned x = 104; x < 120; ++x)
                        {
                            const auto i = y * GW + x;
                            CHECK(after.actual_rejection[i] == before.actual_rejection[i]);
                        }
                }
            }
}

TEST_CASE("Animated alpha parallax history covers moving held content without a reactive penalty",
          "[metal][temporal-glass][animated-alpha][animated-alpha-parallax]")
{
    GlassFixture strict(GlassFamily::pbr_single, true), relaxed(GlassFamily::pbr_single, true);
    animatedFlatPane(strict, .75f);
    animatedFlatPane(relaxed, .75f);
    GlassSettings reference;
    reference.animated_alpha_filtering = reference.animated_alpha_stabilization = true;
    reference.animated_alpha_reactivity = .9f;
    auto experiment = reference;
    experiment.animated_alpha_parallax_history = true;
    strict.render(reference);
    relaxed.render(experiment);
    for (float yaw : {.01f, -.015f})
    {
        reference.camera_yaw = experiment.camera_yaw = yaw;
        const auto before = strict.render(reference), after = relaxed.render(experiment);
        REQUIRE(after.valid_previous == 2);
        REQUIRE(after.identical_previous_forward_mvp == 0);
        REQUIRE(after.matrix_only_previous_forward == 0);
        sameAnimatedInputs(before, after);
        animatedInteriorMask(after, 0);
        unsigned moving = 0;
        for (unsigned y = 16; y < 48; ++y)
            for (unsigned x = 26; x < 60; ++x)
            {
                const auto i = y * GW + x;
                moving += after.motion[i][0] != 0 || after.motion[i][1] != 0;
            }
        REQUIRE(moving > 100);
    }
}

TEST_CASE("Animated alpha parallax trade retains parent source reset water and underlying rejection guards",
          "[metal][temporal-glass][animated-alpha][animated-alpha-parallax]")
{
    for (bool held : {false, true})
        for (unsigned guard = 0; guard != 11; ++guard)
        {
            CAPTURE(held, guard);
            GlassFixture fixture(GlassFamily::pbr_single, true);
            animatedFlatPane(fixture, .75f);
            GlassSettings settings;
            settings.animated_alpha_filtering = settings.animated_alpha_stabilization = true;
            settings.animated_alpha_parallax_history = true;
            fixture.render(settings);
            settings.camera_x = .01f;
            settings.uv_shift = held ? 0.f : .125f;
            switch (guard)
            {
                case 0: settings.animated_alpha_stabilization = false; break;
                case 1: settings.invalid_previous = true; break;
                case 2: settings.reset_history = true; break;
                case 3: ++fixture.pane.temporal_material_revision; break;
                case 4: settings.animated_alpha_filtering = false; break;
                case 5: settings.water_input_depth = .075f; break;
                case 6: settings.water_input_depth = .04f; break;
                case 7: fixture.pane.pbrSlots()[0].texture_transform[0][4] += .125f; break;
                case 8: settings.overlap = true; break; // Newly visible invalid background layer.
                case 9: settings.animated_alpha_reactivity = 1.f; break;
                case 10: settings.animated_alpha_reactivity = std::numeric_limits<float>::quiet_NaN(); break;
            }
            const auto pixels = fixture.render(settings);
            // Inset shared by both layers; front water may own its depth.
            for (unsigned y = 18; y < 46; ++y)
                for (unsigned x = 40; x < 56; ++x)
                    CHECK(pixels.actual_rejection[y * GW + x] == 255);
        }
}

TEST_CASE("Stationary modern sky agrees exactly with partial glass motion without accepting dynamic sky",
          "[metal][temporal-glass][temporal-glass-static-sky]")
{
    for (auto [width, height] : std::array<std::array<unsigned, 2>, 2>{ { { GW, GH }, { 127, 63 } } })
        for (bool glass : { false, true })
        {
            CAPTURE(width, height, glass);
            GlassBackgroundFixture f(width, height, glass);
            const auto first = f.render();
            REQUIRE(first.reset);
            CHECK(std::all_of(first.rejection.begin(), first.rejection.end(), [](auto v) { return v == 255; }));
            for (unsigned phase = 0; phase < (width == GW ? GPhases : 2u); ++phase)
            {
                CAPTURE(phase);
                const auto p = f.render();
                REQUIRE_FALSE(p.reset);
                REQUIRE(p.valid_previous == (glass ? 1 : 0));
                CHECK(std::all_of(p.motion.begin(), p.motion.end(), [](auto v) { return v[0] == 0 && v[1] == 0; }));
                CHECK(std::all_of(p.rejection.begin(), p.rejection.end(), [](auto v) { return v == 0; }));
                const auto foreground = std::size_t(std::count_if(p.depth.begin(), p.depth.end(), [](float v) { return v > .01f; }));
                if (glass)
                {
                    REQUIRE(foreground > 20);
                    REQUIRE(foreground < p.depth.size() / 2);
                }
                else
                    CHECK(foreground == 0);
            }
            const auto dynamic = f.render(.031f, true);
            CHECK(std::all_of(dynamic.rejection.begin(), dynamic.rejection.end(), [](auto v) { return v == 255; }));
            const auto moving = f.render(.0311f);
            const auto background = std::size_t(std::count_if(moving.depth.begin(), moving.depth.end(), [](float v) { return v == 0; }));
            unsigned nonzero_background = 0;
            for (unsigned i = 0; i < moving.motion.size(); ++i)
                if (moving.depth[i] == 0 && (moving.motion[i][0] != 0 || moving.motion[i][1] != 0))
                    ++nonzero_background;
            REQUIRE(background > 20);
            CHECK(nonzero_background == background); // A real small rotation must not be classified as stationary.
        }
}

TEST_CASE("Exactly stationary glass layers preserve zero motion throughout production jitter",
          "[metal][temporal-glass][temporal-glass-stationary-motion]")
{
    for (auto family : { GlassFamily::legacy, GlassFamily::pbr_single, GlassFamily::pbr_multi })
    {
        GlassFixture  f(family), control(family);
        GlassSettings s;
        s.camera_x = s.pane_x = s.wall_x = .1f;
        s.uv_shift = .1f;
        // A stable zero-contribution front pane exposes the farther layer's
        // motion directly. The original full overlap hid its tiny nonzero
        // vectors beneath a nearer exact-zero vector while retaining rejection.
        const auto* zero         = f.flatColor({ .13f, .4f, .6f, 0.f });
        const auto* control_zero = control.flatColor({ .13f, .4f, .6f, 0.f });
        for (unsigned slot = 0; slot < f.pane.texture_count; ++slot)
        {
            f.pane.diffuse_textures[slot]       = zero;
            control.pane.diffuse_textures[slot] = control_zero;
        }
        auto no_layer = s;
        s.overlap     = true;
        f.render(s);
        control.render(no_layer);
        for (unsigned phase = 0; phase < GPhases; ++phase)
        {
            const auto p = f.render(s), background = control.render(no_layer);
            CAPTURE(familyName(family), phase, p.phase, p.jitter[0], p.jitter[1]);
            REQUIRE(p.phase == background.phase);
            REQUIRE(p.jitter == background.jitter);
            REQUIRE(p.valid_previous == 3);
            REQUIRE(p.identical_previous_forward_mvp == 2);
            unsigned nonzero = 0, reject = 0, contributors = 0, wrong_depth = 0;
            for (unsigned y = 12; y < 52; ++y)
                for (unsigned x = 24; x < 62; ++x)
                {
                    const auto i          = y * GW + x;
                    float difference = 0;
                    for (unsigned c = 0; c < 3; ++c)
                        difference += std::abs(p.color[i][c] - background.color[i][c]);
                    if (difference < 1.e-5f)
                        continue;
                    ++contributors;
                    reject += p.actual_rejection[i] != 0;
                    nonzero += p.motion[i][0] != 0 || p.motion[i][1] != 0;
                    wrong_depth += std::abs(p.depth[i] - .04f) > 1.e-6f;
                }
            REQUIRE(contributors > 100);
            CHECK(nonzero == 0); // Literal zero is required: no epsilon hides the original RG16 disagreement.
            CHECK(reject == 0);
            CHECK(wrong_depth == 0);
        }
        // Real movement smaller than the old .025-pixel agreement tolerance
        // must remain represented and rejected against the stationary wall.
        s.camera_x += .0001f;
        auto moving_control    = s;
        moving_control.overlap = false;
        const auto moving      = f.render(s), moving_background = control.render(moving_control);
        unsigned   contributors = 0, moving_pixels = 0, rejected = 0;
        for (unsigned y = 12; y < 52; ++y)
            for (unsigned x = 24; x < 62; ++x)
            {
                const auto i          = y * GW + x;
                float difference = 0;
                for (unsigned c = 0; c < 3; ++c)
                    difference += std::abs(moving.color[i][c] - moving_background.color[i][c]);
                if (difference < 1.e-5f)
                    continue;
                ++contributors;
                moving_pixels += moving.motion[i][0] != 0 || moving.motion[i][1] != 0;
                rejected += moving.actual_rejection[i] == 255;
            }
        REQUIRE(contributors > 100);
        CHECK(moving_pixels == contributors);
        CHECK(rejected == contributors);
    }
}

TEST_CASE("Static tinted panes retain coherent history through actual Aurora reconstruction",
          "[metal][temporal-glass][temporal-glass-stability]")
{
    for (auto family : { GlassFamily::legacy, GlassFamily::pbr_single, GlassFamily::pbr_multi })
    {
        CAPTURE(familyName(family));
        const auto actual = glassSequence(family), diagnostic = glassSequence(family, true);
        INFO("stationary covered=" << actual.variation << " uncovered=" << actual.uncovered_variation
                                   << " diagnostic=" << diagnostic.variation << " detail=" << actual.detail
                                   << " rejection=" << actual.rejection << " generated=" << actual.generated_reactivity);
        CHECK(actual.rejection == 0.0);       // A static coherent partial layer is not an unknown/dynamic composition.
        CHECK(actual.variation <= 1. / 255.); // Existing stationary mean-RGB stability bound, unchanged.
        double difference = 0, input_difference = 0;
        for (unsigned i = GWarm; i < GWarm + GStable; ++i)
        {
            difference += glassVariation(actual.frames[i].output, diagnostic.frames[i].output, true) / GStable;
            input_difference += glassInputDifference(actual.frames[i].color, diagnostic.frames[i].color) / GStable;
        }
        CHECK(input_difference == 0);
        CHECK(difference < .001); // Sole diagnostic differs only in covered composition permission.
        CHECK(actual.detail >= diagnostic.detail * .99);
    }
}

TEST_CASE("Glass rejection protects genuinely different or invalid contributing history", "[metal][temporal-glass][temporal-glass-inputs]")
{
    for (auto family : { GlassFamily::legacy, GlassFamily::pbr_single, GlassFamily::pbr_multi })
    {
        CAPTURE(familyName(family));
        GlassFixture f(family), control(family);
        f.render();
        control.render();
        auto stable = f.render();
        control.render();
        CHECK(glassMaskMean(stable.actual_rejection, true) == 0);
        GlassSettings camera;
        camera.camera_x = .1f;
        auto parallax   = f.render(camera);
        control.render(camera);
        CHECK(glassMaskMean(parallax.actual_rejection, true) > 0.9);
        auto stopped = f.render(camera);
        control.render(camera);
        CHECK(glassMaskMean(stopped.actual_rejection, true) == 0);
        GlassSettings foreground = camera;
        foreground.pane_x        = .1f;
        auto moving              = f.render(foreground);
        control.render(foreground);
        CHECK(glassMaskMean(moving.actual_rejection, true) > 0.9);
        GlassSettings background = foreground;
        background.wall_x        = .1f;
        auto moving_background   = f.render(background);
        control.render(background);
        CHECK(glassMaskMean(moving_background.actual_rejection, true) > 0.9);
        GlassSettings animation = background;
        animation.uv_shift      = .1f;
        auto animated           = f.render(animation);
        control.render(animation);
        CHECK(glassMaskMean(animated.actual_rejection, true) > 0.9);
        GlassSettings invalid    = animation;
        invalid.invalid_previous = true;
        auto untrusted           = f.render(invalid);
        control.render(invalid);
        CHECK(glassMaskMean(untrusted.actual_rejection, true) > 0.9);
        GlassSettings layered    = invalid;
        layered.invalid_previous = false;
        layered.overlap          = true;
        auto overlap             = f.render(layered);
        auto without_settings    = layered;
        without_settings.overlap = false;
        auto without             = control.render(without_settings);
        glassOverlapContract(overlap, without, true); // Unsafe only where the new layer actually contributes RGB.
        const auto settled_overlap = f.render(layered), settled_without = control.render(without_settings);
        glassOverlapContract(settled_overlap, settled_without, false);
        ++f.second.temporal_generation;
        const auto replaced = f.render(layered), replacement_without = control.render(without_settings);
        glassOverlapContract(replaced, replacement_without, true);
        f.second.diffuse_textures[0] = f.flatColor({ .65f, .12f, .1f, 0.f });
        const auto zero_layer = f.render(layered), zero_without = control.render(without_settings);
        CHECK(glassInputDifference(zero_layer.color, zero_without.color) == 0);
        CHECK(zero_layer.actual_rejection == zero_without.actual_rejection);
        const auto resets_before_content_update = f.history.stats().resets;
        ++f.pane.temporal_material_revision; // Same native allocation/geometry, newly published image contents.
        const auto updated_content = f.render(layered);
        CHECK(glassMaskMean(updated_content.actual_rejection, true) > .9);
        const auto stable_content = f.render(layered);
        CHECK(glassMaskMean(stable_content.actual_rejection, true) == 0);
        CHECK(f.history.stats().resets == resets_before_content_update); // Local material invalidation, not a camera/history reset.
    }
}

TEST_CASE("MetalFX consumes the shared static glass history policy", "[metal][temporal-glass][temporal-glass-metalfx]")
{
    const auto actual = glassSequence(GlassFamily::legacy, false, true);
    CHECK(actual.rejection == 0.0);
    INFO("MetalFX covered variation=" << actual.variation << " uncovered=" << actual.uncovered_variation << " detail=" << actual.detail);
}

TEST_CASE("Zero contribution preserves background while legacy glare is still visible", "[metal][temporal-glass][temporal-glass-alpha]")
{
    for (auto family : { GlassFamily::legacy, GlassFamily::pbr_single, GlassFamily::pbr_multi })
    {
        GlassFixture  f(family);
        GlassSettings zero;
        zero.zero_alpha = true;
        f.render(zero);
        const auto p = f.render(zero);
        CAPTURE(familyName(family));
        double contribution = 0;
        for (unsigned y = 12; y < 52; ++y)
            for (unsigned x = 24; x < 62; ++x)
                for (unsigned c = 0; c < 3; ++c)
                    contribution += std::abs(p.color[y * GW + x][c] - p.opaque[y * GW + x][c]);
        CHECK(contribution < .001);
        CHECK(glassMaskMean(p.actual_rejection, true) == 0);
        CHECK(std::abs(p.depth[32 * GW + 32] - .025f) < 1.e-6f);
    }
    GlassFixture  f(GlassFamily::legacy);
    GlassSettings glare;
    glare.glare = true;
    f.render(glare);
    const auto p            = f.render(glare);
    double     contribution = 0;
    for (unsigned y = 12; y < 52; ++y)
        for (unsigned x = 24; x < 62; ++x)
            for (unsigned c = 0; c < 3; ++c)
                contribution += std::abs(p.color[y * GW + x][c] - p.opaque[y * GW + x][c]);
    INFO("Legacy zero-diffuse-alpha half-vertex-alpha glare RGB contribution=" << contribution);
    CHECK(contribution > .1);
    CHECK(glassMaskMean(p.actual_rejection, true) == 0);
    CHECK(std::abs(p.depth[32 * GW + 32] - .05f) < 1.e-6f); // Actual glare alpha supplies visible foreground despite raw alpha0.
    glare.pane_x      = .1f;
    const auto moving = f.render(glare);
    CHECK(glassMaskMean(moving.actual_rejection, true) > .9); // Differently moving background still contributes through glare.
}

TEST_CASE("Glass depth motion and rejection agree with actual jittered color coverage", "[metal][temporal-glass][temporal-glass-boundary]")
{
    for (auto family : { GlassFamily::legacy, GlassFamily::pbr_single, GlassFamily::pbr_multi })
    {
        CAPTURE(familyName(family));
        GlassFixture f(family);
        f.render();
        for (unsigned phase = 0; phase < GPhases; ++phase)
        {
            const auto p      = f.render();
            unsigned   inside = 0, outside = 0, wrong_depth = 0, wrong_motion = 0, wrong_rejection = 0, wrong_color = 0;
            // Exclude1.25 input pixels around the raster edge, leaving every
            // confidently interior/exterior texel tied to the actual jitter.
            const float left = .1f * GW + p.jitter[0], right = .6f * GW + p.jitter[0], top = .1f * GH + p.jitter[1],
                        bottom = .9f * GH + p.jitter[1];
            for (unsigned y = 4; y < GH - 4; ++y)
                for (unsigned x = 4; x < GW - 4; ++x)
                {
                    const float px = x + .5f, py = y + .5f;
                    const bool  in  = px > left + 1.25f && px < right - 1.25f && py > top + 1.25f && py < bottom - 1.25f;
                    const bool  out = px < left - 1.25f || px > right + 1.25f || py < top - 1.25f || py > bottom + 1.25f;
                    if (!in && !out)
                        continue;
                    const auto i          = y * GW + x;
                    float      difference = 0;
                    for (unsigned c = 0; c < 3; ++c)
                        difference += std::abs(p.color[i][c] - p.opaque[i][c]);
                    if (in)
                    {
                        ++inside;
                        wrong_color += difference < 1.e-5f;
                    }
                    else
                    {
                        ++outside;
                        wrong_color += difference > 1.e-5f;
                    }
                    wrong_depth += std::abs(p.depth[i] - (in ? .05f : .025f)) > 1.e-6f;
                    wrong_motion += std::abs(float(p.motion[i][0])) > 1.e-5f || std::abs(float(p.motion[i][1])) > 1.e-5f;
                    wrong_rejection += p.actual_rejection[i] != 0;
                }
            CAPTURE(phase, p.jitter[0], p.jitter[1], inside, outside);
            REQUIRE(inside > 100);
            REQUIRE(outside > 100);
            CHECK(wrong_color == 0);
            CHECK(wrong_depth == 0);
            CHECK(wrong_motion == 0);
            CHECK(wrong_rejection == 0);
        }
    }
}

TEST_CASE("Multi-slot PBR glass clamps invalid selectors exactly like its color pass", "[metal][temporal-glass][temporal-glass-index]")
{
    GlassFixture selected(GlassFamily::pbr_multi), overflow(GlassFamily::pbr_multi);
    const auto   configure = [](GlassFixture& f, unsigned selector)
    {
        GlassFixture::Geometry g;
        REQUIRE(f.pane.vertices->read(0, &g, sizeof(g), &f.error));
        for (unsigned i = 4; i < 8; ++i)
        {
            g.positions[i][3] = std::bit_cast<float>(std::int32_t(selector));
            g.colors[i][3]    = 102;
        }
        f.pane.vertices            = f.buffer(&g, sizeof(g));
        f.pane.diffuse_textures[0] = f.flatColor({ .13f, .4f, .6f, 0.f });
        f.pane.diffuse_textures[1] = f.patternedPane(.45f);
    };
    configure(selected, 1);
    configure(overflow, 5);
    selected.render();
    overflow.render();
    for (unsigned frame = 0; frame < 2; ++frame)
    {
        GlassSettings settings;
        settings.camera_x   = frame ? .1f : 0.f;
        const auto expected = selected.render(settings), actual = overflow.render(settings);
        CHECK(expected.jitter == actual.jitter);
        CHECK(glassInputDifference(actual.color, expected.color) == 0);
        CHECK(actual.actual_rejection == expected.actual_rejection);
        CHECK(actual.depth == expected.depth);
        CHECK(actual.motion == expected.motion);
        const auto visible = 32 * GW + 56, zero = 32 * GW + 30;
        float      color_contribution = 0;
        for (unsigned c = 0; c < 3; ++c)
            color_contribution += std::abs(actual.color[visible][c] - actual.opaque[visible][c]);
        REQUIRE(color_contribution > .001f);
        CHECK(std::abs(actual.depth[visible] - .05f) < 1.e-6f);
        CHECK(std::abs(actual.depth[zero] - .025f) < 1.e-6f);
        CHECK(actual.actual_rejection[visible] == (frame ? 255 : 0));
        if (!overflow.output_dir.empty())
        {
            const auto dir = overflow.output_dir / "pbr-index-5-vs-1";
            std::filesystem::create_directories(dir);
            const auto prefix = std::string("frame-") + std::to_string(frame);
            glassRaw(dir / (prefix + "-actual-color.rgba32f"), actual.color);
            glassRaw(dir / (prefix + "-expected-color.rgba32f"), expected.color);
            glassRaw(dir / (prefix + "-actual-rejection.r8"), actual.actual_rejection);
            glassRaw(dir / (prefix + "-expected-rejection.r8"), expected.actual_rejection);
            glassRaw(dir / (prefix + "-actual-depth.r32f"), actual.depth);
            glassRaw(dir / (prefix + "-expected-depth.r32f"), expected.depth);
        }
    }
}
