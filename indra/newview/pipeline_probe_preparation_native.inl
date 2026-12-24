// SPDX-License-Identifier: LGPL-2.1-or-later
// Included only in pipeline.cpp, after the exact native transform builders.
namespace
{
struct ProbeCaptureTimer
{
    ALProbePreparation::Stats* stats=ALProbePreparation::current;
    U64 start=stats ? ALResidencyCensus::cpu() : 0;
    bool post;
    explicit ProbeCaptureTimer(bool forward) : post(forward) {}
    ~ProbeCaptureTimer()
    {
        if (stats) (post ? stats->postCPU : stats->directCPU)+=ALResidencyCensus::cpu()-start;
    }
};

template<class Capture>
bool outsideProbeFace(const Capture& capture, const LLDrawInfo& params, U32 family, bool glow,
                      const ALScenePublicationNative::WorldFlavor* flavor=nullptr)
{
    namespace P=ALProbePreparation;
    auto* p=P::current;
    if (!p || !capture.direct_probe_scene_active) return false;
    const bool rigid=!capture.rigged && !params.mAvatar && !params.mSkinInfo;
    const bool post=capture.world_post_deferred_active;
    ++p->infos;
    p->opaque+=!post;
    p->indices+=params.mCount;
    p->rigid+=rigid && !params.mModelMatrix;
    p->dynamic+=rigid && params.mModelMatrix;
    p->rigged+=!rigid;
    p->masked+=capture.alpha_mask || capture.material_alpha_mode==2;
    p->alpha+=capture.world_pre_water_alpha_active || capture.world_post_water_alpha_active;
    p->glow+=glow || capture.pbr_glow;
    p->fullbright+=params.mFullbright || capture.impostor_fullbright;
    p->pbr+=family==2;
    if (!P::mayFilter(p->mask,rigid,params.mCount,post,
        capture.world_pre_water_alpha_active || capture.world_post_water_alpha_active,
        glow || capture.pbr_glow)) return false;

    // Guarded publication discovers protected aliases. Never skip a first
    // publication or a coverage/glow decorator that can add protections.
    if (ALProbeMips::guarded)
    {
        if (post || glow || capture.alpha_mask || capture.material_alpha_mode ||
            params.mFullbright || capture.impostor_fullbright || capture.pbr_glow) return false;
        const auto& state=params.metalSourcePublication();
        if (!state || state->dirty() || !state->publication() || !flavor) return false;
        auto key=*flavor;
        if (!family) key.indexed_textures&=params.mTextureList.size()>1;
        const auto* payload=static_cast<const ALScenePublicationNative::Payload*>(state->publication().get());
        const auto* existing=ALScenePublicationNative::findWorld(*payload,key.key());
        if (!existing || ALProbeMips::sensitive(*existing)) return false;
    }
    const auto* v=params.mVertexBuffer.get();
    if (!v || !v->hasDataType(LLVertexBuffer::TYPE_VERTEX) ||
        !v->hasPublishedMetalVertexBuffer() || !v->hasPublishedMetalIndexBuffer() ||
        !v->getMappedData() || !v->getMappedIndices()) return false;
    const P::Key k{v->nativePublication().identity(),v->getContentStamp(),
        v->getMetalVertexPublicationRevision(),v->getMetalIndexPublicationRevision(),
        v->getOffset(LLVertexBuffer::TYPE_VERTEX),v->getNumVerts(),params.mOffset,
        params.mCount,v->getIndexStride()};
    if (k.first>v->getNumIndices() || k.count>v->getNumIndices()-k.first) return false;
    const auto* box=p->bounds(k,[&] {
        return P::measure(k,v->getMappedData(),v->getSize(),v->getMappedIndices(),v->getIndicesSize());
    });
    if (!box) return false;
    LLMatrix4a mv,mvp;
    buildMetalWorldDrawMatrices(params,mv,mvp);
    return p->reject(*box,mvp.getF32ptr(),k.count,!post);
}

// Only the last rigid transform, by value. Both camera matrices and the
// optional current model are inputs. Do not copy UV, pose or material data.
struct ProbeTransforms
{
    LLMatrix4a eye, projection, model, view, inverse, clip;
    bool valid=false, modeled=false;
    bool get(const LLDrawInfo& info, LLMatrix4a& mv, LLMatrix4a& inv, LLMatrix4a& mvp)
    {
        auto& stats=*ALProbePreparation::current;
        ++stats.transformed;
        const auto& camera=LLViewerCamera::getCurrent();
        const auto same=[](const LLMatrix4a& a,const LLMatrix4a& b) {
            return std::memcmp(a.getF32ptr(),b.getF32ptr(),16*sizeof(float))==0;
        };
        if (valid && modeled==bool(info.mModelMatrix) && same(eye,camera.getModelview()) &&
            same(projection,camera.getProjection()) && (!modeled || same(model,*info.mModelMatrix)))
        {
            ++stats.shared;
            mv=view; inv=inverse; mvp=clip;
            return true;
        }
        valid=buildMetalWorldDrawMatrices(info,mv,inv,mvp);
        if (!valid) return false;
        modeled=info.mModelMatrix!=nullptr;
        if (modeled) model=*info.mModelMatrix;
        eye=camera.getModelview(); projection=camera.getProjection();
        view=mv; inverse=inv; clip=mvp;
        return true;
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
        probeTransforms=p && (p->mask&ALProbePreparation::reuse) ? &local : nullptr;
    }
    ~ProbeTransformScope() { probeTransforms=previous; }
};
}

#include "../almetal/almetalproberecipe.h"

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
    auto& s=*ALProbePreparation::current;
    auto& slot=(*owner)[from.bucket()];
    s.replacements+=bool(slot);
    ++s.stored;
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
    if (!p || !(p->mask&P::recipes) || !capture.direct_probe_scene_active ||
        capture.rigged || info.mAvatar || info.mSkinInfo || !info.mVertexBuffer ||
        flavor.animated_source || flavor.native_resources || flavor.cohort_source || flavor.cohort_bounds ||
        flavor.visibility_bounds || !info.mVertexBuffer->hasPublishedMetalVertexBuffer() ||
        !info.mVertexBuffer->hasPublishedMetalIndexBuffer()) return nullptr;
    // Leave all resident variants and genuine transient readers to the
    // normal factory, including working-set touches and capability promotion.
    const auto& state=info.metalSourcePublication();
    if (state->publication()) return nullptr;
    if (const auto& m=info.mMetalShadowSource; m && m->native_scene_revision==state->revision() &&
        !m->native_scene_transient.expired()) return nullptr;
    info.observeMetalSourceDependencies();
    key=probeProducer(info,flavor);
    ++p->probes;
    auto& table=probeRecipes();
    if (!table) return nullptr;
    auto& r=(*table)[key.bucket()];
    if (!r || r->from.id!=key.id || r->from.flavor!=key.flavor) return nullptr;
    if (key!=r->from) { ++p->stale; return nullptr; }
    if (!r->restore(key,[&](std::shared_ptr<const void> item) {
        capture.world_resources->retain(std::move(item));
        ++p->leases;
    })) { ++p->expired; return nullptr; }
    // Resource pointers are safe to inspect only after the weak locks.
    if (r->prototype.vertices!=info.mVertexBuffer->getMetalVertexBuffer() ||
        r->prototype.indices!=info.mVertexBuffer->getMetalIndexBuffer() ||
        state->publication() || probeProducer(info,flavor)!=key) { ++p->stale; return nullptr; }
    ++p->recovered;
    return &r->prototype;
}
}
