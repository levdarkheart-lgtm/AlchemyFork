// Production material dispatch with controlled asset, simulator and texture-entry state.

#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <functional>
#include <iostream>
#include <memory>
#include <utility>
#include <variant>
#include <vector>

using S32 = int;
using U8 = std::uint8_t;
using U32 = std::uint32_t;
#define U8_MAX UINT8_MAX
#define llassert(expr) assert(expr)
using std::max;
using std::min;
#define llmax max
#define llmin min

struct LLUUID
{
    int value = 0;
    static const LLUUID null;
    bool isNull() const { return value == 0; }
    bool notNull() const { return value != 0; }
    bool operator==(const LLUUID&) const = default;
};
const LLUUID LLUUID::null;

// Controlled field transport for the production pack/unpack methods.
struct LLDataPacker
{
    std::vector<std::variant<U8, LLUUID>> fields;
    size_t cursor = 0;

    bool packU8(U8 value, const char*) { fields.emplace_back(value); return true; }
    bool packUUID(const LLUUID& value, const char*) { fields.emplace_back(value); return true; }
    bool unpackU8(U8& value, const char*) { value = std::get<U8>(fields.at(cursor++)); return true; }
    bool unpackUUID(LLUUID& value, const char*) { value = std::get<LLUUID>(fields.at(cursor++)); return true; }
};

template<typename T>
using LLPointer = T*;

class LLRenderMaterialParams
{
    struct Entry { U8 te_idx; LLUUID id; };
    std::vector<Entry> mEntries;
    const LLUUID* findMaterial(U8 te) const;
public:
    bool pack(LLDataPacker& dp) const;
    bool unpack(LLDataPacker& dp);
    void setMaterial(U8 te, const LLUUID& id);
    bool hasMaterial(U8 te) const;
    const LLUUID& getMaterial(U8 te) const;
    const LLUUID& getMaterialFor(U8 te, U8 region_faces) const;
};

struct LLVolume
{
    struct Params { bool isMeshSculpt() const { return true; } };
    struct Profile { std::vector<int> mFaces = {0}; } profile;
    Params getParams() const { return {}; }
    const Profile& getProfile() const { return profile; }
};

struct LLGLTFMaterial {};
struct LLFetchedGLTFMaterial : LLGLTFMaterial
{
    bool pending = false;
    bool defer = false;
    std::vector<std::function<void()>> completions;
    bool hasPendingAsset() const { return pending; }
    void onRenderMaterialComplete(std::function<void()> callback)
    {
        if (!defer)
        {
            callback(); // Loaded material or retry fallback.
        }
        if (pending)
        {
            completions.push_back(std::move(callback));
        }
    }
    void finish()
    {
        pending = defer = false;
        auto callbacks = std::move(completions);
        for (auto& callback : callbacks)
        {
            callback();
        }
    }
};

struct LLTextureEntry
{
    LLGLTFMaterial* base = nullptr;
    int own_override = 0;
    int render_override = 0;
    LLGLTFMaterial* getGLTFRenderMaterial() const { return base; }
    void setGLTFRenderMaterial(LLGLTFMaterial*) { render_override = 0; }
    LLGLTFMaterial* getGLTFMaterial() const { return base; }
    void setGLTFMaterial(LLGLTFMaterial* material, bool) { base = material; }
    bool setBaseMaterial() { return std::exchange(own_override, 0) != 0; }
};

struct LLViewerRegion
{
    std::array<int, 4> overrides = {9, 9, 9, 9};
    std::array<bool, 4> named = {true, false, false, true};
    std::array<bool, 4> held{};
    bool namesGLTFOverride(U32 local, const LLUUID& id, S32 face) const
    {
        return local == 1 && id == LLUUID{1} && named[face];
    }
    void holdGLTFOverride(U32 local, const LLUUID& id, S32 face)
    {
        assert((local == 1 && id == LLUUID{1}));
        held[face] = true;
    }
};

struct LLNetworkData { enum { PARAMS_RENDER_MATERIAL }; };

struct LLViewerObject
{
    LLVolume volume;
    LLViewerRegion region;
    std::array<LLTextureEntry, 4> faces;
    bool local = false;
    bool active_block = false;
    int new_blocks = 0;
    std::unique_ptr<LLRenderMaterialParams> params;
    struct ExtraParameter { LLRenderMaterialParams* data; } extra;

    U8 getNumTEs() const { return static_cast<U8>(faces.size()); }
    const LLVolume* getVolume() const { return &volume; }
    const LLTextureEntry* getTE(U8 face) const { return &faces[face]; }
    LLTextureEntry* getTE(U8 face) { return &faces[face]; }
    LLViewerRegion* getRegion() { return &region; }
    const LLUUID& getID() const { static const LLUUID id{1}; return id; }
    U32 getLocalID() const { return 1; }
    bool isLocalOnly() const { return local; }
    LLRenderMaterialParams* getRenderMaterialParams() const { return active_block ? params.get() : nullptr; }
    auto* createNewParameterEntry(int)
    {
        ++new_blocks;
        params = std::make_unique<LLRenderMaterialParams>();
        extra.data = params.get();
        return &extra;
    }
    void setHasRenderMaterialParams(bool active) { active_block = active; }
    void initRenderMaterial(U8 face) { faces[face].render_override = faces[face].own_override; }
    void updateAvatarMeshVisibility(U8, LLGLTFMaterial*) {}
    void rebuildMaterial() {}
    void setObjectCostStale() {}

    U8 getRegionFaceCount() const;
    const LLUUID& getRenderMaterialID(U8 te) const;
    void onRenderMaterialFetched(U8 te);
    void setRenderMaterialID(S32 te, const LLUUID& id, bool update_server = true, bool local_origin = true);
    void setRenderMaterialIDs(const LLRenderMaterialParams* material_params, bool local_origin);
};

struct
{
    LLViewerObject* object = nullptr;
    LLViewerObject* findObject(const LLUUID& id) { return id == object->getID() ? object : nullptr; }
} gObjectList;

struct LLGLTFMaterialList
{
    std::array<LLFetchedGLTFMaterial, 4> materials;
    std::vector<S32> sent;
    LLFetchedGLTFMaterial* getMaterial(const LLUUID& id) { return &materials[id.value]; }
    void applyQueuedOverrides(LLViewerObject* obj, S32 face)
    {
        if (!obj->local && !obj->region.held[face])
        {
            obj->getTE(face)->own_override = obj->region.overrides[face];
        }
    }
    static void queueApply(LLViewerObject* object, S32 face, const LLUUID&);
} gGLTFMaterialList;

void LLGLTFMaterialList::queueApply(LLViewerObject* object, S32 face, const LLUUID&)
{
    gGLTFMaterialList.sent.push_back(face);
    object->region.holdGLTFOverride(object->getLocalID(), object->getID(), face);
}

// @PRODUCTION_BODIES@

int main()
{
    int checked = 0;
    int failed = 0;
    auto check = [&](bool result, const char* description)
    {
        ++checked;
        if (!result)
        {
            std::cerr << "FAIL: " << description << '\n';
            ++failed;
        }
    };

    {
        LLViewerObject mesh;
        gObjectList.object = &mesh;
        mesh.active_block = true;
        mesh.createNewParameterEntry(LLNetworkData::PARAMS_RENDER_MATERIAL);
        mesh.params->setMaterial(0, {1});
        mesh.params->setMaterial(3, {2});
        mesh.setRenderMaterialIDs(mesh.params.get(), false);
        check(mesh.getTE(1)->base == &gGLTFMaterialList.materials[1], "split face binds the counted face's material");
        check(mesh.getTE(3)->base == &gGLTFMaterialList.materials[2], "an explicitly named split face binds its own material");
        check(mesh.params->getMaterial(1).isNull() && mesh.params->getMaterial(2).isNull(), "incoming parameter block stays unchanged");
        check(mesh.getTE(1)->render_override == 9, "already loaded material reconciles its previously deferred override");
    }
    {
        LLViewerObject mesh;
        gObjectList.object = &mesh;
        mesh.createNewParameterEntry(LLNetworkData::PARAMS_RENDER_MATERIAL);
        mesh.active_block = true;

        LLRenderMaterialParams incoming;
        incoming.setMaterial(0, {1});
        incoming.setMaterial(2, LLUUID::null);
        LLDataPacker packet;
        incoming.pack(packet);
        mesh.params->unpack(packet);

        auto* initial = &gGLTFMaterialList.materials[1];
        mesh.getTE(2)->base = initial; // Replace an existing PBR binding with the received clear.
        mesh.setRenderMaterialIDs(mesh.params.get(), false);
        check(mesh.getTE(1)->base == initial, "unnamed face inherits the packed counted material");
        check(mesh.getRenderMaterialID(2).isNull() && mesh.getTE(2)->base == nullptr,
              "the packed explicit-null face clears its prior network binding");

        // Start the edit with the explicit-null face empty even in the negative control.
        mesh.getTE(2)->base = nullptr;
        mesh.setRenderMaterialID(0, {2});
        check(mesh.getTE(1)->base == &gGLTFMaterialList.materials[2], "the counted-face edit updates an unnamed follower");
        check(mesh.getRenderMaterialID(2).isNull() && mesh.getTE(2)->base == nullptr && !mesh.region.held[2],
              "the counted-face edit leaves the explicit-null follower empty and independent");
        gGLTFMaterialList.sent.clear();
    }
    {
        LLViewerObject mesh;
        gObjectList.object = &mesh;
        for (auto& face : mesh.faces)
        {
            face.own_override = 9;
        }
        auto& fallback = gGLTFMaterialList.materials[1];
        fallback.pending = true; // An interrupted fetch invokes completion on its fallback first.
        mesh.setRenderMaterialID(0, {1});
        check(mesh.new_blocks == 1 && !mesh.active_block, "first network edit retains its one block while awaiting echo");
        check(mesh.params->getMaterial(0) == LLUUID{1} && mesh.params->getMaterial(1).isNull(), "edit writes only the counted material ID");
        check(mesh.getTE(1)->base == &fallback && mesh.getTE(2)->base == &fallback, "first network edit immediately binds all unnamed followers");
        check(mesh.getTE(0)->render_override == 0, "synchronous retry completion cannot reapply the counted face's old override");
        check(mesh.getTE(1)->render_override == 0 && mesh.getTE(2)->render_override == 0, "unnamed followers clear inherited overrides and hold the edit");
        check(!mesh.region.held[3] && mesh.getTE(3)->render_override == 9, "split face with its own override retains it");
        check(gGLTFMaterialList.sent == std::vector<S32>{0}, "only the counted face's edit is sent");
        fallback.finish();
        check(mesh.getTE(1)->render_override == 0 && mesh.getTE(3)->render_override == 9, "material recovery respects both per-face edit dispositions");
    }
    {
        LLViewerObject preview;
        gObjectList.object = &preview;
        preview.local = true;
        preview.setRenderMaterialID(0, {2});
        check(preview.getRenderMaterialID(0) == LLUUID{2}, "local-only block is active without a simulator echo");
        check(preview.getTE(1)->base == nullptr, "local preview's independent face does not follow");
    }

    std::cout << "Split-face material dispatch: " << failed << " failures in " << checked << " checks\n";
    return failed != 0;
}
