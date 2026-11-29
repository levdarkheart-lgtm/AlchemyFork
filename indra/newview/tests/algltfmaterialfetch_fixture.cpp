// Execute the real material owner methods and parser with a deterministic
// asset transport, cache, clock and worker/reply boundary.
#include "linden_common.h"
#include "algltfmaterialretry.h"
#include "alwarningdiagnostics.h"
#include "llassettype.h"
#include "llextendedstatus.h"
#include "llgltfmaterial.h"
#include "llpointer.h"
#include "llsdserialize.h"
#include "llprimitive.h"
#include "lltextureentry.h"

#define TINYGLTF_IMPLEMENTATION
#define TINYGLTF_USE_CPP14
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#define TINYGLTF_NO_EXTERNAL_IMAGE
#include <tiny_gltf.h>

#include <boost/iostreams/device/array.hpp>
#include <boost/iostreams/stream.hpp>
#include <boost/unordered_map.hpp>

#include <deque>
#include <functional>
#include <iostream>
#include <list>
#include <map>
#include <set>
#include <sstream>

namespace fixture
{
void require(bool condition, const char* expression)
{
    if (!condition)
    {
        std::cerr << expression << '\n';
        std::abort();
    }
}
#define CHECK(condition) require(static_cast<bool>(condition), #condition)

class LLViewerTexture : public LLRefCount {};
class LLViewerFetchedTexture : public LLViewerTexture {};
class LLViewerObject;
class LLMessageSystem;
class LLGLTFOverrideCacheEntry;
class LLGLSLShader;
class LLGLTFMaterialList;
class LLTerrainMaterials;
// @PRODUCTION_TYPES@

// These scene-facing consumers are outside the fetch owner under test.
void LLFetchedGLTFMaterial::addTextureEntry(LLTextureEntry*) {}
void LLFetchedGLTFMaterial::removeTextureEntry(LLTextureEntry*) {}
bool LLFetchedGLTFMaterial::replaceLocalTexture(const LLUUID&, const LLUUID&, const LLUUID&) { return false; }
void LLFetchedGLTFMaterial::updateTextureTracking() {}

LLGLTFMaterialList gGLTFMaterialList;
F64 clock_seconds = 0;
bool exiting = false;
struct LLApp { static bool isExiting() { return exiting; } };
struct LLTimer { static F64 getTotalSeconds() { return clock_seconds; } };
using LLFrameTimer = LLTimer;
struct { S32 getS32(const char*) const { return 32; } } gSavedSettings;
namespace LLStatViewer
{
    constexpr int NUM_MATERIALS = 0;
    void sample(int, std::size_t) {}
}

struct LLAssetStorage
{
    using Callback = void(*)(const LLUUID&, LLAssetType::EType, void*, S32, LLExtStat);
    struct Fetch { LLUUID id; Callback callback; void* data; };
    std::deque<Fetch> requested;
    unsigned requests = 0;
    static const char* getErrorString(S32) { return "test failure"; }
    void getAssetData(const LLUUID& id, LLAssetType::EType, Callback callback, void* data)
    {
        ++requests;
        requested.push_back({id, callback, data});
    }
    void complete(S32 status = LL_ERR_NOERR)
    {
        CHECK(!requested.empty());
        const auto fetch = requested.front();
        requested.pop_front();
        fetch.callback(fetch.id, LLAssetType::AT_MATERIAL, fetch.data, status, LLExtStat::NONE);
    }
};
LLAssetStorage storage;
LLAssetStorage* gAssetStorage = &storage;

struct CachedAsset
{
    std::string bytes;
    bool partial = false;
};
std::map<LLUUID, CachedAsset> cache;
unsigned removals = 0;
struct LLFileSystem
{
    static constexpr S32 READ = 1;
    LLFileSystem(const LLUUID& id, LLAssetType::EType, S32) : id(id) {}
    S32 getSize() const
    {
        const auto found = cache.find(id);
        return found == cache.end() ? 0 : static_cast<S32>(found->second.bytes.size());
    }
    bool read(U8* buffer, S32 size)
    {
        const auto& entry = cache.at(id);
        bytes_read = entry.partial ? size - 1 : size;
        std::memcpy(buffer, entry.bytes.data(), bytes_read);
        return bytes_read > 0;
    }
    S32 getLastBytesRead() const { return bytes_read; }
    static bool removeFile(const LLUUID& id, LLAssetType::EType)
    {
        ++removals;
        return cache.erase(id) != 0;
    }
    LLUUID id;
    S32 bytes_read = 0;
};

namespace LL
{
struct WorkQueue
{
    static std::shared_ptr<WorkQueue> getInstance(const char*)
    {
        static auto queue = std::make_shared<WorkQueue>();
        return queue;
    }
    template<class Work, class Reply>
    bool postTo(const std::shared_ptr<WorkQueue>&, Work work, Reply reply)
    {
        if (refuse) return false;
        workers.emplace_back([work, reply]() mutable
        {
            replies.emplace_back([result = work(), reply]() mutable { reply(std::move(result)); });
        });
        return true;
    }
    static void run(std::deque<std::function<void()>>& queue)
    {
        CHECK(!queue.empty());
        auto next = std::move(queue.front());
        queue.pop_front();
        next();
    }
    static inline std::deque<std::function<void()>> workers, replies;
    static inline bool refuse = false;
};
}

// Simulator identity, cache storage and scene reconciliation are kept at
// controlled boundaries here. The submitting parser is the production method.
class LLHost
{
public:
    U32 getAddress() const { return 1; }
    U32 getPort() const { return 2; }
    friend std::ostream& operator<<(std::ostream& out, const LLHost&) { return out << "test host"; }
};

class LLMessageSystem
{
public:
    const LLHost& getSender() const { return sender; }
private:
    LLHost sender;
};

class LLGLTFOverrideCacheEntry
{
public:
    U32 mLocalId = 0;
    LLUUID mObjectId;
    U64 mRegionHandle = 0;
    std::map<S32, LLSD> mSides;
};

class LLViewerRegion;
class LLViewerObject
{
public:
    const LLUUID& getID() const { return id; }
    bool isDead() const { return false; }
    bool isLocalOnly() const { return local_only; }
    U32 getLocalID() const { return local_id; }
    LLViewerRegion* getRegion() const { return region; }
    S32 getNumTEs() const { return static_cast<S32>(faces.size()); }
    const LLTextureEntry* getTE(S32 side) const { return &faces.at(side); }
    LLVector3 getPositionAgent() const { return {}; }

    LLUUID id{"00000000-0000-0000-0000-0000000000af"};
    LLViewerRegion* region = nullptr;
    U32 local_id = 42;
    bool local_only = false;
    std::array<LLTextureEntry, 2> faces;
};

class LLViewerRegion
{
public:
    U64 getHandle() const { return 5; }
    void cacheFullUpdateGLTFOverride(LLGLTFOverrideCacheEntry incoming)
    {
        ++writes;
        entry = std::move(incoming);
    }
    void applyCacheMiscExtras(LLViewerObject* object, S32 face)
    {
        CHECK(object->getRegion() == this && entry.mObjectId == object->getID());
        ++reconciles;
        last_face = face;
    }
    unsigned writes = 0;
    unsigned reconciles = 0;
    S32 last_face = -2;
    LLGLTFOverrideCacheEntry entry;
};

struct LLWorld
{
    static LLWorld& instance() { static LLWorld world; return world; }
    LLViewerRegion* getRegion(const LLHost&) const { return region; }
    LLViewerRegion* region = nullptr;
};

struct
{
    void getUUIDFromLocal(LLUUID& id, U32, U32, U32) const
    {
        id = object ? object->getID() : LLUUID::null;
    }
    LLViewerObject* findObject(const LLUUID& id) const
    {
        return object && object->getID() == id ? object : nullptr;
    }
    LLViewerObject* object = nullptr;
} gObjectList;

constexpr bool gShowObjectUpdates = false;
struct { void addDebugBlip(const LLVector3&, const LLColor4&) {} } gPipeline;

// @PRODUCTION_METHODS@

std::string materialBytes(std::string json)
{
    LLSD data;
    data["version"] = "1.1";
    data["type"] = LLGLTFMaterial::ASSET_TYPE;
    data["data"] = std::move(json);
    std::ostringstream stream;
    LLSDSerialize::serialize(data, stream, LLSDSerialize::LLSD_BINARY);
    return stream.str();
}

const std::string good = materialBytes(R"({"asset":{"version":"2.0"},"materials":[{"pbrMetallicRoughness":{"roughnessFactor":0.25}}]})");
const std::string bad = materialBytes(R"({"asset":{"version":"2.0"},"materials":[]})");

void completeDecode()
{
    storage.complete();
    LL::WorkQueue::run(LL::WorkQueue::workers);
    LL::WorkQueue::run(LL::WorkQueue::replies);
}

void recoverCorruptMaterial()
{
    const LLUUID id("00000000-0000-0000-0000-000000000001");
    LLPointer<LLFetchedGLTFMaterial> material = gGLTFMaterialList.getMaterial(id);
    CHECK(material->isFetchingInitialAsset());
    unsigned completions = 0, added_completions = 0, face_updates = 0;
    material->onMaterialComplete([&]()
    {
        if (++completions == 1)
        {
            material->onMaterialComplete([&]() { ++added_completions; });
        }
    });
    material->onRenderMaterialComplete([&]() { ++face_updates; });
    auto native = std::make_shared<ALNativePublication::State>();
    material->nativePublication().observe(native);
    CHECK(native->publish(native->revision(), std::make_shared<int>(1)));
    cache[id] = {bad};
    completeDecode();
    CHECK(!material->isLoaded() && material->hasPendingAsset() && !material->isFetching());
    CHECK(!native->dirty());
    CHECK(completions == 1 && added_completions == 1 && face_updates == 1);
    CHECK(removals == 1 && cache.count(id) == 0);

    clock_seconds = 4.9;
    gGLTFMaterialList.flushMaterials();
    CHECK(storage.requests == 1);
    clock_seconds = 5.0;
    gGLTFMaterialList.flushMaterials();
    CHECK(material->isFetching() && storage.requests == 2);
    CHECK(!material->isFetchingInitialAsset());
    CHECK(gGLTFMaterialList.getMaterial(id) == material.get());
    gGLTFMaterialList.flushMaterials();
    CHECK(storage.requests == 2);
    cache[id] = {good};
    completeDecode();
    CHECK(material->isLoaded() && !material->hasPendingAsset());
    CHECK(native->dirty());
    CHECK(material->mRoughnessFactor == .25f && cache.count(id) == 1);
    CHECK(completions == 2 && added_completions == 2 && face_updates == 2);
    gGLTFMaterialList.removeMaterial(id);
}

void terminalFailureAndCopy()
{
    const LLUUID id("00000000-0000-0000-0000-000000000002");
    LLPointer<LLFetchedGLTFMaterial> material = gGLTFMaterialList.getMaterial(id);
    auto waiter = std::make_shared<bool>(true);
    auto weak = std::weak_ptr(waiter);
    material->onMaterialComplete([waiter]() {});
    waiter.reset();
    material->mBaseColorTexture = new LLViewerFetchedTexture;
    material->mBakedTextures[LLGLTFMaterial::GLTF_TEXTURE_INFO_BASE_COLOR] = new LLViewerTexture;
    LLFetchedGLTFMaterial copied(*material);
    LLFetchedGLTFMaterial assigned;
    assigned = *material;
    for (auto* face : {&copied, &assigned})
    {
        CHECK(!face->hasPendingAsset());
        CHECK(face->mBaseColorTexture == material->mBaseColorTexture);
        CHECK(face->getRenderTexture(LLGLTFMaterial::GLTF_TEXTURE_INFO_BASE_COLOR) ==
              material->getRenderTexture(LLGLTFMaterial::GLTF_TEXTURE_INFO_BASE_COLOR));
    }
    const unsigned before = storage.requests;
    cache[id] = {good, true};
    completeDecode();
    CHECK(!material->isLoaded() && material->hasPendingAsset() && !weak.expired());
    CHECK(removals == 1 && cache.count(id) == 1);
    LLFetchedGLTFMaterial copied_during_retry(*material);
    CHECK(!copied_during_retry.hasPendingAsset());
    for (F64 due : {10.0, 40.0, 160.0})
    {
        clock_seconds = due - .1;
        gGLTFMaterialList.flushMaterials();
        CHECK(!material->isFetching());
        clock_seconds = due;
        gGLTFMaterialList.flushMaterials();
        CHECK(material->isFetching());
        storage.complete(-1);
    }
    CHECK(!material->isLoaded() && !material->hasPendingAsset() && weak.expired());
    clock_seconds = 1000;
    gGLTFMaterialList.flushMaterials();
    CHECK(storage.requests == before + 3 && cache.count(id) == 1);
    gGLTFMaterialList.removeMaterial(id);
}

void cancelStaleReply()
{
    const LLUUID id("00000000-0000-0000-0000-000000000003");
    LLPointer<LLFetchedGLTFMaterial> old = gGLTFMaterialList.getMaterial(id);
    auto waiter = std::make_shared<bool>(true);
    auto weak = std::weak_ptr(waiter);
    old->onMaterialComplete([waiter]() { CHECK(false); });
    waiter.reset();
    cache[id] = {bad};
    storage.complete();
    LL::WorkQueue::run(LL::WorkQueue::workers);

    gGLTFMaterialList.removeMaterial(id);
    CHECK(!old->hasPendingAsset() && weak.expired());
    LLPointer<LLFetchedGLTFMaterial> fresh = gGLTFMaterialList.getMaterial(id);
    cache[id] = {good};
    LL::WorkQueue::run(LL::WorkQueue::replies);
    CHECK(removals == 1 && fresh->isFetching());
    completeDecode();
    CHECK(fresh->isLoaded());
    gGLTFMaterialList.removeMaterial(id);
}

void retryRelevanceAndQueueRefusal()
{
    const LLUUID id("00000000-0000-0000-0000-000000000004");
    const auto before = storage.requests;
    const auto* material = gGLTFMaterialList.getMaterial(id);
    LL::WorkQueue::refuse = true;
    storage.complete();
    LL::WorkQueue::refuse = false;
    CHECK(!material->isFetching() && material->hasPendingAsset());
    clock_seconds = 1005;
    gGLTFMaterialList.flushMaterials();
    CHECK(storage.requests == before + 1);

    LLPointer<LLFetchedGLTFMaterial> consumer = gGLTFMaterialList.getMaterial(id);
    gGLTFMaterialList.flushMaterials();
    CHECK(storage.requests == before + 2 && consumer->isFetching());
    consumer->onMaterialComplete([&]() { gGLTFMaterialList.removeMaterial(id); });
    consumer->onMaterialComplete([]() { CHECK(false); });
    storage.complete(-1);
    CHECK(!consumer->hasPendingAsset());
}

void equivalentRecoveryRetainsPublication()
{
    const LLUUID id("00000000-0000-0000-0000-000000000005");
    LLPointer<LLFetchedGLTFMaterial> material = gGLTFMaterialList.getMaterial(id);
    material->setRoughnessFactor(.25f);
    auto native = std::make_shared<ALNativePublication::State>();
    material->nativePublication().observe(native);
    CHECK(native->publish(native->revision(), std::make_shared<int>(1)));
    unsigned completions = 0, face_updates = 0;
    material->onMaterialComplete([&]() { ++completions; });
    material->onRenderMaterialComplete([&]() { ++face_updates; });
    storage.complete(-1);
    CHECK(completions == 1 && face_updates == 1 && !native->dirty());

    clock_seconds += 5;
    gGLTFMaterialList.flushMaterials();
    cache[id] = {good};
    completeDecode();
    CHECK(material->isLoaded());
    CHECK(completions == 2 && face_updates == 1 && !native->dirty());
    gGLTFMaterialList.removeMaterial(id);
}
void validateOverrideSnapshots()
{
    LLMessageSystem message;
    LLViewerRegion region;
    LLViewerObject object;
    object.region = &region;
    LLWorld::instance().region = &region;
    gObjectList.object = &object;
    object.faces[0].setSelected(true);
    object.faces[1].setSelected(true);
    static std::vector<S32> selection_updates;
    LLGLTFMaterialList::addSelectionUpdateCallback(
        [](const LLUUID&, S32 side) { selection_updates.push_back(side); });

    gGLTFMaterialList.applyOverrideMessage(&message, "{'id':i42,'te':[i1],'od':[{'rf':r0.25}]}");
    CHECK(region.writes == 1 && region.reconciles == 1 && region.last_face == -1);
    CHECK(region.entry.mObjectId == object.id && region.entry.mLocalId == 42);
    CHECK(region.entry.mSides.at(1)["rf"].asReal() == 0.25);
    CHECK(selection_updates == std::vector<S32>{1});

    for (const char* bad : {
             "{'id':i42,'te':[i0],'od':[{}]",
             "{'id':i42,'te':[i0],'od':[{}]} trailing",
             "{'id':i42,'te':[i0,i1],'od':[{}]}",
             "{'id':i42,'te':[i0,i45],'od':[{},{}]}",
             "{'id':i42,'te':[i0,i0],'od':[{},{}]}",
             "{'id':i42,'te':[i0,i1],'od':[{},'bad']}",
             "{'id':i42,'te':[i0],'od':{'0':{}}}",
             "{'id':i42,'te':['0'],'od':[{}]}",
             "{'id':i0,'te':[],'od':[]}"})
    {
        gGLTFMaterialList.applyOverrideMessage(&message, bad);
        CHECK(region.writes == 1 && region.reconciles == 1 && region.entry.mSides.size() == 1);
        CHECK(region.entry.mSides.at(1)["rf"].asReal() == 0.25);
        CHECK(selection_updates == std::vector<S32>{1});
    }

    gGLTFMaterialList.applyOverrideMessage(&message, "{'id':i42,'te':[i0],'od':[!]}");
    CHECK(region.writes == 2 && region.entry.mSides.at(0).isMap());
    gGLTFMaterialList.applyOverrideMessage(&message, "{'id':i42,'te':[]}");
    CHECK(region.writes == 3 && region.reconciles == 3 && region.entry.mSides.empty());
    // Exercise the real initial failure and successful retry callbacks.
    const LLUUID material_id("00000000-0000-0000-0000-000000000006");
    LLPointer<LLFetchedGLTFMaterial> fetching = gGLTFMaterialList.getMaterial(material_id);
    unsigned completions = 0;
    fetching->onRenderMaterialComplete([&]()
    {
        ++completions;
        gGLTFMaterialList.applyQueuedOverrides(&object, 1);
    });
    gGLTFMaterialList.applyOverrideMessage(&message, "{'id':i42,'te':[i1],'od':[{'rf':r0.5}]}");
    CHECK(fetching->isFetching() && completions == 0 && region.reconciles == 4);
    storage.complete(-1);
    CHECK(fetching->hasPendingAsset() && completions == 1 && region.reconciles == 5 && region.last_face == 1);

    clock_seconds += 5.0;
    gGLTFMaterialList.flushMaterials();
    CHECK(fetching->isFetching());
    gGLTFMaterialList.applyOverrideMessage(&message, "{'id':i42,'te':[],'od':[]}");
    cache[material_id] = {good};
    completeDecode();
    CHECK(fetching->isLoaded() && completions == 2 && region.reconciles == 7 && region.last_face == 1);
    CHECK(region.entry.mSides.empty());
    gGLTFMaterialList.removeMaterial(material_id);

    // A stale local lookup cannot mark the new snapshot as that object's data.
    object.local_id = 41;
    gGLTFMaterialList.applyOverrideMessage(&message, "{'id':i42,'te':[i0],'od':[{}]}");
    CHECK(region.writes == 6 && region.reconciles == 7 && region.entry.mObjectId.isNull());

    object.local_id = 42;
    object.local_only = true;
    const auto previous_updates = selection_updates;
    gGLTFMaterialList.applyOverrideMessage(&message, "{'id':i42,'te':[i1],'od':[{}]}");
    gGLTFMaterialList.applyQueuedOverrides(&object);
    CHECK(region.writes == 7 && region.reconciles == 7 && region.entry.mObjectId.isNull());
    CHECK(selection_updates == previous_updates);
    gObjectList.object = nullptr;
    LLWorld::instance().region = nullptr;
}

bool preserveTerminatedOverride()
{
    LLMessageSystem message;
    LLViewerRegion region;
    LLViewerObject object;
    object.region = &region;
    LLWorld::instance().region = &region;
    gObjectList.object = &object;

    const auto slot = LLGLTFMaterial::GLTF_TEXTURE_INFO_BASE_COLOR;
    LLPointer<LLGLTFMaterial> base = new LLGLTFMaterial();
    LLGLTFMaterial glass;
    glass.setAlphaMode(LLGLTFMaterial::ALPHA_MODE_BLEND);
    glass.mBaseColor.set(0.75f, 0.875f, 1.f, 0.375f);
    glass.mTextureTransform[slot].mScale.set(2.f, 0.5f);
    LLSD override;
    base->getOverrideLLSD(glass, override);
    LLSD packet;
    packet["id"] = 42;
    packet["te"][0] = 1;
    packet["od"][0] = override;
    std::ostringstream wire;
    LLSDSerialize::toNotation(packet, wire);
    const auto plain = wire.str();
    const auto terminated = plain + '\0';
    bool passed = true;
    const auto expect = [&passed](bool condition, const char* description)
    {
        if (!condition)
        {
            passed = false;
            std::cerr << description << '\n';
        }
    };

    gGLTFMaterialList.applyOverrideMessage(&message, terminated);
    expect(region.writes == 1 && region.reconciles == 1 && region.last_face == -1 &&
           region.entry.mObjectId == object.id && region.entry.mLocalId == 42,
           "A single transport terminator must reach the correct live object's override snapshot");
    LLPointer<LLGLTFMaterial> snapshot = new LLGLTFMaterial();
    if (const auto side = region.entry.mSides.find(1); side != region.entry.mSides.end())
    {
        snapshot->applyOverrideLLSD(side->second);
    }
    LLGLTFMaterial render(*base);
    render.applyOverride(*snapshot);
    expect(render.mAlphaMode == LLGLTFMaterial::ALPHA_MODE_BLEND && render.mBaseColor.mV[3] == 0.375f &&
           render.mTextureTransform[slot].mScale == LLVector2(2.f, 0.5f),
           "The received glass override must bind BLEND, fractional alpha and authored UV scale");

    auto& face = object.faces[1];
    face.setGLTFMaterial(base);
    face.setGLTFMaterialOverride(snapshot);
    face.setBaseMaterial();
    expect(snapshot->mAlphaMode == LLGLTFMaterial::ALPHA_MODE_BLEND && snapshot->mBaseColor.mV[3] == 0.375f &&
           snapshot->mTextureTransform[slot].mScale == LLVector2(2.f, 0.5f),
           "Resetting a bound face must leave the materialized snapshot unchanged");

    auto embedded = terminated;
    embedded.insert(1, 1, '\0');
    const std::pair<std::string, const char*> malformed_cases[] = {
        {embedded, "An embedded NUL must leave the prior snapshot untouched"},
        {terminated + '\0', "Two trailing NULs must leave the prior snapshot untouched"},
        {plain + " trailing" + '\0', "A final NUL must not hide trailing garbage"},
    };
    for (const auto& [malformed, description] : malformed_cases)
    {
        const auto writes = region.writes;
        const auto reconciles = region.reconciles;
        gGLTFMaterialList.applyOverrideMessage(&message, malformed);
        expect(region.writes == writes && region.reconciles == reconciles, description);
    }
    gObjectList.object = nullptr;
    LLWorld::instance().region = nullptr;
    return passed;
}
} // namespace fixture

int main()
{
    fixture::recoverCorruptMaterial();
    fixture::terminalFailureAndCopy();
    fixture::cancelStaleReply();
    fixture::retryRelevanceAndQueueRefusal();
    fixture::equivalentRecoveryRetainsPublication();
    fixture::validateOverrideSnapshots();
    if (!fixture::preserveTerminatedOverride())
    {
        return 1;
    }
    std::cout << "glTF material fetch, retry and override dispatch contracts passed\n";
}
