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
} // namespace fixture

int main()
{
    fixture::recoverCorruptMaterial();
    fixture::terminalFailureAndCopy();
    fixture::cancelStaleReply();
    fixture::retryRelevanceAndQueueRefusal();
    fixture::equivalentRecoveryRetainsPublication();
    std::cout << "glTF material fetch and retry contracts passed\n";
}
