/** PPD775/776: production HTTP state branches with host-owned boundary facades. */
#include <algorithm>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

using S32=int; using F32=float;
constexpr S32 HTTP_NOT_FOUND=404, HTTP_SERVICE_UNAVAILABLE=503;
constexpr S32 HTTP_REQUESTED_RANGE_NOT_SATISFIABLE=416, HTTP_FORBIDDEN=403;
constexpr S32 CAP_MISSING_EXPIRATION_DELAY=1;
enum FTType { FTT_DEFAULT, FTT_SERVER_BAKE, FTT_HOST_BAKE, FTT_MAP_TILE };
struct NullLog { template<class T> NullLog& operator<<(const T&) { return *this; } };
inline NullLog null_log;
#define LL_WARNS(...) null_log
#define LL_INFOS(...) null_log
#define LL_INFOS_ONCE(...) null_log
#define LL_DEBUGS(...) null_log
#define LL_ENDL ""
#define LL_PROFILE_ZONE_NAMED_CATEGORY_THREAD(...) ((void)0)
#define LOG_TXT "Texture"
bool gDisconnected=false;
struct LLAppViewer { static bool isExiting() { return false; } };
struct Settings {} gSavedSettings;
template<class T> struct LLCachedControl
{
    T value;
    LLCachedControl(Settings&,const char*,T initial):value(initial){}
    operator T() const { return value; }
};
namespace LLCore
{
struct HttpStatus
{
    S32 value=0;
    explicit HttpStatus(S32 initial=0):value(initial){}
    bool operator==(const HttpStatus&) const=default;
    std::string toTerseString() const { return std::to_string(value); }
};
}
struct ID
{
    S32 value=0;
    bool operator==(const ID&) const=default;
    void setNull() { value=0; }
    std::string asString() const { return "fixture-asset"; }
};
struct LLViewerRegion
{
    ID id{2};
    ID getRegionID() const { return id; }
    std::string getViewerAssetUrl() const { return "fixture://current-viewerasset"; }
};
struct RetryPolicy
{
    bool pending=false; F32 seconds=0;
    bool shouldRetry(F32& wait) const { wait=seconds; return pending; }
};
struct Timer { S32 expiry=0; void setTimerExpirySec(S32 value) { expiry=value; } };
struct Image
{
    S32 bytes=0,discard=2;
    S32 getDataSize() const { return bytes; }
    S32 getDiscardLevel() const { return discard; }
};
struct ImagePtr
{
    std::shared_ptr<Image> value;
    bool notNull() const { return bool(value); }
    Image* operator->() const { return value.get(); }
};
struct Fetcher
{
    S32 mHttpSemaphore=1,mHttpHighWater=128,mHttpLowWater=64,wakes=0,waiters=0;
    void wakeHttpService() { ++wakes; }
    S32 getHttpWaitersCount() const { return waiters; }
    void addHttpWaiter(const ID&) { ++waiters; }
};
inline void invariant(bool okay,const char* condition)
{ if(!okay)throw std::runtime_error(condition); }
#define llassert(value) invariant(bool(value),#value)
#define llassert_always(value) invariant(bool(value),#value)

struct LLTextureFetchWorker
{
    enum State { INIT,LOAD_FROM_NETWORK,WAIT_HTTP_RESOURCE,WAIT_HTTP_RESOURCE2,
                 SEND_HTTP_REQ,WAIT_HTTP_REQ,DECODE_IMAGE,DONE };
    enum Write { NOT_WRITE,CAN_WRITE,SHOULD_WRITE };
    State mState=WAIT_HTTP_REQ;
    Write mWriteToCacheState=CAN_WRITE;
    bool mLoaded=true,mCanUseHTTP=true,mCanUseCapability=true,mHaveAllData=false;
    bool mFetchFailed=false,mHttpHasResource=true;
    S32 mRequestedSize=-1,mRetryAttempt=0,mRegionRetryAttempt=0,mLoadedDiscard=-1;
    S32 mResourceWaitCount=0,resets=0,decode_calls=0;
    FTType mFTType=FTT_DEFAULT;
    ID mID{1},mLastRegionId{1};
    std::string mUrl="fixture://old-viewerasset/?texture_id=fixture-asset",mGetReason="fixture response";
    ImagePtr mFormattedImage;
    LLCore::HttpStatus mGetStatus{404};
    LLViewerRegion actual_region;
    LLViewerRegion* region=&actual_region;
    RetryPolicy mFetchRetryPolicy;
    Timer mRegionRetryTimer;
    Fetcher fetcher;
    Fetcher* mFetcher=&fetcher;
    LLViewerRegion* getRegion() { return region; }
    void setState(State value) { mState=value; }
    void setUrl(const std::string& value) { mUrl=value; }
    void resetFormattedData() { mFormattedImage.value.reset(); ++resets; }
    bool doWork(S32) { invariant(mState==DECODE_IMAGE,"Only decode continuation is facade-owned"); ++decode_calls; return false; }
    // @SEMAPHORES@
    bool waitStep(S32 param);
    bool loadStep();
    bool resourceStep();
};

// @PRODUCTION@

struct Checks
{
    unsigned assertions=0,failed=0,cases=0;
    bool routing=true,semaphore=true;
    std::string context;
    void check(bool result,const std::string& message)
    {
        ++assertions;
        if(result)return;
        ++failed;std::cerr<<context<<": "<<message<<'\n';
    }
};

void terminalCase(Checks& test,FTType type,S32 status,S32 region_case,bool partial)
{
    LLTextureFetchWorker worker;
    worker.mFTType=type;worker.mGetStatus=LLCore::HttpStatus(status);
    worker.mWriteToCacheState=type==FTT_MAP_TILE?LLTextureFetchWorker::NOT_WRITE:LLTextureFetchWorker::CAN_WRITE;
    if(type==FTT_SERVER_BAKE)worker.mUrl="fixture://appearance/texture/aux2/bake";
    if(type==FTT_MAP_TILE)worker.mUrl="fixture://map/tile";
    if(region_case==0)worker.actual_region.id=worker.mLastRegionId;
    if(region_case==2)worker.region=nullptr;
    if(partial)worker.mFormattedImage.value=std::make_shared<Image>(Image{600,2});
    const auto old_url=worker.mUrl;
    const bool direct=type==FTT_SERVER_BAKE || type==FTT_MAP_TILE;
    const bool map_404=type==FTT_MAP_TILE && status==404;
    const bool expected_retry=!direct && status!=403 && !partial && region_case!=0;
    const bool expected_decode=partial && !map_404;
    test.context="type="+std::to_string(type)+" status="+std::to_string(status)+
        " region="+std::to_string(region_case)+" partial="+std::to_string(partial);
    ++test.cases;
    worker.waitStep(0);
    if(test.routing)
    {
        test.check(worker.mState==(expected_retry?LLTextureFetchWorker::INIT:
            expected_decode?LLTextureFetchWorker::DECODE_IMAGE:LLTextureFetchWorker::DONE),"failure state");
        test.check(worker.mRetryAttempt==(expected_retry?1:0),"bounded existing retry count");
        test.check(worker.decode_calls==(expected_decode?1:0),"existing partial-data decode continuation");
        test.check(worker.mFetchFailed==expected_decode,"partial data keeps degraded-fetch marker");
        test.check(worker.resets==(!expected_retry&&!expected_decode&&!map_404?1:0),"failure cleanup count");
        if(direct)test.check(worker.mUrl==old_url,"direct bake/map URL must survive failure");
        if(expected_retry)test.check(worker.mUrl.empty(),"capability retry drops old route");
        if(expected_decode)
        {test.check(worker.mFormattedImage.notNull(),"partial bytes remain owned");test.check(worker.mLoadedDiscard==2,"partial discard retained");}
    }
    if(test.semaphore)
    {
        test.check(!worker.mHttpHasResource,"leaving WAIT_HTTP_REQ releases global HTTP slot");
        test.check(worker.fetcher.mHttpSemaphore==0,"one release per failed HTTP attempt");
        test.check(worker.fetcher.wakes==1,"exactly one below-low-water wake");
    }
    // Complete actual refresh after a fixture-authored INIT/cache miss. No
    // transport/cache/decoder implementation is substituted for these blocks.
    if(worker.mState==LLTextureFetchWorker::INIT)
    {
        worker.mState=LLTextureFetchWorker::LOAD_FROM_NETWORK;
        worker.loadStep();
        if(test.routing)
        {
            test.check(!direct,"explicit URL-backed request must never enter capability refresh");
            if(worker.region)
            {
                test.check(worker.mState==LLTextureFetchWorker::WAIT_HTTP_RESOURCE,"current capability admitted");
                test.check(worker.mUrl=="fixture://current-viewerasset/?texture_id=fixture-asset","current capability route");
                test.check(worker.mLastRegionId==worker.region->id,"current region remembered");
            }
            else
            {
                test.check(worker.mState==LLTextureFetchWorker::LOAD_FROM_NETWORK,"missing region waits for capability");
                test.check(worker.mRegionRetryAttempt==1&&worker.mRegionRetryTimer.expiry==1,"existing capability-wait bound retained");
                test.check(worker.mUrl.empty(),"missing region cannot invent a route");
            }
        }
        if(worker.mState==LLTextureFetchWorker::WAIT_HTTP_RESOURCE)
        {
            worker.resourceStep();
            if(test.semaphore)
            {test.check(worker.mHttpHasResource&&worker.fetcher.mHttpSemaphore==1,"next HTTP attempt acquires exactly one slot");}
        }
    }
}

void loadControls(Checks& test)
{
    for(auto type:{FTT_SERVER_BAKE,FTT_MAP_TILE})
    {
        LLTextureFetchWorker worker;worker.mState=LLTextureFetchWorker::LOAD_FROM_NETWORK;
        worker.mFTType=type;worker.mUrl="fixture://original-explicit-route";
        const auto url=worker.mUrl;worker.loadStep();++test.cases;
        test.check(worker.mUrl==url,"load preserves explicit source URL");
        test.check(worker.mState==LLTextureFetchWorker::WAIT_HTTP_RESOURCE,"explicit route resumes its HTTP path");
    }
    LLTextureFetchWorker delayed;delayed.mState=LLTextureFetchWorker::LOAD_FROM_NETWORK;
    delayed.mFTType=FTT_SERVER_BAKE;delayed.mUrl="fixture://appearance/original";
    delayed.mFetchRetryPolicy={true,10.f};delayed.loadStep();++test.cases;
    test.check(delayed.mState==LLTextureFetchWorker::LOAD_FROM_NETWORK,"existing bake retry delay respected");
    test.check(delayed.mUrl=="fixture://appearance/original"&&delayed.mRetryAttempt==0,"retry delay does not rewrite or duplicate request");
}

int main(int argc,char** argv)
{
    Checks test;
    if(argc==2&&std::string(argv[1])=="--routing-only")test.semaphore=false;
    else if(argc==2&&std::string(argv[1])=="--semaphore-only")test.routing=false;
    else if(argc!=1)return 2;
    for(auto type:{FTT_DEFAULT,FTT_SERVER_BAKE,FTT_HOST_BAKE,FTT_MAP_TILE})
        for(S32 status:{404,503,403})for(S32 region=0;region<3;++region)for(bool partial:{false,true})
            terminalCase(test,type,status,region,partial);
    loadControls(test);
    std::cout<<"{\"cases\":"<<test.cases<<",\"assertions\":"<<test.assertions
             <<",\"failed\":"<<test.failed<<",\"routing\":"<<(test.routing?"true":"false")
             <<",\"semaphore\":"<<(test.semaphore?"true":"false")<<"}\n";
    return test.failed?1:0;
}
