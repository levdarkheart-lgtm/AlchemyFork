/**
 * @file llvertexbuffer.h
 * @brief LLVertexBuffer wrapper for OpengGL vertex buffer objects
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

#ifndef LL_LLVERTEXBUFFER_H
#define LL_LLVERTEXBUFFER_H

#include "llgl.h"
#include "v2math.h"
#include "v3math.h"
#include "v4math.h"
#include "v4coloru.h"
#include "llstrider.h"
#include "llrender.h"
#include "lltrace.h"
#include <set>
#include <vector>
#include <list>
#include <memory>
#include <string>
#include <utility>
#include <array>
#include "llmatrix4a.h"
#include "alnativepublication.h"

//============================================================================
// NOTES
// Threading:
//  All constructors should take an 'create' paramater which should only be
//  'true' when called from the main thread. Otherwise createGLBuffer() will
//  be called as soon as getVertexPointer(), etc is called (which MUST ONLY be
//  called from the main (i.e OpenGL) thread)


//============================================================================
// base class
class LLPrivateMemoryPool;
class LLVertexBuffer;
#if LL_DARWIN
class ALMetalBuffer;
class ALMetalDevice;
#endif

class LLVertexBufferData
{
public:
    LLVertexBufferData();
    LLVertexBufferData(LLVertexBuffer* buffer, U8 mode, U32 count,
                       LLImageGL* tex_image, bool texture_bound,
                       const ALSamplerDesc& sampler_desc,
                       const LLMatrix4a& model_view, const LLMatrix4a& projection,
                       const LLMatrix4a& texture0);
    void drawWithMatrix();
    void draw();
    LLPointer<LLVertexBuffer> mVB;
    U8 mMode;
    U32 mCount;
    // Retain the logical image and immutable sampling descriptor so native
    // replay survives texture and sampler-cache lifetime changes without
    // reverse-looking up API handles.
    LLPointer<LLThreadSafeRefCount> mTexImageOwner;
    LLImageGL* mTexImage = nullptr;
    // Native-only images have no physical GL name. Keep the logical sampled
    // state separately so a retained font batch still selects the textured
    // Metal shader instead of replaying as a solid vertex-colour rectangle.
    bool mTextureBound = false;
    ALSamplerDesc mSamplerDesc;
    LLMatrix4a mProjection;
    LLMatrix4a mModelView;
    LLMatrix4a mTexture0;
};
typedef std::list<LLVertexBufferData> buffer_data_list_t;

class LLVertexBuffer final : public LLRefCount
{
public:
    LLVertexBuffer(const LLVertexBuffer& rhs) = delete;
    const LLVertexBuffer& operator=(const LLVertexBuffer& rhs) = delete;

    static void initClass(LLWindow* window);
    static void cleanupClass();
#if LL_DARWIN
    static void setMetalDevice(ALMetalDevice* device);
    // The production Darwin viewer owns ordinary geometry in Metal. Keep this
    // policy independent from gGLManager.mIsDisabled so renderer-side feature
    // selection remains live while duplicate GL buffer ownership is removed.
    static void setMetalBufferAuthority(bool enabled) noexcept;
    static bool isMetalBufferAuthority() noexcept;
#endif
    static void drawArrays(U32 mode, const std::vector<LLVector3>& pos);
    static void drawElements(U32 mode, const LLVector4a* pos, const LLVector2* tc, U32 num_indices, const U16* indicesp);

    static void unbind(); // Native draws bind their own resources explicitly.

    //get the size of a vertex with the given typemask
    static U32 calcVertexSize(const U32& typemask);

    //get the size of a buffer with the given typemask and vertex count
    //fill offsets with the offset of each vertex component array into the buffer
    // indexed by the following enum
    static U32 calcOffsets(const U32& typemask, U32* offsets, U32 num_vertices);

    // flush any pending mapped buffers
    static void flushBuffers();

    //WARNING -- when updating these enums you MUST
    // 1 - update LLVertexBuffer::sTypeSize
    // 2 - update LLVertexBuffer::vb_type_name
    // 3 - add a strider accessor
    // 6 - modify LLViewerShaderMgr::mReservedAttribs

    // clang-format off
    enum AttributeType {                      // Shader attribute name, set in LLShaderMgr::initAttribsAndUniforms()
        TYPE_VERTEX = 0,        //  "position"
        TYPE_NORMAL,            //  "normal"
        TYPE_TEXCOORD0,         //  "texcoord0"
        TYPE_TEXCOORD1,         //  "texcoord1"
        TYPE_TEXCOORD2,         //  "texcoord2"
        TYPE_TEXCOORD3,         //  "texcoord3"
        TYPE_COLOR,             //  "diffuse_color"
        TYPE_EMISSIVE,          //  "emissive"
        TYPE_TANGENT,           //  "tangent"
        TYPE_WEIGHT,            //  "weight"
        TYPE_WEIGHT4,           //  "weight4"
        TYPE_CLOTHWEIGHT,       //  "clothing"
        TYPE_JOINT,             //  "joint"
        TYPE_TEXTURE_INDEX,     //  "texture_index"
        TYPE_MAX,   // TYPE_MAX is the size/boundary marker for attributes that go in the vertex buffer
        TYPE_INDEX, // TYPE_INDEX is beyond _MAX because it lives in a separate (index) buffer
    };
    // clang-format on

    enum {
        MAP_VERTEX = (1<<TYPE_VERTEX),
        MAP_NORMAL = (1<<TYPE_NORMAL),
        MAP_TEXCOORD0 = (1<<TYPE_TEXCOORD0),
        MAP_TEXCOORD1 = (1<<TYPE_TEXCOORD1),
        MAP_TEXCOORD2 = (1<<TYPE_TEXCOORD2),
        MAP_TEXCOORD3 = (1<<TYPE_TEXCOORD3),
        MAP_COLOR = (1<<TYPE_COLOR),
        MAP_EMISSIVE = (1<<TYPE_EMISSIVE),
        MAP_TANGENT = (1<<TYPE_TANGENT),
        MAP_WEIGHT = (1<<TYPE_WEIGHT),
        MAP_WEIGHT4 = (1<<TYPE_WEIGHT4),
        MAP_CLOTHWEIGHT = (1<<TYPE_CLOTHWEIGHT),
        MAP_JOINT = (1<<TYPE_JOINT),
        MAP_TEXTURE_INDEX = (1<<TYPE_TEXTURE_INDEX),
    };

protected:
    friend class LLRender;

    ~LLVertexBuffer(); // use unref()

    void    genBuffer(U32 size);
    void    genIndices(U32 size);
    bool    createGLBuffer(U32 size, bool volume_fill = false);
    bool    createGLIndices(U32 size);
    void    destroyGLBuffer();
    void    destroyGLIndices();
    bool    updateNumVerts(U32 nverts, bool volume_fill = false);
    bool    updateNumIndices(U32 nindices);

public:
    LLVertexBuffer(U32 typemask);

    // allocate buffer
    bool    allocateBuffer(U32 nverts, U32 nindices);
    // A new volume batch fills every consumed attribute before publication.
    // Later edits fall back to the ordinary CPU shadow and generation rules.
    bool allocateVolumeBuffer(U32 nverts, U32 nindices);
    // Fresh, nonindexed immediate/UI producer only. Its normal CPU layout is
    // written directly into shared native storage. Small backing stores are
    // reused only after CPU leases, frames and actual native uses retire;
    // unsupported/unavailable cases retain CPU-shadow publication.
    bool allocateNativeSharedBuffer(U32 nverts);

    // map for data access (see also getFooStrider below)
    U8*     mapVertexBuffer(AttributeType type, U32 index, S32 count = -1);
    U8*     mapIndexBuffer(U32 index, S32 count = -1);

    // synonym for flushBuffers
    void    unmapBuffer();

    // Publish any pending native stores before a typed capture consumes them.
    void    setBuffer();

    // Only call each getVertexPointer, etc, once before calling unmapBuffer()
    // call unmapBuffer() after calls to getXXXStrider() before any calls to setBuffer()
    // example:
    //   vb->getVertexBuffer(verts);
    //   vb->getNormalStrider(norms);
    //   setVertsNorms(verts, norms);
    //   vb->unmapBuffer();
    bool getVertexStrider(LLStrider<LLVector3>& strider, U32 index=0, S32 count = -1);
    bool getVertexStrider(LLStrider<LLVector4a>& strider, U32 index=0, S32 count = -1);
    bool getIndexStrider(LLStrider<U16>& strider, U32 index=0, S32 count = -1);
    bool getTexCoord0Strider(LLStrider<LLVector2>& strider, U32 index=0, S32 count = -1);
    bool getTexCoord1Strider(LLStrider<LLVector2>& strider, U32 index=0, S32 count = -1);
    bool getTexCoord2Strider(LLStrider<LLVector2>& strider, U32 index=0, S32 count = -1);
    bool getNormalStrider(LLStrider<LLVector3>& strider, U32 index=0, S32 count = -1);
    bool getNormalStrider(LLStrider<LLVector4a>& strider, U32 index = 0, S32 count = -1);
    bool getTangentStrider(LLStrider<LLVector3>& strider, U32 index=0, S32 count = -1);
    bool getTangentStrider(LLStrider<LLVector4a>& strider, U32 index=0, S32 count = -1);
    bool getColorStrider(LLStrider<LLColor4U>& strider, U32 index=0, S32 count = -1);
    bool getEmissiveStrider(LLStrider<LLColor4U>& strider, U32 index=0, S32 count = -1);
    bool getWeightStrider(LLStrider<F32>& strider, U32 index=0, S32 count = -1);
    bool getWeight4Strider(LLStrider<LLVector4>& strider, U32 index=0, S32 count = -1);
    bool getClothWeightStrider(LLStrider<LLVector4>& strider, U32 index=0, S32 count = -1);

    void setPositionData(const LLVector4a* data);
    void setNormalData(const LLVector4a* data);
    void setTangentData(const LLVector4a* data);
    void setWeight4Data(const LLVector4a* data);
    void setJointData(const U64* data);
    void setTexCoord0Data(const LLVector2* data);
    void setTexCoord1Data(const LLVector2* data);
    void setColorData(const LLColor4U* data);
    void setIndexData(const U16* data);
    void setIndexData(const U32* data);

    void setPositionData(const LLVector4a* data, U32 offset, U32 count);
    void setNormalData(const LLVector4a* data, U32 offset, U32 count);
    void setTangentData(const LLVector4a* data, U32 offset, U32 count);
    void setWeight4Data(const LLVector4a* data, U32 offset, U32 count);
    void setJointData(const U64* data, U32 offset, U32 count);
    void setTexCoord0Data(const LLVector2* data, U32 offset, U32 count);
    void setTexCoord1Data(const LLVector2* data, U32 offset, U32 count);
    void setColorData(const LLColor4U* data, U32 offset, U32 count);
    void setIndexData(const U16* data, U32 offset, U32 count);
    void setIndexData(const U32* data, U32 offset, U32 count);


    U32 getNumVerts() const                 { return mNumVerts; }
    U32 getNumIndices() const               { return mNumIndices; }

    struct DrawRange
    {
        U32 first_vertex;
        U32 vertex_count;
        U32 first_index;
        U32 index_count;
    };

    // Appending requires adjacent vertex and index spans in this same buffer.
    // Check actual allocation bounds, independently of optional debug checks.
    bool canAppendRange(const DrawRange& current,
                        const LLVertexBuffer& next_buffer,
                        const DrawRange& next) const noexcept;

    U32 getTypeMask() const                 { return mTypeMask; }
    bool hasDataType(AttributeType type) const { return ((1 << type) & getTypeMask()); }
    U32 getSize() const                     { return mSize; }
    U32 getIndicesSize() const              { return mIndicesSize; }
    U32 getIndexStride() const              { return mIndicesStride; }
    U8* getMappedData() const               { return mMappedData; }
    U8* getMappedIndices() const            { return mMappedIndexData; }
    U32 getOffset(AttributeType type) const { return mOffsets[type]; }

#if LL_DARWIN
    // Retry this buffer's queued stores before capturing native handles.
    // Nonindexed draws require only the current vertex store.
    bool prepareMetalBuffers(bool require_indices);
    struct MetalUploadStats
    {
        U64 full_uploads = 0, partial_uploads = 0, uploaded_bytes = 0;
        U64 recycled_generations = 0, leased_orphans = 0;
        U64 direct_shared_allocations = 0, direct_shared_publications = 0;
        U64 direct_shared_written_bytes = 0, direct_shared_preserved_bytes = 0;
        U64 direct_shared_shadow_fallbacks = 0;
        U64 direct_shared_write_failures = 0;
    };
    // Cumulative render-owner counters, for complete publication benchmarks.
    static MetalUploadStats metalUploadStats() noexcept;
    ALNativePublication::Signal& nativePublication() noexcept { return mNativePublication; }
    const ALNativePublication::Signal& nativePublication() const noexcept { return mNativePublication; }
    U64 getMetalVertexPublicationRevision() const noexcept { return mMetalVertexPublicationRevision; }
    U64 getMetalIndexPublicationRevision() const noexcept { return mMetalIndexPublicationRevision; }
    bool usesNativeSharedVertexStorage() const noexcept { return mNativeSharedVertexStorage; }
    // Lost producer bytes require an actual producer rewrite, unlike a
    // completed CPU write whose native upload can retry automatically.
    bool hasNativeVertexWriteFailure() const noexcept
    { return mNativeWriteFailureCount != 0 || mNativeRewriteMask != 0; }
    class ScopedNativeSharedWriteAllocationFailure final
    {
    public:
        // Contained owner-thread allocator fault injection; never a setting.
        ScopedNativeSharedWriteAllocationFailure(bool native_replacement, bool cpu_shadow);
        ~ScopedNativeSharedWriteAllocationFailure();
        ScopedNativeSharedWriteAllocationFailure(const ScopedNativeSharedWriteAllocationFailure&) = delete;
        ScopedNativeSharedWriteAllocationFailure& operator=(const ScopedNativeSharedWriteAllocationFailure&) = delete;
    private:
        bool mPreviousNative, mPreviousShadow;
    };
    ALMetalBuffer* getMetalVertexBuffer() const noexcept;
    ALMetalBuffer* getMetalIndexBuffer() const noexcept;
    // Acquire on the render owner after prepareMetalBuffers. Retain the lease
    // through queued preparation and native command completion; a live lease
    // prevents the backing generation from being reused for later CPU writes.
    std::shared_ptr<const ALMetalBuffer> getMetalVertexBufferLease() const noexcept;
    std::shared_ptr<const ALMetalBuffer> getMetalIndexBufferLease() const noexcept;
    // Raw getters above also expose allocated/prior generations to resource
    // owners. New draws require the corresponding current CPU store published.
    bool hasPublishedMetalVertexBuffer() const noexcept
    {
        return mMetalBuffer && mMetalBufferInitialized && !mVerticesWritten &&
            !hasNativeVertexWriteFailure();
    }
    bool hasPublishedMetalIndexBuffer() const noexcept
    {
        return mMetalIndices && mMetalIndicesInitialized && !mIndicesWritten;
    }
#endif

    // What the buffer holds, as a value no buffer has held before: taken whenever its stores are allocated, mapped for
    // writing or written. A pass that keeps what it drew tells by it whether the geometry it drew is as it was.
    U64 getContentStamp() const             { return mContentStamp; }

    // Typed native world captures own world draws. These entry points admit
    // supported draws into the current UI capture without ambient GL state.
    void draw(U32 mode, U32 count, U32 indices_offset) const;
    void drawArrays(U32 mode, U32 offset, U32 count) const;
    void drawRange(U32 mode, U32 start, U32 end, U32 count, U32 indices_offset) const;

    // Retained spelling for callers whose matrix state is already current.
    void drawRangeFast(U32 mode, U32 start, U32 end, U32 count, U32 indices_offset) const;

    // Always check allocation bounds; gDebugGL additionally diagnoses failures.
    bool validateRange(U32 start, U32 end, U32 count, U32 offset) const;

    // Annotate the native stores and subsequent publication generations.
    // Empty/null clears the diagnostic label; no GPU work is submitted.
    void setLabel(const char* label);

    bool clone(LLVertexBuffer& target) const;

protected:
    U32     mNumVerts = 0;      // Number of vertices allocated
    U32     mNumIndices = 0;    // Number of indices allocated
    std::string mLabel = "Alchemy";
    U32     mIndicesType = GL_UNSIGNED_SHORT; // type of indices in index buffer
    U32     mIndicesStride = 2;     // size of each index in bytes
    U32     mOffsets[TYPE_MAX]; // byte offsets into mMappedData of each attribute

    U8* mMappedData = nullptr;  // pointer to currently mapped data (NULL if unmapped)
    U8* mMappedIndexData = nullptr; // pointer to currently mapped indices (NULL if unmapped)

    U32     mTypeMask = 0;      // bitmask of present vertex attributes

    U32     mSize = 0;          // size in bytes of mMappedData
    U32     mIndicesSize = 0;   // size in bytes of mMappedIndexData

#if LL_DARWIN
    std::shared_ptr<ALMetalBuffer> mMetalBuffer;
    std::shared_ptr<ALMetalBuffer> mMetalIndices;
    ALNativePublication::Signal mNativePublication;
    U64 mMetalVertexPublicationRevision = 0;
    U64 mMetalIndexPublicationRevision = 0;
    // Reserved CPU shadow while a fresh volume aliases its Metal store.
    // No remap may depend on allocating memory after handing out striders.
    U8* mVolumeShadow = nullptr;
    bool mNativeSharedVertexStorage = false;
    U64 mImmediatePoolEpoch = 0;
    // Failure bookkeeping must not allocate while recording an OOM. If many
    // disjoint failures exceed this bound, require complete attribute rewrites.
    std::array<std::pair<U32, U32>, 4> mNativeWriteFailures{};
    U32 mNativeWriteFailureCount = 0;
    U32 mNativeRewriteMask = 0;
    void rejectNativeVertexWrite(U32 begin, U32 end) noexcept;
    void completeNativeVertexWrite(U32 begin, U32 end) noexcept;
    bool prepareNativeSharedWrite();
    // glBufferData gave an existing GL name a fresh backing store: draws
    // already queued kept the old bytes while later draws saw the new ones.
    // Metal shared buffers do not orphan on a CPU write, so retain the old
    // generations until the logical frame that may read them has completed.
    using MetalBufferGeneration =
        std::pair<std::shared_ptr<ALMetalBuffer>, U32>;
    std::vector<MetalBufferGeneration> mRetiredMetalBuffers;
    std::vector<MetalBufferGeneration> mRetiredMetalIndices;
    bool mMetalBufferInitialized = false;
    bool mMetalIndicesInitialized = false;
    mutable U32 mMetalBufferLastReadFrame = 0;
    mutable U32 mMetalIndicesLastReadFrame = 0;
    using MetalDirtyRange = std::pair<U32, U32>; // [begin,end)
    std::vector<MetalDirtyRange> mMetalVertexDirtyRanges, mMetalIndexDirtyRanges;
    void markMetalDirty(bool indices, U32 begin, U32 end);
#endif

private:
    // DEPRECATED
    // These function signatures are deprecated, but for some reason
    // there are classes in an external package that depend on LLVertexBuffer

    // TODO: move these classes into viewer repository
    friend class LLNavShapeVBOManager;
    friend class LLNavMeshVBOManager;

    void flush_vbo(GLenum target, U32 start, U32 end, void* data, U8* dst);

    LLVertexBuffer(U32 typemask, U32 usage)
        : LLVertexBuffer(typemask)
    {}

    bool    allocateBuffer(S32 nverts, S32 nindices, bool create) { return allocateBuffer(nverts, nindices); }

    // actually unmap buffer
    void _unmapBuffer();

    // add to set of mapped buffers
    void _mapBuffer();
    bool mMapped = false;

    // The contents changed, or may have: a new stamp.
    void touchContents();
    U64 mContentStamp = 0;

    // Whether either CPU shadow holds an unpublished native store. These stay
    // independent of the per-store initialized flags so failed updates retry
    // without inventing another CPU write or republishing the other store.
    bool mVerticesWritten = false;
    bool mIndicesWritten = false;

public:

    static U64 getBytesAllocated();
    static const U32 sTypeSize[TYPE_MAX];
    static U32 sVertexCount;
};

#define LL_LABEL_VERTEX_BUFFER(buf, name) (buf)->setLabel(name)


#endif // LL_LLVERTEXBUFFER_H
