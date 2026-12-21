// Execute the actual regional material class and queue/response methods.
// App/idle registration and the launched coroutine's scene/network body are
// controlled boundaries; LLSD compression, materials, signals and LLCoros are real.
#include "linden_common.h"
#include "llcoros.h"
#include "llframetimer.h"
#include "llmaterial.h"
#include "llmaterialid.h"
#include "llprimitive.h"
#include "llsdserialize.h"
#include "llsingleton.h"
#include "httprequest.h"
#include "httpheaders.h"
#include "httpoptions.h"

#include <boost/container_hash/hash.hpp>
#include <boost/signals2.hpp>
#include <boost/unordered_map.hpp>
#include <catch2/catch_test_macros.hpp>

#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

class LLViewerRegion;
namespace ll_test { struct MaterialMgrProbe; }
// @PRODUCTION_TYPES@
// @PRODUCTION_CONSTANTS@

namespace
{
    std::function<void(LLMaterialMgr&, const LLUUID&)> on_launch;
}

// The constructor's app/world/idle registration is outside the repaired owner
// methods. No request is sent and no viewer singleton is needed by these cases.
LLMaterialMgr::LLMaterialMgr() : mHttpPolicy(LLCore::HttpRequest::DEFAULT_POLICY_ID) {}
LLMaterialMgr::~LLMaterialMgr() = default;
void LLMaterialMgr::processGetAllQueueCoro(LLUUID region_id)
{
    on_launch(*this, region_id);
}

// @PRODUCTION_METHODS@

namespace ll_test
{
struct MaterialMgrProbe
{
    struct Owner
    {
        LLMaterialMgr& manager = LLMaterialMgr::instance();
        ~Owner()
        {
            on_launch = {};
            LLMaterialMgr::deleteSingleton();
        }
    };

    static void failedResponse(bool compressed)
    {
        Owner owner;
        auto& manager = owner.manager;
        const LLUUID region("00000000-0000-0000-0000-000000000001");
        const LLUUID other("00000000-0000-0000-0000-000000000002");
        const LLMaterialID material(LLUUID("00000000-0000-0000-0000-000000000003"));
        unsigned callbacks = 0;
        auto token = std::make_shared<int>(0);
        const std::weak_ptr<int> weak = token;
        auto connection = manager.getAll(region,
            [token, &callbacks](const LLUUID&, const LLMaterialMgr::material_map_t&) { ++callbacks; });
        token.reset();
        manager.mGetAllQueue.erase(region);
        manager.mGetAllPending.emplace(region, LLFrameTimer::getTotalSeconds());
        manager.mGetAllPending.emplace(other, LLFrameTimer::getTotalSeconds());
        manager.mGetQueue[region].insert(material);
        manager.mGetPending.emplace(LLMaterialMgr::pending_material_t(region, material),
                                    LLFrameTimer::getTotalSeconds());

        REQUIRE(manager.isGetAllPending(region));
        REQUIRE_FALSE(weak.expired());
        LLSD response;
        if (compressed)
        {
            response["Zipped"] = LLSD::Binary{0, 1, 2, 3};
        }
        manager.onGetAllResponse(compressed, response, region);

        CHECK_FALSE(manager.isGetAllPending(region));
        CHECK(manager.mGetAllRequested.count(region) == 1);
        CHECK(manager.mGetAllCallbacks.count(region) == 0);
        CHECK_FALSE(connection.connected());
        CHECK(weak.expired());
        CHECK(callbacks == 0);
        // Per-material lookups and other regions retain their own state.
        CHECK(manager.mGetQueue.at(region).count(material) == 1);
        CHECK(manager.mGetPending.count(LLMaterialMgr::pending_material_t(region, material)) == 1);
        CHECK(manager.isGetAllPending(other));
        CHECK(manager.mGetAllRequested.count(other) == 0);

        manager.onGetAllResponse(false, LLSD(), region);
        CHECK(callbacks == 0);
        CHECK_FALSE(manager.isGetAllPending(region));
    }

    static void immediateExit()
    {
        Owner owner;
        auto& manager = owner.manager;
        const LLUUID first("00000000-0000-0000-0000-000000000001");
        const LLUUID second("00000000-0000-0000-0000-000000000002");
        // A timed-out full get may leave a pending entry when another attempt
        // is queued. Dispatch must refresh it rather than keep its old time.
        manager.mGetAllPending[first] = LLFrameTimer::getTotalSeconds() - MATERIALS_GET_TIMEOUT - 1;
        manager.getAll(first);
        manager.getAll(second);
        std::vector<LLUUID> launched;
        on_launch = [&](LLMaterialMgr& active, const LLUUID& region)
        {
            launched.push_back(region);
            CHECK(active.mGetAllQueue.count(region) == 0);
            CHECK(active.isGetAllPending(region));
            // Same synchronous early-exit operation used by missing-region
            // and missing-capability branches in the production coroutine.
            active.clearGetQueues(region);
        };

        manager.processGetAllQueue();
        CHECK((launched == std::vector<LLUUID>{first, second}));
        CHECK(manager.mGetAllQueue.empty());
        CHECK(manager.mGetAllPending.empty());
        CHECK(manager.mGetAllRequested.empty());
    }

    static void successfulRegionalList()
    {
        Owner owner;
        auto& manager = owner.manager;
        const LLUUID region("00000000-0000-0000-0000-000000000001");
        const LLMaterialID material(LLUUID("00000000-0000-0000-0000-000000000003"));
        manager.mGetAllPending.emplace(region, LLFrameTimer::getTotalSeconds());
        manager.mGetQueue[region].insert(material);
        unsigned callbacks = 0;
        auto connection = manager.getAll(region,
            [&](const LLUUID& received, const LLMaterialMgr::material_map_t& materials)
            {
                CHECK(received == region);
                CHECK(materials.count(material) == 1);
                ++callbacks;
            });

        LLSD entry;
        entry["ID"] = material.asLLSD();
        entry["Material"] = LLMaterial().asLLSD();
        entry["Material"]["Extra"] = std::string(2 * MATERIALS_MAX_UNZIPPED_BATCH_SIZE, 'x');
        LLSD materials = LLSD::emptyArray();
        materials.append(entry);
        const auto zipped = zip_llsd(materials);
        REQUIRE_FALSE(zipped.empty());
        const LLSD::Binary bytes(zipped.begin(), zipped.end());
        LLSD bounded;
        CHECK(LLUZipHelper::unzip_llsd(bounded, bytes.data(), static_cast<S32>(bytes.size()),
                                     MATERIALS_MAX_UNZIPPED_BATCH_SIZE) == LLUZipHelper::ZR_SIZE_ERROR);
        LLSD response;
        response["Zipped"] = bytes;
        manager.onGetAllResponse(true, response, region);

        CHECK(callbacks == 1);
        CHECK_FALSE(connection.connected());
        CHECK(manager.mMaterials.count(material) == 1);
        CHECK(manager.mGetAllRequested.count(region) == 1);
        CHECK_FALSE(manager.isGetAllPending(region));
        CHECK(manager.mGetQueue.count(region) == 0);
    }
};
}

namespace
{
    TEST_CASE("regional materials: HTTP failure releases the full-region gate", "[regional_materials]")
    {
        ll_test::MaterialMgrProbe::failedResponse(false);
    }

    TEST_CASE("regional materials: corrupt LLSD releases the full-region gate", "[regional_materials]")
    {
        ll_test::MaterialMgrProbe::failedResponse(true);
    }

    TEST_CASE("regional materials: immediate coroutine cleanup cannot resurrect pending state", "[regional_materials]")
    {
        ll_test::MaterialMgrProbe::immediateExit();
    }

    TEST_CASE("regional materials: full-region success retains its larger decompression limit", "[regional_materials]")
    {
        ll_test::MaterialMgrProbe::successfulRegionalList();
    }
}
