/**
 * @file alnative_generation_leases_metal_test.cpp
 * @brief Queued CPU/native leases prevent reuse; completed stores publish ranges.
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Copyright (C) 2026, Alchemy Viewer Project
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
#include <algorithm>
#include <array>
#include <cstring>
#include <chrono>
#include <thread>
#include <iostream>
#include <vector>

namespace
{
const LLColor4U red(255, 0, 0, 255), green(0, 255, 0, 255), blue(0, 0, 255, 255);
struct Fixture
{
    std::string error;
    std::unique_ptr<ALMetalDevice> device;
    ALRenderCapabilities old_capabilities = gRenderCapabilities;
    ALMetalDevice* old_device = LLImageGL::getMetalDevice();
    bool old_image_authority = LLImageGL::isMetalTextureAuthority();
    bool old_vertex_authority = LLVertexBuffer::isMetalBufferAuthority();
    Fixture()
    {
        REQUIRE_FALSE(gGLManager.mInited);
        device = ALMetalDevice::create(&error); INFO(error); REQUIRE(device);
        gRenderCapabilities.initializeMetal(device->info());
        LLImageGL::setMetalDevice(device.get());
        LLImageGL::setMetalTextureAuthority(true);
        LLVertexBuffer::setMetalDevice(device.get());
        LLVertexBuffer::setMetalBufferAuthority(true);
        LLVertexBuffer::initClass(nullptr);
    }
    ~Fixture()
    {
        // Tests explicitly complete/abandon every native command first.
        gGL.frameFences().release();
        LLVertexBuffer::flushBuffers();
        LLVertexBuffer::cleanupClass();
        LLVertexBuffer::setMetalDevice(old_device);
        LLVertexBuffer::setMetalBufferAuthority(old_vertex_authority);
        LLImageGL::setMetalDevice(old_device);
        LLImageGL::setMetalTextureAuthority(old_image_authority);
        gRenderCapabilities = old_capabilities;
    }
    LLPointer<LLVertexBuffer> buffer(U32 vertices = 4, U32 indices = 6)
    {
        LLPointer<LLVertexBuffer> result = new LLVertexBuffer(
            LLVertexBuffer::MAP_VERTEX | LLVertexBuffer::MAP_COLOR);
        REQUIRE(result->allocateBuffer(vertices, indices));
        REQUIRE_FALSE(result->getMetalVertexBufferLease());
        std::memset(result->getMappedData(), 0, result->getSize());
        if (indices) std::memset(result->getMappedIndices(), 0, result->getIndicesSize());
        const std::vector<LLColor4U> colours(vertices, red);
        result->setColorData(colours.data());
        result->unmapBuffer();
        REQUIRE(result->hasPublishedMetalVertexBuffer());
        return result;
    }
    std::vector<U8> bytes(const ALMetalBuffer& value)
    {
        std::vector<U8> result(value.length());
        REQUIRE(value.read(0, result.data(), result.size(), &error));
        return result;
    }
    std::vector<U8> pixels(const ALMetalTexture& value)
    {
        std::vector<U8> result(value.width() * value.height() * 4);
        REQUIRE(value.readback(*device, 0, 0, {}, result.data(), value.width() * 4, &error));
        return result;
    }
};
}

TEST_CASE("Native vertex publication copies only declared completed unleased ranges and retries them",
          "[almetal][native-generation-leases][range-publication]")
{
    Fixture f;
    auto vb = f.buffer();
    auto* identity = vb->getMetalVertexBuffer();
    gGL.frameFences().release();
    const auto before = LLVertexBuffer::metalUploadStats();
    vb->setColorData(&green, 1, 1);
    vb->setColorData(&blue, 3, 1); // separate ranges: never copy the gap
    vb->unmapBuffer();
    const auto after = LLVertexBuffer::metalUploadStats();
    CHECK(after.full_uploads == before.full_uploads);
    CHECK(after.partial_uploads == before.partial_uploads + 1);
    CHECK(after.uploaded_bytes == before.uploaded_bytes + 2 * sizeof(LLColor4U));
    CHECK(vb->getMetalVertexBuffer() == identity);
    auto data = f.bytes(*identity);
    CHECK(std::memcmp(data.data() + vb->getOffset(LLVertexBuffer::TYPE_COLOR) + 4,
                      &green, 4) == 0);
    CHECK(std::memcmp(data.data() + vb->getOffset(LLVertexBuffer::TYPE_COLOR) + 8,
                      &red, 4) == 0);
    CHECK(std::memcmp(data.data() + vb->getOffset(LLVertexBuffer::TYPE_COLOR) + 12,
                      &blue, 4) == 0);

    gGL.frameFences().release();
    LLStrider<LLColor4U> suffix;
    REQUIRE(vb->getColorStrider(suffix, 2)); // default count=-1 means remaining two
    suffix[0] = green; suffix[1] = green;
    const auto retry_before = LLVertexBuffer::metalUploadStats();
    LLVertexBuffer::setMetalDevice(nullptr);
    vb->unmapBuffer();
    CHECK_FALSE(vb->hasPublishedMetalVertexBuffer());
    CHECK_FALSE(vb->getMetalVertexBufferLease());
    LLVertexBuffer::setMetalDevice(f.device.get());
    vb->unmapBuffer(); // no additional write: queued ranges survive failure
    const auto retry_after = LLVertexBuffer::metalUploadStats();
    CHECK(vb->hasPublishedMetalVertexBuffer());
    CHECK(retry_after.uploaded_bytes == retry_before.uploaded_bytes + 8);
    CHECK(retry_after.full_uploads == retry_before.full_uploads);
    CHECK(vb->mapVertexBuffer(LLVertexBuffer::TYPE_COLOR, 4, 1) == nullptr);
    CHECK(vb->mapIndexBuffer(6, 1) == nullptr);

    const auto zero_before = LLVertexBuffer::metalUploadStats();
    REQUIRE(vb->mapVertexBuffer(LLVertexBuffer::TYPE_COLOR, 4, 0));
    vb->unmapBuffer();
    CHECK(LLVertexBuffer::metalUploadStats().uploaded_bytes == zero_before.uploaded_bytes);

    auto wide = f.buffer(4, 12); // 24 allocated bytes become six U32 indices
    const std::array<U32, 6> indices{{0, 1, 2, 2, 1, 3}};
    wide->setIndexData(indices.data()); wide->unmapBuffer();
    CHECK(wide->getNumIndices() == 6);
    auto* index_identity = wide->getMetalIndexBuffer();
    gGL.frameFences().release();
    const std::array<U32, 2> replacement{{3, 2}};
    const auto index_before = LLVertexBuffer::metalUploadStats();
    wide->setIndexData(replacement.data(), 2, 2); wide->unmapBuffer();
    CHECK(wide->getNumIndices() == 6);
    CHECK(wide->getMetalIndexBuffer() == index_identity);
    CHECK(LLVertexBuffer::metalUploadStats().uploaded_bytes == index_before.uploaded_bytes + 8);
    const auto actual = f.bytes(*index_identity);
    auto expected = indices; expected[2] = 3; expected[3] = 2;
    CHECK(std::memcmp(actual.data(), expected.data(), sizeof(expected)) == 0);
}

TEST_CASE("Native producer invalidation releases cache leases before range publication but keeps readers",
          "[almetal][native-generation-leases][native-publication]")
{
    Fixture f;
    auto vb = f.buffer();
    auto source = std::make_shared<ALNativePublication::State>();
    vb->nativePublication().observe(source);
    REQUIRE(source->publish(source->revision(), vb->getMetalVertexBufferLease()));
    auto* first = vb->getMetalVertexBuffer();
    const auto vertex_revision = vb->getMetalVertexPublicationRevision();
    const auto index_revision = vb->getMetalIndexPublicationRevision();
    const auto tuple_revision = vb->nativePublication().publishedRevision();
    gGL.frameFences().release();
    const auto before = LLVertexBuffer::metalUploadStats();

    vb->setColorData(&green, 1, 1);
    CHECK(source->dirty());
    CHECK_FALSE(source->publication());
    CHECK(vb->nativePublication().publishedRevision() == tuple_revision);
    vb->unmapBuffer();
    CHECK(vb->getMetalVertexBuffer() == first);
    CHECK(vb->getMetalVertexPublicationRevision() == vertex_revision + 1);
    CHECK(vb->getMetalIndexPublicationRevision() == index_revision);
    CHECK(vb->nativePublication().publishedRevision() == tuple_revision + 1);
    const auto after = LLVertexBuffer::metalUploadStats();
    CHECK(after.partial_uploads == before.partial_uploads + 1);
    CHECK(after.leased_orphans == before.leased_orphans);

    REQUIRE(source->publish(source->revision(), vb->getMetalVertexBufferLease()));
    auto queued_reader = source->publication();
    const auto old_bytes = f.bytes(*first);
    vb->setColorData(&blue, 1, 1);
    CHECK_FALSE(source->publication());
    vb->unmapBuffer();
    CHECK(vb->getMetalVertexBuffer() != first);
    CHECK(f.bytes(*std::static_pointer_cast<const ALMetalBuffer>(queued_reader)) == old_bytes);
    CHECK(LLVertexBuffer::metalUploadStats().leased_orphans == after.leased_orphans + 1);

    queued_reader.reset();
    REQUIRE(source->publish(source->revision(), vb->getMetalVertexBufferLease()));
    const auto before_failure = vb->nativePublication().publishedRevision();
    LLVertexBuffer::setMetalDevice(nullptr);
    vb->setColorData(&green, 2, 1);
    vb->unmapBuffer();
    CHECK_FALSE(source->publication());
    CHECK_FALSE(vb->hasPublishedMetalVertexBuffer());
    CHECK(vb->nativePublication().publishedRevision() == before_failure);
    LLVertexBuffer::setMetalDevice(f.device.get());
    REQUIRE(vb->prepareMetalBuffers(true));
    CHECK(vb->nativePublication().publishedRevision() == before_failure + 1);
    CHECK(vb->getMetalIndexPublicationRevision() == index_revision);
}

TEST_CASE("Native mapped texture-index lane ranges end at the last position lane",
          "[almetal][native-generation-leases][texture-index-range]")
{
    Fixture f;
    LLPointer<LLVertexBuffer> vb = new LLVertexBuffer(
        LLVertexBuffer::MAP_VERTEX | LLVertexBuffer::MAP_TEXTURE_INDEX);
    REQUIRE(vb->allocateBuffer(4, 0));
    std::array<LLVector4a, 4> positions;
    for (auto& value : positions) value.set(1.f, 2.f, 3.f, 0.f);
    vb->setPositionData(positions.data()); vb->unmapBuffer();
    REQUIRE(vb->getSize() == 4 * 16);
    auto* identity = vb->getMetalVertexBuffer();
    gGL.frameFences().release();
    auto before = LLVertexBuffer::metalUploadStats();
    U8* mapped = vb->mapVertexBuffer(LLVertexBuffer::TYPE_TEXTURE_INDEX, 0);
    REQUIRE(mapped);
    const std::array<U32, 4> values{{1, 2, 3, 4}};
    for (U32 index = 0; index < values.size(); ++index)
        std::memcpy(mapped + index * 16, &values[index], sizeof(U32));
    vb->unmapBuffer();
    CHECK(vb->hasPublishedMetalVertexBuffer());
    CHECK(LLVertexBuffer::metalUploadStats().uploaded_bytes == before.uploaded_bytes + 52);
    CHECK(vb->getMetalVertexBuffer() == identity);
    auto bytes = f.bytes(*identity);
    for (U32 index = 0; index < values.size(); ++index)
    {
        CHECK(std::memcmp(bytes.data() + index * 16, positions[index].getF32ptr(), 12) == 0);
        CHECK(std::memcmp(bytes.data() + index * 16 + 12, &values[index], sizeof(U32)) == 0);
    }
    gGL.frameFences().release();
    before = LLVertexBuffer::metalUploadStats();
    mapped = vb->mapVertexBuffer(LLVertexBuffer::TYPE_TEXTURE_INDEX, 3, -1);
    REQUIRE(mapped);
    const U32 last = 7; std::memcpy(mapped, &last, sizeof(last));
    vb->unmapBuffer();
    CHECK(vb->hasPublishedMetalVertexBuffer());
    CHECK(LLVertexBuffer::metalUploadStats().uploaded_bytes == before.uploaded_bytes + sizeof(last));
    bytes = f.bytes(*identity);
    CHECK(std::memcmp(bytes.data() + 60, &last, sizeof(last)) == 0);
}

TEST_CASE("Native CPU leases prevent completed generation reuse through update resize and owner destruction",
          "[almetal][native-generation-leases][retirement]")
{
    Fixture f;
    auto vb = f.buffer();
    auto lease = vb->getMetalVertexBufferLease(); REQUIRE(lease);
    const auto original = f.bytes(*lease);
    std::weak_ptr<const ALMetalBuffer> weak = lease;
    for (unsigned generation = 0; generation < 5; ++generation)
    {
        gGL.frameFences().release(); // frame completion alone is insufficient
        vb->setColorData(&green, generation % 4, 1); vb->unmapBuffer();
        CHECK(vb->getMetalVertexBuffer() != lease.get());
        CHECK(f.bytes(*lease) == original);
    }
    REQUIRE(vb->allocateBuffer(8, 12));
    vb = nullptr;
    gGL.frameFences().release(); LLVertexBuffer::flushBuffers();
    CHECK_FALSE(weak.expired());
    CHECK(f.bytes(*lease) == original);
    lease.reset(); LLVertexBuffer::flushBuffers();
    CHECK(weak.expired());
}

TEST_CASE("Native command pins protect unencoded and submitted readers beyond logical frame completion",
          "[almetal][native-generation-leases][command-pin]")
{
    Fixture f;
    auto vb = f.buffer();
    auto lease = vb->getMetalVertexBufferLease(); REQUIRE(lease);
    const auto original = f.bytes(*lease);
    ALMetalBufferDescriptor descriptor;
    descriptor.length = original.size(); descriptor.storage = ALMetalStorageMode::shared;
    auto output = ALMetalBuffer::create(*f.device, descriptor, &f.error); REQUIRE(output);
    auto command = f.device->makeCommandBuffer("Lease test delayed CPU packet", &f.error); REQUIRE(command);
    REQUIRE(command->retainUntilCompletion(lease, &f.error));
    REQUIRE(output->copyFrom(*command, *lease, 0, 0, original.size(), &f.error));
    auto* held = lease.get(); lease.reset();
    gGL.frameFences().release();
    vb->setColorData(&green, 0, 1); vb->unmapBuffer();
    CHECK(vb->getMetalVertexBuffer() != held);
    // Old bytes must survive CPU update before this command is even committed.
    REQUIRE(command->commitAndWait(&f.error));
    CHECK(f.bytes(*output) == original);

    auto abandoned_lease = vb->getMetalVertexBufferLease();
    std::weak_ptr<const ALMetalBuffer> abandoned = abandoned_lease;
    auto abandoned_command = f.device->makeCommandBuffer("Lease test abandoned packet", &f.error);
    REQUIRE(abandoned_command);
    REQUIRE(abandoned_command->retainUntilCompletion(abandoned_lease, &f.error));
    abandoned_lease.reset(); vb = nullptr;
    gGL.frameFences().release(); LLVertexBuffer::flushBuffers();
    CHECK_FALSE(abandoned.expired());
    abandoned_command.reset(); LLVertexBuffer::flushBuffers();
    CHECK(abandoned.expired());
}

TEST_CASE("Native texture leases retain old pixels through partial writes pending publication and destruction",
          "[almetal][native-generation-leases][texture-cow]")
{
    Fixture f;
    std::vector<U8> red_pixels(4 * 4 * 4);
    for (std::size_t pixel = 0; pixel < red_pixels.size(); pixel += 4)
        std::memcpy(red_pixels.data() + pixel, &red, 4);
    LLPointer<LLImageGL> image = new LLImageGL(4, 4, 4, false);
    image->setNeedsAlphaAndPickMask(false);
    image->setExplicitFormat(GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE);
    REQUIRE(image->createMetalTexture(0, red_pixels.data()));
    CHECK_FALSE(image->hasMetalTextureLeases());
    auto lease = image->getMetalTextureLease(); REQUIRE(lease);
    CHECK(image->hasMetalTextureLeases());
    const U64 old_stamp = image->getContentStamp();
    auto updated = red_pixels;
    std::memcpy(updated.data() + (1 * 4 + 2) * 4, &green, 4);
    const auto before = LLImageGL::metalPublicationStats();
    REQUIRE(image->uploadMetalSubImage(updated.data(), 4, 4, 2, 1, 1, 1));
    const auto after = LLImageGL::metalPublicationStats();
    CHECK(after.cow_attempts == before.cow_attempts + 1);
    CHECK(after.cow_replacements == before.cow_replacements + 1);
    CHECK(after.cow_encoded_mips == before.cow_encoded_mips + 1);
    CHECK(after.cow_encoded_bytes == before.cow_encoded_bytes + 4 * 4 * 4);
    CHECK(after.cow_allocation_failures == before.cow_allocation_failures);
    CHECK(after.cow_copy_failures == before.cow_copy_failures);
    CHECK(after.cow_retention_failures == before.cow_retention_failures);
    CHECK(after.immediate_upload_commits == before.immediate_upload_commits + 1);
    CHECK(after.immediate_upload_failures == before.immediate_upload_failures);
    CHECK(image->getContentStamp() != old_stamp);
    CHECK(image->getMetalTexture() != lease.get());
    CHECK(f.pixels(*lease) == red_pixels);
    CHECK(f.pixels(*image->getMetalTextureLease()) == updated);

    auto published = image->getMetalTextureLease();
    image->beginUpload();
    REQUIRE(image->createMetalTexture(0, red_pixels.data()));
    CHECK(image->getMetalTextureLease() == published);
    image->cancelUpload();
    CHECK(image->getMetalTextureLease() == published);
    CHECK(f.pixels(*published) == updated);
    image = nullptr;
    CHECK(f.pixels(*lease) == red_pixels);
    CHECK(f.pixels(*published) == updated);
}

TEST_CASE("Native publication diagnostics count preserved mip bytes and successful versus declined scale-down",
          "[almetal][native-generation-leases][texture-publication-diagnostics]")
{
    Fixture f;
    std::vector<U8> pixels(8 * 8 * 4);
    for (std::size_t pixel = 0; pixel < pixels.size(); pixel += 4)
        std::memcpy(pixels.data() + pixel, &red, 4);
    // Author a complete native mip chain, then use the public policy setter
    // to disable automatic mip generation for subsequent partial updates.
    // Changing producer policy preserves the existing authored storage.
    LLPointer<LLImageGL> image = new LLImageGL(8, 8, 4, true);
    image->setNeedsAlphaAndPickMask(false);
    image->setExplicitFormat(GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE);
    std::array<std::vector<U8>, 4> mip_pixels;
    std::array<LLImageGL::MetalMipLevel, 4> levels;
    for (U32 mip = 0; mip < levels.size(); ++mip)
    {
        const U32 width = 8u >> mip;
        mip_pixels[mip].resize(width * width * 4);
        for (std::size_t pixel = 0; pixel < mip_pixels[mip].size(); pixel += 4)
            std::memcpy(mip_pixels[mip].data() + pixel, &red, 4);
        levels[mip] = {mip_pixels[mip].data(), width, width};
    }
    const auto fresh_before = LLImageGL::metalPublicationStats();
    REQUIRE(image->createMetalTexture(0, std::span<const LLImageGL::MetalMipLevel>(levels)));
    const auto fresh_after = LLImageGL::metalPublicationStats();
    CHECK(fresh_after.cow_attempts == fresh_before.cow_attempts);
    auto old = image->getMetalTextureLease(); REQUIRE(old);
    REQUIRE(old->descriptor().mipmap_level_count == 4);
    image->setUseMipMaps(false);
    auto updated = pixels;
    std::memcpy(updated.data() + (1 * 8 + 2) * 4, &blue, 4);
    const auto before = LLImageGL::metalPublicationStats();
    REQUIRE(image->uploadMetalSubImage(updated.data(), 8, 8, 2, 1, 1, 1));
    const auto after = LLImageGL::metalPublicationStats();
    CHECK(after.cow_attempts == before.cow_attempts + 1);
    CHECK(after.cow_replacements == before.cow_replacements + 1);
    CHECK(after.cow_encoded_mips == before.cow_encoded_mips + 4);
    // RGBA8: 8x8 + 4x4 + 2x2 + 1x1, one encoded copy per mip.
    CHECK(after.cow_encoded_bytes == before.cow_encoded_bytes + 340);
    CHECK(f.pixels(*image->getMetalTexture()) == updated);
    for (U32 mip = 0; mip < old->descriptor().mipmap_level_count; ++mip)
    {
        CAPTURE(mip);
        std::vector<U8> old_pixels(old->width(mip) * old->height(mip) * 4);
        REQUIRE(old->readback(*f.device, mip, 0, {}, old_pixels.data(), old->width(mip) * 4, &f.error));
        for (std::size_t pixel = 0; pixel < old_pixels.size(); pixel += 4)
            CHECK(std::memcmp(old_pixels.data() + pixel, &red, 4) == 0);
        if (mip > 0)
        {
            std::vector<U8> preserved_pixels(old_pixels.size());
            REQUIRE(image->getMetalTexture()->readback(
                *f.device, mip, 0, {}, preserved_pixels.data(), old->width(mip) * 4, &f.error));
            CHECK(preserved_pixels == mip_pixels[mip]);
        }
    }
    auto updated_lease = image->getMetalTextureLease(); REQUIRE(updated_lease);
    const auto scale_before = LLImageGL::metalPublicationStats();
    CHECK_FALSE(image->scaleDown(0)); // Already at this discard; no command.
    auto scale_after = LLImageGL::metalPublicationStats();
    CHECK(scale_after.scale_down_requests == scale_before.scale_down_requests + 1);
    CHECK(scale_after.scale_down_successes == scale_before.scale_down_successes);
    REQUIRE(image->scaleDown(1));
    scale_after = LLImageGL::metalPublicationStats();
    CHECK(scale_after.scale_down_requests == scale_before.scale_down_requests + 2);
    CHECK(scale_after.scale_down_successes == scale_before.scale_down_successes + 1);
    CHECK(image->getMetalTexture() != updated_lease.get());
    CHECK(image->getMetalTexture()->width() == 4);
    CHECK(f.pixels(*updated_lease) == updated);
    CHECK(f.pixels(*old) == pixels);
}

TEST_CASE("Native texture generation leases retain every old mip during replacement",
          "[almetal][native-generation-leases][texture-mips]")
{
    Fixture f;
    std::vector<U8> pixels(8 * 8 * 4);
    for (std::size_t pixel = 0; pixel < pixels.size(); pixel += 4)
        std::memcpy(pixels.data() + pixel, &red, 4);
    LLPointer<LLImageGL> image = new LLImageGL(8, 8, 4, true);
    image->setNeedsAlphaAndPickMask(false);
    image->setExplicitFormat(GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE);
    REQUIRE(image->createMetalTexture(0, pixels.data()));
    auto old = image->getMetalTextureLease(); REQUIRE(old);
    REQUIRE(old->descriptor().mipmap_level_count > 1);
    for (std::size_t pixel = 0; pixel < pixels.size(); pixel += 4)
        std::memcpy(pixels.data() + pixel, &blue, 4);
    REQUIRE(image->createMetalTexture(0, pixels.data()));
    auto current = image->getMetalTextureLease(); REQUIRE(current);
    CHECK(old != current);
    for (U32 mip = 0; mip < old->descriptor().mipmap_level_count; ++mip)
    {
        CAPTURE(mip);
        std::vector<U8> old_pixels(old->width(mip) * old->height(mip) * 4);
        std::vector<U8> new_pixels(old_pixels.size());
        REQUIRE(old->readback(*f.device, mip, 0, {}, old_pixels.data(), old->width(mip) * 4, &f.error));
        REQUIRE(current->readback(*f.device, mip, 0, {}, new_pixels.data(), current->width(mip) * 4, &f.error));
        for (std::size_t pixel = 0; pixel < old_pixels.size(); pixel += 4)
        {
            CHECK(std::memcmp(old_pixels.data() + pixel, &red, 4) == 0);
            CHECK(std::memcmp(new_pixels.data() + pixel, &blue, 4) == 0);
        }
    }
}

TEST_CASE("Native publication counters expose dirty traffic versus full-copy leased generations",
          "[almetal][native-generation-leases][publication-byte-cost]")
{
    Fixture f;
    auto vb = f.buffer(4096, 0);
    gGL.frameFences().release();
    const std::array<LLColor4U, 16> changed{green, blue, green, blue, green, blue, green, blue,
                                         green, blue, green, blue, green, blue, green, blue};
    auto before = LLVertexBuffer::metalUploadStats();
    for (unsigned repetition = 0; repetition < 32; ++repetition)
    {
        vb->setColorData(changed.data(), repetition * 16, changed.size());
        vb->unmapBuffer();
    }
    auto after = LLVertexBuffer::metalUploadStats();
    const U64 ranged_bytes = after.uploaded_bytes - before.uploaded_bytes;
    CHECK(ranged_bytes == 32 * sizeof(changed));
    CHECK(after.full_uploads == before.full_uploads);
    CHECK(after.partial_uploads == before.partial_uploads + 32);
    before = after;
    for (unsigned repetition = 0; repetition < 32; ++repetition)
    {
        auto lease = vb->getMetalVertexBufferLease(); REQUIRE(lease);
        gGL.frameFences().release();
        vb->setColorData(changed.data(), repetition * 16, changed.size());
        vb->unmapBuffer();
    }
    after = LLVertexBuffer::metalUploadStats();
    const U64 leased_bytes = after.uploaded_bytes - before.uploaded_bytes;
    CHECK(leased_bytes == 32 * vb->getSize());
    CHECK(after.full_uploads == before.full_uploads + 32);
    CHECK(after.leased_orphans == before.leased_orphans + 32);
    std::cout << "NATIVE_GENERATION_BYTE_COST updates_per_arm=32 vertices=4096 dirty_bytes="
              << ranged_bytes << " leased_full_bytes=" << leased_bytes
              << " claim=publication_bytes_only_no_viewer_timing\n";
}

TEST_CASE("Native texture publisher invalidates cache leases before deciding copy on write",
          "[almetal][native-generation-leases][native-publication]")
{
    Fixture f;
    std::vector<U8> pixels(4 * 4 * 4);
    for (std::size_t at = 0; at < pixels.size(); at += 4) std::memcpy(pixels.data() + at, &red, 4);
    LLPointer<LLImageGL> image = new LLImageGL(4, 4, 4, false);
    image->setNeedsAlphaAndPickMask(false);
    image->setExplicitFormat(GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE);
    REQUIRE(image->createMetalTexture(0, pixels.data()));
    struct PublisherCache final : ALNativePublication::Observer
    {
        std::shared_ptr<const ALMetalTexture> cached;
        unsigned writes = 0;
        void nativePublicationChanged(ALNativePublication::Phase phase) noexcept override
        {
            if (phase == ALNativePublication::Phase::will_write) ++writes;
            cached.reset();
        }
    };
    auto cache = std::make_shared<PublisherCache>();
    cache->cached = image->getMetalTextureLease();
    const auto* native = cache->cached.get();
    image->nativePublication().observe(cache);
    const auto published = image->nativePublication().publishedRevision();
    const auto before = LLImageGL::metalPublicationStats();
    std::memcpy(pixels.data() + 4, &green, 4);
    REQUIRE(image->uploadMetalSubImage(pixels.data(), 4, 4, 1, 0, 1, 1));
    CHECK(cache->writes > 0);
    CHECK_FALSE(cache->cached);
    CHECK(image->getMetalTexture() == native);
    CHECK(LLImageGL::metalPublicationStats().cow_attempts == before.cow_attempts);
    CHECK(image->nativePublication().publishedRevision() > published);
    CHECK(f.pixels(*image->getMetalTexture()) == pixels);
}

TEST_CASE("Native pending texture publication advances only at the visible tuple boundary",
          "[almetal][native-generation-leases][native-publication]")
{
    Fixture f;
    std::vector<U8> pixels(4 * 4 * 4);
    for (std::size_t at = 0; at < pixels.size(); at += 4) std::memcpy(pixels.data() + at, &red, 4);
    LLPointer<LLImageGL> image = new LLImageGL(4, 4, 4, false);
    image->setNeedsAlphaAndPickMask(false);
    image->setExplicitFormat(GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE);
    REQUIRE(image->createMetalTexture(0, pixels.data()));
    auto old = image->getMetalTextureLease();
    const auto published = image->nativePublication().publishedRevision();
    const auto mutation = image->nativePublication().mutationRevision();
    image->beginUpload();
    for (std::size_t at = 0; at < pixels.size(); at += 4) std::memcpy(pixels.data() + at, &blue, 4);
    REQUIRE(image->createMetalTexture(0, pixels.data()));
    CHECK(image->nativePublication().publishedRevision() == published);
    CHECK(image->nativePublication().mutationRevision() == mutation);
    CHECK(image->getMetalTextureLease() == old);
    image->publishMetalTextureAuthoritative();
    CHECK(image->nativePublication().publishedRevision() > published);
    CHECK(image->getMetalTextureLease() != old);
    CHECK(f.pixels(*image->getMetalTexture()) == pixels);
    const auto visible = image->nativePublication().publishedRevision();
    image->discardMetalTexture();
    CHECK_FALSE(image->getMetalTexture());
    CHECK(image->nativePublication().publishedRevision() > visible);
    CHECK(f.pixels(*old)[0] == red.mV[0]);
}

TEST_CASE("Native admission credits retire on command abandonment and actual completion",
          "[almetal][native-generation-leases][native-frame-budget]")
{
    Fixture f;
    ALNativeFrameBudget budget;
    ALNativeFrameBudget::FrameInputs input;
    input.frame = 1;
    budget.beginFrame(input);
    auto admitted = budget.tryAcquire(ALNativeFrameBudget::Work::upload, 64);
    REQUIRE(admitted);
    auto abandoned = f.device->makeCommandBuffer("Abandoned admitted upload", &f.error);
    REQUIRE(abandoned);
    REQUIRE(abandoned->retainUntilCompletion(admitted.credit, &f.error));
    admitted.credit.reset();
    CHECK(budget.snapshot().uploads_in_flight == 1);
    abandoned.reset();
    CHECK(budget.snapshot().uploads_in_flight == 0);

    admitted = budget.tryAcquire(ALNativeFrameBudget::Work::upload, 64);
    REQUIRE(admitted);
    auto committed = f.device->makeCommandBuffer("Completed admitted upload", &f.error);
    REQUIRE(committed);
    REQUIRE(committed->retainUntilCompletion(admitted.credit, &f.error));
    auto token = committed->completionToken();
    REQUIRE(token);
    admitted.credit.reset();
    REQUIRE(committed->commitAndWait(&f.error));
    committed.reset();
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    while (budget.snapshot().uploads_in_flight && std::chrono::steady_clock::now() < deadline)
        std::this_thread::yield();
    // Retaining the completion token must not keep the admission credit alive.
    CHECK(budget.snapshot().uploads_in_flight == 0);
    CHECK(budget.snapshot().retired == 2);
}

TEST_CASE("Native upload scopes attach admitted work to image commands without delaying publication",
          "[almetal][native-generation-leases][native-frame-budget]")
{
    Fixture f;
    ALNativeFrameBudget budget;
    auto admitted = budget.tryAcquire(ALNativeFrameBudget::Work::upload, 64);
    REQUIRE(admitted);
    std::vector<U8> pixels(4 * 4 * 4);
    for (std::size_t at = 0; at < pixels.size(); at += 4) std::memcpy(pixels.data() + at, &red, 4);
    LLPointer<LLImageGL> image = new LLImageGL(4, 4, 4, false);
    image->setNeedsAlphaAndPickMask(false);
    image->setExplicitFormat(GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE);
    {
        LLImageGL::NativeUploadCreditScope scope(admitted.credit);
        REQUIRE(image->createMetalTexture(0, pixels.data()));
        REQUIRE(image->getMetalTexture());
    }
    admitted.credit.reset();
    CHECK(f.pixels(*image->getMetalTexture()) == pixels);
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    while (budget.snapshot().uploads_in_flight && std::chrono::steady_clock::now() < deadline)
        std::this_thread::yield();
    CHECK(budget.snapshot().uploads_in_flight == 0);
    CHECK(budget.snapshot().retired == 1);
}

TEST_CASE("Volume fills omit only the initial vertex copy and preserve outstanding generations",
          "[almetal][native-generation-leases][volume-fill]")
{
    Fixture f;
    using VB = LLVertexBuffer;
    constexpr U32 simple = VB::MAP_VERTEX | VB::MAP_COLOR;
    constexpr U32 textured = simple | VB::MAP_NORMAL | VB::MAP_TEXCOORD0 | VB::MAP_TEXTURE_INDEX;
    constexpr U32 rigged = textured | VB::MAP_TANGENT | VB::MAP_TEXCOORD1 |
                           VB::MAP_TEXCOORD2 | VB::MAP_EMISSIVE | VB::MAP_WEIGHT4;
    for (U32 mask : {simple, textured, rigged})
    for (U32 count : {3u, 4u, 63u, 1024u, 8191u})
    {
        CAPTURE(mask, count);
        LLPointer<VB> reference = new VB(mask), volume = new VB(mask);
        REQUIRE(reference->allocateBuffer(count, 3));
        REQUIRE(volume->allocateVolumeBuffer(count, 3));
        REQUIRE(reference->getSize() == volume->getSize());
        const U32 size = volume->getSize();
        const U16 indices[] = {0, 1, static_cast<U16>(count - 1)};
        for (auto* vb : {reference.get(), volume.get()})
        {
            REQUIRE_FALSE(vb->getMetalVertexBufferLease());
            // Initialize padding too. Include non-finite bit patterns without
            // interpreting them or asking the renderer to draw invalid data.
            for (U32 i = 0; i < size; ++i) vb->getMappedData()[i] = U8(i * 37);
            auto* p = vb->mapVertexBuffer(VB::TYPE_VERTEX, 0);
            REQUIRE(p);
            const U32 bits[] = {0x7fc00001u, 0xff800000u, 0x80000000u, 0u};
            std::memcpy(p, bits, sizeof(bits));
            vb->setColorData(&red, count - 1, 1);
            vb->setIndexData(indices);
            std::memset(vb->getMappedIndices() + sizeof(indices), 0, vb->getIndicesSize() - sizeof(indices));
            const auto before = VB::metalUploadStats();
            vb->unmapBuffer();
            const auto after = VB::metalUploadStats();
            const bool direct = vb == volume.get();
            CHECK(after.direct_shared_publications == before.direct_shared_publications + direct);
            CHECK(after.uploaded_bytes - before.uploaded_bytes == vb->getIndicesSize() + (direct ? 0u : size));
            REQUIRE(vb->hasPublishedMetalVertexBuffer());
            REQUIRE(vb->hasPublishedMetalIndexBuffer());
        }
        auto first = volume->getMetalVertexBufferLease();
        REQUIRE(first);
        const auto initial = f.bytes(*first);
        CHECK(initial == f.bytes(*reference->getMetalVertexBuffer()));
        CHECK(f.bytes(*volume->getMetalIndexBuffer()) == f.bytes(*reference->getMetalIndexBuffer()));
        const auto before = VB::metalUploadStats();
        CHECK(volume->mapVertexBuffer(VB::TYPE_VERTEX, count, 0));
        CHECK_FALSE(volume->mapVertexBuffer(VB::TYPE_VERTEX, count, 1));
        const U16 reverse[] = {2, 1, 0};
        volume->setIndexData(reverse);
        volume->unmapBuffer();
        CHECK(first.get() == volume->getMetalVertexBuffer());
        CHECK(VB::metalUploadStats().direct_shared_preserved_bytes == before.direct_shared_preserved_bytes);

        for (auto* vb : {reference.get(), volume.get()})
        {
            vb->setColorData(&green, 1, 1);
            REQUIRE_FALSE(vb->hasPublishedMetalVertexBuffer());
            vb->unmapBuffer();
            REQUIRE(vb->hasPublishedMetalVertexBuffer());
            auto* last = vb->mapVertexBuffer(VB::TYPE_VERTEX, count - 1, 1);
            REQUIRE(last);
            std::memset(last, 0x52, 16);
            vb->unmapBuffer();
            REQUIRE(vb->hasPublishedMetalVertexBuffer());
        }
        CHECK(VB::metalUploadStats().direct_shared_preserved_bytes == before.direct_shared_preserved_bytes + size);
        CHECK(first.get() != volume->getMetalVertexBuffer());
        CHECK(f.bytes(*volume->getMetalVertexBuffer()) == f.bytes(*reference->getMetalVertexBuffer()));
        REQUIRE(volume->allocateVolumeBuffer(count + 10, 6));
        volume = nullptr;
        CHECK(f.bytes(*first) == initial);
    }
}

TEST_CASE("Volume stores tolerate missing publication, retries and early teardown",
          "[almetal][native-generation-leases][volume-fill]")
{
    Fixture f;
    using VB = LLVertexBuffer;
    const auto mask = VB::MAP_VERTEX | VB::MAP_COLOR;
    const U16 indices[] = {0, 1, 2};
    for (bool enabled : {false, true})
    {
        VB::setMetalBufferAuthority(enabled);
        const auto before = VB::metalUploadStats();
        LLPointer<VB> vb = new VB(mask);
        REQUIRE(vb->allocateVolumeBuffer(3, 3));
        CHECK(VB::metalUploadStats().direct_shared_allocations == before.direct_shared_allocations + enabled);
        std::memset(vb->getMappedData(), 0, vb->getSize());
        vb->setColorData(&green, 2, 1);
        vb->setIndexData(indices);
        VB::setMetalDevice(nullptr);
        vb->unmapBuffer();
        CHECK_FALSE(vb->getMetalVertexBufferLease());
        CHECK_FALSE(vb->getMetalIndexBufferLease());
        VB::setMetalDevice(f.device.get());
        VB::flushBuffers();
        REQUIRE(vb->hasPublishedMetalVertexBuffer());
        REQUIRE(vb->hasPublishedMetalIndexBuffer());
        const auto saved = f.bytes(*vb->getMetalVertexBuffer());
        gGL.frameFences().release();
        auto* p = vb->mapVertexBuffer(VB::TYPE_VERTEX, 0, 1);
        REQUIRE(p);
        p[0] = 77;
        vb->unmapBuffer();
        auto expected = saved;
        expected[0] = 77;
        REQUIRE(vb->hasPublishedMetalVertexBuffer());
        CHECK(f.bytes(*vb->getMetalVertexBuffer()) == expected);
    }
    LLPointer<VB> early = new VB(mask);
    REQUIRE(early->allocateVolumeBuffer(3, 3));
    early = nullptr;
}
