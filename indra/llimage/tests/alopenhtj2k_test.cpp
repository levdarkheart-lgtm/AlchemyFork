// Required production decoder through the real LLImageJ2C implementation.
#include "linden_common.h"
#include "llimagej2c.h"
#include "alpreparedtexturecache.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <thread>
#include <unistd.h>
#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <vector>

namespace {
LLPointer<LLImageJ2C> losslessTexture(S32 components, std::vector<U8>& pixels, const char* comment = nullptr)
{
    LLPointer<LLImageRaw> raw = new LLImageRaw(64,32,components);
    pixels.resize(64*32*components);
    for (S32 y=0;y<32;++y)
        for (S32 x=0;x<64;++x)
            for (S32 c=0;c<components;++c)
                pixels[(y*64+x)*components+c] = U8(x*7+y*13+c*41);
    std::copy(pixels.begin(),pixels.end(),raw->getData());
    LLPointer<LLImageJ2C> j2c = new LLImageJ2C;
    j2c->setReversible(true);
    REQUIRE(j2c->encode(raw,comment,0.0f));
    j2c->setDiscardLevel(0);
    return j2c;
}
}

TEST_CASE("OpenHTJ2K reports the decoder without changing disk encoding identity", "[alopenhtj2k]")
{
    const auto engine=LLImageJ2C::getEngineInfo(), cache=LLImageJ2C::getCacheInfo();
    CHECK(engine.find("OpenHTJ2K 0.27.0 decode; ")==0);
    CHECK(cache.find("OpenJPEG")==0);
    CHECK(cache.size()<32);
    CHECK(engine!=cache);
}

TEST_CASE("OpenHTJ2K preserves bottom-up primary and baked auxiliary channels", "[alopenhtj2k]")
{
    for (S32 components : {1,2,3,4,5,8}) {
        CAPTURE(components);
        std::vector<U8> pixels;
        auto j2c=losslessTexture(components,pixels);
        for (S32 first : {0,4}) {
            if (first>=components) continue;
            CAPTURE(first);
            j2c->setDiscardLevel(0);
            LLPointer<LLImageRaw> out=new LLImageRaw;
            REQUIRE(j2c->decodeChannels(out,0.0f,first,4));
            REQUIRE(out->getWidth()==64);
            REQUIRE(out->getHeight()==32);
            const S32 count=std::min(4,components-first);
            REQUIRE(out->getComponents()==count);
            std::vector<U8> expected(64*32*count);
            for (size_t p=0;p<64*32;++p)
                for (S32 c=0;c<count;++c)
                    expected[p*count+c]=pixels[p*components+first+c];
            CHECK(std::equal(expected.begin(),expected.end(),out->getData()));
        }
    }
}

TEST_CASE("OpenHTJ2K rejects an invalid channel and can decode a later valid request", "[alopenhtj2k]")
{
    std::vector<U8> pixels;
    auto j2c=losslessTexture(4,pixels);
    LLPointer<LLImageRaw> out=new LLImageRaw;
    CHECK_FALSE(j2c->decodeChannels(out,0.0f,8,4));
    CHECK(out->getData()==nullptr);
    j2c->setDiscardLevel(0);
    REQUIRE(j2c->decode(out,0.0f));
    REQUIRE(out->getData()!=nullptr);
    CHECK(std::equal(pixels.begin(),pixels.end(),out->getData()));
}

namespace {
struct PreparedCodecFixture
{
    std::string directory;
    PreparedCodecFixture()
    {
        char pattern[] = "/tmp/alchemy-prepared-codec-XXXXXX";
        auto path = mkdtemp(pattern);
        if (!path) throw std::runtime_error("prepared codec temporary directory");
        directory = std::filesystem::canonical(path).string();
        ALPreparedTextureCache::configure(directory, 4 * 1024 * 1024);
    }
    ~PreparedCodecFixture()
    {
        ALPreparedTextureCache::shutdown();
        std::error_code ec;
        std::filesystem::remove_all(directory, ec);
    }
};
template<typename Predicate> bool waitPrepared(Predicate predicate)
{
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    do
    {
        if (predicate(ALPreparedTextureCache::snapshot())) return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    } while (std::chrono::steady_clock::now() < end);
    return false;
}
}

TEST_CASE_METHOD(PreparedCodecFixture,
    "Prepared OpenHT primary hits preserve real raw pixels comments and wavelet discard",
    "[alopenhtj2k][prepared-cache]")
{
    REQUIRE(waitPrepared([](auto s) { return s.ready; }));
    for (S32 components : {3, 4})
    {
        std::vector<U8> original;
        auto j2c = losslessTexture(components, original, "prepared-cache comment");
        for (S32 discard : {0, 1, 3, 8})
        {
            CAPTURE(components, discard);
            LLPointer<LLImageRaw> reference = new LLImageRaw;
            j2c->setMaxBytes(0);
            j2c->setDiscardLevel(discard);
            REQUIRE(j2c->decode(reference, 0.f)); // Direct callers have no cache access.
            CHECK(reference->mComment == "prepared-cache comment");
            const auto achieved = j2c->getDiscardLevel();
            const std::vector<U8> expected(reference->getData(),
                                            reference->getData() + reference->getDataSize());
            const auto before = ALPreparedTextureCache::snapshot();
            ALPreparedTextureCache::AccessScope access(true);
            LLPointer<LLImageRaw> first = new LLImageRaw;
            j2c->setDiscardLevel(discard);
            REQUIRE(j2c->decode(first, 0.f));
            REQUIRE(waitPrepared([&](auto s) { return (s.writes > before.writes || s.hits > before.hits) && !s.queuedBytes; }));
            const auto stored = ALPreparedTextureCache::snapshot();
            LLPointer<LLImageRaw> hit = new LLImageRaw;
            j2c->setDiscardLevel(discard);
            REQUIRE(j2c->decode(hit, 0.f));
            CHECK(ALPreparedTextureCache::snapshot().hits == stored.hits + 1);
            CHECK(hit->getWidth() == reference->getWidth());
            CHECK(hit->getHeight() == reference->getHeight());
            CHECK(hit->getComponents() == components);
            REQUIRE(hit->getDataSize() == reference->getDataSize());
            CHECK(std::equal(expected.begin(), expected.end(), hit->getData()));
            CHECK(hit->mComment == reference->mComment);
            CHECK(j2c->getDiscardLevel() == achieved);
            {
                const auto hits = ALPreparedTextureCache::snapshot().hits;
                ALPreparedTextureCache::AccessScope direct(false);
                j2c->setDiscardLevel(discard);
                LLPointer<LLImageRaw> bypass = new LLImageRaw;
                REQUIRE(j2c->decode(bypass, 0.f));
                CHECK(ALPreparedTextureCache::snapshot().hits == hits);
                CHECK(std::equal(expected.begin(), expected.end(), bypass->getData()));
            }
            CHECK(ALPreparedTextureCache::permitted());
        }
    }
}

TEST_CASE_METHOD(PreparedCodecFixture,
    "Prepared eligibility excludes direct limited auxiliary and other-component calls",
    "[alopenhtj2k][prepared-cache]")
{
    REQUIRE(waitPrepared([](auto s) { return s.ready; }));
    for (S32 components : {1, 2, 5, 8})
    {
        std::vector<U8> original;
        auto j2c = losslessTexture(components, original);
        ALPreparedTextureCache::AccessScope access(true);
        LLPointer<LLImageRaw> raw = new LLImageRaw;
        REQUIRE(j2c->decode(raw, 0.f));
        CHECK(ALPreparedTextureCache::snapshot().misses == 0);
        CHECK(ALPreparedTextureCache::snapshot().queuedBytes == 0);
    }
    std::vector<U8> original;
    auto j2c = losslessTexture(4, original);
    LLPointer<LLImageRaw> raw = new LLImageRaw;
    REQUIRE(j2c->decode(raw, 0.f));
    CHECK(ALPreparedTextureCache::snapshot().misses == 0);
    ALPreparedTextureCache::AccessScope access(true);
    j2c->setMaxBytes(j2c->getDataSize() - 1);
    raw = new LLImageRaw;
    (void)j2c->decode(raw, 0.f); // Existing progressive success/failure remains authoritative.
    CHECK(ALPreparedTextureCache::snapshot().misses == 0);
    CHECK(ALPreparedTextureCache::snapshot().queuedBytes == 0);
    j2c->setMaxBytes(0);
    raw = new LLImageRaw;
    CHECK_FALSE(j2c->decodeChannels(raw, 0.f, 4, 4));
    CHECK(raw->getData() == nullptr);
    CHECK(ALPreparedTextureCache::snapshot().misses == 0);
}

TEST_CASE_METHOD(PreparedCodecFixture,
    "Prepared corrupt storage falls back to genuine OpenHT and repairs only its entry",
    "[alopenhtj2k][prepared-cache]")
{
    REQUIRE(waitPrepared([](auto s) { return s.ready; }));
    std::vector<U8> expected;
    auto j2c = losslessTexture(3, expected, "prepared fallback");
    ALPreparedTextureCache::AccessScope access(true);
    LLPointer<LLImageRaw> first = new LLImageRaw;
    REQUIRE(j2c->decode(first, 0.f));
    REQUIRE(waitPrepared([](auto s) { return s.writes == 1 && !s.queuedBytes; }));
    std::vector<std::filesystem::path> entries;
    for (const auto& entry : std::filesystem::directory_iterator(directory))
        if (entry.is_regular_file() && entry.file_size() > 128) entries.push_back(entry.path());
    REQUIRE(entries.size() == 1);
    {
        std::fstream corrupt(entries.front(), std::ios::in | std::ios::out | std::ios::binary);
        REQUIRE(corrupt.good());
        corrupt.put('X');
        REQUIRE(corrupt.good());
    }
    const auto before = ALPreparedTextureCache::snapshot();
    LLPointer<LLImageRaw> recovered = new LLImageRaw;
    j2c->setDiscardLevel(0);
    REQUIRE(j2c->decode(recovered, 0.f));
    REQUIRE(recovered->getDataSize() == S32(expected.size()));
    CHECK(std::equal(expected.begin(), expected.end(), recovered->getData()));
    CHECK(recovered->mComment == "prepared fallback");
    CHECK(ALPreparedTextureCache::snapshot().hits == before.hits);
    CHECK(ALPreparedTextureCache::snapshot().errors > before.errors);
    REQUIRE(waitPrepared([&](auto s) { return s.writes > before.writes && !s.queuedBytes; }));
    LLPointer<LLImageRaw> hit = new LLImageRaw;
    j2c->setDiscardLevel(0);
    REQUIRE(j2c->decode(hit, 0.f));
    CHECK(ALPreparedTextureCache::snapshot().hits == before.hits + 1);
    CHECK(std::equal(expected.begin(), expected.end(), hit->getData()));
}
