/**
 * @file almetalworld.h
 * @brief Native Metal world G-buffer bootstrap pass.
 *
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Alchemy Viewer Source Code
 * Copyright (C) 2026, Alchemy Viewer Project
 * $/LicenseInfo$
 */

#pragma once

#include "almetalspatialscaler.h"
#include "almetaltemporalscaler.h"
#include "almetalaurora.h"

#include "almetalworlddiagnostics.h"
#include "almetalprobeworkload.h"
#include "almetalworldresources.h"
#include "almetalworlddraws.h"
#include "almetalworldcohort.h"
#include "almetalworldanimated.h"

#include "almetalpipeline.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

struct ALMetalWorldModernSkyScene;
class ALMetalShadowSourceRecord;
class ALMetalWorldViewInputs;
class ALMetalWorldMaterialSource;
class ALMetalWorldMaterialDataCache;
class ALMetalWorldTerrainPass;
class ALMetalShadowEncodingContext;
struct ALMetalProbeCandidatePacket;

// Ordinary probe scratch/filter output and manager publication must agree on
// storage: the publication blit copies bytes and does not convert formats.
inline constexpr ALMetalPixelFormat alMetalReflectionProbeRadianceFormat(bool hdr) noexcept
{
    return hdr ? ALMetalPixelFormat::rg11b10_float
               : ALMetalPixelFormat::rgba8_unorm;
}

struct ALMetalWorldMaterialSlot
{
    const ALMetalTexture* normal_texture = nullptr;
    const ALMetalTexture* specular_texture = nullptr;
    float specular_color[4] = {1.f, 1.f, 1.f, 0.5f};
    float env_intensity = 0.f;
    float alpha_cutoff = 0.5f;
    float fullbright = 0.f;
};

struct ALMetalWorldPBRSlot
{
    const ALMetalTexture* normal_texture = nullptr;
    const ALMetalTexture* orm_texture = nullptr;
    const ALMetalTexture* emissive_texture = nullptr;
    float base_color_factor[4] = {1.f, 1.f, 1.f, 1.f};
    float texture_transform[4][8] = {
        {1.f, 1.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f},
        {1.f, 1.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f},
        {1.f, 1.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f},
        {1.f, 1.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f},
    };
    float emissive_color[4]{};
    float roughness_factor = 1.f;
    float metallic_factor = 1.f;
    float alpha_cutoff = -1.f;
};

// The live GL reflection-probe pack mirrored into Metal. Radiance is updated
// one completed probe at a time; the manager exposes this only when every
// cube slot referenced by these constants belongs to the same probe
// generation in the Metal array. The fixed layout intentionally follows the
// selection data used by reflectionProbeF.glsl so native forward owners can
// preserve its exact traversal and weighting.
struct alignas(16) ALMetalWorldReflectionProbeConstants
{
    static constexpr std::size_t max_probe_count = 256;

    float ref_box[max_probe_count][16]{};
    float ref_sphere[max_probe_count][4]{};
    float ref_params[max_probe_count][4]{};
    std::int32_t ref_index[max_probe_count][4]{};
    std::int32_t ref_neighbor[4096]{};
    std::int32_t ref_bucket[256][4]{};
    float env_matrix[3][4] = {
        {1.f, 0.f, 0.f, 0.f},
        {0.f, 1.f, 0.f, 0.f},
        {0.f, 0.f, 1.f, 0.f},
    };
    // x = active probe count, y = maximum radiance LOD.
    float config[4]{};
};

struct ALMetalWorldReflectionProbes
{
    const ALMetalTexture* radiance_texture = nullptr;
    // Four RGBA32UI texels per cube slot pack the nine RGB half-float SH
    // coefficients used by the PBR diffuse-irradiance path. This remains
    // optional for legacy-only consumers, which sample radiance alone.
    const ALMetalTexture* irradiance_texture = nullptr;
    ALMetalWorldReflectionProbeConstants constants;
};

// The active mirror/hero probe overrides ordinary reflection-probe radiance
// after selection. The base-light owner consumes the glossiest quarter of its
// authored mip chain; legacy impostor owners finish at glossiness one and
// therefore consume the sharpest level. Keeping this separate from the fixed
// probe-selection block avoids changing its 49,216-byte ABI while the GL
// owner remains the transitional producer.
struct alignas(16) ALMetalWorldHeroProbeConstants
{
    float hero_box[16]{};
    float hero_sphere[4]{};
    float clip_plane[4]{};
    // x = shape (0 box, 1 sphere), y = active probe count (0 or 1),
    // z = the LOD that radiance generation maps to perceptual roughness one.
    std::uint32_t config[4]{};
};

struct ALMetalWorldHeroProbe
{
    const ALMetalTexture* radiance_texture = nullptr;
    ALMetalWorldHeroProbeConstants constants;
};

// Previous-frame native scene history plus the matrices and tuning values
// used by legacyProbeFinish's transparent SSR branch. The first complete
// native final-color frame publishes the lower-row-first color/depth pair
// directly on-GPU and is retained offscreen as the history warm-up.
struct alignas(16) ALMetalWorldScreenSpaceReflectionConstants
{
    float projection[16]{};
    float inverse_projection[16]{};
    float inverse_modelview_delta[16]{};
    // xy = GL screen_res, z = Metal destination height for gl_FragCoord.y.
    float screen[4]{};
    // x = iteration count, y = ray step, z = distance bias,
    // w = depth-reject bias.
    float trace[4]{};
    // x = glossy sample count, y = adaptive-step multiplier.
    float sampling[4]{};
    // x = reverse-Z, y = active scene-history generation.
    std::uint32_t config[4]{};
};

struct ALMetalWorldScreenSpaceReflections
{
    const ALMetalTexture* scene_color = nullptr;
    const ALMetalTexture* scene_depth = nullptr;
    ALMetalWorldScreenSpaceReflectionConstants constants;
};

// Exact raster/camera coordinates belonging to one published raw SSR pair.
// Matrices use the column-major upload arrays consumed by MSL: projection includes the
// raster jitter, and modelview maps world positions into the stored eye space.
// Storage retains the existing lower-row-first contract; no Y flip is added.
struct ALMetalWorldScreenSpaceReflectionCoordinates
{
    float projection[16]{};
    float inverse_projection[16]{};
    float modelview[16]{};
    double world_origin[3]{};
    std::uint64_t camera_generation = 0;
    std::uint64_t source_world = 0;
    bool reverse_z = false;
};

// The texture pair and its coordinates advance together after submission.
// A skipped/rejected publisher cannot pair old pixels with a new camera.
// Native queue ordering permits consumption while publication is in flight;
// a known command failure invalidates all access without a CPU wait.
class ALMetalWorldScreenSpaceReflectionHistory final
{
public:
    ALMetalWorldScreenSpaceReflectionHistory() = default;
    ALMetalWorldScreenSpaceReflectionHistory(
        const ALMetalWorldScreenSpaceReflectionHistory&) = delete;
    ALMetalWorldScreenSpaceReflectionHistory& operator=(
        const ALMetalWorldScreenSpaceReflectionHistory&) = delete;
    ALMetalWorldScreenSpaceReflectionHistory(
        ALMetalWorldScreenSpaceReflectionHistory&&) noexcept = default;
    ALMetalWorldScreenSpaceReflectionHistory& operator=(
        ALMetalWorldScreenSpaceReflectionHistory&&) noexcept = default;

    bool valid() const noexcept;
    const ALMetalRenderTarget* target() const noexcept;
    const ALMetalWorldScreenSpaceReflectionCoordinates* coordinates() const noexcept;
    std::uint64_t generation() const noexcept;
    void reset() noexcept;

    // Preserve caller trace/sampling tuning. Rays arrive in current eye space;
    // stored_modelview * current_inverse_modelview maps them into the exact
    // history eye space before its projection/depth reconstruction is used.
    // Failure clears the destination so stale pointers cannot remain active.
    bool bind(ALMetalWorldScreenSpaceReflections& reflections,
              const float current_inverse_modelview[16],
              const double current_world_origin[3],
              std::string* error = nullptr) const;

private:
    std::unique_ptr<ALMetalRenderTarget> mTarget;
    std::unique_ptr<ALMetalCommandBuffer> mPublication;
    ALMetalWorldScreenSpaceReflectionCoordinates mCoordinates;
    std::uint64_t mGeneration = 0;
    friend class ALMetalWorldGBufferRenderer;
};

struct alignas(16) ALMetalWorldLegacyAlphaLight
{
    float position[4]{};
    float direction[4]{};
    float diffuse[4]{};
    // x = radius/size, y = falloff, z = point-light flag,
    // w = projector ambiance (retained for the shared PBR light ABI).
    float parameters[4]{};
};

// The forward-light subset used by a legacy BLEND material. The main-world
// owner consumes its RGB and glare terms; the impostor bake deliberately uses
// only glare because the billboard is lit again when it is consumed.
struct alignas(16) ALMetalWorldLegacyAlphaLighting
{
    float sun_direction[4]{};
    float sun_color[4]{};
    std::array<ALMetalWorldLegacyAlphaLight, 7> local_lights{};
    // x = Blinn-Phong exponent, y = coverage cutoff,
    // z = directional-light visibility, w = classic-mode flag.
    float parameters[4] = {128.f, 0.004f, 1.f, 0.f};
};

// Raw directional-shadow depth plus the exact Deferred-block subset used by
// shadowUtil.glsl. Direct Metal cascades are retained as R32F array slices;
// an incomplete direct transaction may retain the transitional GL mirror.
// The shader performs the same forward/reverse comparison, RPDB and
// quality-tier filter so both sources share one contract.
struct alignas(16) ALMetalWorldDirectionalShadowConstants
{
    static constexpr std::uint32_t filter_quality_mask = 0x3u;
    static constexpr std::uint32_t probe_single_tap = 0x4u;
    static constexpr std::uint32_t filter_config_mask =
        filter_quality_mask | probe_single_tap;

    float shadow_matrix[4][16]{};
    float shadow_clip[4]{};
    // xy = shadow-map resolution, zw = GL screen_res used by PCSS rotation.
    float resolution[4]{};
    // x = signed constant bias, y = normal offset, z = PCSS scale,
    // w = destination height for Metal-to-GL fragment-coordinate inversion.
    float parameters[4]{};
    // x = cascade count, y = unbuilt-map mask, z = reverse-Z,
    // w low two bits = filter quality (0/1/2 Gaussian 2/4/6, 3 PCSS);
    // bit 2 = reflection-probe single-tap shortcut matching cube_snapshot.
    std::uint32_t config[4]{};
};

struct ALMetalWorldDirectionalShadows
{
    const ALMetalTexture* depth_texture = nullptr;
    ALMetalWorldDirectionalShadowConstants constants;
};

enum class ALMetalWorldSpotShadowCoverage : std::uint32_t
{
    opaque = 0,
    legacy_mask = 1,
    legacy_fullbright_mask = 2,
    legacy_blend = 3,
    texture_mask = 4,
    pbr_mask = 5,
    pbr_blend = 6,
    avatar_mask = 7,
    avatar_blend = 8,
};

// One producer-sealed attachment pose: an origin vec4 followed by joint mat3x4
// rows. Unlike system-avatar palettes, these bytes do not contain a view
// transform. Construction owns and validates the bytes once; no mutable access
// is exposed, so a record's identity remains valid through later pose updates.
class ALMetalAttachmentPaletteRecord final
    : public std::enable_shared_from_this<ALMetalAttachmentPaletteRecord>
{
public:
    static std::shared_ptr<const ALMetalAttachmentPaletteRecord> create(
        const float* values, std::size_t count, std::uint32_t joint_count,
        std::string* error = nullptr);
    ALMetalAttachmentPaletteRecord(const ALMetalAttachmentPaletteRecord&) = delete;
    ALMetalAttachmentPaletteRecord& operator=(const ALMetalAttachmentPaletteRecord&) = delete;
    const float* data() const noexcept { return mValues.data(); }
    std::size_t size() const noexcept { return mValues.size(); }
    std::uint32_t jointCount() const noexcept { return mJointCount; }

private:
    ALMetalAttachmentPaletteRecord(std::vector<float> values,
                                  std::uint32_t joint_count);
    const std::vector<float> mValues;
    const std::uint32_t mJointCount;
};

// One completed BODY pose for one actual view. The 45 float4 layout is NOT
// the attachment header/3x4 layout. Compose into a local array, then seal once:
// this single allocation/copy replaces capture's unique array plus adoption's
// later snapshot. Mutable aliases of the authored array cannot change it.
// Contains CPU values only, never a viewer, camera or native-resource owner.
class ALMetalBodyPaletteRecord final
{
public:
    static std::shared_ptr<const ALMetalBodyPaletteRecord> create(
        const std::array<float,180>& values,std::string* error=nullptr);
    ALMetalBodyPaletteRecord(const ALMetalBodyPaletteRecord&)=delete;
    ALMetalBodyPaletteRecord& operator=(const ALMetalBodyPaletteRecord&)=delete;
    const float* data() const noexcept {return mValues.data();}
    static constexpr std::size_t size() noexcept {return 180;}
    static constexpr std::uint32_t jointCount() noexcept {return 15;}
    std::shared_ptr<const ALMetalBodyPaletteRecord> owner() const noexcept {return mOwner.lock();}
    // Descriptor + inline values. Shared-control-block/allocator bookkeeping
    // is implementation-defined and excluded, as in the other CPU records.
    std::size_t ownedBytes() const noexcept;
private:
    struct Storage;
    explicit ALMetalBodyPaletteRecord(const std::array<float,180>&);
    const std::array<float,180> mValues;
    std::weak_ptr<const ALMetalBodyPaletteRecord> mOwner;
};

// One exact draw seen by a spotlight's own shadow camera. Object casters are
// indexed triangles. Opaque ones need only position; cutout/stippled ones
// retain diffuse UV, streamed alpha, texture ladders and exact live-shader
// cutoffs; rigged ones also retain the packed object-skin palette and weight
// plane. Terrain instead retains one four-control-point tessellated patch,
// its height surface and the six factors computed by the live shadow pass.
struct ALMetalWorldSpotShadowValues
{
    const ALMetalBuffer* vertices = nullptr;
    std::size_t position_offset = 0;
    std::size_t normal_offset = 0;
    std::size_t texcoord_offset = 0;
    std::size_t color_offset = 0;
    std::size_t weight_offset = 0;
    std::size_t cloth_offset = 0;
    std::uint32_t vertex_count = 0;
    const ALMetalBuffer* indices = nullptr;
    std::size_t index_offset = 0;
    ALMetalIndexType index_type = ALMetalIndexType::uint16;
    std::uint32_t index_count = 0;
    const float* skin_palette = nullptr;
    std::size_t skin_palette_float_count = 0;
    std::uint32_t skin_joint_count = 0;
    float modelview_projection[16]{};
    float texture_matrix[16] = {
        1.f, 0.f, 0.f, 0.f,
        0.f, 1.f, 0.f, 0.f,
        0.f, 0.f, 1.f, 0.f,
        0.f, 0.f, 0.f, 1.f,
    };
    float avatar_wind[4]{};
    float avatar_sin_wave[4]{};
    float avatar_gravity[4]{};
    float avatar_cloth_depth[4]{};
    float avatar_draw_alpha = 1.f;
    const ALMetalTexture* terrain_height_texture = nullptr;
    std::uint16_t terrain_tessellation_factors[6]{};
    float terrain_grid_scale = 0.f;
    std::uint32_t texture_count = 0;
    ALMetalWorldSpotShadowCoverage coverage = ALMetalWorldSpotShadowCoverage::opaque;
    bool double_sided = false;
    bool terrain = false;
    bool avatar = false;
    bool avatar_cloth = false;
    bool terrain_smoothing = false;
    bool terrain_tessellation_pinned = false;
};

struct ALMetalWorldSpotShadowBatch : ALMetalWorldSpotShadowValues
{
    static constexpr std::size_t max_textures = 32;
    static constexpr std::size_t max_pbr_slots = 8;

    struct CoverageData
    {
        std::array<const ALMetalTexture*, max_textures> textures{};
        std::array<float, max_textures> alpha_cutoffs{};
        std::array<std::array<std::array<float, 4>, 2>, max_pbr_slots>
            pbr_base_color_transforms{};
    };

    // Coverage storage is lazy. Opaque casters must not initialize the covered
    // shader's texture arrays.
    ALMetalWorldSpotShadowBatch() noexcept {}

    CoverageData& coverageData()
    {
        if (!mCoverageData || mCoverageData.use_count() != 1 || !mWritableCoverageData)
        {
            const auto* existing = coverageDataIdentity();
            auto writable = existing ? std::make_shared<CoverageData>(*existing)
                                     : std::make_shared<CoverageData>();
            mWritableCoverageData = writable.get();
            mCoverageData = std::move(writable);
            mBorrowedCoverageData = nullptr;
        }
        return *mWritableCoverageData;
    }
    const CoverageData& coverageData() const noexcept
    {
        static const CoverageData defaults;
        const auto* values = coverageDataIdentity();
        return values ? *values : defaults;
    }

    // Publication severs any outstanding mutable producer reference once.
    // Copies of a sealed batch share immutable coverage; a later producer
    // write detaches. Mutable coverage references must not cross publication.
    void freezeCoverageData()
    {
        if (mBorrowedCoverageData || (mCoverageData && mWritableCoverageData))
        {
            auto frozen = std::make_shared<const CoverageData>(*coverageDataIdentity());
            mCoverageData = std::move(frozen);
            mWritableCoverageData = nullptr;
            mBorrowedCoverageData = nullptr;
        }
    }
    const std::shared_ptr<const CoverageData>& sharedCoverageData() const noexcept
    {
        return mCoverageData;
    }
    const CoverageData* coverageDataIdentity() const noexcept
    {
        return mCoverageData ? mCoverageData.get() : mBorrowedCoverageData;
    }
    const ALMetalAttachmentPaletteRecord* skinPaletteRecord() const noexcept
    {
        return skin_palette_record ? skin_palette_record.get() : mBorrowedPaletteRecord;
    }
    // Borrowed only through synchronous encoding; capture/packet owns the
    // private CPU record. Native commands retain its copied frame-page data.
    const ALMetalBodyPaletteRecord* body_palette_record = nullptr;
    const ALMetalShadowSourceRecord* sourceRecord() const noexcept
    {
        return source_record ? source_record.get() : mBorrowedSourceRecord;
    }
    bool hasBorrowedInputs() const noexcept
    {
        return mBorrowedSourceRecord || mBorrowedPaletteRecord || mBorrowedCoverageData;
    }
    // Preparation calls this on its owner before dispatch, so overwriting
    // reusable output never releases shared ownership on a worker.
    void clearInputOwnership() noexcept
    {
        skin_palette_record.reset(); source_record.reset(); mCoverageData.reset();
        mWritableCoverageData = nullptr;
        clearBorrowedInputs();
    }
    void clearBorrowedInputs() noexcept
    {
        mBorrowedSourceRecord = nullptr; mBorrowedPaletteRecord = nullptr;
        body_palette_record = nullptr;
        mBorrowedCoverageData = nullptr;
    }
    // Only for outputs scoped to an immutable input packet. These assignments
    // perform no reference-count operations. A renderer requires source_owner
    // on the scene and retains that aggregate packet through GPU completion.
    void borrowPreparedInputs(const ALMetalShadowSourceRecord* source,
                              const ALMetalAttachmentPaletteRecord* palette,
                              const CoverageData* coverage) noexcept
    {
        mBorrowedSourceRecord = source; mBorrowedPaletteRecord = palette;
        mBorrowedCoverageData = coverage;
    }
    // Optional certified attachment pose. Raw fields must describe these exact
    // immutable bytes. Null retains the existing raw/system-avatar contract.
    std::shared_ptr<const ALMetalAttachmentPaletteRecord> skin_palette_record;
    // Legacy owned inputs remain compatible. Detached preparation borrows
    // immutable records instead; its aggregate scene owner supplies lifetime.
    std::shared_ptr<const ALMetalShadowSourceRecord> source_record;

private:
    std::shared_ptr<const CoverageData> mCoverageData;
    // Non-null only for a non-const allocation created by coverageData(). The
    // shared owner keeps it alive; uniqueness is rechecked before every write.
    CoverageData* mWritableCoverageData = nullptr;
    const ALMetalShadowSourceRecord* mBorrowedSourceRecord = nullptr;
    const ALMetalAttachmentPaletteRecord* mBorrowedPaletteRecord = nullptr;
    const CoverageData* mBorrowedCoverageData = nullptr;
};

struct ALMetalWorldVisibilityQuery;

struct ALMetalWorldSpotShadowScene
{
    // The immutable admitted packet pins native producer generations through
    // encoded/uncommitted work and actual GPU completion. The renderer retains
    // this owner once per consuming command; source prototypes never own it.
    std::shared_ptr<const void> source_owner;
    const ALMetalWorldSpotShadowBatch* batches = nullptr;
    std::size_t batch_count = 0;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    bool reverse_z = false;
    bool depth_clamp = false;
    // Bulk native direct encoding preserves ordinary GPU draw commands.
    // CPU-encoded ICBs only for eligible opaque runs of at least 2048 draws;
    // covered/body/terrain keep ordinary encoding. No GPU visibility implied.
    bool opaque_indirect_draws = false;
    bool bulk_draws = true;
    // Optional producer census. Zero source count means not supplied.
    std::uint64_t source_batch_count = 0;
    std::uint64_t early_merged_source_count = 0;
    // Read-only camera-box tests at original source-record boundaries. The
    // directional owner places these after opaque casters, before pools/alpha.
    const ALMetalWorldVisibilityQuery* visibility_queries = nullptr;
    std::size_t visibility_query_count = 0;
};

struct ALMetalWorldSimpleBatch
{
    static constexpr std::size_t max_diffuse_textures = 32;
    static constexpr std::size_t max_material_slots = 8;

    using MaterialSlots =
        std::array<ALMetalWorldMaterialSlot, max_material_slots>;
    using PBRSlots = std::array<ALMetalWorldPBRSlot, max_material_slots>;

private:
    friend class ALMetalWorldTerrainPass;
    template<class Slots>
    struct SlotStorage
    {
        static_assert(std::is_nothrow_default_constructible_v<Slots> &&
                      std::is_nothrow_copy_constructible_v<Slots> &&
                      std::is_nothrow_copy_assignable_v<Slots> &&
                      std::is_nothrow_move_constructible_v<Slots> &&
                      std::is_nothrow_move_assignable_v<Slots>);
        std::unique_ptr<Slots> authored;
        std::shared_ptr<const Slots> sealed;

        SlotStorage() noexcept = default;
        SlotStorage(const SlotStorage& other) : sealed(other.sealed)
        {
            if (!sealed && other.authored) authored = std::make_unique<Slots>(*other.authored);
        }
        SlotStorage& operator=(const SlotStorage& other)
        {
            if (this == &other) return *this;
            if (other.sealed)
            {
                authored.reset();
                sealed = other.sealed;
            }
            else
            {
                auto copy = other.authored ? std::make_unique<Slots>(*other.authored) : nullptr;
                authored = std::move(copy);
                sealed.reset();
            }
            return *this;
        }
        SlotStorage(SlotStorage&& other) noexcept : sealed(std::move(other.sealed))
        {
            // A sealed producer keeps its old authored allocation: mutable
            // references issued before sealing must remain valid on source.
            if (!sealed) authored = std::move(other.authored);
        }
        SlotStorage& operator=(SlotStorage&& other) noexcept
        {
            if (this == &other) return *this;
            if (other.sealed)
            {
                authored.reset();
                sealed = std::move(other.sealed);
            }
            else
            {
                authored = std::move(other.authored);
                sealed.reset();
            }
            return *this;
        }
        Slots& writable()
        {
            if (sealed)
            {
                // Reuse an existing producer allocation so its held mutable
                // references survive detachment. A sealed copy has no such
                // allocation and clones before changing either owner/proof.
                if (authored) *authored = *sealed;
                else authored = std::make_unique<Slots>(*sealed);
                sealed.reset();
            }
            if (!authored) authored = std::make_unique<Slots>();
            return *authored;
        }
        const Slots& read() const noexcept
        {
            static const Slots defaults;
            return sealed ? *sealed : authored ? *authored : defaults;
        }
    };

public:

    // Most draws need neither material family. Allocate authored values only
    // when a producer writes them, preserving allocation-free const defaults.
    ALMetalWorldSimpleBatch() noexcept {}

    MaterialSlots& materialSlots()
    {
        const bool detach = bool(mMaterialStorage.sealed);
        auto& slots = mMaterialStorage.writable();
        if (detach) { native_material_source.reset(); native_resource_source.reset(); }
        return slots;
    }
    const MaterialSlots& materialSlots() const noexcept
    {
        return mMaterialStorage.read();
    }
    PBRSlots& pbrSlots()
    {
        const bool detach = bool(mPBRStorage.sealed);
        auto& slots = mPBRStorage.writable();
        if (detach) { native_material_source.reset(); native_resource_source.reset(); }
        return slots;
    }
    const PBRSlots& pbrSlots() const noexcept
    {
        return mPBRStorage.read();
    }
    // Optional CPU-only publication: clone active authored values once, then
    // let immutable cached copies share them without creating GPU uniforms.
    // Allocation failure leaves authored values, aliases and proofs intact.
    bool freezeCpuSlots(std::string* error = nullptr);

    // Valid only with this batch's private sealed table identity and matching
    // scalar modes/counts. Manual or mutated batches retain ordinary packing.
    // Optional immutable terrain common inputs. Install through the factory;
    // changed common fields select the ordinary validated native path.
    std::shared_ptr<const ALMetalWorldTerrainPass> terrain_pass;
    std::shared_ptr<const ALMetalWorldMaterialSource> native_material_source;
    std::shared_ptr<const ALMetalWorldResourceSource> native_resource_source;

    // Transient render-instance identity for Temporal history. Never part of immutable material publications.
    // Zero asks the caller to use an exact resource-generation/index-range key; reused instances must change generation.
    std::uint64_t temporal_instance_id = 0;
    std::uint64_t temporal_generation = 0;
    // Captured authored/dependency epoch, not a material-proof address or a
    // cache-publication serial. In-place image updates can preserve the exact
    // native texture generation while changing the visible material contents.
    // Zero leaves independently authored fixture/capture inputs unchanged.
    std::uint64_t temporal_material_revision = 0;
    const ALMetalBuffer* vertices = nullptr;
    std::size_t position_offset = 0;
    std::size_t normal_offset = 0;
    std::size_t texcoord_offset = 0;
    std::size_t texcoord1_offset = 0;
    std::size_t texcoord2_offset = 0;
    std::size_t color_offset = 0;
    std::size_t emissive_offset = 0;
    std::size_t tangent_offset = 0;
    std::size_t weight_offset = 0;
    std::size_t cloth_offset = 0;
    std::uint32_t vertex_count = 0;
    const ALMetalBuffer* indices = nullptr;
    std::size_t index_offset = 0;
    ALMetalIndexType index_type = ALMetalIndexType::uint16;
    std::uint32_t index_count = 0;
    std::array<const ALMetalTexture*, max_diffuse_textures> diffuse_textures{};
    std::uint32_t texture_count = 0;
    const ALMetalTexture* normal_texture = nullptr;
    std::uint32_t material_slot_count = 0;
    std::uint32_t material_alpha_mode = 0;
    std::uint32_t pbr_slot_count = 0;
    // Borrowed valid C++ record; the caller pins it through adoption/encoding.
    // Only an exact attachment tuple may use its immutable publication identity.
    const ALMetalAttachmentPaletteRecord* skin_palette_record = nullptr;
    bool matchesSkinPaletteRecord() const noexcept;
    const ALMetalBodyPaletteRecord* body_palette_record = nullptr;
    bool matchesBodyPaletteRecord() const noexcept;
    const float* skin_palette = nullptr;
    std::size_t skin_palette_float_count = 0;
    std::uint32_t skin_joint_count = 0;
    bool alpha_mask = false;
    bool double_sided = false;
    bool avatar_rigid = false;
    bool avatar_skinning = false;
    // The original slow default-image bind samples its placeholder as raw
    // encoded RGB; ready avatar bakes use the sRGB view.
    bool avatar_diffuse_srgb = true;
    bool avatar_cloth = false;
    bool avatar_alpha = false;
    // Hair and skirt meshes deliberately replay the same geometry with
    // different raster/depth/color state. Preserve that draw-boundary state
    // so the native sidecar does not collapse the two-/three-pass algorithm.
    ALMetalCullMode avatar_cull_mode = ALMetalCullMode::back;
    bool avatar_depth_write = true;
    bool avatar_color_write = true;
    bool impostor = false;
    // Pins this avatar's immutable quartet until queued draws are encoded.
    std::shared_ptr<const void> impostor_texture_owner;
    // Develop > Impostors draws a white additive outline immediately before
    // this billboard. Metal has no wide-line state, so retain the live GL
    // width and expand the four billboard edges in screen space.
    bool impostor_debug_outline = false;
    float impostor_debug_line_width = 0.f;
    bool impostor_fullbright = false;
    bool impostor_shiny = false;
    bool impostor_emboss = false;
    bool water_exclusion = false;
    bool water_haze = false;
    bool water_surface = false;
    bool atmospheric_haze = false;
    bool pre_water_alpha = false;
    bool post_water_alpha = false;
    bool post_water_depth_only = false;
    bool post_water_glow = false;
    bool pre_water_fullbright = false;
    bool pre_water_simple = false;
    bool pre_water_material = false;
    bool pre_water_pbr = false;
    // Per-capture Class3 policy, never authored into an immutable prototype.
    // Stable across held atlas cells; independent of previous-pose validity.
    bool temporal_animated_alpha_filtering = false;
    bool pre_water_shadows = false;
    bool pre_water_particle = false;
    bool pre_water_alpha_writes_coverage = false;
    float pre_water_minimum_alpha = 0.004f;
    // Ordinary unskinned alpha clips in its authored position space. Rigged
    // and avatar paths retain their eye-space plane/deformation contract.
    bool source_water_clip = false;
    float source_water_plane[4]{};
    ALMetalBlendFactor pre_water_source_rgb =
        ALMetalBlendFactor::source_alpha;
    ALMetalBlendFactor pre_water_destination_rgb =
        ALMetalBlendFactor::one_minus_source_alpha;
    bool legacy_glow = false;
    bool pbr_glow = false;
    bool terrain = false;
    bool use_vertex_color = true;
    bool alpha_cutoff_bias = true;
    float alpha_cutoff = 0.f;
    float modelview_projection[16]{};
    float modelview[16]{};
    float normal_matrix[3][4]{};
    float rigged_normal_matrix[3][4]{};
    float texture_matrix[16] = {
        1.f, 0.f, 0.f, 0.f,
        0.f, 1.f, 0.f, 0.f,
        0.f, 0.f, 1.f, 0.f,
        0.f, 0.f, 0.f, 1.f,
    };
    float avatar_wind[4]{};
    float avatar_sin_wave[4]{};
    float avatar_gravity[4]{};
    float avatar_cloth_depth[4]{};
    std::array<const ALMetalTexture*, 4> impostor_textures{};
    float impostor_center[4]{};
    float impostor_left[4]{};
    float impostor_up[4]{};
    float impostor_normal_rotation[3][4]{};
    // Fetched terrain snapshots pin wrappers while queued and through GPU work.
    std::shared_ptr<const void> terrain_texture_owner;
    std::array<bool, 4> terrain_diffuse_srgb{{true, true, true, true}};
    std::array<bool, 4> terrain_emissive_srgb{{true, true, true, true}};
    bool terrain_blend_wrap = false;
    bool terrain_overlay_wrap = false;
    bool terrain_overlay_srgb = true;
    const ALMetalTexture* terrain_height_texture = nullptr;
    const ALMetalTexture* terrain_composition_texture = nullptr;
    const ALMetalTexture* terrain_alpha_ramp_texture = nullptr;
    const ALMetalTexture* terrain_paint_texture = nullptr;
    const ALMetalTexture* terrain_parcel_overlay_texture = nullptr;
    std::uint16_t terrain_tessellation_factors[6]{};
    float terrain_modelview[16]{};
    float terrain_grid_scale = 1.f;
    float terrain_region_scale = 256.f;
    float terrain_detail_scale = 1.f / 12.f;
    float terrain_detail_phase[2]{};
    float terrain_triplanar_blend = 8.f;
    float terrain_uv_transform[4][4]{};
    float terrain_uv_offset[4][2]{};
    float terrain_normal_axes[4][4]{};
    float terrain_hex_fraction[8][4]{};
    std::int32_t terrain_hex_base[8][4]{};
    std::int32_t terrain_pbr_detail = -4;
    std::uint32_t terrain_paint_type = 0;
    bool terrain_smoothing = false;
    bool terrain_triplanar = true;
    bool terrain_hex = false;
    bool terrain_pbr = false;
    bool terrain_flat_normals = false;
    bool terrain_tessellation_pinned = false;

private:
    // Publication clones the authored value. Previously returned
    // mutable references on the original prototype retain their storage.
    // Sealed copies/moves share only the immutable snapshot; first mutable
    // access reconstructs private authored values and detaches the proof.
    SlotStorage<MaterialSlots> mMaterialStorage;
    SlotStorage<PBRSlots> mPBRStorage;
    friend class ALMetalWorldMaterialSource;
};

static_assert(std::is_nothrow_move_constructible_v<ALMetalWorldSimpleBatch> &&
              std::is_nothrow_move_assignable_v<ALMetalWorldSimpleBatch>);

inline float alMetalWorldMaterialMipBias(const ALMetalWorldSimpleBatch& batch, float base) noexcept
{
    // Remove only Temporal's additional -1, retaining the scale's ordinary bias.
    return batch.temporal_animated_alpha_filtering && base <= -1.f ? base + 1.f : base;
}

// Immutable stable G-buffer material uniforms, shared across main/probe views.
// Publication leaves the prototype unchanged on failure and seals/installs
// native_material_source only after every required native buffer succeeds.
class ALMetalWorldMaterialSource final
{
public:
    static std::shared_ptr<const ALMetalWorldMaterialSource> publish(
        const ALMetalDevice&, ALMetalWorldSimpleBatch& mutable_prototype,
        ALMetalWorldMaterialDataCache&, std::string* error = nullptr);
    ~ALMetalWorldMaterialSource();
    bool matches(const ALMetalWorldSimpleBatch&) const noexcept;
    std::shared_ptr<const ALMetalBuffer> materialLease() const noexcept;
    // The existing PBR ABI carries the normal-target format in config[2].
    // Both immutable variants are published once; account both leases.
    std::shared_ptr<const ALMetalBuffer> pbrLease(bool normal_hdr = false) const noexcept;
private:
    struct Impl;
    explicit ALMetalWorldMaterialSource(std::unique_ptr<Impl>);
    std::unique_ptr<Impl> mImpl;
};

// Legacy edit-face and touch highlights are rendered after the ordered world
// geometry and before display post-processing. They sample one authored UV
// channel through the live texture matrix, multiply by the uniform highlight
// colour and alpha-blend against retained world colour with read-only depth.
struct ALMetalWorldHighlightBatch
{
    const ALMetalBuffer* vertices = nullptr;
    std::size_t position_offset = 0;
    std::size_t texcoord_offset = 0;
    std::size_t weight_offset = 0;
    std::uint32_t vertex_count = 0;
    const ALMetalBuffer* indices = nullptr;
    std::size_t index_offset = 0;
    ALMetalIndexType index_type = ALMetalIndexType::uint16;
    std::uint32_t index_count = 0;
    const ALMetalTexture* texture = nullptr;
    const float* skin_palette = nullptr;
    std::size_t skin_palette_float_count = 0;
    std::uint32_t skin_joint_count = 0;
    float modelview_projection[16]{};
    float texture_matrix[16] = {
        1.f, 0.f, 0.f, 0.f,
        0.f, 1.f, 0.f, 0.f,
        0.f, 0.f, 1.f, 0.f,
        0.f, 0.f, 0.f, 1.f,
    };
    float color[4]{};
    bool write_alpha = true;
};

// Developer "Show Updates to Objects" markers are emitted as immediate-mode
// eight-pixel points after all retained world geometry. Their streamed world
// position and color are small enough to retain directly; the renderer keeps
// the live camera transform separate so the batch matches the gUIProgram draw
// without manufacturing an LLVertexBuffer.
struct ALMetalWorldDebugBlip
{
    float position[4] = {0.f, 0.f, 0.f, 1.f};
    float color[4] = {1.f, 1.f, 1.f, 1.f};
};

// Develop > Wind Vectors is a fixed simulator lattice of one-pixel green
// points and red line segments. Its immediate-mode GL owner has the same
// position/color payload as an object-update blip, but uses the ambient
// read/write world depth state and a one-pixel raster footprint.
using ALMetalWorldWindVectorVertex = ALMetalWorldDebugBlip;

// Develop > Agent Target draws four translucent axis crosshairs for the self
// avatar. Each crosshair is six immediate-mode line vertices. The streamed
// position/color layout is shared with the other compact developer overlays;
// unlike Wind Vectors, this owner alpha-blends over the scene while retaining
// the same ambient read/write world depth convention. Scene alpha remains
// untouched.
using ALMetalWorldAgentTargetVertex = ALMetalWorldDebugBlip;

// Develop > Collision Skeleton draws each avatar collision volume as two
// source-ordered line/sphere pairs: a full-size colored shell followed by a
// small white centre dot. The visible pass writes ambient world depth; the
// occluded pass uses the complementary read-only depth comparison. Capturing
// both live transforms avoids reconstructing LLRender's matrix order here.
struct ALMetalWorldAvatarVolumeBatch
{
    float line_modelview_projection[16]{};
    float sphere_modelview_projection[16]{};
    float end[4] = {0.f, 0.f, 0.f, 1.f};
    float visible_color[4] = {1.f, 1.f, 1.f, 1.f};
    float occluded_color[4] = {1.f, 1.f, 1.f, 1.f};
    float sphere_scale = 1.f;
    std::uint64_t order = 0;
};

// Develop > Joints reuses the same visible/occluded line-and-sphere helper for
// every skeleton segment, then appends generated outlines for rigged joint and
// attachment-face bounds. One ordered record stream preserves the exact
// per-avatar source order without retaining immediate-mode box vertices.
enum class ALMetalWorldAvatarJointKind : std::uint32_t
{
    segment = 0,
    joint_bounds = 1,
    attachment_bounds = 2,
};

struct ALMetalWorldAvatarJointBatch
{
    ALMetalWorldAvatarJointKind kind =
        ALMetalWorldAvatarJointKind::segment;
    float line_modelview_projection[16]{};
    float sphere_modelview_projection[16]{};
    float end[4] = {0.f, 0.f, 0.f, 1.f};
    float visible_color[4] = {1.f, 1.f, 1.f, 1.f};
    float occluded_color[4] = {1.f, 1.f, 1.f, 1.f};
    float sphere_scale = 1.f;
    float center[4] = {0.f, 0.f, 0.f, 1.f};
    float half_extent[4]{};
    std::uint64_t order = 0;
};

// Develop > Bounding Boxes emits one generated 12-edge outline for each
// non-empty spatial group's object bounds, each volume face and every
// drawable. The exact live MVP retains region/bridge-local coordinates. Most
// outlines are one pixel, while active drawables pulse between one and five
// pixels and therefore require explicit screen-space expansion in Metal.
struct ALMetalWorldBoundingBoxBatch
{
    float modelview_projection[16]{};
    float center[4] = {0.f, 0.f, 0.f, 1.f};
    float half_extent[4]{};
    float color[4] = {1.f, 1.f, 1.f, 1.f};
    float line_width = 1.f;
    std::uint64_t order = 0;
};

// Develop > Raycast walks every volume-octree branch intersected by the live
// cursor ray, then annotates the selected object/avatar. Immediate-mode source
// triangles are retained as explicit line pairs so Metal can reproduce both
// the one-pixel hidden pass and the three-pixel visible pass.
enum class ALMetalWorldRaycastKind : std::uint32_t
{
    branch_outline,
    hidden_outline,
    hidden_triangles,
    visible_triangles,
    hit_axis_box,
    hit_bounds,
};

struct ALMetalWorldRaycastVertex
{
    float position[4] = {0.f, 0.f, 0.f, 1.f};
};

struct ALMetalWorldRaycastBatch
{
    ALMetalWorldRaycastKind kind =
        ALMetalWorldRaycastKind::branch_outline;
    std::uint32_t first_vertex = 0;
    std::uint32_t vertex_count = 0;
    float modelview_projection[16]{};
    float center[4] = {0.f, 0.f, 0.f, 1.f};
    float half_extent[4]{};
    float color[4] = {1.f, 1.f, 1.f, 1.f};
    float line_width = 1.f;
    std::uint64_t order = 0;
};

struct ALMetalWorldRaycastParticle
{
    float modelview_projection[16]{};
    float center[4] = {0.f, 0.f, 0.f, 1.f};
    float half_extent[4] = {0.1f, 0.1f, 0.1f, 0.f};
};

// Develop > Occlusion first draws every visible, non-occluded group's retained
// geometry as back-face-culled wire under complementary read-only depth. It
// later annotates selected groups with filled, magenta bounds. Keeping both in
// one ordered stream preserves the split source owners without copying buffers.
enum class ALMetalWorldOcclusionKind : std::uint32_t
{
    xray_geometry,
    selected_bounds,
};

struct ALMetalWorldOcclusionBatch
{
    ALMetalWorldOcclusionKind kind =
        ALMetalWorldOcclusionKind::xray_geometry;
    const ALMetalBuffer* vertices = nullptr;
    std::size_t position_offset = 0;
    std::uint32_t vertex_count = 0;
    const ALMetalBuffer* indices = nullptr;
    std::size_t index_offset = 0;
    ALMetalIndexType index_type = ALMetalIndexType::uint16;
    std::uint32_t index_count = 0;
    std::uint64_t order = 0;
    float modelview_projection[16]{};
    float center[4] = {0.f, 0.f, 0.f, 1.f};
    float half_extent[4]{};
};

// Develop > Octree draws a short-lived rebuild flash with depth disabled and
// additive blending, followed by the ordinary cyan spatial-group outline.
// Flash geometry can be static or object-skinned; the first face of the
// drawable owns the same palette for every emitted face as the source path.
enum class ALMetalWorldOctreeKind : std::uint32_t
{
    flash_bounds,
    flash_geometry,
    group_outline,
};

struct ALMetalWorldOctreeBatch
{
    ALMetalWorldOctreeKind kind =
        ALMetalWorldOctreeKind::group_outline;
    const ALMetalBuffer* vertices = nullptr;
    std::size_t position_offset = 0;
    std::size_t weight_offset = 0;
    std::uint32_t vertex_count = 0;
    const ALMetalBuffer* indices = nullptr;
    std::size_t index_offset = 0;
    ALMetalIndexType index_type = ALMetalIndexType::uint16;
    std::uint32_t index_count = 0;
    const float* skin_palette = nullptr;
    std::size_t skin_palette_float_count = 0;
    std::uint32_t skin_joint_count = 0;
    std::uint64_t order = 0;
    float modelview_projection[16]{};
    float center[4] = {0.f, 0.f, 0.f, 1.f};
    float half_extent[4]{};
    float color[4]{};
    float line_width = 1.f;
};

// Develop > Physics Shapes is emitted after the ordinary render-debug walk as
// three complete passes: unoffset depth-only triangles, alpha-blended fill,
// then three-pixel polygon/line wire pushed behind the fill. CPU-owned debug
// vertices keep generated meshes, convex hulls and fallback boxes under one
// explicit contract without retaining transient decomposition storage.
enum class ALMetalWorldPhysicsShapePass : std::uint32_t
{
    depth_fill,
    color_fill,
    color_wire,
};

struct ALMetalWorldPhysicsShapeVertex
{
    float position[4] = {0.f, 0.f, 0.f, 1.f};
};

struct ALMetalWorldPhysicsShapeBatch
{
    ALMetalWorldPhysicsShapePass pass =
        ALMetalWorldPhysicsShapePass::depth_fill;
    std::uint32_t first_vertex = 0;
    std::uint32_t vertex_count = 0;
    bool wide_lines = false;
    bool triangle_wire = false;
    bool polygon_offset = false;
    bool cull_back = false;
    std::uint64_t order = 0;
    float modelview_projection[16]{};
    float color[4]{};
};

// Develop > Normals has two source paths. LLVOVolume faces generate explicit
// CPU normal/tangent line pairs after applying the source inverse-scale rule;
// non-volume drawables retain their indexed position/normal/tangent buffers
// and expand one line per triangle-index occurrence in the vertex shader.
enum class ALMetalWorldNormalKind : std::uint32_t
{
    explicit_lines,
    indexed_geometry,
};

struct ALMetalWorldNormalVertex
{
    float position[4] = {0.f, 0.f, 0.f, 1.f};
};

struct ALMetalWorldNormalBatch
{
    ALMetalWorldNormalKind kind =
        ALMetalWorldNormalKind::explicit_lines;
    std::uint32_t first_vertex = 0;
    std::uint32_t line_vertex_count = 0;
    const ALMetalBuffer* vertices = nullptr;
    std::size_t position_offset = 0;
    std::size_t normal_offset = 0;
    std::size_t tangent_offset = 0;
    std::uint32_t vertex_count = 0;
    const ALMetalBuffer* indices = nullptr;
    std::size_t index_offset = 0;
    ALMetalIndexType index_type = ALMetalIndexType::uint16;
    std::uint32_t index_count = 0;
    bool with_tangents = false;
    std::uint64_t order = 0;
    float modelview_projection[16]{};
    float modelview[16]{};
    float projection[16]{};
    float color[4]{};
    float draw_length = 0.f;
};

// Develop > Points emits one opaque white, one-pixel point at every valid
// drawable face centre. World traversal can switch transforms at spatial-
// bridge boundaries and can interleave the self-avatar Agent Target owner, so
// each contiguous point batch retains both its transform and traversal order.
using ALMetalWorldDebugPointVertex = ALMetalWorldDebugBlip;
using ALMetalWorldReflectionProbeLinkVertex = ALMetalWorldDebugBlip;
using ALMetalWorldShadowFrustumVertex = ALMetalWorldDebugBlip;

struct ALMetalWorldDebugPointBatch
{
    std::uint32_t first_vertex = 0;
    std::uint32_t vertex_count = 0;
    std::uint64_t order = 0;
    float modelview_projection[16]{};
};

// Develop > Shadow Frusta is one centralized debug owner. The first four
// cascades always emit an optional eight-pixel point cloud, an extent box and
// a 12-edge frustum outline. A non-empty point cloud also enables the matching
// translucent volume from shadow cameras four through seven. Batch kinds make
// that conditional source topology independently verifiable before encoding.
enum class ALMetalWorldShadowFrustumKind : std::uint32_t
{
    cascade_points = 0,
    cascade_extent = 1,
    cascade_outline = 2,
    volume_sides = 3,
    volume_near = 4,
    volume_far = 5,
};

struct ALMetalWorldShadowFrustumBatch
{
    std::uint32_t first_vertex = 0;
    std::uint32_t vertex_count = 0;
    std::uint32_t cascade = 0;
    ALMetalWorldShadowFrustumKind kind =
        ALMetalWorldShadowFrustumKind::cascade_points;
};

// Develop > Texture Anim replays every visible draw-info triangle whose
// texture matrix is live under gDebugProgram's fixed translucent-yellow
// uniform. The source shader consumes positions only, including for draw infos
// that carry avatar metadata, so this record deliberately has no texture,
// color, normal or skin-palette dependency.
struct ALMetalWorldTextureAnimBatch
{
    const ALMetalBuffer* vertices = nullptr;
    std::size_t position_offset = 0;
    std::uint32_t vertex_count = 0;
    const ALMetalBuffer* indices = nullptr;
    std::size_t index_offset = 0;
    ALMetalIndexType index_type = ALMetalIndexType::uint16;
    std::uint32_t index_count = 0;
    std::uint64_t order = 0;
    float modelview_projection[16]{};
};

// Develop > Update Type replays every drawable face under the fixed color for
// its last simulator update class. Like Texture Anim, the source owner keeps
// gDebugProgram's position-only, non-rigged contract bound.
struct ALMetalWorldUpdateTypeBatch
{
    const ALMetalBuffer* vertices = nullptr;
    std::size_t position_offset = 0;
    std::uint32_t vertex_count = 0;
    const ALMetalBuffer* indices = nullptr;
    std::size_t index_offset = 0;
    ALMetalIndexType index_type = ALMetalIndexType::uint16;
    std::uint32_t index_count = 0;
    std::uint64_t order = 0;
    float modelview_projection[16]{};
    float color[4]{};
};

// Develop > Texel Density kept gDebugProgram bound. That production shader
// consumes only position and the current uniform color: the checkerboard
// binding and texture matrix selected by current/desired/full were not shader
// inputs. Retain the exact visible indexed overlay without preserving those
// GL-only mutations or adding an invented sampled-texture path.
struct ALMetalWorldTexelDensityBatch
{
    const ALMetalBuffer* vertices = nullptr;
    std::size_t position_offset = 0;
    std::uint32_t vertex_count = 0;
    const ALMetalBuffer* indices = nullptr;
    std::size_t index_offset = 0;
    ALMetalIndexType index_type = ALMetalIndexType::uint16;
    std::uint32_t index_count = 0;
    std::uint64_t order = 0;
    float modelview_projection[16]{};
    float color[4]{};
};

// Develop > Batch Size replays every draw-info triangle with the stable hash
// colour produced by LLDrawInfo::getDebugColor(). Unlike the adjacent
// position-only overlays, avatar draw infos bind gDebugProgram's rigged
// variant and upload their object-skin palette. The source also applies the
// semantic polygon offset (-1 factor, +1 unit), represented by the owner
// rather than inferred from neighboring debug draws.
struct ALMetalWorldBatchSizeBatch
{
    const ALMetalBuffer* vertices = nullptr;
    std::size_t position_offset = 0;
    std::size_t weight_offset = 0;
    std::uint32_t vertex_count = 0;
    const ALMetalBuffer* indices = nullptr;
    std::size_t index_offset = 0;
    ALMetalIndexType index_type = ALMetalIndexType::uint16;
    std::uint32_t index_count = 0;
    const float* skin_palette = nullptr;
    std::size_t skin_palette_float_count = 0;
    std::uint32_t skin_joint_count = 0;
    std::uint64_t order = 0;
    float modelview_projection[16]{};
    float color[4]{};
};

// Develop > Lights draws every light drawable's existing face triangles in
// translucent cyan, then emits two generated box outlines. The white spatial
// bounds disable the depth test while retaining depth writes; the yellow
// light-radius bounds restore the ambient read/write LEQUAL convention. One
// ordered record type keeps those three source emissions exact without
// manufacturing retained vertex buffers for the two boxes.
enum class ALMetalWorldLightDebugKind : std::uint32_t
{
    triangles = 0,
    spatial_bounds = 1,
    radius_bounds = 2,
};

struct ALMetalWorldLightDebugBatch
{
    ALMetalWorldLightDebugKind kind =
        ALMetalWorldLightDebugKind::triangles;
    const ALMetalBuffer* vertices = nullptr;
    std::size_t position_offset = 0;
    std::uint32_t vertex_count = 0;
    const ALMetalBuffer* indices = nullptr;
    std::size_t index_offset = 0;
    ALMetalIndexType index_type = ALMetalIndexType::uint16;
    std::uint32_t index_count = 0;
    std::uint64_t order = 0;
    float modelview_projection[16]{};
    float center[4] = {0.f, 0.f, 0.f, 1.f};
    float half_extent[4]{};
    float color[4]{};
};

// Develop > Composition is a fixed 261-by-261 point grid. X/Y and the
// interior-blue/border-red classification are derived from vertex_id in MSL;
// only the live composition height needs to cross the CPU/GPU boundary.
constexpr std::uint32_t AL_METAL_COMPOSITION_DEBUG_EDGE = 261;
constexpr std::size_t AL_METAL_COMPOSITION_DEBUG_POINT_COUNT =
    static_cast<std::size_t>(AL_METAL_COMPOSITION_DEBUG_EDGE) *
    AL_METAL_COMPOSITION_DEBUG_EDGE;

// One axis-aligned column in the developer far-plane projection overlay. The
// native vertex stage expands these retained center/half-extent records into
// the same 12 triangles as the immediate GL owner. Columns are ordered with
// all nearer (orange) records first, followed by farther (cyan) records, so a
// private depth attachment proves projection reach and ordering before the
// overlay is composited over the scene.
struct alignas(16) ALMetalWorldFarPlaneOverlayColumn
{
    float center[4] = {0.f, 0.f, 0.f, 1.f};
    float half_extent[4] = {0.f, 0.f, 0.f, 0.f};
    float color[4] = {1.f, 1.f, 1.f, 1.f};
};

// A retained equivalent of the original viewer's camera-facing occlusion
// cube fan. batch_offset places the query at the exact point in the opaque
// G-buffer or shadow stream where the GL traversal issued it. fan_count is one for the
// camera-facing fan and two (fan 0 plus fan 7) only for the legacy invalid-
// camera fallback that draws the complete box.
struct alignas(16) ALMetalWorldVisibilityQuery
{
    float modelview_projection[16]{};
    float center[4] = {0.f, 0.f, 0.f, 1.f};
    float half_extent[4]{};
    std::size_t batch_offset = 0;
    std::uint32_t fan = 0;
    std::uint32_t fan_count = 1;
    std::uint32_t count_samples = 0;
};

struct ALMetalWorldGBufferScene
{
    float temporal_jitter_pixels[2]{};

    // Per-view material sampling only; cached material/source packets remain immutable. Zero for independent
    // probe/shadow/capture views. Main alpha color and depth-only draws consume this same policy.
    float material_mip_bias = 0.f;
    // Production scalar/coarse CPU routing over published source facts.
    bool source_routing = false;
    // Immutable producer-generation leases for borrowed batch resources.
    // Each consuming command retains this aggregate until actual completion
    // or uncommitted abandonment, independently of any submission-scope credit.
    std::shared_ptr<const void> source_owner;
    // Immutable CPU source descriptions are needed only through validation,
    // preparation and encoding. Commands retain source_owner (native tuples)
    // separately; they must not retain this CPU description graph.
    std::shared_ptr<const void> cpu_source_owner;
    // Selected star attachment is black before opaque geometry; -1 keeps ordinary clear.
    std::int32_t sky_star_attachment = -1;
    const ALMetalWorldSimpleBatch* batches = nullptr;
    std::size_t batch_count = 0;
    // Raw storage remains contiguous. A compact view optionally supplies one
    // exact ordered permutation of raw batches and immutable source refs.
    const ALMetalWorldSourceReference* references = nullptr;
    std::size_t reference_count = 0;
    const ALMetalWorldDrawIndex* draw_order = nullptr;
    std::size_t draw_order_count = 0;
    // Ordered insertions into the raw/reference permutation. Each private
    // certificate owns immutable ordinary material source facts; one copied
    // transform applies to the complete group, with fixed UVs per source.
    const ALMetalWorldSourceCohortView* cohorts = nullptr;
    std::size_t cohort_count = 0;
    std::size_t drawCount() const noexcept;
    // Requires validated storage/order and an index smaller than drawCount().
    ALMetalWorldDraw draw(std::size_t index) const noexcept;
    const ALMetalWorldVisibilityQuery* visibility_queries = nullptr;
    std::size_t visibility_query_count = 0;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    // Optional retained destination supplied by the resource plan. The
    // renderer accepts it only when all four color attachments plus depth
    // exactly match this scene, then creates a borrowed wrapper instead of
    // allocating a second physical G-buffer.
    const ALMetalRenderTarget* destination = nullptr;
    bool normal_hdr = false;
    bool hdr = false;
    bool reverse_z = false;
    bool stamp_opaque_coverage = false;
    // Optional original-viewer stamp policy. Borrowed RGBA is copied while
    // encoding; commands never retain this CPU pointer. Null preserves RGB.
    const float* opaque_coverage_fill = nullptr;
    // Window depth in Metal's [0,1] convention. Absent keeps the existing
    // exact-far coverage contract (forward 1, reverse 0).
    std::optional<float> opaque_coverage_depth;
    bool wireframe = false;
    // Eye-space plane used by the authoritative GLSL MIRROR_CLIP variants.
    // Native G-buffer vertices emit the matching Metal clip distance only
    // for hero-mirror cube faces; ordinary world and impostor scenes leave
    // the positive default plane disabled.
    float mirror_clip_plane[4] = {0.f, 0.f, 0.f, 1.f};
    bool mirror_clip = false;
    const ALMetalWorldReflectionProbes* reflection_probes = nullptr;
    const ALMetalWorldHeroProbe* hero_probe = nullptr;
    const ALMetalWorldScreenSpaceReflections* screen_space_reflections = nullptr;
    const ALMetalWorldLegacyAlphaLighting* legacy_alpha_lighting = nullptr;
    const ALMetalWorldDirectionalShadows* directional_shadows = nullptr;
    float clear_color[4] = {1.f, 0.f, 1.f, 1.f};
    // Optional current-camera projection for exact-eye forward consumers in
    // compositeImpostorPostDeferred. Unsupported/absent inputs stay generic.
    float forward_probe_projection[16]{};
    bool forward_probe_projection_valid = false;
};

struct ALMetalWorldSourceRoutingStats
{
    // Conservative CPU route classifications; actual rejections are separate.
    std::uint64_t cohorts=0, scalar=0, cpu=0;
};

struct ALMetalWorldCohortStats
{
    // Successfully encoded/accepted direct G-buffer work, not GPU completion.
    std::uint64_t views=0,groups=0,draws=0;
    // All ordinary scalar common builds, including raw controls; recipe reads
    // and omitted builds count only private cohort rows. Accepted encoding
    // only, independently of native GPU-range reuse and final completion.
    std::uint64_t scalar_common_builds=0,scalar_recipe_reads=0,scalar_common_reuses=0;
};

struct alignas(16) ALMetalWorldLocalLight
{
    // Eye-space centre in xyz, GL deferred radius in w.
    float position_radius[4]{};
    // Linear RGB after global/fade scaling, deferred falloff in w.
    float color_falloff[4]{};
    // Metal viewport-space x/y/width/height for a camera-outside light.
    // Full-screen lights do not consume this field.
    std::uint32_t screen_rect[4]{};
};

struct ALMetalWorldLocalLightingScene
{
    const ALMetalRenderTarget* gbuffer = nullptr;
    const ALMetalWorldLocalLight* lights = nullptr;
    std::size_t light_count = 0;
    // Shared upper bound for ordinary + projector additive draws in this
    // scene. Zero reserves an equal budget for each family's isolated callers.
    std::size_t additive_pass_count = 0;
    // The original renderer draws camera-outside lights as individual volume
    // draws, then batches only camera-inside lights into full-screen passes.
    // The bounded lights occupy the first entries in lights.
    std::size_t bounded_light_count = 0;
    float inverse_projection[16]{};
    float specular_exponent = 128.f;
    bool reverse_z = false;
    bool hdr = false;
    bool classic_mode = false;
};

struct alignas(16) ALMetalWorldProjectorLight
{
    const ALMetalTexture* cookie_texture = nullptr;
    // Eye-space centre in xyz, GL deferred radius in w.
    float position_radius[4]{};
    // Linear RGB after global/fade scaling, deferred falloff in w.
    float color_falloff[4]{};
    // Eye space to the projector's forward texture space.
    float projector_matrix[16]{};
    // xyz = emitting plane point, w = projector ambiance.
    float projector_plane[4]{};
    // xyz = emitting plane normal, w = finite nonzero signed far-minus-near range.
    float projector_normal[4]{};
    // xyz = projector origin, w = focus distance.
    float projector_origin[4]{};
    // x = cookie LOD range, y = shadow fade.
    float sampling[4]{};
    // -1 = unshadowed, otherwise the raw spot-shadow array slice.
    std::int32_t shadow_channel = -1;
    // Metal viewport-space x/y/width/height. The all-zero default preserves
    // full-target shading for isolated callers and camera-inside cases.
    // Production supplies a conservative projected light-volume bound so a
    // projector does not shade unrelated screen tiles.
    std::uint32_t screen_rect[4]{};
};

// Main-view encoded operations, not GPU completion or elapsed time. The frame
// witness prevents later probe/hero work from replacing a profiled main result.
struct ALMetalProjectorBatchingStats
{
    std::uint64_t frame_index = 0;
    bool requested = false;
    bool active = false;
    std::uint32_t target_width = 0, target_height = 0;
    std::uint32_t maximum_lights_in_batch = 0;
    std::uint64_t batch_draws = 0, batched_lights = 0, scalar_draws = 0;
    std::uint64_t shadowed_scalar_draws = 0;
    // Hits reuse completed array STORAGE; cookie contents are refreshed every
    // invocation because a legal texture upload need not issue a generation.
    std::uint64_t array_cache_hits = 0, array_copies = 0, declined_groups = 0;
};

struct ALMetalWorldProjectorLightingScene
{
    const ALMetalRenderTarget* gbuffer = nullptr;
    const ALMetalWorldProjectorLight* lights = nullptr;
    std::size_t light_count = 0;
    // Shared upper bound for ordinary + projector additive draws in this
    // scene. Zero reserves an equal budget for each family's isolated callers.
    std::size_t additive_pass_count = 0;
    // Two raw spot-shadow depth slices plus the exact matrix/filter block.
    // The raw maps remain a migration input while Metal owns filtering.
    // Null is valid only when every light is unshadowed.
    const ALMetalWorldDirectionalShadows* projector_shadows = nullptr;
    float inverse_projection[16]{};
    float specular_exponent = 128.f;
    bool reverse_z = false;
    bool hdr = false;
    bool normal_hdr = false;
    bool classic_mode = false;
    bool batch_unshadowed_projectors = false;
    bool ordinary_main_view = false;
    std::uint64_t diagnostic_frame = 0;
};

// The native water-exclusion fragment needs the live height field and
// eye-to-agent transform. The cell map is the persistent Metal mirror of
// ALWaterSurface's RG32F height/flag texture.
struct ALMetalWorldWaterExclusionSurface
{
    const ALMetalTexture* cell_map = nullptr;
    float eye_to_agent[16]{};
    // xy = cell square origin, z = cell width, w = cells per side.
    float cell_square[4]{};
    // xyz = camera position in agent space, w = default water height.
    float camera_default_height[4]{};
};

struct ALMetalWorldWaterFieldDraw
{
    std::uint32_t part = 0;
    std::uint32_t vertex_count = 0;
    std::uint32_t instance_count = 0;
    bool triangle_strip = false;
};

// The exact procedural water field and fog inputs consumed by the native
// water-haze pipelines. Above water, the field is depth-tested and masked by
// the native exclusion stencil. Underwater, only the matrices, plane and fog
// terms are used by a full-screen triangle.
struct ALMetalWorldWaterHaze
{
    const ALMetalTexture* cell_map = nullptr;
    float modelview_projection[16]{};
    float inverse_projection[16]{};
    // xy = cell square origin, z = cell width, w = cells per side.
    float cell_square[4]{};
    // x = default height; the remaining elements are reserved.
    float default_height[4]{};
    // x = square half-size, y = ring count, z = rim, w = draw void.
    float rings[4]{};
    float water_plane[4]{};
    // RGB is the same display-encoded waterFogColor converted by the shader.
    float fog_color[4]{};
    // x = waterFogKS, y = waterFogDensity.
    float fog[4]{};
    std::array<ALMetalWorldWaterFieldDraw, 4> draws{};
    std::uint32_t draw_count = 0;
    bool above_water = false;
};

// The water-surface subset consumes the same exact procedural field as the
// haze pass plus the live normal-map phase, optical and lighting inputs.
// The renderer snapshots its retained color (and, above water, depth)
// immediately before this marker so transparent water never samples an
// attachment it is writing. With waves, the field omits the patch rectangle
// and adds its fringe; one packed half-factor record drives each native quad
// patch before the remaining field is drawn.
struct ALMetalWorldWaterSurface
{
    constexpr std::uint32_t expectedFieldDrawCount() const noexcept
    {
        // The flat field has three draw groups. Tessellated water adds the
        // wave-patch group while retaining those three groups around it.
        return waves ? 4u : 3u;
    }

    ALMetalWorldWaterHaze field;
    std::array<const ALMetalTexture*, 2> normal_maps{};
    std::array<const ALMetalTexture*, 2> height_maps{};
    float modelview[16]{};
    // Three vec4-strided columns, matching the live GLSL normal matrix.
    float normal_matrix[3][4]{};
    // The probe-disabled GL water path rotates reflected eye-space vectors
    // into the current legacy sky cube with env_mat. These are the same
    // three padded columns captured from the live modelview.
    float environment_matrix[3][4] = {
        {1.f, 0.f, 0.f, 0.f},
        {0.f, 1.f, 0.f, 0.f},
        {0.f, 0.f, 1.f, 0.f},
    };
    // xyz = camera in agent space.
    float eye_position[4]{};
    float big_phase[4]{};
    float little_phase[4]{};
    float sweep_phase[4]{};
    // x = wave-coordinate clamp, y = infinite-projection edge fade.
    float water_far[4]{};
    float map_mean[4]{};
    float lattice_fraction[4]{};
    std::int32_t lattice_base[4]{};
    // xyz = authored layer normal scales, w = glint roughness.
    float normal_scale_glint[4]{};
    // x = Fresnel scale, y = Fresnel offset,
    // z = reflection/refraction perceptual roughness.
    float optics[4]{};
    // xy = field rim low, zw = field rim high.
    float rim[4]{};
    // xyz = exact agent-space light direction used by waterF.glsl.
    float light_direction[4]{};
    // x = normal-map blend, y = refraction scale, z = exclusion distortion,
    // w = water-hextile mode (0..2).
    float parameters[4]{};
    // xyz = the main camera used to lay out the waves, w = tessellation
    // density. x = reach, y = maximum displacement, zw = map amplitudes.
    float wave_eye_density[4]{};
    float wave_reach_amplitude[4]{};
    std::int32_t patch_rect[4]{};
    std::int32_t patch_order[4]{};
    std::uint32_t patch_count = 0;
    std::vector<std::uint16_t> tessellation_factors;
    bool waves = false;
    // Cull wave patches against a Metal pyramid built from the exact retained
    // pre-water depth. This is independent of the transitional GL pyramid.
    bool wave_occlusion = false;
    bool underwater = true;
    bool refracts = false;
    bool has_excluded_surface = false;
    bool uses_shadows = false;
    // Original RenderWaterMipNormal selects AnisoWrap or PointWrap for both
    // normal maps, independently of the wave height-map vertex sampler.
    bool normal_maps_mipped = true;
};

// The shared environment subset used by post-deferred transparent geometry.
// These values are copied from the same live Environment block and loose sky
// uniforms as the GLSL alpha programs; no settings are reinterpreted by the
// renderer. The first native family is fogged fullbright pre-water alpha, and
// the contract is deliberately broad enough for the lit alpha families that
// follow it.
struct alignas(16) ALMetalWorldAlphaEnvironment
{
    float water_plane[4]{};
    // Three vec4-strided columns, matching EnvironmentUBOData::eyeToSky.
    float eye_to_sky[3][4]{};
    float haze_extinction[4]{};
    // xyz = glow, w = maximum haze-layer height.
    float glow_max_y[4]{};
    float haze_additive[4]{};
    float haze_additive_glow[4]{};
    // RGB is already linear, copied from waterFogColorLinear.
    float water_fog_color[4]{};
    // xyz = active sun/moon direction in eye space.
    float light_direction[4]{};
    // Packed Environment-block lighting terms. The .w components of the
    // first two carry sky_sunlight_scale and sky_ambient_scale.
    float atmos_sunlit[4]{};
    float atmos_sunlit_linear[4]{};
    float atmos_amblit[4]{};
    // x = density multiplier, y = distance multiplier,
    // z = sun/moon glow factor, w = deferred sky HDR scale.
    float atmospheric[4]{};
    // x = waterFogKS, y = waterFogDensity,
    // z = waterSign for this alpha pool. The renderer injects the current
    // draw's minimum-alpha threshold into w before binding this block.
    float water_fog[4]{};
    // The probe-disabled GL forward paths rotate reflected eye-space
    // vectors into the current legacy sky cube with env_mat. These are the
    // same vec4-strided columns used by the base-light and water owners.
    float environment_matrix[3][4] = {
        {1.f, 0.f, 0.f, 0.f},
        {0.f, 1.f, 0.f, 0.f},
        {0.f, 0.f, 1.f, 0.f},
    };
    // x = reflection_probe_ambiance.
    float environment[4]{};
    // x = legacy sky-cube environment instead of reflection probes.
    std::uint32_t environment_config[4]{};
    // Frozen with water_plane from the same authoritative height selection.
    float agent_water_plane[4]{};
    // Renderer-owned analytic device depth at native pixel centers for exact
    // water-plane contacts; xyz are pixel coefficients, w enables the rule.
    float contact_depth_plane[4]{};
};

// The full-screen deferred atmospheric pass that follows water above the
// surface and precedes it below the surface. The Environment payload remains
// shared with transparent geometry so the same live atmospheric equations are
// used by both owners.
struct alignas(16) ALMetalWorldAtmosphericHaze
{
    float inverse_projection[16]{};
    float water_ground_fade = 0.f;
    bool above_water = true;
    bool sky_behind = false;
    bool alpha_writes_coverage = false;
};

// The first ordered post-deferred world slice. The composed lighting color
// and retained G-buffer depth/stencil attachment are copied into one
// final-color target. Water-exclusion batches first rebuild EXCLUDE_BIT,
// followed by opaque-forward fullbright, shiny and emboss replay, both
// ordered glow families, water haze, and the exact supported pre-water alpha
// families, class-3 water including its tessellated wave patches, and the
// exact deferred atmospheric haze on the appropriate side of that surface.
// Post-water alpha and presentation remain later owners.
struct ALMetalWorldOpaquePostDeferredScene
{
    // Aurora autogen-reactive compares this genuine pre-transparency HDR image
    // with final color. Preacquired by the main-world owner, copied at the first
    // ordered compositing boundary after opaque-forward draws. Other modes leave it null.
    ALMetalRenderTarget* reconstruction_opaque = nullptr;
    float temporal_jitter_pixels[2]{};

    // Per-view material sampling only; cached material/source packets remain immutable. Zero for independent
    // probe/shadow/capture views. Main alpha color and depth-only draws consume this same policy.
    float material_mip_bias = 0.f;
    // Same producer-generation lease contract as the G-buffer scene; forward
    // commands must preserve backing bytes after capture storage is recycled.
    std::shared_ptr<const void> source_owner;
    // Independent forward-lighting input. Virtual candidate coordinates use
    // this projection with the actual interpolated eye position, never opaque
    // depth or an assumed equality with any batch's rounded MVP/MV matrices.
    // Simple, material and PBR alpha share this proof in rigid/skinned and
    // standard/custom blend paths. Unsupported or older libraries stay generic.
    float forward_probe_projection[16]{};
    bool forward_probe_projection_valid = false;
    const ALMetalRenderTarget* gbuffer = nullptr;
    const ALMetalRenderTarget* composed_lighting = nullptr;
    const ALMetalWorldSimpleBatch* batches = nullptr;
    std::size_t batch_count = 0;
    const ALMetalWorldHighlightBatch* highlight_batches = nullptr;
    std::size_t highlight_batch_count = 0;
    const ALMetalWorldDebugBlip* debug_blips = nullptr;
    std::size_t debug_blip_count = 0;
    float debug_blip_modelview_projection[16]{};
    const ALMetalWorldWindVectorVertex* wind_vector_points = nullptr;
    std::size_t wind_vector_point_count = 0;
    const ALMetalWorldWindVectorVertex* wind_vector_lines = nullptr;
    std::size_t wind_vector_line_vertex_count = 0;
    float wind_vector_modelview_projection[16]{};
    const ALMetalWorldAgentTargetVertex* agent_target_lines = nullptr;
    std::size_t agent_target_line_vertex_count = 0;
    float agent_target_modelview_projection[16]{};
    std::uint64_t agent_target_order = 0;
    const ALMetalWorldAvatarVolumeBatch* avatar_volume_batches = nullptr;
    std::size_t avatar_volume_batch_count = 0;
    const ALMetalWorldAvatarJointBatch* avatar_joint_batches = nullptr;
    std::size_t avatar_joint_batch_count = 0;
    const ALMetalWorldBoundingBoxBatch* bounding_box_batches = nullptr;
    std::size_t bounding_box_batch_count = 0;
    const ALMetalWorldRaycastVertex* raycast_vertices = nullptr;
    std::size_t raycast_vertex_count = 0;
    const ALMetalWorldRaycastBatch* raycast_batches = nullptr;
    std::size_t raycast_batch_count = 0;
    const ALMetalWorldRaycastParticle* raycast_particle = nullptr;
    const ALMetalWorldOcclusionBatch* occlusion_batches = nullptr;
    std::size_t occlusion_batch_count = 0;
    const ALMetalWorldOctreeBatch* octree_batches = nullptr;
    std::size_t octree_batch_count = 0;
    const ALMetalWorldPhysicsShapeVertex* physics_shape_vertices = nullptr;
    std::size_t physics_shape_vertex_count = 0;
    const ALMetalWorldPhysicsShapeBatch* physics_shape_batches = nullptr;
    std::size_t physics_shape_batch_count = 0;
    const ALMetalWorldNormalVertex* normal_vertices = nullptr;
    std::size_t normal_vertex_count = 0;
    const ALMetalWorldNormalBatch* normal_batches = nullptr;
    std::size_t normal_batch_count = 0;
    const ALMetalWorldDebugPointVertex* debug_points = nullptr;
    std::size_t debug_point_count = 0;
    const ALMetalWorldDebugPointBatch* debug_point_batches = nullptr;
    std::size_t debug_point_batch_count = 0;
    const ALMetalWorldTextureAnimBatch* texture_anim_batches = nullptr;
    std::size_t texture_anim_batch_count = 0;
    const ALMetalWorldUpdateTypeBatch* update_type_batches = nullptr;
    std::size_t update_type_batch_count = 0;
    const ALMetalWorldTexelDensityBatch* texel_density_batches = nullptr;
    std::size_t texel_density_batch_count = 0;
    const ALMetalWorldBatchSizeBatch* batch_size_batches = nullptr;
    std::size_t batch_size_batch_count = 0;
    const ALMetalWorldLightDebugBatch* light_debug_batches = nullptr;
    std::size_t light_debug_batch_count = 0;
    const ALMetalWorldShadowFrustumVertex* shadow_frustum_vertices = nullptr;
    std::size_t shadow_frustum_vertex_count = 0;
    const ALMetalWorldShadowFrustumBatch* shadow_frustum_batches = nullptr;
    std::size_t shadow_frustum_batch_count = 0;
    float shadow_frustum_modelview_projection[16]{};
    const ALMetalWorldReflectionProbeLinkVertex* reflection_probe_links =
        nullptr;
    std::size_t reflection_probe_link_vertex_count = 0;
    float reflection_probe_link_modelview_projection[16]{};
    const float* composition_debug_heights = nullptr;
    std::size_t composition_debug_height_count = 0;
    float composition_debug_modelview_projection[16]{};
    const ALMetalWorldFarPlaneOverlayColumn* far_plane_overlay_columns =
        nullptr;
    std::size_t far_plane_overlay_column_count = 0;
    std::size_t far_plane_overlay_near_count = 0;
    float far_plane_overlay_modelview_projection[16]{};
    // Optional full-screen developer visualization of the live manual probe
    // influence volumes. It consumes only the selection constants and scene
    // depth; radiance/irradiance generations are irrelevant to this owner.
    const ALMetalWorldReflectionProbeConstants*
        reflection_probe_volume_constants = nullptr;
    float reflection_probe_volume_inverse_projection[16]{};
    const ALMetalWorldReflectionProbes* reflection_probes = nullptr;
    // Mutually exclusive with reflection_probes for forward rendering.
    // This is the current LLCubeMap publication used by the class-2 GLSL
    // shiny, alpha, PBR-alpha and water paths when reflection probes are
    // disabled.
    const ALMetalTexture* legacy_environment = nullptr;
    const ALMetalWorldHeroProbe* hero_probe = nullptr;
    const ALMetalWorldScreenSpaceReflections* screen_space_reflections =
        nullptr;
    const ALMetalWorldWaterExclusionSurface* water_exclusion_surface =
        nullptr;
    const ALMetalWorldWaterHaze* water_haze = nullptr;
    const ALMetalWorldWaterSurface* water_surface = nullptr;
    const ALMetalWorldAtmosphericHaze* atmospheric_haze = nullptr;
    const ALMetalTexture* sky_behind = nullptr;
    const ALMetalWorldModernSkyScene* modern_sky = nullptr;
    // HDR metering reads the completed water depth even with waves/SSR off.
    bool exposure_depth = false;
    const ALMetalWorldAlphaEnvironment* alpha_environment = nullptr;
    const ALMetalWorldLegacyAlphaLighting* alpha_lighting = nullptr;
    const ALMetalWorldDirectionalShadows* alpha_directional_shadows =
        nullptr;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    bool reverse_z = false;
    bool hdr = false;
    // The same eye-space half-space used by the G-buffer MIRROR_CLIP
    // variants. Forward alpha is replayed after deferred lighting, so it
    // must carry the plane independently instead of relying on clipped
    // opaque depth to reject transparent geometry.
    float mirror_clip_plane[4] = {0.f, 0.f, 0.f, 1.f};
    bool mirror_clip = false;
    // Immediately before the first alpha family, clear final color and
    // coverage where retained depth is still at the far plane, then stamp
    // opaque depth into alpha. Subsequent alpha pipelines accumulate their
    // source coverage over that seed, matching the cutout snapshot contract.
    bool seed_cutout_coverage = false;
    // Keep the combined depth plane shader-readable so the completed target
    // can become the next frame's coherent SSR color/depth history pair.
    bool publish_screen_space_reflection_history = false;
    // Experimental color-alpha PBR specialization; the runtime PSO remains
    // the default and the renderer rechecks the actual bound shadow pack.
    bool probe_pbr_shadow_specialization = false;
    // Opt into the validated above-water probe single-tap specialization.
    // The runtime variant remains available for isolated parity comparisons.
    bool probe_water_shadow_specialization = false;
    bool wireframe = false;
    // Optional CPU-only provenance for bounded diagnostic snapshots.
    // View kind: 0 unknown, 1 main, 2 hero face, 3 ordinary reflection face.
    std::uint64_t diagnostic_frame_index = 0;
    std::uint32_t diagnostic_view_kind = 0;
    std::uint32_t diagnostic_view_index = 0;
    // Immutable per-view experiment; automatic preserves Metal's tile choice.
    ALMetalRasterTileSize lighting_raster_tile_size = ALMetalRasterTileSize::automatic;
    // Optional frame-owned R32F actual water depth + R8 visible-water coverage.
    // Captured after real water/exclusion rasterization and before later alpha;
    // the target itself has no depth attachment and never owns view history.
    ALMetalRenderTarget* temporal_water_inputs = nullptr;
};

// The display-transfer base of colorCorrectF.glsl. This owner
// deliberately stops at the real post-chain storage boundary: HDR writes
// RGB10_A2 after exposure and tonemapping, while the vintage path writes
// RGBA8 after the display transfer and output dither. Optional ordinary
// bloom/halation/cross-filter are folded in before exposure. Analytical color
// grading, the artist 3D LUT, baked channel curves and chromatic aberration can
// run in their exact pre/post-tonemap positions; flare/dirt and the legacy-sky
// gamma/no-tonemap permutation are native here, while CAS/AA and legacy glow
// remain distinct owners. Callers must not substitute this target when any
// omitted family or bypass is live.
struct ALMetalWorldColorGrade
{
    bool enabled = false;
    float white_balance_gain[3] = {1.f, 1.f, 1.f};
    float lift[3] = {0.f, 0.f, 0.f};
    float inverse_gamma[3] = {1.f, 1.f, 1.f};
    float gain[3] = {1.f, 1.f, 1.f};
    float shadow_ratio[3] = {1.f, 1.f, 1.f};
    float midtone_ratio[3] = {1.f, 1.f, 1.f};
    float highlight_ratio[3] = {1.f, 1.f, 1.f};
    float midtone_amount = 0.f;
    float split_amount = 0.f;
    float shadow_ramp[2] = {1.f, 0.f};
    float highlight_ramp[2] = {1.f, 0.f};
    float black_white_scale = 1.f;
    float black_white_bias = 0.f;
    float brightness_contrast_scale = 1.f;
    float brightness_contrast_bias = 0.f;
    float highlights_scaled = 0.f;
    float shadows_scaled = 0.f;
    float saturation = 1.f;
    float vibrance = 0.f;
    float hue_shift = 0.f;
    // A 3D LUT is represented as a square 2D-array texture with one slice per
    // blue coordinate; the shader performs the exact trilinear z blend.
    const ALMetalTexture* color_lut_texture = nullptr;
    std::uint32_t color_lut_size = 0;
    bool color_lut_flip_green = false;
    bool color_lut_swap_blue_green = false;
    float color_lut_strength = 0.f;
    // RGBA16_UNORM row containing the three baked composite channel curves.
    const ALMetalTexture* tone_curve_texture = nullptr;
    float tone_curve_scale = 1.f;
    float tone_curve_bias = 0.f;
    float tone_curve_amount = 0.f;
};

struct ALMetalWorldDisplayPostScene
{
    // The original linear Screen is RGBA16F even when HDR transfer is off.
    const ALMetalRenderTarget* source = nullptr;
    // Optional dynamic-exposure result. When present it must be the 1x1
    // RGBA16F output of renderExposure; its red scale replaces the scalar
    // adapted_exposure without crossing CPU memory.
    const ALMetalTexture* adapted_exposure_texture = nullptr;
    // Optional top level of the native HDR bloom pyramid. Ordinary bloom is
    // R11G11B10F; the halation permutation is RGBA16F with its intensity in
    // alpha.
    const ALMetalTexture* bloom_texture = nullptr;
    // Optional half-resolution RGBA16F sum of the cross-filter arms.
    const ALMetalTexture* cross_filter_texture = nullptr;
    bool hdr = false;
    // Opt-in extended-linear sRGB display output; independent of scene HDR.
    bool edr_output = false;
    float edr_headroom = 1.f;
    // Snapshot clean plates keep the HDR source/storage contract but select
    // colorCorrectF's modern gamma-only permutation: no exposure or tonemap,
    // just linear clamping followed by the display transfer. This is distinct
    // from legacy_gamma, which additionally applies the authored sky gamma.
    bool bypass_tonemap = false;
    // Legacy skies keep the HDR/bloom storage path but deliberately skip
    // exposure and tonemapping, then apply colorCorrectF's historical gamma
    // curve after the linear-to-sRGB transfer.
    bool legacy_gamma = false;
    float legacy_gamma_exponent = 1.f;
    float static_exposure = 1.f;
    float adapted_exposure = 1.f;
    float tonemap_mix = 1.f;
    std::uint32_t tonemap_type = 0;
    float tonemap_params[4]{};
    float bloom_strength = 0.f;
    float halation_strength = 0.f;
    float halation_tint[3] = {1.f, 0.35f, 0.15f};
    float cross_filter_strength = 0.f;
    // Shader-ready values shared with the GLSL owner: the authored strength
    // has already been squared/scaled, falloff inverted and angle reduced.
    float chromatic_aberration_amount = 0.f;
    float chromatic_aberration_reciprocal_falloff = 1.f;
    float chromatic_aberration_anisotropy = 0.f;
    float chromatic_aberration_angle_sin_cos[2] = {0.f, 1.f};
    float chromatic_aberration_offset_r[2] = {-1.f, 0.f};
    float chromatic_aberration_offset_b[2] = {1.f, 0.f};
    // Optional 2x1 RGBA16F output of renderLensFlareState. A positive
    // strength requires this exact current-frame state; inactive flare uses
    // the renderer's immutable black state texture.
    const ALMetalTexture* lens_flare_state_texture = nullptr;
    float lens_flare_strength = 0.f;
    float lens_flare_sun_uv[2] = {0.5f, 0.5f};
    float lens_flare_light_color[3] = {1.f, 1.f, 1.f};
    float lens_flare_sky_hdr_scale = 1.f;
    float lens_flare_streak_length = 0.5f;
    float lens_flare_streak_falloff = 1.5f;
    float lens_flare_streak_width = 0.004f;
    float lens_flare_streak_intensity = 1.f;
    float lens_flare_streak_tint[3] = {0.6f, 0.7f, 1.f};
    float lens_flare_chromatic_spread = 0.008f;
    float lens_flare_glow = 1.f;
    float lens_flare_glow_radius = 0.12f;
    float lens_flare_glow_falloff = 8.f;
    float lens_flare_ghost = 0.f;
    std::uint32_t lens_flare_ghost_count = 4;
    float lens_flare_ghost_spacing = 0.3f;
    float lens_flare_halo = 0.f;
    float lens_flare_halo_radius = 0.5f;
    float lens_flare_halo_width = 0.15f;
    float lens_flare_starburst = 0.f;
    std::uint32_t lens_flare_starburst_spikes = 4;
    float lens_flare_starburst_sharpness = 24.f;
    float lens_flare_starburst_falloff = 13.333333f;
    // Optional same-size R8 plate from renderLensDirt. Dirt is applied to the
    // already-computed flare and bloom light before exposure/tonemapping.
    const ALMetalTexture* lens_dirt_texture = nullptr;
    float lens_dirt_strength = 0.f;
    float lens_dirt_bloom_response = 1.f;
    float lens_dirt_flare_response = 1.f;
    ALMetalWorldColorGrade color_grade;
    bool cutout_premultiplied = false;
    // Non-HDR only: colorCorrectF applies output dither at this first 8-bit
    // boundary. HDR defers its 10-bit dither until final presentation.
    float dither_amount = 0.f;
    bool dither_animated = false;
    std::uint32_t frame_id = 0;
};

// One enabled RLVa @setsphere owner, already sampled from the policy/tween
// object that feeds the established GLSL program.  The native post pass runs
// after AA/CAS/bloom and before scopes/reference capture, matching
// renderFinalize's observable ordering.
struct ALMetalWorldRlvSphereScene
{
    bool linear_display = false;
    const ALMetalRenderTarget* source = nullptr;
    const ALMetalTexture* depth_texture = nullptr;
    float inverse_projection[16]{};
    float origin[4]{};
    // x/y = value-min/distance-min; z/w = value-max/distance-max.
    float distance_value[4]{};
    float effect[4]{};
    std::uint32_t mode = 0;
    bool extend_min = false;
    bool extend_max = false;
    bool reverse_z = false;
};

// Previous successfully submitted main-world instance state, separate from cached geometry/material publication.
// MVPs use the viewer's unjittered original clip convention. Palette bytes are deep snapshots, not simulation pointers.
struct ALMetalWorldTemporalPreviousDraw
{
    float modelview_projection[16]{};
    float texture_matrix[16]{};
    std::vector<float> skin_palette;
    std::uint32_t skin_joint_count = 0;
    float avatar_wind[4]{}, avatar_sin_wave[4]{}, avatar_gravity[4]{}, avatar_cloth_depth[4]{};
    bool valid = false;
    bool reactive = false;
    // Proven only after valid prior lookup and exact active-material equality.
    // This is a quality-experiment reason, not trustworthy content motion.
    bool matrix_only_reactive = false;
};

struct ALMetalWorldTemporalMotionScene
{
    const ALMetalWorldGBufferScene* opaque_scene = nullptr;
    // Authored unjittered draw poses and water-field MVP, as retained by the
    // viewer's logical scene. Replay adds jitter independently of color.
    const ALMetalWorldOpaquePostDeferredScene* forward_scene = nullptr;
    // The actual composited ray sky. Its directional camera motion and dynamic
    // layer coverage are separate from opaque geometry and glow alpha.
    const ALMetalWorldModernSkyScene* modern_sky = nullptr;
    bool reject_sky_history = false;
    // Immutable copy made before forward alpha/depth-only draws modify the
    // borrowed G-buffer depth. Optional callers without it retain conservative
    // forward rejection. MetalFX still receives final depth from `depth`.
    const ALMetalTexture* opaque_depth = nullptr;
    const ALMetalTexture* depth = nullptr;
    const ALMetalWorldTemporalPreviousDraw* previous_opaque = nullptr;
    std::size_t previous_opaque_count = 0;
    const ALMetalWorldTemporalPreviousDraw* previous_forward = nullptr;
    std::size_t previous_forward_count = 0;
    // Maps an unjittered original clip point to the preceding world's original clip coordinates.
    float clip_to_previous_clip[16]{};
    float inverse_projection[16]{};
    float eye_water_plane[4]{};
    bool reject_water = false;
    float water_rejection_margin = 0.f;
    // Actual raster offsets in input-texture pixels. Positive Y follows texture storage (viewer emulates GL row zero).
    float jitter_pixels[2]{};
    std::uint32_t width = 0, height = 0;
    bool reverse_z = true;
    bool reset = true;
    bool animated_alpha_stabilization = false;
    // Separate Class3 trade: keep qualified partial-layer history despite
    // parallax. Can smear moving backgrounds/objects; parent is still required.
    bool animated_alpha_parallax_history = false;
    float animated_alpha_reactivity = .9f;
    // Actual rasterized water depth/coverage, captured before later alpha.
    // Independent of the opaque-only snapshot and final forward depth.
    const ALMetalRenderTarget* water_inputs = nullptr;
};

// Both owners are acquired before MetalFX makes the command resource scope
// opaque. The caller keeps color alive while passing presentation to the final
// display pass; no pending target is hidden in mutable renderer state.
struct ALMetalWorldSpatialUpscaleResult
{
    std::unique_ptr<ALMetalRenderTarget> color;
    std::unique_ptr<ALMetalRenderTarget> presentation;
    // RGB units restored by final presentation. SDR Perceptual is1; the
    // bounded HDR Linear MetalFX input uses a fixed64 normalization.
    float color_scale = 1.f;
    explicit operator bool() const noexcept { return color && presentation; }
};

// Final print treatment after AA/CAS. SDR owners carry encoded RGB10_A2 or
// RGBA8 and produce BGRA8; EDR owners carry/produce linear-sRGB RGBA16Float.
// This remains offscreen until native world UI joins the drawable transaction.
struct ALMetalWorldPresentationScene
{
    const ALMetalRenderTarget* source = nullptr;
    // Linear-sRGB float display path retains the artistic presentation chain.
    bool edr_output = false;
    float edr_headroom = 1.f;
    // Optional MetalFX result: encoded Perceptual SDR, or normalized linear
    // HDR with explicit color_scale. The original internal source remains
    // authoritative for scopes/reference capture. Final lens,
    // print and dither still run at output resolution, before native UI.
    // This texture must match the explicit output extent; cutout alpha is
    // unsupported here. Its alpha is ignored and presentation writes opaque.
    const ALMetalTexture* upscaled_color = nullptr;
    float upscaled_color_scale = 1.f;
    // Same-sized encoded RGBA8/RGB10_A2 or explicitly linear RGBA16Float still.
    const ALMetalTexture* reference_texture = nullptr;
    std::uint32_t reference_mode = 0;
    float reference_position = 0.5f;

    // CPU-baked Brown-Conrady inverse gather, matching renderFinalize.
    float lens_distortion_amount = 0.f;
    float lens_distortion_k[2] = {0.f, 0.f};
    float lens_distortion_scale = 1.f;
    float lens_distortion_squeeze[2] = {1.f, 1.f};
    float lens_distortion_center[2] = {0.f, 0.f};
    float lens_distortion_tangential[2] = {0.f, 0.f};

    float vignette_amount = 0.f;
    float vignette_radius = 1.f;
    float vignette_softness = 0.5f;
    float vignette_shape = 0.f;
    float vignette_outer_color[3] = {0.f, 0.f, 0.f};
    float vignette_middle_color[3] = {0.f, 0.f, 0.f};
    float vignette_middle_point = 0.f;
    float vignette_center[2] = {0.f, 0.f};
    // (1,1) disables correction; production supplies source dimensions when
    // RenderVignetteCorrectAspect is active.
    float vignette_aspect[2] = {1.f, 1.f};
    float vignette_feather = 1.f;

    std::uint32_t cvd_mode = 0;
    float cvd_amount = 0.f;
    float grain_amount = 0.f;
    std::uint32_t grain_style = 0;
    float grain_size = 1.f;
    float grain_range = 0.5f;
    float grain_tint[3] = {1.f, 1.f, 1.f};
    bool grain_animated = true;
    float dither_amount = 0.f;
    std::uint32_t dither_bits = 8;
    bool dither_animated = true;
    std::uint32_t preview_mode = 0;
    std::uint32_t frame_id = 0;
    // Original final window viewport. Both zero preserves source-size output
    // for offscreen/snapshot callers. Post effects run at these pixels before
    // UI composition, independently of the world's rendering resolution.
    std::uint32_t output_width = 0;
    std::uint32_t output_height = 0;
    float viewport_origin[2] = {0.f, 0.f};
    // Original cutout final alpha copy: sample this same-sized raw RGBA16F
    // coverage at untransformed final UVs, then quantize once in the output.
    // Null preserves the ordinary post-source alpha/pane/lens behavior.
    const ALMetalTexture* cutout_coverage_texture = nullptr;
};

// Per-frame flare visibility and temporal state. The source is the sharp
// linear scene and depth is its completed world depth. Previous is null only
// for the exact zero-history bootstrap; otherwise it must be the prior 2x1
// output from this method.
struct ALMetalWorldLensFlareStateScene
{
    const ALMetalRenderTarget* source = nullptr;
    const ALMetalTexture* depth_texture = nullptr;
    const ALMetalTexture* previous = nullptr;
    float delta_seconds = 0.f;
    // Unjittered presentation anchor. Only HDR/depth sampling follows the raster.
    float sun_uv[2] = {0.5f, 0.5f};
    float raster_jitter_pixels[2]{};
    float edge_visibility = 0.f;
    float occlusion_radius = 0.f;
    float fade_time = 0.35f;
    bool reverse_z = false;
};

// Cached procedural front-element dirt plate. Production rebuilds this only
// when its dimensions or authored parameters change.
struct ALMetalWorldLensDirtScene
{
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    float seed = 7.f;
    float grime = 1.f;
    float mote_scale = 1.f;
    float smudge = 1.f;
    std::uint32_t scratches = 0;
    float toe = 1.6f;
    float gain = 1.f;

    bool operator==(const ALMetalWorldLensDirtScene&) const = default;
};

// Pre-tonemap HDR depth of field. The gather runs at resolution_scale and
// the combine restores the same-size RGBA16F scene while preserving alpha.
// Optical CoC and its cap are in final output pixels. Two zero output
// dimensions select the source extent for callers with no later scaling.
// inverse_projection uses the viewer's existing column-major convention.
struct ALMetalWorldDepthOfFieldScene
{
    const ALMetalRenderTarget* source = nullptr;
    const ALMetalTexture* depth_texture = nullptr;
    std::uint32_t output_width = 0, output_height = 0;
    float inverse_projection[16]{};
    float focal_distance = -16.f;
    float blur_constant = 0.f;
    float tan_pixel_angle = 0.f; // Tangent of the vertical angle per output pixel.
    float magnification = 0.f;
    float max_cof = 0.f;
    float resolution_scale = 1.f;
    float highlight_threshold = 0.f;
    float highlight_gain = 0.f;
    float highlight_clamp = 64.f;
    std::int32_t aperture_blades = 0;
    float aperture_rotation = 0.f;
    float aperture_curvature = 0.f;
    float anamorphic_squeeze = 1.f;
    float cat_eye = 0.f;
    float fringe_amount = 0.f;
    float fringe_near_tint[3] = {1.f, 0.85f, 1.f};
    float fringe_far_tint[3] = {0.85f, 1.f, 0.9f};
    float spherical_aberration = 0.f;
    float field_stretch = 0.f;
    float field_falloff = 2.f;
    float coma_asymmetry = 0.f;
    bool reverse_z = false;
    bool near_blur = false;
    // GL uses RGBA16F for the gather when halation needs its alpha-capable
    // bloom family; otherwise it uses R11G11B10F.
    bool rgba16_blur = false;
};

// First pass of the production SMAA 1x chain. It writes the west/north color
// edge mask into RGBA8; an optional same-size depth texture applies the live
// predicated threshold. The result is not displayable until the weight and
// neighborhood stages have completed.
struct ALMetalWorldSMAAEdgeScene
{
    const ALMetalRenderTarget* source = nullptr;
    // The sample-image diagnostic substitutes only edge detection's color
    // input. Output dimensions and the later neighborhood source still come
    // from source, matching the retained SMAA transaction.
    const ALMetalTexture* edge_source_texture = nullptr;
    const ALMetalTexture* predication_texture = nullptr;
    std::uint32_t quality = 0;
    float predication_threshold = 0.002f;
    float predication_scale = 2.f;
    float predication_strength = 0.4f;
    // Mark initial-threshold survivors in a retained private stencil mask,
    // matching RenderSMAAUseStencil. Local contrast can later zero their RG.
    bool use_stencil = false;
    bool linear_display = false;
};

// Second pass of the production SMAA 1x chain. It consumes the exact RGBA8
// edge mask above and combines it with the shipped area/search lookup tables.
// The resulting weights are not displayable until neighborhood blending.
struct ALMetalWorldSMAAWeightScene
{
    // A stencil-bearing edge target also supplies the exact hardware mask.
    // The returned weight target remains color-only and does not borrow it.
    const ALMetalRenderTarget* edges = nullptr;
    std::uint32_t quality = 0;
};

// Third pass of the production SMAA 1x chain. It combines the display-encoded
// source with the exact directional weight target in linear light.
struct ALMetalWorldSMAANeighborhoodScene
{
    const ALMetalRenderTarget* source = nullptr;
    const ALMetalRenderTarget* weights = nullptr;
    bool linear_display = false;
};

struct ALMetalWorldSMAAIntermediates
{
    std::unique_ptr<ALMetalRenderTarget> edges;
    std::unique_ptr<ALMetalRenderTarget> weights;
};

// Complete production SMAA 1x transaction. No intermediate is published on failure:
// failure of any stage returns null so the caller can retain its existing
// display owner.
struct ALMetalWorldSMAAScene
{
    // Optional diagnostic ownership, published only after the complete chain.
    ALMetalWorldSMAAIntermediates* intermediates = nullptr;
    const ALMetalRenderTarget* source = nullptr;
    const ALMetalTexture* edge_source_texture = nullptr;
    const ALMetalTexture* predication_texture = nullptr;
    std::uint32_t quality = 0;
    float predication_threshold = 0.002f;
    float predication_scale = 2.f;
    float predication_strength = 0.4f;
    bool use_stencil = false;
    bool linear_display = false;
};

// The production HDR bloom owner. It reproduces the world
// resource plan's five resolution scales and 3..7-level transient pyramid:
// soft-knee/legacy-alpha extract, outlier-aware first downsample, ordinary
// 13-tap lower levels and additive tent upsample. Ordinary bloom uses
// R11G11B10F; the optional halation permutation carries intensity through
// RGBA16F alpha. The returned target is mip zero after accumulation and is
// ready for renderDisplayPost to composite in linear light before exposure
// and tonemapping.
struct ALMetalWorldBloomScene
{
    const ALMetalRenderTarget* source = nullptr;
    std::uint32_t mip_count = 5;
    std::uint32_t resolution_scale = 0;
    float threshold = 1.f;
    float knee = 0.5f;
    float firefly_clamp = 24.f;
    float scatter = 0.7f;
    float alpha_glow_boost = 2.f;
    bool halation = false;
    float halation_weights[3] = {1.f, 1.f, 1.f};
    bool cross_filter = false;
    std::uint32_t cross_filter_points = 4;
    float cross_filter_angle = 0.f;
    float cross_filter_length = 1.f;
    float cross_filter_falloff = 1.5f;
    float cross_filter_chromatic = 0.f;
};

// Frame-owned post targets acquired before Temporal makes its enclosing native
// command opaque. Consumers take these exact owners; no persistent target cache
// or alternate resource-plan lifetime is introduced.
struct ALMetalWorldBloomTargets
{
    std::vector<std::unique_ptr<ALMetalRenderTarget>> levels;
    std::array<std::unique_ptr<ALMetalRenderTarget>, 3> cross_filter;
};

struct ALMetalWorldTemporalPostConfig
{
    std::uint32_t width = 0, height = 0;
    std::uint32_t presentation_width = 0, presentation_height = 0;
    bool hdr = true;
    bool edr_output = false;
    std::uint32_t bloom_mip_count = 0, bloom_resolution_scale = 0;
    bool bloom_halation = false, cross_filter = false, reference_capture = false;
};

struct ALMetalWorldTemporalPostTargets
{
    ALMetalWorldBloomTargets bloom;
    std::unique_ptr<ALMetalRenderTarget> display, presentation, reference;
};

// The production non-HDR glow owner. It preserves glowExtractF/glowF's
// reduced 512-wide target, alpha/luminance/warmth extraction, optional
// 128-square static noise, alternating eight-tap blur and RGBA8/RGBA16F
// storage choice. The reduced result is intentionally separate so callers can
// run AA/CAS against the display source before the legacy additive combine.
struct ALMetalWorldLegacyGlowScene
{
    const ALMetalRenderTarget* source = nullptr;
    const ALMetalTexture* noise_texture = nullptr;
    std::uint32_t resolution_pow = 9;
    std::uint32_t iterations = 2;
    float width = 1.3f;
    float strength = 0.325f;
    float minimum_luminance = 9999.f;
    float maximum_extract_alpha = 0.25f;
    float luminance_weights[3] = {1.f, 0.f, 0.f};
    float warmth_weights[3] = {1.f, 0.5f, 0.7f};
    float warmth_amount = 0.f;
    bool noise = true;
    bool high_precision = false;
};

// Main-view meter dispatch witness, not command completion or elapsed time.
// Auxiliary calls leave the last ordinary-main frame's record untouched.
struct ALMetalExposureMeterStats
{
    std::uint64_t frame_index = 0;
    bool requested = false, active = false, encoded = false;
    std::uint32_t source_width = 0, source_height = 0;
    std::uint32_t meter_width = 0, meter_height = 0;
    std::uint32_t reference_taps_x = 0, reference_taps_y = 0;
    std::uint32_t actual_taps_x = 0, actual_taps_y = 0;
    std::uint64_t reference_scene_taps = 0, actual_scene_taps = 0;
};

// The production HDR exposure owner. The first compute pass reproduces the
// fixed 128x72 luminance grid, including the G-buffer sky split; the second
// constructs and trims the 64-bin log-luminance histogram and adapts from the
// optional previous 1x1 result. The returned RGBA16F texel has the same
// (scale, adapted EV, target EV, 1) layout as exposureF.glsl.
struct ALMetalWorldExposureScene
{
    // Optional ownership of the actual spatial meter, independent of adapted EV.
    std::unique_ptr<ALMetalRenderTarget>* meter_output = nullptr;
    const ALMetalRenderTarget* source = nullptr;
    const ALMetalTexture* normal = nullptr;
    // Final post-water depth; original G-buffer normals retain water provenance.
    const ALMetalTexture* depth = nullptr;
    const ALMetalRenderTarget* water_stencil = nullptr;
    bool reverse_z = false;
    const ALMetalTexture* previous = nullptr;
    float delta_seconds = 0.f;
    float compensation = 0.f;
    float min_ev = -3.f;
    float max_ev = 4.f;
    float low_fraction = 0.1f;
    float high_fraction = 0.95f;
    float speed_up = 3.f;
    float speed_down = 1.f;
    float sky_weight = 1.f;
    std::uint32_t metering_mode = 1;
    bool coarse_meter = false;
    bool ordinary_main_view = false;
    std::uint64_t diagnostic_frame = 0;
};

// Original postDeferredVisualizeBuffers: raw RGBA textureLod copy, bilinear
// mirrored sampling and sRGB decode only for an sRGB source. No tone transfer.
struct ALMetalWorldDebugBufferScene
{
    const ALMetalTexture* source = nullptr;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    float mip_level = 0.f;
    ALMetalPixelFormat output_format = ALMetalPixelFormat::rgba8_unorm;
};

struct alignas(16) ALMetalWorldLightMapConstants
{
    float inverse_projection[16]{};
    // xyz = active sun/moon direction in eye space.
    float light_direction[4]{};
    // x = radius, y = maximum radius, z = factor, w = inverse factor.
    float ssao[4]{};
    // xyz = the four (shadow weight, AO weight, offset) kernel taps.
    float blur_taps[4][4]{};
    // x = kernel scale, y = distance factor.
    float blur[4]{};
    // xy = G-buffer pixel units for raw shadow/SSAO radius and noise;
    // blur passes use their own destination dimensions.
    float screen[4]{};
    // x = reverse Z, y = directional shadows, z = SSAO,
    // w = high-precision geometric-normal packing.
    std::uint32_t config[4]{};
};

struct ALMetalWorldLightMapScene
{
    const ALMetalRenderTarget* gbuffer = nullptr;
    const ALMetalWorldDirectionalShadows* directional_shadows = nullptr;
    const ALMetalTexture* noise_texture = nullptr;
    ALMetalWorldLightMapConstants constants;
    // Keep sun visibility at the G-buffer extent and produce SSAO plus both
    // blurs at half width/height in the optional separate output owner.
    bool half_resolution_ssao = false;
};

// One retained strip of the WindLight sky dome. The vertex/index buffers are
// the same immutable mirrors used by the authoritative GL draw; only the
// model-view-projection transform is snapshotted per strip. Both the HDRI and
// atmospheric WindLight owners consume this geometry contract.
struct ALMetalWorldHDRISkyBatch
{
    const ALMetalBuffer* vertices = nullptr;
    std::size_t position_offset = 0;
    std::uint32_t vertex_count = 0;
    const ALMetalBuffer* indices = nullptr;
    std::size_t index_offset = 0;
    ALMetalIndexType index_type = ALMetalIndexType::uint16;
    std::uint32_t index_count = 0;
    float modelview_projection[16]{};
};

// The native full-screen HDRI contract. Split-screen HDRI is a distinct scene
// because its other half is the WindLight haze family.
struct ALMetalWorldHDRISkyScene
{
    const ALMetalWorldHDRISkyBatch* batches = nullptr;
    std::size_t batch_count = 0;
    const ALMetalTexture* environment_texture = nullptr;
    float camera_local[4]{};
    // Three vec4-strided columns matching GLSL's env_mat multiply.
    float environment_rotation[3][4] = {
        {1.f, 0.f, 0.f, 0.f},
        {0.f, 1.f, 0.f, 0.f},
        {0.f, 0.f, 1.f, 0.f},
    };
    float exposure_scale = 1.f;
    // Fraction of the target's left edge written by the HDRI branch. One is
    // the ordinary full panorama; intermediate values reproduce the GLSL
    // split-screen pixel-center test after WindLight fills the target.
    float horizontal_fraction = 1.f;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    bool normal_hdr = false;
    bool hdr = false;
    bool reverse_z = false;
    bool wireframe = false;
};

// The CPU-packed subset of EnvironmentUBOData and loose sky uniforms needed
// by the non-HDRI WindLight atmospheric branch. Every vec3 is padded to a
// float4 so the structure can be copied directly into the Metal constant
// buffer without inventing a second packing convention.
struct alignas(16) ALMetalWorldWindLightSkyConstants
{
    float camera_local[4]{};
    // xyz = clamped sky-frame light direction, w = density multiplier.
    float light_density[4]{};
    // xyz = blue horizon, w = scalar haze horizon.
    float blue_horizon[4]{};
    // xyz = glow, w = maximum atmospheric layer height.
    float glow[4]{};
    float haze_extinction[4]{};
    float blue_weight[4]{};
    float haze_weight[4]{};
    float sky_light[4]{};
    float sky_ambient[4]{};
    float sky_light_atten[4]{};
    // xyz = ambient below cloud, w = cloud shadow.
    float sky_ambient_below[4]{};
    // x = moisture, y = droplet radius, z = ice,
    // w = sun/moon glow factor.
    float optics[4]{};
};

struct ALMetalWorldWindLightSkyScene
{
    const ALMetalWorldHDRISkyBatch* batches = nullptr;
    std::size_t batch_count = 0;
    const ALMetalTexture* rainbow_texture = nullptr;
    const ALMetalTexture* halo_texture = nullptr;
    ALMetalWorldWindLightSkyConstants constants;
    float sky_hdr_scale = 1.f;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    bool normal_hdr = false;
    bool hdr = false;
    bool reverse_z = false;
    bool wireframe = false;
};

// The retained non-indexed star field drawn between WindLight atmospheric
// haze and the heavenly bodies. The source buffer uses LLVertexBuffer's
// independent attribute planes: float4 positions, packed RGBA8 colors and
// float2 billboard corners.
struct ALMetalWorldStarBatch
{
    const ALMetalBuffer* vertices = nullptr;
    std::size_t position_offset = 0;
    std::size_t color_offset = 0;
    std::size_t texcoord_offset = 0;
    std::uint32_t vertex_count = 0;
    float modelview_projection[16]{};
};

struct ALMetalWorldStarScene
{
    const ALMetalWorldStarBatch* batches = nullptr;
    std::size_t batch_count = 0;
    // Required only when moon_mask is true. An internal transparent fallback
    // is bound otherwise so the shader keeps one exact resource ABI.
    const ALMetalTexture* moon_texture = nullptr;
    float star_alpha = 0.f;
    float time = 0.f;
    // xyz terms are already rotated into the slowly turning star frame.
    float moon_direction[4]{};
    float moon_quad_center[4]{};
    float moon_quad_u[4]{};
    float moon_quad_v[4]{};
    float moon_brightness = 0.f;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    bool moon_mask = false;
    bool normal_hdr = false;
    bool hdr = false;
    bool reverse_z = false;
    bool wireframe = false;
};

// One of the indexed far-plane quads drawn after the WindLight stars. Sun
// quads interpolate two environment textures; moon quads use one texture plus
// the legacy horizon fade and brightness response.
struct ALMetalWorldHeavenlyBodyBatch
{
    const ALMetalBuffer* vertices = nullptr;
    std::size_t position_offset = 0;
    std::size_t texcoord_offset = 0;
    const ALMetalBuffer* indices = nullptr;
    std::size_t index_offset = 0;
    ALMetalIndexType index_type = ALMetalIndexType::uint16;
    std::uint32_t vertex_count = 0;
    std::uint32_t index_count = 0;
    const ALMetalTexture* texture_a = nullptr;
    const ALMetalTexture* texture_b = nullptr;
    float modelview_projection[16]{};
    // x = sun texture blend or moon brightness, y = moon direction z.
    float parameters[4]{};
    bool moon = false;
};

struct ALMetalWorldHeavenlyBodyScene
{
    const ALMetalWorldHeavenlyBodyBatch* batches = nullptr;
    std::size_t batch_count = 0;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    bool normal_hdr = false;
    bool hdr = false;
    bool reverse_z = false;
    bool wireframe = false;
};

// The retained non-indexed meteor field drawn after the heavenly bodies.
// The source buffer uses independent float4 position/normal, packed RGBA8
// color and float2 streak-coordinate planes.
struct ALMetalWorldMeteorBatch
{
    const ALMetalBuffer* vertices = nullptr;
    std::size_t position_offset = 0;
    std::size_t normal_offset = 0;
    std::size_t color_offset = 0;
    std::size_t texcoord_offset = 0;
    std::uint32_t vertex_count = 0;
    float modelview_projection[16]{};
};

struct ALMetalWorldMeteorScene
{
    const ALMetalWorldMeteorBatch* batches = nullptr;
    std::size_t batch_count = 0;
    float width_pixels = 1.5f;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    bool normal_hdr = false;
    bool hdr = false;
    bool reverse_z = false;
    bool wireframe = false;
};

struct ALMetalWorldAuroraScene
{
    const ALMetalWorldHDRISkyBatch* batches = nullptr;
    std::size_t batch_count = 0;
    float camera_local[4]{};
    float intensity = 0.f;
    float time = 0.f;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    bool normal_hdr = false;
    bool hdr = false;
    bool reverse_z = false;
    bool wireframe = false;
};

// The indexed WindLight dome replayed for clouds. The source vertex buffer
// keeps float4 positions and float2 cloud coordinates in independent planes.
struct ALMetalWorldCloudBatch
{
    const ALMetalBuffer* vertices = nullptr;
    std::size_t position_offset = 0;
    std::size_t texcoord_offset = 0;
    const ALMetalBuffer* indices = nullptr;
    std::size_t index_offset = 0;
    ALMetalIndexType index_type = ALMetalIndexType::uint16;
    std::uint32_t vertex_count = 0;
    std::uint32_t index_count = 0;
    float modelview_projection[16]{};
};

// CPU-packed native cloud inputs. Every vec3 is padded into a float4 so the
// structure is also the Metal constant-buffer ABI.
struct alignas(16) ALMetalWorldCloudConstants
{
    float camera_local[4]{};
    // xyz = clamped sky-frame light direction, w = density multiplier.
    float light_density[4]{};
    // xyz = blue horizon, w = scalar haze horizon.
    float blue_horizon[4]{};
    // xyz = glow, w = maximum atmospheric layer height.
    float glow[4]{};
    float haze_extinction[4]{};
    float blue_weight[4]{};
    float haze_weight[4]{};
    float sky_sunlight[4]{};
    float atmos_ambient[4]{};
    float sky_light_atten[4]{};
    float cloud_sunlight[4]{};
    // xyz = cloud color, w = cloud shadow.
    float cloud_color_shadow[4]{};
    float cloud_pos_density1[4]{};
    float cloud_pos_density2[4]{};
    // x = cloud scale, y = variance, z = texture blend,
    // w = sun/moon glow factor.
    float parameters[4]{};
};

struct ALMetalWorldCloudScene
{
    const ALMetalWorldCloudBatch* batches = nullptr;
    std::size_t batch_count = 0;
    const ALMetalTexture* noise_texture = nullptr;
    const ALMetalTexture* next_noise_texture = nullptr;
    ALMetalWorldCloudConstants constants;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    bool normal_hdr = false;
    bool hdr = false;
    bool reverse_z = false;
    bool wireframe = false;
};

// Final sky: immutable per-view inputs; no dome or body mesh is consumed.
struct ALMetalWorldModernSkyStarDraw
{
    std::uint32_t first = 0, count = 0;
    bool quads = false;
};
struct ALMetalWorldModernSkyStars
{
    const ALMetalBuffer* vertices = nullptr;
    std::size_t position_offset = 0;
    std::uint32_t vertex_count = 0;
    const ALMetalWorldModernSkyStarDraw* draws = nullptr;
    std::size_t draw_count = 0;
    float modelview_projection[16]{};
    const ALMetalTexture* moon_texture = nullptr;
    float star_alpha = 0.f, time = 0.f, moon_brightness = 0.f;
    float moon_direction[4]{}, moon_quad_center[4]{}, moon_quad_u[4]{}, moon_quad_v[4]{};
    std::uint32_t width = 0, height = 0;
    bool emissive = true, hdr = false, reverse_z = false;
};
struct alignas(16) ALMetalWorldModernSkyConstants
{
    float inverse_projection[16]{}, eye_to_sky[3][4]{};
    // camera_local.w is the sphere radius, not a homogeneous coordinate.
    ALMetalWorldWindLightSkyConstants dome;
    ALMetalWorldCloudConstants clouds;
    float sun_quad[3][4]{}, moon_quad[3][4]{}, bloom_quad[3][4]{};
    // Sun blend, moon brightness, moon fade, bloom blend.
    float body[4]{};
    float bloom_color[4]{};
    float hdri_rotation[3][4]{};
    // HDRI exposure, split fraction, WindLight HDR scale, classic gain.
    float transfer[4] = {1.f, 1.f, 1.f, 1.f};
    float aurora[4]{};
    // Layers, emissive semantics, reverse Z, packed meteor count.
    std::uint32_t config[4]{};
};
struct ALMetalWorldModernSkyScene
{
    ALMetalWorldModernSkyConstants constants;
    const ALMetalTexture* rainbow_texture = nullptr;
    const ALMetalTexture* halo_texture = nullptr;
    const ALMetalTexture* hdri_texture = nullptr;
    const ALMetalTexture* stars_texture = nullptr;
    const ALMetalTexture* sun_texture = nullptr;
    const ALMetalTexture* sun_next_texture = nullptr;
    const ALMetalTexture* moon_texture = nullptr;
    const ALMetalTexture* bloom_texture = nullptr;
    const ALMetalTexture* bloom_next_texture = nullptr;
    const ALMetalTexture* cloud_texture = nullptr;
    const ALMetalTexture* cloud_next_texture = nullptr;
    float meteor_data[64 * 3][4]{};
    std::uint32_t width = 0, height = 0;
};

struct alignas(16) ALMetalWorldBaseLightingConstants
{
    float inverse_projection[16]{};
    // xyz = active sun/moon direction in eye space.
    float light_direction[4]{};
    // The already packed Environment block terms used by softenLightF.
    float atmos_sunlit[4]{};
    float atmos_sunlit_linear[4]{};
    float atmos_amblit[4]{};
    // xyz columns, vec4-strided, matching the deferred SSAO matrix.
    float ssao_effect[3][4]{};
    // x = sky sunlight scale, y = sky ambient scale,
    // z = SSAO irradiance scale, w = SSAO irradiance maximum.
    float lighting[4]{};
    // x = legacy specular exponent.
    float surface[4] = {128.f, 0.f, 0.f, 0.f};
    // The probe-disabled GL path rotates reflection vectors into the legacy
    // sky cube with env_mat. Store the same three padded columns here; x of
    // environment is reflection_probe_ambiance.
    float environment_matrix[3][4] = {
        {1.f, 0.f, 0.f, 0.f},
        {0.f, 1.f, 0.f, 0.f},
        {0.f, 0.f, 1.f, 0.f},
    };
    float environment[4]{};
    // x = WindLight sky_hdr_scale. The HDRI path leaves this at one.
    float sky_transfer[4] = {1.f, 0.f, 0.f, 0.f};
    // x = a native sky transaction populated the clear-depth pixels,
    // y = the G-buffer has an emissive attachment, z = sky family
    // (0 HDRI, 1 WindLight, 2 split). w is reserved.
    std::uint32_t sky[4]{};
    // x = reverse Z, y = classic mode, z = sun shadow, w = SSAO.
    std::uint32_t config[4]{};
    // x = legacy sky-cube environment instead of reflection probes.
    // y = suppress deferred emission (RenderEnableEmissiveBuffer off).
    // Native storage stays resident so cached impostors survive off/on toggles;
    // alpha and HUD owners add emission inline, independently of this switch.
    std::uint32_t environment_config[4]{};
};

enum class ALMetalProbeLightingPath : std::uint8_t { none, separate_passes, memoryless_tile };

struct ALMetalWorldBaseLightingScene
{
    const ALMetalRenderTarget* gbuffer = nullptr;
    // Native full-resolution RG8 directional visibility and SSAO after blur.
    const ALMetalTexture* light_map = nullptr;
    // Optional half-resolution RG8 SSAO publication. Its G channel replaces
    // light_map.g through four-tap depth-aware reconstruction; full G-buffer
    // depth guides reject other surfaces and sun visibility stays full size.
    const ALMetalTexture* separate_ssao = nullptr;
    const ALMetalWorldReflectionProbes* reflection_probes = nullptr;
    // Mutually exclusive with reflection_probes. This is the current
    // LLCubeMap publication used by class2/deferred/reflectionProbeF.glsl
    // when RenderReflectionProbes is disabled.
    const ALMetalTexture* legacy_environment = nullptr;
    const ALMetalWorldHeroProbe* hero_probe = nullptr;
    const ALMetalWorldScreenSpaceReflections* screen_space_reflections =
        nullptr;
    ALMetalWorldBaseLightingConstants constants;
    // Exact production camera projection before the native vertex Y inversion.
    // Unknown/custom callers leave this invalid and retain the generic probe walk.
    float projection[16]{};
    bool projection_valid = false;
    // The ordinary main-view owner permits certified automatic-sphere
    // traversal in prepared BASE lighting. Other callers retain generic
    // traversal; the published packet certificate and optional PSO still gate it.
    bool automatic_probe_traversal = false;
    // The integrated main-world route continues this owner through local and
    // projector accumulation, then opaque-forward rendering. Carrying the
    // exact G-buffer depth here removes the lighting-composition target and
    // draw while preserving zero-copy opaque-forward continuation. Standalone
    // base-light callers keep the historical color-only target by leaving
    // this false.
    bool carry_depth = false;
    // Pipeline-owned scene chains keep the G-buffer alive through post/UI.
    // Match the original shared screen depth without allocating/copying it.
    // Standalone callers retain the independent copied-depth default.
    bool borrow_depth = false;
    bool depth_stencil_shader_read = false;
    bool hdr = false;
    // Optional private diagnostic identity. Kind0 keeps standalone callers out.
    ALMetalProbeWorkloadView diagnostic_view;
    // Lighting pass geometry is independent of probe selection and shader math.
    ALMetalRasterTileSize lighting_raster_tile_size = ALMetalRasterTileSize::automatic;
};

// PPD-308: acceptance is separate from a safe pre-prefix serial decline.
// A failed result may have emitted a native prefix and must never be replayed.
enum class ALMetalWorldLightingChainStatus { declined, failed, encoded };
enum class ALMetalWorldLightingChainReason { none, scope, diagnostic, inputs, preflight, native_prefix, count };
struct ALMetalWorldLightingChainResult
{
    ALMetalWorldLightingChainStatus status = ALMetalWorldLightingChainStatus::declined;
    ALMetalWorldLightingChainReason reason = ALMetalWorldLightingChainReason::none;
    std::unique_ptr<ALMetalRenderTarget> target;
};

// The ordered native world G-buffer owner for supported object, material and
// system-avatar families.
// It writes four colour attachments plus depth and is not presented yet. The
// viewer runs one bounded fail-closed probe so world integration can advance
// without doubling these passes every migration frame.
struct ALMetalWorldDataSlice
{
    const ALMetalBuffer* buffer = nullptr;
    std::size_t offset = 0;
    std::size_t length = 0;
};

// One completed terrain surface/pass snapshot, including the exact CPU view
// matrices. It owns sealed authored slots and exact typed native texture
// generations; no viewer/region pointer or patch geometry owner is retained.
// Patch geometry/ranges and six tessellation factors remain ordinary per-draw
// inputs. Commands retain resourceLease(), never this CPU record.
class ALMetalWorldTerrainPass final : public std::enable_shared_from_this<ALMetalWorldTerrainPass>
{
public:
    static std::shared_ptr<const ALMetalWorldTerrainPass> create(
        const ALMetalWorldSimpleBatch& completed_patch,
        std::span<const std::shared_ptr<const ALMetalTexture>> textures,
        std::string* error = nullptr);
    ~ALMetalWorldTerrainPass();
    // Copy sealed common values while preserving this patch's geometry and
    // factors. The caller owns this record through capture/jobs/encoding.
    void install(ALMetalWorldSimpleBatch& patch) const;
    bool matches(const ALMetalWorldSimpleBatch& patch) const noexcept;
    std::shared_ptr<const void> resourceLease() const noexcept;
    static constexpr std::size_t constantByteSize() noexcept { return 896; }
    // Exact existing shader ABI; scene-only flags/clip are overlaid once per
    // native view. This performs no native publication or resource mutation.
    bool copyConstants(const ALMetalWorldGBufferScene&, std::span<std::byte>) const noexcept;
private:
    struct Impl;
    explicit ALMetalWorldTerrainPass(std::unique_ptr<Impl>);
    std::unique_ptr<Impl> mImpl;
};

struct ALMetalWorldFrameDataStats
{
    std::uint64_t published_bytes = 0;
    std::uint64_t reused_bytes = 0;
    std::uint64_t pages_created = 0;
    std::uint64_t pages_reused = 0;
    std::uint64_t record_publications = 0;
    std::uint64_t record_reuses = 0;
    std::uint64_t body_record_publications = 0, body_record_reuses = 0;
    std::uint64_t terrain_publications = 0, terrain_reuses = 0;
    std::uint64_t terrain_published_bytes = 0;
    std::uint64_t terrain_source_draws = 0, terrain_source_fallback_draws = 0;
    std::size_t retired_pages = 0;
    std::uint64_t candidate_preparations = 0, candidate_reuses = 0;
    std::uint64_t candidate_declines = 0, candidate_failures = 0;
    std::array<std::uint64_t, alMetalProbeCandidateReasonCount> candidate_decline_reasons{};
    std::uint64_t published_mask_bytes = 0;
};

// Immutable draw data shared by main, ordinary probe and hero renderers. Each
// frame owns its published ranges until every referencing command completes.
enum class ALMetalProbeCandidatePreparation { unavailable, ready, failed };

struct ALMetalProbeCandidateBinding
{
    const ALMetalBuffer* masks = nullptr;
    std::array<std::uint32_t,4> grid{}; // tile columns/rows, viewport width/height
    std::shared_ptr<const void> owner;
    // This command contains (or may have begun) the producing compute prefix.
    // A failed result with this flag must never be serially replayed.
    bool native_prefix = false;
    ALMetalProbeCandidateReason reason = ALMetalProbeCandidateReason::none;
};

class ALMetalWorldFrameData final
{
public:
    ~ALMetalWorldFrameData();
    static std::shared_ptr<ALMetalWorldFrameData> create(
        const ALMetalDevice& device, std::string* error = nullptr);
    // Submission-owner only: acquire before posting renderer preparation.
    // Workers hold this exact immutable native library; attaching frame data
    // later never changes an already-created renderer's executable owners.
    std::shared_ptr<const ALMetalShaderLibrary> builtinLibrary(std::string* error = nullptr);
    std::uint64_t builtinLibraryEpoch() const noexcept;
    void beginFrame(std::uint64_t generation);
    bool publish(ALMetalCommandBuffer& command, const void* bytes,
                 std::size_t length, ALMetalWorldDataSlice& slice,
                 std::string* error = nullptr, bool deduplicate = true);
    // Reuse the producer-owned immutable identity within this frame. Every
    // consuming command still registers its own completion before page reuse.
    bool publishPalette(ALMetalCommandBuffer& command,
        const std::shared_ptr<const ALMetalAttachmentPaletteRecord>& palette,
        ALMetalWorldDataSlice& slice, std::string* error = nullptr);
    // Borrowed packet views avoid a shared_ptr operation on every cache hit.
    // A miss acquires the factory-created record's shared owner once; the
    // caller must retain its aggregate input owner for the duration of this call.
    // World consumers may intern a NEW identity by exact content once. Existing
    // identities remain O(1); the default shadow publication policy is unchanged.
    bool publishPaletteRecord(ALMetalCommandBuffer& command,
        const ALMetalAttachmentPaletteRecord* palette,
        ALMetalWorldDataSlice& slice, std::string* error = nullptr,
        bool deduplicate_new = false);
    // BODY layout only. First distinct identities intern exact content once;
    // identity hits register the consuming native page without hashing again.
    bool publishBodyPaletteRecord(ALMetalCommandBuffer& command,
        const ALMetalBodyPaletteRecord* palette, ALMetalWorldDataSlice& slice,
        std::string* error = nullptr);
    bool publishTerrainPass(ALMetalCommandBuffer& command,
        const std::shared_ptr<const ALMetalWorldTerrainPass>& pass,
        const ALMetalWorldGBufferScene& scene, ALMetalWorldDataSlice& slice,
        std::string* error = nullptr);
    ALMetalWorldFrameDataStats stats() const noexcept;
    // Application-owner policy injection, normally before any source context
    // exists. Generic native callers have no global frame-budget dependency.
    void setSourcePublicationAdmission(ALMetalWorldPublicationAdmission);
    // Other native metadata owners share the injected policy/credit class.
    // Their lazy closure preserves its own pending age, independently of
    // page/command contexts. No policy means standalone callers stay allowed.
    bool requestSourcePublication(const ALMetalWorldSourcePublicationWork&,
                                  std::shared_ptr<const void>& credit);
    // Existing submission-owner thread only. No queue/commit/wait/readback.
    // Compare the complete mask-producing packet and kernel library/epoch,
    // not a frame/hash or unrelated lighting values. Validate the current
    // consumer inputs before reuse; preserve full inputs across miss admission.
    // Missing optional pipeline/library, pre-prefix admission/capacity declines,
    // invalid or all-full bounds preserve the generic probe walk.
    ALMetalProbeCandidatePreparation prepareProbeCandidates(
        ALMetalCommandBuffer& command, const ALMetalComputePipeline* pipeline,
        std::shared_ptr<const ALMetalShaderLibrary> library,
        std::uint64_t library_epoch, const ALMetalProbeCandidatePacket& packet,
        const ALMetalWorldReflectionProbeConstants& probes,
        std::span<const float,16> projection,
        std::span<const float,16> inverse_projection, bool reverse_z,
        ALMetalProbeCandidateBinding& binding, std::string* error = nullptr);
private:
    struct Impl;
    explicit ALMetalWorldFrameData(std::unique_ptr<Impl> impl);
    std::unique_ptr<Impl> mImpl;
    friend class ALMetalWorldGBufferRenderer;
};

struct ALMetalShadowIndirectStats;
enum class ALMetalShadowPrepareFailure : std::uint8_t;

// Owner-thread census of begun native BASE/forward encoders. These counts
// observe actual hardware tile dimensions, not command completion or FPS.
struct ALMetalWorldLightingTileStats
{
    std::uint64_t base_passes = 0, forward_passes = 0;
    std::uint64_t tile16_passes = 0, tile32_passes = 0, other_passes = 0;
    std::uint64_t requested_tile16_passes = 0, effective_tile16_passes = 0;
    std::uint32_t last_base_requested_size = 0, last_base_effective_size = 0;
    std::uint32_t last_forward_requested_size = 0, last_forward_effective_size = 0;
    std::uint32_t last_base_width = 0, last_base_height = 0;
    std::uint32_t last_forward_width = 0, last_forward_height = 0;
};

struct ALMetalWorldMainFrameStats
{
    std::uint64_t committed = 0, completed = 0, failed = 0, canceled = 0;
    std::uint64_t older_group_waits = 0, wait_nanoseconds = 0, width_denials = 0;
    // Unretired admission entries, not a live GPU-backlog census. Commands
    // may already have completed before the next owner-side prune runs.
    std::size_t pending_groups = 0, pending_commands = 0, reservations = 0;
    std::size_t peak_pending_groups = 0, peak_pending_commands = 0;
};

class ALMetalWorldGBufferRenderer final
{
public:
    ALMetalWorldGBufferRenderer(const ALMetalWorldGBufferRenderer&) = delete;
    ALMetalWorldGBufferRenderer& operator=(const ALMetalWorldGBufferRenderer&) = delete;
    ~ALMetalWorldGBufferRenderer();

    static std::unique_ptr<ALMetalWorldGBufferRenderer> create(
        const ALMetalDevice& device,
        std::string* error = nullptr);
    static std::unique_ptr<ALMetalWorldGBufferRenderer> create(
        const ALMetalDevice& device,
        std::uint32_t max_anisotropy,
        std::string* error = nullptr);
    static std::unique_ptr<ALMetalWorldGBufferRenderer> create(
        const ALMetalDevice& device, std::uint32_t max_anisotropy,
        std::shared_ptr<const ALMetalShaderLibrary> library,
        std::string* error = nullptr);

    // Stage one builtin library and every supplied owner before any shared
    // state changes. All owners must use data and be outside a command batch.
    // Pending native readers retain the old executable/resource generations.
    static bool reloadSharedShaders(ALMetalWorldFrameData& data,
        std::span<ALMetalWorldGBufferRenderer* const> owners,
        std::string* error = nullptr);
    std::shared_ptr<const ALMetalShaderLibrary> shaderLibrary() const noexcept;
    void failNextShaderReloadForTesting() noexcept;

    // Explicit frame-boundary shader rebuild. A complete replacement library
    // and pipeline set is staged before publication; failure leaves this
    // renderer usable. External targets, histories and frame data stay owned
    // by their existing producers. An open command batch is rejected. A
    // member of a shared builtin epoch must use reloadSharedShaders instead.
    bool reloadShaders(std::string* error = nullptr);
    // Explicit owner-selected native library, without a process-global asset
    // override. Empty selects the ordinary builtin reload behavior.
    bool reloadShaders(const std::string& library_path, std::string* error = nullptr);
    std::uint64_t shaderGeneration() const noexcept;

    // Capture an immutable shadow executable generation without building a
    // second world renderer. Create/recreate on the renderer owner thread,
    // outside reload/setAnisotropy; subsequent context encoding is independent
    // of this renderer and its frame data. The device must outlive both.
    std::unique_ptr<ALMetalShadowEncodingContext> createShadowEncodingContext(
        std::string* error = nullptr) const;

    // Metal sampler states are immutable. Replacing these three persistent
    // states keeps the native world, terrain, sky and probe paths on the same
    // live RenderAnisotropicLevel contract as the original renderer without
    // rebuilding shaders or render pipelines. A value of 1 is Metal's
    // representation of the viewer's disabled (0) setting.
    bool setAnisotropy(
        std::uint32_t max_anisotropy,
        std::string* error = nullptr);
    std::uint32_t anisotropy() const noexcept;
    void setFrameData(std::shared_ptr<ALMetalWorldFrameData> data);

    // Group a caller-owned sequence of dependent world encoders into one
    // command buffer. Standalone calls retain their existing immediate
    // commit behavior. A batch is deliberately explicit so reflection,
    // impostor and test callers cannot accidentally share frame lifetime.
    // Full-resolution callers retain the two-batch default; bounded
    // multi-face owners may raise the limit to their complete transaction
    // width so they do not introduce an intra-transaction CPU/GPU wait.
    bool beginCommandBatch(
        const std::string& label,
        std::string* error = nullptr,
        std::size_t max_pending_command_batches = 2);
    // Explicit ordinary-main owner: the three early G-buffer, lighting and
    // post transactions share one monotonic group. Two groups may be pending;
    // the third waits for older actual completions, never its own commands.
    // Cancel/failed commit permits a retry; at most three successful commits
    // belong to one group. Special views and diagnostics keep their existing
    // beginCommandBatch/beginShadowFrameBatch ownership and limits.
    bool beginMainFrameBatch(std::uint64_t group, const std::string& label,
                             std::string* error = nullptr);
    ALMetalWorldMainFrameStats mainFrameStats() const noexcept;
    ALMetalWorldLightingTileStats lightingTileStats() const noexcept;
    ALMetalProjectorBatchingStats projectorBatchingStats() const noexcept;
    ALMetalExposureMeterStats exposureMeterStats() const noexcept;
    // The identity is a monotonic logical shadow-view GROUP serial, which
    // need not equal the simulation/presentation gFrameCount. Production
    // streams up to six view commands per group with two pending groups,
    // preserving CPU/GPU overlap. Borrowed/test owners may encode multiple
    // passes in one command; admission never waits on its own unsubmitted work.
    bool beginShadowFrameBatch(std::uint64_t frame, const std::string& label,
                               std::string* error = nullptr);
    // Exactly-once commit/cancel settlement notification. True means native
    // commit succeeded, NOT that the GPU completed; native completion tokens
    // remain the authority for resource retirement.
    bool observeCommandBatchSettlement(std::function<void(bool)> observer,
                                       std::string* error = nullptr);
    bool commitCommandBatch(std::string* error = nullptr);
    void cancelCommandBatch();
    bool commandBatchActive() const;
    // Owner-only: detached shadow commands are still active transactions.
    bool shadowEncodingActive() const noexcept;
    // Profiling only starts when it can submit without waiting for a prior
    // graph. The completion receipt outlives this renderer and its wrapper.
    bool commandBatchSlotAvailable(std::size_t max_pending = 2) const noexcept;
    std::shared_ptr<const ALMetalCommandCompletion> commandBatchCompletion() const;
    ALMetalRenderTargetPoolStats renderTargetPoolStats() const noexcept;
    ALMetalShadowIndirectStats shadowIndirectStats() const noexcept;
    // One-shot deterministic fault injection for native fallback tests. It has
    // no UI/environment setting and is never requested by production callers.
    void failNextOpaqueIndirectPreparationForTesting(
        ALMetalShadowPrepareFailure failure) noexcept;
    void failNextOpaqueIndirectPublicationForTesting() noexcept;
    ALMetalWorldConstantStats constantStats() const noexcept;
    ALMetalWorldSourceRoutingStats worldSourceRoutingStats() const noexcept;
    ALMetalWorldCohortStats worldCohortStats() const noexcept;
    ALMetalWorldAnimatedStats worldAnimatedStats() const noexcept;
    ALMetalWorldCpuVisibilityStats worldCpuVisibilityStats() const noexcept;
    ALMetalWorldPostDiagnostics opaquePostDiagnostics() const noexcept;

    std::unique_ptr<ALMetalRenderTarget> render(
        const ALMetalWorldGBufferScene& scene,
        std::string* error = nullptr,
        std::shared_ptr<ALMetalVisibilityResultBatch>* visibility_results =
            nullptr);

    // Consume private immutable owned storage already shape-validated by adopt.
    // Geometry, matrices and native resources are still validated per draw.
    // Commands retain only the packet's native resource owner; CPU source
    // descriptions and copied arrays are needed only through this call.
    std::unique_ptr<ALMetalRenderTarget> renderOwnedInputs(
        const ALMetalWorldViewInputs& inputs,
        std::string* error = nullptr,
        std::shared_ptr<ALMetalVisibilityResultBatch>* visibility_results = nullptr);

    // Consume a completed CPU preparation ticket. Its native resource lease
    // is retained through actual completion; CPU inputs last through encoding.
    // Render one spotlight-camera slice directly into the caller's persistent
    // R32F array. R32F stores the exact raster depth sampled by the shadow
    // owner; a memoryless D32 attachment supplies the authoritative depth
    // test while its contents are discarded after each pass. No retention
    // texture or copy is introduced between caster rendering and sampling.
    bool renderSpotShadow(
        ALMetalTexture& destination,
        std::uint32_t destination_slice,
        const ALMetalWorldSpotShadowScene& scene,
        std::string* error = nullptr,
        std::shared_ptr<ALMetalVisibilityResultBatch>* visibility_results =
            nullptr);

    // Add ordinary deferred point lights directly to the existing RGBA16F
    // base-light owner, in both display modes, preserving the original
    // per-stage Screen accumulation instead of materializing light targets.
    bool accumulateLocalLights(
        ALMetalRenderTarget& target,
        const ALMetalWorldLocalLightingScene& scene,
        std::string* error = nullptr);

    // Per-light math admission shared by the viewer collector and encoder
    // preflight. Cookie/device/shadow readiness remains a separate transaction
    // check. The original projection and cookie LOD accept signed nonzero range.
    static bool validateProjectorLightParameters(
        const ALMetalWorldProjectorLight& light,
        std::uint32_t width, std::uint32_t height,
        std::string* error = nullptr);

    // Add projector cookies, ambiance and filtered shadows after ordinary
    // lighting with the original ONE/ONE blend. Each cookie keeps its own
    // mip chain and sampler semantics.
    bool accumulateProjectorLights(
        ALMetalRenderTarget& target,
        const ALMetalWorldProjectorLightingScene& scene,
        std::string* error = nullptr);

    // Retain composed lighting and scene depth, then render the supported
    // ordered post-deferred families into a one-color output target.
    // The optional synchronous output counts successfully encoded water
    // field, above-water haze-field and wave-patch draw calls in this view,
    // including the underwater exclusion replay. It excludes fullscreen
    // underwater haze and compute work. The output is cleared on entry and
    // published only when the complete render succeeds; no pointer is retained.
    // This is issued geometry, not completed GPU work or visible primitives.
    std::unique_ptr<ALMetalRenderTarget> renderOpaquePostDeferred(
        const ALMetalWorldOpaquePostDeferredScene& scene,
        std::string* error = nullptr,
        std::uint32_t* encoded_water_draws = nullptr);

    // Continue an integrated lighting-composition target in place. The
    // owner must be the same object borrowed by scene.composed_lighting and
    // must already contain the exact G-buffer depth attachment.
    std::unique_ptr<ALMetalRenderTarget> renderOpaquePostDeferred(
        const ALMetalWorldOpaquePostDeferredScene& scene,
        std::unique_ptr<ALMetalRenderTarget> composed_lighting_owner,
        std::string* error = nullptr,
        std::uint32_t* encoded_water_draws = nullptr);

    // Convert one completed linear native world target into the GL post
    // chain's first display-space target without crossing CPU memory. Bloom,
    // halation, cross-filter, chromatic aberration, synchronized lens flare
    // and complete grading may be folded in; this is not final presentation.
    std::unique_ptr<ALMetalRenderTarget> renderDisplayPost(
        const ALMetalWorldDisplayPostScene& scene,
        std::string* error = nullptr,
        std::unique_ptr<ALMetalRenderTarget> prepared_output = {});

    // Apply one enabled RLVa vision-sphere effect to the completed
    // post-AA/CAS display target. Blur modes execute their dependent
    // horizontal/vertical passes inside this transaction; callers chain up
    // to six enabled effects in LLVfxManager priority order.
    std::unique_ptr<ALMetalRenderTarget> renderRlvSphere(
        const ALMetalWorldRlvSphereScene& scene,
        std::string* error = nullptr);

    // Capture post-AA/CAS display: preserve linear float EDR bits; SDR uses
    // original RGB10_A2 still storage (exact10-bit copy or RGBA8 conversion).
    // The GPU copy joins an active command batch; its caller publishes only
    // after that command/batch commits. An independently committed still
    // remains valid if a later presentation or UI owner fails.
    std::unique_ptr<ALMetalRenderTarget> capturePresentationReference(
        const ALMetalRenderTarget& source,
        std::string* error = nullptr,
        std::unique_ptr<ALMetalRenderTarget> prepared_output = {});

    // Apply the final lens/print/reference family as one display-space pass.
    // Standalone CAS remains the preceding owner, so this method never hides
    // an extra sharpen transaction or changes the scope measurement boundary.
    std::unique_ptr<ALMetalRenderTarget> renderPresentationPost(
        const ALMetalWorldPresentationScene& scene,
        std::string* error = nullptr,
        std::unique_ptr<ALMetalRenderTarget> prepared_output = {});

    // Temporal-only reduced-resolution motion/depth/rejection pack: RG16F current-to-previous input-pixel
    // displacement, R8 unsafe-history confidence, R32F device depth. Terrain/background use depth reprojection;
    // rigid, attachment and skeletal geometry override motion, using previous submitted transforms/palettes.
    // Standard-alpha surfaces with matched color coverage supply visible foreground depth/motion. Valid
    // static transparent contributions retain history; invalid poses, changing content and incompatible
    // contributing layer motion reject it conservatively. Zero contribution preserves background inputs.
    // MetalFX consumes confidence as reactive weight; Aurora explicitly adapts unsafe history to its
    // composition marker and independently generates transparency reactivity from opaque/final HDR.
    bool encodeTemporalUpscale(ALMetalTemporalScaler& scaler,
        const ALMetalTemporalScalerDescriptor& descriptor, const ALMetalTexture& color,
        const ALMetalRenderTarget& motion_inputs, ALMetalRenderTarget& output,
        const ALMetalTemporalScalerFrame& frame, ALMetalTemporalScaler::Ticket& ticket,
        std::string* error = nullptr, const ALMetalTexture* exposure = nullptr);
    bool encodeAuroraUpscale(ALMetalAuroraReconstructor& reconstructor,
        const ALMetalAuroraDescriptor& descriptor, const ALMetalTexture& color,
        const ALMetalTexture& opaque, const ALMetalRenderTarget& motion_inputs,
        ALMetalRenderTarget& output, const ALMetalAuroraFrame& frame,
        ALMetalAuroraReconstructor::Ticket& ticket, std::string* error = nullptr, const ALMetalTexture* exposure = nullptr);
    bool resolveTemporalColor(const ALMetalRenderTarget& original,
        const ALMetalRenderTarget& reconstructed, ALMetalRenderTarget& preallocated_output,
        std::string* error = nullptr, const float* jitter_pixels = nullptr,
        float output_sharpness = 0.f);
    // Pack the display's static scale and optional GPU adaptation into
    // the R16Float exposure hint required by classic MetalFX. Aurora reads
    // the same hint. Encoding joins the active pre-reconstruction batch.
    std::unique_ptr<ALMetalRenderTarget> prepareTemporalExposure(float static_exposure,
        const ALMetalTexture* adapted_exposure, std::string* error = nullptr);
    std::unique_ptr<ALMetalRenderTarget> prepareTemporalTarget(std::uint32_t width,
        std::uint32_t height, bool shader_write, std::string* error = nullptr);
    // Prepare only the active downstream resources, while generation reuse is
    // still legal. Failure releases the partial pack through the normal pool.
    std::optional<ALMetalWorldTemporalPostTargets> prepareTemporalPostTargets(
        const ALMetalWorldTemporalPostConfig& config, std::string* error = nullptr);
    // Pre-acquire while pooled generation reuse is legal, then copy within the
    // main-post batch before any forward draw can write borrowed opaque depth.
    std::unique_ptr<ALMetalRenderTarget> prepareTemporalOpaqueDepth(std::uint32_t width,
        std::uint32_t height, std::string* error = nullptr);
    bool captureTemporalOpaqueDepth(const ALMetalTexture& depth,
        ALMetalRenderTarget& prepared_output, std::string* error = nullptr);
    std::unique_ptr<ALMetalRenderTarget> prepareTemporalMotionTarget(std::uint32_t width,
        std::uint32_t height, std::string* error = nullptr);
    // Pre-acquire the active view's water depth/coverage while normal pooled
    // generation reuse is legal, before native reconstruction becomes opaque.
    std::unique_ptr<ALMetalRenderTarget> prepareTemporalWaterInputs(std::uint32_t width,
        std::uint32_t height, std::string* error = nullptr);
    bool prepareTemporalMotion(std::string* error = nullptr);
    std::unique_ptr<ALMetalRenderTarget> renderTemporalMotion(
        const ALMetalWorldTemporalMotionScene&, std::string* error = nullptr,
        std::unique_ptr<ALMetalRenderTarget> prepared_output = {});

    // Fallible cached preflight, before choosing the sharpening path. A false
    // result permits existing linear presentation scaling. Once encoding has
    // begun, failure invalidates the existing enclosing transaction instead.
    bool prepareSpatialUpscale(const ALMetalRenderTarget& source,
        std::uint32_t output_width, std::uint32_t output_height,
        std::string* error = nullptr, bool linear_display = false);
    ALMetalWorldSpatialUpscaleResult renderSpatialUpscale(
        const ALMetalRenderTarget& source, std::uint32_t output_width,
        std::uint32_t output_height, std::string* error = nullptr, bool linear_display = false);
    ALMetalSpatialScalerStats spatialUpscaleStats() const noexcept;

    // Measure the HDR sun disc through final world depth and advance the
    // flare's bounded 2x1 temporal state entirely on the Metal queue.
    std::unique_ptr<ALMetalRenderTarget> renderLensFlareState(
        const ALMetalWorldLensFlareStateScene& scene,
        std::string* error = nullptr);

    // Generate the full-resolution scalar dirt plate directly on Metal.
    std::unique_ptr<ALMetalRenderTarget> renderLensDirt(
        const ALMetalWorldLensDirtScene& scene,
        std::string* error = nullptr);

    // Gather and combine pre-tonemap depth of field as one fail-closed
    // transaction. The sharp source is unchanged when this returns null.
    std::unique_ptr<ALMetalRenderTarget> renderDepthOfField(
        const ALMetalWorldDepthOfFieldScene& scene,
        std::string* error = nullptr);

    // Generate the exact HDR bloom/halation pyramid used by the main world
    // and optionally return its half-resolution cross-filter arm sum.
    std::unique_ptr<ALMetalRenderTarget> renderBloom(
        const ALMetalWorldBloomScene& scene,
        std::string* error = nullptr,
        std::unique_ptr<ALMetalRenderTarget>* cross_filter = nullptr,
        ALMetalWorldBloomTargets prepared_targets = {});

    // Extract and blur legacy non-HDR glow without crossing CPU memory. The
    // returned reduced target is combined only after AA/CAS, matching
    // renderFinalize's established ordering.
    std::unique_ptr<ALMetalRenderTarget> renderLegacyGlow(
        const ALMetalWorldLegacyGlowScene& scene,
        std::string* error = nullptr);

    // Add completed legacy glow in its authored encoded display space. Keep
    // RGBA8 SDR storage or convert the result back to a float EDR container.
    std::unique_ptr<ALMetalRenderTarget> combineLegacyGlow(
        const ALMetalRenderTarget& source,
        const ALMetalRenderTarget& glow,
        std::string* error = nullptr);

    // Apply the standalone, one-to-one FidelityFX CAS pass used whenever a
    // scope or another post owner prevents sharpening from being folded into
    // final presentation. SDR retains its normalized format; positive explicit
    // edr_headroom selects linear RGBA16Float and its HDR amplitude range. Alpha
    // intentionally becomes zero, matching CASF.glsl's vec4-zero
    // initialization.
    std::unique_ptr<ALMetalRenderTarget> renderCAS(
        const ALMetalRenderTarget& source,
        float sharpness,
        std::string* error = nullptr, float edr_headroom = 0.f);

    // Apply the post-tonemap one-pass FXAA 3.11 quality path used by the
    // viewer. Quality 0..3 maps to the legacy presets 12/23/28/39; the retained
    // SDR RGB10_A2/RGBA8 or explicitly linear RGBA16Float result carries the
    // perceptual center-pixel luminance in alpha as FXAA_LUMA_FROM_RGB does.
    std::unique_ptr<ALMetalRenderTarget> renderFXAA(
        const ALMetalRenderTarget& source,
        std::uint32_t quality,
        std::string* error = nullptr, bool linear_display = false);

    // Generate only SMAA's exact color-edge target. This deliberately does
    // not imply complete SMAA ownership; callers must retain their existing
    // output until the later weight and neighborhood passes also succeed.
    std::unique_ptr<ALMetalRenderTarget> renderSMAAEdges(
        const ALMetalWorldSMAAEdgeScene& scene,
        std::string* error = nullptr);

    // Generate only SMAA's exact blending-weight target. This remains an
    // offscreen intermediate and does not imply complete SMAA ownership.
    std::unique_ptr<ALMetalRenderTarget> renderSMAABlendWeights(
        const ALMetalWorldSMAAWeightScene& scene,
        std::string* error = nullptr);

    // Complete SMAA's third pass over already validated edge/weight results.
    // Production callers still own the transaction-level fallback decision.
    std::unique_ptr<ALMetalRenderTarget> renderSMAANeighborhood(
        const ALMetalWorldSMAANeighborhoodScene& scene,
        std::string* error = nullptr);

    // Execute edge detection, blending weights and neighborhood blending as
    // one fail-closed publication transaction.
    std::unique_ptr<ALMetalRenderTarget> renderSMAA(
        const ALMetalWorldSMAAScene& scene,
        std::string* error = nullptr);

    // Meter and adapt one HDR world frame entirely on the Metal queue. The
    // previous result is optional and EV 0 is used when no history exists.
    std::unique_ptr<ALMetalRenderTarget> renderExposure(
        const ALMetalWorldExposureScene& scene,
        std::string* error = nullptr);

    // The original luminance view still meters when adaptation is disabled.
    std::unique_ptr<ALMetalRenderTarget> renderExposureMeter(
        const ALMetalWorldExposureScene& scene, std::string* error = nullptr);
    std::unique_ptr<ALMetalRenderTarget> renderExposureMeter(
        const ALMetalRenderTarget& source,
        const ALMetalTexture& normal,
        std::string* error = nullptr);

    std::unique_ptr<ALMetalRenderTarget> renderDebugBuffer(
        const ALMetalWorldDebugBufferScene& scene,
        std::string* error = nullptr);

    // Point-decimate a completed display-post target into the exact RGBA8
    // CPU scope format. RGB10_A2 therefore takes its real 10-to-8-bit
    // quantization on the GPU before the nonblocking readback ring sees it.
    std::unique_ptr<ALMetalRenderTarget> renderDisplaySample(
        const ALMetalRenderTarget& source,
        std::uint32_t width,
        std::uint32_t height,
        std::string* error = nullptr);

    // Read one raw-storage row/column from a completed linear final-color
    // target as float RGBA. This is intentionally synchronous for sparse CPU
    // tools such as the click-driven scene probe, never a frame path.
    bool readSceneColorPixel(
        const ALMetalRenderTarget& source,
        std::uint32_t x,
        std::uint32_t y,
        float color[4],
        std::string* error = nullptr) const;

    // Convert the completed native float Screen into the exact paired SSR
    // history formats without a CPU readback. Caller HDR intent is explicit;
    // the source storage is floating point in both modes. HDR is quantized at
    // this boundary to R11G11B10F, combined depth is extracted to R32F, and
    // both outputs are vertically reversed to retain glReadPixels' historical
    // lower-row-first storage contract. A matching target is reused in place.
    bool updateScreenSpaceReflectionHistory(
        const ALMetalRenderTarget& source,
        bool hdr,
        std::unique_ptr<ALMetalRenderTarget>& history,
        std::string* error = nullptr);

    // Production publisher: resources, exact camera coordinates and successful
    // publication generation settle atomically. camera_generation must be a
    // nonzero caller-owned source-camera snapshot identity; source_world may be zero.
    // Exact coordinate-origin compatibility is checked separately during bind.
    bool updateScreenSpaceReflectionHistory(
        const ALMetalRenderTarget& source,
        bool hdr,
        const ALMetalWorldScreenSpaceReflectionCoordinates& coordinates,
        ALMetalWorldScreenSpaceReflectionHistory& history,
        std::string* error = nullptr);

    // Retain one completed native hero-probe face in a private cube without
    // crossing through CPU memory. Recreating the cube clears valid_faces;
    // a successful copy publishes the selected bit only after submission.
    // Explicit HDR intent chooses the original RGBA16F/RGBA8 mip-zero format.
    bool updateHeroProbeFace(
        const ALMetalRenderTarget& source,
        std::uint32_t face,
        std::uint32_t max_probe_lod,
        bool hdr,
        std::unique_ptr<ALMetalTexture>& source_cube,
        std::uint32_t& valid_faces,
        std::string* error = nullptr);

    // Build the source cube's mip chain and apply the gloss-quarter GGX
    // filter directly on the Metal queue. All six native faces must belong
    // to the same caller-managed generation.
    bool filterHeroProbeRadiance(
        ALMetalTexture& source_cube,
        std::uint32_t valid_faces,
        std::uint32_t max_probe_lod,
        float probe_strength,
        std::unique_ptr<ALMetalTexture>& radiance_cube,
        std::string* error = nullptr);

    // Retain one ordinary-probe face after reproducing the live separable
    // Gaussian supersample resolve. The resulting cube carries exactly the
    // authored probe mip range and never crosses CPU memory. Explicit HDR
    // intent chooses the original R11G11B10F/RGBA8 snapshot and mip storage;
    // the intermediate vertical Gaussian remains a float Screen.
    bool updateReflectionProbeFace(
        const ALMetalRenderTarget& source,
        std::uint32_t face,
        std::uint32_t probe_resolution,
        std::uint32_t max_probe_lod,
        bool hdr,
        std::unique_ptr<ALMetalTexture>& source_cube,
        std::uint32_t& valid_faces,
        std::string* error = nullptr);

    // Apply the full 32-sample ordinary-probe GGX filter. All six source
    // faces must be coherent; the retained output is a cube ready for a
    // GPU-only copy into the live cube-array slot.
    bool filterReflectionProbeRadiance(
        ALMetalTexture& source_cube,
        std::uint32_t valid_faces,
        std::uint32_t max_probe_lod,
        std::unique_ptr<ALMetalTexture>& radiance_cube,
        std::string* error = nullptr);

    // Project one coherent ordinary source cube into the exact four-texel
    // packed SH row consumed by reflectionProbeF.glsl. The command remains
    // owned by the caller for non-blocking completion polling; packed_words
    // is shared storage for the small default-preview CPU consumer.
    bool projectReflectionProbeSH(
        ALMetalTexture& source_cube,
        std::uint32_t valid_faces,
        std::uint32_t source_mip,
        std::uint32_t source_resolution,
        ALMetalTexture& destination,
        std::uint32_t destination_row,
        std::unique_ptr<ALMetalBuffer>& packed_words,
        std::unique_ptr<ALMetalCommandBuffer>& pending_command,
        std::string* error = nullptr);

    // Produce the deferred RG light map from native G-buffer depth/normals:
    // directional visibility in R and bilateral two-axis SSAO in G.
    // With half_resolution_ssao, the return retains full-size sun visibility
    // and the required separate owner receives the reduced SSAO G channel.
    std::unique_ptr<ALMetalRenderTarget> renderLightMap(
        const ALMetalWorldLightMapScene& scene,
        std::string* error = nullptr,
        std::unique_ptr<ALMetalRenderTarget>* separate_ssao = nullptr);

    // Load the retained world G-buffer and fill only its clear-depth pixels
    // with the exact full-HDRI branch of the deferred sky dome. Geometry is
    // preserved by read-only far-plane depth testing. This does not accept a
    // split HDRI because the complementary WindLight branch is a separate
    // native owner.
    bool clearModernSkyStars(ALMetalRenderTarget& gbuffer, bool emissive,
                             std::string* error = nullptr);
    bool renderModernSkyStars(ALMetalRenderTarget& gbuffer,
                              const ALMetalWorldModernSkyStars& scene,
                              std::string* error = nullptr);
    bool compositeModernSky(ALMetalRenderTarget& lit, const ALMetalTexture& depth,
                            const ALMetalWorldModernSkyScene& scene,
                            std::string* error = nullptr);
    std::unique_ptr<ALMetalTexture> createNeutralModernSkyCube(std::string* error = nullptr);
    std::unique_ptr<ALMetalTexture> bakeModernSkyCube(
        const ALMetalWorldModernSkyScene& scene, std::string* error = nullptr);

    bool compositeHDRISky(
        ALMetalRenderTarget& target,
        const ALMetalWorldHDRISkyScene& scene,
        std::string* error = nullptr);

    // Fill clear-depth pixels with the exact non-HDRI atmospheric
    // branch. HDR output retains its display-encoded emissive convention;
    // vintage output round-trips the same bytes through an sRGB attachment.
    bool compositeWindLightSky(
        ALMetalRenderTarget& target,
        const ALMetalWorldWindLightSkyScene& scene,
        std::string* error = nullptr);

    // Re-render only the base WindLight dome into the half-resolution color
    // target sampled by hazeF's on-water convergence path. No later stars,
    // bodies, aurora or clouds belong in this texture.
    std::unique_ptr<ALMetalRenderTarget> renderWindLightSkyBehind(
        const ALMetalWorldWindLightSkyScene& scene,
        std::string* error = nullptr);

    // Add the exact starsV/starsF layer over a completed native WindLight
    // haze transaction. Vintage albedo blending uses the target's raw UNORM
    // storage view to preserve GL's framebuffer-sRGB-disabled byte contract.
    bool compositeWindLightStars(
        ALMetalRenderTarget& target,
        const ALMetalWorldStarScene& scene,
        std::string* error = nullptr);

    // Source-over the exact sunDisc and moon layers after the native stars.
    // Vintage albedo again uses the raw UNORM storage view because the GL sky
    // pool disables framebuffer sRGB for its complete ordered transaction.
    bool compositeWindLightHeavenlyBodies(
        ALMetalRenderTarget& target,
        const ALMetalWorldHeavenlyBodyScene& scene,
        std::string* error = nullptr);

    // Add the exact meteorsV/meteorsF streak layer after the heavenly bodies.
    bool compositeWindLightMeteors(
        ALMetalRenderTarget& target,
        const ALMetalWorldMeteorScene& scene,
        std::string* error = nullptr);

    // Add the exact procedural aurora dome after the meteor layer.
    bool compositeWindLightAurora(
        ALMetalRenderTarget& target,
        const ALMetalWorldAuroraScene& scene,
        std::string* error = nullptr);

    bool compositeWindLightClouds(
        ALMetalRenderTarget& target,
        const ALMetalWorldCloudScene& scene,
        std::string* error = nullptr);

    // Shade the retained world G-buffer with the deferred base-light owner:
    // ordinary-probe irradiance/radiance, sun/moon, SSAO and legacy/PBR
    // ambient semantics. The result remains offscreen until every downstream
    // deferred owner has completed successfully.
    std::unique_ptr<ALMetalRenderTarget> renderBaseLighting(
        const ALMetalWorldBaseLightingScene& scene,
        std::string* error = nullptr);

    // Original RenderDeferredAtmospheric=false starts accumulation from
    // transparent zero, then still runs local/projector/post-deferred work.
    // Clear color only; carry the exact borrowed G-buffer depth unchanged.
    // The G-buffer must outlive this target, as for borrow_depth above.
    std::unique_ptr<ALMetalRenderTarget> renderZeroLighting(
        const ALMetalRenderTarget& gbuffer,
        std::string* error = nullptr);

    // Main-only, ready-input transaction. Shares one RGBA16F/depth pass for
    // base, optional modern sky, point and projector draws. All CPU inputs
    // are borrowed only through this call. No encoder survives the call.
    // Decline leaves the current command untouched; failure poisons a native
    // prefix in the exact enclosing batch. Caller commits/publishes as usual.
    ALMetalWorldLightingChainResult renderMainLightingChain(
        const ALMetalWorldBaseLightingScene& base,
        const ALMetalWorldModernSkyScene* modern_sky,
        const ALMetalWorldLocalLightingScene& local,
        const ALMetalWorldProjectorLightingScene& projector,
        std::string* error = nullptr);

    // One-shot native-prefix fault used by contained cancellation tests.
    void failNextMainLightingChainAfterBaseForTesting() noexcept;

    // Probe-only unblurred lighting owner. An eligible Apple GPU keeps the
    // exact RG8 light map in tile memory between its original producer and
    // base-light draws. External maps, SSAO, unsupported devices/libraries
    // retain separate native passes. path is set only on successful output.
    std::unique_ptr<ALMetalRenderTarget> renderProbeLighting(
        const ALMetalWorldLightMapScene& light_map,
        const ALMetalWorldBaseLightingScene& base,
        std::string* error = nullptr,
        ALMetalProbeLightingPath* path = nullptr);
    bool supportsProbeLightingFusion() const noexcept;

    // Composite supported post-deferred impostor owners into an existing
    // native G-buffer target. Attachment zero and depth are loaded in place;
    // the remaining attachments are preserved byte-for-byte. Callers may
    // request a depth-derived coverage stamp after an opaque forward phase.
    bool compositeImpostorPostDeferred(
        ALMetalRenderTarget& target,
        const ALMetalWorldGBufferScene& scene,
        std::string* error = nullptr,
        std::shared_ptr<const ALMetalCommandCompletion>* completion_out = nullptr);

private:
    bool prepareTemporalWaterInputsPipeline(std::string* error);
    bool updateScreenSpaceReflectionHistoryInternal(
        const ALMetalRenderTarget& source,
        bool hdr,
        std::unique_ptr<ALMetalRenderTarget>& history,
        std::unique_ptr<ALMetalCommandBuffer>* publication,
        std::string* error);
    std::unique_ptr<ALMetalRenderTarget> renderInternal(
        const ALMetalWorldGBufferScene& scene,
        bool validated_shape,
        std::string* error,
        std::shared_ptr<ALMetalVisibilityResultBatch>* visibility_results);
    std::unique_ptr<ALMetalRenderTarget> renderBaseLightingInternal(
        const ALMetalWorldBaseLightingScene& scene,
        const ALMetalWorldLightMapScene* tile_light_map,
        std::string* error,
        const ALMetalWorldLocalLightingScene* local = nullptr,
        const ALMetalWorldProjectorLightingScene* projector = nullptr,
        const ALMetalWorldModernSkyScene* modern_sky = nullptr,
        bool* native_prefix = nullptr);
    enum class LightingAttachments { color_only, with_depth, with_ssr_tile };
    bool validateLocalLighting(const ALMetalRenderTarget& target,
        const ALMetalWorldLocalLightingScene& scene,
        std::string* error);
    bool encodeLocalLighting(ALMetalRenderEncoder& encoder,
        ALMetalCommandBuffer& command, const ALMetalWorldLocalLightingScene& scene,
        LightingAttachments attachments, std::string* error);
    bool prepareProjectorLighting(const ALMetalRenderTarget& target,
        const ALMetalWorldProjectorLightingScene& scene,
        bool& needs_shadows, std::string* error);
    bool encodeProjectorLighting(ALMetalRenderEncoder& encoder, ALMetalCommandBuffer& command,
        const ALMetalWorldProjectorLightingScene& scene,
        bool needs_shadows, LightingAttachments attachments, std::string* error);
    bool encodeModernSky(ALMetalRenderEncoder& encoder,
        const ALMetalWorldModernSkyScene& scene, std::string* error,
        const ALMetalRenderPipeline* tile_pipeline = nullptr);
    std::unique_ptr<ALMetalRenderTarget> renderExposureInternal(
        const ALMetalWorldExposureScene& scene, bool meter_only,
        std::string* error);
    static std::unique_ptr<ALMetalWorldGBufferRenderer> create(
        const ALMetalDevice& device, std::uint32_t max_anisotropy,
        bool initialize_diagnostics, std::string* error,
        std::shared_ptr<const ALMetalShaderLibrary> library = {});
    std::unique_ptr<ALMetalWorldGBufferRenderer> stageShaderReload(
        std::shared_ptr<const ALMetalShaderLibrary> library, std::string* error,
        bool allow_missing_optional = false);
    void commitShaderReload(std::unique_ptr<ALMetalWorldGBufferRenderer> replacement) noexcept;

    struct Impl;
    explicit ALMetalWorldGBufferRenderer(std::unique_ptr<Impl> impl);

    bool filterProbeRadiance(
        ALMetalTexture& source_cube,
        std::uint32_t valid_faces,
        std::uint32_t max_probe_lod,
        std::uint32_t output_mip_count,
        std::uint32_t sample_scale,
        ALMetalPixelFormat output_format,
        bool hero_probe,
        float probe_strength,
        std::unique_ptr<ALMetalTexture>& radiance_cube,
        std::string* error);
    std::unique_ptr<Impl> mImpl;
    friend class ALMetalShadowEncodingContext;
};

// One independent shadow view, with explicit ownership handoff.
// The owner begins, transfers exclusive context/scene access to its encoder,
// joins that encoder, then commits/cancels. No method dispatches a worker or
// synchronizes concurrent calls on this same context. Immutable executable
// objects are shared; all command/arena/material/target/scratch state is private.
class ALMetalShadowEncodingContext final
{
public:
    ALMetalShadowEncodingContext(const ALMetalShadowEncodingContext&) = delete;
    ALMetalShadowEncodingContext& operator=(const ALMetalShadowEncodingContext&) = delete;
    ~ALMetalShadowEncodingContext();

    // Standalone begin's nonblocking local bound: at most one uncompleted
    // standalone command per context. Adopt uses the original shared authority.
    // This is NOT global shadow admission. The caller must acquire its outer
    // frame/submission budget before begin and pass that exact lifetime owner;
    // a separate context never grants another main-renderer admission ticket.
    bool slotAvailable() const noexcept;
    bool begin(std::uint64_t frame, std::shared_ptr<const void> submission_owner,
               const std::string& label, std::string* error = nullptr);
    // Owner-only alternative to begin: transfer the EXACT already-admitted
    // independent shadow command, ticket, completion and settlement observers.
    // Both serial and private consumers retain the original 2-group x6 bound;
    // adopted commands never use the preliminary standalone local-one cap.
    // A borrowed world/probe transaction is rejected without consuming it.
    bool adopt(ALMetalWorldGBufferRenderer& owner, std::uint64_t frame,
               std::string* error = nullptr);
    // One captured view per begin. Nonempty views require source_owner; it
    // pins all borrowed batches' native generations and poses. CPU batches
    // need survive only this call. Frozen queries are supported; query tickets
    // and pool mutations stay with the caller.
    // Any failure poisons the transaction, including preflight failures.
    bool encode(ALMetalTexture& destination, std::uint32_t destination_slice,
                const ALMetalWorldSpotShadowScene& scene,
                std::string* error = nullptr,
                std::shared_ptr<ALMetalVisibilityResultBatch>* visibility_results = nullptr);
    bool commit(std::string* error = nullptr);
    void cancel() noexcept;
    bool active() const noexcept;
    std::shared_ptr<const ALMetalCommandCompletion> completion() const noexcept;
    std::uint64_t shaderGeneration() const noexcept;
    std::uint32_t anisotropy() const noexcept;
    ALMetalWorldFrameDataStats frameDataStats() const noexcept;
    ALMetalShadowIndirectStats shadowIndirectStats() const noexcept;
    ALMetalWorldConstantStats constantStats() const noexcept;

private:
    struct Impl;
    explicit ALMetalShadowEncodingContext(std::unique_ptr<Impl> impl);
    std::unique_ptr<Impl> mImpl;
    friend class ALMetalWorldGBufferRenderer;
};
