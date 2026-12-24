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
    if (!(p->mask&P::filter) || !rigid || !params.mCount) return false;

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
