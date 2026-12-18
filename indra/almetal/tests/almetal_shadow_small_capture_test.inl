/**
 * @file almetal_shadow_small_capture_test.inl
 * @brief Extracted shipping owner block versus frozen pre-optimization owner.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 * Included by almetal_shadow_capture_test.mm for its actual native buffer fixture.
 */
#include "../almetalshadowprepare.h"
#include <tuple>

namespace shadow_small_capture_test
{
struct LLMatrix4a
{
    std::array<float, 16> values{};
    const float* getF32ptr() const noexcept { return values.data(); }
};
struct TextureMatrix { float mMatrix[16]{}; };
struct DrawInfo { const LLMatrix4a* mModelMatrix = nullptr; const TextureMatrix* mTextureMatrix = nullptr; };
struct Source
{
    ALMetalWorldSpotShadowBatch batch;
    const ALMetalWorldSpotShadowBatch& prototype() const noexcept { return batch; }
};
struct SourceDiagnostics
{
    enum class FailureStage { matrices, output_admission };
};
struct Scope
{
    std::vector<SourceDiagnostics::FailureStage> stages;
    void entering(SourceDiagnostics::FailureStage stage, unsigned) { stages.push_back(stage); }
};
struct Owner
{
    ALMetalShadowCaptureAdmission spot_shadow_admission;
    std::vector<ALMetalWorldSpotShadowBatch> spot_shadow_batches;
    ALMetalWorldSpotShadowCoverage spot_shadow_coverage = ALMetalWorldSpotShadowCoverage::opaque;
    bool reverse_z = true, complete = true;
};

// Matrix arithmetic itself is unchanged in the viewer. This accessor supplies
// fixed authored output and counts calls, while both real owner blocks perform
// their actual copying, opaque admission/merge and coverage/palette decisions.
void current(Owner& owner, const Source* source, const ALMetalAttachmentPaletteRecord* palette,
    const DrawInfo& info, bool texture_matrix, const LLMatrix4a& mvp,
    bool matrix_ready, Scope& source_scope, unsigned& matrix_calls)
{
    const unsigned type = 0;
    const auto fail = [&] { owner.complete = false; owner.spot_shadow_batches.clear(); };
    const auto getMetalSpotShadowModelviewProjection = [&](const LLMatrix4a*, LLMatrix4a& result)
    { ++matrix_calls; result = mvp; return matrix_ready; };
#include AL_METAL_SHADOW_SMALL_CAPTURE_CURRENT
}
void reference(Owner& owner, const Source* source, const ALMetalAttachmentPaletteRecord* palette,
    const DrawInfo& info, bool texture_matrix, const LLMatrix4a& mvp,
    bool matrix_ready, Scope& source_scope, unsigned& matrix_calls)
{
    const unsigned type = 0;
    const auto fail = [&] { owner.complete = false; owner.spot_shadow_batches.clear(); };
    const auto getMetalSpotShadowModelviewProjection = [&](const LLMatrix4a*, LLMatrix4a& result)
    { ++matrix_calls; result = mvp; return matrix_ready; };
#include "almetal_shadow_small_capture_reference.inl"
}
void same(const Owner& actual, const Owner& expected)
{
    CHECK(actual.complete == expected.complete);
    CHECK(actual.spot_shadow_admission.sourceCount() == expected.spot_shadow_admission.sourceCount());
    CHECK(actual.spot_shadow_admission.mergedSourceCount() == expected.spot_shadow_admission.mergedSourceCount());
    CHECK(actual.spot_shadow_admission.omittedSourceCount() == expected.spot_shadow_admission.omittedSourceCount());
    for (unsigned count : {0u, 1u, 2u, 16u, 64u})
        CHECK(actual.spot_shadow_admission.complete(count) == expected.spot_shadow_admission.complete(count));
    REQUIRE(actual.spot_shadow_batches.size() == expected.spot_shadow_batches.size());
    for (unsigned index = 0; index < actual.spot_shadow_batches.size(); ++index)
    {
        const auto& a = actual.spot_shadow_batches[index]; const auto& b = expected.spot_shadow_batches[index];
        // Values contains padding: compare fields, never padding bytes.
#define SHADOW_SMALL_FIELDS(v) std::tie(v.vertices, v.position_offset, v.normal_offset, v.texcoord_offset, \
    v.color_offset, v.weight_offset, v.cloth_offset, v.vertex_count, v.indices, v.index_offset, \
    v.index_type, v.index_count, v.skin_palette, v.skin_palette_float_count, v.skin_joint_count, \
    v.avatar_draw_alpha, v.terrain_height_texture, v.terrain_grid_scale, v.texture_count, v.coverage, \
    v.double_sided, v.terrain, v.avatar, v.avatar_cloth, v.terrain_smoothing, v.terrain_tessellation_pinned)
        CHECK(SHADOW_SMALL_FIELDS(a) == SHADOW_SMALL_FIELDS(b));
#undef SHADOW_SMALL_FIELDS
        CHECK(std::memcmp(a.modelview_projection, b.modelview_projection, sizeof(a.modelview_projection)) == 0);
        CHECK(std::memcmp(a.texture_matrix, b.texture_matrix, sizeof(a.texture_matrix)) == 0);
        CHECK(std::memcmp(a.avatar_wind, b.avatar_wind, sizeof(a.avatar_wind)) == 0);
        CHECK(std::memcmp(a.avatar_sin_wave, b.avatar_sin_wave, sizeof(a.avatar_sin_wave)) == 0);
        CHECK(std::memcmp(a.avatar_gravity, b.avatar_gravity, sizeof(a.avatar_gravity)) == 0);
        CHECK(std::memcmp(a.avatar_cloth_depth, b.avatar_cloth_depth, sizeof(a.avatar_cloth_depth)) == 0);
        CHECK(std::memcmp(a.terrain_tessellation_factors, b.terrain_tessellation_factors, sizeof(a.terrain_tessellation_factors)) == 0);
        CHECK(a.coverageDataIdentity() == b.coverageDataIdentity());
        CHECK(a.skinPaletteRecord() == b.skinPaletteRecord());
        CHECK(a.body_palette_record == b.body_palette_record);
        CHECK(a.sourceRecord() == nullptr); CHECK(b.sourceRecord() == nullptr);
        CHECK_FALSE(a.source_record); CHECK_FALSE(a.skin_palette_record); CHECK_FALSE(a.sharedCoverageData());
    }
}
}

TEST_CASE("almetal: extracted small shadow capture preserves exact tuples merge order UV and poses",
          "[almetal][shadow-capture][small-capture]")
{
    using namespace shadow_small_capture_test;
    @autoreleasepool
    {
        for (bool wide : {false, true}) for (bool reverse : {false, true})
        {
            CAPTURE(wide, reverse);
            Fixture f(wide);
            Owner expected, actual; expected.reverse_z = actual.reverse_z = reverse;
            shadow_small_capture_test::LLMatrix4a mvp; mvp.values = f.matrix;
            TextureMatrix uv; std::copy(f.matrix.begin(), f.matrix.end(), uv.mMatrix); uv.mMatrix[12] = .25f;
            DrawInfo info; info.mTextureMatrix = &uv;
            std::array<float,16> pose{}; pose[4] = pose[9] = pose[14] = 1.f;
            const auto palette = ALMetalAttachmentPaletteRecord::create(pose.data(), pose.size(), 1, &f.error);
            REQUIRE(palette);
            std::vector<std::unique_ptr<Source>> sources;
            for (unsigned draw = 0; draw < 32; ++draw)
            {
                auto source = std::make_unique<Source>();
                const auto geometry = f.source(draw, wide);
                auto& prototype = source->batch;
                prototype.vertices = geometry.vertices; prototype.indices = geometry.indices;
                prototype.vertex_count = geometry.vertex_count; prototype.index_count = geometry.index_count;
                prototype.index_offset = geometry.index_offset; prototype.index_type = geometry.index_type;
                // The first adjacent pair is opaque and must coalesce. Later
                // covered/rigged barriers and differing matrices preserve order.
                const unsigned family = draw < 2 ? 0u : (draw - 2u) % 6u;
                prototype.coverage = family < 2 ? ALMetalWorldSpotShadowCoverage::opaque :
                    (family == 2 ? ALMetalWorldSpotShadowCoverage::texture_mask :
                    (family == 3 ? ALMetalWorldSpotShadowCoverage::legacy_blend :
                    (family == 4 ? ALMetalWorldSpotShadowCoverage::pbr_mask : ALMetalWorldSpotShadowCoverage::pbr_blend)));
                const auto* pose_record = family == 1 || family == 5 ? palette.get() : nullptr;
                prototype.double_sided = draw > 4 && draw % 2;
                prototype.normal_offset = 16; prototype.weight_offset = 32;
                if (prototype.coverage != ALMetalWorldSpotShadowCoverage::opaque)
                {
                    prototype.texture_count = draw % 3 == 0 ? 2 : 1;
                    prototype.coverageData().alpha_cutoffs[0] = .375f;
                    prototype.coverageData().pbr_base_color_transforms[0][0][0] = .75f;
                    prototype.freezeCoverageData();
                    prototype.texture_matrix[12] = .875f;
                }
                const bool animate = draw % 4 != 0;
                const bool matrix_present = draw % 5 != 0;
                info.mTextureMatrix = matrix_present ? &uv : nullptr;
                info.mModelMatrix = draw % 2 ? &mvp : nullptr;
                expected.spot_shadow_coverage = actual.spot_shadow_coverage = prototype.coverage;
                Scope old_scope, new_scope; unsigned old_calls = 0, new_calls = 0;
                reference(expected, source.get(), pose_record, info, animate, mvp, true, old_scope, old_calls);
                current(actual, source.get(), pose_record, info, animate, mvp, true, new_scope, new_calls);
                REQUIRE(old_calls == 1); REQUIRE(new_calls == old_calls); CHECK(new_scope.stages == old_scope.stages);
                sources.push_back(std::move(source)); // Borrowed coverage remains alive.
                same(actual, expected);
                if (draw == 1)
                {
                    REQUIRE(actual.spot_shadow_batches.size() == 1);
                    CHECK(actual.spot_shadow_batches.front().index_count == 6);
                    CHECK(actual.spot_shadow_admission.mergedSourceCount() == 1);
                }
            }
            CHECK(actual.spot_shadow_admission.complete(32));
        }
    }
}

TEST_CASE("almetal: extracted small shadow failure rejects an entire accumulated prefix",
          "[almetal][shadow-capture][small-capture]")
{
    using namespace shadow_small_capture_test;
    @autoreleasepool
    {
        Fixture f;
        for (unsigned failure = 0; failure < 4; ++failure)
        {
            CAPTURE(failure);
            Owner expected, actual;
            Source source; source.batch.vertices = f.vertices.get(); source.batch.indices = f.indices.get();
            source.batch.vertex_count = source.batch.index_count = 3;
            shadow_small_capture_test::LLMatrix4a mvp; mvp.values = f.matrix; DrawInfo info;
            Scope a, b; unsigned calls_a=0, calls_b=0;
            reference(expected, &source, nullptr, info, false, mvp, true, a, calls_a);
            current(actual, &source, nullptr, info, false, mvp, true, b, calls_b);
            REQUIRE(actual.spot_shadow_batches.size() == 1);
            if (failure == 0) source.batch.vertex_count = 0;
            if (failure == 1) mvp.values[12] = std::numeric_limits<float>::quiet_NaN();
            if (failure == 2)
            {
                source.batch.coverage = ALMetalWorldSpotShadowCoverage::texture_mask;
                expected.spot_shadow_admission.invalidate(); actual.spot_shadow_admission.invalidate();
            }
            a.stages.clear(); b.stages.clear(); calls_a = calls_b = 0;
            reference(expected, &source, nullptr, info, false, mvp, failure != 3, a, calls_a);
            current(actual, &source, nullptr, info, false, mvp, failure != 3, b, calls_b);
            CHECK_FALSE(actual.complete); CHECK(actual.spot_shadow_batches.empty());
            CHECK(a.stages == b.stages); CHECK(calls_a == 1); CHECK(calls_b == 1);
            same(actual, expected);
        }
    }
}
