// PPD-638: controlled boundaries for the actual region/cache/object-list bodies.
// The message transport and drawable work are controlled boundaries.
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <unordered_map>
#include <set>
#include <string>
#include <vector>

using U8 = std::uint8_t;
using U32 = std::uint32_t;
using U64 = std::uint64_t;
using S32 = std::int32_t;
using F32 = float;
using F64 = double;
using LLPCode = U8;
#define LL_PROFILE_ZONE_SCOPED_CATEGORY_NETWORK
#define LL_PROFILE_ZONE_SCOPED_CATEGORY_DISPLAY
#define LL_WARNS(...) std::clog
#define LL_INFOS(...) std::clog
#define LL_DEBUGS(...) std::clog
#define LL_ENDL '\n'
#define llassert assert
struct FixtureAssertion
{
    const char* condition;
};
#define llassert_always(condition) do { if (!(condition)) throw FixtureAssertion{#condition}; } while (false)

struct LLUUID
{
    static const LLUUID null;
    unsigned char mData[16]{};
    auto operator<=>(const LLUUID&) const = default;
    bool isNull() const { return *this == LLUUID{}; }
    bool notNull() const { return !isNull(); }
    void generate() { mData[0] = 255; }
};
const LLUUID LLUUID::null{};
constexpr U32 UUID_BYTES = 16;
std::ostream& operator<<(std::ostream& out, const LLUUID& id) { return out << unsigned(id.mData[0]); }
LLUUID uuid(U8 first) { return {{first}}; }

constexpr LLPCode LL_PCODE_VOLUME = 9;
constexpr LLPCode LL_PCODE_LEGACY_AVATAR = 0x2f;
constexpr LLPCode LL_PCODE_LEGACY_GRASS = 0x5f;
constexpr LLPCode LL_PCODE_LEGACY_TREE = 0xff;

struct LLVector3
{
    F32 mV[3]{};
};
// Scalar equivalents of the vector operations used by the three extracted
// production bounds methods. Spatial values live on the octree entry, and
// access without that entry is an error just as it is in the viewer.
struct LLVector4a
{
    F32 values[4]{};
    struct Scalar { F32 value; F32 getF32() const { return value; } };
    void load3(const F32* source)
    {
        std::copy_n(source, 3, values);
        values[3] = 0.f;
    }
    void setSub(const LLVector4a& a, const LLVector4a& b)
    {
        for (S32 i = 0; i < 4; ++i) values[i] = a[i] - b[i];
    }
    void setAdd(const LLVector4a& a, const LLVector4a& b)
    {
        for (S32 i = 0; i < 4; ++i) values[i] = a[i] + b[i];
    }
    void add(const LLVector4a& other)
    {
        for (S32 i = 0; i < 4; ++i) values[i] += other[i];
    }
    void sub(const LLVector4a& other)
    {
        for (S32 i = 0; i < 4; ++i) values[i] -= other[i];
    }
    void mul(F32 value) { for (auto& component : values) component *= value; }
    Scalar getLength3() const
    {
        return {std::sqrt(values[0] * values[0] + values[1] * values[1] + values[2] * values[2])};
    }
    F32& operator[](S32 index) { return values[index]; }
    F32 operator[](S32 index) const { return values[index]; }
};
template<class T> T llmin(T a, T b) { return std::min(a, b); }
template<class T> T llclamp(T value, T low, T high) { return std::clamp(value, low, high); }
void update_min_max(LLVector4a& minimum, LLVector4a& maximum, const LLVector4a& point)
{
    for (S32 i = 0; i < 4; ++i)
    {
        minimum[i] = std::min(minimum[i], point[i]);
        maximum[i] = std::max(maximum[i], point[i]);
    }
}
struct LLQuaternion {};
struct Packet
{
    LLUUID id;
    U32 local = 0;
    U32 crc = 0;
    U32 parent = 0;
    U8 pcode = LL_PCODE_VOLUME;
    bool malformed = false;
    LLVector3 position{};
    LLVector3 scale{{1.f, 1.f, 1.f}};
};
// The identity fields have the production packed layout. The remaining fields
// drive the controlled spatial and drawable paths of this fixture.
constexpr S32 PACKET_CRC_OFFSET = UUID_BYTES + sizeof(U32) + 2;
constexpr S32 PACKET_PARENT_OFFSET = PACKET_CRC_OFFSET + sizeof(U32);
constexpr S32 PACKET_MALFORMED_OFFSET = PACKET_PARENT_OFFSET + sizeof(U32);
constexpr S32 PACKET_POSITION_OFFSET = PACKET_MALFORMED_OFFSET + 1;
constexpr S32 PACKET_SCALE_OFFSET = PACKET_POSITION_OFFSET + sizeof(LLVector3::mV);
constexpr S32 PACKET_SIZE = PACKET_SCALE_OFFSET + sizeof(LLVector3::mV);
constexpr S32 MVT_U32 = 0;
constexpr S32 MVT_LLUUID = 1;
void htolememcpy(void* to, const void* from, S32, S32 size) { std::memcpy(to, from, size); }

std::array<U8, PACKET_SIZE> encodePacket(const Packet& packet)
{
    std::array<U8, PACKET_SIZE> bytes{};
    std::memcpy(bytes.data(), packet.id.mData, UUID_BYTES);
    std::memcpy(bytes.data() + UUID_BYTES, &packet.local, sizeof(packet.local));
    bytes[UUID_BYTES + sizeof(U32)] = packet.pcode;
    std::memcpy(bytes.data() + PACKET_CRC_OFFSET, &packet.crc, sizeof(packet.crc));
    std::memcpy(bytes.data() + PACKET_PARENT_OFFSET, &packet.parent, sizeof(packet.parent));
    bytes[PACKET_MALFORMED_OFFSET] = packet.malformed;
    std::memcpy(bytes.data() + PACKET_POSITION_OFFSET, packet.position.mV, sizeof(packet.position.mV));
    std::memcpy(bytes.data() + PACKET_SCALE_OFFSET, packet.scale.mV, sizeof(packet.scale.mV));
    return bytes;
}
struct LLDataPackerBinaryBuffer
{
    LLDataPackerBinaryBuffer() = default;
    LLDataPackerBinaryBuffer(U8* buffer, S32 count) { assignBuffer(buffer, count); }
    explicit LLDataPackerBinaryBuffer(const Packet& input) : storage(encodePacket(input))
    {
        assignBuffer(storage.data(), PACKET_SIZE);
    }
    void assignBuffer(U8* buffer, S32 count)
    {
        mBufferp = buffer;
        mBufferSize = count;
        reset();
    }
    void freeBuffer() { delete[] mBufferp; assignBuffer(nullptr, 0); }
    S32 getBufferSize() const { return mBufferSize; }
    U8* getBuffer() const { return mBufferp; }
    Packet packet() const
    {
        assert(mBufferSize == PACKET_SIZE);
        Packet value;
        std::memcpy(value.id.mData, mBufferp, UUID_BYTES);
        std::memcpy(&value.local, mBufferp + UUID_BYTES, sizeof(value.local));
        value.pcode = mBufferp[UUID_BYTES + sizeof(U32)];
        std::memcpy(&value.crc, mBufferp + PACKET_CRC_OFFSET, sizeof(value.crc));
        std::memcpy(&value.parent, mBufferp + PACKET_PARENT_OFFSET, sizeof(value.parent));
        value.malformed = mBufferp[PACKET_MALFORMED_OFFSET] != 0;
        std::memcpy(value.position.mV, mBufferp + PACKET_POSITION_OFFSET, sizeof(value.position.mV));
        std::memcpy(value.scale.mV, mBufferp + PACKET_SCALE_OFFSET, sizeof(value.scale.mV));
        return value;
    }
    void operator=(const LLDataPackerBinaryBuffer& source)
    {
        assert(mBufferSize == source.mBufferSize);
        std::memcpy(mBufferp, source.mBufferp, mBufferSize);
    }
    void reset() { mCurBufferp = mBufferp; mWriteEnabled = mBufferp != nullptr; }
    void advance(S32 size) { mCurBufferp += size; }
    bool verifyLength(S32 data_size, const char* name);
    bool unpackUUID(LLUUID& value, const char* name);
    bool unpackU32(U32& value, const char* name);
    bool unpackU8(U8& value, const char* name);
    void dumpBufferToLog() {}

    std::array<U8, PACKET_SIZE> storage{};
    U8* mBufferp = nullptr;
    U8* mCurBufferp = nullptr;
    S32 mBufferSize = 0;
    bool mWriteEnabled = false;
};
using LLDataPacker = LLDataPackerBinaryBuffer;

template<class T>
struct LLPointer
{
    LLPointer() = default;
    LLPointer(T* pointer) : owner(pointer) {}
    operator T*() const { return get(); }
    T* get() const { return owner.get(); }
    T* operator->() const { return get(); }
    bool isNull() const { return !owner; }
    bool notNull() const { return !isNull(); }
    std::shared_ptr<T> owner;
};

struct LLViewerRegion;
struct LLViewerObject;
struct DrawableRef
{
    LLViewerObject* object = nullptr;
    LLViewerObject* operator->() const { return object; }
    operator LLViewerObject*() const { return object; }
    bool isNull() const { return !object; }
    bool notNull() const { return object; }
};
struct LLDrawable
{
    bool isDead() const;
    LLViewerRegion* getRegion() const;
    DrawableRef getVObj() const { return {object}; }
    LLViewerObject* object = nullptr;
};
struct OctreeGroup {};
struct LLViewerOctreeEntry
{
    bool hasDrawable() const { return drawable != nullptr; }
    LLDrawable* getDrawable() const { return drawable; }
    LLDrawable* drawable = nullptr;
    const OctreeGroup* group = nullptr;
    LLVector4a mPositionGroup;
    LLVector4a mExtents[2];
    F32 radius = 0.f;
    const LLVector4a* getSpatialExtents() const { return mExtents; }
};
struct LLViewerOctreeEntryData
{
    LLPointer<LLViewerOctreeEntry> mEntry;
    void shift(const LLVector4a&);
    const LLVector4a* getSpatialExtents() const;
};

struct LLGLTFMaterial
{
    int value = 0;
    void applyOverrideLLSD(int input) { value = input; }
    bool operator==(const LLGLTFMaterial&) const = default;
};
struct LLTextureEntry
{
    const LLGLTFMaterial* getGLTFMaterialOverride() const { return material ? &*material : nullptr; }
    std::optional<LLGLTFMaterial> material;
    bool hasBaseMaterial = true;
};
struct LLTEContents { static constexpr S32 MAX_TES = 45; };
struct LLFrameTimer { static F64 getTotalSeconds() { return 1.0; } };

struct LLGLTFOverrideCacheEntry
{
    static constexpr F64 HOLD_SECONDS = 10.0;
    LLUUID mObjectId;
    U32 mLocalId = 0;
    std::map<S32, int> mSides{};
    std::unordered_map<S32, LLPointer<LLGLTFMaterial>> mGLTFMaterial{};
    F64 mHeldUntil = 0.0;
    U64 mHeldFaces = 0;
    bool isFor(const LLUUID& id) const { return mObjectId.isNull() || mObjectId == id; }
    void materialize();
    LLGLTFMaterial* overrideFor(S32 side, S32 region_faces) const;
    static bool sameOverride(const LLGLTFMaterial* held, const LLGLTFMaterial* wanted);
    void hold(S32 side, F64 now);
    bool isHeld(S32 side, F64 now) const;
};

struct LLVOCacheEntry : LLViewerOctreeEntryData
{
    enum State : U32
    {
        INACTIVE = 0, IN_QUEUE = 1, WAITING = 2, ACTIVE = 4,
        IN_VO_TREE = 0x00010000, LOW_BITS = 0x0000ffff, HIGH_BITS = 0xffff0000
    };
    enum class EChildPlace { ROOT, MADE, WITH_PARENT, ORPHAN };
    using vocache_entry_map_t = std::map<U32, LLPointer<LLVOCacheEntry>>;
    using vocache_entry_set_t = std::set<LLVOCacheEntry*>;
    // Give the controlled candidates deterministic admission priority.
    struct AdmissionOrder
    {
        bool operator()(const LLVOCacheEntry* lhs, const LLVOCacheEntry* rhs) const
        {
            return lhs->getLocalID() < rhs->getLocalID();
        }
    };
    using vocache_entry_priority_list_t = std::set<LLVOCacheEntry*, AdmissionOrder>;
    using vocache_gltf_overrides_map_t = std::map<U32, LLGLTFOverrideCacheEntry>;

    LLVOCacheEntry(U32 local, U32 crc, LLDataPackerBinaryBuffer& packer)
        : mLocalID(local), mCRC(crc)
    {
        updateEntry(crc, packer);
    }
    ~LLVOCacheEntry() { mDP.freeBuffer(); }
    U32 getLocalID() const { return mLocalID; }
    U32 getParentID() const { return mParentID; }
    bool isChild() const { return mParentID != 0; }
    U32 getCRC() const { return mCRC; }
    S32 getNumOfChildren() const { return static_cast<S32>(mChildrenList.size()); }
    auto getChildrenBegin() const { return mChildrenList.begin(); }
    auto getChildrenEnd() const { return mChildrenList.end(); }
    void setState(U32 state)
    {
        if (state > LOW_BITS)
        {
            mState |= state & HIGH_BITS;
        }
        else
        {
            mState = (mState & HIGH_BITS) | (state & LOW_BITS);
        }
    }
    void clearState(U32 state) { mState &= ~state; }
    bool hasState(U32 state) const { return (mState & state) != 0; }
    U32 getState() const { return mState & LOW_BITS; }
    bool isState(U32 state) const { return state == getState(); }
    bool isValid() const { return mValid; }
    void setValid(bool value = true) { mValid = value; }
    LLDataPackerBinaryBuffer* getDP() { return &mDP; }
    LLViewerOctreeEntry* getEntry() const { return mEntry.get(); }
    void setOctreeEntry(LLViewerOctreeEntry* entry)
    {
        assert(mEntry.isNull());
        mEntry = entry ? entry : new LLViewerOctreeEntry;
    }
    void removeOctreeEntry() { mEntry = nullptr; }
    const OctreeGroup* getGroup() const { return mEntry.isNull() ? nullptr : mEntry->group; }
    const LLVector4a& getPositionGroup() const { return mEntry->mPositionGroup; }
    F32 getBinRadius() const { return mEntry->radius; }
    void setPositionGroup(const LLVector4a& value) { mEntry->mPositionGroup = value; }
    void setSpatialExtents(const LLVector4a& minimum, const LLVector4a& maximum)
    {
        mEntry->mExtents[0] = minimum; mEntry->mExtents[1] = maximum;
    }
    void setBinRadius(F32 value) { mEntry->radius = value; }
    void setBoundingInfo(const LLVector3&, const LLVector3&);
    void updateParentBoundingInfo();
    void updateParentBoundingInfo(const LLVOCacheEntry*);
    void saveBoundingSphere();
    void resetVisible() {}
    void setVisible() {}
    void recordHit() { ++mHitCount; }
    S32 getHitCount() const { return mHitCount; }
    U32 getUpdateFlags() const { return flags; }
    void setUpdateFlags(U32 value) { flags = value; }

    bool isObject(const LLUUID& id) const;
    LLUUID getObjectID() const;
    static bool dropOverridesOfAnother(U32 local_id, const LLUUID& id, vocache_gltf_overrides_map_t& overrides);
    void updateEntry(U32 crc, LLDataPackerBinaryBuffer& packer);
    void setParentID(U32 id);
    void removeAllChildren();
    void addChild(LLVOCacheEntry* entry);
#if RECOVERY_HAS_UUID_HANDOFF
    bool removeChild(LLVOCacheEntry* entry);
#else
    void removeChild(LLVOCacheEntry* entry);
#endif
    LLVOCacheEntry* getChild();
    void refuseUpdate();
    // @REFUSAL_QUERIES@
    EChildPlace takeParent(U32 parent_id, const LLVOCacheEntry* parent, bool parent_made);
    LLVOCacheEntry* leaveParent(const vocache_entry_map_t& entries);
    static bool killLocalID(U32, vocache_entry_map_t&, vocache_gltf_overrides_map_t&,
                            const std::function<void(LLVOCacheEntry*)>&);
    static void releaseAll(vocache_entry_map_t&, std::initializer_list<vocache_entry_set_t*>,
                            const std::function<void(LLVOCacheEntry*)>&, std::vector<LLPointer<LLVOCacheEntry>>&);

    U32 mLocalID, mCRC, mParentID = 0, mState = INACTIVE, flags = 0;
    U8 mRefusals = 0;
    bool mNeedsReplacement = false;
    S32 mCRCChangeCount = 0, mHitCount = 0;
    U8* mBuffer = nullptr;
    LLDataPackerBinaryBuffer mDP;
    LLVector4a mBSphereCenter;
    F32 mBSphereRadius = -1.f;
    vocache_entry_set_t mChildrenList;
    bool mValid = true;
};

struct ALCompressedVolume
{
    enum class ECut { NONE, VOLUME_PARAMS, TEXTURE_ENTRY, TEXTURE_ANIM };
};
enum EObjectUpdateType { OUT_FULL_CACHED, OUT_FULL_COMPRESSED, OUT_FULL, OUT_TERSE_IMPROVED };
enum
{
    _PREHASH_ObjectData,
    _PREHASH_RegionData,
    _PREHASH_RegionHandle,
    _PREHASH_Data,
    _PREHASH_UpdateFlags,
    _PREHASH_ID,
    _PREHASH_FullID,
    _PREHASH_PCode,
    _PREHASH_ParentID
};
constexpr S32 MAX_BUFFER_SIZE = 1024;
constexpr U32 FLAGS_TEMPORARY_ON_REZ = 1U << 29;

struct MessageBlock
{
    Packet packet;
    S32 size = PACKET_SIZE;
    U32 flags = 0;
};
struct LLHost
{
    U32 getAddress() const { return 1; }
    U32 getPort() const { return 2; }
};
std::ostream& operator<<(std::ostream& out, const LLHost& host) { return out << host.getAddress(); }

struct LLMessageSystem
{
    S32 getNumberOfBlocksFast(int) const { return static_cast<S32>(blocks.size()); }
    void getU64Fast(int, int, U64& handle) const { handle = 1; }
    S32 getSizeFast(int, S32 index, int) const { return blocks.at(index).size; }
    void getBinaryDataFast(int, int, U8* destination, S32, S32 index, S32 capacity) const
    {
        const auto& block = blocks.at(index);
        const auto bytes = encodePacket(block.packet);
        assert(block.size >= 0 && block.size <= PACKET_SIZE && block.size <= capacity);
        std::memcpy(destination, bytes.data(), block.size);
    }
    void getU32Fast(int, int field, U32& value, S32 index) const
    {
        assert(field == _PREHASH_UpdateFlags);
        value = blocks.at(index).flags;
    }
    void getUUIDFast(int, int, LLUUID&, S32) const { assert(false); }
    void getU8Fast(int, int, U8&, S32) const { assert(false); }
    LLHost getSender() const { return {}; }
    U32 getSenderIP() const { return 1; }
    U32 getSenderPort() const { return 2; }
    std::vector<MessageBlock> blocks;
};
struct LLWorld
{
    static LLWorld* getInstance() { static LLWorld world; return &world; }
    LLViewerRegion* getRegionFromHandle(U64 handle) const { return handle == 1 ? region : nullptr; }
    LLViewerRegion* region = nullptr;
};
S32 gTerseObjectUpdates = 0, gFullObjectUpdates = 0;
LLMessageSystem messageSystem;
LLMessageSystem* gMessageSystem = &messageSystem;
const int gAgent = 0;

struct LLToolPie { static LLToolPie* getInstance() { return nullptr; } };
struct LLToolMgr
{
    static LLToolMgr* getInstance() { static LLToolMgr manager; return &manager; }
    LLToolPie* getCurrentTool() const { return nullptr; }
};
struct LLSelectMgr
{
    static LLSelectMgr* getInstance() { static LLSelectMgr manager; return &manager; }
    void selectObjectAndFamily(LLViewerObject*) {}
};
void dialog_refresh_all() {}
struct LLViewerWindow
{
    LLViewerWindow* getWindow() { return this; }
    void decBusyCount() {}
    void setCursor(int) {}
};
LLViewerWindow viewerWindow;
LLViewerWindow* gViewerWindow = &viewerWindow;
constexpr int UI_CURSOR_ARROW = 0;
struct LLViewerObject
{
    LLViewerObject(LLUUID id, LLViewerRegion* region) : mID(id), mRegionp(region) {}
    static LLViewerObject* createObject(const LLUUID& id, LLPCode, LLViewerRegion* region)
    {
        return new LLViewerObject(id, region);
    }
    static void unpackUUID(LLDataPackerBinaryBuffer* packer, LLUUID& id, const char*) { id = packer->packet().id; }
    static void unpackU32(LLDataPackerBinaryBuffer* packer, U32& value, const std::string& label)
    {
        value = label == "LocalID" ? packer->packet().local : packer->packet().crc;
    }
    static U32 unpackParentID(LLDataPackerBinaryBuffer* packer, U32& parent)
    {
        return parent = packer->packet().parent;
    }
    static U32 extractSpatialExtents(LLDataPackerBinaryBuffer* packer, LLVector3& position,
                                    LLVector3& scale, LLQuaternion&)
    {
        const auto packet = packer->packet();
        position = packet.position;
        scale = packet.scale;
        return packet.parent;
    }
    bool reject(LLDataPacker* dp, ALCompressedVolume::ECut cut, EObjectUpdateType update_type);
    bool isDead() const { return dead; }
    bool isLocalOnly() const { return false; }
    U8 getNumTEs() const { return faces.size(); }
    U8 getRegionFaceCount() const { return 1; }
    const LLTextureEntry* getTE(U8 face) const { return &faces.at(face); }
    bool setTEGLTFMaterialOverride(U8 face, LLGLTFMaterial* value)
    {
        auto& te = faces.at(face);
        if (!te.hasBaseMaterial)
        {
            return false;
        }
        te.material = value ? std::optional(*value) : std::nullopt;
        return true;
    }
    std::array<LLTextureEntry, 2> faces{};
    LLViewerRegion* getRegion() const { return mRegionp; }
    void setRegion(LLViewerRegion* region) { mRegionp = region; }
    void updateRegion(LLViewerRegion* region) { mRegionp = region; }
    void loadFlags(U32 flags) { lastFlags = flags; }
    void setLastUpdateType(EObjectUpdateType) {}
    void setPixelAreaAndAngle(int) {}
    void processUpdateMessage(LLMessageSystem*, void**, U32, EObjectUpdateType update_type, LLDataPacker* data)
    {
        if (data && (data->getBufferSize() != PACKET_SIZE || data->packet().malformed))
        {
            reject(data, ALCompressedVolume::ECut::TEXTURE_ENTRY, update_type);
        }
    }
    void setLastUpdateCached(bool) {}
    U32 getLocalID() const { return mLocalID; }
    const LLUUID& getID() const { return mID; }
    const LLVector3& getPositionRegion() const { return positionRegion; }

    bool dead = false, mCreateSelected = false;
    U32 mLocalID = 0, lastFlags = 0;
    LLUUID mID;
    LLVector3 positionRegion;
    LLViewerRegion* mRegionp;
    LLDrawable drawable{this};
};
bool LLDrawable::isDead() const { return object->isDead(); }
LLViewerRegion* LLDrawable::getRegion() const { return object->getRegion(); }

struct LLTimer { F32 getElapsedTimeF32() const { return 0.f; } };
struct CachePartition
{
    bool addEntry(LLViewerOctreeEntry* entry)
    {
        assert(!entry->group);
        entry->group = &group;
        ++insertions;
        return true;
    }
    void removeEntry(LLViewerOctreeEntry* entry)
    {
        assert(entry->group == &group);
        entry->group = nullptr;
        ++removals;
    }
    void setCullHistory(bool created) { lastPassCreatedObject = created; }
    OctreeGroup group;
    int insertions = 0;
    int removals = 0;
    bool lastPassCreatedObject = false;
};
struct LLViewerRegion
{
    enum eCacheUpdateResult { CACHE_UPDATE_DUPE, CACHE_UPDATE_CHANGED, CACHE_UPDATE_ADDED };
    enum eCacheMissType : U8 { CACHE_MISS_TYPE_NONE, CACHE_MISS_TYPE_TOTAL, CACHE_MISS_TYPE_CRC };
    struct Impl
    {
        LLVOCacheEntry::vocache_entry_map_t mCacheMap;
        LLVOCacheEntry::vocache_entry_set_t mVisibleEntries, mWaitingSet, mActiveSet;
        LLVOCacheEntry::vocache_entry_priority_list_t mWaitingList;
        CachePartition partition;
        CachePartition* mVOCachePartition = &partition;
        LLVOCacheEntry::vocache_gltf_overrides_map_t mGLTFOverridesLLSD;
        std::set<U32> mNonCacheableCreatedList;
    } impl;
#if RECOVERY_HAS_UUID_HANDOFF
    using orphan_list_t = std::map<U32, std::set<U32>>;
#else
    using orphan_list_t = std::map<U32, std::vector<U32>>;
#endif
    Impl* mImpl = &impl;
    bool mDead = false, mCacheDirty = false, mGLTFOverridesDirty = false;
    bool removeAllRequested = false;
    S32 mObjectsBuiltFromCache = 0, mRegionCacheHitCount = 0;
    std::vector<U32> misses;
    orphan_list_t mOrphanMap;
    LLVOCacheEntry* mLastVisitedEntry = nullptr;
    inline static std::vector<LLPointer<LLVOCacheEntry>> sRegionCacheCleanup;
    inline static bool sVOCacheCullingEnabled = true;
    inline static S32 sNewObjectCreationThrottle = 10;

    LLHost getHost() const { return {}; }
    U32 getHandle() const { return 1; }
    const char* getName() const { return "fixture"; }
    LLUUID getRegionID() const { return uuid(1); }
    bool cacheRemovalRequested() const { return removeAllRequested; }
    LLViewerObject* addNewObject(LLVOCacheEntry* entry);
    LLViewerObject* updateCacheEntry(U32 local_id, LLViewerObject* object, const LLUUID& id);
    eCacheUpdateResult cacheFullUpdate(LLDataPackerBinaryBuffer& packer, U32 flags);
    LLVOCacheEntry* getCacheEntry(U32 local_id, bool valid = true);
    bool probeCache(U32 local_id, U32 crc, U32 flags, U8& cache_miss_type);
    void refuseCachedUpdate(LLVOCacheEntry* entry);
    void detachCachedChild(LLVOCacheEntry* entry);
    enum class CacheDisposition { Retain, Discard };
    void killOrphanCacheChildren(U32 parent_id);
    void invalidateOrphanCacheChildren(U32 parent_id, CacheDisposition disposition);
    void invalidateCacheEntry(LLVOCacheEntry* entry, CacheDisposition disposition);
    void deactivateCacheEntry(LLVOCacheEntry* entry);
    LLVOCacheEntry* getCacheEntryForLinkset(U32 local_id);
    void dropGLTFOverridesOfAnother(U32 local_id, const LLUUID& object_id);
    void cacheFullUpdateGLTFOverride(LLGLTFOverrideCacheEntry override_data);
    void holdGLTFOverride(U32 local_id, const LLUUID& object_id, S32 side);
#if RECOVERY_HAS_UNIFIED_CACHE
    void applyCacheMiscExtras(LLViewerObject* obj, S32 face = -1);
#else
    void applyCacheMiscExtras(LLViewerObject* obj);
#endif
    void releaseCacheEntry(LLVOCacheEntry* entry);
    const LLViewerObject* findLiveCacheObject(U32 local_id) const;
    void retireCacheIdentity(U32 local_id, const LLUUID& id);
    void attachCachedChild(LLVOCacheEntry* child, LLVOCacheEntry* parent);
#if RECOVERY_HAS_UUID_HANDOFF
    void killCacheEntry(LLVOCacheEntry* entry, const LLUUID& replacement_id = LLUUID::null);
    LLVOCacheEntry* getCacheEntryForOctree(U32 local_id, const LLUUID& id);
#else
    void killCacheEntry(LLVOCacheEntry* entry, bool for_rendering = false);
    LLVOCacheEntry* getCacheEntryForOctree(U32 local_id);
#endif

    LLVOCacheEntry* drawableEntry(U32 local_id, const LLUUID& id)
    {
#if RECOVERY_HAS_UUID_HANDOFF
        return getCacheEntryForOctree(local_id, id);
#else
        return getCacheEntryForOctree(local_id);
#endif
    }
    void killCacheEntry(U32 local_id);
    void findOrphans(U32 parent_id);
    void findOrphans(U32 parent_id, const LLUUID& id);
    void clearVOCacheFromMemory();
    void addVisibleChildCacheEntry(LLVOCacheEntry* parent, LLVOCacheEntry* child);
    void createVisibleObjects(F32 max_time);
    void decodeBoundingInfo(LLVOCacheEntry* entry);
    void removeFromVOCacheTree(LLVOCacheEntry* entry);
    void addToVOCacheTree(LLVOCacheEntry* entry);
    void addCacheMiss(U32 id, eCacheMissType) { misses.push_back(id); }
    void addCacheMissFull(U32 id) { addCacheMiss(id, CACHE_MISS_TYPE_TOTAL); }
    void addActiveCacheEntry(LLVOCacheEntry* entry);
    void removeActiveCacheEntry(LLVOCacheEntry* entry, LLDrawable* drawable);
    void addToCreatedList(U32 local) { mImpl->mNonCacheableCreatedList.insert(local); }
    void removeFromCreatedList(U32 local) { mImpl->mNonCacheableCreatedList.erase(local); }
    bool isNonCacheableObjectCreated(U32 local) const { return mImpl->mNonCacheableCreatedList.contains(local); }
};
struct LLVOCache
{
    static bool instanceExists() { return true; }
    static LLVOCache* getInstance() { static LLVOCache cache; return &cache; }
    void requestRemoval(U32) { ++regionFlushes; }
    int regionFlushes = 0;
};
struct LLAppViewer
{
    static LLAppViewer* instance() { static LLAppViewer viewer; return &viewer; }
    bool isQuitting() const { return true; }
};
struct LLViewerStatsRecorder
{
    static LLViewerStatsRecorder& instance() { static LLViewerStatsRecorder recorder; return recorder; }
    void objectUpdateFailure() { ++failureCount; }
    void objectUpdateEvent(EObjectUpdateType) {}
    int failureCount = 0;
};
struct LLVOAvatar { static void setCullNeedsUpdate() {} };
struct ALObjectUpdate { static bool makesObject(LLPCode pcode); };
struct ALDerenderList
{
    static ALDerenderList& instance() { static ALDerenderList list; return list; }
    bool processObjectUpdate(U32, const LLUUID&, const LLVOCacheEntry*) { return false; }
    bool processObjectUpdate(U32, const LLUUID&, U32, U32) { return false; }
    bool processObjectUpdate(U32, const LLUUID&, U32, U8*) { return false; }
};
struct LLStatViewer { static constexpr int OBJECT_CACHE_HIT_RATE = 0; };
namespace LLUnits
{
struct Ratio { static double fromValue(double value) { return value; } };
}
void record(int, double) {}
bool gNonInteractive = false;
struct LLViewerObjectList
{
    void processObjectUpdate(LLMessageSystem* message, void** user_data, EObjectUpdateType update_type, bool compressed);
    LLViewerObject* createObject(LLPCode pcode, LLViewerRegion* region, const LLUUID& id, U32 local,
                                 const LLHost& sender);
    LLViewerObject* processObjectUpdateFromCache(LLVOCacheEntry* entry, LLViewerRegion* region);
    LLViewerObject* createObjectFromCache(LLPCode pcode, LLViewerRegion* region, const LLUUID& id, U32 local);
    void processUpdateCore(LLViewerObject* object, void**, U32, EObjectUpdateType, LLDataPacker* data, bool, bool = false);
    LLViewerObject* findObject(const LLUUID& id)
    {
        const auto found = mUUIDObjectMap.find(id);
        return found == mUUIDObjectMap.end() ? nullptr : found->second;
    }
    void setUUIDAndLocal(const LLUUID&, U32 local, U32, U32, LLViewerObject* object) { locals[local] = object; }
    void removeFromLocalIDTable(LLViewerObject* object) { locals.erase(object->getLocalID()); }
    bool claimLocalID(const LLUUID&, U32, U32, U32) { return true; }
    void getUUIDFromLocal(LLUUID& id, U32 local, U32, U32) const
    {
        const auto found = locals.find(local);
        id = found == locals.end() ? LLUUID{} : found->second->getID();
    }
    void killObject(LLViewerObject* object)
    {
        object->dead = true;
        mUUIDObjectMap.erase(object->getID());
        removeFromLocalIDTable(object);
    }
    void reset()
    {
        locals.clear();
        mUUIDObjectMap.clear();
        for (auto* object : mObjects)
        {
            delete object;
        }
        mObjects.clear();
    }
    void findOrphans(LLViewerObject* object, U32, U32)
    {
#if RECOVERY_HAS_UUID_HANDOFF
        object->getRegion()->findOrphans(object->getLocalID(), object->getID());
#else
        object->getRegion()->findOrphans(object->getLocalID());
#endif
    }
    void mPresenceSignal(const LLUUID&, bool) {}
    void updateActive(LLViewerObject*) {}

    S32 mNumNewObjects = 0, mNumUnknownUpdates = 0;
    std::map<LLUUID, LLViewerObject*> mUUIDObjectMap;
    std::map<U32, LLViewerObject*> locals;
    std::vector<LLViewerObject*> mObjects;
};
LLViewerObjectList gObjectList;

bool LLViewerObject::reject(LLDataPacker* dp, ALCompressedVolume::ECut cut, EObjectUpdateType update_type)
{
    bool retval = true;
    // @VOLUME_REFUSAL@
    return false;
}

struct Pipeline
{
    void addObject(LLViewerObject* object)
    {
        auto* region = object->getRegion();
        if (auto* entry = region->drawableEntry(object->getLocalID(), object->getID()))
        {
            entry->getEntry()->drawable = &object->drawable;
            region->addActiveCacheEntry(entry);
            region->addVisibleChildCacheEntry(entry, nullptr);
        }
    }
};
Pipeline gPipeline;

// @PRODUCTION_BODIES@

int checks = 0;
int failures = 0;
void check(bool condition, const char* message)
{
    ++checks;
    if (!condition)
    {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

struct Fixture
{
    ~Fixture()
    {
        region.clearVOCacheFromMemory();
        gObjectList.reset();
        check(region.impl.mCacheMap.empty() && region.impl.mWaitingSet.empty() &&
              region.impl.mVisibleEntries.empty() && region.impl.mWaitingList.empty() &&
              region.impl.mActiveSet.empty() && region.mOrphanMap.empty(),
              "teardown removes cached owners and queue pointers");
    }
    LLViewerRegion::eCacheUpdateResult full(Packet input)
    {
        LLDataPackerBinaryBuffer packed(input);
        return region.cacheFullUpdate(packed, 0);
    }
    LLVOCacheEntry* entry(U32 local)
    {
        auto* found = region.getCacheEntry(local, false);
        assert(found);
        return found;
    }
    LLViewerObject* reconstruct(U32 local) { return region.addNewObject(entry(local)); }
    bool probe(U32 local, U32 crc)
    {
        U8 miss = LLViewerRegion::CACHE_MISS_TYPE_NONE;
        return region.probeCache(local, crc, 0, miss);
    }
    void dispatch(std::initializer_list<MessageBlock> blocks)
    {
        LLWorld::getInstance()->region = &region;
        messageSystem.blocks = blocks;
        gObjectList.processObjectUpdate(&messageSystem, nullptr, OUT_FULL_COMPRESSED, true);
        messageSystem.blocks.clear();
        LLWorld::getInstance()->region = nullptr;
    }
    LLViewerRegion region;
};

void temporary_replacement_requires_valid_packed_identity()
{
    for (const auto& replacement : {
             MessageBlock{Packet{uuid(30), 1, 31}, UUID_BYTES, FLAGS_TEMPORARY_ON_REZ},
             MessageBlock{Packet{LLUUID::null, 1, 31}, PACKET_SIZE, FLAGS_TEMPORARY_ON_REZ},
             MessageBlock{Packet{uuid(30), 0, 31}, PACKET_SIZE, FLAGS_TEMPORARY_ON_REZ},
             MessageBlock{Packet{uuid(30), 1, 31, 0, 254}, PACKET_SIZE, FLAGS_TEMPORARY_ON_REZ},
             MessageBlock{Packet{uuid(30), 1, 31}, PACKET_SIZE, FLAGS_TEMPORARY_ON_REZ}})
    {
        Fixture f;
        f.full(Packet{uuid(20), 2, 23, 1});
        auto& overrides = f.region.impl.mGLTFOverridesLLSD;
        overrides[1] = {uuid(10)};
        overrides[2] = {uuid(20)};
        const auto failures_before = LLViewerStatsRecorder::instance().failureCount;
        f.dispatch({MessageBlock{Packet{uuid(10), 1, 17}}, replacement});

        const auto* cached_parent = f.entry(1);
        const auto* cached_child = f.entry(2);
        const bool valid = replacement.size == PACKET_SIZE && replacement.packet.id.notNull() &&
                           replacement.packet.local != 0 && replacement.packet.pcode == LL_PCODE_VOLUME;
        if (valid)
        {
            const auto* object = gObjectList.findObject(replacement.packet.id);
            check(object && object->getLocalID() == 1 && !cached_parent->isValid() && !cached_child->isValid() &&
                  overrides.empty(), "valid temporary replacement retires the previous cache identity and its children");
        }
        else
        {
            check(cached_parent->isValid() && cached_parent->isObject(uuid(10)) &&
                  cached_child->isValid() && cached_child->getParentID() == 1 &&
                  overrides.contains(1) && overrides.contains(2) && gObjectList.mObjects.empty(),
                  "invalid temporary identity leaves the preceding cached parent, child and overrides intact");
            check(LLViewerStatsRecorder::instance().failureCount == failures_before + 1,
                  "invalid temporary identity is rejected at dispatch");
        }
    }
}

void replacement_preserves_region()
{
    Fixture f;
    Packet bad{uuid(10), 1, 17, 0, LL_PCODE_VOLUME, true};
    f.full(bad);
    f.full(Packet{uuid(20), 2, 23, 1});
    f.full(Packet{uuid(30), 3, 29});
    f.region.impl.mWaitingList.insert(f.entry(1));
    const auto flushes = LLVOCache::getInstance()->regionFlushes;
    check(!f.reconstruct(1), "a cached update that kills its object reports failure");
    check(!f.entry(1)->isValid() && f.entry(1)->isState(LLVOCacheEntry::INACTIVE),
          "a refused entry leaves WAITING and becomes invalid");
    check(!f.region.impl.mWaitingSet.contains(f.entry(1)), "refusal leaves no cached WAITING ownership");
    check(f.region.misses == std::vector<U32>{1}, "only the refused ID is requested");
    check(LLVOCache::getInstance()->regionFlushes == flushes, "a truncated texture entry never flushes the region");
    check(f.entry(3)->isValid() && f.entry(3)->getCRC() == 29, "the unrelated cache entry survives");

    bad.malformed = false;
    f.full(bad);
    check(!f.entry(1)->getDP()->packet().malformed, "same-CRC full data replaces the previously refused bytes");
    auto* parent = f.reconstruct(1);
    check(parent && !parent->isDead(), "the replacement parent is reconstructed");
    check(parent && gObjectList.locals[1] == parent, "cached parent is registered in live local-ID lookup");
    check(f.entry(2)->isState(LLVOCacheEntry::IN_QUEUE), "the refused parent's child is queued after parent recovery");
}

void repeated_refusal_stops_and_changed_crc_recovers()
{
    Fixture f;
    Packet bad{uuid(10), 1, 19, 0, LL_PCODE_VOLUME, true};
    f.full(bad);
    f.reconstruct(1);
    f.full(bad);
    f.reconstruct(1);
    const auto attempts = f.region.misses.size();
    check(attempts == 1, "the second refusal does not generate another full request");
    for (int repeat = 0; repeat != 3; ++repeat)
    {
        f.probe(1, 19);
        f.full(bad);
        check(!f.entry(1)->isValid(), "identical bad full data stays excluded after the bounded attempt");
    }
    check(f.region.misses.size() == attempts, "identical bad data does not keep requesting the same CRC");
    // The complement catches an implementation that mutates the refused CRC as a sentinel.
    bad.crc = ~bad.crc;
    check(!f.probe(1, bad.crc), "a changed CRC is requested");
    bad.malformed = false;
    f.full(bad);
    auto* recovered = f.reconstruct(1);
    check(recovered && !recovered->isDead(), "changed bytes admit the object afresh");
}

void kill_and_reparent_do_not_inherit()
{
    Fixture f;
    Packet bad{uuid(10), 1, 17, 0, LL_PCODE_VOLUME, true};
    f.full(bad);
    f.full(Packet{uuid(20), 2, 23, 1});
    f.full(Packet{uuid(30), 3, 29, 1});
    f.full(Packet{uuid(40), 4, 31});
    f.full(Packet{uuid(60), 5, 41, 1});
    f.reconstruct(1);

    f.full(Packet{uuid(20), 2, 37, 4});
    f.region.killCacheEntry(3);
    check(f.entry(2)->getParentID() == 4 && !f.entry(3)->isValid() &&
          !f.region.impl.mVisibleEntries.contains(f.entry(3)),
          "a reparented child moves on and a killed child leaves the refused parent's admission queue");
    f.region.impl.mGLTFOverridesLLSD[1] = {uuid(50)};
    f.full(Packet{uuid(50), 1, 17});
    auto* replacement = f.reconstruct(1);
    check(replacement && replacement->getID() == uuid(50) && !replacement->isDead(),
          "a new UUID at the refused local ID is reconstructed even at the same CRC");
    check(f.entry(2)->getParentID() == 4 && f.entry(2)->isState(LLVOCacheEntry::INACTIVE),
          "the former child waits only for the new parent");
    U8 miss = 0;
    check(!f.region.probeCache(3, 29, 0, miss) && !f.entry(3)->isValid(),
          "a killed child's old CRC cannot revive it after unrelated parent local-ID reuse");
    check(!f.entry(5)->isValid(), "the new UUID does not inherit waiting children from the refused entry");
    const auto& overrides = f.region.impl.mGLTFOverridesLLSD;
    const auto preserved = overrides.find(1);
    check(preserved != overrides.end() && preserved->second.mObjectId == uuid(50),
          "retiring the old slot preserves the incoming UUID's already identified override");
    check(!f.probe(5, 41) && !f.entry(5)->isValid(),
          "a late same-CRC probe cannot revive the discarded child's old bytes");
    f.full(Packet{uuid(60), 5, 41, 1});
    check(f.entry(5)->isValid() && f.entry(5)->isState(LLVOCacheEntry::IN_QUEUE),
          "fresh full bytes at that CRC can explicitly attach the child to the replacement parent");
    f.reconstruct(4);
    check(f.entry(2)->isState(LLVOCacheEntry::IN_QUEUE), "the child is queued when its actual parent is active");
}

void ordinary_full_update_hands_over_children()
{
    Fixture f;
    Packet bad{uuid(10), 1, 17, 0, LL_PCODE_VOLUME, true};
    f.full(bad);
    f.full(Packet{uuid(20), 2, 23, 1});
    f.reconstruct(1);
    check(f.region.updateCacheEntry(1, nullptr, bad.id) == nullptr,
          "an ordinary full update skips the refused packed bytes");
    auto* parent = gObjectList.createObjectFromCache(LL_PCODE_VOLUME, &f.region, bad.id, bad.local);
    assert(parent);
    bad.malformed = false;
    LLDataPackerBinaryBuffer packed(bad);
    gObjectList.processUpdateCore(parent, nullptr, 0, OUT_FULL, &packed, true, false);
    check(f.entry(2)->isState(LLVOCacheEntry::IN_QUEUE),
          "an ordinary full update of the same identity recovers its cached child");
    f.full(Packet{uuid(30), 3, 29, 1});
    check(f.entry(3)->isState(LLVOCacheEntry::IN_QUEUE),
          "a child arriving later can find the live parent behind a refused cache entry");
}

void valid_cache_handoff_preserves_children()
{
    Fixture f;
    Packet parentData{uuid(10), 1, 17};
    f.full(parentData);
    f.full(Packet{uuid(20), 2, 23, 1});
    check(!f.region.drawableEntry(1, uuid(30)), "a reused local ID cannot lend the prior UUID's octree entry");
    auto* parent = gObjectList.createObjectFromCache(LL_PCODE_VOLUME, &f.region, parentData.id, parentData.local);
    assert(parent);
    check(f.region.updateCacheEntry(1, parent, parentData.id) == parent,
          "the ordinary update retains the current live parent");
    LLDataPackerBinaryBuffer packed(parentData);
    gObjectList.processUpdateCore(parent, nullptr, 0, OUT_FULL, &packed, true, false);
    check(f.entry(2)->isValid() && f.entry(2)->isState(LLVOCacheEntry::IN_QUEUE),
          "releasing a valid cache entry for the same network object preserves and queues its child");
}

void network_child_takeover_discards_old_parent_bytes()
{
    Fixture f;
    f.full(Packet{uuid(10), 1, 17});
    Packet childData{uuid(20), 2, 23, 1};
    f.full(childData);
    auto* child = gObjectList.createObjectFromCache(LL_PCODE_VOLUME, &f.region, childData.id, childData.local);
    assert(child);
    check(f.region.updateCacheEntry(2, child, childData.id) == child && !f.entry(2)->isValid(),
          "an ordinary child update supersedes its packed cache entry");
    childData.parent = 0;
    LLDataPackerBinaryBuffer packed(childData);
    gObjectList.processUpdateCore(child, nullptr, 0, OUT_FULL, &packed, true, false);

    f.full(Packet{uuid(30), 1, 17});
    const auto requests = f.region.misses.size();
    check(!f.probe(2, childData.crc) && !f.entry(2)->isValid() &&
          f.region.misses.size() == requests + 1 && f.region.misses.back() == 2,
          "the old CRC cannot revive the superseded child bytes after parent identity reuse");
}

void overrides_survive_interest_exit_and_same_object_updates()
{
    Fixture f;
    const Packet parent{uuid(10), 1, 17};
    const Packet child{uuid(20), 2, 23, 1};
    f.full(parent);
    f.full(child);
    auto& overrides = f.region.impl.mGLTFOverridesLLSD;
    overrides[1] = {parent.id};
    overrides[2] = {child.id};
    f.region.killCacheEntry(1);
    check(!f.entry(1)->isValid() && !f.entry(2)->isValid() && !f.entry(1)->needsReplacement() &&
          !f.entry(2)->needsReplacement() && overrides.contains(1) && overrides.contains(2),
          "interest exit deactivates the linkset while retaining its bytes and UUID-bound overrides");

    U8 miss = 0;
    const bool child_hit = f.region.probeCache(2, child.crc, 0, miss);
    check(child_hit && f.entry(2)->getState() == LLVOCacheEntry::INACTIVE,
          "a child confirmed first stays dormant until its retained parent becomes active");
    const bool parent_hit = f.region.probeCache(1, parent.crc, 0, miss);
    LLViewerObject* object = parent_hit ? f.reconstruct(1) : nullptr;
    check(object && f.entry(2)->getState() == LLVOCacheEntry::IN_QUEUE,
          "same-CRC interest re-entry admits the matching linkset");
    if (object)
    {
        f.region.updateCacheEntry(1, object, LLUUID::null);
    }
    check(object && overrides.contains(1) && overrides.contains(2),
          "a terse takeover keeps overrides for the same live identity");

    f.dispatch({MessageBlock{Packet{uuid(30), 1, parent.crc}, PACKET_SIZE, FLAGS_TEMPORARY_ON_REZ}});
    check(!overrides.contains(1) && !overrides.contains(2) && f.entry(2)->needsReplacement(),
          "a different UUID retires the dormant descendants and their overrides even at the old CRC");
}

void an_uncached_parent_kill_retires_its_waiting_children()
{
    Fixture f;
    const Packet parent{uuid(10), 1, 17};
    const Packet child{uuid(20), 2, 23, 1};
    f.dispatch({MessageBlock{parent, PACKET_SIZE, FLAGS_TEMPORARY_ON_REZ}});
    f.full(child);
    auto& overrides = f.region.impl.mGLTFOverridesLLSD;
    overrides[2] = {child.id};
    assert(!f.region.getCacheEntry(1, false));

    gObjectList.killObject(gObjectList.findObject(parent.id));
    f.region.killCacheEntry(1);
    f.dispatch({MessageBlock{Packet{uuid(30), 1, 31}, PACKET_SIZE, FLAGS_TEMPORARY_ON_REZ}});
    U8 miss = 0;
    check(!f.region.probeCache(2, child.crc, 0, miss) && !f.entry(2)->isValid() && !overrides.contains(2),
          "a kill with no retained parent UUID prevents stale children and overrides from following a reused slot");
}

void deferred_override_snapshot_reconciles_by_uuid()
{
    Fixture f;
    f.full(Packet{uuid(10), 1, 17});
    LLViewerObject* object = f.reconstruct(1);
    assert(object);

    LLGLTFOverrideCacheEntry snapshot{uuid(10), 1};
    snapshot.mSides[0] = 4;
    f.region.cacheFullUpdateGLTFOverride(snapshot);
    object->faces[0].hasBaseMaterial = false;
    f.region.applyCacheMiscExtras(object);
    check(!object->faces[0].material, "an override waits while its base material is unavailable");
    object->faces[0].hasBaseMaterial = true;
#if RECOVERY_HAS_UNIFIED_CACHE
    f.region.applyCacheMiscExtras(object, 0);
#else
    f.region.applyCacheMiscExtras(object);
#endif
    check(object->faces[0].material == LLGLTFMaterial{4},
          "the saved override reconciles when the base material arrives");

#if RECOVERY_HAS_UNIFIED_CACHE
    f.region.holdGLTFOverride(1, uuid(10), 0);
    object->faces[0].material = LLGLTFMaterial{7};
    f.region.applyCacheMiscExtras(object, 0);
    check(object->faces[0].material == LLGLTFMaterial{7}, "the edited face holds its value until the region answers");
    f.region.cacheFullUpdateGLTFOverride(snapshot);
    f.region.applyCacheMiscExtras(object, 0);
    check(object->faces[0].material == LLGLTFMaterial{4}, "the region answer releases the local edit hold");
#endif

    snapshot.mObjectId = uuid(30);
    snapshot.mSides[0] = 8;
    f.region.cacheFullUpdateGLTFOverride(snapshot);
    f.region.applyCacheMiscExtras(object);
    check(object->faces[0].material == LLGLTFMaterial{4},
          "a snapshot for a different UUID does not mutate the live face at that local ID");

    snapshot.mObjectId = uuid(10);
    snapshot.mSides.clear();
    f.region.cacheFullUpdateGLTFOverride(snapshot);
    f.region.applyCacheMiscExtras(object);
    check(!object->faces[0].material, "an empty authoritative snapshot clears older overrides");
}

void orphan_membership_follows_reparent_and_kill()
{
    Fixture f;
    f.full(Packet{uuid(20), 2, 23, 1});
    f.full(Packet{uuid(20), 2, 29, 3});
    const auto& waiting = f.region.mOrphanMap[3];
    check(!f.region.mOrphanMap.contains(1) && waiting.size() == 1 && *waiting.begin() == 2,
          "an orphan waits under its new parent only");
    f.region.killCacheEntry(2);
    check(!f.entry(2)->isValid() && !f.region.impl.mVisibleEntries.contains(f.entry(2)),
          "a killed orphan cannot be admitted by its absent parent");
    f.full(Packet{uuid(40), 2, 29, 4});
    f.full(Packet{uuid(30), 3, 19});
    f.reconstruct(3);
    check(f.entry(2)->getParentID() == 4 && f.entry(2)->isState(LLVOCacheEntry::INACTIVE),
          "local-ID reuse does not make an unrelated prior parent activate the replacement");
}

void pending_child_is_withdrawn_on_parent_refusal()
{
    Fixture f;
    Packet parentData{uuid(10), 1, 17};
    f.full(parentData);
    f.full(Packet{uuid(20), 2, 23, 1});
    f.reconstruct(1);
    auto* child = f.entry(2);
    f.region.impl.mWaitingList.insert(child);
    parentData.crc = 21;
    parentData.malformed = true;
    f.full(parentData);
    check(child->isState(LLVOCacheEntry::INACTIVE) && f.entry(1)->getNumOfChildren() == 1,
          "refusal withdraws the queued child while preserving its membership");
    f.region.createVisibleObjects(0.f);
    check(!gObjectList.findObject(uuid(20)), "a stale priority-list child waits for the replacement parent");
}

void creation_progress_requires_a_cached_object()
{
    Fixture f;
    const Packet malformed{uuid(10), 1, 17, 0, LL_PCODE_VOLUME, true};
    const Packet ready{uuid(20), 2, 23};
    const Packet later_malformed{uuid(30), 3, 29, 0, LL_PCODE_VOLUME, true};
    f.full(malformed);
    f.full(ready);
    auto& waiting = f.region.impl.mWaitingList;
    waiting.insert(f.entry(1));
    waiting.insert(f.entry(2));

    // Earlier work already exhausted this pass's time allowance. The first
    // attempt spends the sole throttle slot even though reconstruction fails.
    const auto saved_throttle = LLViewerRegion::sNewObjectCreationThrottle;
    LLViewerRegion::sNewObjectCreationThrottle = 1;
    f.region.impl.partition.lastPassCreatedObject = true;
    f.region.createVisibleObjects(-1.f);
    LLViewerRegion::sNewObjectCreationThrottle = saved_throttle;
    check(!f.entry(1)->isValid() && f.region.misses == std::vector<U32>{1},
          "the malformed candidate is attempted and refused");
    check(!gObjectList.findObject(ready.id) && f.region.mObjectsBuiltFromCache == 0,
          "a refused attempt still consumes the creation throttle");
    check(!f.region.impl.partition.lastPassCreatedObject, "a pass with only refused creation reports no cull-history progress");

    waiting.clear();
    f.full(later_malformed);
    waiting.insert(f.entry(2));
    waiting.insert(f.entry(3));
    f.region.createVisibleObjects(0.f);
    check(gObjectList.findObject(ready.id) && f.region.mObjectsBuiltFromCache == 1,
          "the later pass creates the waiting object");
    check(!f.entry(3)->isValid(), "the later pass attempts the next malformed entry");
    check(f.region.impl.partition.lastPassCreatedObject, "successful creation stays recorded after another refusal");
}

void children_wait_until_parent_is_active()
{
    const OctreeGroup drawable_group;
    Fixture f;
    f.full(Packet{uuid(10), 1, 17});
    auto* parent = f.entry(1);
    auto& partition = f.region.impl.partition;
    check(parent->hasState(LLVOCacheEntry::IN_VO_TREE) && parent->getGroup() == &partition.group,
          "the new inactive parent is owned by the cache partition");
    U32 child_local = 2;
    for (const auto state : {LLVOCacheEntry::INACTIVE, LLVOCacheEntry::IN_QUEUE, LLVOCacheEntry::WAITING})
    {
        parent->setState(state);
        const int insertions = partition.insertions;
        const int removals = partition.removals;
        f.full(Packet{uuid(static_cast<U8>(child_local + 10)), child_local, 23, 1});
        const bool rebin = state == LLVOCacheEntry::INACTIVE;
        check(partition.insertions == insertions + rebin && partition.removals == removals + rebin,
              "only an inactive cached parent rebins after attaching a child");
        check(parent->hasState(LLVOCacheEntry::IN_VO_TREE) && parent->getGroup() == &partition.group,
              "attaching a child preserves the parent's cache partition ownership");
        check(f.entry(child_local)->isState(LLVOCacheEntry::INACTIVE),
              "a child waits while its parent is inactive, queued or waiting");
        ++child_local;
    }
    check(parent->getNumOfChildren() == 3, "children join inactive, queued and waiting parents");
    f.reconstruct(1);
    for (U32 local : {2, 3, 4})
    {
        check(f.entry(local)->isState(LLVOCacheEntry::IN_QUEUE), "parent activation queues each waiting child");
    }
    check(parent->getEntry()->hasDrawable() && !parent->hasState(LLVOCacheEntry::IN_VO_TREE) && !parent->getGroup(),
          "drawable creation takes the parent out of the cache partition");
    parent->getEntry()->group = &drawable_group;
    const int insertions = partition.insertions;
    const int removals = partition.removals;
    try
    {
        f.full(Packet{uuid(20), 5, 29, 1});
        check(true, "child attachment completes without a cache partition assertion");
    }
    catch (const FixtureAssertion& failure)
    {
        std::cerr << "Cache-tree assertion while attaching a child to an active parent: " << failure.condition << '\n';
        check(false, "child attachment completes without a cache partition assertion");
    }
    check(partition.insertions == insertions && partition.removals == removals &&
          !parent->hasState(LLVOCacheEntry::IN_VO_TREE) && parent->getGroup() == &drawable_group,
          "the active parent keeps its drawable group without cache partition work");
    check(f.entry(5)->isState(LLVOCacheEntry::IN_QUEUE), "a child discovered after activation queues directly");
}

bool near(F32 a, F32 b)
{
    return std::abs(a - b) < 0.0001f;
}

bool vector_is(const LLVector4a& value, F32 x, F32 y, F32 z)
{
    return near(value[0], x) && near(value[1], y) && near(value[2], z);
}

Packet spatial_packet(U8 id, U32 local, U32 crc, U32 parent,
                      LLVector3 position, LLVector3 scale)
{
    Packet packet{uuid(id), local, crc, parent};
    packet.position = position;
    packet.scale = scale;
    return packet;
}

void active_parent_returns_to_cache_with_a_dormant_child()
{
    Fixture f;
    const auto parent = spatial_packet(10, 1, 17, 0, {{10.f, 20.f, 30.f}}, {{2.f, 3.f, 4.f}});
    const auto child = spatial_packet(20, 2, 23, 1, {{0.f, 0.f, 0.f}}, {{1.f, 1.f, 1.f}});
    f.full(parent);
    f.full(child);
    auto* cached_parent = f.entry(1);
    auto* cached_child = f.entry(2);
    auto* object = f.reconstruct(1);
    check(object && cached_parent->isState(LLVOCacheEntry::ACTIVE),
          "the KillObject cleanup caller begins with an active reconstructed root");
    auto& overrides = f.region.impl.mGLTFOverridesLLSD;
    overrides[1] = {parent.id};
    overrides[2] = {child.id};
    f.region.invalidateCacheEntry(cached_child, LLViewerRegion::CacheDisposition::Retain);
    check(!cached_child->getEntry() && !cached_child->isValid() &&
          cached_child->getParentID() == 1 && cached_parent->getNumOfChildren() == 1,
          "retaining a child removes only its spatial residency while its active parent keeps the identity link");

    f.region.impl.mVisibleEntries.insert(cached_parent);
    f.region.impl.mWaitingSet.insert(cached_parent);
    // LLDrawable::removeFromOctree removes the drawable from its shared entry
    // before calling this real region method. Keep the nonnull drawable/object
    // so the real regional-space shift executes; no fresh bounds decode occurs.
    cached_parent->getEntry()->drawable = nullptr;
    object->positionRegion = {{110.f, 220.f, 30.f}};
    f.region.removeActiveCacheEntry(cached_parent, &object->drawable);

    const auto* extents = cached_parent->getSpatialExtents();
    check(vector_is(extents[0], 108.f, 217.f, 26.f) &&
          vector_is(extents[1], 112.f, 223.f, 34.f) &&
          vector_is(cached_parent->mBSphereCenter, 110.f, 220.f, 30.f) &&
          near(cached_parent->mBSphereRadius, 4.f * std::sqrt(29.f)),
          "the active root returns to regional space and saves its own finite sphere despite a dormant child");
    check(cached_parent->isValid() && cached_parent->isState(LLVOCacheEntry::INACTIVE) &&
          cached_parent->hasState(LLVOCacheEntry::IN_VO_TREE) && cached_parent->getGroup() &&
          !f.region.impl.mActiveSet.contains(cached_parent) &&
          !f.region.impl.mWaitingSet.contains(cached_parent) &&
          !f.region.impl.mVisibleEntries.contains(cached_parent),
          "actual active-cache removal completes queue retirement and cache-tree admission");
    check(cached_parent->getNumOfChildren() == 1 && cached_child->getParentID() == 1 &&
          !cached_child->getEntry() && cached_child->isObject(child.id) &&
          overrides.at(1).mObjectId == parent.id && overrides.at(2).mObjectId == child.id,
          "removal preserves dormant child identity and both UUID-bound overrides without inventing spatial storage");
    check(f.probe(2, child.crc) && cached_child->getEntry() && cached_child->isValid() &&
          cached_child->getParentID() == 1 && cached_parent->getNumOfChildren() == 1,
          "the retained child can subsequently rebound without duplicating or losing its logical link");
}

void retained_children_recover_after_parent_first_confirmation()
{
    Fixture f;
    const auto parent = spatial_packet(10, 1, 17, 0, {{10.f, 20.f, 30.f}}, {{2.f, 3.f, 4.f}});
    const auto child = spatial_packet(20, 2, 23, 1, {{7.f, 0.f, 0.f}}, {{1.f, 1.f, 1.f}});
    f.full(parent);
    f.full(child);
    auto* cached_parent = f.entry(1);
    auto* cached_child = f.entry(2);
    auto& overrides = f.region.impl.mGLTFOverridesLLSD;
    overrides[1] = {parent.id};
    overrides[2] = {child.id};

    f.region.killCacheEntry(1);
    check(!cached_parent->getEntry() && !cached_child->getEntry() &&
          cached_parent->getNumOfChildren() == 1 && cached_child->getParentID() == 1,
          "interest exit keeps child identity membership after both spatial entries are removed");
    check(f.probe(1, parent.crc), "the retained parent can be confirmed before its child");
    check(cached_parent->getEntry() && !cached_child->getEntry() && !cached_child->isValid() &&
          cached_parent->getNumOfChildren() == 1 && cached_child->getParentID() == 1,
          "parent-first confirmation preserves the dormant child without fabricating its bounds");
    const auto* extents = cached_parent->getSpatialExtents();
    check(vector_is(extents[0], 8.f, 17.f, 26.f) && vector_is(extents[1], 12.f, 23.f, 34.f) &&
          vector_is(cached_parent->getPositionGroup(), 10.f, 20.f, 30.f),
          "all-dormant children leave the parent's fresh own extents and centre intact");
    check(near(cached_parent->getBinRadius(), 4.f * std::sqrt(29.f)),
          "all-dormant children retain the parent's fresh nonzero own radius");
    check(overrides.contains(1) && overrides.contains(2),
          "parent-first confirmation keeps the retained UUID-bound overrides");

    check(f.probe(2, child.crc), "the retained child can subsequently be confirmed");
    extents = cached_parent->getSpatialExtents();
    check(cached_child->getEntry() && cached_child->isValid() && cached_child->getParentID() == 1 &&
          cached_parent->getNumOfChildren() == 1,
          "later child confirmation restores spatial storage without duplicating membership");
    check(vector_is(extents[0], 8.f, 17.f, 26.f) && vector_is(extents[1], 18.f, 23.f, 34.f) &&
          near(cached_parent->getBinRadius(), 4.f * std::sqrt(50.f)),
          "a subsequently confirmed healthy child expands the parent using its actual bounds");
    check(f.reconstruct(1) && cached_child->isState(LLVOCacheEntry::IN_QUEUE),
          "the matching reconstructed parent still admits the recovered child");

    f.region.killCacheEntry(1);
    auto replacement = parent;
    replacement.id = uuid(30);
    f.full(replacement);
    check(cached_parent->isObject(replacement.id) && cached_parent->getNumOfChildren() == 0 &&
          cached_child->needsReplacement() && cached_child->getParentID() == 0 &&
          !overrides.contains(1) && !overrides.contains(2),
          "a different parent UUID still retires dormant descendant identity and overrides");
    check(!f.probe(2, child.crc), "an old child CRC cannot revive bytes retired by parent UUID replacement");
}

void healthy_child_bounds_survive_a_mixed_dormant_linkset()
{
    Fixture f;
    const auto parent = spatial_packet(10, 1, 17, 0, {{10.f, 20.f, 30.f}}, {{2.f, 3.f, 4.f}});
    const auto healthy = spatial_packet(20, 2, 23, 1, {{7.f, 0.f, 0.f}}, {{1.f, 1.f, 1.f}});
    // Its old bounds would overwhelm the expected healthy union if retained
    // geometry leaked through an octree entry that should have been removed.
    const auto dormant = spatial_packet(30, 3, 29, 1, {{200.f, 200.f, 200.f}}, {{8.f, 8.f, 8.f}});
    f.full(parent);
    f.full(healthy);
    f.full(dormant);
    f.region.killCacheEntry(1);
    check(f.probe(2, healthy.crc), "one child can recover spatial bounds before its dormant parent");
    check(f.entry(2)->getEntry() && !f.entry(3)->getEntry(),
          "the mixed linkset has one healthy and one spatially dormant child");
    check(f.probe(1, parent.crc), "the parent can return with mixed healthy and dormant children");
    auto* cached_parent = f.entry(1);
    const auto* extents = cached_parent->getSpatialExtents();
    check(vector_is(extents[0], 8.f, 17.f, 26.f) && vector_is(extents[1], 18.f, 23.f, 34.f) &&
          vector_is(cached_parent->getPositionGroup(), 13.f, 20.f, 30.f) &&
          near(cached_parent->getBinRadius(), 4.f * std::sqrt(50.f)),
          "the healthy child contributes the exact union while dormant old bounds contribute nothing");
    check(cached_parent->getNumOfChildren() == 2 && f.entry(3)->getParentID() == 1 &&
          !f.entry(3)->getEntry() && !f.entry(3)->isValid(),
          "skipping dormant geometry preserves both identity links for later confirmation or retirement");
}

int main()
{
#if !RECOVERY_BOUNDS_ONLY
    temporary_replacement_requires_valid_packed_identity();
    overrides_survive_interest_exit_and_same_object_updates();
    deferred_override_snapshot_reconciles_by_uuid();
    an_uncached_parent_kill_retires_its_waiting_children();
    replacement_preserves_region();
    repeated_refusal_stops_and_changed_crc_recovers();
    kill_and_reparent_do_not_inherit();
    ordinary_full_update_hands_over_children();
    valid_cache_handoff_preserves_children();
    network_child_takeover_discards_old_parent_bytes();
    orphan_membership_follows_reparent_and_kill();
    pending_child_is_withdrawn_on_parent_refusal();
    children_wait_until_parent_is_active();
    creation_progress_requires_a_cached_object();
#endif
    active_parent_returns_to_cache_with_a_dormant_child();
    retained_children_recover_after_parent_first_confirmation();
    healthy_child_bounds_survive_a_mixed_dormant_linkset();
    std::cout << "Production cache recovery: " << failures << " failures in " << checks << " checks\n";
    return failures == 0 ? 0 : 1;
}
