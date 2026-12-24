/**
 * @file llvertexbuffer.cpp
 * @brief LLVertexBuffer implementation
 *
 * $LicenseInfo:firstyear=2003&license=viewerlgpl$
 * Second Life Viewer Source Code
 * Copyright (C) 2010, Linden Research, Inc.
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

#include "linden_common.h"

#include "llvertexbuffer.h"

#if LL_DARWIN
#include "almetaldevice.h"
#include "almetalresource.h"
#endif
#include "llglheaders.h"
#include "llrender.h"
#include "llvector4a.h"
#include "llglslshader.h"
#include "llimagegl.h"
#include "llmemory.h"

#include <algorithm>
#include <atomic>
#include <new>
#include <utility>

//Next Highest Power Of Two
//helper function, returns first number > v that is a power of 2, or v if v is already a power of 2
U32 nhpo2(U32 v)
{
    U32 r = 1;
    while (r < v) {
        r *= 2;
    }
    return r;
}

// The last content stamp handed out (LLVertexBuffer::getContentStamp).
static std::atomic<U64> sContentStamps{ 0 };

#if LL_DARWIN
namespace
{
    using MetalBufferGeneration =
        std::pair<std::shared_ptr<ALMetalBuffer>, U32>;
    using MetalBufferGenerations = std::vector<MetalBufferGeneration>;

    // A vertex buffer may disappear after its native pointer was captured but
    // before that frame's command buffer is encoded or completed. Keep those
    // wrappers alive independently of LLVertexBuffer until the frame timeline
    // says every possible reader is finished.
    MetalBufferGenerations sRetiredMetalBuffers;

    // Only the fresh immediate producer participates. Pending entries count
    // against both limits, so delayed CPU packets/GPU work cannot grow this
    // cache. A miss or full cache keeps the original allocation/retirement.
    constexpr U32 IMMEDIATE_MIN_BYTES = 256;
    constexpr U32 IMMEDIATE_CLASSES = 10; // through 128 KiB (4096 vertices)
    constexpr U32 IMMEDIATE_MAX_BUFFER_BYTES = IMMEDIATE_MIN_BYTES << (IMMEDIATE_CLASSES - 1);
    constexpr U64 IMMEDIATE_MAX_BYTES = 16 * 1024 * 1024;
    constexpr U32 IMMEDIATE_MAX_BUFFERS = 2048;
    struct ImmediateBufferGeneration : MetalBufferGeneration
    {
        U64 epoch;
        ImmediateBufferGeneration(std::shared_ptr<ALMetalBuffer> buffer, U32 frame, U64 generation)
        : MetalBufferGeneration(std::move(buffer), frame), epoch(generation) {}
    };
    using ImmediateBufferGenerations = std::vector<ImmediateBufferGeneration>;
    struct ImmediateBuffers
    {
        ImmediateBufferGenerations pending;
        ImmediateBufferGenerations ready;
    };
    std::array<ImmediateBuffers, IMMEDIATE_CLASSES> sImmediateBuffers;
    U64 sImmediateBufferBytes = 0;
    U32 sImmediateBufferCount = 0;
    U32 sImmediateCollectionFrame = 0;
    U64 sImmediateDeviceEpoch = 1;

    U32 immediate_buffer_class(U32 size)
    {
        U32 index = 0;
        while (index + 1 < IMMEDIATE_CLASSES && (IMMEDIATE_MIN_BYTES << index) < size) ++index;
        return index;
    }

    bool immediate_buffer_writable(const MetalBufferGeneration& generation)
    {
        return generation.first.use_count() == 1 &&
            gGL.frameFences().isComplete(generation.second) &&
            generation.first->resourceView().canWriteFromCPU();
    }

    void clear_immediate_buffers(bool drain = false) noexcept
    {
        // Detaching a device/authority need not end the open frame: queued
        // CPU batches can still hold raw wrapper pointers. Keep unresolved
        // entries, charged against the same bounds, until their readers end.
        // Only cleanupClass's existing scheduler-drained contract can bypass
        // those checks. Erasing in place also keeps this noexcept path free
        // from retirement-container allocations.
        for (auto& buffers : sImmediateBuffers)
        {
            for (auto* entries : {&buffers.pending, &buffers.ready})
            {
                std::erase_if(*entries, [drain](const auto& generation)
                {
                    if (!drain && !immediate_buffer_writable(generation)) return false;
                    sImmediateBufferBytes -= generation.first->length();
                    --sImmediateBufferCount;
                    return true;
                });
                if (entries->empty()) ImmediateBufferGenerations{}.swap(*entries);
            }
        }
        sImmediateCollectionFrame = 0;
        // Existing owners from a previous authority/device/class lifetime may
        // still retire later; they must never repopulate the new cache.
        ++sImmediateDeviceEpoch;
    }

    bool cache_immediate_buffer(std::shared_ptr<ALMetalBuffer>& buffer,
                                U32 last_read_frame, U64 epoch)
    {
        if (!buffer || epoch != sImmediateDeviceEpoch || !buffer->resourceView() ||
            sImmediateBufferCount == IMMEDIATE_MAX_BUFFERS ||
            buffer->length() > IMMEDIATE_MAX_BYTES - sImmediateBufferBytes)
            return false;
        const auto index = immediate_buffer_class(buffer->length());
        if (buffer->length() != (IMMEDIATE_MIN_BYTES << index)) return false;
        ImmediateBufferGeneration generation{std::move(buffer), last_read_frame, epoch};
        auto& buffers = sImmediateBuffers[index];
        auto& destination = immediate_buffer_writable(generation) ? buffers.ready : buffers.pending;
        const auto bytes = generation.first->length();
        try { destination.push_back(std::move(generation)); }
        catch (const std::bad_alloc&)
        {
            buffer = std::move(generation.first);
            return false;
        }
        sImmediateBufferBytes += bytes;
        ++sImmediateBufferCount;
        return true;
    }

    std::shared_ptr<ALMetalBuffer> take_immediate_buffer(U32 size)
    {
        if (size > IMMEDIATE_MAX_BUFFER_BYTES) return {};
        // Frame completion changes at frame boundaries. Scan pending entries
        // once per logical frame, rather than once per UI batch while all of
        // this frame's readers are still outstanding. Late command/CPU lease
        // retirement simply becomes eligible at the next frame.
        const U32 frame = gGL.frameFences().frame();
        if (sImmediateCollectionFrame != frame)
        {
            sImmediateCollectionFrame = frame;
            for (auto& buffers : sImmediateBuffers)
            {
                for (std::size_t at = 0; at < buffers.pending.size();)
                {
                    if (immediate_buffer_writable(buffers.pending[at]))
                    {
                        if (buffers.pending[at].epoch == sImmediateDeviceEpoch)
                        {
                            try { buffers.ready.push_back(std::move(buffers.pending[at])); }
                            catch (const std::bad_alloc&) { break; }
                        }
                        else
                        {
                            sImmediateBufferBytes -= buffers.pending[at].first->length();
                            --sImmediateBufferCount;
                        }
                        buffers.pending[at] = std::move(buffers.pending.back());
                        buffers.pending.pop_back();
                    }
                    else ++at;
                }
            }
        }
        auto& buffers = sImmediateBuffers[immediate_buffer_class(size)];
        while (!buffers.ready.empty())
        {
            auto generation = std::move(buffers.ready.back());
            buffers.ready.pop_back();
            // A weak CPU lease or externally encoded reader may have become
            // live since collection. Recheck before exposing writable bytes.
            if (!immediate_buffer_writable(generation))
            {
                try { buffers.pending.push_back(std::move(generation)); }
                catch (const std::bad_alloc&)
                {
                    // The pop left enough ready capacity to restore it.
                    buffers.ready.push_back(std::move(generation));
                    break;
                }
                continue;
            }
            sImmediateBufferBytes -= generation.first->length();
            --sImmediateBufferCount;
            if (generation.epoch != sImmediateDeviceEpoch) continue;
            return std::move(generation.first);
        }
        return {};
    }

    void collect_retired_metal_buffers(bool drain = false)
    {
        if (drain)
        {
            sRetiredMetalBuffers.clear();
            return;
        }

        const ALFrameFences& frames = gGL.frameFences();
        sRetiredMetalBuffers.erase(
            std::remove_if(
                sRetiredMetalBuffers.begin(), sRetiredMetalBuffers.end(),
                [&frames](const MetalBufferGeneration& generation)
                {
                    return generation.first.use_count() == 1 &&
                           frames.isComplete(generation.second);
                }),
            sRetiredMetalBuffers.end());
    }

    void retire_metal_buffer(std::shared_ptr<ALMetalBuffer> buffer,
                             U32 last_read_frame)
    {
        if (buffer)
        {
            sRetiredMetalBuffers.emplace_back(
                std::move(buffer), last_read_frame);
        }
    }

    std::shared_ptr<ALMetalBuffer> take_completed_metal_buffer(
        MetalBufferGenerations& generations)
    {
        const ALFrameFences& frames = gGL.frameFences();
        std::shared_ptr<ALMetalBuffer> reusable;
        for (auto generation = generations.begin();
             generation != generations.end();)
        {
            if (generation->first.use_count() == 1 &&
                frames.isComplete(generation->second))
            {
                if (!reusable)
                {
                    reusable = std::move(generation->first);
                }
                generation = generations.erase(generation);
            }
            else
            {
                ++generation;
            }
        }
        return reusable;
    }
}
#endif


// The original Apple allocator staged aligned CPU stores without caching GL
// VBOs. Native geometry retains that staging policy; explicit Metal buffers
// and their completion-retired generations are owned by LLVertexBuffer.
class NativeVertexStorage final
{
public:
    U64 getBytesAllocated() const { return mAllocated; }

    void allocate(U32 size, U8*& data)
    {
        LL_PROFILE_ZONE_SCOPED_CATEGORY_VERTEX;
        llassert(data == nullptr);
        llassert(size >= 2);
        data = static_cast<U8*>(ll_aligned_malloc_16(size));
        if (data) mAllocated += size;
    }

    void release(U32 size, U8* data)
    {
        LL_PROFILE_ZONE_SCOPED_CATEGORY_VERTEX;
        llassert(mAllocated >= size);
        ll_aligned_free_16(data);
        mAllocated -= size;
    }

private:
    U64 mAllocated = 0;
};

static NativeVertexStorage* sNativeStorage = nullptr;

LLVertexBufferData::LLVertexBufferData()
    : mVB(nullptr),
      mMode(0),
      mCount(0),
      mTexImageOwner(nullptr),
      mTexImage(nullptr),
      mTextureBound(false),
      mProjection(LLMatrix4a::identity()),
      mModelView(LLMatrix4a::identity()),
      mTexture0(LLMatrix4a::identity())
{
}

LLVertexBufferData::LLVertexBufferData(
    LLVertexBuffer* buffer, U8 mode, U32 count,
    LLImageGL* tex_image, bool texture_bound,
    const ALSamplerDesc& sampler_desc,
    const LLMatrix4a& model_view, const LLMatrix4a& projection,
    const LLMatrix4a& texture0)
    : mVB(buffer),
      mMode(mode),
      mCount(count),
      mTexImageOwner(static_cast<LLThreadSafeRefCount*>(tex_image)),
      mTexImage(tex_image),
      mTextureBound(texture_bound),
      mSamplerDesc(sampler_desc),
      mProjection(projection),
      mModelView(model_view),
      mTexture0(texture0)
{
}

void LLVertexBufferData::drawWithMatrix()
{
    if (!mVB)
    {
        llassert(false);
        // Not supposed to happen, check buffer generation
        return;
    }

    gGL.matrixMode(LLRender::MM_MODELVIEW);
    gGL.pushMatrix();
    gGL.loadMatrix(mModelView);
    gGL.matrixMode(LLRender::MM_PROJECTION);
    gGL.pushMatrix();
    gGL.loadMatrix(mProjection);
    gGL.matrixMode(LLRender::MM_TEXTURE0);
    gGL.pushMatrix();
    gGL.loadMatrix(mTexture0);

    // Retained UI is Metal-authoritative on the product platform. The
    // renderer records the exact failure reason and withholds an incomplete
    // native transaction; there is no raw-name/GL replay behind it.
    gGL.drawMetalUIBuffer(mVB.get(), mMode, mCount, mTexImage, mSamplerDesc,
                          mTextureBound);

    gGL.popMatrix();
    gGL.matrixMode(LLRender::MM_PROJECTION);
    gGL.popMatrix();
    gGL.matrixMode(LLRender::MM_MODELVIEW);
    gGL.popMatrix();
}

void LLVertexBufferData::draw()
{
    if (!mVB)
    {
        llassert(false);
        // Not supposed to happen, check buffer generation
        return;
    }

    // See drawWithMatrix(): a missing native mirror is a visible native
    // defect, never permission to issue a legacy draw.
    gGL.drawMetalUIBuffer(mVB.get(), mMode, mCount, mTexImage, mSamplerDesc,
                          mTextureBound);
}

//============================================================================

//static
U64 LLVertexBuffer::getBytesAllocated()
{
    return sNativeStorage ? sNativeStorage->getBytesAllocated() : 0;
}

//============================================================================
//
//static
U32 LLVertexBuffer::sVertexCount = 0;


//NOTE: each component must be AT LEAST 4 bytes in size to avoid a performance penalty on AMD hardware
const U32 LLVertexBuffer::sTypeSize[LLVertexBuffer::TYPE_MAX] =
{
    sizeof(LLVector4), // TYPE_VERTEX,
    sizeof(LLVector4), // TYPE_NORMAL,
    sizeof(LLVector2), // TYPE_TEXCOORD0,
    sizeof(LLVector2), // TYPE_TEXCOORD1,
    sizeof(LLVector2), // TYPE_TEXCOORD2,
    sizeof(LLVector2), // TYPE_TEXCOORD3,
    sizeof(LLColor4U), // TYPE_COLOR,
    sizeof(LLColor4U), // TYPE_EMISSIVE, only alpha is used currently
    sizeof(LLVector4), // TYPE_TANGENT,
    sizeof(F32),       // TYPE_WEIGHT,
    sizeof(LLVector4), // TYPE_WEIGHT4,
    sizeof(LLVector4), // TYPE_CLOTHWEIGHT,
    sizeof(U64),       // TYPE_JOINT,
    sizeof(LLVector4), // TYPE_TEXTURE_INDEX (actually exists as position.w), no extra data, but stride is 16 bytes
};

static const std::string vb_type_name[] =
{
    "TYPE_VERTEX",
    "TYPE_NORMAL",
    "TYPE_TEXCOORD0",
    "TYPE_TEXCOORD1",
    "TYPE_TEXCOORD2",
    "TYPE_TEXCOORD3",
    "TYPE_COLOR",
    "TYPE_EMISSIVE",
    "TYPE_TANGENT",
    "TYPE_WEIGHT",
    "TYPE_WEIGHT4",
    "TYPE_CLOTHWEIGHT",
    "TYPE_JOINT",
    "TYPE_TEXTURE_INDEX",
    "TYPE_MAX",
    "TYPE_INDEX",
};

//static
void LLVertexBuffer::drawArrays(U32 mode, const std::vector<LLVector3>& pos)
{
    LL_PROFILE_ZONE_SCOPED_CATEGORY_VERTEX;
    gGL.begin(mode);
    for (auto& v : pos)
    {
        gGL.vertex3fv(v.mV);
    }
    gGL.end();
    gGL.flush();
}

//static
void LLVertexBuffer::drawElements(U32 mode, const LLVector4a* pos, const LLVector2* tc, U32 num_indices, const U16* indicesp)
{
    LL_PROFILE_ZONE_SCOPED_CATEGORY_VERTEX;
    llassert(LLGLSLShader::sCurBoundShaderPtr != NULL);

    STOP_GLERROR;

    gGL.syncMatrices();

    unbind();

    gGL.begin(mode);

    if (tc != nullptr)
    {
        for (U32 i = 0; i < num_indices; ++i)
        {
            U16 idx = indicesp[i];
            gGL.texCoord2fv(tc[idx].mV);
            gGL.vertex3fv(pos[idx].getF32ptr());
        }
    }
    else
    {
        for (U32 i = 0; i < num_indices; ++i)
        {
            U16 idx = indicesp[i];
            gGL.vertex3fv(pos[idx].getF32ptr());
        }
    }
    gGL.end();
    gGL.flush();
}

bool LLVertexBuffer::canAppendRange(const DrawRange& current,
                                    const LLVertexBuffer& next_buffer,
                                    const DrawRange& next) const noexcept
{
    if (this != &next_buffer) return false;
    const auto fits = [this](const DrawRange& range)
    {
        return range.vertex_count != 0 && range.index_count != 0 &&
            range.first_vertex < mNumVerts &&
            range.vertex_count <= mNumVerts - range.first_vertex &&
            range.first_index < mNumIndices &&
            range.index_count <= mNumIndices - range.first_index;
    };
    return fits(current) && fits(next) &&
        next.first_vertex >= current.first_vertex &&
        next.first_vertex - current.first_vertex == current.vertex_count &&
        next.first_index >= current.first_index &&
        next.first_index - current.first_index == current.index_count;
}

bool LLVertexBuffer::validateRange(U32 start, U32 end, U32 count, U32 indices_offset) const
{
    const bool vertices_fit = start <= end && end < mNumVerts;
    const bool indices_fit = indices_offset <= mNumIndices &&
        count <= mNumIndices - indices_offset;
    if (gDebugGL && !vertices_fit)
    {
        LL_ERRS() << "Bad vertex buffer draw range: [" << start << ", " << end
                  << "] vs " << mNumVerts << LL_ENDL;
    }
    if (gDebugGL && !indices_fit)
    {
        LL_ERRS() << "Bad index buffer draw range: offset " << indices_offset
                  << ", count " << count << " vs " << mNumIndices << LL_ENDL;
    }
    return vertices_fit && indices_fit;
}

namespace
{
std::string bufferLabel(const std::string& label, const char* role)
{
    return label.empty() ? std::string() : label + role;
}
}

void LLVertexBuffer::setLabel(const char* label)
{
    const char* value = label ? label : "";
    if (mLabel == value) return;
    mLabel = value;
#if LL_DARWIN
    if (mMetalBuffer) mMetalBuffer->setLabel(bufferLabel(mLabel, " vertex data"));
    if (mMetalIndices) mMetalIndices->setLabel(bufferLabel(mLabel, " index data"));
#endif
}

bool LLVertexBuffer::clone(LLVertexBuffer& target) const
{
    const bool layout_changed = target.mTypeMask != mTypeMask ||
        target.mIndicesType != mIndicesType || target.mIndicesStride != mIndicesStride;
    target.mTypeMask = mTypeMask;
    target.mIndicesType = mIndicesType;
    target.mIndicesStride = mIndicesStride;
    if (layout_changed || target.getNumVerts() != getNumVerts() ||
        target.getNumIndices() != getNumIndices() || target.mIndicesSize != mIndicesSize)
    {
        // allocateBuffer sizes in U16 units; U32 indices retain that physical
        // capacity but expose half as many logical indices after setIndexData.
        const bool allocated = target.allocateBuffer(getNumVerts(), mIndicesSize / sizeof(U16));
        target.mNumIndices = mNumIndices;
        if (!allocated)
        {
            return false;
        }
    }
    // Failed allocation can retain the requested counts without CPU storage.
    return (getNumVerts() == 0 || target.mMappedData != nullptr) &&
        (getNumIndices() == 0 || target.mMappedIndexData != nullptr);
}

void LLVertexBuffer::drawRange(U32 mode, U32 start, U32 end, U32 count, U32 indices_offset) const
{
    if (count == 0) return;
    // LLRender::end keeps triangle/line/point streams pending. Its flush
    // admits through drawBuffer directly, so this cannot recurse into us.
    gGL.flush();
    if (!validateRange(start, end, count, indices_offset))
    {
        gGL.invalidateMetalUITextureCapture("Vertex buffer indexed draw exceeds its allocation");
        LL_WARNS_ONCE("Render") << "Skipping native indexed draw outside its vertex/index allocation" << LL_ENDL;
        return;
    }
    // World draw pools already admitted their typed native batches. Only an
    // active UI owner consumes this generic draw, using its current bindings.
    gGL.drawBoundMetalUIBuffer(const_cast<LLVertexBuffer*>(this), mode,
                              count, true, indices_offset);
}

void LLVertexBuffer::drawRangeFast(U32 mode, U32 start, U32 end, U32 count, U32 indices_offset) const
{
    drawRange(mode, start, end, count, indices_offset);
}


void LLVertexBuffer::draw(U32 mode, U32 count, U32 indices_offset) const
{
    drawRange(mode, 0, mNumVerts ? mNumVerts-1 : 0, count, indices_offset);
}


void LLVertexBuffer::drawArrays(U32 mode, U32 first, U32 count) const
{
    if (count == 0) return;
    gGL.flush();
    if (first >= mNumVerts || count > mNumVerts - first)
    {
        gGL.invalidateMetalUITextureCapture("Vertex buffer array draw exceeds its allocation");
        LL_WARNS_ONCE("Render") << "Skipping native array draw outside its vertex allocation" << LL_ENDL;
        return;
    }
    gGL.drawBoundMetalUIBuffer(const_cast<LLVertexBuffer*>(this), mode,
                              count, false, first);
}

//static
void LLVertexBuffer::initClass(LLWindow* window)
{
    llassert(sNativeStorage == nullptr);
    sNativeStorage = new NativeVertexStorage();
    (void)window;
}

//static
void LLVertexBuffer::unbind()
{
    // Every native encoder binds explicit resources; no ambient buffer exists.
}

// list of mapped buffers
// NOTE: must not be LLPointer<LLVertexBuffer> to avoid breaking non-ref-counted LLVertexBuffer instances
static std::vector<LLVertexBuffer*> sMappedBuffers;

//static
void LLVertexBuffer::cleanupClass()
{
    unbind();

#if LL_DARWIN
    // Shutdown discards unpublished CPU stores. The queue is non-owning;
    // disarm its entries before the backend and pool disappear so neither a
    // later flush nor a surviving buffer's destructor can retry them there.
    for (LLVertexBuffer* buffer : sMappedBuffers)
    {
        buffer->mMapped = false;
    }
    sMappedBuffers.clear();
#endif

    delete sNativeStorage;
    sNativeStorage = nullptr;

#if LL_DARWIN
    // gGL.shutdown() drains the scheduler before LLVertexBuffer cleanup, so
    // no native command can still reference a globally retired generation.
    collect_retired_metal_buffers(true);
    clear_immediate_buffers(true);
#endif
}

//----------------------------------------------------------------------------

LLVertexBuffer::LLVertexBuffer(U32 typemask)
:   LLRefCount(),
    mTypeMask(typemask)
{
    //zero out offsets
    for (U32 i = 0; i < TYPE_MAX; i++)
    {
        mOffsets[i] = 0;
    }
}

void LLVertexBuffer::touchContents()
{
#if LL_DARWIN
    // Release only obsolete publisher/cache leases before upload_metal_buffer
    // chooses an in-place dirty-range write or a new immutable generation.
    mNativePublication.willWrite();
#endif
    mContentStamp = sContentStamps.fetch_add(1, std::memory_order_relaxed) + 1;
}


#if LL_DARWIN
static ALMetalDevice* sMetalDevice = nullptr;
static std::atomic<bool> sMetalMirrorReported{false};
static std::atomic<bool> sMetalBufferAuthority{false};
static LLVertexBuffer::MetalUploadStats sMetalUploadStats;
static thread_local bool sFailNativeSharedReplacement = false;
static thread_local bool sFailNativeSharedShadow = false;

LLVertexBuffer::ScopedNativeSharedWriteAllocationFailure::ScopedNativeSharedWriteAllocationFailure(
    bool native_replacement, bool cpu_shadow)
    : mPreviousNative(sFailNativeSharedReplacement), mPreviousShadow(sFailNativeSharedShadow)
{
    sFailNativeSharedReplacement = native_replacement;
    sFailNativeSharedShadow = cpu_shadow;
}

LLVertexBuffer::ScopedNativeSharedWriteAllocationFailure::~ScopedNativeSharedWriteAllocationFailure()
{
    sFailNativeSharedReplacement = mPreviousNative;
    sFailNativeSharedShadow = mPreviousShadow;
}

LLVertexBuffer::MetalUploadStats LLVertexBuffer::metalUploadStats() noexcept
{
    return sMetalUploadStats;
}

void LLVertexBuffer::markMetalDirty(bool indices, U32 begin, U32 end)
{
    if (begin >= end) return;
    auto& ranges = indices ? mMetalIndexDirtyRanges : mMetalVertexDirtyRanges;
    // Keep sorted, disjoint spans, joining adjacency without copying gaps.
    auto position = ranges.begin();
    while (position != ranges.end() && position->second < begin) ++position;
    while (position != ranges.end() && position->first <= end)
    {
        begin = std::min(begin, position->first);
        end = std::max(end, position->second);
        position = ranges.erase(position);
    }
    ranges.insert(position, {begin, end});
}

void LLVertexBuffer::setMetalDevice(ALMetalDevice* device)
{
    if (device != sMetalDevice) clear_immediate_buffers();
    sMetalDevice = device;
}

void LLVertexBuffer::setMetalBufferAuthority(bool enabled) noexcept
{
    if (!enabled) clear_immediate_buffers();
    sMetalBufferAuthority.store(enabled, std::memory_order_release);
}

bool LLVertexBuffer::isMetalBufferAuthority() noexcept
{
    return sMetalBufferAuthority.load(std::memory_order_acquire);
}

ALMetalBuffer* LLVertexBuffer::getMetalVertexBuffer() const noexcept
{
    if (mMetalBuffer) mMetalBufferLastReadFrame = gGL.frameFences().frame();
    return mMetalBuffer.get();
}

ALMetalBuffer* LLVertexBuffer::getMetalIndexBuffer() const noexcept
{
    if (mMetalIndices) mMetalIndicesLastReadFrame = gGL.frameFences().frame();
    return mMetalIndices.get();
}

std::shared_ptr<const ALMetalBuffer> LLVertexBuffer::getMetalVertexBufferLease() const noexcept
{
    if (!hasPublishedMetalVertexBuffer()) return {};
    getMetalVertexBuffer();
    return mMetalBuffer;
}

std::shared_ptr<const ALMetalBuffer> LLVertexBuffer::getMetalIndexBufferLease() const noexcept
{
    if (!hasPublishedMetalIndexBuffer()) return {};
    getMetalIndexBuffer();
    return mMetalIndices;
}

static std::shared_ptr<ALMetalBuffer> allocate_metal_buffer(
    U32 size, const char* label, ALMetalCpuCacheMode cache = ALMetalCpuCacheMode::write_combined)
{
    if (!sMetalDevice || size == 0)
    {
        return nullptr;
    }

    ALMetalBufferDescriptor descriptor;
    descriptor.length = size;
    descriptor.storage = ALMetalStorageMode::shared;
    descriptor.cpu_cache = cache;
    descriptor.label = label;
    std::string error;
    auto buffer = ALMetalBuffer::create(*sMetalDevice, descriptor, &error);
    if (!buffer)
    {
        LL_WARNS("Metal") << "Could not allocate " << label << ": " << error << LL_ENDL;
    }
    else
    {
        bool expected = false;
        if (sMetalMirrorReported.compare_exchange_strong(expected, true, std::memory_order_relaxed))
        {
            LL_INFOS("Metal") << "Production LLVertexBuffer Metal stores are active; first allocation "
                               << label << " is " << size << " bytes" << LL_ENDL;
        }
    }
    return std::shared_ptr<ALMetalBuffer>(std::move(buffer));
}

static bool upload_metal_buffer(
    std::shared_ptr<ALMetalBuffer>& current,
    MetalBufferGenerations& retired,
    bool& initialized,
    U32& last_read_frame,
    const std::vector<std::pair<U32, U32>>& dirty_ranges,
    const void* bytes,
    U32 size,
    const char* label,
    std::string& error)
{
    if (!bytes || size == 0)
    {
        error = "Cannot upload an empty native vertex-buffer store";
        return false;
    }

    // The first upload cannot race a reader: no complete native generation
    // has been published yet. Later uploads can modify a completed, unleased
    // generation, otherwise they orphan just as Apple's glBufferData did.
    if (!initialized)
    {
        if (!current)
        {
            current = allocate_metal_buffer(size, label);
        }
        if (!current || !current->write(0, bytes, size, &error))
        {
            return false;
        }
        initialized = true;
        ++sMetalUploadStats.full_uploads;
        sMetalUploadStats.uploaded_bytes += size;
        return true;
    }

    // CPU packets and committed commands retain the same wrapper lease.
    // Neither a completed frame alone nor a native-object retain permits
    // overwriting bytes still borrowed by an unencoded CPU packet.
    if (current.use_count() == 1 &&
        gGL.frameFences().isComplete(last_read_frame))
    {
        for (const auto& range : dirty_ranges)
        {
            if (range.first > range.second || range.second > size)
            {
                error = "Native vertex dirty range exceeds its published store";
                return false;
            }
            if (!current->write(range.first,
                    static_cast<const U8*>(bytes) + range.first,
                    range.second - range.first, &error))
                return false;
        }
        ++sMetalUploadStats.partial_uploads;
        for (const auto& range : dirty_ranges)
            sMetalUploadStats.uploaded_bytes += range.second - range.first;
        return true;
    }

    const bool leased = current.use_count() > 1;
    std::shared_ptr<ALMetalBuffer> next =
        take_completed_metal_buffer(retired);
    const bool recycled = static_cast<bool>(next);
    if (!next)
    {
        next = allocate_metal_buffer(size, label);
    }
    if (!next || !next->write(0, bytes, size, &error))
    {
        return false;
    }
    // A completed generation may have been labelled for an earlier pass.
    // Preserve the current logical diagnostic when it is reused.
    next->setLabel(label);

    retired.emplace_back(
        std::move(current), last_read_frame);
    current = std::move(next);
    last_read_frame = 0;
    if (leased) ++sMetalUploadStats.leased_orphans;
    if (recycled) ++sMetalUploadStats.recycled_generations;
    ++sMetalUploadStats.full_uploads;
    sMetalUploadStats.uploaded_bytes += size;
    return true;
}
#endif

//static
void LLVertexBuffer::flushBuffers()
{
    LL_PROFILE_ZONE_SCOPED_CATEGORY_VERTEX;
#if LL_DARWIN
    collect_retired_metal_buffers();
#endif
    // must only be called from main thread
    std::size_t retry_count = 0;
    for (LLVertexBuffer* buffer : sMappedBuffers)
    {
        buffer->_unmapBuffer();
#if LL_DARWIN
        // A failed native upload leaves its CPU store dirty. Keep the entry
        // queued so the next flush retries without requiring another write.
        // Destruction disarms mMapped before flushing: never requeue a dying
        // buffer even when its last publication failed.
        if (buffer->mMapped &&
            ((buffer->mVerticesWritten && !buffer->hasNativeVertexWriteFailure()) || buffer->mIndicesWritten))
        {
            sMappedBuffers[retry_count++] = buffer;
            continue;
        }
#endif
        buffer->mMapped = false;
    }

    sMappedBuffers.resize(retry_count);
}

//static
U32 LLVertexBuffer::calcOffsets(const U32& typemask, U32* offsets, U32 num_vertices)
{
    U32 offset = 0;
    for (U32 i=0; i<TYPE_TEXTURE_INDEX; i++)
    {
        U32 mask = 1<<i;
        if (typemask & mask)
        {
            if (offsets && LLVertexBuffer::sTypeSize[i])
            {
                offsets[i] = offset;
                offset += LLVertexBuffer::sTypeSize[i]*num_vertices;
                offset = (offset + 0xF) & ~0xF;
            }
        }
    }

    offsets[TYPE_TEXTURE_INDEX] = offsets[TYPE_VERTEX] + 12;

    return offset;
}

//static
U32 LLVertexBuffer::calcVertexSize(const U32& typemask)
{
    U32 size = 0;
    for (U32 i = 0; i < TYPE_TEXTURE_INDEX; i++)
    {
        U32 mask = 1<<i;
        if (typemask & mask)
        {
            size += LLVertexBuffer::sTypeSize[i];
        }
    }

    return size;
}

// protected, use unref()
//virtual
LLVertexBuffer::~LLVertexBuffer()
{
    if (mMapped)
    { // is on the mapped buffer list but doesn't need to be flushed
        mMapped = false;
        unmapBuffer();
    }

    destroyGLBuffer();
    destroyGLIndices();

    if (mMappedData)
    {
        LL_ERRS() << "Failed to clear vertex buffer's vertices" << LL_ENDL;
    }
    if (mMappedIndexData)
    {
        LL_ERRS() << "Failed to clear vertex buffer's indices" << LL_ENDL;
    }
};

//----------------------------------------------------------------------------

void LLVertexBuffer::genBuffer(U32 size)
{
    LL_PROFILE_ZONE_SCOPED_CATEGORY_VERTEX;
    llassert(sNativeStorage);

    if (sNativeStorage)
    {
        llassert(mSize == 0);
        llassert(mMappedData == nullptr);

        mSize = size;
        sNativeStorage->allocate(mSize, mMappedData);
    }
}

void LLVertexBuffer::genIndices(U32 size)
{
    LL_PROFILE_ZONE_SCOPED_CATEGORY_VERTEX;
    llassert(sNativeStorage);

    if (sNativeStorage)
    {
        llassert(mIndicesSize == 0);
        llassert(mMappedIndexData == nullptr);
        mIndicesSize = size;
        sNativeStorage->allocate(mIndicesSize, mMappedIndexData);
    }
}

bool LLVertexBuffer::createGLBuffer(U32 size, bool volume_fill)
{
    if (mMappedData)
    {
        destroyGLBuffer();
    }

    if (size == 0)
    {
        return true;
    }

    bool success = true;

    genBuffer(size);

#if LL_DARWIN
    // Volume writers revisit planes, and bounds/selection can read them on
    // the CPU. Keep the existing write-combined policy for other producers.
    const auto label = bufferLabel(mLabel, " vertex data");
    const bool direct = volume_fill && mMappedData && isMetalBufferAuthority();
    if (direct)
    {
        mMetalBuffer = allocate_metal_buffer(size, label.c_str(), ALMetalCpuCacheMode::default_cache);
        auto* mapped = mMetalBuffer ? static_cast<U8*>(mMetalBuffer->mappedBytes()) : nullptr;
        if (mapped && reinterpret_cast<std::uintptr_t>(mapped) % 16 == 0)
        {
            mVolumeShadow = mMappedData;
            mMappedData = mapped;
            mNativeSharedVertexStorage = true;
            ++sMetalUploadStats.direct_shared_allocations;
        }
    }
    if (!direct || !mMetalBuffer)
    {
        mMetalBuffer = allocate_metal_buffer(size, label.c_str());
    }
    mMetalBufferInitialized = false;
    mMetalBufferLastReadFrame = 0;
    mMetalVertexDirtyRanges.clear();
    if (sMetalDevice && !mMetalBuffer)
    {
        success = false;
    }
#endif

    if (!mMappedData)
    {
        success = false;
    }
    return success;
}

bool LLVertexBuffer::createGLIndices(U32 size)
{
    if (mMappedIndexData)
    {
        destroyGLIndices();
    }

    if (size == 0)
    {
        return true;
    }

    bool success = true;

    genIndices(size);

#if LL_DARWIN
    mMetalIndices = allocate_metal_buffer(size, bufferLabel(mLabel, " index data").c_str());
    mMetalIndicesInitialized = false;
    mMetalIndicesLastReadFrame = 0;
    mMetalIndexDirtyRanges.clear();
    if (sMetalDevice && !mMetalIndices)
    {
        success = false;
    }
#endif

    if (!mMappedIndexData)
    {
        success = false;
    }
    return success;
}

void LLVertexBuffer::destroyGLBuffer()
{
#if LL_DARWIN
    const bool had_native_buffer = static_cast<bool>(mMetalBuffer);
    if (had_native_buffer) mNativePublication.willWrite();
    if (mVolumeShadow)
    {
        // Only the reserved CPU allocation belongs to NativeVertexStorage.
        mMappedData = std::exchange(mVolumeShadow, nullptr);
        mNativeSharedVertexStorage = false;
    }
    const bool native_shared_store = mNativeSharedVertexStorage;
    mNativeSharedVertexStorage = false;
    collect_retired_metal_buffers();
    for (MetalBufferGeneration& generation : mRetiredMetalBuffers)
    {
        if (!cache_immediate_buffer(generation.first, generation.second, mImmediatePoolEpoch))
            retire_metal_buffer(std::move(generation.first), generation.second);
    }
    mRetiredMetalBuffers.clear();
    if (!cache_immediate_buffer(mMetalBuffer, mMetalBufferLastReadFrame, mImmediatePoolEpoch) &&
        mMetalBufferInitialized)
    {
        retire_metal_buffer(
            std::move(mMetalBuffer), mMetalBufferLastReadFrame);
    }
    else
    {
        mMetalBuffer.reset();
    }
    mMetalBufferInitialized = false;
    mImmediatePoolEpoch = 0;
    mMetalBufferLastReadFrame = 0;
    mNativeWriteFailureCount = 0;
    mNativeRewriteMask = 0;
    if (had_native_buffer) mNativePublication.withdraw();
#endif
    if (mMappedData)
    {
        LL_PROFILE_ZONE_SCOPED_CATEGORY_VERTEX;
        if (sNativeStorage
#if LL_DARWIN
            && !native_shared_store
#endif
            )
        {
            sNativeStorage->release(mSize, mMappedData);
        }

        mSize = 0;
        mMappedData = nullptr;
    }
}

void LLVertexBuffer::destroyGLIndices()
{
#if LL_DARWIN
    const bool had_native_indices = static_cast<bool>(mMetalIndices);
    if (had_native_indices) mNativePublication.willWrite();
    collect_retired_metal_buffers();
    for (MetalBufferGeneration& generation : mRetiredMetalIndices)
    {
        retire_metal_buffer(
            std::move(generation.first), generation.second);
    }
    mRetiredMetalIndices.clear();
    if (mMetalIndicesInitialized)
    {
        retire_metal_buffer(
            std::move(mMetalIndices), mMetalIndicesLastReadFrame);
    }
    else
    {
        mMetalIndices.reset();
    }
    mMetalIndicesInitialized = false;
    if (had_native_indices) mNativePublication.withdraw();
#endif
    if (mMappedIndexData)
    {
        LL_PROFILE_ZONE_SCOPED_CATEGORY_VERTEX;
        if (sNativeStorage)
        {
            sNativeStorage->release(mIndicesSize, mMappedIndexData);
        }

        mIndicesSize = 0;
        mMappedIndexData = nullptr;
    }
}

bool LLVertexBuffer::updateNumVerts(U32 nverts, bool volume_fill)
{
    llassert(nverts >= 0);

    bool success = true;

    U32 needed_size = calcOffsets(mTypeMask, mOffsets, nverts);

    if (needed_size != mSize)
    {
        success &= createGLBuffer(needed_size, volume_fill);
    }

    llassert(mSize == needed_size);
    mNumVerts = nverts;
    return success;
}

bool LLVertexBuffer::updateNumIndices(U32 nindices)
{
    llassert(nindices >= 0);

    bool success = true;

    U32 needed_size = sizeof(U16) * nindices;

    if (needed_size != mIndicesSize)
    {
        success &= createGLIndices(needed_size);
    }

    llassert(mIndicesSize == needed_size);
    mNumIndices = nindices;
    return success;
}

bool LLVertexBuffer::allocateBuffer(U32 nverts, U32 nindices)
{
    if (nverts < 0 || nindices < 0)
    {
        LL_ERRS() << "Bad vertex buffer allocation: " << nverts << " : " << nindices << LL_ENDL;
    }

    bool success = true;

    success &= updateNumVerts(nverts);
    success &= updateNumIndices(nindices);
    touchContents();

    return success;
}

bool LLVertexBuffer::allocateVolumeBuffer(U32 nverts, U32 nindices)
{
    if (mMappedData || mMappedIndexData || mNumVerts || mNumIndices ||
        !nverts || !nindices || !(mTypeMask & MAP_VERTEX))
        return allocateBuffer(nverts, nindices);

    bool success = updateNumVerts(nverts, true);
    success &= updateNumIndices(nindices);
    touchContents();
    return success;
}

bool LLVertexBuffer::allocateNativeSharedBuffer(U32 nverts)
{
    // Never reinterpret an existing CPU store or invalidate its striders.
    if (mMappedData || mMappedIndexData || mNumVerts || mNumIndices) return false;
#if LL_DARWIN
    constexpr U32 supported = MAP_VERTEX | MAP_TEXCOORD0 | MAP_COLOR | MAP_TEXTURE_INDEX;
    if (nverts && nverts <= 4096 && (mTypeMask & MAP_VERTEX) && !(mTypeMask & ~supported) &&
        isMetalBufferAuthority() && sMetalDevice)
    {
        U32 offsets[TYPE_MAX]{};
        const U32 size = calcOffsets(mTypeMask, offsets, nverts);
        const auto label = bufferLabel(mLabel, " immediate shared vertices");
        // accounting_only registers allocations but records no command uses.
        // Only enabled supplies the actual-reader proof required for writes.
        const bool pooling = sMetalDevice->resourcePlanningMode() == ALMetalResourcePlanMode::enabled &&
            size <= IMMEDIATE_MAX_BUFFER_BYTES;
        auto native = pooling ? take_immediate_buffer(size) : std::shared_ptr<ALMetalBuffer>{};
        if (!native)
            native = allocate_metal_buffer(pooling ? IMMEDIATE_MIN_BYTES << immediate_buffer_class(size) : size,
                                           label.c_str());
        if (native && native->mappedBytes())
        {
            native->setLabel(label);
            std::copy(std::begin(offsets), std::end(offsets), std::begin(mOffsets));
            mSize = size;
            mNumVerts = nverts;
            mMetalBuffer = std::move(native);
            mMappedData = static_cast<U8*>(mMetalBuffer->mappedBytes());
            mNativeSharedVertexStorage = true;
            mImmediatePoolEpoch = pooling ? sImmediateDeviceEpoch : 0;
            ++sMetalUploadStats.direct_shared_allocations;
            touchContents();
            return true;
        }
    }
#endif
    return allocateBuffer(nverts, 0);
}

#if LL_DARWIN
void LLVertexBuffer::rejectNativeVertexWrite(U32 begin, U32 end) noexcept
{
    ++sMetalUploadStats.direct_shared_write_failures;
    constexpr U32 supported = MAP_VERTEX | MAP_TEXCOORD0 | MAP_COLOR;
    if (mNativeRewriteMask || begin >= end || end > mSize)
    {
        mNativeRewriteMask = mTypeMask & supported;
        mNativeWriteFailureCount = 0;
        return;
    }
    std::array<std::pair<U32, U32>, 5> ranges{};
    std::copy_n(mNativeWriteFailures.begin(), mNativeWriteFailureCount, ranges.begin());
    ranges[mNativeWriteFailureCount] = {begin, end};
    std::sort(ranges.begin(), ranges.begin() + mNativeWriteFailureCount + 1);
    U32 count = 0;
    for (U32 at = 0; at <= mNativeWriteFailureCount; ++at)
    {
        if (count && ranges[at].first <= ranges[count - 1].second)
            ranges[count - 1].second = llmax(ranges[count - 1].second, ranges[at].second);
        else ranges[count++] = ranges[at];
    }
    if (count > mNativeWriteFailures.size())
    {
        mNativeRewriteMask = mTypeMask & supported;
        mNativeWriteFailureCount = 0;
    }
    else
    {
        mNativeWriteFailureCount = count;
        std::copy_n(ranges.begin(), count, mNativeWriteFailures.begin());
    }
}

void LLVertexBuffer::completeNativeVertexWrite(U32 begin, U32 end) noexcept
{
    if (!hasNativeVertexWriteFailure()) return;
    if (mNativeRewriteMask)
    {
        for (const auto type : {TYPE_VERTEX, TYPE_TEXCOORD0, TYPE_COLOR})
        {
            const U32 plane_end = mOffsets[type] + sTypeSize[type] * mNumVerts;
            if (begin <= mOffsets[type] && end >= plane_end) mNativeRewriteMask &= ~(1u << type);
        }
        return;
    }
    std::array<std::pair<U32, U32>, 8> remaining{};
    U32 count = 0;
    for (U32 at = 0; at < mNativeWriteFailureCount; ++at)
    {
        const auto [first, last] = mNativeWriteFailures[at];
        if (end <= first || begin >= last) remaining[count++] = {first, last};
        else
        {
            if (begin > first) remaining[count++] = {first, begin};
            if (end < last) remaining[count++] = {end, last};
        }
    }
    if (count > mNativeWriteFailures.size())
    {
        mNativeRewriteMask = mTypeMask & (MAP_VERTEX | MAP_TEXCOORD0 | MAP_COLOR);
        mNativeWriteFailureCount = 0;
    }
    else
    {
        mNativeWriteFailureCount = count;
        std::copy_n(remaining.begin(), count, mNativeWriteFailures.begin());
    }
}

bool LLVertexBuffer::prepareNativeSharedWrite()
{
    if (!mNativeSharedVertexStorage || !mMetalBufferInitialized) return true;
    if (mVolumeShadow)
    {
        // Preserve untouched lanes before the first post-publication edit.
        // Subsequent flushes use the original lease and frame-fence checks.
        // The ordinary shadow was reserved before the initial fill, so a
        // partial write cannot fail here or overwrite an earlier reader.
        std::memcpy(mVolumeShadow, mMappedData, mSize);
        mMappedData = std::exchange(mVolumeShadow, nullptr);
        mNativeSharedVertexStorage = false;
        sMetalUploadStats.direct_shared_preserved_bytes += mSize;
        return true;
    }
    if (mMetalBuffer.use_count() == 1 &&
        gGL.frameFences().isComplete(mMetalBufferLastReadFrame)) return true;

    // A display-list/queued/GPU reader owns the previous bytes. Rotate before
    // returning a writable pointer, preserving untouched CPU-visible lanes.
    auto next = sFailNativeSharedReplacement ? std::shared_ptr<ALMetalBuffer>{}
        : take_completed_metal_buffer(mRetiredMetalBuffers);
    if (next && next->length() != mSize) next.reset();
    const bool recycled = static_cast<bool>(next);
    if (!next && !sFailNativeSharedReplacement)
        next = allocate_metal_buffer(mSize, bufferLabel(mLabel, " immediate shared vertices").c_str());
    std::string error;
    if (next && next->mappedBytes() && next->write(0, mMappedData, mSize, &error))
    {
        const bool leased = mMetalBuffer.use_count() > 1;
        mRetiredMetalBuffers.emplace_back(std::move(mMetalBuffer), mMetalBufferLastReadFrame);
        mMetalBuffer = std::move(next);
        mMappedData = static_cast<U8*>(mMetalBuffer->mappedBytes());
        mMetalBufferLastReadFrame = 0;
        mMetalBufferInitialized = false;
        sMetalUploadStats.direct_shared_preserved_bytes += mSize;
        if (leased) ++sMetalUploadStats.leased_orphans;
        if (recycled) ++sMetalUploadStats.recycled_generations;
        return true;
    }

    // Preserve later CPU edits and normal upload retry when a fresh native
    // generation is temporarily unavailable. Never write borrowed backing.
    U8* shadow = nullptr;
    if (sNativeStorage && !sFailNativeSharedShadow) sNativeStorage->allocate(mSize, shadow);
    if (!shadow) return false;
    std::memcpy(shadow, mMappedData, mSize);
    mMappedData = shadow;
    mNativeSharedVertexStorage = false;
    ++sMetalUploadStats.direct_shared_shadow_fallbacks;
    return true;
}
#endif

//----------------------------------------------------------------------------

// Mapping edits the CPU store and records which native store must publish.
// The explicit fresh immediate policy aliases shared native memory; its first
// later borrowed write rotates before returning a pointer. Other producers
// retain their established CPU shadows and partial publication.
U8* LLVertexBuffer::mapVertexBuffer(LLVertexBuffer::AttributeType type, U32 index, S32 count)
{
    LL_PROFILE_ZONE_SCOPED_CATEGORY_VERTEX;
    if (static_cast<U32>(type) >= TYPE_MAX || index > mNumVerts || !mMappedData) return nullptr;
    if (count == -1) count = mNumVerts - index;
    if (count < 0 || static_cast<U32>(count) > mNumVerts - index) return nullptr;
    if (count == 0)
    {
        // No writable range is declared: do not invalidate, rotate or publish.
        // Texture-index's strided lane can lie beyond the physical store at
        // the logical end; return a valid one-past pointer for that empty span.
        const U64 offset = static_cast<U64>(mOffsets[type]) + static_cast<U64>(sTypeSize[type]) * index;
        return mMappedData + llmin<U64>(offset, mSize);
    }
    _mapBuffer();
    touchContents();
#if LL_DARWIN
    const U32 begin = mOffsets[type] + sTypeSize[type] * index;
    const U32 width = type == TYPE_TEXTURE_INDEX ? sizeof(U32) : sTypeSize[type];
    const U32 end = begin + sTypeSize[type] * (count - 1) + width;
    if (!prepareNativeSharedWrite())
    {
        rejectNativeVertexWrite(begin, end);
        return nullptr;
    }
    completeNativeVertexWrite(begin, end);
#endif
    if (count > 0) mVerticesWritten = true;
#if LL_DARWIN
    // Texture index aliases the four-byte position.w lane. Its stride is
    // sixteen bytes, but the final lane must not extend past the position
    // plane (PPD-094), especially in a position-only allocation.
    markMetalDirty(false, begin, end);
#endif
    return mMappedData + mOffsets[type] + sTypeSize[type] * index;
}

U8* LLVertexBuffer::mapIndexBuffer(U32 index, S32 count)
{
    LL_PROFILE_ZONE_SCOPED_CATEGORY_VERTEX;
    if (index > mNumIndices || !mMappedIndexData) return nullptr;
    if (count == -1) count = mNumIndices - index;
    if (count < 0 || static_cast<U32>(count) > mNumIndices - index) return nullptr;
    _mapBuffer();
    touchContents();
    if (count > 0) mIndicesWritten = true;
#if LL_DARWIN
    // This mapping API exposes U16 striders. U32 setters below track their
    // own four-byte spans and retain their existing logical count contract.
    markMetalDirty(true, sizeof(U16) * index, sizeof(U16) * (index + count));
#endif
    return mMappedIndexData + sizeof(U16) * index;
}

// Inclusive byte range, as used by the retained whole/partial data setters.
void LLVertexBuffer::flush_vbo(GLenum target, U32 start, U32 end, void* data, U8* dst)
{
    if (end + 1 == start) return;
    touchContents();
    _mapBuffer();
#if LL_DARWIN
    if (target != GL_ELEMENT_ARRAY_BUFFER && mNativeSharedVertexStorage)
    {
        if (!prepareNativeSharedWrite())
        {
            rejectNativeVertexWrite(start, end + 1);
            LL_WARNS_ONCE("Metal") << "Could not preserve an immutable immediate vertex generation for writing" << LL_ENDL;
            return;
        }
        dst = mMappedData;
    }
#endif
    if (target == GL_ELEMENT_ARRAY_BUFFER)
        mIndicesWritten = true;
    else
        mVerticesWritten = true;
#if LL_DARWIN
    markMetalDirty(target == GL_ELEMENT_ARRAY_BUFFER, start, end + 1);
#endif
    LL_PROFILE_ZONE_NAMED_CATEGORY_VERTEX("vb memcpy");
    memcpy(dst + start, data, end - start + 1);
#if LL_DARWIN
    if (target != GL_ELEMENT_ARRAY_BUFFER) completeNativeVertexWrite(start, end + 1);
#endif
}

void LLVertexBuffer::unmapBuffer()
{
    flushBuffers();
}

void LLVertexBuffer::_mapBuffer()
{
    if (!mMapped)
    {
        mMapped = true;
        sMappedBuffers.push_back(this);
    }
}

void LLVertexBuffer::_unmapBuffer()
{
    if (!mMapped) return;
#if LL_DARWIN
    // Preserve the original Apple whole-store orphaning contract: only a
    // written or never-initialized store is published. An index-only edit
    // must leave vertex bytes/generation intact, and conversely. Failed
    // publication retains its dirty flag for flushBuffers to retry.
    const bool upload_vertices = mVerticesWritten || !mMetalBufferInitialized;
    const bool producer_write_failed = hasNativeVertexWriteFailure();
    bool vertices_uploaded = !producer_write_failed;
    if (mMappedData && upload_vertices && !producer_write_failed)
    {
        if (mNativeSharedVertexStorage)
        {
            // CPU setters already wrote the exact native SoA planes. Seal
            // publication instead of copying the store into itself again.
            vertices_uploaded = (!mVolumeShadow || sMetalDevice) &&
                mMetalBuffer && mMetalBuffer->mappedBytes() == mMappedData;
            if (vertices_uploaded)
            {
                mMetalBufferInitialized = true;
                ++sMetalUploadStats.direct_shared_publications;
                for (const auto& range : mMetalVertexDirtyRanges)
                    sMetalUploadStats.direct_shared_written_bytes += range.second - range.first;
            }
        }
        else if (sMetalDevice)
        {
            std::string error;
            vertices_uploaded = upload_metal_buffer(
                mMetalBuffer, mRetiredMetalBuffers, mMetalBufferInitialized,
                mMetalBufferLastReadFrame, mMetalVertexDirtyRanges, mMappedData, mSize, bufferLabel(mLabel, " vertex data").c_str(), error);
            if (!vertices_uploaded)
                LL_WARNS("Metal") << "Could not upload vertex data: " << error << LL_ENDL;
        }
        else
        {
            vertices_uploaded = false;
            LL_WARNS("Metal") << "Could not upload vertex data without a Metal device" << LL_ENDL;
        }
    }
    if (!producer_write_failed) mVerticesWritten = upload_vertices && !vertices_uploaded;
    if (vertices_uploaded) mMetalVertexDirtyRanges.clear();

    const bool upload_indices = mIndicesWritten || !mMetalIndicesInitialized;
    bool indices_uploaded = true;
    if (mMappedIndexData && upload_indices)
    {
        if (sMetalDevice)
        {
            std::string error;
            indices_uploaded = upload_metal_buffer(
                mMetalIndices, mRetiredMetalIndices, mMetalIndicesInitialized,
                mMetalIndicesLastReadFrame, mMetalIndexDirtyRanges, mMappedIndexData, mIndicesSize, bufferLabel(mLabel, " index data").c_str(), error);
            if (!indices_uploaded)
                LL_WARNS("Metal") << "Could not upload index data: " << error << LL_ENDL;
        }
        else
        {
            indices_uploaded = false;
            LL_WARNS("Metal") << "Could not upload index data without a Metal device" << LL_ENDL;
        }
    }
    mIndicesWritten = upload_indices && !indices_uploaded;
    if (indices_uploaded) mMetalIndexDirtyRanges.clear();

    const bool published_vertices = mMappedData && upload_vertices && vertices_uploaded;
    const bool published_indices = mMappedIndexData && upload_indices && indices_uploaded;
    if (published_vertices) ++mMetalVertexPublicationRevision;
    if (published_indices) ++mMetalIndexPublicationRevision;
    // A failed half leaves its dirty state for the established retry. Do not
    // advertise a complete tuple merely because the other store succeeded.
    if ((published_vertices || published_indices) &&
        !mVerticesWritten && !mIndicesWritten && !producer_write_failed)
        mNativePublication.didPublish();
#endif
}

//----------------------------------------------------------------------------

template <class T,LLVertexBuffer::AttributeType type> struct VertexBufferStrider
{
    typedef LLStrider<T> strider_t;
    static bool get(LLVertexBuffer& vbo,
                    strider_t& strider,
                    S32 index, S32 count)
    {
        if constexpr (type == LLVertexBuffer::TYPE_INDEX)
        {
            U8* ptr = vbo.mapIndexBuffer(index, count);

            if (ptr == NULL)
            {
                LL_WARNS() << "mapIndexBuffer failed!" << LL_ENDL;
                return false;
            }

            strider = (T*)ptr;
            strider.setStride(0);
            return true;
        }
        else if (vbo.hasDataType(type))
        {
            U32 stride = LLVertexBuffer::sTypeSize[type];

            U8* ptr = vbo.mapVertexBuffer(type, index, count);

            if (ptr == NULL)
            {
                LL_WARNS() << "mapVertexBuffer failed!" << LL_ENDL;
                return false;
            }

            strider = (T*)ptr;
            strider.setStride(stride);
            return true;
        }
        else
        {
            LL_ERRS() << "VertexBufferStrider could not find valid vertex data." << LL_ENDL;
        }
        return false;
    }
};

bool LLVertexBuffer::getVertexStrider(LLStrider<LLVector3>& strider, U32 index, S32 count)
{
    return VertexBufferStrider<LLVector3,TYPE_VERTEX>::get(*this, strider, index, count);
}
bool LLVertexBuffer::getVertexStrider(LLStrider<LLVector4a>& strider, U32 index, S32 count)
{
    return VertexBufferStrider<LLVector4a,TYPE_VERTEX>::get(*this, strider, index, count);
}
bool LLVertexBuffer::getIndexStrider(LLStrider<U16>& strider, U32 index, S32 count)
{
    llassert(mIndicesStride == 2); // cannot access 32-bit indices with U16 strider
    llassert(mIndicesType == GL_UNSIGNED_SHORT);
    return VertexBufferStrider<U16,TYPE_INDEX>::get(*this, strider, index, count);
}
bool LLVertexBuffer::getTexCoord0Strider(LLStrider<LLVector2>& strider, U32 index, S32 count)
{
    return VertexBufferStrider<LLVector2,TYPE_TEXCOORD0>::get(*this, strider, index, count);
}
bool LLVertexBuffer::getTexCoord1Strider(LLStrider<LLVector2>& strider, U32 index, S32 count)
{
    return VertexBufferStrider<LLVector2,TYPE_TEXCOORD1>::get(*this, strider, index, count);
}
bool LLVertexBuffer::getTexCoord2Strider(LLStrider<LLVector2>& strider, U32 index, S32 count)
{
    return VertexBufferStrider<LLVector2,TYPE_TEXCOORD2>::get(*this, strider, index, count);
}
bool LLVertexBuffer::getNormalStrider(LLStrider<LLVector3>& strider, U32 index, S32 count)
{
    return VertexBufferStrider<LLVector3,TYPE_NORMAL>::get(*this, strider, index, count);
}
bool LLVertexBuffer::getNormalStrider(LLStrider<LLVector4a>& strider, U32 index, S32 count)
{
    return VertexBufferStrider<LLVector4a, TYPE_NORMAL>::get(*this, strider, index, count);
}
bool LLVertexBuffer::getTangentStrider(LLStrider<LLVector3>& strider, U32 index, S32 count)
{
    return VertexBufferStrider<LLVector3,TYPE_TANGENT>::get(*this, strider, index, count);
}
bool LLVertexBuffer::getTangentStrider(LLStrider<LLVector4a>& strider, U32 index, S32 count)
{
    return VertexBufferStrider<LLVector4a,TYPE_TANGENT>::get(*this, strider, index, count);
}
bool LLVertexBuffer::getColorStrider(LLStrider<LLColor4U>& strider, U32 index, S32 count)
{
    return VertexBufferStrider<LLColor4U,TYPE_COLOR>::get(*this, strider, index, count);
}
bool LLVertexBuffer::getEmissiveStrider(LLStrider<LLColor4U>& strider, U32 index, S32 count)
{
    return VertexBufferStrider<LLColor4U,TYPE_EMISSIVE>::get(*this, strider, index, count);
}
bool LLVertexBuffer::getWeightStrider(LLStrider<F32>& strider, U32 index, S32 count)
{
    return VertexBufferStrider<F32,TYPE_WEIGHT>::get(*this, strider, index, count);
}

bool LLVertexBuffer::getWeight4Strider(LLStrider<LLVector4>& strider, U32 index, S32 count)
{
    return VertexBufferStrider<LLVector4,TYPE_WEIGHT4>::get(*this, strider, index, count);
}

bool LLVertexBuffer::getClothWeightStrider(LLStrider<LLVector4>& strider, U32 index, S32 count)
{
    return VertexBufferStrider<LLVector4,TYPE_CLOTHWEIGHT>::get(*this, strider, index, count);
}

//----------------------------------------------------------------------------


// Publish pending native stores. Shader layout and resource bindings belong
// to the typed native draw/capture that consumes this buffer.
void LLVertexBuffer::setBuffer()
{
    if (mMapped)
    {
        LL_WARNS_ONCE() << "Missing call to unmapBuffer or flushBuffers" << LL_ENDL;
        _unmapBuffer();
    }
}

#if LL_DARWIN
bool LLVertexBuffer::prepareMetalBuffers(bool require_indices)
{
    setBuffer();
    return hasPublishedMetalVertexBuffer() &&
        (!require_indices || hasPublishedMetalIndexBuffer());
}
#endif

void LLVertexBuffer::setPositionData(const LLVector4a* data)
{
    flush_vbo(GL_ARRAY_BUFFER, 0, sizeof(LLVector4a) * getNumVerts()-1, (U8*) data, mMappedData);
}

void LLVertexBuffer::setTexCoord0Data(const LLVector2* data)
{
    flush_vbo(GL_ARRAY_BUFFER, mOffsets[TYPE_TEXCOORD0], mOffsets[TYPE_TEXCOORD0] + sTypeSize[TYPE_TEXCOORD0] * getNumVerts() - 1, (U8*)data, mMappedData);
}

void LLVertexBuffer::setTexCoord1Data(const LLVector2* data)
{
    flush_vbo(GL_ARRAY_BUFFER, mOffsets[TYPE_TEXCOORD1], mOffsets[TYPE_TEXCOORD1] + sTypeSize[TYPE_TEXCOORD1] * getNumVerts() - 1, (U8*)data, mMappedData);
}

void LLVertexBuffer::setColorData(const LLColor4U* data)
{
    flush_vbo(GL_ARRAY_BUFFER, mOffsets[TYPE_COLOR], mOffsets[TYPE_COLOR] + sTypeSize[TYPE_COLOR] * getNumVerts() - 1, (U8*) data, mMappedData);
}

void LLVertexBuffer::setNormalData(const LLVector4a* data)
{
    flush_vbo(GL_ARRAY_BUFFER, mOffsets[TYPE_NORMAL], mOffsets[TYPE_NORMAL] + sTypeSize[TYPE_NORMAL] * getNumVerts() - 1, (U8*) data, mMappedData);
}

void LLVertexBuffer::setTangentData(const LLVector4a* data)
{
    flush_vbo(GL_ARRAY_BUFFER, mOffsets[TYPE_TANGENT], mOffsets[TYPE_TANGENT] + sTypeSize[TYPE_TANGENT] * getNumVerts() - 1, (U8*) data, mMappedData);
}

void LLVertexBuffer::setWeight4Data(const LLVector4a* data)
{
    flush_vbo(GL_ARRAY_BUFFER, mOffsets[TYPE_WEIGHT4], mOffsets[TYPE_WEIGHT4] + sTypeSize[TYPE_WEIGHT4] * getNumVerts() - 1, (U8*) data, mMappedData);
}

void LLVertexBuffer::setJointData(const U64* data)
{
    flush_vbo(GL_ARRAY_BUFFER, mOffsets[TYPE_JOINT], mOffsets[TYPE_JOINT] + sTypeSize[TYPE_JOINT] * getNumVerts() - 1, (U8*) data, mMappedData);
}

void LLVertexBuffer::setIndexData(const U16* data)
{
    flush_vbo(GL_ELEMENT_ARRAY_BUFFER, 0, sizeof(U16) * getNumIndices() - 1, (U8*) data, mMappedIndexData);
}

void LLVertexBuffer::setIndexData(const U32* data)
{
    if (mIndicesType != GL_UNSIGNED_INT)
    { // HACK -- vertex buffers are initialized as 16-bit indices, but can be switched to 32-bit indices
        mIndicesType = GL_UNSIGNED_INT;
        mIndicesStride = 4;
        mNumIndices /= 2;
    }
    flush_vbo(GL_ELEMENT_ARRAY_BUFFER, 0, sizeof(U32) * getNumIndices() - 1, (U8*)data, mMappedIndexData);
}

void LLVertexBuffer::setPositionData(const LLVector4a* data, U32 offset, U32 count)
{
    flush_vbo(GL_ARRAY_BUFFER, offset * sizeof(LLVector4a), (offset + count) * sizeof(LLVector4a) - 1, (U8*)data, mMappedData);
}

void LLVertexBuffer::setNormalData(const LLVector4a* data, U32 offset, U32 count)
{
    flush_vbo(GL_ARRAY_BUFFER, mOffsets[TYPE_NORMAL] + offset * sTypeSize[TYPE_NORMAL], mOffsets[TYPE_NORMAL] + (offset + count) * sTypeSize[TYPE_NORMAL] - 1, (U8*)data, mMappedData);
}

void LLVertexBuffer::setTexCoord0Data(const LLVector2* data, U32 offset, U32 count)
{
    flush_vbo(GL_ARRAY_BUFFER, mOffsets[TYPE_TEXCOORD0] + offset * sTypeSize[TYPE_TEXCOORD0], mOffsets[TYPE_TEXCOORD0] + (offset + count) * sTypeSize[TYPE_TEXCOORD0] - 1, (U8*)data, mMappedData);
}

void LLVertexBuffer::setTexCoord1Data(const LLVector2* data, U32 offset, U32 count)
{
    flush_vbo(GL_ARRAY_BUFFER, mOffsets[TYPE_TEXCOORD1] + offset * sTypeSize[TYPE_TEXCOORD1], mOffsets[TYPE_TEXCOORD1] + (offset + count) * sTypeSize[TYPE_TEXCOORD1] - 1, (U8*)data, mMappedData);
}

void LLVertexBuffer::setColorData(const LLColor4U* data, U32 offset, U32 count)
{
    flush_vbo(GL_ARRAY_BUFFER, mOffsets[TYPE_COLOR] + offset * sTypeSize[TYPE_COLOR], mOffsets[TYPE_COLOR] + (offset + count) * sTypeSize[TYPE_COLOR] - 1, (U8*)data, mMappedData);
}

void LLVertexBuffer::setTangentData(const LLVector4a* data, U32 offset, U32 count)
{
    flush_vbo(GL_ARRAY_BUFFER, mOffsets[TYPE_TANGENT] + offset * sTypeSize[TYPE_TANGENT], mOffsets[TYPE_TANGENT] + (offset + count) * sTypeSize[TYPE_TANGENT] - 1, (U8*)data, mMappedData);
}

void LLVertexBuffer::setWeight4Data(const LLVector4a* data, U32 offset, U32 count)
{
    flush_vbo(GL_ARRAY_BUFFER, mOffsets[TYPE_WEIGHT4] + offset * sTypeSize[TYPE_WEIGHT4], mOffsets[TYPE_WEIGHT4] + (offset + count) * sTypeSize[TYPE_WEIGHT4] - 1, (U8*)data, mMappedData);
}

void LLVertexBuffer::setJointData(const U64* data, U32 offset, U32 count)
{
    flush_vbo(GL_ARRAY_BUFFER, mOffsets[TYPE_JOINT] + offset * sTypeSize[TYPE_JOINT], mOffsets[TYPE_JOINT] + (offset + count) * sTypeSize[TYPE_JOINT] - 1, (U8*)data, mMappedData);
}

void LLVertexBuffer::setIndexData(const U16* data, U32 offset, U32 count)
{
    flush_vbo(GL_ELEMENT_ARRAY_BUFFER, offset * sizeof(U16), (offset + count) * sizeof(U16) - 1, (U8*)data, mMappedIndexData);
}

void LLVertexBuffer::setIndexData(const U32* data, U32 offset, U32 count)
{
    if (mIndicesType != GL_UNSIGNED_INT)
    { // HACK -- vertex buffers are initialized as 16-bit indices, but can be switched to 32-bit indices
        mIndicesType = GL_UNSIGNED_INT;
        mIndicesStride = 4;
        mNumIndices /= 2;
    }
    flush_vbo(GL_ELEMENT_ARRAY_BUFFER, offset * sizeof(U32), (offset + count) * sizeof(U32) - 1, (U8*)data, mMappedIndexData);
}




