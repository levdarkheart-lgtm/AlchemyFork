/**
 * @file alpipeline_source_cache_lifetime_native.inl
 * @brief Actual same-frame world source reuse versus publisher withdrawal.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 * Included after the actual Publication/MaterialGroupPublication fixtures.
 */
namespace
{
namespace SourceCacheLifetime
{
using namespace Inputs::ALScenePublicationNative;
constexpr U32 sources = 6;
constexpr U64 native_byte_budget = 64ULL * 1024 * 1024;

void checkMisses(const SourceMissStats& before, const SourceMissStats& after,
                std::array<U64, 3> current, std::array<U64, 3> world)
{
    for (std::size_t at = 0; at < current.size(); ++at)
    {
        CAPTURE(at);
        CHECK(after.current_misses[at] - before.current_misses[at] == current[at]);
        CHECK(after.world_misses[at] - before.world_misses[at] == world[at]);
        CHECK(after.shadow_misses[at] == before.shadow_misses[at]);
    }
}
}
}

TEST_CASE("Actual same-frame main and probe source factories distinguish entry overflow from producer changes",
          "[almetal][pipeline-buffer-publication][source-cache-lifetime]")
{
    using namespace SourceCacheLifetime;
    for (bool entry_overflow : {false, true}) for (bool retain_cpu_reader : {false, true})
    {
        CAPTURE(entry_overflow, retain_cpu_reader);
        // One real native host; six distinct LLVB publications and completed
        // Legacy material inputs. Indexed/scalar sources share the ordinary
        // main/probe flavor policy, with distinct numeric bytes per producer.
        MaterialGroupPublication f(1, 12);
        f.flavor.native_resources = false;

        for (U32 row = 0; row < sources; ++row)
        {
            auto& info = f.materialDraw(row % 2 != 0);
            info.mEnvIntensity = .1f * (row + 1);
            for (auto& slot : info.mMaterialSlotList) slot.mEnvIntensity = info.mEnvIntensity;
        }
        const U32 frame = Inputs::gFrameCount; // Main, probe 0 and probe 1: one outer frame.
        const U32 entries = entry_overflow ? 2 : 8;
        ALNativeSourceWorkingSet residency(entries, native_byte_budget, 2);
        std::array<U64, sources> revisions{}, keys{}, main_serials{};
        std::array<std::weak_ptr<const Payload>, sources> metadata;
        std::array<std::shared_ptr<const Payload>, sources> cpu_readers;
        std::array<std::shared_ptr<const NativeTuple>, sources> native_readers;
        std::array<std::weak_ptr<const ALMetalBuffer>, sources> geometry, numeric;
        std::weak_ptr<const ALMetalTexture> diffuse;
        U64 gross_native_bytes = 0;
        for (U32 row = 0; row < sources; ++row)
        {
            revisions[row] = f.infos[row]->state->revision();
            auto flavor = f.flavor; flavor.indexed_materials = row % 2 != 0;
            keys[row] = flavor.key();
        }
        for (U32 view = 0; view < 3; ++view)
        {
            CAPTURE(view); // 0 main; 1 and 2 ordinary-probe source consumers.
            // The factory does not consume camera matrices. Move the actual
            // view/model owner while keeping native source generations and
            // semantic flavor unchanged, as the separate capture does.
            REQUIRE(f.region.update(f.model, LLVector3(.25f * view, 0.f, 0.f)));
            const auto before = source_miss_statistics;
            const auto before_serial = Inputs::sNativeSceneSerial;
            U64 builds = 0, hits = 0;
            for (U32 row = 0; row < sources; ++row)
            {
                auto& info = *f.infos[row];
                auto flavor = f.flavor; flavor.indexed_materials = row % 2 != 0;
                CHECK(flavor.key() == keys[row]); CHECK(info.state->revision() == revisions[row]);
                const bool admitted = row < entries;
                const bool expected_hit = view != 0 && (admitted || retain_cpu_reader);
                if (view && !admitted) CHECK(metadata[row].expired() == !retain_cpu_reader);
                auto lease = world(info, flavor, residency, Inputs::sNativeSceneSerial, frame);
                INFO((lease.failure ? lease.failure : "")); REQUIRE(lease);
                CHECK(lease.reused == expected_hit);
                if (lease.reused) ++hits; else ++builds;
                REQUIRE(lease.owner->worlds.size() == 1);
                CHECK(lease.owner->worlds.front().key == keys[row]);
                CHECK(lease.owner->producer_revision == revisions[row]);
                CHECK(info.state->revision() == revisions[row]);
                REQUIRE(lease.owner->native_tuple);
                REQUIRE(lease.prototype->native_material_source);
                REQUIRE(lease.prototype->native_material_source->matches(*lease.prototype));
                auto uniforms = lease.prototype->native_material_source->materialLease(); REQUIRE(uniforms);
                if (view == 0)
                {
                    main_serials[row] = lease.owner->serial;
                    metadata[row] = lease.owner;
                    native_readers[row] = lease.owner->native_tuple;
                    for (const auto& resource : native_readers[row]->resources)
                    {
                        REQUIRE(resource.bytes < native_byte_budget - gross_native_bytes);
                        gross_native_bytes += resource.bytes;
                    }
                    geometry[row] = lease.owner->vertices; numeric[row] = uniforms;
                    if (row == 0) diffuse = imageLease(info.mTexture.get());
                    if (retain_cpu_reader) cpu_readers[row] = lease.owner;
                }
                else
                {
                    CHECK((lease.owner->serial == main_serials[row]) == expected_hit);
                    // An exact native tuple is sufficient to keep already
                    // published uniform bytes alive, even after CPU metadata
                    // expires; rebuilding can find those bytes in its weak
                    // collision-checked native material cache.
                    CHECK(uniforms == numeric[row].lock());
                }
                if (admitted)
                {
                    CHECK(info.state->publication().get() == lease.owner.get());
                    CHECK(residency.touch(info.state->identity(), lease.owner->serial, frame));
                }
                else
                {
                    CHECK_FALSE(info.state->publication());
                    CHECK(info.state->dirty());
                    // Retaining a CPU reader does NOT re-admit its publisher.
                    // current() can reuse the exact weak transient while this
                    // touch still fails; no cache capacity was bypassed.
                    CHECK_FALSE(residency.touch(info.state->identity(), lease.owner->serial, frame));
                }
                CHECK(residency.entryCount() == (view ? std::min<U32>(entries, sources) :
                    std::min<U32>(row + 1, std::min<U32>(entries, sources))));
                CHECK(residency.estimatedRetainedBytes() < native_byte_budget);
            }
            const U64 rebuilt = view == 0 ? sources : entry_overflow && !retain_cpu_reader ? sources - entries : 0;
            CHECK(builds == rebuilt); CHECK(hits == sources - rebuilt);
            CHECK(Inputs::sNativeSceneSerial - before_serial == rebuilt);
            // Even the gross sum (before shared-resource deduplication) fits
            // the byte budget. The constructed pressure is the entry limit,
            // not the byte ceiling, source age, invalidation or shader key.
            CHECK(gross_native_bytes < native_byte_budget);
            // world() checks current() at entry and once again in extend().
            // These are getter events, deliberately not unique-source counts.
            checkMisses(before, source_miss_statistics,
                view == 0 ? std::array<U64, 3>{2 * sources, 0, 0} : std::array<U64, 3>{0, 0, 2 * rebuilt},
                {rebuilt, 0, 0});
            for (U32 row = 0; row < sources; ++row)
            {
                CHECK(metadata[row].expired() == (entry_overflow && row >= entries && !retain_cpu_reader));
                CHECK_FALSE(geometry[row].expired()); CHECK_FALSE(numeric[row].expired());
                if (row) CHECK(numeric[row].lock().get() != numeric[row - 1].lock().get());
            }
            CHECK(Inputs::gFrameCount == frame);
            std::cout << "NATIVE_SOURCE_CACHE_LIFETIME view=" << view << " sources=" << sources
                << " entry_limit=" << entries << " retained_cpu_reader=" << retain_cpu_reader
                << " source_builds=" << builds << " source_hits=" << hits
                << " current_first/revision/expired="
                << source_miss_statistics.current_misses[0] - before.current_misses[0] << '/'
                << source_miss_statistics.current_misses[1] - before.current_misses[1] << '/'
                << source_miss_statistics.current_misses[2] - before.current_misses[2]
                << " factory_absent/variant/promotion="
                << source_miss_statistics.world_misses[0] - before.world_misses[0] << '/'
                << source_miss_statistics.world_misses[1] - before.world_misses[1] << '/'
                << source_miss_statistics.world_misses[2] - before.world_misses[2]
                << " native_residency_entries=" << residency.entryCount()
                << " native_retained_estimated_bytes=" << residency.estimatedRetainedBytes()
                << " gross_all_source_native_bytes=" << gross_native_bytes
                << " same_outer_frame=1 semantic_flavor_unchanged=1 actual_factory_frontier=1 viewer_cause_claim=0\n";
        }
        // Independent controls demonstrate the different census signatures:
        // adding one real semantic variant is not eviction, and optional CPU
        // bounds promotion preserves both variants and the native tuple.
        {
            auto& info = *f.infos.front(); auto flavor = f.flavor;
            auto masked = flavor; masked.material_alpha_mode = 2;
            auto before = source_miss_statistics; auto serial = Inputs::sNativeSceneSerial;
            auto variant = world(info, masked, residency, Inputs::sNativeSceneSerial, frame); REQUIRE(variant);
            CHECK_FALSE(variant.reused); CHECK(variant.owner->worlds.size() == 2);
            CHECK(info.state->revision() == revisions[0]); CHECK(Inputs::sNativeSceneSerial == serial + 1);
            checkMisses(before, source_miss_statistics, {0, 0, 0}, {0, 1, 0});
            const auto tuple = variant.owner->native_tuple;
            auto bounds = masked; bounds.cohort_bounds = true;
            CHECK(bounds.key() == masked.key()); before = source_miss_statistics; serial = Inputs::sNativeSceneSerial;
            auto promotion = world(info, bounds, residency, Inputs::sNativeSceneSerial, frame); REQUIRE(promotion);
            CHECK(promotion.reused); CHECK(promotion.owner->worlds.size() == 2);
            CHECK(promotion.owner->native_tuple == tuple); CHECK(Inputs::sNativeSceneSerial == serial + 1);
            checkMisses(before, source_miss_statistics, {0, 0, 0}, {0, 0, 1});
            before = source_miss_statistics; serial = Inputs::sNativeSceneSerial;
            auto original = world(info, flavor, residency, Inputs::sNativeSceneSerial, frame); REQUIRE(original);
            CHECK(original.reused); CHECK(original.owner == promotion.owner); CHECK(Inputs::sNativeSceneSerial == serial);
            checkMisses(before, source_miss_statistics, {0, 0, 0}, {0, 0, 0});
        }
        {
            auto& info = *f.infos[1]; auto flavor = f.flavor; flavor.indexed_materials = true;
            const auto before = source_miss_statistics; const auto serial = Inputs::sNativeSceneSerial;
            f.positions(*info.mVertexBuffer, true); info.mVertexBuffer->unmapBuffer();
            REQUIRE(info.state->revision() != revisions[1]);
            auto changed = world(info, flavor, residency, Inputs::sNativeSceneSerial, frame); REQUIRE(changed);
            CHECK_FALSE(changed.reused); CHECK(changed.owner->producer_revision == info.state->revision());
            CHECK(changed.owner->vertices != geometry[1].lock());
            CHECK(Inputs::sNativeSceneSerial == serial + 1);
            checkMisses(before, source_miss_statistics, {0, 2, 0}, {1, 0, 0});
        }
        // No GPU rendering is needed to prove this ownership boundary. Drop
        // every CPU description and original LL geometry/image owner; the
        // copied native-only tuples independently preserve exact generations.
        cpu_readers = {}; residency.clear();
        for (const auto& weak : metadata) CHECK(weak.expired());
        f.infos.clear(); f.materials.clear(); f.image.image = nullptr; f.white = nullptr;
        for (U32 row = 0; row < sources; ++row)
        { CHECK_FALSE(geometry[row].expired()); CHECK_FALSE(numeric[row].expired()); }
        CHECK_FALSE(diffuse.expired());
        // Real initialization uploads have independent frame-fence owners.
        // Settle/release them before asserting native-only-reader retirement.
        REQUIRE(f.device->waitUntilIdle(&f.error));
        gGL.frameFences().release();
        native_readers = {};
        // LLVB destruction queues wrappers for the next ordinary flush;
        // completed fences alone do not invoke that owner-side collector.
        LLVertexBuffer::flushBuffers();
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
        const auto resources_retired = [&]
        {
            for (U32 row = 0; row < sources; ++row)
                if (!geometry[row].expired() || !numeric[row].expired()) return false;
            return diffuse.expired();
        };
        while (!resources_retired() && std::chrono::steady_clock::now() < deadline) std::this_thread::yield();
        CHECK(resources_retired());
    }
}

TEST_CASE("Image withdrawal during upload revokes actual source and group publishers but preserves packets",
          "[almetal][pipeline-buffer-publication][native-publication][image-upload-withdraw]")
{
    struct WithdrawalObserver final : ALNativePublication::Observer
    {
        LLImageGL* image = nullptr;
        const ALMetalTexture* previous = nullptr;
        std::shared_ptr<ALNativePublication::State> source, group;
        unsigned writes = 0, withdrawals = 0, publications = 0;
        bool coherent = true;

        void nativePublicationChanged(ALNativePublication::Phase phase) noexcept override
        {
            coherent = coherent && on_main_thread();
            if (phase == ALNativePublication::Phase::will_write)
            {
                ++writes;
                // The real source/group observers subscribed before this audit.
                // Their publisher slots must be empty while backing is still live.
                coherent = coherent && image->getMetalTexture() == previous &&
                    source->dirty() && !source->publication() &&
                    group->dirty() && !group->publication();
            }
            else if (phase == ALNativePublication::Phase::withdrawn)
            {
                ++withdrawals;
                coherent = coherent && !image->getMetalTexture();
            }
            else ++publications;
        }
    };

    for (bool during_upload : {false, true})
        for (bool cleanup : {false, true})
            for (bool retain_packet : {false, true})
    {
        CAPTURE(during_upload, cleanup, retain_packet);
        GroupPublication f;
        auto& info = f.draw();
        auto packet = f.seal();
        REQUIRE(packet);
        REQUIRE(info.state->publication());
        REQUIRE(f.group->publication());
        REQUIRE_FALSE(info.state->dirty());
        REQUIRE_FALSE(f.group->dirty());
        REQUIRE(f.white->getMetalTexture());
        const auto* previous = f.white->getMetalTexture();
        std::weak_ptr<const ALMetalTexture> backing = f.white->getMetalTextureLease();
        const auto mutation = f.white->nativePublication().mutationRevision();
        const auto publication = f.white->nativePublication().publishedRevision();
        const auto source_revision = info.state->revision();
        const auto group_revision = f.group->revision();
        if (!retain_packet) packet.reset();

        // Initialization uploads have independent command/fence owners. Settle
        // those before testing whether caches or the explicit packet retain it.
        REQUIRE(f.device->waitUntilIdle(&f.error));
        gGL.frameFences().release();

        auto observer = std::make_shared<WithdrawalObserver>();
        observer->image = f.white;
        observer->previous = previous;
        observer->source = info.state;
        observer->group = f.group;
        f.white->nativePublication().observe(observer);
        if (during_upload) f.white->beginUpload();
        CHECK(f.white->getMetalTexture() == previous);
        if (cleanup) f.white->cleanup();
        else f.white->destroyGLTexture();

        // Inspect before endUpload: that method must not be needed to repair
        // a missed authoritative withdrawal or revoke a stale source publisher.
        CHECK_FALSE(f.white->getMetalTexture());
        CHECK(info.state->dirty());
        CHECK_FALSE(info.state->publication());
        CHECK(f.group->dirty());
        CHECK_FALSE(f.group->publication());
        CHECK(info.state->revision() > source_revision);
        CHECK(f.group->revision() > group_revision);
        CHECK(observer->writes == 1);
        CHECK(observer->withdrawals == 1);
        CHECK(observer->publications == 0);
        CHECK(observer->coherent);
        CHECK(f.white->nativePublication().mutationRevision() > mutation);
        CHECK(f.white->nativePublication().publishedRevision() > publication);
        if (during_upload) f.white->endUpload();
        CHECK_FALSE(f.white->getMetalTexture());
        CHECK_FALSE(info.state->publication());
        CHECK_FALSE(f.group->publication());

        if (retain_packet)
        {
            // This is the actual sealed group packet, not an extra image lease.
            // Its immutable native tuple must keep the withdrawn generation usable.
            auto retained = backing.lock();
            REQUIRE(retained);
            std::array<U8, 4> pixels{};
            REQUIRE(retained->readback(*f.device, 0, 0, {}, pixels.data(), 4, &f.error));
            INFO(f.error);
            CHECK((pixels == std::array<U8, 4>{255, 255, 255, 255}));
        }
        packet.reset();
        REQUIRE(f.device->waitUntilIdle(&f.error));
        gGL.frameFences().release();
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
        while (!backing.expired() && std::chrono::steady_clock::now() < deadline)
            std::this_thread::yield();
        CHECK(backing.expired());
    }
}

namespace ObservedImageProducer
{
namespace Scene = Inputs::ALScenePublicationNative;
namespace Group = Inputs::ALSceneGroupPublicationNative;
using Charge = ALNativeSourceWorkingSet::Resource::Charge;
template<class A, class B> bool sameOwner(const A& a, const B& b)
{ return !a.owner_before(b) && !b.owner_before(a); }

template<class Resources>
void checkImage(const Resources& resources, const std::shared_ptr<const ALMetalTexture>& image,
                Charge expected = Charge::authoritative_image)
{
    U32 images = 0;
    for (const auto& resource : resources)
    {
        if (sameOwner(resource.allocation, image))
        {
            ++images;
            CHECK(resource.bytes == image->estimatedAllocationBytes());
            CHECK(resource.charge == expected);
        }
        else CHECK(resource.charge == Charge::full);
    }
    CHECK(images == 1); // Repeated authored image roles retain one owner/capacity.
}
std::array<U8, 4> pixel(Publication& f, const ALMetalTexture& image)
{
    std::array<U8, 4> result{};
    REQUIRE(image.readback(*f.device, 0, 0, {}, result.data(), 4, &f.error));
    return result;
}
}

TEST_CASE("Observed image producers retain source and group under the exact native buffer budget",
          "[almetal][pipeline-buffer-publication][observed-image-charge]")
{
    using namespace ObservedImageProducer;
    SourceRecipes::Policy policy;
    for (U32 family : {0u, 2u})
    {
        CAPTURE(family);
        MaterialGroupPublication f(family);
        f.flavor.native_resources = false; f.flavor.cohort_source = true;
        auto& info = f.materialDraw(true);
        auto flavor = f.flavor;
        flavor.indexed_textures = family == 0; flavor.indexed_materials = family != 0;
        U64 buffer_bytes = 0;
        {
            // Resolve actual native capacities first, without deriving a budget
            // from the new charge flags or reproducing working-set accounting.
            ALNativeSourceWorkingSet sizing(32, 8ULL * 1024 * 1024, 2);
            auto seed = Scene::world(info, flavor, sizing, Inputs::sNativeSceneSerial, 1);
            REQUIRE(seed);
            buffer_bytes = seed.owner->vertices->length() + seed.owner->indices->length();
            CHECK_FALSE(seed.prototype->native_resource_source);
            if (family == 2)
            {
                const auto& material = seed.prototype->native_material_source;
                REQUIRE(material); REQUIRE(material->pbrLease(false)); REQUIRE(material->pbrLease(true));
                buffer_bytes += material->pbrLease(false)->length() + material->pbrLease(true)->length();
            }
            seed = {}; sizing.clear(); // No surviving transient may bypass the real retain below.
        }
        ALNativeSourceWorkingSet resident(32, buffer_bytes, 2);
        auto source = Scene::world(info, flavor, resident, Inputs::sNativeSceneSerial, 2);
        REQUIRE(source); REQUIRE(info.state->publication() == source.owner);
        auto packet = f.sealMaterial(resident, 2);
        REQUIRE(packet); REQUIRE(f.group->publication() == packet);
        REQUIRE(packet->native_tuple); REQUIRE(f.group_layout); REQUIRE(f.group_layout->resources);
        REQUIRE(f.group_layout->sources.size() == 1);
        const auto image = f.white->getMetalTextureLease(); REQUIRE(image);
        checkImage(source.owner->resources, image);
        REQUIRE(source.owner->native_tuple);
        checkImage(source.owner->native_tuple->resources, image);
        checkImage(packet->resources, image); checkImage(packet->native_tuple->resources, image);
        checkImage(*f.group_layout->resources, image);
        checkImage(f.group_layout->sources[0]->resources, image);
        const auto census = resident.stats();
        CHECK(census.entries == 2);
        CHECK(census.estimated_bytes == buffer_bytes);
        CHECK(census.referenced_estimated_bytes == buffer_bytes + image->estimatedAllocationBytes());
        CHECK(census.unique_resources == (family == 0 ? 3u : 5u));
        CHECK(census.retain_failures == 0);

        // The real source dedup and tuple reuse boundaries must retain a full
        // reservation even if an observed-image row is subsequently appended.
        auto mixed = *source.owner;
        Scene::account(mixed, image, image->estimatedAllocationBytes(), Charge::full);
        Scene::account(mixed, image, image->estimatedAllocationBytes(), Charge::authoritative_image);
        checkImage(mixed.resources, image, Charge::full);
        CHECK(Scene::nativeTuple(source.owner->resources, source.owner->native_tuple) == source.owner->native_tuple);
        auto changed_tuple = Scene::nativeTuple(mixed.resources, source.owner->native_tuple);
        REQUIRE(changed_tuple); CHECK(changed_tuple != source.owner->native_tuple);
        checkImage(changed_tuple->resources, image, Charge::full);
        CHECK(Scene::nativeTuple(changed_tuple->resources, changed_tuple) == changed_tuple);
    }
}

TEST_CASE("Observed image cache ownership withdraws before COW while actual packets preserve old pixels",
          "[almetal][pipeline-buffer-publication][observed-image-charge][native-publication]")
{
    using namespace ObservedImageProducer;
    struct BeforeWrite final : ALNativePublication::Observer
    {
        LLImageGL* image = nullptr;
        const ALMetalTexture* previous = nullptr;
        std::shared_ptr<ALNativePublication::State> source, group;
        U32 writes = 0; bool coherent = true;
        void nativePublicationChanged(ALNativePublication::Phase phase) noexcept override
        {
            if (phase != ALNativePublication::Phase::will_write) return;
            ++writes;
            coherent = coherent && image->getMetalTexture() == previous &&
                source->dirty() && !source->publication() && group->dirty() && !group->publication();
        }
    };
    SourceRecipes::Policy policy;
    for (bool retained_packet : {false, true})
    {
        CAPTURE(retained_packet);
        GroupPublication f; auto& info = f.draw();
        const U64 buffer_bytes = info.mVertexBuffer->getMetalVertexBuffer()->length() +
            info.mVertexBuffer->getMetalIndexBuffer()->length();
        ALNativeSourceWorkingSet resident(32, buffer_bytes, 2);
        auto packet = f.seal(resident, 1); REQUIRE(packet);
        REQUIRE(info.state->publication()); REQUIRE(f.group->publication());
        const auto* previous = f.white->getMetalTexture(); REQUIRE(previous);
        std::weak_ptr<const ALMetalTexture> weak_previous = f.white->getMetalTextureLease();
        CHECK((pixel(f, *previous) == std::array<U8, 4>{255, 255, 255, 255}));
        if (!retained_packet) packet.reset();
        // Commands/fences from initialization are independent readers, not
        // source-cache ownership. No extra image/tuple/source lease crosses the write.
        REQUIRE(f.device->waitUntilIdle(&f.error)); gGL.frameFences().release();
        auto observer = std::make_shared<BeforeWrite>();
        observer->image = f.white; observer->previous = previous;
        observer->source = info.state; observer->group = f.group;
        f.white->nativePublication().observe(observer);
        const auto cow_before = LLImageGL::metalPublicationStats();
        const std::array<U8, 4> changed{96, 96, 96, 255};
        REQUIRE(f.white->uploadMetalSubImage(changed.data(), 1, 1, 0, 0, 1, 1));
        const auto cow_after = LLImageGL::metalPublicationStats();
        CHECK(observer->writes == 1); CHECK(observer->coherent);
        CHECK_FALSE(info.state->publication()); CHECK_FALSE(f.group->publication());
        CHECK(cow_after.cow_attempts - cow_before.cow_attempts == (retained_packet ? 1u : 0u));
        CHECK(cow_after.cow_replacements - cow_before.cow_replacements == (retained_packet ? 1u : 0u));
        CHECK(cow_after.cow_allocation_failures == cow_before.cow_allocation_failures);
        CHECK(cow_after.cow_copy_failures == cow_before.cow_copy_failures);
        CHECK(cow_after.cow_retention_failures == cow_before.cow_retention_failures);
        CHECK((f.white->getMetalTexture() != previous) == retained_packet);
        REQUIRE(f.white->getMetalTexture()); CHECK(pixel(f, *f.white->getMetalTexture()) == changed);
        if (retained_packet)
        {
            auto old = Group::resolveCohortTexture(packet->native_tuple, previous);
            REQUIRE(old); CHECK((pixel(f, *old) == std::array<U8, 4>{255, 255, 255, 255}));
        }
        auto current = f.seal(resident, 2); REQUIRE(current);
        REQUIRE(info.state->publication()); REQUIRE(f.group->publication() == current);
        {
            const auto image = f.white->getMetalTextureLease(); REQUIRE(image);
            checkImage(current->resources, image); checkImage(current->native_tuple->resources, image);
            CHECK(resident.stats().estimated_bytes == buffer_bytes);
            CHECK(resident.stats().referenced_estimated_bytes == buffer_bytes + image->estimatedAllocationBytes());
        }
        packet.reset();
        REQUIRE(f.device->waitUntilIdle(&f.error)); gGL.frameFences().release();
        if (retained_packet)
        {
            const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
            while (!weak_previous.expired() && std::chrono::steady_clock::now() < deadline) std::this_thread::yield();
            CHECK(weak_previous.expired());
        }
    }
}

TEST_CASE("Actual covered shadow recipes and membership preserve only matching observed image proof",
          "[almetal][pipeline-buffer-publication][observed-image-charge][source-recipes]")
{
    using namespace ObservedImageProducer;
    using Coverage = ALMetalWorldSpotShadowCoverage;
    using Member = ALMetalShadowMembershipSource;
    using Range = ALMetalShadowMembershipRange;
    using Publisher = ALMetalShadowMembershipPublisher;
    SourceRecipes::Policy policy; Publication f; Inputs::LLDrawInfo info;
    info.mVertexBuffer = f.buffer(); info.mTexture.value = &f.image;
    const U64 buffer_bytes = info.mVertexBuffer->getMetalVertexBuffer()->length() +
        info.mVertexBuffer->getMetalIndexBuffer()->length();
    ALNativeSourceWorkingSet denied(0, buffer_bytes, 2);
    U32 builds = 0;
    const auto build = [&](auto& value) { ++builds; value = SourceRecipes::covered(info, f.white->getMetalTexture()); return true; };
    auto source = Scene::shadow(info, 7, Coverage::texture_mask, denied, Inputs::sNativeSceneSerial, 1, build);
    REQUIRE(source); REQUIRE(source.record); CHECK(builds == 1);
    const U64 identity = info.state->identity(), revision = info.state->revision();
    CHECK((*source.record)->hasObservedImagesFor(identity, revision));
    auto recipe = Scene::recipeFor(info, 1); REQUIRE(recipe); REQUIRE(recipe->shadows.size() == 1);
    CHECK(recipe->shadows[0].source->hasObservedImagesFor(identity, revision));
    std::weak_ptr<const Scene::Payload> expired = source.owner;
    source = {}; CHECK(expired.expired());
    ALNativeSourceWorkingSet resident(32, buffer_bytes, 2);
    const auto restores = Scene::recipe_statistics.shadow_restores;
    auto restored = Scene::shadow(info, 7, Coverage::texture_mask, resident, Inputs::sNativeSceneSerial, 2, build);
    REQUIRE(restored); CHECK(restored.reused); CHECK(builds == 1);
    CHECK(Scene::recipe_statistics.shadow_restores == restores + 1);
    REQUIRE(info.state->publication() == restored.owner);
    CHECK((*restored.record)->hasObservedImagesFor(identity, revision));
    CHECK_FALSE((*restored.record)->hasObservedImagesFor(identity + 1, revision));
    CHECK_FALSE((*restored.record)->hasObservedImagesFor(identity, revision + 1));
    const auto image = f.white->getMetalTextureLease(); REQUIRE(image);
    checkImage(restored.owner->resources, image); checkImage(restored.owner->native_tuple->resources, image);
    ALNativeFrameBudget budget; budget.beginFrame({.frame = 2});
    const auto record = *restored.record;
    const std::array rows{Member{info.state, identity, revision, record}};
    const std::array ranges{Range{7, Coverage::texture_mask, 0, 1}};
    Publisher publisher;
    auto membership = publisher.seal(rows, ranges, resident, budget, Inputs::sNativeSceneSerial, 2, 2);
    REQUIRE(membership); CHECK(membership.outcome == Publisher::Outcome::retained);
    checkImage(membership.membership->resources(), image);
    REQUIRE(membership.membership->members().size() == 1);
    CHECK(membership.membership->members()[0].record->hasObservedImagesFor(identity, revision));
    CHECK(resident.stats().estimated_bytes == buffer_bytes);
    CHECK(resident.stats().referenced_estimated_bytes == buffer_bytes + image->estimatedAllocationBytes());
    for (bool generic_record : {false, true})
    {
        CAPTURE(generic_record);
        auto other = std::make_shared<ALNativePublication::State>();
        auto control = record;
        if (generic_record)
        {
            std::vector<std::shared_ptr<const ALMetalTexture>> textures(record->textureLeases().begin(), record->textureLeases().end());
            control = ALMetalShadowSourceRecord::create(++Inputs::sNativeSceneSerial, record->prototype(),
                record->vertexLease(), record->indexLease(), std::move(textures));
            REQUIRE(control); CHECK_FALSE(control->hasObservedImagesFor(identity, revision));
        }
        REQUIRE(other->publish(other->revision(), control));
        // The SAME actual image backing gets no proof from native type, a
        // generic record, or a record certified for a different producer.
        const std::array mixed_rows{rows[0], Member{other, other->identity(), other->revision(), control}};
        const std::array mixed_ranges{Range{7, Coverage::texture_mask, 0, 2}};
        Publisher mixed_publisher;
        auto mixed = mixed_publisher.seal(mixed_rows, mixed_ranges, resident, budget, Inputs::sNativeSceneSerial, 2, 2);
        REQUIRE(mixed); CHECK(mixed.outcome == Publisher::Outcome::transient);
        checkImage(mixed.membership->resources(), image, Charge::full);
        CHECK(resident.stats().estimated_bytes == buffer_bytes);
    }
}

TEST_CASE("Actual group union rejects an invalid charge before a duplicate full reservation can hide it",
          "[almetal][pipeline-buffer-publication][observed-image-charge][resource-charge-boundary]")
{
    using namespace ObservedImageProducer;
    SourceRecipes::Policy policy;
    for (U32 family : {0u, 2u})
    {
        CAPTURE(family);
        MaterialGroupPublication f(family); f.flavor.native_resources = false;
        auto& info = f.materialDraw(true);
        ALNativeSourceWorkingSet resident(32, 8ULL * 1024 * 1024, 2);
        auto packet = f.sealMaterial(resident, 1); REQUIRE(packet);
        REQUIRE(f.group_layout); REQUIRE(f.group_layout->sources.size() == 1);
        const auto image = f.white->getMetalTextureLease(); REQUIRE(image);
        const auto append_bad_then_full = [&](auto& values)
        {
            const auto found = std::find_if(values.begin(), values.end(), [&](const auto& r) { return sameOwner(r.allocation, image); });
            REQUIRE(found != values.end());
            auto full = *found; full.charge = Charge::full;
            found->charge = static_cast<Charge>(255);
            values.push_back(std::move(full));
        };
        const auto stage = static_cast<std::size_t>(Group::FailureStage::resource_union);
        const auto before = Group::statistics.failure_stages[stage];
        f.group->invalidate();
        if (family == 0)
        {
            // Factory-created Source was originally nonconst. Corrupt only
            // copied CPU metadata, keeping the real native inputs unchanged.
            auto& values = const_cast<Group::Source&>(*f.group_layout->sources[0]).resources;
            const auto saved = values;
            append_bad_then_full(values); f.group_layout->resources.reset();
            CHECK_FALSE(f.sealMaterial(resident, 2));
            values = saved;
        }
        else
        {
            REQUIRE(packet->sources[0].world_owner);
            auto& values = const_cast<Scene::Payload&>(*packet->sources[0].world_owner).resources;
            const auto saved = values;
            append_bad_then_full(values);
            // Force the actual material world-source union, rather than a
            // weak-layout restoration that could reject the bad row earlier.
            f.group_layout.reset(); f.group_dependencies.reset();
            CHECK_FALSE(f.sealMaterial(resident, 2));
            values = saved;
        }
        CHECK(Group::statistics.failure_stages[stage] == before + 1);
        CHECK_FALSE(f.group->publication()); CHECK(info.state->publication());
        auto recovered = f.sealMaterial(resident, 3); REQUIRE(recovered);
        REQUIRE(f.group->publication() == recovered);
        checkImage(recovered->resources, image);
    }
}
