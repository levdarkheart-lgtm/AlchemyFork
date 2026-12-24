#include "../almetal/almetalproberecipe.h"
// SPDX-License-Identifier: LGPL-2.1-or-later
// Included only in pipeline.cpp, after the exact native transform builders.
namespace
{
bool probeMaterialKnown(const LLDrawInfo&, ALScenePublicationNative::WorldFlavor);

template<class Capture>
bool outsideProbeFace(const Capture& capture, const LLDrawInfo& params,
                      const ALScenePublicationNative::WorldFlavor& flavor)
{
    namespace P = ALProbePreparation;
    auto* p = P::current;
    if (!p || !capture.direct_probe_scene_active || capture.temporal_effective ||
        !P::mayFilter(!capture.rigged && !params.mAvatar && !params.mSkinInfo,
                      params.mCount, capture.world_post_deferred_active,
                      capture.world_pre_water_alpha_active || capture.world_post_water_alpha_active,
                      capture.legacy_glow || capture.pbr_glow)) return false;

    // Native scalar batches are triangles, with zero base vertex, positions
    // stored as float4 and an index offset measured in elements.
    const auto* v=params.mVertexBuffer.get();
    if (!v || !v->hasDataType(LLVertexBuffer::TYPE_VERTEX) ||
        !v->hasPublishedMetalVertexBuffer() || !v->hasPublishedMetalIndexBuffer() ||
        !v->getMappedData() || !v->getMappedIndices()) return false;
    const P::Key k{v->nativePublication().identity(),v->getContentStamp(),
        v->getMetalVertexPublicationRevision(),v->getMetalIndexPublicationRevision(),
        v->getOffset(LLVertexBuffer::TYPE_VERTEX),v->getNumVerts(),params.mOffset,
        params.mCount,v->getIndexStride(),params.mStart,params.mEnd};
    if (k.first>v->getNumIndices() || k.count>v->getNumIndices()-k.first) return false;
    const auto* box=p->bounds(k,[&] {
        return P::measure(k,v->getMappedData(),v->getSize(),v->getMappedIndices(),v->getIndicesSize());
    });
    if (!box) return false;
    LLMatrix4a mv,mvp;
    buildMetalWorldDrawMatrices(params,mv,mvp);
    if (!p->reject(*box, mvp.getF32ptr())) return false;
    // Do this additional lookup only for actual exclusions. A first, late,
    // or changed role must be allowed to publish its protection information.
    return !ALProbeMips::ordinary ||
        (!capture.alpha_mask && !capture.material_alpha_mode && !params.mFullbright &&
         !capture.impostor_fullbright && probeMaterialKnown(params, flavor));
}

// Only the last rigid transform, by value. Both camera matrices and the
// optional current model are inputs. Do not copy UV, pose or material data.
struct ProbeTransforms
{
    ALProbePreparation::Transforms<LLMatrix4a> last;
    bool get(const LLDrawInfo& info, LLMatrix4a& mv, LLMatrix4a& inv, LLMatrix4a& mvp)
    {
        const auto& camera = LLViewerCamera::getCurrent();
        return last.resolve(camera.getModelview(), camera.getProjection(), info.mModelMatrix,
                            mv, inv, mvp, [&] {
            return buildMetalWorldDrawMatrices(info, mv, inv, mvp);
        });
    }
};
thread_local ProbeTransforms* probeTransforms=nullptr;
struct ProbeTransformScope
{
    ProbeTransforms local;
    ProbeTransforms* previous=probeTransforms;
    ProbeTransformScope()
    {
        auto* p=ALProbePreparation::current;
        probeTransforms=p ? &local : nullptr;
    }
    ~ProbeTransformScope() { probeTransforms=previous; }
};
}


namespace
{
using ProbeRecipe=ALProbePreparation::Recipe<ALMetalWorldSimpleBatch>;
using ProbeRecipes=std::array<std::unique_ptr<ProbeRecipe>,16384>;
std::unique_ptr<ProbeRecipes>& probeRecipes()
{
    static thread_local std::unique_ptr<ProbeRecipes> table;
    return table;
}

ALProbePreparation::Producer probeProducer(const LLDrawInfo& info,
                                          ALScenePublicationNative::WorldFlavor flavor)
{
    const auto& state=info.metalSourcePublication();
    const auto& v=*info.mVertexBuffer;
    if (flavor.family==ALScenePublicationNative::WorldFamily::simple)
        flavor.indexed_textures&=info.mTextureList.size()>1;
    return {state->identity(),state->revision(),info.metalSourceLayoutRevision(),flavor.key(),
        v.nativePublication().identity(),v.getContentStamp(),v.getMetalVertexPublicationRevision(),
        v.getMetalIndexPublicationRevision(),info.mOffset,info.mCount};
}

bool probeMaterialKnown(const LLDrawInfo& info, ALScenePublicationNative::WorldFlavor flavor)
{
    info.observeMetalSourceDependencies();
    const auto& state = info.metalSourcePublication();
    if (!state) return false;
    if (flavor.family == ALScenePublicationNative::WorldFamily::simple)
        flavor.indexed_textures &= info.mTextureList.size() > 1;
    if (const auto& owner = state->publication())
    {
        const auto* payload = static_cast<const ALScenePublicationNative::Payload*>(owner.get());
        return !state->dirty() && payload->producer_revision == state->revision() &&
               ALScenePublicationNative::findWorld(*payload, flavor.key());
    }
    const auto& table = probeRecipes();
    if (!table) return false;
    const auto key = probeProducer(info, flavor);
    const auto& entry = (*table)[key.bucket()];
    if (!entry || entry->from != key) return false;
    // No raw pointer is accessed. A dead alias cannot prove that the
    // current backing was protected by this publication.
    for (const auto& owner : entry->inputs)
        if (owner.expired()) return false;
    return true;
}

void storeProbeRecipe(const ALProbePreparation::Producer& from,
                      const ALScenePublicationNative::WorldLease& source) noexcept
try
{
    const auto& b=*source.prototype;
    const auto& p=*source.owner;
    if (p.producer_revision!=from.revision || b.temporal_instance_id!=from.id ||
        b.temporal_material_revision!=from.revision || b.terrain_pass || b.terrain_texture_owner ||
        b.impostor_texture_owner || b.normal_texture || b.skin_palette || b.skin_palette_record ||
        b.body_palette_record || b.avatar_skinning || b.avatar_rigid || b.avatar_cloth ||
        !p.vertices || !p.indices || p.vertices.get()!=b.vertices || p.indices.get()!=b.indices) return;
    std::vector<std::shared_ptr<const ALMetalTexture>> images;
    if (!ALScenePublicationNative::collectWorldImages(p,b,images) || images.size()+2>ProbeRecipe::limit)
        return;
    auto r=std::make_unique<ProbeRecipe>();
    r->from=from;
    r->inputs.reserve(2+images.size());
    r->inputs.emplace_back(p.vertices);
    r->inputs.emplace_back(p.indices);
    for (const auto& t:images) r->inputs.emplace_back(t);
    r->prototype=b;
    // Keep shader input values, never a native table, declaration, or its
    // leases. The existing scalar renderer can pack current constants from
    // these exact sealed values. It still selects the live image role.
    r->prototype.native_material_source.reset();
    r->prototype.native_resource_source.reset();
    if (!r->prototype.freezeCpuSlots()) return;
    auto& owner=probeRecipes();
    if (!owner)
    {
        owner=std::make_unique<ProbeRecipes>();
        ALProbePreparation::releaseRecipes=[] { probeRecipes().reset(); };
    }
    auto& slot=(*owner)[from.bucket()];
    slot=std::move(r);
}
catch (const std::bad_alloc&) {} // Optional. The current native source remains valid.

template<class Capture>
const ALMetalWorldSimpleBatch* tryProbeRecipe(const LLDrawInfo& info,
    const ALScenePublicationNative::WorldFlavor& flavor, Capture& capture,
    ALProbePreparation::Producer& key)
{
    namespace P=ALProbePreparation;
    auto* p=P::current;
    if (!p || !capture.direct_probe_scene_active ||
        capture.rigged || info.mAvatar || info.mSkinInfo || !info.mVertexBuffer ||
        flavor.animated_source || flavor.native_resources || flavor.cohort_source || flavor.cohort_bounds ||
        flavor.visibility_bounds || !info.mVertexBuffer->hasPublishedMetalVertexBuffer() ||
        !info.mVertexBuffer->hasPublishedMetalIndexBuffer()) return nullptr;
    // Leave all resident variants and genuine transient readers to the
    // normal factory, including working-set touches and capability promotion.
    const auto& state=info.metalSourcePublication();
    if (!state || state->publication()) return nullptr;
    if (const auto& m=info.mMetalShadowSource; m && m->native_scene_revision==state->revision() &&
        !m->native_scene_transient.expired()) return nullptr;
    info.observeMetalSourceDependencies();
    key=probeProducer(info,flavor);
    auto& table=probeRecipes();
    if (!table) return nullptr;
    auto& r=(*table)[key.bucket()];
    if (!r || r->from != key) return nullptr;
    if (!r->restore(key,[&](std::shared_ptr<const void> item) {
        capture.world_resources->retain(std::move(item));
    })) return nullptr;
    // Resource pointers are safe to inspect only after the weak locks.
    if (r->prototype.vertices!=info.mVertexBuffer->getMetalVertexBuffer() ||
        r->prototype.indices!=info.mVertexBuffer->getMetalIndexBuffer() ||
        state->publication() || probeProducer(info,flavor)!=key) return nullptr;
    return &r->prototype;
}
}
