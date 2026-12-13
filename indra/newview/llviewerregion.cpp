/**
 * @file llviewerregion.cpp
 * @brief Implementation of the LLViewerRegion class.
 *
 * $LicenseInfo:firstyear=2000&license=viewerlgpl$
 * Second Life Viewer Source Code
 * Copyright (C) 2010-2013, Linden Research, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation;
 * version 2.1 of the License only.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
 *
 * Linden Research, Inc., 945 Battery Street, San Francisco, CA  94111  USA
 * $/LicenseInfo$
 */

#include "llviewerprecompiledheaders.h"

#include "llviewerregion.h"
#include "alattachmentrecovery.h"

#include <utility>
#include "llgltfmaterial.h"

// linden libraries
#include "alregex.h"
#include "indra_constants.h"
#include "llaisapi.h"
#include "llavatarnamecache.h"      // name lookup cap url
#include "llfloaterreg.h"
#include "llmath.h"
#include "llregionflags.h"
#include "llregionhandle.h"
#include "llsurface.h"
#include "message.h"
#include "v3math.h"
#include "v4math.h"

#include "alobjectupdate.h"
#include "alscriptdiskmasters.h"
#include "llagent.h"
#include "llagentcamera.h"
#include "llappviewer.h"
#include "alavataractions.h"
#include "llavatarrenderinfoaccountant.h"
#include "llcallingcard.h"
#include "llcommandhandler.h"
#include "lldir.h"
#include "lleventpoll.h"
#include "llfloatergodtools.h"
#include "llfloaterreporter.h"
#include "llfloaterregioninfo.h"
#include "llgltfmateriallist.h"
#include "llhttpnode.h"
#include "llpbrterrainfeatures.h"
#include "llregioninfomodel.h"
#include "llsdutil.h"
#include "llstartup.h"
#include "lltrans.h"
#include "llurldispatcher.h"
#include "llviewerobjectlist.h"
#include "llviewerparceloverlay.h"
#include "llviewerstatsrecorder.h"
#include "llvlmanager.h"
#include "llvlcomposition.h"
#include "llvoavatarself.h"
#include "llvocache.h"
#include "llworld.h"
#include "llspatialpartition.h"
#include "stringize.h"
#include "llviewercontrol.h"
#include "llsdserialize.h"
#include "llfloaterperms.h"
#include "llvieweroctree.h"
#include "llviewerdisplay.h"
#include "llviewerwindow.h"
#include "pipeline.h"
#include "llprogressview.h"
#include "llcoros.h"
#include "lleventcoro.h"
#include "llcorehttputil.h"
#include "llsettingsdaycycle.h"
#include "llslurl.h"


#ifdef LL_WINDOWS
    #pragma warning(disable:4355)
#endif

// When we receive a base grant of capabilities that has a different number of
// capabilities than the original base grant received for the region, print
// out the two lists of capabilities for analysis.
//#define DEBUG_CAPS_GRANTS

// The server only keeps our pending agent info for 60 seconds.
// We want to allow for seed cap retry, but its not useful after that 60 seconds.
// Even though we gave up on login, keep trying for caps after we are logged in:
const S32 MAX_CAP_REQUEST_ATTEMPTS = 30;
const U32 DEFAULT_MAX_REGION_WIDE_PRIM_COUNT = 15000;

bool LLViewerRegion::sVOCacheCullingEnabled = false;
S32  LLViewerRegion::sLastCameraUpdated = 0;
S32  LLViewerRegion::sNewObjectCreationThrottle = -1;
std::vector<LLPointer<LLVOCacheEntry>> LLViewerRegion::sRegionCacheCleanup;
LLViewerRegion::region_info_signal_t LLViewerRegion::sRegionInfoChangedSignal;

typedef boost::unordered_map<std::string, std::string, ll::string_hash, std::equal_to<>> CapabilityMap;

static void log_capabilities(const CapabilityMap &capmap);

namespace
{

void newRegionEntry(LLViewerRegion& region)
{
    LL_INFOS("LLViewerRegion") << "Entering region [" << region.getName() << "]" << LL_ENDL;
    gDebugInfo["CurrentRegion"] = region.getName();
    LLAppViewer::instance()->writeDebugInfo();
}

} // anonymous namespace

// support for secondlife:///app/region/{REGION} SLapps
// N.B. this is defined to work exactly like the classic secondlife://{REGION}
// However, the later syntax cannot support spaces in the region name because
// spaces (and %20 chars) are illegal in the hostname of an http URL. Some
// browsers let you get away with this, but some do not (such as Qt's Webkit).
// Hence we introduced the newer secondlife:///app/region alternative.
class LLRegionHandler : public LLCommandHandler
{
public:
    // requests will be throttled from a non-trusted browser
    LLRegionHandler() : LLCommandHandler("region", UNTRUSTED_THROTTLE) {}

    bool handle(const LLSD& params, const LLSD& query_map, const std::string& grid, LLMediaCtrl* web)
    {
        // make sure that we at least have a region name
        auto num_params = params.size();
        if (num_params < 1)
        {
            return false;
        }

        // build a secondlife://{PLACE} SLurl from this SLapp
        std::string url = "secondlife://";
        if (!grid.empty())
        {
            url += grid + "/secondlife/";
        }
        static const ALRegex name_rx("[A-Za-z0-9()_%]+");
        static const ALRegex coord_rx("[0-9]+");
        for (size_t i = 0; i < num_params; i++)
        {
            if (i > 0)
            {
                url += "/";
            }
            if (!(i > 0 ? coord_rx : name_rx).match(params[i].asString()))
            {
                return false;
            }

            url += params[i].asString();
        }

        // Process the SLapp as if it was a secondlife://{PLACE} SLurl
        LLURLDispatcher::dispatch(url, LLCommandHandler::NAV_TYPE_CLICKED, web, true);
        return true;
    }

};
LLRegionHandler gRegionHandler;


class LLViewerRegionImpl
{
public:
    LLViewerRegionImpl(LLViewerRegion * region, LLHost const & host):
        mHost(host),
        mCompositionp(NULL),
        mEventPoll(NULL),
        mSeedCapMaxAttempts(MAX_CAP_REQUEST_ATTEMPTS),
        mSeedCapAttempts(0),
        mHttpResponderID(0),
        mLastCameraUpdate(0),
        mLastCameraOrigin(),
        mVOCachePartition(NULL),
        mLandp(NULL)
    {}

    static void buildCapabilityNames(LLSD& capabilityNames);

    // The surfaces and other layers
    LLSurface*  mLandp;

    // Region geometry data
    LLVector3d  mOriginGlobal;  // Location of southwest corner of region (meters)
    LLVector3d  mCenterGlobal;  // Location of center in world space (meters)
    LLHost      mHost;

    // The unique ID for this region.
    LLUUID mRegionID;

    // region/estate owner - usually null.
    LLUUID mOwnerID;

    // Network statistics for the region's circuit...
    LLTimer mLastNetUpdate;

    // Misc
    LLVLComposition *mCompositionp;     // Composition layer for the surface

    LLVOCacheEntry::vocache_entry_map_t   mCacheMap; //all cached entries
    LLVOCacheEntry::vocache_entry_set_t   mActiveSet; //all active entries;
    LLVOCacheEntry::vocache_entry_set_t   mWaitingSet; //entries waiting for LLDrawable to be generated.
    std::set< LLPointer<LLViewerOctreeGroup> >      mVisibleGroups; //visible groupa
    LLVOCachePartition*                   mVOCachePartition;
    LLVOCacheEntry::vocache_entry_set_t   mVisibleEntries; //must-be-created visible entries wait for objects creation.
    LLVOCacheEntry::vocache_entry_priority_list_t mWaitingList; //transient list storing sorted visible entries waiting for object creation.
    LLVOCacheEntry::vocache_gltf_overrides_map_t mGLTFOverridesLLSD; // for materials

    // time?
    // LRU info?

    // Cache ID is unique per-region, across renames, moving locations,
    // etc.
    LLUUID mCacheID;

    CapabilityMap mCapabilities;
    // The epoch identifies this owner and its current Seed without retaining
    // the region across coroutine suspension. A captured tag prevents reuse.
    std::shared_ptr<const bool> mSeedCapabilityEpoch = std::make_shared<const bool>(false);
    U64 mSeedCapabilityRequestSequence = 0;
    U64 mSeedCapabilityAcceptedSequence = 0;
    std::string mEventQueueURL;
    std::string mUntrustedSimulatorURL;
    U64 mEventQueueGeneration = 0;

    ALAttachmentRecovery::RegionGate mAttachmentRecovery;
    LLCoreHttpUtil::HttpCoroutineAdapter::ptr_t mAttachmentRecoveryAdapter;

    LLEventPoll* mEventPoll;

    S32 mSeedCapMaxAttempts;
    S32 mSeedCapAttempts;

    S32 mHttpResponderID;

    //spatial partitions for objects in this region
    std::vector<LLViewerOctreePartition*> mObjectPartition;

    LLVector3   mLastCameraOrigin;
    U32         mLastCameraUpdate;

    static LLViewerRegion* getSeedCapabilityRegion(U64 regionHandle,
        const std::shared_ptr<const bool>& epoch, const std::string& seed,
        U64 requestSequence);
    static bool validSeedCapabilityGrant(const LLSD& grant);
    static bool applySeedCapabilityGrant(U64 regionHandle, const LLSD& grant,
        const std::shared_ptr<const bool>& epoch, const std::string& seed,
        U64 requestSequence);
    static void        requestBaseCapabilitiesCoro(U64 regionHandle);
    static void        requestBaseCapabilitiesCompleteCoro(U64 regionHandle);
    static void        requestSimulatorFeatureCoro(std::string url, U64 regionHandle);
};

LLViewerRegion* LLViewerRegionImpl::getSeedCapabilityRegion(U64 regionHandle,
    const std::shared_ptr<const bool>& epoch, const std::string& seed,
    U64 requestSequence)
{
    if (LLApp::isExiting() || gDisconnected || !LLWorld::instanceExists())
    {
        return nullptr;
    }
    LLWorld* world = LLWorld::getInstance();
    LLViewerRegion* region = world ? world->getRegionFromHandle(regionHandle) : nullptr;
    if (!region)
    {
        return nullptr;
    }
    const LLViewerRegionImpl* impl = region->getRegionImplNC();
    // Sequence zero checks only owner/Seed lifetime (e.g. a service constructor
    // finishing while a newer grant retains that same service endpoint).
    if (impl->mSeedCapabilityEpoch != epoch || region->getCapability("Seed") != seed ||
        (requestSequence && requestSequence < impl->mSeedCapabilityAcceptedSequence))
    {
        return nullptr;
    }
    return region;
}

bool LLViewerRegionImpl::validSeedCapabilityGrant(const LLSD& grant)
{
    if (!grant.isMap())
    {
        return false;
    }
    // Opaque extensions and unavailable capabilities can accompany URL grants.
    // They are omissions, not commands to replace working service endpoints.
    // A nonempty response with no usable grants must not supersede an older
    // valid reply or make an initial request ready.
    for (auto iter = grant.beginMap(); iter != grant.endMap(); ++iter)
    {
        if (iter->first != "Seed" && (iter->second.isString() || iter->second.isURI()))
        {
            return true;
        }
    }
    return grant.size() == 0;
}

bool LLViewerRegionImpl::applySeedCapabilityGrant(U64 regionHandle, const LLSD& grant,
    const std::shared_ptr<const bool>& epoch, const std::string& seed,
    U64 requestSequence)
{
    LLViewerRegion* region = getSeedCapabilityRegion(regionHandle, epoch, seed, requestSequence);
    if (!region || !validSeedCapabilityGrant(grant))
    {
        return false;
    }
    region->getRegionImplNC()->mSeedCapabilityAcceptedSequence = requestSequence;
    LLSD requestedCapabilityNames;
    U32 usable = 0;
    U32 omitted_non_url = 0;
    // A repeated grant supplements this Seed. Omission is not revocation; only
    // setSeedCapability's replacement boundary clears the active endpoints.
    for (LLSD::map_const_iterator iter = grant.beginMap(); iter != grant.endMap(); ++iter)
    {
        if (iter->first == "Seed")
        {
            continue; // Seed is client-owned request context, not a granted cap.
        }
        if (!iter->second.isString() && !iter->second.isURI())
        {
            ++omitted_non_url;
            if (!requestedCapabilityNames.isArray())
            {
                buildCapabilityNames(requestedCapabilityNames);
            }
            const bool requested = std::any_of(requestedCapabilityNames.beginArray(),
                requestedCapabilityNames.endArray(), [&iter](const LLSD& name)
                {
                    return name.asString() == iter->first;
                });
            // Only static requested names and type tags are diagnostic data.
            // Never log arbitrary response keys or capability URL values here.
            LL_INFOS("Capabilities") << "Omitted non-URL Seed capability entry: requested_name="
                                     << (requested ? iter->first : "(unrequested)")
                                     << ", value_type=" << static_cast<int>(iter->second.type()) << LL_ENDL;
            continue;
        }
        region = getSeedCapabilityRegion(regionHandle, epoch, seed, requestSequence);
        if (!region)
        {
            return false;
        }
        ++usable;
        region->setCapability(iter->first, iter->second.asString());
        // Service setters can launch a coroutine. Do not retain this pointer
        // into the next iteration or readiness publication after that yield.
    }
    region = getSeedCapabilityRegion(regionHandle, epoch, seed, requestSequence);
    if (!region)
    {
        return false;
    }
    if (!region->capabilitiesReceived())
    {
        region->setCapabilitiesReceived(true);
    }
    region = getSeedCapabilityRegion(regionHandle, epoch, seed, requestSequence);
    if (!region)
    {
        return false;
    }
    if (region->isCapabilityAvailable("ServerReleaseNotes") && region->getReleaseNotesRequested())
    {
        region->showReleaseNotes();
    }
    region = getSeedCapabilityRegion(regionHandle, epoch, seed, requestSequence);
    if (!region)
    {
        return false;
    }
    LL_INFOS("Capabilities") << "Accepted Seed capability grant: handle=" << regionHandle
                             << ", sequence=" << requestSequence
                             << ", supplied=" << grant.size()
                             << ", usable=" << usable << ", omitted_non_url=" << omitted_non_url
                             << ", active=" << region->getRegionImplNC()->mCapabilities.size() << LL_ENDL;
    return true;
}

void LLViewerRegionImpl::requestBaseCapabilitiesCoro(U64 regionHandle)
{
    LLCore::HttpRequest::policy_t httpPolicy(LLCore::HttpRequest::DEFAULT_POLICY_ID);
    LLCoreHttpUtil::HttpCoroutineAdapter::ptr_t httpAdapter =
        std::make_shared<LLCoreHttpUtil::HttpCoroutineAdapter>("BaseCapabilitiesRequest", httpPolicy);
    LLCore::HttpRequest::ptr_t httpRequest = std::make_shared<LLCore::HttpRequest>();
    do
    {
        if (STATE_WORLD_INIT > LLStartUp::getStartupState() || LLApp::isExiting() || gDisconnected ||
            !LLWorld::instanceExists())
        {
            return;
        }
        LLViewerRegion* region = LLWorld::getInstance()->getRegionFromHandle(regionHandle);
        if (!region)
        {
            return;
        }
        LLViewerRegionImpl* impl = region->getRegionImplNC();
        const std::string seed = region->getCapability("Seed");
        if (seed.empty())
        {
            LL_WARNS("AppInit", "Capabilities") << "Cannot request capabilities without a Seed" << LL_ENDL;
            region->setCapabilitiesError();
            return;
        }
        if (impl->mSeedCapAttempts > impl->mSeedCapMaxAttempts)
        {
            LL_WARNS("AppInit", "Capabilities") << "Seed capability retry limit exceeded" << LL_ENDL;
            return;
        }
        newRegionEntry(*region);
        const auto epoch = impl->mSeedCapabilityEpoch;
        const S32 responder = ++impl->mHttpResponderID;
        const U64 sequence = ++impl->mSeedCapabilityRequestSequence;
        LLSD capabilityNames = LLSD::emptyArray();
        buildCapabilityNames(capabilityNames);
        LL_INFOS("Capabilities") << "Seed capability request: handle=" << regionHandle
                                 << ", sequence=" << sequence
                                 << ", attempt=" << impl->mSeedCapAttempts + 1 << ", kind=initial" << LL_ENDL;
        region = nullptr;
        impl = nullptr;
        LLSD result = httpAdapter->postAndSuspend(httpRequest, seed, capabilityNames);
        if (STATE_WORLD_INIT > LLStartUp::getStartupState())
        {
            return;
        }
        region = getSeedCapabilityRegion(regionHandle, epoch, seed, sequence);
        if (!region)
        {
            return;
        }
        impl = region->getRegionImplNC();
        if (responder != impl->mHttpResponderID)
        {
            return; // Another bootstrap owns this region; do not start a retry race.
        }
        if (!result.isMap() || result.has("error"))
        {
            LL_WARNS("AppInit", "Capabilities") << "Malformed Seed capability response" << LL_ENDL;
            ++impl->mSeedCapAttempts;
            continue;
        }
        LLCore::HttpStatus status = LLCoreHttpUtil::HttpCoroutineAdapter::getStatusFromLLSD(result["http_result"]);
        if (!status)
        {
            LL_WARNS("AppInit", "Capabilities") << "Seed capability HTTP failure" << LL_ENDL;
            ++impl->mSeedCapAttempts;
            continue;
        }
        result.erase("http_result");
        if (!validSeedCapabilityGrant(result))
        {
            LL_WARNS("AppInit", "Capabilities") << "Malformed Seed capability value: supplied=" << result.size()
                << ", transport_content_type="
                << (result.has("content") ? static_cast<int>(result["content"].type()) : -1) << LL_ENDL;
            ++impl->mSeedCapAttempts;
            continue;
        }
        applySeedCapabilityGrant(regionHandle, result, epoch, seed, sequence);
        return;
    }
    while (true);
}

void LLViewerRegionImpl::requestBaseCapabilitiesCompleteCoro(U64 regionHandle)
{
    LLCore::HttpRequest::policy_t httpPolicy(LLCore::HttpRequest::DEFAULT_POLICY_ID);
    LLCoreHttpUtil::HttpCoroutineAdapter::ptr_t httpAdapter =
        std::make_shared<LLCoreHttpUtil::HttpCoroutineAdapter>("BaseCapabilitiesRequest", httpPolicy);
    LLCore::HttpRequest::ptr_t httpRequest = std::make_shared<LLCore::HttpRequest>();
    if (LLApp::isExiting() || gDisconnected || !LLWorld::instanceExists())
    {
        return;
    }
    LLViewerRegion* region = LLWorld::getInstance()->getRegionFromHandle(regionHandle);
    if (!region)
    {
        return;
    }
    LLViewerRegionImpl* impl = region->getRegionImplNC();
    const std::string seed = region->getCapability("Seed");
    if (seed.empty())
    {
        LL_WARNS("AppInit", "Capabilities") << "Cannot repeat a capability request without a Seed" << LL_ENDL;
        region->setCapabilitiesError();
        return;
    }
    const auto epoch = impl->mSeedCapabilityEpoch;
    const U64 sequence = ++impl->mSeedCapabilityRequestSequence;
    LLSD capabilityNames = LLSD::emptyArray();
    buildCapabilityNames(capabilityNames);
    LL_INFOS("Capabilities") << "Seed capability request: handle=" << regionHandle
                             << ", sequence=" << sequence
                             << ", kind=supplemental" << LL_ENDL;
    region = nullptr;
    impl = nullptr;
    LLSD result = httpAdapter->postAndSuspend(httpRequest, seed, capabilityNames);
    if (!getSeedCapabilityRegion(regionHandle, epoch, seed, sequence))
    {
        return;
    }
    if (!result.isMap() || result.has("error"))
    {
        LL_WARNS("AppInit", "Capabilities") << "Malformed repeated Seed capability response" << LL_ENDL;
        return;
    }
    LLCore::HttpStatus status = LLCoreHttpUtil::HttpCoroutineAdapter::getStatusFromLLSD(result["http_result"]);
    if (!status)
    {
        LL_WARNS("AppInit", "Capabilities") << "Repeated Seed capability HTTP failure" << LL_ENDL;
        return;
    }
    result.erase("http_result");
    if (!validSeedCapabilityGrant(result))
    {
        LL_WARNS("AppInit", "Capabilities") << "Malformed repeated Seed capability value: supplied=" << result.size()
            << ", transport_content_type="
            << (result.has("content") ? static_cast<int>(result["content"].type()) : -1) << LL_ENDL;
        return;
    }
    if (applySeedCapabilityGrant(regionHandle, result, epoch, seed, sequence))
    {
        LL_DEBUGS("CrossingCaps") << "Reconciled repeated Seed grant with " << result.size()
                                  << " supplied capabilities" << LL_ENDL;
    }
}

void LLViewerRegionImpl::requestSimulatorFeatureCoro(std::string url, U64 regionHandle)
{
    LLCore::HttpRequest::policy_t httpPolicy(LLCore::HttpRequest::DEFAULT_POLICY_ID);
    LLCoreHttpUtil::HttpCoroutineAdapter::ptr_t
        httpAdapter = std::make_shared<LLCoreHttpUtil::HttpCoroutineAdapter>("requestSimulatorFeatureCoro", httpPolicy);
    LLCore::HttpRequest::ptr_t httpRequest = std::make_shared<LLCore::HttpRequest>();

    LLViewerRegion *regionp = NULL;
    S32 attemptNumber = 0;
    // This loop is used for retrying a capabilities request.
    do
    {
        ++attemptNumber;

        if (attemptNumber > MAX_CAP_REQUEST_ATTEMPTS)
        {
            LL_WARNS("AppInit", "SimulatorFeatures") << "Retries count exceeded attempting to get Simulator feature from "
                << url << LL_ENDL;
            break;
        }

        LLWorld *world_inst = LLWorld::getInstance(); // Not a singleton!
        if (!world_inst)
        {
            LL_WARNS("AppInit", "Capabilities") << "Attempting to request Sim Feature, but world no longer exists!" << LL_ENDL;
            return;
        }

        regionp = world_inst->getRegionFromHandle(regionHandle);
        if (!regionp) //region was removed
        {
            LL_WARNS("AppInit", "SimulatorFeatures") << "Attempting to request Sim Feature for region that no longer exists!" << LL_ENDL;
            break; // this error condition is not recoverable.
        }

        regionp = NULL;
        world_inst = NULL;
        LLSD result = httpAdapter->getAndSuspend(httpRequest, url);

        LLSD httpResults = result["http_result"];
        LLCore::HttpStatus status = LLCoreHttpUtil::HttpCoroutineAdapter::getStatusFromLLSD(httpResults);
        if (!status)
        {
            LL_WARNS("AppInit", "SimulatorFeatures") << "HttpStatus error retrying" << LL_ENDL;
            continue;
        }

        if (LLApp::isExiting() || gDisconnected)
        {
            break;
        }

        // remove the http_result from the llsd
        result.erase("http_result");

        world_inst = LLWorld::getInstance();
        if (!world_inst)
        {
            LL_WARNS("AppInit", "Capabilities") << "Attempting to request Sim Feature, but world no longer exists!" << LL_ENDL;
            return;
        }

        regionp = world_inst->getRegionFromHandle(regionHandle);
        if (!regionp) //region was removed
        {
            LL_WARNS("AppInit", "SimulatorFeatures") << "Attempting to set Sim Feature for region that no longer exists!" << LL_ENDL;
            break; // this error condition is not recoverable.
        }

        regionp->setSimulatorFeatures(result);

        break;
    }
    while (true);

}

LLViewerRegion::LLViewerRegion(const U64 &handle,
                               const LLHost &host,
                               const U32 grids_per_region_edge,
                               const U32 grids_per_patch_edge,
                               const F32 region_width_meters)
:   mImpl(new LLViewerRegionImpl(this, host)),
    mHandle(handle),
    mTimeDilation(1.0f),
    mName(""),
    mZoning(""),
    mIsEstateManager(false),
    mRegionFlags( REGION_FLAGS_DEFAULT ),
    mRegionProtocols( 0 ),
    mSimAccess( SIM_ACCESS_MIN ),
    mBillableFactor(1.0),
    mMaxTasks(DEFAULT_MAX_REGION_WIDE_PRIM_COUNT),
    mCentralBakeVersion(1),
    mClassID(0),
    mCPURatio(0),
    mColoName("unknown"),
    mProductSKU("unknown"),
    mProductName("unknown"),
    mViewerAssetUrl(""),
    mCacheLoaded(false),
    mCacheDirty(false),
    mGLTFOverridesDirty(false),
    mReleaseNotesRequested(false),
    mCapabilitiesState(CAPABILITIES_STATE_INIT),
    mSimulatorFeaturesReceived(false),
    mBitsReceived(0.f),
    mPacketsReceived(0.f),
    mDead(false),
    mLastVisitedEntry(NULL),
    mInvisibilityCheckHistory(-1),
    mPaused(false),
    mRegionCacheHitCount(0),
    mRegionCacheMissCount(0),
    mObjectsEvicted(0),
    mObjectsBuiltFromCache(0),
    mInterestListMode(IL_MODE_DEFAULT)
{
    mWidth = region_width_meters;
    mImpl->mOriginGlobal = from_region_handle(handle);
    updateRenderMatrix();

    mImpl->mLandp = new LLSurface('l', NULL);

    // Create the composition layer for the surface
    mImpl->mCompositionp =
        new LLVLComposition(mImpl->mLandp,
                            grids_per_region_edge,
                            region_width_meters / grids_per_region_edge);
    mImpl->mCompositionp->setSurface(mImpl->mLandp);

    // Create the surfaces
    mImpl->mLandp->setRegion(this);
    mImpl->mLandp->create(grids_per_region_edge,
                    grids_per_patch_edge,
                    mImpl->mOriginGlobal,
                    mWidth);

    mParcelOverlay = new LLViewerParcelOverlay(this, region_width_meters);

    setOriginGlobal(from_region_handle(handle));
    calculateCenterGlobal();

    // Create the object lists
    initStats();

    //create object partitions
    //MUST MATCH declaration of eObjectPartitions
    mImpl->mObjectPartition.push_back(new LLHUDPartition(this));        //PARTITION_HUD
    mImpl->mObjectPartition.push_back(new LLTerrainPartition(this));    //PARTITION_TERRAIN
    mImpl->mObjectPartition.push_back(new LLTreePartition(this));       //PARTITION_TREE
    mImpl->mObjectPartition.push_back(new LLParticlePartition(this));   //PARTITION_PARTICLE
    mImpl->mObjectPartition.push_back(new LLGrassPartition(this));      //PARTITION_GRASS
    mImpl->mObjectPartition.push_back(new LLVolumePartition(this)); //PARTITION_VOLUME
    mImpl->mObjectPartition.push_back(new LLBridgePartition(this)); //PARTITION_BRIDGE
    mImpl->mObjectPartition.push_back(new LLAvatarPartition(this)); //PARTITION_AVATAR
    mImpl->mObjectPartition.push_back(new LLControlAVPartition(this));  //PARTITION_CONTROL_AV
    mImpl->mObjectPartition.push_back(new LLHUDParticlePartition(this));//PARTITION_HUD_PARTICLE
    mImpl->mObjectPartition.push_back(new LLVOCachePartition(this)); //PARTITION_VO_CACHE
    mImpl->mObjectPartition.push_back(NULL);                    //PARTITION_NONE
    mImpl->mVOCachePartition = getVOCachePartition();

    setCapabilitiesReceivedCallback(boost::bind(&LLAvatarRenderInfoAccountant::scanNewRegion, _1));
}


void LLViewerRegion::initStats()
{
    mImpl->mLastNetUpdate.reset();
    mPacketsIn = 0;
    mBitsIn = (U32Bits)0;
    mLastBitsIn = (U32Bits)0;
    mLastPacketsIn = 0;
    mPacketsOut = 0;
    mLastPacketsOut = 0;
    mPacketsLost = 0;
    mLastPacketsLost = 0;
    mPingDelay = (U32Seconds)0;
    mAlive = false;                 // can become false if circuit disconnects
}

LLViewerRegion::~LLViewerRegion()
{
    LL_PROFILE_ZONE_SCOPED;
    mNativeModel.withdraw();
    cancelAttachmentRecovery();
    mDead = true;
    mImpl->mActiveSet.clear();
    mImpl->mVisibleEntries.clear();
    mImpl->mVisibleGroups.clear();
    mImpl->mWaitingSet.clear();

    gVLManager.cleanupData(this);
    // Can't do this on destruction, because the neighbor pointers might be invalid.
    // This should be reference counted...
    disconnectAllNeighbors();
    LLViewerPartSim::getInstance()->cleanupRegion(this);

    {
        gObjectList.killObjects(this);
    }

    // the reflection probe manager keeps this region's terrain probes until its next update
    for (auto& probe : mReflectionMaps)
    {
        if (probe.notNull())
        {
            probe->orphan();
        }
    }

    delete mImpl->mCompositionp;
    delete mParcelOverlay;
    delete mImpl->mLandp;
    delete mImpl->mEventPoll;
#if 0
    LLHTTPSender::clearSender(mImpl->mHost);
#endif
    std::for_each(mImpl->mObjectPartition.begin(), mImpl->mObjectPartition.end(), DeletePointer());

    {
        saveObjectCache();
    }

    delete mImpl;
    mImpl = NULL;
}

/*virtual*/
const LLHost&   LLViewerRegion::getHost() const
{
    return mImpl->mHost;
}

LLSurface & LLViewerRegion::getLand() const
{
    return *mImpl->mLandp;
}

const LLUUID& LLViewerRegion::getRegionID() const
{
    return mImpl->mRegionID;
}

void LLViewerRegion::setRegionID(const LLUUID& region_id)
{
    mImpl->mRegionID = region_id;
}

void LLViewerRegion::loadObjectCache()
{
    LL_PROFILE_ZONE_SCOPED;
    if (mCacheLoaded)
    {
        return;
    }

    // Presume success.  If it fails, we don't want to try again.
    mCacheLoaded = true;

    if(LLVOCache::instanceExists())
    {
        LLVOCache & vocache = LLVOCache::instance();
        // A read that fails marks the cache dirty so it is rewritten rather
        // than left corrupted; a file that yielded nothing is dropped now.
        const bool cache_ok = vocache.readFromCache(mHandle, mImpl->mCacheID, mImpl->mCacheMap, mImpl->mGLTFOverridesLLSD);
        mCacheDirty = !cache_ok;
        if (!cache_ok && mImpl->mCacheMap.empty())
        {
            vocache.removeEntry(mHandle);
        }

        if (mImpl->mCacheMap.empty())
        {
            mCacheDirty = true;
        }
    }
}


void LLViewerRegion::saveObjectCache()
{
    LL_PROFILE_ZONE_SCOPED;
    if (!mCacheLoaded)
    {
        return;
    }

    if (mImpl->mCacheMap.empty())
    {
        return;
    }

    if(LLVOCache::instanceExists())
    {
        const F32 start_time_threshold = 600.0f; //seconds
        bool removal_enabled = sVOCacheCullingEnabled && (mRegionTimer.getElapsedTimeF32() > start_time_threshold); //allow to remove invalid objects from object cache file.

        LLVOCache & instance = LLVOCache::instance();

        instance.writeToCache(mHandle, mImpl->mCacheID, mImpl->mCacheMap, mImpl->mGLTFOverridesLLSD,
                              mCacheDirty || mGLTFOverridesDirty, removal_enabled);
        mCacheDirty = false;
        mGLTFOverridesDirty = false;
    }

    // The map holds the only reference to its entries, and the eviction walk's
    // cursor is a bare pointer into them.
    mLastVisitedEntry = NULL;

    if (LLAppViewer::instance()->isQuitting())
    {
        mImpl->mCacheMap.clear();
    }
    else
    {
        // Releasing tens of thousands of entries at once is a visible hitch, so
        // the pointers are handed to idleCleanup to drop a batch at a time.
        sRegionCacheCleanup.reserve(sRegionCacheCleanup.size() + mImpl->mCacheMap.size());
        for (auto& [local_id, entry] : mImpl->mCacheMap)
        {
            sRegionCacheCleanup.push_back(std::move(entry));
        }
        mImpl->mCacheMap.clear();
        // TODO - probably need to do the same for overrides cache
    }
}

void LLViewerRegion::sendMessage()
{
    gMessageSystem->sendMessage(mImpl->mHost);
}

void LLViewerRegion::sendReliableMessage()
{
    gMessageSystem->sendReliable(mImpl->mHost);
}

void LLViewerRegion::setWaterHeight(F32 water_level)
{
    mImpl->mLandp->setWaterHeight(water_level);
}

F32 LLViewerRegion::getWaterHeight() const
{
    return mImpl->mLandp->getWaterHeight();
}

bool LLViewerRegion::isVoiceEnabled() const
{
    return getRegionFlag(REGION_FLAGS_ALLOW_VOICE);
}

void LLViewerRegion::setRegionFlags(U64 flags)
{
    mRegionFlags = flags;
}


void LLViewerRegion::setOriginGlobal(const LLVector3d &origin_global)
{
    mImpl->mOriginGlobal = origin_global;
    updateRenderMatrix();
    mImpl->mLandp->setOriginGlobal(origin_global);
    mWind.setOriginGlobal(origin_global);
    calculateCenterGlobal();
}

void LLViewerRegion::updateRenderMatrix()
{
    // All region rebases, including LLWorld::shiftRegions(), reach this
    // owner boundary. The helper preserves the exact identity/translation
    // arithmetic and publishes a copied model without dirtying geometry.
    mNativeModel.update(mRenderMatrix, getOriginAgent());
}

void LLViewerRegion::setTimeDilation(F32 time_dilation)
{
    // This scales the step every object in the region is predicted forward by, and it is only ever
    // written from an incoming object update -- a region that goes quiet keeps whatever it last
    // reported. A floor keeps a badly lagged or malformed report from stopping prediction outright
    // and banking the whole stall as one step once updates resume.
    constexpr F32 MIN_TIME_DILATION = 0.01f;
    mTimeDilation = llclamp(time_dilation, MIN_TIME_DILATION, 1.f);
}

const LLVector3d & LLViewerRegion::getOriginGlobal() const
{
    return mImpl->mOriginGlobal;
}

LLVector3 LLViewerRegion::getOriginAgent() const
{
    return gAgent.getPosAgentFromGlobal(mImpl->mOriginGlobal);
}

const LLVector3d & LLViewerRegion::getCenterGlobal() const
{
    return mImpl->mCenterGlobal;
}

LLVector3 LLViewerRegion::getCenterAgent() const
{
    return gAgent.getPosAgentFromGlobal(mImpl->mCenterGlobal);
}

void LLViewerRegion::setOwner(const LLUUID& owner_id)
{
    mImpl->mOwnerID = owner_id;
}

const LLUUID& LLViewerRegion::getOwner() const
{
    return mImpl->mOwnerID;
}

void LLViewerRegion::setRegionNameAndZone   (const std::string& name_zone)
{
    std::string::size_type pipe_pos = name_zone.find('|');
    auto length   = name_zone.size();
    if (pipe_pos != std::string::npos)
    {
        mName   = name_zone.substr(0, pipe_pos);
        mZoning = name_zone.substr(pipe_pos+1, length-(pipe_pos+1));
    }
    else
    {
        mName   = name_zone;
        mZoning = "";
    }

    LLStringUtil::stripNonprintable(mName);
    LLStringUtil::stripNonprintable(mZoning);
}

bool LLViewerRegion::canManageEstate() const
{
    return gAgent.isGodlike()
        || isEstateManager()
        || gAgent.getID() == getOwner();
}

const std::string& LLViewerRegion::getSimAccessString() const
{
    // By reference: accessToString hands back one of five strings it owns for
    // the life of the process, and this is asked for whenever a location
    // readout rebuilds.
    return accessToString(mSimAccess);
}

std::string LLViewerRegion::getLocalizedSimProductName() const
{
    std::string localized_spn;
    return LLTrans::findString(localized_spn, mProductName) ? localized_spn : mProductName;
}

// static
std::string LLViewerRegion::regionFlagsToString(U64 flags)
{
    std::string result;

    if (flags & REGION_FLAGS_SANDBOX)
    {
        result += "Sandbox";
    }

    if (flags & REGION_FLAGS_ALLOW_DAMAGE)
    {
        result += " Not Safe";
    }

    return result;
}

// static
const std::string& LLViewerRegion::accessToString(U8 sim_access)
{
    static std::vector<std::string> sim_access_string;
    if (sim_access_string.empty())
    {
        sim_access_string.resize(5);
        sim_access_string[0] = LLTrans::getString("SIM_ACCESS_MIN");
        sim_access_string[1] = LLTrans::getString("SIM_ACCESS_PG");
        sim_access_string[2] = LLTrans::getString("SIM_ACCESS_MATURE");
        sim_access_string[3] = LLTrans::getString("SIM_ACCESS_ADULT");
        sim_access_string[4] = LLTrans::getString("SIM_ACCESS_DOWN");
    }

    switch (sim_access)
    {
    case SIM_ACCESS_PG:
        return sim_access_string[1];

    case SIM_ACCESS_MATURE:
        return sim_access_string[2];

    case SIM_ACCESS_ADULT:
        return sim_access_string[3];

    case SIM_ACCESS_DOWN:
        return sim_access_string[4];

    case SIM_ACCESS_MIN:
    default:
        return sim_access_string[0];
    }
}

// static
const std::string& LLViewerRegion::getAccessIcon(U8 sim_access)
{
    static std::vector<std::string> sim_access_icon;
    if (sim_access_icon.empty())
    {
        sim_access_icon.resize(3);
        sim_access_icon[0] = "Parcel_PG_Light";
        sim_access_icon[1] = "Parcel_M_Dark";
        sim_access_icon[2] = "Parcel_R_Light";
    }
    switch(sim_access)
    {
    case SIM_ACCESS_MATURE:
        return sim_access_icon[1];

    case SIM_ACCESS_ADULT:
        return sim_access_icon[2];

    case SIM_ACCESS_PG:
        return sim_access_icon[0];

    case SIM_ACCESS_MIN:
    default:
        return LLStringUtil::null;
    }
}

// static
const std::string& LLViewerRegion::accessToShortString(U8 sim_access)
{
    static std::vector<std::string> short_access_strs;
    if (short_access_strs.empty())
    {
        short_access_strs.resize(4);
        short_access_strs[0] = "PG";
        short_access_strs[1] = "M";
        short_access_strs[2] = "A";
        short_access_strs[3] = "U";
    }
    switch(sim_access)      /* Flawfinder: ignore */
    {
    case SIM_ACCESS_PG:
        return short_access_strs[0];

    case SIM_ACCESS_MATURE:
        return short_access_strs[1];

    case SIM_ACCESS_ADULT:
        return short_access_strs[2];

    case SIM_ACCESS_MIN:
    default:
        return short_access_strs[3];
    }
}

// static
U8 LLViewerRegion::shortStringToAccess(const std::string &sim_access)
{
    U8 accessValue;

    if (LLStringUtil::compareStrings(sim_access, "PG") == 0)
    {
        accessValue = SIM_ACCESS_PG;
    }
    else if (LLStringUtil::compareStrings(sim_access, "M") == 0)
    {
        accessValue = SIM_ACCESS_MATURE;
    }
    else if (LLStringUtil::compareStrings(sim_access, "A") == 0)
    {
        accessValue = SIM_ACCESS_ADULT;
    }
    else
    {
        accessValue = SIM_ACCESS_MIN;
    }

    return accessValue;
}

// static
void LLViewerRegion::processRegionInfo(LLMessageSystem* msg, void**)
{
    // send it to 'observers'
    // *TODO: switch the floaters to using LLRegionInfoModel
    LL_INFOS() << "Processing region info" << LL_ENDL;
    LLRegionInfoModel::instance().update(msg);
    LLFloaterGodTools::processRegionInfo(msg);
    LLFloaterRegionInfo::processRegionInfo(msg);
}

void LLViewerRegion::setCacheID(const LLUUID& id)
{
    mImpl->mCacheID = id;
}

void LLViewerRegion::renderPropertyLines()
{
    if (mParcelOverlay)
    {
        mParcelOverlay->renderPropertyLines();
    }
}

void LLViewerRegion::renderPropertyLinesOnMinimap(F32 scale_pixels_per_meter, const F32 *parcel_outline_color)
{
    if (mParcelOverlay)
    {
        mParcelOverlay->renderPropertyLinesOnMinimap(scale_pixels_per_meter, parcel_outline_color);
    }
}


// This gets called when the height field changes.
void LLViewerRegion::dirtyHeights()
{
    // Property lines need to be reconstructed when the land changes.
    if (mParcelOverlay)
    {
        mParcelOverlay->setDirty();
    }
}

void LLViewerRegion::dirtyAllPatches()
{
    getLand().dirtyAllPatches();
}

LLVOCacheEntry* LLViewerRegion::getCacheEntryForLinkset(U32 local_id)
{
    LLVOCacheEntry* entry = getCacheEntry(local_id, false);
    return entry && (!entry->needsReplacement() || entry->isKillable()) ? entry : nullptr;
}

void LLViewerRegion::attachCachedChild(LLVOCacheEntry* child, LLVOCacheEntry* parent)
{
    const U32 parent_id = child->getParentID();
    if (!parent)
    {
        mOrphanMap[parent_id].insert(child->getLocalID());
        return;
    }

    const auto waiting = mOrphanMap.find(parent_id);
    if (waiting != mOrphanMap.end())
    {
        waiting->second.erase(child->getLocalID());
        if (waiting->second.empty())
        {
            mOrphanMap.erase(waiting);
        }
    }
    parent->addChild(child);
}

void LLViewerRegion::detachCachedChild(LLVOCacheEntry* entry)
{
    const U32 parent_id = entry->getParentID();
    entry->leaveParent(mImpl->mCacheMap);
    const auto waiting = mOrphanMap.find(parent_id);
    if (waiting != mOrphanMap.end())
    {
        waiting->second.erase(entry->getLocalID());
        if (waiting->second.empty())
        {
            mOrphanMap.erase(waiting);
        }
    }
    entry->setParentID(0);
}

void LLViewerRegion::invalidateOrphanCacheChildren(U32 parent_id, CacheDisposition disposition)
{
    auto waiting = mOrphanMap.find(parent_id);
    if (waiting == mOrphanMap.end())
    {
        return;
    }

    if (disposition == CacheDisposition::Discard)
    {
        auto children = mOrphanMap.extract(waiting);
        for (U32 child_id : children.mapped())
        {
            LLVOCacheEntry* child = getCacheEntry(child_id, false);
            if (child && child->getParentID() == parent_id)
            {
                invalidateCacheEntry(child, disposition);
            }
        }
    }
    else
    {
        for (U32 child_id : waiting->second)
        {
            LLVOCacheEntry* child = getCacheEntry(child_id, false);
            if (child && child->getParentID() == parent_id)
            {
                invalidateCacheEntry(child, disposition);
            }
        }
    }
}

void LLViewerRegion::deactivateCacheEntry(LLVOCacheEntry* entry)
{
    mImpl->mActiveSet.erase(entry);
    mImpl->mWaitingSet.erase(entry);
    mImpl->mVisibleEntries.erase(entry);
    removeFromVOCacheTree(entry);
    entry->setState(LLVOCacheEntry::INACTIVE);
    entry->removeOctreeEntry();
    entry->setValid(false);
    mCacheDirty = true;
}

void LLViewerRegion::releaseCacheEntry(LLVOCacheEntry* entry)
{
    deactivateCacheEntry(entry);
    detachCachedChild(entry);
    entry->discardUpdate();
}

void LLViewerRegion::invalidateCacheEntry(LLVOCacheEntry* entry, CacheDisposition disposition)
{
    const U32 local_id = entry->getLocalID();
    if (disposition == CacheDisposition::Retain)
    {
        if (!entry->isKillable())
        {
            return;
        }

        deactivateCacheEntry(entry);
        entry->forgetRefusal();
        // A later validated probe can make the same entry again. Dormant
        // children stay linked so a different parent UUID retires their bytes.
        const auto overrides = mImpl->mGLTFOverridesLLSD.find(local_id);
        if (overrides != mImpl->mGLTFOverridesLLSD.end() &&
            (overrides->second.mObjectId.isNull() || !entry->isObject(overrides->second.mObjectId)))
        {
            mImpl->mGLTFOverridesLLSD.erase(overrides);
            mGLTFOverridesDirty = true;
        }
        for (auto child = entry->getChildrenBegin(); child != entry->getChildrenEnd(); ++child)
        {
            if ((*child)->getParentID() == local_id)
            {
                invalidateCacheEntry(*child, disposition);
            }
        }
    }
    else
    {
        releaseCacheEntry(entry);
        const auto overrides = mImpl->mGLTFOverridesLLSD.find(local_id);
        if (overrides != mImpl->mGLTFOverridesLLSD.end() && entry->isObject(overrides->second.mObjectId))
        {
            mImpl->mGLTFOverridesLLSD.erase(overrides);
            mGLTFOverridesDirty = true;
        }
        while (LLVOCacheEntry* child = entry->getChild())
        {
            if (child->getParentID() == local_id)
            {
                invalidateCacheEntry(child, disposition);
            }
        }
    }
    invalidateOrphanCacheChildren(local_id, disposition);
}

void LLViewerRegion::killCacheEntry(U32 local_id)
{
    // Without a retained parent UUID, a later object could claim the same
    // local ID. The old children then require fresh packed data.
    const LLVOCacheEntry* parent = getCacheEntryForLinkset(local_id);
    const CacheDisposition orphan_disposition = parent && parent->getObjectID().notNull()
                                                  ? CacheDisposition::Retain : CacheDisposition::Discard;
    if (LLVOCacheEntry::killLocalID(local_id, mImpl->mCacheMap, mImpl->mGLTFOverridesLLSD,
                                    [this](LLVOCacheEntry* entry) { invalidateCacheEntry(entry, CacheDisposition::Retain); }))
    {
        mGLTFOverridesDirty = true;
    }
    invalidateOrphanCacheChildren(local_id, orphan_disposition);
}

void LLViewerRegion::dropGLTFOverridesOfAnother(U32 local_id, const LLUUID& object_id)
{
    if (LLVOCacheEntry::dropOverridesOfAnother(local_id, object_id, mImpl->mGLTFOverridesLLSD))
    {
        mGLTFOverridesDirty = true;
    }
}

void LLViewerRegion::retireCacheIdentity(U32 local_id, const LLUUID& object_id)
{
    if (!local_id || object_id.isNull())
    {
        return;
    }
    dropGLTFOverridesOfAnother(local_id, object_id);

    LLVOCacheEntry* entry = getCacheEntry(local_id, false);
    if (entry && !entry->isObject(object_id))
    {
        invalidateCacheEntry(entry, CacheDisposition::Discard);
    }
    else if (!entry)
    {
        const LLViewerObject* old = findLiveCacheObject(local_id);
        if (old && old->getID() != object_id)
        {
            invalidateOrphanCacheChildren(local_id, CacheDisposition::Discard);
        }
    }
}

void LLViewerRegion::refuseCachedUpdate(LLVOCacheEntry* entry)
{
    if (mDead || !entry || entry->hasRefusedBytes())
    {
        return;
    }

    mImpl->mActiveSet.erase(entry);
    mImpl->mWaitingSet.erase(entry);
    mImpl->mVisibleEntries.erase(entry);
    // The transient priority list may be the caller. Its invalid entries
    // are skipped by addNewObject until the list clears at the end of update.
    removeFromVOCacheTree(entry);
    entry->setState(LLVOCacheEntry::INACTIVE);
    entry->removeOctreeEntry();
    entry->refuseUpdate();
    for (auto child = entry->getChildrenBegin(); child != entry->getChildrenEnd(); ++child)
    {
        if ((*child)->isState(LLVOCacheEntry::IN_QUEUE))
        {
            mImpl->mVisibleEntries.erase(*child);
            (*child)->setState(LLVOCacheEntry::INACTIVE);
        }
    }
    mCacheDirty = true;
    if (entry->needsFullUpdate())
    {
        addCacheMissFull(entry->getLocalID());
    }
}

U32 LLViewerRegion::getNumOfActiveCachedObjects() const
{
    return static_cast<U32>(mImpl->mActiveSet.size());
}

void LLViewerRegion::getObjectCacheFootprint(U32& cached, U32& active, U32& waiting, U64& bytes,
                                            U64& evicted, U64& built) const
{
    cached = static_cast<U32>(mImpl->mCacheMap.size());
    active = static_cast<U32>(mImpl->mActiveSet.size());
    waiting = static_cast<U32>(mImpl->mWaitingSet.size());
    evicted = mObjectsEvicted;
    built = mObjectsBuiltFromCache;

    // The entry itself plus the packed object data it holds. Node map and set
    // overhead is not counted, so this is a floor.
    U64 total = (U64)mImpl->mCacheMap.size() * sizeof(LLVOCacheEntry);
    for (const auto& [local_id, entry] : mImpl->mCacheMap)
    {
        if (entry.notNull())
        {
            if (const LLDataPackerBinaryBuffer* dp = entry->getDP())
            {
                total += (U64)dp->getBufferSize();
            }
        }
    }
    bytes = total;
}

void LLViewerRegion::addActiveCacheEntry(LLVOCacheEntry* entry)
{
    if(!entry || mDead)
    {
        return;
    }
    if(entry->isState(LLVOCacheEntry::ACTIVE))
    {
        return; //already inserted.
    }

    if(entry->isState(LLVOCacheEntry::WAITING))
    {
        mImpl->mWaitingSet.erase(entry);
    }

    entry->setState(LLVOCacheEntry::ACTIVE);
    entry->setVisible();

    llassert(entry->getEntry()->hasDrawable());
    mImpl->mActiveSet.insert(entry);
}

void LLViewerRegion::removeActiveCacheEntry(LLVOCacheEntry* entry, LLDrawable* drawablep)
{
    if(mDead || !entry || !entry->isValid())
    {
        return;
    }
    if(!entry->isState(LLVOCacheEntry::ACTIVE))
    {
        return; //not an active entry.
    }

    //shift to the local regional space from agent space
    if(drawablep != NULL && drawablep->getVObj().notNull())
    {
        const LLVector3& pos = drawablep->getVObj()->getPositionRegion();
        LLVector4a shift;
        shift.load3(pos.mV);
        shift.sub(entry->getPositionGroup());
        entry->shift(shift);
    }

    if (entry->isChild())
    {
        attachCachedChild(entry, getCacheEntryForLinkset(entry->getParentID()));
    }
    else //insert to vo cache tree.
    {
        entry->updateParentBoundingInfo();
        entry->saveBoundingSphere();
        addToVOCacheTree(entry);
    }

    mImpl->mVisibleEntries.erase(entry);
    mImpl->mActiveSet.erase(entry);
    mImpl->mWaitingSet.erase(entry);
    entry->setState(LLVOCacheEntry::INACTIVE);
}

bool LLViewerRegion::addVisibleGroup(LLViewerOctreeGroup* group)
{
    if(mDead || group->isEmpty())
    {
        return false;
    }

    mImpl->mVisibleGroups.insert(group);

    return true;
}

U32 LLViewerRegion::getNumOfVisibleGroups() const
{
    return mImpl ? static_cast<U32>(mImpl->mVisibleGroups.size()) : 0;
}

void LLViewerRegion::updateReflectionProbes(bool full_update)
{
    if (!full_update && mReflectionMaps.empty())
    {
        return;
    }
    LL_PROFILE_ZONE_SCOPED_CATEGORY_DISPLAY;
    const F32 probe_spacing = 32.f;
    const F32 probe_radius = sqrtf((probe_spacing * 0.5f) * (probe_spacing * 0.5f) * 3.f);
    const F32 hover_height = 2.f;

    F32 start = probe_spacing * 0.5f;

    U32 grid_width = (U32)(REGION_WIDTH_METERS / probe_spacing);

    mReflectionMaps.resize(grid_width * grid_width);

    F32 water_height = getWaterHeight();
    LLVector3 origin = getOriginAgent();

    for (U32 i = 0; i < grid_width; ++i)
    {
        F32 x = i * probe_spacing + start;
        for (U32 j = 0; j < grid_width; ++j)
        {
            F32 y = j * probe_spacing + start;

            U32 idx = i * grid_width + j;

            if (mReflectionMaps[idx].isNull())
            {
                mReflectionMaps[idx] = gPipeline.mReflectionMapManager.addProbe();
            }

            if (mReflectionMaps[idx])
            {
                LLVector3 probe_origin = LLVector3(x, y, llmax(water_height, mImpl->mLandp->resolveHeightRegion(x, y)));
                probe_origin.mV[2] += hover_height;
                probe_origin += origin;

                mReflectionMaps[idx]->mOrigin.load3(probe_origin.mV);
                mReflectionMaps[idx]->mRadius = probe_radius;
            }
        }
    }
}

void LLViewerRegion::addToVOCacheTree(LLVOCacheEntry* entry)
{
    if(!sVOCacheCullingEnabled)
    {
        return;
    }

    if(mDead || !entry || !entry->getEntry() || !entry->isValid())
    {
        return;
    }
    if(entry->getParentID() > 0)
    {
        return; //no child prim in cache octree.
    }

    if(entry->hasState(LLVOCacheEntry::IN_VO_TREE))
    {
        return; //already in the tree.
    }

    llassert_always(!entry->getGroup()); //not in octree.
    llassert(!entry->getEntry()->hasDrawable()); //not have drawables

    if(mImpl->mVOCachePartition->addEntry(entry->getEntry()))
    {
        entry->setState(LLVOCacheEntry::IN_VO_TREE);
    }
}

void LLViewerRegion::removeFromVOCacheTree(LLVOCacheEntry* entry)
{
    if(mDead || !entry || !entry->getEntry())
    {
        return;
    }

    if(!entry->hasState(LLVOCacheEntry::IN_VO_TREE))
    {
        return; //not in the tree.
    }
    entry->clearState(LLVOCacheEntry::IN_VO_TREE);

    mImpl->mVOCachePartition->removeEntry(entry->getEntry());
}

//add child objects as visible entries
void LLViewerRegion::addVisibleChildCacheEntry(LLVOCacheEntry* parent, LLVOCacheEntry* child)
{
    if(mDead)
    {
        return;
    }

    if(parent && (!parent->isValid() || !parent->isState(LLVOCacheEntry::ACTIVE)))
    {
        return; //parent must be valid and in rendering pipeline
    }

    if(child && (!child->getEntry() || !child->isValid() || !child->isState(LLVOCacheEntry::INACTIVE)))
    {
        return; //child must be valid and not in the rendering pipeline
    }

    if(child)
    {
        child->setState(LLVOCacheEntry::IN_QUEUE);
        mImpl->mVisibleEntries.insert(child);
    }
    else if (parent)
    {
        // Keep the membership even when queued. A kill or an identity change
        // can arrive before the child is constructed.
        for (auto it = parent->getChildrenBegin(); it != parent->getChildrenEnd(); ++it)
        {
            if ((*it)->getParentID() == parent->getLocalID())
            {
                addVisibleChildCacheEntry(nullptr, *it);
            }
        }
    }
}

void LLViewerRegion::updateVisibleEntries(F32 max_time)
{
    if(mDead)
    {
        return;
    }

    if(mImpl->mVisibleGroups.empty() && mImpl->mVisibleEntries.empty())
    {
        return;
    }

    if(!sNewObjectCreationThrottle)
    {
        return;
    }

    const F32 LARGE_SCENE_CONTRIBUTION = 1000.f; //a large number to force to load the object.
    const LLVector3 camera_origin = LLViewerCamera::getInstance()->getOrigin();
    const U32 cur_frame = LLViewerOctreeEntryData::getCurrentFrame();
    bool needs_update = ((cur_frame - mImpl->mLastCameraUpdate) > 5) && ((camera_origin - mImpl->mLastCameraOrigin).lengthSquared() > 10.f);
    U32 last_update = mImpl->mLastCameraUpdate;
    LLVector4a local_origin;
    local_origin.load3((camera_origin - getOriginAgent()).mV);

    //process visible entries
    for(LLVOCacheEntry::vocache_entry_set_t::iterator iter = mImpl->mVisibleEntries.begin(); iter != mImpl->mVisibleEntries.end();)
    {
        LLVOCacheEntry* vo_entry = *iter;

        if(vo_entry->isValid() && vo_entry->getState() < LLVOCacheEntry::WAITING)
        {
            //set a large number to force to load this object.
            vo_entry->setSceneContribution(LARGE_SCENE_CONTRIBUTION);

            mImpl->mWaitingList.insert(vo_entry);
            ++iter;
        }
        else
        {
            LLVOCacheEntry::vocache_entry_set_t::iterator next_iter = iter;
            ++next_iter;
            mImpl->mVisibleEntries.erase(iter);
            iter = next_iter;
        }
    }

    //
    //process visible groups
    //
    //object projected area threshold
    F32 projection_threshold = LLVOCacheEntry::getSquaredPixelThreshold(mImpl->mVOCachePartition->isFrontCull());
    F32 dist_threshold = mImpl->mVOCachePartition->isFrontCull() ? gAgentCamera.mDrawDistance : LLVOCacheEntry::sRearFarRadius;

    std::set< LLPointer<LLViewerOctreeGroup> >::iterator group_iter = mImpl->mVisibleGroups.begin();
    for(; group_iter != mImpl->mVisibleGroups.end(); ++group_iter)
    {
        LLPointer<LLViewerOctreeGroup> group = *group_iter;
        if(group->getNumRefs() < 3 || //group to be deleted
            !group->getOctreeNode() || group->isEmpty()) //group empty
        {
            continue;
        }

        for (LLViewerOctreeGroup::element_iter i = group->getDataBegin(); i != group->getDataEnd(); ++i)
        {
            if((*i)->hasVOCacheEntry())
            {
                LLVOCacheEntry* vo_entry = (LLVOCacheEntry*)(*i)->getVOCacheEntry();

                if(vo_entry->getParentID() > 0) //is a child
                {
                    //child visibility depends on its parent.
                    continue;
                }
                if(!vo_entry->isValid())
                {
                    continue; //skip invalid entry.
                }

                vo_entry->calcSceneContribution(local_origin, needs_update, last_update, dist_threshold);
                if(vo_entry->getSceneContribution() > projection_threshold)
                {
                    mImpl->mWaitingList.insert(vo_entry);
                }
            }
        }
    }

    if(needs_update)
    {
        mImpl->mLastCameraOrigin = camera_origin;
        mImpl->mLastCameraUpdate = cur_frame;
    }

    return;
}

void LLViewerRegion::createVisibleObjects(F32 max_time)
{
    if(mDead)
    {
        return;
    }
    if(mImpl->mWaitingList.empty())
    {
        mImpl->mVOCachePartition->setCullHistory(false);
        return;
    }

    S32 throttle = sNewObjectCreationThrottle;
    bool has_new_obj = false;
    LLTimer update_timer;
    for(LLVOCacheEntry::vocache_entry_priority_list_t::iterator iter = mImpl->mWaitingList.begin();
        iter != mImpl->mWaitingList.end(); ++iter)
    {
        LLVOCacheEntry* vo_entry = *iter;

        if (vo_entry->isValid() && vo_entry->getState() < LLVOCacheEntry::WAITING &&
            (!vo_entry->isChild() || vo_entry->isState(LLVOCacheEntry::IN_QUEUE)))
        {
            if (addNewObject(vo_entry))
            {
                has_new_obj = true;
            }
            if(throttle > 0 && !(--throttle) && update_timer.getElapsedTimeF32() > max_time)
            {
                break;
            }
        }
    }

    mImpl->mVOCachePartition->setCullHistory(has_new_obj);

    return;
}

//perform some necessary but very light updates.
//to replace the function idleUpdate(...) in case there is no enough time.
void LLViewerRegion::lightIdleUpdate()
{
    if(!sVOCacheCullingEnabled)
    {
        return;
    }
    if(mImpl->mCacheMap.empty())
    {
        return;
    }

    //reset all occluders
    mImpl->mVOCachePartition->resetOccluders();
}

void LLViewerRegion::idleUpdate(F32 max_update_time)
{
    LL_PROFILE_ZONE_SCOPED;
    LLTimer update_timer;
    F32 max_time;

    mLastUpdate = LLViewerOctreeEntryData::getCurrentFrame();

    // One normal path for both terrain types. RenderTerrainPBRNormalsEnabled still selects
    // faceted shading, but it does so as a pbrterrainF permutation now -- a per-triangle normal
    // has no per-vertex representation to switch to here.
    mImpl->mLandp->idleUpdate(max_update_time);

    if (mParcelOverlay)
    {
        // Hopefully not a significant time sink...
        mParcelOverlay->idleUpdate();
    }

    if(!sVOCacheCullingEnabled)
    {
        return;
    }
    if(mImpl->mCacheMap.empty())
    {
        return;
    }
    if(mPaused)
    {
        mPaused = false; //unpause.
    }

    LLViewerCamera::eCameraID old_camera_id = LLViewerCamera::sCurCameraID;
    LLViewerCamera::sCurCameraID = LLViewerCamera::CAMERA_WORLD;

    //reset all occluders
    mImpl->mVOCachePartition->resetOccluders();

    max_time = max_update_time - update_timer.getElapsedTimeF32();

    //kill invisible objects
    killInvisibleObjects(max_time * 0.4f);
    max_time = max_update_time - update_timer.getElapsedTimeF32();

    updateVisibleEntries(max_time);
    max_time = max_update_time - update_timer.getElapsedTimeF32();

    createVisibleObjects(max_time);

    mImpl->mWaitingList.clear();
    mImpl->mVisibleGroups.clear();

    LLViewerCamera::sCurCameraID = old_camera_id;
    return;
}

// static
void LLViewerRegion::idleCleanup(F32 max_update_time)
{
    // Reading the timer costs more than releasing an entry, so it is checked
    // once per batch rather than once per entry.
    constexpr size_t BATCH = 256;
    LLTimer update_timer;
    while (!sRegionCacheCleanup.empty() && (max_update_time - update_timer.getElapsedTimeF32() > 0))
    {
        const size_t drop = llmin(BATCH, sRegionCacheCleanup.size());
        sRegionCacheCleanup.resize(sRegionCacheCleanup.size() - drop);
    }
}

//update the throttling number for new object creation
void LLViewerRegion::calcNewObjectCreationThrottle()
{
    static LLCachedControl<S32> new_object_creation_throttle(gSavedSettings,"NewObjectCreationThrottle");
    static LLCachedControl<F32> throttle_delay_time(gSavedSettings,"NewObjectCreationThrottleDelayTime");
    static LLFrameTimer timer;

    //
    //sNewObjectCreationThrottle =
    //-2: throttle is disabled because either the screen is showing progress view, or immediate after the screen is not black
    //-1: throttle is disabled by the debug setting
    //0:  no new object creation is allowed
    //>0: valid throttling number
    //

    if(gViewerWindow->getProgressView()->getVisible() && throttle_delay_time > 0.f)
    {
        sNewObjectCreationThrottle = -2; //cancel the throttling
        timer.reset();
    }
    else if(sNewObjectCreationThrottle < -1) //just recoved from the login/teleport screen
    {
        if(timer.getElapsedTimeF32() > throttle_delay_time) //wait for throttle_delay_time to reset the throttle
        {
            sNewObjectCreationThrottle = new_object_creation_throttle; //reset
            if(sNewObjectCreationThrottle < -1)
            {
                sNewObjectCreationThrottle = -1;
            }
        }
    }

    //update some LLVOCacheEntry debug setting factors.
    LLVOCacheEntry::updateDebugSettings();
}

bool LLViewerRegion::isViewerCameraStatic()
{
    return sLastCameraUpdated < LLViewerOctreeEntryData::getCurrentFrame();
}

void LLViewerRegion::killInvisibleObjects(F32 max_time)
{
    LL_PROFILE_ZONE_SCOPED;

    if(!sVOCacheCullingEnabled)
    {
        return;
    }
    if(mImpl->mActiveSet.empty())
    {
        return;
    }
    if(sNewObjectCreationThrottle < 0)
    {
        return;
    }

    // Dropping an object the camera cannot see costs the work of rebuilding it
    // when the camera comes back, so by default it is only done while memory is
    // actually short. The 2024 note above isAnyVisible describes this evicting
    // things still in view; the radius that decided that was pinned to two
    // metres by memory bounds left over from 32-bit builds, and mode 2 is how
    // that gets measured rather than argued.
    static LLCachedControl<U32> eviction_mode(gSavedSettings, "AlchemyVOCacheEvictionMode", 1u);
    if(eviction_mode == 0u)
    {
        return;
    }
    constexpr F32 PRESSURE_THRESHOLD = 0.5f; //half the radii pulled in
    if(eviction_mode == 1u && LLVOCacheEntry::sMemoryAdjustFactor > PRESSURE_THRESHOLD)
    {
        return;
    }

    LLTimer update_timer;
    LLVector4a camera_origin;
    camera_origin.load3(LLViewerCamera::getInstance()->getOrigin().mV);
    LLVector4a local_origin;
    local_origin.load3((LLViewerCamera::getInstance()->getOrigin() - getOriginAgent()).mV);
    // Wider than the radius that loads an entry, so that turning around does not
    // cross both at once.
    F32 back_threshold = LLVOCacheEntry::sEvictFarRadius;

    size_t max_update = 64;
    if(!mInvisibilityCheckHistory && isViewerCameraStatic())
    {
        //history is clean, reduce number of checking
        max_update /= 2;
    }

    std::vector<LLDrawable*> delete_list;
    auto update_counter = llmin(max_update, mImpl->mActiveSet.size());
    // The cursor is the first entry the previous walk did not reach. lower_bound
    // resumes on it while it is still in the set and on its successor once it
    // has left; upper_bound would step past it either way.
    LLVOCacheEntry::vocache_entry_set_t::iterator iter = mImpl->mActiveSet.lower_bound(mLastVisitedEntry);

    for(; update_counter > 0; --update_counter, ++iter)
    {
        if(iter == mImpl->mActiveSet.end())
        {
            iter = mImpl->mActiveSet.begin();
            if (iter == mImpl->mActiveSet.end())
            {
                // Set became empty
                break;
            }
        }
        // An entry can lose its octree entry while it is still in the active set,
        // and a child is removed with its parent rather than on its own. Neither is a
        // reason to stop reading the clock, so the deadline is checked below for
        // every entry the walk visits, skipped or not.
        LLVOCacheEntry* vo_entry = *iter;
        if(vo_entry && vo_entry->getEntry() && !vo_entry->getParentID())
        {
            if(!vo_entry->isAnyVisible(camera_origin, local_origin, back_threshold) && vo_entry->mLastCameraUpdated < sLastCameraUpdated)
            {
                killObject(vo_entry, delete_list);
            }
        }

        if(max_time < update_timer.getElapsedTimeF32()) //time out
        {
            // The loop's own increment has not run yet, so step past the entry
            // just visited: the cursor below is the first one not reached, on
            // this exit as on the other.
            ++iter;
            break;
        }
    }

    if(iter == mImpl->mActiveSet.end())
    {
        mLastVisitedEntry = NULL;
    }
    else
    {
        mLastVisitedEntry = *iter;
    }

    mInvisibilityCheckHistory <<= 1;
    if(!delete_list.empty())
    {
        mInvisibilityCheckHistory |= 1;
        mObjectsEvicted += delete_list.size();
        for (auto drawable : delete_list)
        {
            gObjectList.killObject(drawable->getVObj());
        }
        delete_list.clear();
    }
}

void LLViewerRegion::killObject(LLVOCacheEntry* entry, std::vector<LLDrawable*>& delete_list)
{
    // An active entry can be without an octree entry, and a drawable can outlive
    // the object it drew: addNewObject guards both before it touches a cached
    // entry's drawable, and llassert is compiled out of a release build.
    LLViewerOctreeEntry* oct_entry = entry->getEntry();
    if(!oct_entry)
    {
        return;
    }

    //kill the object.
    LLDrawable* drawablep = (LLDrawable*)oct_entry->getDrawable();
    llassert(drawablep);
    llassert(!drawablep || drawablep->getRegion() == this);

    if(drawablep && !drawablep->getParent())
    {
        LLViewerObject* v_obj = drawablep->getVObj();
        if(!v_obj || drawablep->isDead())
        {
            return;
        }

        // An object holding a script linked to a file on disk is kept as
        // a selected one is: a save of the file sends to it out of sight.
        if (v_obj->isSelected() || ALScriptDiskMasters::holdsLinked(v_obj->getID())
            || (v_obj->flagAnimSource() && isAgentAvatarValid() && gAgentAvatarp->hasMotionFromSource(v_obj->getID())))
        {
            // do not remove objects user is interacting with
            ((LLViewerOctreeEntryData*)drawablep)->setVisible();
            return;
        }
        LLViewerObject::const_child_list_t& child_list = v_obj->getChildren();
        for (LLViewerObject::child_list_t::const_iterator iter = child_list.begin();
            iter != child_list.end(); iter++)
        {
            LLViewerObject* child = *iter;
            if(child->mDrawable)
            {
                if( !child->mDrawable->getEntry()
                    || !child->mDrawable->getEntry()->hasVOCacheEntry()
                    || child->isSelected() || ALScriptDiskMasters::holdsLinked(child->getID())
                    || (child->flagAnimSource() && isAgentAvatarValid() && gAgentAvatarp->hasMotionFromSource(child->getID())))
                {
                    //do not remove parent if any of its children non-cacheable, animating or selected
                    //especially for the case that an avatar sits on a cache-able object
                    ((LLViewerOctreeEntryData*)drawablep)->setVisible();
                    return;
                }

                LLOcclusionCullingGroup* group = (LLOcclusionCullingGroup*)child->mDrawable->getGroup();
                if(group && group->isAnyRecentlyVisible())
                {
                    //set the parent visible if any of its children visible.
                    ((LLViewerOctreeEntryData*)drawablep)->setVisible();
                    return;
                }
            }
        }
        delete_list.push_back(drawablep);
    }
}

LLViewerObject* LLViewerRegion::addNewObject(LLVOCacheEntry* entry)
{
    if (!entry || !entry->isValid())
    {
        return nullptr;
    }
    if(!entry->getEntry())
    {
        if(entry)
        {
            mImpl->mVisibleEntries.erase(entry);
            entry->setState(LLVOCacheEntry::INACTIVE);
        }
        return NULL;
    }

    LLViewerObject* obj = NULL;
    if(!entry->getEntry()->hasDrawable()) //not added to the rendering pipeline yet
    {
        //add the object
        obj = gObjectList.processObjectUpdateFromCache(entry, this);
        if(obj)
        {
            mObjectsBuiltFromCache++;
            if(!entry->isState(LLVOCacheEntry::ACTIVE))
            {
                mImpl->mWaitingSet.insert(entry);
                entry->setState(LLVOCacheEntry::WAITING);
            }
        }
    }
    else
    {
        LLDrawable* drawablep = (LLDrawable*)entry->getEntry()->getDrawable();
        if (!drawablep || drawablep->isDead() || drawablep->getVObj().isNull())
        {
            LL_WARNS() << "Entry: " << entry->getLocalID() << " has a dead or invalid drawable; resetting to inactive." << LL_ENDL;
            mImpl->mVisibleEntries.erase(entry);
            mImpl->mWaitingSet.erase(entry);
            entry->setState(LLVOCacheEntry::INACTIVE);
            return NULL;
        }

        LLViewerRegion* old_regionp = drawablep->getRegion();
        if (old_regionp != this)
        {
            //this object exists in two regions at the same time;
            //this case can be safely ignored here because
            //server should soon send update message to remove one region for this object.

            LL_WARNS() << "Entry: " << entry->getLocalID() << " exists in two regions at the same time." << LL_ENDL;
            return NULL;
        }

        LL_WARNS() << "Entry: " << entry->getLocalID() << " in rendering pipeline but not set to be active." << LL_ENDL;

        //should not hit here any more, but does not hurt either, just put it back to active list
        addActiveCacheEntry(entry);
        addVisibleChildCacheEntry(entry, nullptr);
    }

    return obj;
}

//update object cache if the object receives a full-update or terse update
//update_type == EObjectUpdateType::OUT_TERSE_IMPROVED or EObjectUpdateType::OUT_FULL
LLViewerObject* LLViewerRegion::updateCacheEntry(U32 local_id, LLViewerObject* objectp, const LLUUID& update_id)
{
    if (update_id.notNull())
    {
        retireCacheIdentity(local_id, update_id);
    }
    LLVOCacheEntry* entry = getCacheEntry(local_id, false);
    if (!entry || !entry->isKillable())
    {
        return objectp;
    }
    if (!objectp && entry->isValid())
    {
        objectp = addNewObject(entry);
    }
    if (entry->hasRefusedBytes())
    {
        // The same live identity can take its children in findOrphans even
        // when the uncompressed update leaves the refused bytes in place.
        return objectp;
    }

    // A normal network update takes over this object, not its children.
    // Keep their cache entries and overrides attached to its live local ID.
    releaseCacheEntry(entry);
    while (LLVOCacheEntry* child = entry->getChild())
    {
        if (child->getParentID() == local_id)
        {
            mOrphanMap[local_id].insert(child->getLocalID());
        }
    }

    return objectp;
}

// As above, but forcibly do the update.
void LLViewerRegion::forceUpdate()
{
    constexpr F32 max_update_time = 0.f;

    // One normal path for both terrain types. RenderTerrainPBRNormalsEnabled still selects
    // faceted shading, but it does so as a pbrterrainF permutation now -- a per-triangle normal
    // has no per-vertex representation to switch to here.
    mImpl->mLandp->idleUpdate(max_update_time);

    if (mParcelOverlay)
    {
        mParcelOverlay->idleUpdate(true);
    }
}

void LLViewerRegion::connectNeighbor(LLViewerRegion *neighborp, U32 direction)
{
    mImpl->mLandp->connectNeighbor(neighborp->mImpl->mLandp, direction);
}


void LLViewerRegion::disconnectAllNeighbors()
{
    mImpl->mLandp->disconnectAllNeighbors();
}

LLVLComposition * LLViewerRegion::getComposition() const
{
    return mImpl->mCompositionp;
}

F32 LLViewerRegion::getCompositionXY(const S32 x, const S32 y) const
{
    if (x >= 256)
    {
        if (y >= 256)
        {
            LLVector3d center = getCenterGlobal() + LLVector3d(256.f, 256.f, 0.f);
            LLViewerRegion *regionp = LLWorld::getInstance()->getRegionFromPosGlobal(center);
            if (regionp)
            {
                // OK, we need to do some hackery here - different simulators no longer use
                // the same composition values, necessarily.
                // If we're attempting to blend, then we want to make the fractional part of
                // this region match the fractional of the adjacent.  For now, just minimize
                // the delta.
                F32 our_comp = getComposition()->getValueScaled(255, 255);
                F32 adj_comp = regionp->getComposition()->getValueScaled(x - 256.f, y - 256.f);
                while (llabs(our_comp - adj_comp) >= 1.f)
                {
                    if (our_comp > adj_comp)
                    {
                        adj_comp += 1.f;
                    }
                    else
                    {
                        adj_comp -= 1.f;
                    }
                }
                return adj_comp;
            }
        }
        else
        {
            LLVector3d center = getCenterGlobal() + LLVector3d(256.f, 0, 0.f);
            LLViewerRegion *regionp = LLWorld::getInstance()->getRegionFromPosGlobal(center);
            if (regionp)
            {
                // OK, we need to do some hackery here - different simulators no longer use
                // the same composition values, necessarily.
                // If we're attempting to blend, then we want to make the fractional part of
                // this region match the fractional of the adjacent.  For now, just minimize
                // the delta.
                F32 our_comp = getComposition()->getValueScaled(255.f, (F32)y);
                F32 adj_comp = regionp->getComposition()->getValueScaled(x - 256.f, (F32)y);
                while (llabs(our_comp - adj_comp) >= 1.f)
                {
                    if (our_comp > adj_comp)
                    {
                        adj_comp += 1.f;
                    }
                    else
                    {
                        adj_comp -= 1.f;
                    }
                }
                return adj_comp;
            }
        }
    }
    else if (y >= 256)
    {
        LLVector3d center = getCenterGlobal() + LLVector3d(0.f, 256.f, 0.f);
        LLViewerRegion *regionp = LLWorld::getInstance()->getRegionFromPosGlobal(center);
        if (regionp)
        {
            // OK, we need to do some hackery here - different simulators no longer use
            // the same composition values, necessarily.
            // If we're attempting to blend, then we want to make the fractional part of
            // this region match the fractional of the adjacent.  For now, just minimize
            // the delta.
            F32 our_comp = getComposition()->getValueScaled((F32)x, 255.f);
            F32 adj_comp = regionp->getComposition()->getValueScaled((F32)x, y - 256.f);
            while (llabs(our_comp - adj_comp) >= 1.f)
            {
                if (our_comp > adj_comp)
                {
                    adj_comp += 1.f;
                }
                else
                {
                    adj_comp -= 1.f;
                }
            }
            return adj_comp;
        }
    }

    return getComposition()->getValueScaled((F32)x, (F32)y);
}

void LLViewerRegion::calculateCenterGlobal()
{
    mImpl->mCenterGlobal = mImpl->mOriginGlobal;
    mImpl->mCenterGlobal.mdV[VX] += 0.5 * mWidth;
    mImpl->mCenterGlobal.mdV[VY] += 0.5 * mWidth;
    mImpl->mCenterGlobal.mdV[VZ] = 0.5 * mImpl->mLandp->getMinZ() + mImpl->mLandp->getMaxZ();
}

void LLViewerRegion::calculateCameraDistance()
{
    mCameraDistanceSquared = (F32)(gAgentCamera.getCameraPositionGlobal() - getCenterGlobal()).magVecSquared();
}

std::ostream& operator<<(std::ostream &s, const LLViewerRegion &region)
{
    s << "{ ";
    s << region.mImpl->mHost;
    s << " mOriginGlobal = " << region.getOriginGlobal()<< "\n";
    std::string name(region.getName()), zone(region.getZoning());
    if (! name.empty())
    {
        s << " mName         = " << name << '\n';
    }
    if (! zone.empty())
    {
        s << " mZoning       = " << zone << '\n';
    }
    s << "}";
    return s;
}


// ---------------- Protected Member Functions ----------------

void LLViewerRegion::updateNetStats()
{
    F32 dt = mImpl->mLastNetUpdate.getElapsedTimeAndResetF32();

    LLCircuitData *cdp = gMessageSystem->mCircuitInfo.findCircuit(mImpl->mHost);
    if (!cdp)
    {
        cancelAttachmentRecovery();
        mAlive = false;
        return;
    }

    mAlive = true;
    mDeltaTime = dt;

    mLastPacketsIn =    mPacketsIn;
    mLastBitsIn =       mBitsIn;
    mLastPacketsOut =   mPacketsOut;
    mLastPacketsLost =  mPacketsLost;

    mPacketsIn =                cdp->getPacketsIn();
    mBitsIn =                   cdp->getBytesIn();
    mPacketsOut =               cdp->getPacketsOut();
    mPacketsLost =              cdp->getPacketsLost();
    mPingDelay =                cdp->getPingDelay();

    mBitsReceived += mBitsIn - mLastBitsIn;
    mPacketsReceived += mPacketsIn - mLastPacketsIn;
}


U32 LLViewerRegion::getPacketsLost() const
{
    LLCircuitData *cdp = gMessageSystem->mCircuitInfo.findCircuit(mImpl->mHost);
    if (!cdp)
    {
        LL_INFOS() << "LLViewerRegion::getPacketsLost couldn't find circuit for " << mImpl->mHost << LL_ENDL;
        return 0;
    }
    else
    {
        return cdp->getPacketsLost();
    }
}

S32 LLViewerRegion::getHttpResponderID() const
{
    return mImpl->mHttpResponderID;
}

bool LLViewerRegion::pointInRegionGlobal(const LLVector3d &point_global) const
{
    LLVector3 pos_region = getPosRegionFromGlobal(point_global);

    if (pos_region.mV[VX] < 0)
    {
        return false;
    }
    if (pos_region.mV[VX] >= mWidth)
    {
        return false;
    }
    if (pos_region.mV[VY] < 0)
    {
        return false;
    }
    if (pos_region.mV[VY] >= mWidth)
    {
        return false;
    }
    return true;
}

LLVector3 LLViewerRegion::getPosRegionFromGlobal(const LLVector3d &point_global) const
{
    LLVector3 pos_region;
    pos_region.setVec(point_global - mImpl->mOriginGlobal);
    return pos_region;
}

LLVector3d LLViewerRegion::getPosGlobalFromRegion(const LLVector3 &pos_region) const
{
    LLVector3d pos_region_d;
    pos_region_d.setVec(pos_region);
    return pos_region_d + mImpl->mOriginGlobal;
}

LLVector3 LLViewerRegion::getPosAgentFromRegion(const LLVector3 &pos_region) const
{
    LLVector3d pos_global = getPosGlobalFromRegion(pos_region);

    return gAgent.getPosAgentFromGlobal(pos_global);
}

LLVector3 LLViewerRegion::getPosRegionFromAgent(const LLVector3 &pos_agent) const
{
    return pos_agent - getOriginAgent();
}

F32 LLViewerRegion::getLandHeightRegion(const LLVector3& region_pos)
{
    return mImpl->mLandp->resolveHeightRegion( region_pos );
}

bool LLViewerRegion::isAlive()
{
    return mAlive;
}

bool LLViewerRegion::isOwnedSelf(const LLVector3& pos) const
{
    if (mParcelOverlay)
    {
        return mParcelOverlay->isOwnedSelf(pos);
    } else {
        return false;
    }
}

// Owned by a group you belong to?  (officer or member)
bool LLViewerRegion::isOwnedGroup(const LLVector3& pos) const
{
    if (mParcelOverlay)
    {
        return mParcelOverlay->isOwnedGroup(pos);
    } else {
        return false;
    }
}

// the new TCP coarse location handler node
class CoarseLocationUpdate : public LLHTTPNode
{
public:
    virtual void post(
        ResponsePtr responder,
        const LLSD& context,
        const LLSD& input) const
    {
        LLHost host(input["sender"].asString());

        LLWorld *world_inst = LLWorld::getInstance(); // Not a singleton!
        if (!world_inst)
        {
            return;
        }

        LLViewerRegion* region = world_inst->getRegion(host);
        if( !region )
        {
            return;
        }

        S32 target_index = input["body"]["Index"][0]["Prey"].asInteger();
        S32 you_index    = input["body"]["Index"][0]["You" ].asInteger();

        std::vector<U32>* avatar_locs = &region->mMapAvatars;
        std::vector<LLUUID>* avatar_ids = &region->mMapAvatarIDs;
        avatar_locs->clear();
        avatar_ids->clear();

        //LL_INFOS() << "coarse locations agent[0] " << input["body"]["AgentData"][0]["AgentID"].asUUID() << LL_ENDL;
        //LL_INFOS() << "my agent id = " << gAgent.getID() << LL_ENDL;
        //LL_INFOS() << ll_pretty_print_sd(input) << LL_ENDL;

        LLSD
            locs   = input["body"]["Location"],
            agents = input["body"]["AgentData"];
        LLSD::array_iterator
            locs_it = locs.beginArray(),
            agents_it = agents.beginArray();
        bool has_agent_data = input["body"].has("AgentData");

        for(int i=0;
            locs_it != locs.endArray();
            i++, locs_it++)
        {
            U8
                x = locs_it->get("X").asInteger(),
                y = locs_it->get("Y").asInteger(),
                z = locs_it->get("Z").asInteger();
            // treat the target specially for the map, and don't add you or the target
            if(i == target_index)
            {
                LLVector3d global_pos(region->getOriginGlobal());
                global_pos.mdV[VX] += (F64)x;
                global_pos.mdV[VY] += (F64)y;
                global_pos.mdV[VZ] += (F64)z * 4.0;
                LLAvatarTracker::instance().setTrackedCoarseLocation(global_pos);
            }
            else if( i != you_index)
            {
                U32 pos = 0x0;
                pos |= x;
                pos <<= 8;
                pos |= y;
                pos <<= 8;
                pos |= z;
                avatar_locs->push_back(pos);
                //LL_INFOS() << "next pos: " << x << "," << y << "," << z << ": " << pos << LL_ENDL;
                if(has_agent_data) // for backwards compatibility with old message format
                {
                    LLUUID agent_id(agents_it->get("AgentID").asUUID());
                    //LL_INFOS() << "next agent: " << agent_id.asString() << LL_ENDL;
                    avatar_ids->push_back(agent_id);
                }
            }
            if (has_agent_data)
            {
                agents_it++;
            }
        }
    }
};

// build the coarse location HTTP node under the "/message" URL
LLHTTPRegistration<CoarseLocationUpdate>
   gHTTPRegistrationCoarseLocationUpdate(
       "/message/CoarseLocationUpdate");


void sendRadarAlert(const LLUUID& agent, const std::string& region_str, bool entering)
{
    // If we're teleporting, we don't want to see the radar's alerts about EVERY agent leaving.
    if(gAgent.getTeleportState() != LLAgent::TELEPORT_NONE && !entering)
    {
        return;
    }
    LLSD args;
    args["AGENT"] = LLSLURL("agent", agent, "inspect").getSLURLString();
    args["REGION"] = region_str;

    LLNotification::Params notify_params;
    notify_params.substitutions = args;
    if (entering)
    {
        notify_params.name = "RadarAlertEnter";
        notify_params.payload = LLSD().with("respond_on_mousedown", true);
        notify_params.functor.function = boost::bind(&ALAvatarActions::zoomIn, agent);
    }
    else
    {
        notify_params.name = "RadarAlertLeave";
    }

    static LLCachedControl<bool> sLogRadarToChat(gSavedSettings, "AlchemyRadarAlertsToChat", false);
    notify_params.force_to_chat = sLogRadarToChat;
    LLNotifications::instance().add(notify_params);

}

static uuid_vec_t mVecAgents;

// the deprecated coarse location handler
void LLViewerRegion::updateCoarseLocations(LLMessageSystem* msg)
{
    //LL_INFOS() << "CoarseLocationUpdate" << LL_ENDL;
    mMapAvatars.clear();
    mMapAvatarIDs.clear(); // only matters in a rare case but it's good to be safe.

    static LLCachedControl<bool> sRadarAlerts(gSavedSettings, "AlchemyRadarAlerts", false);
    LLViewerRegion* cur_region = gAgent.getRegion();
    uuid_vec_t region_agents;

    U8 x_pos = 0;
    U8 y_pos = 0;
    U8 z_pos = 0;

    U32 pos = 0x0;

    S16 agent_index;
    S16 target_index;
    msg->getS16Fast(_PREHASH_Index, _PREHASH_You, agent_index);
    msg->getS16Fast(_PREHASH_Index, _PREHASH_Prey, target_index);

    bool has_agent_data = msg->hasFast(_PREHASH_AgentData);
    S32 count = msg->getNumberOfBlocksFast(_PREHASH_Location);
    for(S32 i = 0; i < count; i++)
    {
        msg->getU8Fast(_PREHASH_Location, _PREHASH_X, x_pos, i);
        msg->getU8Fast(_PREHASH_Location, _PREHASH_Y, y_pos, i);
        msg->getU8Fast(_PREHASH_Location, _PREHASH_Z, z_pos, i);
        LLUUID agent_id = LLUUID::null;
        if(has_agent_data)
        {
            msg->getUUIDFast(_PREHASH_AgentData, _PREHASH_AgentID, agent_id, i);
        }

        //LL_INFOS() << "  object X: " << (S32)x_pos << " Y: " << (S32)y_pos
        //      << " Z: " << (S32)(z_pos * 4)
        //      << LL_ENDL;

        // treat the target specially for the map
        if(i == target_index)
        {
            LLVector3d global_pos(mImpl->mOriginGlobal);
            global_pos.mdV[VX] += (F64)(x_pos);
            global_pos.mdV[VY] += (F64)(y_pos);
            global_pos.mdV[VZ] += (F64)(z_pos) * 4.0;
            LLAvatarTracker::instance().setTrackedCoarseLocation(global_pos);
        }

        //don't add you
        if( i != agent_index)
        {
            pos = 0x0;
            pos |= x_pos;
            pos <<= 8;
            pos |= y_pos;
            pos <<= 8;
            pos |= z_pos;
            mMapAvatars.push_back(pos);
            if(has_agent_data)
            {
                mMapAvatarIDs.push_back(agent_id);

                if (this == cur_region)
                {
                    region_agents.push_back(agent_id);
                    uuid_vec_t::iterator end = mVecAgents.end();
                    if (find(mVecAgents.begin(), end, agent_id) == end)
                    {
                        if (sRadarAlerts)
                            sendRadarAlert(agent_id, this->getName(), true);
                    }
                }
            }
        }
    }
    if (this == cur_region)
    {
        for (const LLUUID& agent: mVecAgents)
        {
            uuid_vec_t::iterator end = region_agents.end();
            if (find(region_agents.begin(), end, agent) == end)
            {
                if (sRadarAlerts)
                    sendRadarAlert(agent, this->getName(), false);
            }
        }
        mVecAgents.clear();
        mVecAgents = region_agents;
    }
}

void LLViewerRegion::getInfo(LLSD& info)
{
    info["Region"]["Host"] = getHost().getIPandPort();
    info["Region"]["Name"] = getName();
    U32 x, y;
    from_region_handle(getHandle(), &x, &y);
    info["Region"]["Handle"]["x"] = (LLSD::Integer)x;
    info["Region"]["Handle"]["y"] = (LLSD::Integer)y;
}

void LLViewerRegion::queryPBRTerrainFeatures()
{
    if (getCapability("ModifyRegion").empty())
    {
        LLFloaterRegionInfo::sRefreshFromRegion(this);
        return;
    }

    LLPBRTerrainFeatures::queueQuery(*this, [](LLUUID region_id, bool success, const LLModifyRegion& composition_changes)
    {
        if (!success) { return; }
        LLViewerRegion* region = LLWorld::getInstance()->getRegionFromID(region_id);
        if (!region) { return; }
        LLVLComposition* compp = region->getComposition();
        if (!compp) { return; }
        compp->apply(composition_changes);
        LLFloaterRegionInfo::sRefreshFromRegion(region);
    });
}

void LLViewerRegion::requestSimulatorFeatures()
{
    LL_DEBUGS("SimulatorFeatures") << "region " << getName() << " ptr " << this
                                   << " trying to request SimulatorFeatures" << LL_ENDL;
    // kick off a request for simulator features
    // setCapability() calls this the moment the cap is installed, before the
    // full set has been declared received, so look it up without that guard.
    std::string url;
    if (auto iter = mImpl->mCapabilities.find("SimulatorFeatures"); iter != mImpl->mCapabilities.end())
    {
        url = iter->second;
    }
    if (!url.empty())
    {
        const U64 region_handle = getHandle();
        const LLUUID region_id = getRegionID();
        std::string coroname =
            LLCoros::instance().launch("LLViewerRegionImpl::requestSimulatorFeatureCoro",
                                       boost::bind(&LLViewerRegionImpl::requestSimulatorFeatureCoro, url, region_handle));

        // requestSimulatorFeatures can be called from other coros,
        // launch() acts like a suspend()
        // Make sure we are still good to do
        LLCoros::checkStop();

        LL_INFOS("AppInit", "SimulatorFeatures") << "Launching " << coroname << " requesting simulator features from " << url << " for region " << region_id << LL_ENDL;
    }
    else
    {
        LL_WARNS("AppInit", "SimulatorFeatures") << "SimulatorFeatures cap not set" << LL_ENDL;
    }
}

boost::signals2::connection LLViewerRegion::setSimulatorFeaturesReceivedCallback(const caps_received_signal_t::slot_type& cb)
{
    return mSimulatorFeaturesReceivedSignal.connect(cb);
}

void LLViewerRegion::setSimulatorFeaturesReceived(bool received)
{
    mSimulatorFeaturesReceived = received;
    if (received)
    {
        mSimulatorFeaturesReceivedSignal(getRegionID(), this);
        mSimulatorFeaturesReceivedSignal.disconnect_all_slots();
    }
}

bool LLViewerRegion::simulatorFeaturesReceived() const
{
    return mSimulatorFeaturesReceived;
}

void LLViewerRegion::getSimulatorFeatures(LLSD& sim_features) const
{
    sim_features = mSimulatorFeatures;

}

void LLViewerRegion::setSimulatorFeatures(const LLSD& sim_features)
{
    std::stringstream str;

    LLSDSerialize::toPrettyXML(sim_features, str);
    LL_INFOS() << "region " << getName() << " "  << str.str() << LL_ENDL;
    mSimulatorFeatures = sim_features;

    setSimulatorFeaturesReceived(true);

    // WARNING: this is called from a coroutine, and flipping saved settings has a LOT of side effects, shuttle
    // the work below back to the main loop
    //

    // copy features to lambda in case the region is deleted before the lambda is executed
    LLSD features = mSimulatorFeatures;

    auto work = [=]()
        {
            // if region has MaxTextureResolution, set max_texture_dimension settings, otherwise use default
            if (features.has("MaxTextureResolution"))
            {
                S32 max_texture_resolution = features["MaxTextureResolution"].asInteger();
                gSavedSettings.setS32("max_texture_dimension_X", max_texture_resolution);
                gSavedSettings.setS32("max_texture_dimension_Y", max_texture_resolution);
            }
            else
            {
                gSavedSettings.setS32("max_texture_dimension_X", 1024);
                gSavedSettings.setS32("max_texture_dimension_Y", 1024);
            }

            if (features.has("PBRTerrainEnabled"))
            {
                bool enabled = features["PBRTerrainEnabled"];
                gSavedSettings.setBOOL("RenderTerrainPBREnabled", enabled);
            }
            else
            {
                gSavedSettings.setBOOL("RenderTerrainPBREnabled", false);
            }

            if (features.has("PBRTerrainTransformsEnabled"))
            {
                bool enabled = features["PBRTerrainTransformsEnabled"];
                gSavedSettings.setBOOL("RenderTerrainPBRTransformsEnabled", enabled);
            }
            else
            {
                gSavedSettings.setBOOL("RenderTerrainPBRTransformsEnabled", false);
            }
        };


    LLAppViewer::instance()->postToMainCoro(work);
}

void LLViewerRegion::findOrphans(U32 parent_id, const LLUUID& object_id)
{
    LLVOCacheEntry* parent = getCacheEntry(parent_id, false);
    if (parent && parent->hasRefusedBytes() && parent->isObject(object_id))
    {
        for (auto it = parent->getChildrenBegin(); it != parent->getChildrenEnd(); ++it)
        {
            if ((*it)->getParentID() == parent_id)
            {
                addVisibleChildCacheEntry(nullptr, *it);
            }
        }
    }

    const auto waiting = mOrphanMap.find(parent_id);
    if (waiting != mOrphanMap.end())
    {
        for (U32 child_id : waiting->second)
        {
            LLVOCacheEntry* child = getCacheEntry(child_id);
            if (child && child->getParentID() == parent_id)
            {
                addVisibleChildCacheEntry(nullptr, child);
            }
        }
    }
}

void LLViewerRegion::decodeBoundingInfo(LLVOCacheEntry* entry)
{
    if(!sVOCacheCullingEnabled)
    {
        gObjectList.processObjectUpdateFromCache(entry, this);
        return;
    }
    if(!entry || !entry->isValid())
    {
        return;
    }

    if(!entry->getEntry())
    {
        entry->setOctreeEntry(NULL);
    }

    if(entry->getEntry()->hasDrawable()) //already in the rendering pipeline
    {
        LLViewerRegion* old_regionp = ((LLDrawable*)entry->getEntry()->getDrawable())->getRegion();
        if(old_regionp != this && old_regionp)
        {
            LLViewerObject* obj = ((LLDrawable*)entry->getEntry()->getDrawable())->getVObj();
            if(obj)
            {
                //remove from old region
                old_regionp->killCacheEntry(obj->getLocalID());

                //change region
                obj->setRegion(this);
            }
        }

        addActiveCacheEntry(entry);

        //set parent id
        U32 parent_id = 0;
        if (entry->getDP()) // NULL if nothing cached
        {
            LLViewerObject::unpackParentID(entry->getDP(), parent_id);
        }
        if (parent_id != entry->getParentID())
        {
            detachCachedChild(entry);
            if (parent_id && parent_id != entry->getLocalID())
            {
                entry->setParentID(parent_id);
                attachCachedChild(entry, getCacheEntryForLinkset(parent_id));
            }
        }

        //update the object
        gObjectList.processObjectUpdateFromCache(entry, this);
        return; //done
    }

    //must not be active.
    llassert_always(!entry->isState(LLVOCacheEntry::ACTIVE));
    removeFromVOCacheTree(entry); //remove from cache octree if it is in.

    LLVector3 pos;
    LLVector3 scale;
    LLQuaternion rot;

    //decode spatial info and parent info
    U32 parent_id = entry->getDP() ? LLViewerObject::extractSpatialExtents(entry->getDP(), pos, scale, rot) : entry->getParentID();

    if (parent_id == entry->getLocalID())
    {
        // A malformed self-parent must not queue itself through the cache.
        parent_id = 0;
    }
    if (parent_id != entry->getParentID())
    {
        detachCachedChild(entry);
        mImpl->mVisibleEntries.erase(entry);
        mImpl->mWaitingSet.erase(entry);
        entry->setState(LLVOCacheEntry::INACTIVE);
    }

    LLVOCacheEntry* parent = parent_id ? getCacheEntryForLinkset(parent_id) : nullptr;
    const LLViewerObject* live_parent = parent_id && (!parent || !parent->isValid())
                                            ? findLiveCacheObject(parent_id)
                                            : nullptr;
    const bool parent_made = live_parent && (!parent || parent->isObject(live_parent->getID()));
    const auto placement = entry->takeParent(parent_id, parent, parent_made);
    entry->setBoundingInfo(pos, scale);

    // A cached parent supersedes the orphan bucket. Adopt only children that
    // still name this local ID.
    auto waiting = mOrphanMap.extract(entry->getLocalID());
    if (!waiting.empty())
    {
        for (U32 child_id : waiting.mapped())
        {
            LLVOCacheEntry* child = getCacheEntryForLinkset(child_id);
            if (child && child->getParentID() == entry->getLocalID())
            {
                entry->addChild(child);
            }
        }
    }

    if (placement != LLVOCacheEntry::EChildPlace::ROOT)
    {
        attachCachedChild(entry, parent);
        // addChild() updates cached bounds only for inactive parents. A live
        // parent's shared octree entry can belong to a drawable's render group.
        if (parent && parent->isState(LLVOCacheEntry::INACTIVE) &&
            parent->hasState(LLVOCacheEntry::IN_VO_TREE))
        {
            removeFromVOCacheTree(parent);
            addToVOCacheTree(parent);
        }
        if (placement == LLVOCacheEntry::EChildPlace::MADE)
        {
            addVisibleChildCacheEntry(nullptr, entry);
        }
        return;
    }

    if(!entry->getGroup() && entry->isState(LLVOCacheEntry::INACTIVE))
    {
        addToVOCacheTree(entry);
    }
    return ;
}

LLViewerRegion::eCacheUpdateResult LLViewerRegion::cacheFullUpdate(LLDataPackerBinaryBuffer &dp, U32 flags)
{
    LLUUID object_id;
    U32 local_id = 0;
    U32 crc = 0;
    dp.reset();
    U8 pcode = 0;
    U8 state = 0;
    if (!dp.unpackUUID(object_id, "ID") || object_id.isNull() ||
        !dp.unpackU32(local_id, "LocalID") || local_id == 0 ||
        !dp.unpackU8(pcode, "PCode") || !dp.unpackU8(state, "State") || !dp.unpackU32(crc, "CRC"))
    {
        return CACHE_UPDATE_DUPE;
    }
    dp.reset();

    // Nor is one sent whole kept in a cache that is already being removed.
    if (cacheRemovalRequested())
    {
        addCacheMissFull(local_id);
        return CACHE_UPDATE_DUPE;
    }

    retireCacheIdentity(local_id, object_id);
    LLVOCacheEntry* entry = getCacheEntry(local_id, false);
    if (entry)
    {
        const bool same_object = entry->isObject(object_id);
        if (same_object && entry->isRefused(crc))
        {
            return CACHE_UPDATE_DUPE;
        }

        const bool replace = !same_object || entry->needsReplacement() || entry->getCRC() != crc;
        const bool decode = replace || !entry->isValid();
        if (replace)
        {
            entry->updateEntry(crc, dp);
            mCacheDirty = true;
        }
        entry->setValid();
        entry->setUpdateFlags(flags);
        if (decode)
        {
            decodeBoundingInfo(entry);
        }
        return replace ? CACHE_UPDATE_CHANGED : CACHE_UPDATE_DUPE;
    }

    entry = new LLVOCacheEntry(local_id, crc, dp);
    record(LLStatViewer::OBJECT_CACHE_HIT_RATE, LLUnits::Ratio::fromValue(0));
    mImpl->mCacheMap[local_id] = entry;
    mCacheDirty = true;

    entry->setUpdateFlags(flags);
    decodeBoundingInfo(entry);
    return CACHE_UPDATE_ADDED;
}

LLViewerRegion::eCacheUpdateResult LLViewerRegion::cacheFullUpdate(LLViewerObject* objectp, LLDataPackerBinaryBuffer &dp, U32 flags)
{
    eCacheUpdateResult result = cacheFullUpdate(dp, flags);

    return result;
}

void LLViewerRegion::cacheFullUpdateGLTFOverride(LLGLTFOverrideCacheEntry override_data)
{
    const U32 local_id = override_data.mLocalId;
    if (override_data.mObjectId.isNull())
    {
        // A cached slot from an earlier session has not established identity
        // until the current simulator confirms it.
        const LLVOCacheEntry* entry = getCacheEntry(local_id);
        if (entry)
        {
            override_data.mObjectId = entry->getObjectID();
        }
    }

    auto [iter, added] = mImpl->mGLTFOverridesLLSD.try_emplace(local_id);
    if (!override_data.mSides.empty() || !iter->second.mSides.empty())
    {
        mGLTFOverridesDirty = true;
    }
    // An empty snapshot authoritatively clears older overrides, including
    // faces waiting for their base material. A new snapshot releases holds.
    iter->second = std::move(override_data);
}

void LLViewerRegion::holdGLTFOverride(U32 local_id, const LLUUID& object_id, S32 side)
{
    const auto entry = mImpl->mGLTFOverridesLLSD.find(local_id);
    if (entry != mImpl->mGLTFOverridesLLSD.end() && entry->second.mObjectId == object_id)
    {
        entry->second.hold(side, LLFrameTimer::getTotalSeconds());
    }
}

bool LLViewerRegion::namesGLTFOverride(U32 local_id, const LLUUID& object_id, S32 side) const
{
    const auto entry = mImpl->mGLTFOverridesLLSD.find(local_id);
    return entry != mImpl->mGLTFOverridesLLSD.end() &&
           entry->second.mObjectId == object_id && entry->second.names(side);
}

LLVOCacheEntry* LLViewerRegion::getCacheEntryForOctree(U32 local_id, const LLUUID& object_id)
{
    if(!sVOCacheCullingEnabled)
    {
        return NULL;
    }

    LLVOCacheEntry* entry = getCacheEntry(local_id);
    if (!entry || !entry->isObject(object_id))
    {
        return nullptr;
    }
    removeFromVOCacheTree(entry);

    return entry;
}

LLVOCacheEntry* LLViewerRegion::getCacheEntry(U32 local_id, bool valid)
{
    LLVOCacheEntry::vocache_entry_map_t::iterator iter = mImpl->mCacheMap.find(local_id);
    if(iter != mImpl->mCacheMap.end())
    {
        if(!valid || iter->second->isValid())
        {
            return iter->second;
        }
    }
    return NULL;
}

void LLViewerRegion::addCacheMiss(U32 id, LLViewerRegion::eCacheMissType cache_miss_type)
{
    mRegionCacheMissCount++;
    mCacheMissList.push_back(CacheMissItem(id, cache_miss_type));
}

const LLViewerObject* LLViewerRegion::findLiveCacheObject(U32 local_id) const
{
    LLUUID object_id;
    gObjectList.getUUIDFromLocal(object_id, local_id, getHost().getAddress(), getHost().getPort());
    const LLViewerObject* object = gObjectList.findObject(object_id);
    return object && !object->isDead() && object->getRegion() == this &&
           object->getLocalID() == local_id ? object : nullptr;
}

// Get data packer for this object, if we have cached data
// AND the CRC matches. JC
bool LLViewerRegion::cacheRemovalRequested() const
{
    return LLVOCache::instanceExists() && LLVOCache::getInstance()->isRemovalRequested(mHandle);
}

bool LLViewerRegion::probeCache(U32 local_id, U32 crc, U32 flags, U8 &cache_miss_type)
{
    //llassert(mCacheLoaded);  This assert failes often, changing to early-out -- davep, 2010/10/18

    // An object a cache about to be removed holds would never be made from it,
    // so it is asked for as the removed cache would have it asked for.
    if (cacheRemovalRequested())
    {
        addCacheMiss(local_id, CACHE_MISS_TYPE_TOTAL);
        cache_miss_type = CACHE_MISS_TYPE_TOTAL;
        return false;
    }

    LLVOCacheEntry* entry = getCacheEntry(local_id, false);

    if (entry)
    {
        if (entry->getCRC() == crc && (entry->needsFullUpdate() || entry->isRefused(crc)))
        {
            // The first refusal already scheduled a full request. A second
            // refusal waits for changed data.
            cache_miss_type = CACHE_MISS_TYPE_NONE;
            return true;
        }
        if (!entry->needsReplacement() && entry->getCRC() == crc)
        {
            // Record a hit
            mRegionCacheHitCount++;
            entry->recordHit();
            cache_miss_type = CACHE_MISS_TYPE_NONE;
            entry->setUpdateFlags(flags);

            if(entry->isState(LLVOCacheEntry::ACTIVE))
            {
                LLDrawable* drawable = (LLDrawable*)entry->getEntry()->getDrawable();
                if (drawable && drawable->getVObj())
                {
                    drawable->getVObj()->loadFlags(flags);
                }
                return true;
            }

            if(entry->isValid())
            {
                return true; //already probed
            }

            if (mImpl->mGLTFOverridesLLSD.contains(local_id))
            {
                dropGLTFOverridesOfAnother(local_id, entry->getObjectID());
            }
            entry->setValid();
            decodeBoundingInfo(entry);
            return true;
        }
        else
        {
            // LL_INFOS() << "CRC miss for " << local_id << LL_ENDL;

            addCacheMiss(local_id, CACHE_MISS_TYPE_CRC);
            cache_miss_type = CACHE_MISS_TYPE_CRC;
        }
    }
    else
    {   // Total miss, don't have the object in cache
        // LL_INFOS() << "Cache miss for " << local_id << LL_ENDL;
        addCacheMiss(local_id, CACHE_MISS_TYPE_TOTAL);
        cache_miss_type = CACHE_MISS_TYPE_TOTAL;
    }

    return false;
}

void LLViewerRegion::addCacheMissFull(const U32 local_id)
{
    addCacheMiss(local_id, CACHE_MISS_TYPE_TOTAL);
}

void LLViewerRegion::requestCacheMisses()
{
    if (!mCacheMissList.size())
    {
        return;
    }

    LLMessageSystem* msg = gMessageSystem;
    bool start_new_message = true;
    S32 blocks = 0;

    //send requests for all cache-missed objects
    for (CacheMissItem::cache_miss_list_t::iterator iter = mCacheMissList.begin(); iter != mCacheMissList.end(); ++iter)
    {
        if (start_new_message)
        {
            msg->newMessageFast(_PREHASH_RequestMultipleObjects);
            msg->nextBlockFast(_PREHASH_AgentData);
            msg->addUUIDFast(_PREHASH_AgentID, gAgent.getID());
            msg->addUUIDFast(_PREHASH_SessionID, gAgent.getSessionID());
            start_new_message = false;
        }

        msg->nextBlockFast(_PREHASH_ObjectData);
        msg->addU8Fast(_PREHASH_CacheMissType, (*iter).mType);
        msg->addU32Fast(_PREHASH_ID, (*iter).mID);

        LL_DEBUGS("AnimatedObjects") << "Requesting cache missed object " << (*iter).mID << LL_ENDL;

        blocks++;

        if (blocks >= 255)
        {
            sendReliableMessage();
            start_new_message = true;
            blocks = 0;
        }
    }

    // finish any pending message
    if (!start_new_message)
    {
        sendReliableMessage();
    }

    mCacheDirty = true ;
    // LL_INFOS() << "KILLDEBUG Sent cache miss full " << full_count << " crc " << crc_count << LL_ENDL;
    LLViewerStatsRecorder::instance().requestCacheMissesEvent(static_cast<S32>(mCacheMissList.size()));

    mCacheMissList.clear();
}

void LLViewerRegion::dumpCache()
{
    const S32 BINS = 4;
    S32 hit_bin[BINS];
    S32 change_bin[BINS];

    S32 i;
    for (i = 0; i < BINS; ++i)
    {
        hit_bin[i] = 0;
        change_bin[i] = 0;
    }

    LLVOCacheEntry *entry;
    for(LLVOCacheEntry::vocache_entry_map_t::iterator iter = mImpl->mCacheMap.begin(); iter != mImpl->mCacheMap.end(); ++iter)
    {
        entry = iter->second ;

        S32 hits = entry->getHitCount();
        S32 changes = entry->getCRCChangeCount();

        hits = llclamp(hits, 0, BINS-1);
        changes = llclamp(changes, 0, BINS-1);

        hit_bin[hits]++;
        change_bin[changes]++;
    }

    LL_INFOS() << "Count " << mImpl->mCacheMap.size() << LL_ENDL;
    for (i = 0; i < BINS; i++)
    {
        LL_INFOS() << "Hits " << i << " " << hit_bin[i] << LL_ENDL;
    }
    for (i = 0; i < BINS; i++)
    {
        LL_INFOS() << "Changes " << i << " " << change_bin[i] << LL_ENDL;
    }
    // TODO - add overrides cache too
}

void LLViewerRegion::clearVOCacheFromMemory()
{
    // The map holds the only references to its entries, and the sets, the
    // waiting list, the cache's tree, the drawables' octree entries and the
    // eviction walk's cursor hold bare pointers to them.
    std::vector<LLPointer<LLVOCacheEntry>> released;
    LLVOCacheEntry::releaseAll(mImpl->mCacheMap, { &mImpl->mActiveSet, &mImpl->mWaitingSet, &mImpl->mVisibleEntries },
                               [this](LLVOCacheEntry* entry) { removeFromVOCacheTree(entry); },
                               LLAppViewer::instance()->isQuitting() ? released : sRegionCacheCleanup);
    mImpl->mWaitingList.clear();
    mOrphanMap.clear();
    mLastVisitedEntry = NULL;
}

void LLViewerRegion::unpackRegionHandshake()
{
    LL_PROFILE_ZONE_SCOPED;
    LLMessageSystem *msg = gMessageSystem;

    U64 region_flags = 0;
    U64 region_protocols = 0;
    U8 sim_access;
    std::string sim_name;
    LLUUID sim_owner;
    bool is_estate_manager;
    F32 water_height;
    F32 billable_factor;
    LLUUID cache_id;

    msg->getU8Fast(_PREHASH_RegionInfo, _PREHASH_SimAccess, sim_access);
    msg->getStringFast(_PREHASH_RegionInfo, _PREHASH_SimName, sim_name);
    msg->getUUIDFast(_PREHASH_RegionInfo, _PREHASH_SimOwner, sim_owner);
    msg->getBOOLFast(_PREHASH_RegionInfo, _PREHASH_IsEstateManager, is_estate_manager);
    msg->getF32Fast(_PREHASH_RegionInfo, _PREHASH_WaterHeight, water_height);
    msg->getF32Fast(_PREHASH_RegionInfo, _PREHASH_BillableFactor, billable_factor);
    msg->getUUIDFast(_PREHASH_RegionInfo, _PREHASH_CacheID, cache_id);

    if (msg->hasFast(_PREHASH_RegionInfo4))
    {
        msg->getU64Fast(_PREHASH_RegionInfo4, _PREHASH_RegionFlagsExtended, region_flags);
        msg->getU64Fast(_PREHASH_RegionInfo4, _PREHASH_RegionProtocols, region_protocols);
    }
    else
    {
        U32 flags = 0;
        msg->getU32Fast(_PREHASH_RegionInfo, _PREHASH_RegionFlags, flags);
        region_flags = flags;
    }

    // What this handshake is about to overwrite, so the signal at the end of
    // this function can say whether it moved. The sim re-sends the handshake
    // when region-level settings change, so this is the path an estate
    // manager's maturity change or a rename actually arrives on.
    const U8 old_sim_access = mSimAccess;
    const std::string old_name = mName;

    setRegionFlags(region_flags);
    setRegionProtocols(region_protocols);
    setSimAccess(sim_access);
    setRegionNameAndZone(sim_name);
    setOwner(sim_owner);
    setIsEstateManager(is_estate_manager);
    setWaterHeight(water_height);
    setBillableFactor(billable_factor);

    // Under another ID, what the cache holds is no longer the region's: it is let go, and loaded again below for the
    // new ID, rather than answer probes and be saved under an ID it does not belong to. A handshake comes outside any
    // update of an object, so nothing is being read from an entry.
    if (ALObjectUpdate::handshakeEndsCache(mCacheLoaded, mImpl->mCacheID, cache_id))
    {
        LL_INFOS("Messaging") << "Region " << sim_name << " has a new object cache ID, letting its cache go" << LL_ENDL;
        clearVOCacheFromMemory();
        mImpl->mGLTFOverridesLLSD.clear();
        mGLTFOverridesDirty = false;
        mOrphanMap.clear();
        mCacheLoaded = false;
    }
    setCacheID(cache_id);

    LLUUID region_id;
    msg->getUUIDFast(_PREHASH_RegionInfo2, _PREHASH_RegionID, region_id);
    setRegionID(region_id);

    // Retrieve the CR-53 (Homestead/Land SKU) information
    S32 classID = 0;
    S32 cpuRatio = 0;
    std::string coloName;
    std::string productSKU;
    std::string productName;

    // the only reasonable way to decide if we actually have any data is to
    // check to see if any of these fields have positive sizes
    if (msg->getSizeFast(_PREHASH_RegionInfo3, _PREHASH_ColoName) > 0 ||
        msg->getSizeFast(_PREHASH_RegionInfo3, _PREHASH_ProductSKU) > 0 ||
        msg->getSizeFast(_PREHASH_RegionInfo3, _PREHASH_ProductName) > 0)
    {
        msg->getS32Fast     (_PREHASH_RegionInfo3, _PREHASH_CPUClassID,  classID);
        msg->getS32Fast     (_PREHASH_RegionInfo3, _PREHASH_CPURatio,    cpuRatio);
        msg->getStringFast  (_PREHASH_RegionInfo3, _PREHASH_ColoName,    coloName);
        msg->getStringFast  (_PREHASH_RegionInfo3, _PREHASH_ProductSKU,  productSKU);
        msg->getStringFast  (_PREHASH_RegionInfo3, _PREHASH_ProductName, productName);

        mClassID = classID;
        mCPURatio = cpuRatio;
        mColoName = coloName;
        mProductSKU = productSKU;
        mProductName = productName;
    }

    mCentralBakeVersion = region_protocols & 1; // was (S32)gSavedSettings.getBOOL("UseServerTextureBaking");
    LLVLComposition *compp = getComposition();
    if (compp)
    {
        LLUUID tmp_id;

        bool changed = false;

        // Get the 4 textures for land
        msg->getUUIDFast(_PREHASH_RegionInfo, _PREHASH_TerrainDetail0, tmp_id);
        changed |= (tmp_id != compp->getDetailAssetID(0));
        compp->setDetailAssetID(0, tmp_id);

        msg->getUUIDFast(_PREHASH_RegionInfo, _PREHASH_TerrainDetail1, tmp_id);
        changed |= (tmp_id != compp->getDetailAssetID(1));
        compp->setDetailAssetID(1, tmp_id);

        msg->getUUIDFast(_PREHASH_RegionInfo, _PREHASH_TerrainDetail2, tmp_id);
        changed |= (tmp_id != compp->getDetailAssetID(2));
        compp->setDetailAssetID(2, tmp_id);

        msg->getUUIDFast(_PREHASH_RegionInfo, _PREHASH_TerrainDetail3, tmp_id);
        changed |= (tmp_id != compp->getDetailAssetID(3));
        compp->setDetailAssetID(3, tmp_id);

        // Get the start altitude and range values for land textures
        F32 tmp_f32;
        msg->getF32Fast(_PREHASH_RegionInfo, _PREHASH_TerrainStartHeight00, tmp_f32);
        changed |= (tmp_f32 != compp->getStartHeight(0));
        compp->setStartHeight(0, tmp_f32);

        msg->getF32Fast(_PREHASH_RegionInfo, _PREHASH_TerrainStartHeight01, tmp_f32);
        changed |= (tmp_f32 != compp->getStartHeight(1));
        compp->setStartHeight(1, tmp_f32);

        msg->getF32Fast(_PREHASH_RegionInfo, _PREHASH_TerrainStartHeight10, tmp_f32);
        changed |= (tmp_f32 != compp->getStartHeight(2));
        compp->setStartHeight(2, tmp_f32);

        msg->getF32Fast(_PREHASH_RegionInfo, _PREHASH_TerrainStartHeight11, tmp_f32);
        changed |= (tmp_f32 != compp->getStartHeight(3));
        compp->setStartHeight(3, tmp_f32);


        msg->getF32Fast(_PREHASH_RegionInfo, _PREHASH_TerrainHeightRange00, tmp_f32);
        changed |= (tmp_f32 != compp->getHeightRange(0));
        compp->setHeightRange(0, tmp_f32);

        msg->getF32Fast(_PREHASH_RegionInfo, _PREHASH_TerrainHeightRange01, tmp_f32);
        changed |= (tmp_f32 != compp->getHeightRange(1));
        compp->setHeightRange(1, tmp_f32);

        msg->getF32Fast(_PREHASH_RegionInfo, _PREHASH_TerrainHeightRange10, tmp_f32);
        changed |= (tmp_f32 != compp->getHeightRange(2));
        compp->setHeightRange(2, tmp_f32);

        msg->getF32Fast(_PREHASH_RegionInfo, _PREHASH_TerrainHeightRange11, tmp_f32);
        changed |= (tmp_f32 != compp->getHeightRange(3));
        compp->setHeightRange(3, tmp_f32);

        // If this is an UPDATE (params already ready, we need to regenerate
        // all of our terrain stuff, by
        if (compp->getParamsReady())
        {
            // Update if the land changed
            if (changed)
            {
                getLand().dirtyAllPatches();
            }
        }
        else
        {
            compp->setParamsReady();
        }

        // Capabilities arrive over HTTP after the seed-cap round trip, so the
        // first handshake for a region always precedes them. Query the PBR
        // terrain composition now if the cap is here, otherwise once it is.
        if (capabilitiesReceived())
        {
            queryPBRTerrainFeatures();
        }
        else
        {
            LLFloaterRegionInfo::sRefreshFromRegion(this);
            if (!mTerrainQueryOnCaps)
            {
                mTerrainQueryOnCaps = true;
                // The signal fires inside the seed-cap coroutine, and the
                // query launches a coroutine of its own from the main coro.
                setCapabilitiesReceivedCallback([](const LLUUID& region_id, LLViewerRegion*)
                {
                    LLAppViewer::instance()->postToMainCoro([region_id]()
                    {
                        if (LLViewerRegion* region = LLWorld::getInstance()->getRegionFromID(region_id))
                        {
                            region->queryPBRTerrainFeatures();
                        }
                    });
                });
            }
        }
    }


    // Now that we have the name, we can load the cache file
    // off disk.
    loadObjectCache();

    // After loading cache, signal that simulator can start
    // sending data.
    // TODO: Send all upstream viewer->sim handshake info here.
    LLHost host = msg->getSender();
    msg->newMessageFast(_PREHASH_RegionHandshakeReply);
    msg->nextBlockFast(_PREHASH_AgentData);
    msg->addUUIDFast(_PREHASH_AgentID, gAgent.getID());
    msg->addUUIDFast(_PREHASH_SessionID, gAgent.getSessionID());
    msg->nextBlockFast(_PREHASH_RegionInfo);
    U32 flags = 0;
    flags |= REGION_HANDSHAKE_SUPPORTS_SELF_APPEARANCE;

    if(sVOCacheCullingEnabled)
    {
        flags |= 0x00000001; //set the bit 0 to be 1 to ask sim to send all cacheable objects.
    }
    if(mImpl->mCacheMap.empty())
    {
        flags |= 0x00000002; //set the bit 1 to be 1 to tell sim the cache file is empty, no need to send cache probes.
    }
    msg->addU32Fast(_PREHASH_Flags, flags);

    // build a lambda to be used as callback on ACK or timeout
    void (*region_handshake_reply_callback)(void**, S32) = [](void**, S32 result)
    {
        if(LLApp::isExiting()) return;
        if (result != LL_ERR_NOERR)
        {
            LL_WARNS("Messaging") << "RegionHandshakeReply failed with err=" << result << LL_ENDL;
        }
    };

    // This is a crucial message for establishing a connection to a region
    // (either the main region or a visible neighbor).
    msg->sendReliable(
        host,
        gSavedSettings.getS32("UseCircuitCodeMaxRetries"),
        false,
        (F32Seconds)gSavedSettings.getF32("UseCircuitCodeTimeout"),
        region_handshake_reply_callback,
        NULL);

    mRegionTimer.reset(); //reset region timer.

    // Announced after the reply is away, and only when one of the two values
    // anyone listens for actually moved -- a handshake arrives for every
    // neighbour that comes into view, and almost none of them are a change to
    // a region already on screen.
    if (mSimAccess != old_sim_access || mName != old_name)
    {
        sRegionInfoChangedSignal(this);
    }
}

boost::signals2::connection LLViewerRegion::setRegionInfoChangedCallback(const region_info_signal_t::slot_type& cb)
{
    return sRegionInfoChangedSignal.connect(cb);
}

// static
void LLViewerRegionImpl::buildCapabilityNames(LLSD& capabilityNames)
{
    capabilityNames.append("AbuseCategories");
    capabilityNames.append("AcceptFriendship");
    capabilityNames.append("AcceptGroupInvite"); // ReadOfflineMsgs recieved messages only!!!
    capabilityNames.append("AgentPreferences");
    capabilityNames.append("AgentProfile");
    capabilityNames.append("AgentState");
    capabilityNames.append("AttachmentResources");
    capabilityNames.append("AvatarPickerSearch");
    capabilityNames.append("AvatarRenderInfo");
    capabilityNames.append("CharacterProperties");
    capabilityNames.append("ChatSessionRequest");
    capabilityNames.append("CopyInventoryFromNotecard");
    capabilityNames.append("CreateInventoryCategory");
    capabilityNames.append("DeclineFriendship");
    capabilityNames.append("DeclineGroupInvite"); // ReadOfflineMsgs recieved messages only!!!
    capabilityNames.append("DispatchRegionInfo");
    capabilityNames.append("DirectDelivery");
    capabilityNames.append("EnvironmentSettings");
    capabilityNames.append("EstateAccess");
    capabilityNames.append("EstateChangeInfo");
    capabilityNames.append("EventQueueGet");
    capabilityNames.append("ExtEnvironment");

    capabilityNames.append("FetchLib2");
    capabilityNames.append("FetchLibDescendents2");
    capabilityNames.append("FetchInventory2");
    capabilityNames.append("FetchInventoryDescendents2");
    capabilityNames.append("IncrementCOFVersion");
    capabilityNames.append("CreateTaskInventoryItem");
    capabilityNames.append("RequestTaskInventory");
    AISAPI::getCapNames(capabilityNames);

    capabilityNames.append("InterestList");

    capabilityNames.append("InventoryThumbnailUpload");
    capabilityNames.append("GetDisplayNames");
    capabilityNames.append("GetExperiences");
    capabilityNames.append("AgentExperiences");
    capabilityNames.append("FindExperienceByName");
    capabilityNames.append("GetExperienceInfo");
    capabilityNames.append("GetAdminExperiences");
    capabilityNames.append("GetCreatorExperiences");
    capabilityNames.append("ExperiencePreferences");
    capabilityNames.append("GroupExperiences");
    capabilityNames.append("UpdateExperience");
    capabilityNames.append("IsExperienceAdmin");
    capabilityNames.append("IsExperienceContributor");
    capabilityNames.append("RegionExperiences");
    capabilityNames.append("ExperienceQuery");
    capabilityNames.append("GetMetadata");
    capabilityNames.append("GetObjectCost");
    capabilityNames.append("GetObjectPhysicsData");
    capabilityNames.append("GroupAPIv1");
    capabilityNames.append("GroupMemberData");
    capabilityNames.append("GroupProposalBallot");
    capabilityNames.append("HomeLocation");
    capabilityNames.append("LandResources");
    capabilityNames.append("LSLSyntax");
    capabilityNames.append("MapLayer");
    capabilityNames.append("MapLayerGod");
    capabilityNames.append("MeshUploadFlag");
    capabilityNames.append("ModifyMaterialParams");
    capabilityNames.append("ModifyRegion");
    capabilityNames.append("NavMeshGenerationStatus");
    capabilityNames.append("NewFileAgentInventory");
    capabilityNames.append("ObjectAnimation");
    capabilityNames.append("ObjectMedia");
    capabilityNames.append("ObjectMediaNavigate");
    capabilityNames.append("ObjectNavMeshProperties");
    capabilityNames.append("ParcelPropertiesUpdate");
    capabilityNames.append("ParcelVoiceInfoRequest");
    capabilityNames.append("ProductInfoRequest");
    capabilityNames.append("ProvisionVoiceAccountRequest");
    capabilityNames.append("VoiceSignalingRequest");
    capabilityNames.append("ReadOfflineMsgs"); // Requires to respond reliably: AcceptFriendship, AcceptGroupInvite, DeclineFriendship, DeclineGroupInvite
    capabilityNames.append("RegionObjects");
    capabilityNames.append("RegionSchedule");
    capabilityNames.append("RemoteParcelRequest");
    capabilityNames.append("RenderMaterials");
    capabilityNames.append("RequestTextureDownload");
    capabilityNames.append("ResourceCostSelected");
    capabilityNames.append("RetrieveNavMeshSrc");
    capabilityNames.append("ScriptDefinitions");
    capabilityNames.append("SearchStatRequest");
    capabilityNames.append("SearchStatTracking");
    capabilityNames.append("SendPostcard");
    capabilityNames.append("SendUserReport");
    capabilityNames.append("SendUserReportWithScreenshot");
    capabilityNames.append("ServerReleaseNotes");
    capabilityNames.append("SetDisplayName");
    capabilityNames.append("SimConsoleAsync");
    capabilityNames.append("SimulatorFeatures");
    capabilityNames.append("SpatialVoiceModerationRequest");
    capabilityNames.append("StartGroupProposal");
    capabilityNames.append("TerrainNavMeshProperties");
    capabilityNames.append("TextureStats");
    capabilityNames.append("UntrustedSimulatorMessage");
    capabilityNames.append("UpdateAgentInformation");
    capabilityNames.append("UpdateAgentLanguage");
    capabilityNames.append("UpdateAvatarAppearance");
    capabilityNames.append("UpdateGestureAgentInventory");
    capabilityNames.append("UpdateGestureTaskInventory");
    capabilityNames.append("UpdateNotecardAgentInventory");
    capabilityNames.append("UpdateNotecardTaskInventory");
    capabilityNames.append("UpdateScriptAgent");
    capabilityNames.append("UpdateScriptTask");
    capabilityNames.append("UpdateSettingsAgentInventory");
    capabilityNames.append("UpdateSettingsTaskInventory");
    capabilityNames.append("UploadAgentProfileImage");
    capabilityNames.append("UpdateMaterialAgentInventory");
    capabilityNames.append("UpdateMaterialTaskInventory");
    capabilityNames.append("UploadBakedTexture");
    capabilityNames.append("UserInfo");
    capabilityNames.append("ViewerAsset");
    capabilityNames.append("ViewerBenefits");
    capabilityNames.append("ViewerMetrics");
    capabilityNames.append("ViewerStartAuction");
    capabilityNames.append("ViewerStats");

    // Please add new capabilities alphabetically to reduce
    // merge conflicts.
}

void LLViewerRegion::setSeedCapability(const std::string& url)
{
    const U64 region_handle = getHandle();
    if (getCapability("Seed") == url)
    {
        LL_DEBUGS("CrossingCaps") << "Reconciling repeated Seed capability grant" << LL_ENDL;
        LLCoros::instance().launch("LLViewerRegionImpl::requestBaseCapabilitiesCompleteCoro",
            boost::bind(&LLViewerRegionImpl::requestBaseCapabilitiesCompleteCoro, region_handle));
        LLCoros::checkStop();
        return;
    }

    cancelAttachmentRecovery();
    mImpl->mSeedCapabilityEpoch = std::make_shared<const bool>(false);
    const auto epoch = mImpl->mSeedCapabilityEpoch;
    mImpl->mSeedCapabilityAcceptedSequence = 0;
    mImpl->mSeedCapAttempts = 0;
    mImpl->mCapabilities.clear();
    mViewerAssetUrl.clear();
    mImpl->mEventQueueURL.clear();
    ++mImpl->mEventQueueGeneration;
    mImpl->mUntrustedSimulatorURL.clear();
    mImpl->mHost.setUntrustedSimulatorCap(std::string{});
    setCapabilitiesReceived(false);
    setCapability("Seed", url);
    LLEventPoll* old_poll = std::exchange(mImpl->mEventPoll, nullptr);
    delete old_poll;
    if (!LLViewerRegionImpl::getSeedCapabilityRegion(region_handle, epoch, url, 0))
    {
        return;
    }
    LLCoros::instance().launch("LLViewerRegionImpl::requestBaseCapabilitiesCoro",
        boost::bind(&LLViewerRegionImpl::requestBaseCapabilitiesCoro, region_handle));
    LLCoros::checkStop();
}

S32 LLViewerRegion::getNumSeedCapRetries()
{
    return mImpl->mSeedCapAttempts;
}

void LLViewerRegion::setCapability(const std::string& name, const std::string& url)
{
    std::string effective_url = url;
    if (name == "ViewerAsset")
    {
        if (const char* override_url = getenv("VIEWERASSET"))
        {
            effective_url = override_url;
        }
    }
    if (name == "InterestList" && getCapability(name) != effective_url)
    {
        cancelAttachmentRecovery();
    }
    bool add_to_mapping = true;

    std::string base_url = get_base_cap_url(effective_url);
    //we need a multimap, since CERTAIN PEOPLE use non-unique URIs for each Cap.
    //let's check if this cap name is already registered for this URI
    //TODO: Better represented as map of sets
    if(mCapURLMappings.count(base_url) > 0)
    {
        auto iter = mCapURLMappings.find(base_url);

        while(iter != mCapURLMappings.cend())
        {
            if(iter->second == name)
            {
                add_to_mapping = false;
                break;
            }
            ++iter;
        }
    }

    if(add_to_mapping)
        mCapURLMappings.insert(std::pair<std::string, std::string>(base_url, name));


    if (name == "EventQueueGet")
    {
        if (mImpl->mEventQueueURL == effective_url)
        {
            return;
        }
        mImpl->mEventQueueURL = effective_url;
        const U64 generation = ++mImpl->mEventQueueGeneration;
        const U64 region_handle = getHandle();
        const auto epoch = mImpl->mSeedCapabilityEpoch;
        const std::string seed = getCapability("Seed");
        const LLHost host = getHost();
        LLEventPoll* old_poll = std::exchange(mImpl->mEventPoll, nullptr);
        delete old_poll;
        LLViewerRegion* current = LLViewerRegionImpl::getSeedCapabilityRegion(region_handle, epoch, seed, 0);
        if (!current || current->getRegionImplNC()->mEventQueueGeneration != generation || effective_url.empty())
        {
            return;
        }
        auto poll = std::make_unique<LLEventPoll>(effective_url, host);
        // Its constructor launches a coroutine. A new Seed/owner or newer
        // endpoint may have superseded it before the constructor returns.
        current = LLViewerRegionImpl::getSeedCapabilityRegion(region_handle, epoch, seed, 0);
        if (current && current->getRegionImplNC()->mEventQueueGeneration == generation)
        {
            current->getRegionImplNC()->mEventPoll = poll.release();
        }
        return;
    }
    if (name == "UntrustedSimulatorMessage")
    {
        if (mImpl->mUntrustedSimulatorURL != effective_url)
        {
            mImpl->mUntrustedSimulatorURL = effective_url;
            mImpl->mHost.setUntrustedSimulatorCap(effective_url);
        }
        return;
    }
    const auto existing = mImpl->mCapabilities.find(name);
    if (existing != mImpl->mCapabilities.end() && existing->second == effective_url)
    {
        if (name == "ViewerAsset")
        {
            mViewerAssetUrl = effective_url; // Repair any pre-existing cache divergence.
        }
        return;
    }
    mImpl->mCapabilities[name] = effective_url;
    if (name == "ViewerAsset")
    {
        mViewerAssetUrl = effective_url;
    }
    else if (name == "SimulatorFeatures")
    {
        requestSimulatorFeatures();
    }
}

bool LLViewerRegion::isSpecialCapabilityName(std::string_view name)
{
    return name == "EventQueueGet" || name == "UntrustedSimulatorMessage";
}

std::string LLViewerRegion::getCapability(std::string_view name) const
{
    if (!capabilitiesReceived() && (name != "Seed") && (name != "ObjectMedia"))
    {
        LL_WARNS("Capabilities") << "getCapability called before caps received for " << name << LL_ENDL;
    }

    CapabilityMap::const_iterator iter = mImpl->mCapabilities.find(name);
    if(iter == mImpl->mCapabilities.end())
    {
        return {};
    }

    return iter->second;
}

bool LLViewerRegion::isCapabilityAvailable(std::string_view name) const
{
    if (!capabilitiesReceived() && (name != "Seed") && (name != "ObjectMedia"))
    {
        LL_WARNS("Capabilities") << "isCapabilityAvailable called before caps received for " << name << LL_ENDL;
    }

    if (!mImpl->mCapabilities.contains(name))
    {
        return false;
    }

    return true;
}

std::set<std::string> LLViewerRegion::getCapURLNames(const std::string &cap_url)
{
    std::set<std::string> url_capnames;
    if(mCapURLMappings.count(cap_url) > 0)
    {
        auto range = mCapURLMappings.equal_range(cap_url);

        for (url_mapping_t::iterator iter = range.first; iter != range.second; ++iter)
        {
            url_capnames.insert(iter->second);
        }
    }
    return url_capnames;
}


bool LLViewerRegion::isCapURLMapped(const std::string &cap_url)
{
    return (mCapURLMappings.count(cap_url) > 0);
}

std::set<std::string> LLViewerRegion::getAllCaps()
{
    std::set<std::string> url_capnames;
    for (auto& capability : mImpl->mCapabilities)
    {
        url_capnames.insert(capability.first);
    }
    return url_capnames;
}

bool LLViewerRegion::capabilitiesReceived() const
{
    return mCapabilitiesState == CAPABILITIES_STATE_RECEIVED;
}

bool LLViewerRegion::capabilitiesError() const
{
    return mCapabilitiesState == CAPABILITIES_STATE_ERROR;
}

void LLViewerRegion::setCapabilitiesReceived(bool received)
{
    if (received && capabilitiesReceived())
    {
        return;
    }
    mCapabilitiesState = received ? CAPABILITIES_STATE_RECEIVED : CAPABILITIES_STATE_INIT;
    if (!received)
    {
        return;
    }
    const U64 region_handle = getHandle();
    const auto epoch = mImpl->mSeedCapabilityEpoch;
    const std::string seed = getCapability("Seed");
    const LLUUID region_id = getRegionID();
    // Keep the single-shot signal alive if a callback replaces/deletes this
    // region, and never touch members through the old this pointer afterward.
    capability_ready_signal_t callbacks;
    callbacks.swap(mCapabilitiesReceivedSignal);
    callbacks.set_combiner(CapabilityReadyCombiner{[region_handle, epoch, seed]
    {
        return LLViewerRegionImpl::getSeedCapabilityRegion(region_handle, epoch, seed, 0) != nullptr;
    }});
    callbacks(region_id, this);
    LLViewerRegion* current = LLViewerRegionImpl::getSeedCapabilityRegion(region_handle, epoch, seed, 0);
    if (!current)
    {
        return;
    }
    current->mCapabilitiesReceivedSignal.disconnect_all_slots();
    LLFloaterPermsDefault::sendInitialPerms();
    current = LLViewerRegionImpl::getSeedCapabilityRegion(region_handle, epoch, seed, 0);
    if (current)
    {
        current->setInterestListMode(gAgent.getInterestListMode());
    }
}

void LLViewerRegion::setCapabilitiesError()
{
    mCapabilitiesState = CAPABILITIES_STATE_ERROR;
}

boost::signals2::connection LLViewerRegion::setCapabilitiesReceivedCallback(const caps_received_signal_t::slot_type& cb)
{
    return mCapabilitiesReceivedSignal.connect(cb);
}

void LLViewerRegion::logActiveCapabilities() const
{
    log_capabilities(mImpl->mCapabilities);
}


bool LLViewerRegion::requestPostCapability(const std::string &capName, LLSD &postData, httpCallback_t cbSuccess, httpCallback_t cbFailure)
{
    std::string url = getCapability(capName);

    if (url.empty())
    {
        LL_WARNS("Region") << "Could not retrieve region " << getRegionID()
            << " POST capability \"" << capName << "\"" << LL_ENDL;
        return false;
    }

    LLCoreHttpUtil::HttpCoroutineAdapter::callbackHttpPost(url, gAgent.getAgentPolicy(), postData, cbSuccess, cbFailure);
    return true;
}

bool LLViewerRegion::requestGetCapability(const std::string &capName, httpCallback_t cbSuccess, httpCallback_t cbFailure)
{
    std::string url;

    url = getCapability(capName);

    if (url.empty())
    {
        LL_WARNS("Region") << "Could not retrieve region " << getRegionID()
                           << " GET capability \"" << capName << "\"" << LL_ENDL;
        return false;
    }

    LLCoreHttpUtil::HttpCoroutineAdapter::callbackHttpGet(url, gAgent.getAgentPolicy(), cbSuccess, cbFailure);
    return true;
}

bool LLViewerRegion::requestDelCapability(const std::string &capName, httpCallback_t cbSuccess, httpCallback_t cbFailure)
{
    std::string url;

    url = getCapability(capName);

    if (url.empty())
    {
        LL_WARNS("Region") << "Could not retrieve region " << getRegionID() << " DEL capability \"" << capName << "\"" << LL_ENDL;
        return false;
    }

    LLCoreHttpUtil::HttpCoroutineAdapter::callbackHttpDel(url, gAgent.getAgentPolicy(), cbSuccess, cbFailure);
    return true;
}

void LLViewerRegion::setInterestListMode(const std::string &new_mode)
{
    if (new_mode != mInterestListMode)
    {
        cancelAttachmentRecovery();
        mInterestListMode = new_mode;

        if (mInterestListMode != IL_MODE_DEFAULT && mInterestListMode != IL_MODE_360)
        {
            LL_WARNS("360Capture") << "Region " << getRegionID() << " setInterestListMode() invalid interest list mode: "
                << mInterestListMode << ", setting to default" << LL_ENDL;
            mInterestListMode = IL_MODE_DEFAULT;
        }

        LLSD body;
        body["mode"] = mInterestListMode;
        if (requestPostCapability("InterestList", body,
                                  [](const LLSD &response) {
                                      LL_DEBUGS("360Capture") << "InterestList capability responded: \n"
                                          << ll_pretty_print_sd(response) << LL_ENDL;
                                  }))
        {
            LL_DEBUGS("360Capture") << "Region " << getRegionID()
                                    << " Successfully posted an InterestList capability request with payload: \n"
                                    << ll_pretty_print_sd(body) << LL_ENDL;
        }
        else
        {
            LL_WARNS("360Capture") << "Region " << getRegionID()
                                   << " Unable to post an InterestList capability request with payload: \n"
                                   << ll_pretty_print_sd(body) << LL_ENDL;
        }
    }
    else
    {
        LL_DEBUGS("360Capture") << "Region " << getRegionID() << "No change, skipping Interest List mode POST to "
                                << new_mode << " mode" << LL_ENDL;
    }
}


namespace
{
// Viewer-thread scalar, shared only by automatic requests across region owners.
F64 sNextAutomaticAttachmentRecovery = 0.0;
}

void LLViewerRegion::cancelAttachmentRecovery()
{
    mImpl->mAttachmentRecovery.cancel();
    auto adapter = std::exchange(mImpl->mAttachmentRecoveryAdapter, nullptr);
    if (adapter)
    {
        try { adapter->cancelSuspendedOperation(); }
        catch (...) {} // Lease is already invalid; timeout still retires transport.
    }
}

void LLViewerRegion::requestAttachmentRecovery()
{
    const F64 now = LLFrameTimer::getTotalSeconds();
    auto& gate = mImpl->mAttachmentRecovery;
    if (!gate.eligible(now, sNextAutomaticAttachmentRecovery) || LLApp::isExiting() ||
        gDisconnected || !isAlive() || !capabilitiesReceived() ||
        !LLWorld::instanceExists() || !LLWorld::getInstance()->isRegionListed(this) ||
        gAgent.getInterestListMode() != IL_MODE_DEFAULT || mInterestListMode != IL_MODE_DEFAULT ||
        !isCapabilityAvailable("InterestList"))
    {
        return;
    }

    const U64 handle = getHandle();
    const auto epoch = mImpl->mSeedCapabilityEpoch;
    const U64 attempt = gate.begin(now, sNextAutomaticAttachmentRecovery);
    if (!attempt) return;

    try
    {
        const std::string seed = getCapability("Seed");
        const std::string url = getCapability("InterestList");
        auto adapter = std::make_shared<LLCoreHttpUtil::HttpCoroutineAdapter>(
            "AttachmentInterestRecovery", gAgent.getAgentPolicy());
        mImpl->mAttachmentRecoveryAdapter = adapter;
        LL_INFOS("AvatarAttachmentRecovery") << "Requesting bounded region interest recovery; handle="
            << handle << " attempt=" << gate.attempts << LL_ENDL;
        // No region/avatar pointer crosses a coroutine suspension. The existing
        // Seed lease and exact endpoint/attempt protect replacement and reuse.
        LLCoros::instance().launch("AttachmentInterestRecovery",
            [handle, epoch, seed, url, attempt, adapter]
            {
                const auto owned = [&]() -> LLViewerRegion*
                {
                    if (!LLWorld::instanceExists()) return nullptr;
                    LLViewerRegion* region = LLWorld::getInstance()->getRegionFromHandle(handle);
                    if (!region) return nullptr;
                    auto* impl = region->getRegionImplNC();
                    const auto seed_cap = impl->mCapabilities.find("Seed");
                    const auto interest_cap = impl->mCapabilities.find("InterestList");
                    if (impl->mSeedCapabilityEpoch != epoch ||
                        seed_cap == impl->mCapabilities.end() || seed_cap->second != seed ||
                        interest_cap == impl->mCapabilities.end() || interest_cap->second != url ||
                        !region->getRegionImplNC()->mAttachmentRecovery.inFlight ||
                        region->getRegionImplNC()->mAttachmentRecovery.sequence != attempt)
                    {
                        return nullptr;
                    }
                    return region;
                };
                LLViewerRegion* region = owned();
                if (!region) return;
                if (LLApp::isExiting() || gDisconnected || !region->isAlive() ||
                    !region->capabilitiesReceived() || region->getInterestListMode() != IL_MODE_DEFAULT ||
                    gAgent.getInterestListMode() != IL_MODE_DEFAULT)
                {
                    region->cancelAttachmentRecovery();
                    return;
                }
                region = nullptr; // No raw owner is retained across suspension.
                LLCore::HttpStatus status;
                bool exception = false;
                try
                {
                    auto request = std::make_shared<LLCore::HttpRequest>();
                    auto options = std::make_shared<LLCore::HttpOptions>();
                    options->setTimeout(30);
                    options->setRetries(0);
                    const LLSD result = adapter->deleteAndSuspend(request, url, options);
                    status = LLCoreHttpUtil::HttpCoroutineAdapter::getStatusFromLLSD(
                        result[LLCoreHttpUtil::HttpCoroutineAdapter::HTTP_RESULTS]);
                }
                catch (const LLCoros::Stop&)
                {
                    region = owned();
                    if (region) region->cancelAttachmentRecovery();
                    throw; // Preserve ordinary coroutine shutdown/cancellation.
                }
                catch (...)
                {
                    exception = true;
                }
                region = owned();
                if (!region) return;
                auto* impl = region->getRegionImplNC();
                if (impl->mAttachmentRecovery.finish(attempt))
                {
                    impl->mAttachmentRecoveryAdapter.reset();
                    LL_INFOS("AvatarAttachmentRecovery") << "Region interest recovery completed; handle=" << handle << " success="
                        << (!exception && bool(status)) << " exception=" << exception
                        << " status=" << status.toTerseString()
                        << "; HTTP acknowledgement does not certify linked-child completeness" << LL_ENDL;
                }
            });
    }
    catch (...)
    {
        LLViewerRegion* region = LLWorld::instanceExists() ? LLWorld::getInstance()->getRegionFromHandle(handle) : nullptr;
        if (region && region->getRegionImplNC()->mSeedCapabilityEpoch == epoch &&
            region->getRegionImplNC()->mAttachmentRecovery.finish(attempt))
        {
            auto adapter = std::exchange(region->getRegionImplNC()->mAttachmentRecoveryAdapter, nullptr);
            if (adapter)
            {
                try { adapter->cancelSuspendedOperation(); }
                catch (...) {} // Invalidated attempt still cannot publish a completion.
            }
        }
        // Allocation/launch failure must not escape an avatar idle update or
        // bypass the already charged cooldown/budget.
    }
}

void LLViewerRegion::resetInterestList()
{
    cancelAttachmentRecovery();
    mImpl->mAttachmentRecovery.manual(LLFrameTimer::getTotalSeconds(), sNextAutomaticAttachmentRecovery);
    if (requestDelCapability("InterestList", [](const LLSD &response) {
                            LL_DEBUGS("360Capture") << "InterestList capability DEL responded: \n" << ll_pretty_print_sd(response) << LL_ENDL;
                        }))
    {
        LL_DEBUGS("360Capture") << "Region " << getRegionID() << " Successfully reset InterestList capability" << LL_ENDL;
    }
    else
    {
        LL_WARNS("360Capture") << "Region " << getRegionID() << " Unable to DEL InterestList capability request" << LL_ENDL;
    }
}


LLSpatialPartition *LLViewerRegion::getSpatialPartition(U32 type)
{
    if (type < mImpl->mObjectPartition.size() && type < PARTITION_VO_CACHE)
    {
        return (LLSpatialPartition*)mImpl->mObjectPartition[type];
    }
    return NULL;
}

LLVOCachePartition* LLViewerRegion::getVOCachePartition()
{
    if(PARTITION_VO_CACHE < mImpl->mObjectPartition.size())
    {
        return (LLVOCachePartition*)mImpl->mObjectPartition[PARTITION_VO_CACHE];
    }
    return NULL;
}

// the viewer can not yet distinquish between normal- and estate-owned objects
// so we collapse these two bits and enable the UI if either are set
const U64 ALLOW_RETURN_ENCROACHING_OBJECT = REGION_FLAGS_ALLOW_RETURN_ENCROACHING_OBJECT
                                            | REGION_FLAGS_ALLOW_RETURN_ENCROACHING_ESTATE_OBJECT;

bool LLViewerRegion::objectIsReturnable(const LLVector3& pos, const std::vector<LLBBox>& boxes) const
{
    return (mParcelOverlay != NULL)
        && (mParcelOverlay->isOwnedSelf(pos)
            || mParcelOverlay->isOwnedGroup(pos)
            || (getRegionFlag(ALLOW_RETURN_ENCROACHING_OBJECT)
                && mParcelOverlay->encroachesOwned(boxes)) );
}

bool LLViewerRegion::childrenObjectReturnable( const std::vector<LLBBox>& boxes ) const
{
    bool result = false;
    result = ( mParcelOverlay && mParcelOverlay->encroachesOnUnowned( boxes ) ) ? 1 : 0;
    return result;
}

bool LLViewerRegion::objectsCrossParcel(const std::vector<LLBBox>& boxes) const
{
    return mParcelOverlay && mParcelOverlay->encroachesOnNearbyParcel(boxes);
}

void LLViewerRegion::getNeighboringRegions( std::vector<LLViewerRegion*>& uniqueRegions )
{
    mImpl->mLandp->getNeighboringRegions( uniqueRegions );
}
void LLViewerRegion::getNeighboringRegionsStatus( std::vector<S32>& regions )
{
    mImpl->mLandp->getNeighboringRegionsStatus( regions );
}
void LLViewerRegion::showReleaseNotes()
{
    std::string url = this->getCapability("ServerReleaseNotes");

    if (url.empty()) {
        // HACK haven't received the capability yet, we'll wait until
        // it arives.
        mReleaseNotesRequested = true;
        return;
    }

    LLWeb::loadURL(url);
    mReleaseNotesRequested = false;
}

std::string LLViewerRegion::getDescription() const
{
    return stringize(*this);
}

bool LLViewerRegion::meshUploadEnabled() const
{
    return (mSimulatorFeatures.has("MeshUploadEnabled") &&
        mSimulatorFeatures["MeshUploadEnabled"].asBoolean());
}

bool LLViewerRegion::bakesOnMeshEnabled() const
{
    return (mSimulatorFeatures.has("BakesOnMeshEnabled") &&
        mSimulatorFeatures["BakesOnMeshEnabled"].asBoolean());
}

bool LLViewerRegion::dynamicPathfindingEnabled() const
{
    return ( mSimulatorFeatures.has("DynamicPathfindingEnabled") &&
             mSimulatorFeatures["DynamicPathfindingEnabled"].asBoolean());
}

bool LLViewerRegion::avatarHoverHeightEnabled() const
{
    return ( mSimulatorFeatures.has("AvatarHoverHeightEnabled") &&
             mSimulatorFeatures["AvatarHoverHeightEnabled"].asBoolean());
}
/* Static Functions */

void log_capabilities(const CapabilityMap &capmap)
{
    // Copy into sorted map for ordered output
    using SortedCapabilityMap = std::map<std::string, std::string>;
    SortedCapabilityMap sorted_capmap;
    sorted_capmap.insert(capmap.begin(), capmap.end());

    S32 count = 0;
    SortedCapabilityMap::const_iterator iter;
    for (iter = sorted_capmap.begin(); iter != sorted_capmap.end(); ++iter, ++count)
    {
        if (!iter->second.empty())
        {
            LL_INFOS() << "log_capabilities: " << iter->first << " URL is " << iter->second << LL_ENDL;
        }
    }
    LL_INFOS() << "log_capabilities: Dumped " << count << " entries." << LL_ENDL;
}
void LLViewerRegion::resetMaterialsCapThrottle()
{
    F32 requests_per_sec =  1.0f; // original default;
    if (   mSimulatorFeatures.has("RenderMaterialsCapability")
        && mSimulatorFeatures["RenderMaterialsCapability"].isReal() )
    {
        requests_per_sec = (F32)mSimulatorFeatures["RenderMaterialsCapability"].asReal();
        if ( requests_per_sec == 0.0f )
        {
            requests_per_sec = 1.0f;
            LL_WARNS("Materials")
                << "region '" << getName()
                << "' returned zero for RenderMaterialsCapability; using default "
                << requests_per_sec << " per second"
                << LL_ENDL;
        }
        LL_DEBUGS("Materials") << "region '" << getName()
                               << "' RenderMaterialsCapability " << requests_per_sec
                               << LL_ENDL;
    }
    else
    {
        LL_DEBUGS("Materials")
            << "region '" << getName()
            << "' did not return RenderMaterialsCapability, using default "
            << requests_per_sec << " per second"
            << LL_ENDL;
    }

    mMaterialsCapThrottleTimer.resetWithExpiry( 1.0f / requests_per_sec );
}

U32 LLViewerRegion::getMaxMaterialsPerTransaction() const
{
    U32 max_entries = 50; // original hard coded default
    if (   mSimulatorFeatures.has( "MaxMaterialsPerTransaction" )
        && mSimulatorFeatures[ "MaxMaterialsPerTransaction" ].isInteger())
    {
        max_entries = mSimulatorFeatures[ "MaxMaterialsPerTransaction" ].asInteger();
    }
    return max_entries;
}

std::string LLViewerRegion::getSimHostName()
{
    if (mSimulatorFeaturesReceived)
    {
        return mSimulatorFeatures.has("HostName") ? mSimulatorFeatures["HostName"].asString() : getHost().getHostName();
    }
    return std::string("...");
}


bool LLViewerRegion::isRegionWebRTCEnabled()
{
    if (mSimulatorFeaturesReceived && mSimulatorFeatures.has("VoiceServerType"))
    {
        return mSimulatorFeatures["VoiceServerType"].asString() == "webrtc";
    }
    return false;
}

void LLViewerRegion::applyCacheMiscExtras(LLViewerObject* obj, S32 face)
{
    LL_PROFILE_ZONE_SCOPED_CATEGORY_DISPLAY;
    if (!obj || obj->isLocalOnly() || obj->getRegion() != this)
    {
        return;
    }

    const auto iter = mImpl->mGLTFOverridesLLSD.find(obj->getLocalID());
    if (iter == mImpl->mGLTFOverridesLLSD.end() || !iter->second.isFor(obj->getID()))
    {
        return;
    }

    LLGLTFOverrideCacheEntry& entry = iter->second;
    if (entry.mObjectId.isNull())
    {
        entry.mObjectId = obj->getID();
    }
    entry.materialize();

    const S32 num_faces = obj->getNumTEs();
    const S32 region_faces = obj->getRegionFaceCount();
    if (face >= num_faces)
    {
        return;
    }
    const S32 first = face < 0 ? 0 : face;
    const S32 last = face < 0 ? num_faces : face + 1;
    const F64 now = LLFrameTimer::getTotalSeconds();
    for (S32 i = first; i < last; ++i)
    {
        if (entry.isHeld(i, now))
        {
            continue;
        }
        const LLTextureEntry* tep = obj->getTE(static_cast<U8>(i));
        const LLGLTFMaterial* wanted = entry.overrideFor(i, region_faces);
        if (tep && !LLGLTFOverrideCacheEntry::sameOverride(tep->getGLTFMaterialOverride(), wanted))
        {
            // A face can normalize its override for its base material. Keep
            // the simulator snapshot and other faces independent of that edit.
            LLPointer<LLGLTFMaterial> copy = wanted ? new LLGLTFMaterial(*wanted) : nullptr;
            obj->setTEGLTFMaterialOverride(static_cast<U8>(i), copy.get());
        }
    }
}

U32 LLViewerRegion::getChatRange() const
{
     return mSayRange;
}

U32 LLViewerRegion::getShoutRange() const
{
    return mShoutRange;
}

U32 LLViewerRegion::getWhisperRange() const
{
    return mWhisperRange;
}

