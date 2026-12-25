// Execute the actual volume methods, controlling only their external dependencies.
// This checks routing and dirty-bit composition. Metal publication has separate tests.
#include "alriggedappearance.h"
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

using U8 = std::uint8_t;
using U32 = std::uint32_t;
using S32 = std::int32_t;
using F32 = float;
#define LL_PROFILE_ZONE_SCOPED_CATEGORY_VOLUME
#define LL_PROFILE_ZONE_NAMED_CATEGORY_VOLUME(name)
#define LL_WARNS(tag) std::cerr
#define LL_ENDL std::endl

struct LLColor4
{
    float mV[4] = {1, 1, 1, 1};
    bool operator==(const LLColor4&) const = default;
};
struct LLTextureEntry
{
    F32 glow = .5f;
    LLColor4 tint;
    bool selected = false, pbr = false, media = false;
    bool isSelected() const { return selected; }
    bool getGLTFRenderMaterial() const { return pbr; }
    bool getMediaFlags() const { return media; }
    const LLColor4& getColor() const { return tint; }
    float getGlow() const { return glow; }
};
struct LLPrimitive
{
    LLTextureEntry te[2];
    LLTextureEntry* getTE(U8 i) const { return const_cast<LLTextureEntry*>(&te[i]); }
    int getNumTEs() const { return 2; }
    S32 setTEColor(U8 i, LLColor4 v) { te[i].tint = v; return 1; }
};
struct LLMeshSkinInfo {};
struct LLVOAvatar {};
struct LLVolumeFace { int mNumVertices = 5, mNumIndices = 9; };
struct LLVolume
{
    LLVolumeFace shape[2];
    bool loaded = true;
    bool isMeshAssetLoaded() const { return loaded; }
    int getNumVolumeFaces() const { return 2; }
    const LLVolumeFace& getVolumeFace(int i) const { return shape[i]; }
};
struct LLVertexBuffer
{
    enum Type { TYPE_COLOR = 1, TYPE_EMISSIVE = 2 };
    int planes = 3;
    bool vertices = true, indices = true;
    bool hasDataType(Type t) const { return planes & t; }
    bool hasPublishedMetalVertexBuffer() const { return vertices; }
    bool hasPublishedMetalIndexBuffer() const { return indices; }
    U32 getNumVerts() const { return 16; }
    U32 getNumIndices() const { return 18; }
};
struct LLFace
{
    enum { RIGGED = 0x40 };
    int index = 0;
    bool rigged = true, mTextureMatrix = false;
    LLVertexBuffer* buffer = nullptr;
    LLMeshSkinInfo* mSkinInfo = nullptr;
    LLVOAvatar* mAvatar = nullptr;
    LLVertexBuffer* getVertexBuffer() const { return buffer; }
    bool isState(int) const { return rigged; }
    int getTEOffset() const { return index; }
    U32 getGeomIndex() const { return 8 * index; }
    U32 getGeomCount() const { return 8; }
    int getIndicesStart() const { return 9 * index; }
    U32 getIndicesCount() const { return 9; }
};
struct LLSpatialGroup
{
    enum { GEOM_DIRTY = 16, ALPHA_DIRTY = 32, MESH_DIRTY = 256 };
    int bits = 0;
    bool queued = false, dead = false;
    void dirtyMesh() { bits |= MESH_DIRTY; }
    bool hasState(int mask) const { return bits & mask; }
    bool isDead() const { return dead; }
};
struct LLDrawable
{
    enum { REBUILD_VOLUME=0x100, REBUILD_TCOORD=0x200, REBUILD_COLOR=0x400, REBUILD_POSITION=0x800,
           REBUILD_ALL=0xf00, REBUILD_RIGGED=0x1000, RIGGED=0x200000 };
    LLSpatialGroup* group = nullptr;
    LLFace faces[2];
    int bits = RIGGED;
    bool dead = false, fresh = false;
    bool isState(int mask) const { return bits & mask; }
    void setState(int mask) { bits |= mask; }
    void clearState(int mask) { bits &= ~mask; }
    LLSpatialGroup* getSpatialGroup() const { return group; }
    LLFace* getFace(int i) { return &faces[i]; }
    int getNumFaces() const { return 2; }
    bool isNew() const { return fresh; }
    bool isDead() const { return dead; }
    bool isFinite3() const { return true; }
    LLDrawable* getSpatialExtents() { return this; }
};
struct LLPipeline
{
    inline static int sCompiles = 0;
    void markTextured(LLDrawable* d) { d->setState(LLDrawable::REBUILD_TCOORD | LLDrawable::REBUILD_COLOR); }
    void markRebuild(LLDrawable* d, int flags) { d->setState(flags); }
    void markRebuild(LLSpatialGroup* g) { g->queued = true; }
} gPipeline;
struct MeshRepo { bool meshRezEnabled() const { return true; } } gMeshRepo;
struct LLViewerObject : LLPrimitive
{
    S32 setTEGlow(U8 i, float g)
    {
        if (te[i].glow == g) return 0;
        te[i].glow = g;
        return 1;
    }
    bool updateGeometry(LLDrawable*) { return true; }
};
struct LLVOVolume : LLViewerObject
{
    LLSpatialGroup group;
    LLDrawable drawable;
    LLVolume volume;
    LLVertexBuffer buffer;
    LLMeshSkinInfo skin;
    LLVOAvatar avatar;
    struct DrawableRef
    {
        LLDrawable* p;
        operator LLDrawable*() const { return p; }
        LLDrawable* operator->() const { return p; }
        bool notNull() const { return p; }
        bool isNull() const { return !p; }
    } mDrawable{&drawable};
    struct Impl { bool doUpdateGeometry(LLDrawable*) { return true; } } *mVolumeImpl = nullptr;
    bool mColorChanged = false, mRiggedGlowChanged = false, mFaceMappingChanged = false;
    bool mVolumeChanged = false, mSculptChanged = false, mLODChanged = false;
    bool selected = false, mTextureAnimp = false, attached = true, lateLOD = false;
    int mNumFaces = 2, mID = 0;
    LLVOVolume()
    {
        drawable.group = &group;
        for (int i=0; i<2; ++i) drawable.faces[i] = {i,true,false,&buffer,&skin,&avatar};
    }
    const LLVolume* getVolume() const { return &volume; }
    const LLMeshSkinInfo* getSkinInfo() const { return &skin; }
    const LLVOAvatar* getAvatar() const { return &avatar; }
    bool isAttachment() const { return attached; }
    bool isSelected() const { return selected; }
    bool isMesh() const { return true; }
    bool isNoLOD() const { return false; }
    bool isAnimatedObject() const { return false; }
    struct Rig { bool present = false; bool notNull() const { return present; } } mRiggedVolume;
    bool getRiggedVolume() const { return mRiggedVolume.present; }
    void shrinkWrap() {}
    void regenFaces() {}
    void updateRiggedVolume(bool) {}
    void updateRelativeXform() {}
    void updateFaceFlags() {}
    void genBBoxes(bool, bool = false) {}
    bool lodOrSculptChanged(LLDrawable* d, bool&, bool&)
    {
        if (lateLOD) d->setState(LLDrawable::REBUILD_VOLUME);
        return false;
    }
    void dirtyMesh() { drawable.setState(LLDrawable::REBUILD_ALL); }
    void dirtySpatialGroup()
    {
        drawable.group->bits |= LLSpatialGroup::GEOM_DIRTY;
        gPipeline.markRebuild(drawable.group);
    }
    S32 setTEColor(U8, const LLColor4&);
    S32 setTEGlow(U8, F32);
    bool canRefreshRiggedGlow(LLDrawable*, LLSpatialGroup*) const;
    bool updateGeometry(LLDrawable*);
};

// @PRODUCTION@

static void check(bool result, const char* message)
{
    if (!result) throw std::runtime_error(message);
}
static int cases;
static void route(LLVOVolume& v, bool full, const char* name)
{
    auto* g = v.drawable.group;
    check(v.updateGeometry(&v.drawable), name);
    check(g->queued && g->hasState(LLSpatialGroup::MESH_DIRTY), name);
    check(g->hasState(LLSpatialGroup::GEOM_DIRTY) == full, name);
    check(full || v.drawable.isState(LLDrawable::REBUILD_COLOR), name);
    check(!v.mRiggedGlowChanged && !v.mColorChanged && !v.mFaceMappingChanged, name);
    ++cases;
}

int main()
{
    const LLColor4 rgb{{.2f,.4f,.1f,1.f}}, alpha{{.2f,.4f,.1f,.5f}};
    LLVOVolume v;
    check(!v.setTEColor(0, {}) && !v.setTEGlow(1, .5f) && !v.mColorChanged && !v.mRiggedGlowChanged, "unchanged");
    v.setTEGlow(1,.6f);
    route(v, false, "intensity");
    LLVOVolume tint;
    tint.setTEColor(0,rgb);
    check(tint.drawable.isState(LLDrawable::REBUILD_POSITION), "preserve tint bounds");
    route(tint, true, "tint");
    v.setTEGlow(1,.1f);
    v.setTEColor(0,rgb);
    route(v, true, "combined");
    LLVOVolume multiple;
    multiple.setTEGlow(0,.001f);
    multiple.setTEGlow(1,.8f);
    multiple.setTEGlow(0,1.f);
    route(multiple,false,"multiple positive changes");
    for (bool reverse : {false,true})
    {
        LLVOVolume first, second;
        second.drawable.group = &first.group;
        first.setTEGlow(0,.7f);
        second.setTEGlow(1,0.f);
        route(reverse ? second : first, reverse, "first group member");
        route(reverse ? first : second, true, "second group member");
        LLVOVolume mix;
        if (reverse) mix.mFaceMappingChanged = true;
        mix.setTEGlow(0,.1f);
        if (!reverse) mix.mFaceMappingChanged = true;
        route(mix,true,"material and glow");
    }
    for (float end : {0.f,-1.f,1.1f,std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN()})
    {
        LLVOVolume invalid;
        invalid.setTEGlow(0,end);
        invalid.setTEGlow(0,.8f);
        route(invalid,true,"glow boundary or nonfinite, then valid");
    }
    auto fallback = [&](const char* name, auto change)
    {
        LLVOVolume object;
        object.setTEGlow(0,.3f);
        change(object);
        route(object,true,name);
    };
    fallback("alpha", [&](auto& o){ o.setTEColor(0,alpha); });
    fallback("alpha reverted", [&](auto& o){ o.setTEColor(0,alpha); o.setTEColor(0,rgb); });
    fallback("volume", [](auto& o){ o.mVolumeChanged = true; });
    fallback("LOD", [](auto& o){ o.mLODChanged = true; });
    fallback("color and late LOD", [&](auto& o){ o.setTEColor(1,rgb); o.lateLOD = true; });
    fallback("recent selection", [](auto& o){ o.mRiggedVolume.present = true; });
    fallback("texture matrix", [](auto& o){ o.drawable.faces[1].mTextureMatrix = true; });
    fallback("rigged flag", [](auto& o){ o.drawable.faces[1].rigged = false; });
    fallback("stronger request", [](auto& o){ o.drawable.setState(LLDrawable::REBUILD_VOLUME); });
    fallback("earlier full request", [](auto& o){ o.group.bits |= LLSpatialGroup::GEOM_DIRTY; });
    fallback("alpha and mapping", [&](auto& o){ o.setTEColor(0,alpha); o.mFaceMappingChanged = true; });
    fallback("RGB and alpha", [&](auto& o){ o.setTEColor(0,rgb); o.setTEColor(0,alpha); });
    fallback("sculpt", [](auto& o){ o.mSculptChanged = true; });
    fallback("ownership", [](auto& o){ o.attached = false; });
    fallback("missing asset", [](auto& o){ o.volume.loaded = false; });
    fallback("alpha group", [](auto& o){ o.group.bits |= LLSpatialGroup::ALPHA_DIRTY; });
    fallback("position", [](auto& o){ o.drawable.setState(LLDrawable::REBUILD_POSITION); });
    fallback("pose", [](auto& o){ o.drawable.setState(LLDrawable::REBUILD_RIGGED); });
    fallback("nonrigged", [](auto& o){ o.drawable.clearState(LLDrawable::RIGGED); });
    fallback("new drawable", [](auto& o){ o.drawable.fresh = true; });
    fallback("removed", [](auto& o){ o.drawable.dead = true; });
    fallback("replaced avatar", [](auto& o){ o.drawable.faces[1].mAvatar = nullptr; });
    fallback("skin", [](auto& o){ o.drawable.faces[1].mSkinInfo = nullptr; });
    fallback("animated UV", [](auto& o){ o.mTextureAnimp = true; });
    fallback("selection", [](auto& o){ o.te[1].selected = true; });
    fallback("PBR", [](auto& o){ o.te[1].pbr = true; });
    fallback("media", [](auto& o){ o.te[1].media = true; });
    fallback("no buffer", [](auto& o){ o.drawable.faces[1].buffer = nullptr; });
    fallback("unpublished vertices", [](auto& o){ o.buffer.vertices = false; });
    fallback("unpublished indices", [](auto& o){ o.buffer.indices = false; });
    fallback("no emission", [](auto& o){ o.buffer.planes = 1; });
    fallback("no tint", [](auto& o){ o.buffer.planes = 2; });
    fallback("face count", [](auto& o){ o.mNumFaces = 1; });
    fallback("range", [](auto& o){ o.volume.shape[1].mNumVertices = 9; });
    fallback("topology", [](auto& o){ o.volume.shape[1].mNumIndices = 6; });
    check(!ALRiggedAppearance::Range{0xfffffffcu,8,16}.fits(8),"overflow");
    std::cout << cases << " routing cases passed\n";
}
