/**
 * @file alnative_vertex_publication_test.cpp
 * @brief Fresh immediate shared stores preserve native/CPU layout and readers.
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Copyright (C) 2026, Alchemy Viewer Project
 * Licensed under the GNU Lesser General Public License version 2.1 only.
 * $/LicenseInfo$
 */
#include "linden_common.h"
#include "../alrendercapabilities.h"
#include "../llgl.h"
#include "../llimagegl.h"
#include "../llrender.h"
#include "../llvertexbuffer.h"
#include "../../almetal/almetaldevice.h"
#include "../../almetal/almetalresource.h"
#include <catch2/catch_test_macros.hpp>
#include <array>
#include <cstring>
#include <vector>

namespace
{
constexpr U32 layout = LLVertexBuffer::MAP_VERTEX | LLVertexBuffer::MAP_COLOR |
                       LLVertexBuffer::MAP_TEXCOORD0 | LLVertexBuffer::MAP_TEXTURE_INDEX;
const LLColor4U red(255, 0, 0, 255), green(0, 255, 0, 255), blue(0, 0, 255, 255);

struct Fixture
{
    std::string error;
    std::unique_ptr<ALMetalDevice> device;
    ALRenderCapabilities old_capabilities = gRenderCapabilities;
    ALMetalDevice* old_device = LLImageGL::getMetalDevice();
    bool old_authority = LLVertexBuffer::isMetalBufferAuthority();
    Fixture(ALMetalResourcePlanMode mode = ALMetalResourcePlanMode::automatic)
    {
        REQUIRE_FALSE(gGLManager.mInited);
        device = ALMetalDevice::create(&error, mode); INFO(error); REQUIRE(device);
        gRenderCapabilities.initializeMetal(device->info());
        LLVertexBuffer::setMetalDevice(device.get());
        LLVertexBuffer::setMetalBufferAuthority(true);
        LLVertexBuffer::initClass(nullptr);
        gGL.frameFences().release();
    }
    ~Fixture()
    {
        gGL.frameFences().release();
        LLVertexBuffer::flushBuffers();
        LLVertexBuffer::cleanupClass();
        LLVertexBuffer::setMetalDevice(old_device);
        LLVertexBuffer::setMetalBufferAuthority(old_authority);
        gRenderCapabilities = old_capabilities;
    }
    LLPointer<LLVertexBuffer> fresh(U32 mask = layout, U32 count = 4)
    {
        LLPointer<LLVertexBuffer> result = new LLVertexBuffer(mask);
        REQUIRE(result->allocateNativeSharedBuffer(count));
        return result;
    }
    static void fill(LLVertexBuffer& buffer)
    {
        const std::array<LLVector4a, 4> positions{{
            LLVector4a(-1.f, -1.f, 0.f, 0.f), LLVector4a(1.f, -1.f, 0.f, 0.f),
            LLVector4a(-1.f, 1.f, 0.f, 0.f), LLVector4a(1.f, 1.f, 0.f, 0.f)}};
        const std::array<LLVector2, 4> uv{{
            LLVector2(0.f, 0.f), LLVector2(1.f, 0.f), LLVector2(0.f, 1.f), LLVector2(1.f, 1.f)}};
        const std::array<LLColor4U, 4> colors{{red, red, red, red}};
        buffer.setPositionData(positions.data());
        if (buffer.hasDataType(LLVertexBuffer::TYPE_TEXCOORD0)) buffer.setTexCoord0Data(uv.data());
        if (buffer.hasDataType(LLVertexBuffer::TYPE_COLOR)) buffer.setColorData(colors.data());
        buffer.unmapBuffer();
    }
    std::vector<U8> bytes(const ALMetalBuffer& buffer)
    {
        std::vector<U8> result(buffer.length());
        REQUIRE(buffer.read(0, result.data(), result.size(), &error));
        return result;
    }
};
}

TEST_CASE("Fresh immediate native shared publication uses the CPU layout without a second copy",
          "[almetal][native-publication][direct-shared]")
{
    Fixture f;
    const auto before = LLVertexBuffer::metalUploadStats();
    auto buffer = f.fresh();
    REQUIRE(buffer->usesNativeSharedVertexStorage());
    REQUIRE(buffer->getMetalVertexBuffer());
    CHECK(buffer->getMappedData() == buffer->getMetalVertexBuffer()->mappedBytes());
    CHECK(reinterpret_cast<std::uintptr_t>(buffer->getMappedData()) % 16 == 0);
    CHECK_FALSE(buffer->hasPublishedMetalVertexBuffer());
    Fixture::fill(*buffer);
    REQUIRE(buffer->hasPublishedMetalVertexBuffer());
    const auto after = LLVertexBuffer::metalUploadStats();
    CHECK(after.direct_shared_allocations == before.direct_shared_allocations + 1);
    CHECK(after.direct_shared_publications == before.direct_shared_publications + 1);
    CHECK(after.uploaded_bytes == before.uploaded_bytes);
    CHECK(after.full_uploads == before.full_uploads);
    CHECK(after.partial_uploads == before.partial_uploads);
    CHECK(after.direct_shared_written_bytes > before.direct_shared_written_bytes);
    const auto native = f.bytes(*buffer->getMetalVertexBuffer());
    CHECK(std::memcmp(native.data(), buffer->getMappedData(), buffer->getSize()) == 0);
    CHECK_FALSE(buffer->allocateNativeSharedBuffer(4));
}

TEST_CASE("Immediate buffer reuse preserves captured bytes until both CPU leases and frames retire",
          "[almetal][native-publication][direct-shared][immediate-reuse]")
{
    Fixture f(ALMetalResourcePlanMode::enabled);
    auto first = f.fresh(); Fixture::fill(*first);
    const auto stamp = first->getContentStamp();
    auto reader = first->getMetalVertexBufferLease(); REQUIRE(reader);
    const auto* identity = reader.get(); const auto old = f.bytes(*reader);
    first = nullptr;
    gGL.frameFences().release();
    auto second = f.fresh(); Fixture::fill(*second);
    CHECK(second->getMetalVertexBuffer() != identity);
    second->setColorData(&green, 1, 1); second->unmapBuffer();
    CHECK(f.bytes(*reader) == old);
    reader.reset();
    // Keep second live, so only the formerly leased first store can satisfy
    // this allocation. Completing a logical frame also advances collection.
    gGL.frameFences().release();
    const auto created = alMetalResourceAllocationStats().buffers_created;
    auto reused = f.fresh();
    CHECK(reused->getMetalVertexBuffer() == identity);
    CHECK_FALSE(reused->hasPublishedMetalVertexBuffer());
    CHECK(reused->nativePublication().publishedRevision() == 0);
    CHECK(reused->getContentStamp() != stamp);
    CHECK(alMetalResourceAllocationStats().buffers_created == created);
    Fixture::fill(*reused);

    // Use a fresh immediate producer for the raw-pointer frame case. The
    // second producer above deliberately performs a COW edit, whose ordinary
    // exact-size replacement is outside these power-of-two cache classes.
    auto raw_source = f.fresh();
    const auto* raw = raw_source->getMetalVertexBuffer(); raw_source = nullptr;
    auto pending = f.fresh(); CHECK(pending->getMetalVertexBuffer() != raw);
    gGL.frameFences().release();
    auto complete = f.fresh(); CHECK(complete->getMetalVertexBuffer() == raw);
}

TEST_CASE("Immediate reuse excludes standalone encoded readers and honors completion or cancellation",
          "[almetal][native-publication][direct-shared][immediate-reuse]")
{
    for (bool cancel : {false, true})
    {
        Fixture f(ALMetalResourcePlanMode::enabled);
        auto source = f.fresh(); Fixture::fill(*source);
        const auto* identity = source->getMetalVertexBuffer();
        const auto expected = f.bytes(*identity);
        ALMetalBufferDescriptor descriptor; descriptor.length = identity->length();
        auto output = ALMetalBuffer::create(*f.device, descriptor, &f.error); REQUIRE(output);
        auto command = f.device->makeCommandBuffer("Immediate reuse delayed standalone copy", &f.error);
        REQUIRE(command);
        REQUIRE(output->copyFrom(*command, *identity, 0, 0, expected.size(), &f.error));
        source = nullptr;
        // This explicitly demonstrates the resource-use gate: no wrapper
        // lease remains, and logical frame completion cannot settle this
        // independently owned, still-unsubmitted native command.
        gGL.frameFences().release();
        auto other = f.fresh(); Fixture::fill(*other);
        CHECK(other->getMetalVertexBuffer() != identity);
        other->setColorData(&blue, 2, 1); other->unmapBuffer();
        if (cancel) command.reset();
        else
        {
            REQUIRE(command->commitAndWait(&f.error));
            CHECK(f.bytes(*output) == expected);
        }
        gGL.frameFences().release();
        const auto created = alMetalResourceAllocationStats().buffers_created;
        auto reused = f.fresh();
        CHECK(reused->getMetalVertexBuffer() == identity);
        CHECK(alMetalResourceAllocationStats().buffers_created == created);
    }
}

TEST_CASE("Immediate size classes recompute logical planes and never serve ordinary vertex allocations",
          "[almetal][native-publication][direct-shared][immediate-reuse]")
{
    Fixture f(ALMetalResourcePlanMode::enabled);
    auto small = f.fresh(); Fixture::fill(*small);
    const auto* identity = small->getMetalVertexBuffer();
    small = nullptr; gGL.frameFences().release();
    LLPointer<LLVertexBuffer> ordinary = new LLVertexBuffer(layout);
    REQUIRE(ordinary->allocateBuffer(4, 0)); Fixture::fill(*ordinary);
    CHECK_FALSE(ordinary->usesNativeSharedVertexStorage());
    CHECK(ordinary->getMetalVertexBuffer() != identity);
    const auto created = alMetalResourceAllocationStats().buffers_created;
    auto wider = f.fresh(layout, 8);
    CHECK(wider->getMetalVertexBuffer() == identity);
    CHECK(wider->getNumVerts() == 8);
    CHECK(wider->getSize() == 8 * (sizeof(LLVector4a) + sizeof(LLVector2) + sizeof(LLColor4U)));
    CHECK(alMetalResourceAllocationStats().buffers_created == created);
    std::array<LLVector4a, 8> positions;
    std::array<LLVector2, 8> uv;
    std::array<LLColor4U, 8> colors;
    for (U32 at = 0; at < positions.size(); ++at)
    {
        positions[at].set(at, at + 1, at + 2, at + 3);
        uv[at].set(at, at + 1); colors[at] = blue;
    }
    wider->setPositionData(positions.data()); wider->setTexCoord0Data(uv.data());
    wider->setColorData(colors.data()); wider->unmapBuffer();
    const auto bytes = f.bytes(*wider->getMetalVertexBuffer());
    CHECK(std::memcmp(bytes.data() + wider->getOffset(LLVertexBuffer::TYPE_VERTEX),
                      positions.data(), sizeof(positions)) == 0);
    CHECK(std::memcmp(bytes.data() + wider->getOffset(LLVertexBuffer::TYPE_TEXCOORD0),
                      uv.data(), sizeof(uv)) == 0);
    CHECK(std::memcmp(bytes.data() + wider->getOffset(LLVertexBuffer::TYPE_COLOR),
                      colors.data(), sizeof(colors)) == 0);
}

TEST_CASE("Immediate cache bounds pending bytes and entries and clears across device authority lifetimes",
          "[almetal][native-publication][direct-shared][immediate-reuse]")
{
    Fixture f(ALMetalResourcePlanMode::enabled);
    for (bool byte_pressure : {false, true})
    {
        const auto baseline = alMetalResourceAllocationStats().buffer_bytes_live;
        const U32 count = byte_pressure ? 4096 : 4;
        const U32 allocations = byte_pressure ? 129 : 2049;
        for (U32 at = 0; at < allocations; ++at)
        {
            auto buffer = f.fresh(layout, count);
            REQUIRE(buffer->usesNativeSharedVertexStorage());
            REQUIRE(buffer->getMetalVertexBuffer()); // unresolved open-frame read
        }
        gGL.frameFences().release(); LLVertexBuffer::flushBuffers();
        CHECK(alMetalResourceAllocationStats().buffer_bytes_live == baseline +
            (byte_pressure ? 16u * 1024u * 1024u : 2048u * 256u));
        if (byte_pressure) LLVertexBuffer::setMetalDevice(nullptr);
        else LLVertexBuffer::setMetalBufferAuthority(false);
        CHECK(alMetalResourceAllocationStats().buffer_bytes_live == baseline);
        LLVertexBuffer::setMetalDevice(f.device.get());
        LLVertexBuffer::setMetalBufferAuthority(true);
    }
    // An owner surviving a detach/reattach cannot repopulate the new cache.
    auto old = f.fresh(); Fixture::fill(*old);
    std::weak_ptr<const ALMetalBuffer> weak = old->getMetalVertexBufferLease();
    LLVertexBuffer::setMetalDevice(nullptr);
    LLVertexBuffer::setMetalDevice(f.device.get());
    old = nullptr;
    gGL.frameFences().release(); LLVertexBuffer::flushBuffers();
    CHECK(weak.expired());
    auto abandoned = f.fresh();
    const auto* identity = abandoned->getMetalVertexBuffer();
    abandoned = nullptr;
    gGL.frameFences().release();
    auto reused = f.fresh(); CHECK(reused->getMetalVertexBuffer() == identity);
    std::weak_ptr<const ALMetalBuffer> cleanup = reused->getMetalVertexBufferLease();
    reused = nullptr;
    LLVertexBuffer::cleanupClass();
    CHECK(cleanup.expired());
    LLVertexBuffer::initClass(nullptr);
}

TEST_CASE("Immediate reuse retains original allocation behavior without resource-use proof",
          "[almetal][native-publication][direct-shared][immediate-reuse]")
{
    for (const auto mode : {ALMetalResourcePlanMode::disabled, ALMetalResourcePlanMode::accounting_only})
    {
        CAPTURE(static_cast<unsigned>(mode));
        Fixture f(mode);
        auto first = f.fresh(); Fixture::fill(*first);
        // An accounting-only allocation has a registry view but its commands
        // record no readers. It must keep the original exact-size allocation
        // path, just as disabled mode does.
        CHECK(first->getMetalVertexBuffer()->length() == first->getSize());
        std::weak_ptr<const ALMetalBuffer> weak = first->getMetalVertexBufferLease();
        first = nullptr;
        gGL.frameFences().release(); LLVertexBuffer::flushBuffers();
        CHECK(weak.expired());
        const auto created = alMetalResourceAllocationStats().buffers_created;
        auto second = f.fresh();
        CHECK(second->usesNativeSharedVertexStorage());
        CHECK(alMetalResourceAllocationStats().buffers_created == created + 1);
    }
}

TEST_CASE("Immediate cache detachment preserves unresolved raw frame pointers and rejects old epoch reuse",
          "[almetal][native-publication][direct-shared][immediate-reuse]")
{
    for (bool detach_device : {false, true})
    {
        Fixture f(ALMetalResourcePlanMode::enabled);
        auto source = f.fresh(); Fixture::fill(*source);
        const auto* raw = source->getMetalVertexBuffer(); REQUIRE(raw);
        std::weak_ptr<const ALMetalBuffer> weak = source->getMetalVertexBufferLease();
        const auto expected = f.bytes(*raw);
        source = nullptr; // Only the pool protects the captured raw wrapper.
        const auto detach = [&]
        {
            if (detach_device) LLVertexBuffer::setMetalDevice(nullptr);
            else LLVertexBuffer::setMetalBufferAuthority(false);
        };
        detach(); REQUIRE_FALSE(weak.expired());
        // Repeated detach must not allocate a new retirement container or
        // discard the prior lifetime's still-unencoded captured pointer.
        LLVertexBuffer::setMetalDevice(f.device.get());
        LLVertexBuffer::setMetalBufferAuthority(true);
        detach(); REQUIRE_FALSE(weak.expired());
        ALMetalBufferDescriptor descriptor; descriptor.length = raw->length();
        auto output = ALMetalBuffer::create(*f.device, descriptor, &f.error); REQUIRE(output);
        auto command = f.device->makeCommandBuffer("Detached immediate raw pointer copy", &f.error); REQUIRE(command);
        REQUIRE(output->copyFrom(*command, *raw, 0, 0, expected.size(), &f.error));
        LLVertexBuffer::setMetalDevice(f.device.get());
        LLVertexBuffer::setMetalBufferAuthority(true);
        gGL.frameFences().release();
        auto other = f.fresh(); Fixture::fill(*other);
        CHECK(other->getMetalVertexBuffer() != raw); // Uncommitted native user survives frame completion.
        CHECK_FALSE(weak.expired());
        REQUIRE(command->commitAndWait(&f.error)); CHECK(f.bytes(*output) == expected);
        gGL.frameFences().release();
        const auto created = alMetalResourceAllocationStats().buffers_created;
        auto fresh = f.fresh();
        CHECK(weak.expired()); // Old-epoch stores retire instead of entering the new cache.
        CHECK(alMetalResourceAllocationStats().buffers_created == created + 1);
    }
}

TEST_CASE("Fresh native shared texture-index writes alias only the position w lanes",
          "[almetal][native-publication][direct-shared]")
{
    Fixture f;
    auto buffer = f.fresh();
    Fixture::fill(*buffer);
    const auto previous = f.bytes(*buffer->getMetalVertexBuffer());
    auto* indices = buffer->mapVertexBuffer(LLVertexBuffer::TYPE_TEXTURE_INDEX, 3, 1);
    REQUIRE(indices);
    const U32 slot = 7;
    std::memcpy(indices, &slot, sizeof(slot));
    buffer->unmapBuffer();
    const auto current = f.bytes(*buffer->getMetalVertexBuffer());
    const auto offset = buffer->getOffset(LLVertexBuffer::TYPE_VERTEX) + 3 * sizeof(LLVector4a) + 12;
    for (std::size_t byte = 0; byte < current.size(); ++byte)
        CHECK(current[byte] == (byte >= offset && byte < offset + sizeof(slot)
            ? reinterpret_cast<const U8*>(&slot)[byte - offset] : previous[byte]));
}

TEST_CASE("Fresh native shared stores rotate before writes borrowed by queued readers",
          "[almetal][native-publication][direct-shared]")
{
    Fixture f;
    auto buffer = f.fresh();
    Fixture::fill(*buffer);
    auto publisher = std::make_shared<ALNativePublication::State>();
    buffer->nativePublication().observe(publisher);
    REQUIRE(publisher->publish(publisher->revision(), buffer->getMetalVertexBufferLease()));
    // This retained lease represents an unencoded display-list/frame reader;
    // frame completion alone cannot make its generation writable.
    auto queued_reader = publisher->publication();
    auto old_native = std::static_pointer_cast<const ALMetalBuffer>(queued_reader);
    const auto old_bytes = f.bytes(*old_native);
    const auto before = LLVertexBuffer::metalUploadStats();
    buffer->setColorData(&green, 1, 1);
    CHECK_FALSE(publisher->publication());
    CHECK(buffer->getMappedData() != old_native->mappedBytes());
    CHECK_FALSE(buffer->hasPublishedMetalVertexBuffer());
    buffer->unmapBuffer();
    CHECK(buffer->usesNativeSharedVertexStorage());
    CHECK(f.bytes(*old_native) == old_bytes);
    CHECK(LLVertexBuffer::metalUploadStats().direct_shared_preserved_bytes ==
          before.direct_shared_preserved_bytes + buffer->getSize());
    const auto current = f.bytes(*buffer->getMetalVertexBuffer());
    const auto color = buffer->getOffset(LLVertexBuffer::TYPE_COLOR) + sizeof(LLColor4U);
    CHECK(std::memcmp(current.data() + color, &green, sizeof(green)) == 0);

    LLPointer<LLVertexBuffer> clone = new LLVertexBuffer(layout);
    REQUIRE(buffer->clone(*clone));
    CHECK_FALSE(clone->usesNativeSharedVertexStorage());
    CHECK(clone->getMappedData() != buffer->getMappedData());
    CHECK(clone->getOffset(LLVertexBuffer::TYPE_TEXTURE_INDEX) == buffer->getOffset(LLVertexBuffer::TYPE_TEXTURE_INDEX));
    CHECK(clone->getSize() == buffer->getSize());
}

TEST_CASE("Fresh native shared fallback preserves CPU edits and publication retry",
          "[almetal][native-publication][direct-shared]")
{
    Fixture f;
    auto buffer = f.fresh();
    Fixture::fill(*buffer);
    auto queued_reader = buffer->getMetalVertexBufferLease();
    const auto old_bytes = f.bytes(*queued_reader);
    const auto before = buffer->nativePublication().publishedRevision();
    LLVertexBuffer::setMetalDevice(nullptr);
    buffer->setColorData(&blue, 2, 1);
    CHECK_FALSE(buffer->usesNativeSharedVertexStorage());
    CHECK(buffer->getMappedData() != queued_reader->mappedBytes());
    buffer->unmapBuffer();
    CHECK_FALSE(buffer->hasPublishedMetalVertexBuffer());
    CHECK(buffer->nativePublication().publishedRevision() == before);
    CHECK(f.bytes(*queued_reader) == old_bytes);
    LLVertexBuffer::setMetalDevice(f.device.get());
    REQUIRE(buffer->prepareMetalBuffers(false));
    CHECK(buffer->nativePublication().publishedRevision() == before + 1);
    const auto current = f.bytes(*buffer->getMetalVertexBuffer());
    const auto color = buffer->getOffset(LLVertexBuffer::TYPE_COLOR) + 2 * sizeof(LLColor4U);
    CHECK(std::memcmp(current.data() + color, &blue, sizeof(blue)) == 0);

    auto unsupported = f.fresh(LLVertexBuffer::MAP_VERTEX | LLVertexBuffer::MAP_NORMAL);
    CHECK_FALSE(unsupported->usesNativeSharedVertexStorage());
    Fixture::fill(*unsupported);
    CHECK(unsupported->hasPublishedMetalVertexBuffer());
}

TEST_CASE("Lost direct-shared producer edits fail closed until their bytes are actually retried",
          "[almetal][native-publication][direct-shared][PPD-130]")
{
    Fixture f;
    auto buffer = f.fresh();
    Fixture::fill(*buffer);
    auto reader = buffer->getMetalVertexBufferLease();
    REQUIRE(reader);
    const auto old = f.bytes(*reader);
    const auto revision = buffer->nativePublication().publishedRevision();
    const auto counters = LLVertexBuffer::metalUploadStats();
    {
        LLVertexBuffer::ScopedNativeSharedWriteAllocationFailure fail_both(true, true);
        buffer->setColorData(&blue, 2, 1);
        CHECK(buffer->hasNativeVertexWriteFailure());
        CHECK_FALSE(buffer->hasPublishedMetalVertexBuffer());
        buffer->unmapBuffer();
        CHECK_FALSE(buffer->prepareMetalBuffers(false));
        CHECK(buffer->nativePublication().publishedRevision() == revision);
        CHECK(f.bytes(*reader) == old);
    }
    // Allocation recovery and automatic flush cannot reconstruct lost bytes.
    CHECK_FALSE(buffer->prepareMetalBuffers(false));
    buffer->unmapBuffer();
    CHECK(buffer->hasNativeVertexWriteFailure());
    CHECK(buffer->nativePublication().publishedRevision() == revision);
    CHECK(LLVertexBuffer::metalUploadStats().direct_shared_write_failures ==
          counters.direct_shared_write_failures + 1);

    // A different valid partial edit must not clear the missing blue edit.
    buffer->setColorData(&green, 0, 1);
    buffer->unmapBuffer();
    CHECK(buffer->hasNativeVertexWriteFailure());
    CHECK_FALSE(buffer->hasPublishedMetalVertexBuffer());
    CHECK(buffer->nativePublication().publishedRevision() == revision);
    CHECK(f.bytes(*reader) == old);

    buffer->setColorData(&blue, 2, 1); // actual producer retry of the rejected bytes
    buffer->unmapBuffer();
    CHECK_FALSE(buffer->hasNativeVertexWriteFailure());
    REQUIRE(buffer->prepareMetalBuffers(false));
    CHECK(buffer->nativePublication().publishedRevision() == revision + 1);
    const auto current = f.bytes(*buffer->getMetalVertexBuffer());
    const auto color = buffer->getOffset(LLVertexBuffer::TYPE_COLOR);
    CHECK(std::memcmp(current.data() + color, &green, sizeof(green)) == 0);
    CHECK(std::memcmp(current.data() + color + 2 * sizeof(blue), &blue, sizeof(blue)) == 0);
    CHECK(f.bytes(*reader) == old);
}

TEST_CASE("Retried lost edits in CPU shadow resume ordinary upload retry without another producer write",
          "[almetal][native-publication][direct-shared][PPD-130]")
{
    Fixture f;
    auto buffer = f.fresh();
    Fixture::fill(*buffer);
    auto reader = buffer->getMetalVertexBufferLease();
    const auto old = f.bytes(*reader);
    const auto revision = buffer->nativePublication().publishedRevision();
    {
        LLVertexBuffer::ScopedNativeSharedWriteAllocationFailure fail_both(true, true);
        buffer->setColorData(&blue, 1, 1);
        buffer->unmapBuffer();
    }
    REQUIRE(buffer->hasNativeVertexWriteFailure());
    {
        LLVertexBuffer::ScopedNativeSharedWriteAllocationFailure fail_native(true, false);
        buffer->setColorData(&blue, 1, 1);
        CHECK_FALSE(buffer->usesNativeSharedVertexStorage());
        CHECK_FALSE(buffer->hasNativeVertexWriteFailure());
        LLVertexBuffer::setMetalDevice(nullptr);
        buffer->unmapBuffer();
        CHECK_FALSE(buffer->hasPublishedMetalVertexBuffer());
        CHECK(buffer->nativePublication().publishedRevision() == revision);
    }
    LLVertexBuffer::setMetalDevice(f.device.get());
    REQUIRE(buffer->prepareMetalBuffers(false));
    CHECK(buffer->nativePublication().publishedRevision() == revision + 1);
    const auto current = f.bytes(*buffer->getMetalVertexBuffer());
    const auto color = buffer->getOffset(LLVertexBuffer::TYPE_COLOR) + sizeof(blue);
    CHECK(std::memcmp(current.data() + color, &blue, sizeof(blue)) == 0);
    CHECK(f.bytes(*reader) == old);
}

TEST_CASE("Empty direct-shared mappings preserve borrowed incomplete generations and physical bounds",
          "[almetal][native-publication][direct-shared][PPD-131]")
{
    Fixture f;
    auto buffer = f.fresh(LLVertexBuffer::MAP_VERTEX | LLVertexBuffer::MAP_TEXTURE_INDEX);
    Fixture::fill(*buffer);
    auto reader = buffer->getMetalVertexBufferLease();
    REQUIRE(reader);
    CHECK_FALSE(gGL.frameFences().isComplete(gGL.frameFences().frame()));
    const auto old = f.bytes(*reader);
    const auto* storage = buffer->getMappedData();
    const auto stamp = buffer->getContentStamp();
    const auto revision = buffer->nativePublication().publishedRevision();
    const auto before = LLVertexBuffer::metalUploadStats();
    CHECK(buffer->mapVertexBuffer(LLVertexBuffer::TYPE_VERTEX, 1, 0) == storage + 16);
    CHECK(buffer->mapVertexBuffer(LLVertexBuffer::TYPE_VERTEX, 4, -1) == storage + buffer->getSize());
    CHECK(buffer->mapVertexBuffer(LLVertexBuffer::TYPE_TEXTURE_INDEX, 4, 0) == storage + buffer->getSize());
    CHECK_FALSE(buffer->mapVertexBuffer(LLVertexBuffer::TYPE_VERTEX, 5, 0));
    buffer->unmapBuffer();
    CHECK(buffer->getMappedData() == storage);
    CHECK(buffer->getMetalVertexBuffer() == reader.get());
    CHECK(buffer->hasPublishedMetalVertexBuffer());
    CHECK(buffer->getContentStamp() == stamp);
    CHECK(buffer->nativePublication().publishedRevision() == revision);
    const auto after = LLVertexBuffer::metalUploadStats();
    CHECK(after.direct_shared_preserved_bytes == before.direct_shared_preserved_bytes);
    CHECK(after.direct_shared_publications == before.direct_shared_publications);
    CHECK(after.uploaded_bytes == before.uploaded_bytes);
    CHECK(f.bytes(*reader) == old);
}
