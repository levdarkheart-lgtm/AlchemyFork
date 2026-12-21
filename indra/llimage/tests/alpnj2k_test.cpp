// Local opt-in decoder through the actual LLImageJ2C implementation.
// OpenJPEG is used only by the viewer's encoder/header parser. The comparison
// decoder is the retained OpenHTJ2K implementation, never an error fallback.
#include "linden_common.h"
#include "llimagej2c.h"
#include "decoder.hpp"
#include "openjpeg.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <thread>
#include <vector>

namespace
{
struct Startup
{
    bool available = false;
    bool defaultOpenHT = false;
    bool selected = false;
    bool sameSelectionAccepted = false;
    bool lateChangeRejected = false;
    std::string engine;
    std::string cache;
    std::string rawSuffix;
};

// This suite has its own executable. Other llimage_tests keep the unchanged
// default backend; no test-only reset or mutable production selector is needed.
const Startup& startup()
{
    static const Startup value = []
    {
        Startup out;
        out.available = LLImageJ2C::isPNJ2KAvailable();
        out.defaultOpenHT = !LLImageJ2C::isUsingPNJ2K();
        // Constructing an image or querying metadata must not lock selection.
        LLPointer<LLImageJ2C> beforeSelection = new LLImageJ2C;
        out.cache = LLImageJ2C::getCacheInfo();
        out.selected = LLImageJ2C::setUsePNJ2K(true);
        out.engine = LLImageJ2C::getEngineInfo();
        out.rawSuffix = LLImageJ2C::getRawCacheSuffix(); // cache binding freezes it
        out.sameSelectionAccepted = LLImageJ2C::setUsePNJ2K(true);
        out.lateChangeRejected = !LLImageJ2C::setUsePNJ2K(false);
        return out;
    }();
    return value;
}

void requireSelected()
{
    REQUIRE(startup().available);
    REQUIRE(startup().selected);
    REQUIRE(LLImageJ2C::isUsingPNJ2K());
}

struct Encoded
{
    U16 width = 0;
    U16 height = 0;
    S32 components = 0;
    std::vector<U8> pixels; // bottom-up, exactly as LLImageRaw stores it
    std::vector<U8> bytes;
};

Encoded encodeTexture(S32 components, bool reversible, U16 width = 64, U16 height = 32)
{
    Encoded result{width, height, components, {}, {}};
    result.pixels.resize(size_t(width) * height * components);
    for (U32 y = 0; y < height; ++y)
        for (U32 x = 0; x < width; ++x)
            for (S32 c = 0; c < components; ++c)
                result.pixels[(size_t(y) * width + x) * components + c] =
                    U8(x * 7 + y * 13 + c * 41 + ((x ^ y) * (c + 1)));
    LLPointer<LLImageRaw> raw = new LLImageRaw(width, height, S8(components));
    REQUIRE(raw->getData() != nullptr);
    std::copy(result.pixels.begin(), result.pixels.end(), raw->getData());
    LLPointer<LLImageJ2C> image = new LLImageJ2C;
    image->setReversible(reversible);
    REQUIRE(image->encode(raw, "issue157-pnj2k-test", 0.f));
    REQUIRE(image->getDataSize() > 0);
    result.bytes.assign(image->getData(), image->getData() + image->getDataSize());
    return result;
}

struct EncoderOutput
{
    std::vector<U8> bytes;
    size_t position = 0;
};

OPJ_SIZE_T writeEncoded(void* data, OPJ_SIZE_T count, void* context)
{
    auto& output = *static_cast<EncoderOutput*>(context);
    const size_t next = output.position + count;
    if (next > output.bytes.size()) output.bytes.resize(next);
    std::memcpy(output.bytes.data() + output.position, data, count);
    output.position = next;
    return count;
}

OPJ_BOOL seekEncoded(OPJ_OFF_T offset, void* context)
{
    if (offset < 0) return OPJ_FALSE;
    auto& output = *static_cast<EncoderOutput*>(context);
    output.position = size_t(offset);
    if (output.position > output.bytes.size()) output.bytes.resize(output.position);
    return OPJ_TRUE;
}

OPJ_OFF_T skipEncoded(OPJ_OFF_T count, void* context)
{
    auto& output = *static_cast<EncoderOutput*>(context);
    if (count < 0 && U64(-count) > output.position) return -1;
    if (!seekEncoded(OPJ_OFF_T(output.position) + count, context)) return -1;
    return count;
}

std::vector<U8> encodeTwelveBit(bool isSigned)
{
    opj_cparameters_t parameters;
    opj_set_default_encoder_parameters(&parameters);
    parameters.cod_format = OPJ_CODEC_J2K;
    parameters.cp_disto_alloc = 1;
    parameters.tcp_numlayers = 1;
    parameters.tcp_rates[0] = 0.f; // reversible, all coding passes
    parameters.numresolution = 4;
    parameters.tcp_mct = 0;
    opj_image_cmptparm_t component{};
    component.dx = component.dy = 1;
    component.w = 64;
    component.h = 32;
    component.prec = 12;
    component.sgnd = isSigned;
    std::unique_ptr<opj_image_t, decltype(&opj_image_destroy)> image(
        opj_image_create(1, &component, OPJ_CLRSPC_GRAY), opj_image_destroy);
    REQUIRE(image);
    image->x1 = 64;
    image->y1 = 32;
    for (U32 y = 0; y < 32; ++y)
        for (U32 x = 0; x < 64; ++x)
            image->comps[0].data[y * 64 + x] = S32((x * 53 + y * 29) % 4096) - (isSigned ? 2048 : 0);
    std::unique_ptr<opj_codec_t, decltype(&opj_destroy_codec)> codec(
        opj_create_compress(OPJ_CODEC_J2K), opj_destroy_codec);
    std::unique_ptr<opj_stream_t, decltype(&opj_stream_destroy)> stream(
        opj_stream_create(OPJ_J2K_STREAM_CHUNK_SIZE, OPJ_FALSE), opj_stream_destroy);
    REQUIRE(codec);
    REQUIRE(stream);
    EncoderOutput output;
    opj_stream_set_user_data(stream.get(), &output, nullptr);
    opj_stream_set_write_function(stream.get(), writeEncoded);
    opj_stream_set_seek_function(stream.get(), seekEncoded);
    opj_stream_set_skip_function(stream.get(), skipEncoded);
    REQUIRE(opj_setup_encoder(codec.get(), &parameters, image.get()));
    REQUIRE(opj_start_compress(codec.get(), image.get(), stream.get()));
    REQUIRE(opj_encode(codec.get(), stream.get()));
    REQUIRE(opj_end_compress(codec.get(), stream.get()));
    return output.bytes;
}

struct Decoded
{
    bool success = false;
    U32 width = 0;
    U32 height = 0;
    S32 components = 0;
    S32 discard = -1;
    std::string comment;
    std::vector<U8> pixels;
};

// No Catch assertions in this helper: concurrent callers report results back to
// the test thread. Every request has its own encoded/raw image and decoder.
Decoded decodePNJ(const std::vector<U8>& bytes, S32 discard = 0,
                  S32 first = 0, S32 count = 4, S32 maxBytes = 0)
{
    LLPointer<LLImageJ2C> image = new LLImageJ2C;
    auto* storage = image->allocateData(S32(bytes.size()));
    if (!storage)
        throw std::runtime_error("Unable to allocate encoded fixture");
    std::copy(bytes.begin(), bytes.end(), storage);
    image->updateData();
    image->setDiscardLevel(discard);
    image->setMaxBytes(maxBytes);
    LLPointer<LLImageRaw> raw = new LLImageRaw;
    Decoded result;
    result.success = image->decodeChannels(raw, 0.f, first, count);
    result.discard = image->getDiscardLevel();
    if (raw->getData())
    {
        result.width = raw->getWidth();
        result.height = raw->getHeight();
        result.components = raw->getComponents();
        result.comment = raw->getComment();
        result.pixels.assign(raw->getData(), raw->getData() + raw->getDataSize());
    }
    return result;
}

Decoded decodeOpenHT(const std::vector<U8>& bytes, U8 discard,
                     S32 first = 0, S32 count = 4)
{
    open_htj2k::openhtj2k_decoder decoder(bytes.data(), bytes.size(), discard, 1);
    decoder.parse();
    const U8 effective = std::min(discard, decoder.get_max_safe_reduce_NL());
    if (effective != discard)
    {
        decoder.init(bytes.data(), bytes.size(), effective, 1);
        decoder.parse();
    }
    struct Planes
    {
        std::vector<int32_t*> values;
        ~Planes() { for (auto* p : values) delete[] p; }
    } planes;
    std::vector<uint32_t> widths, heights;
    std::vector<uint8_t> depths;
    std::vector<bool> signs;
    decoder.invoke_line_based(planes.values, widths, heights, depths, signs);
    const S32 channels = std::min(S32(planes.values.size()) - first, count);
    if (first < 0 || channels <= 0 || widths.size() != planes.values.size() ||
        heights.size() != planes.values.size())
        throw std::runtime_error("Invalid reference output");
    Decoded result;
    result.success = true;
    result.width = widths[first];
    result.height = heights[first];
    result.components = channels;
    result.discard = effective;
    result.pixels.resize(size_t(result.width) * result.height * channels);
    for (U32 y = 0; y < result.height; ++y)
        for (U32 x = 0; x < result.width; ++x)
            for (S32 c = 0; c < channels; ++c)
                result.pixels[(size_t(y) * result.width + x) * channels + c] =
                    U8(planes.values[first + c][size_t(result.height - 1 - y) * result.width + x]);
    return result;
}

void compareLayout(const Decoded& a, const Decoded& b)
{
    REQUIRE(a.success);
    REQUIRE(b.success);
    REQUIRE(a.width == b.width);
    REQUIRE(a.height == b.height);
    REQUIRE(a.components == b.components);
    REQUIRE(a.discard == b.discard);
    REQUIRE(a.pixels.size() == b.pixels.size());
}

std::vector<U8> channelSubset(const Encoded& input, S32 first, S32 count)
{
    count = std::min(input.components - first, count);
    std::vector<U8> result(size_t(input.width) * input.height * count);
    for (size_t p = 0; p < size_t(input.width) * input.height; ++p)
        for (S32 c = 0; c < count; ++c)
            result[p * count + c] = input.pixels[p * input.components + first + c];
    return result;
}
}

TEST_CASE("PNJ2K startup selection is explicit immutable and cache-separated", "[alpnj2k]")
{
    requireSelected();
    CHECK(startup().defaultOpenHT);
    CHECK(startup().sameSelectionAccepted);
    CHECK(startup().lateChangeRejected);
    CHECK(startup().engine.find("pnj2k 0.3.0") != std::string::npos);
    CHECK(startup().rawSuffix == ".pnj2k-0.3.0-float-v1");
    CHECK(startup().cache.find("OpenJPEG") == 0);
    CHECK(startup().cache.size() < 32);
    CHECK(LLImageJ2C::isUsingPNJ2K());
}

TEST_CASE("PNJ2K preserves bottom-up primary bake auxiliary and channel subsets", "[alpnj2k]")
{
    requireSelected();
    for (S32 components : {1, 2, 3, 4, 5, 8})
    {
        const auto input = encodeTexture(components, true);
        for (S32 first : {0, 1, 4})
        {
            if (first >= components) continue;
            for (S32 count : {1, 4, 8})
            {
                CAPTURE(components, first, count);
                const auto actual = decodePNJ(input.bytes, 0, first, count);
                REQUIRE(actual.success);
                CHECK(actual.width == input.width);
                CHECK(actual.height == input.height);
                CHECK(actual.components == std::min(components - first, count));
                CHECK(actual.pixels == channelSubset(input, first, count));
                CHECK(actual.comment == "issue157-pnj2k-test");
            }
        }
    }
}

TEST_CASE("PNJ2K preserves the retained integer-to-U8 conversion for twelve-bit samples", "[alpnj2k]")
{
    requireSelected();
    for (bool isSigned : {false, true})
    {
        const auto input = encodeTwelveBit(isSigned);
        CAPTURE(isSigned);
        const auto actual = decodePNJ(input);
        const auto reference = decodeOpenHT(input, 0);
        compareLayout(actual, reference);
        CHECK(actual.pixels == reference.pixels);
    }
}

TEST_CASE("PNJ2K complete reduced output agrees with OpenHTJ2K", "[alpnj2k]")
{
    requireSelected();
    for (bool reversible : {false, true})
        for (S32 components : {3, 4, 5})
        {
            const auto input = encodeTexture(components, reversible, 128, 64);
            for (U8 discard : {U8(0), U8(1), U8(2), U8(3), U8(31)})
            {
                CAPTURE(reversible, components, discard);
                const auto actual = decodePNJ(input.bytes, discard);
                const auto reference = decodeOpenHT(input.bytes, discard);
                compareLayout(actual, reference);
                S32 largest = 0;
                for (size_t p = 0; p < actual.pixels.size(); ++p)
                    largest = std::max(largest, std::abs(S32(actual.pixels[p]) - S32(reference.pixels[p])));
                CHECK(largest <= (reversible ? 0 : 1));
            }
        }
}

TEST_CASE("PNJ2K honours progressive byte limits and later full refinement", "[alpnj2k]")
{
    requireSelected();
    const auto input = encodeTexture(4, false, 256, 128);
    const auto layout = ALJ2CLayout::parse(input.bytes.data(), S32(input.bytes.size()));
    REQUIRE(layout.isValid());
    REQUIRE(S32(input.bytes.size()) > layout.mHeaderLength + 32);
    // A legal main header can arrive before SOT (for example with long comment
    // or component headers). Preserve the retained decoder's success contract
    // at this boundary; absence of packet bytes must not expose later bytes.
    std::vector<U8> mainHeader(input.bytes.begin(), input.bytes.begin() + layout.mHeaderLength);
    Decoded headerReference;
    try { headerReference = decodeOpenHT(mainHeader, 2); }
    catch (const std::exception&) {} // rejected input remains a rejected control
    const auto headerActual = decodePNJ(input.bytes, 2, 0, 4, layout.mHeaderLength);
    CHECK(headerActual.success == headerReference.success);
    if (headerReference.success) compareLayout(headerActual, headerReference);
    else CHECK(headerActual.pixels.empty());
    for (S32 cut : {std::max(layout.mHeaderLength + 32, S32(input.bytes.size() / 4)),
                    S32(input.bytes.size() / 2), S32(input.bytes.size() - 2)})
    {
        CAPTURE(cut);
        REQUIRE(cut < S32(input.bytes.size()));
        std::vector<U8> prefix(input.bytes.begin(), input.bytes.begin() + cut);
        const auto limited = decodePNJ(input.bytes, 2, 0, 4, cut);
        const auto truncated = decodePNJ(prefix, 2);
        compareLayout(limited, truncated);
        CHECK(limited.pixels == truncated.pixels);
    }
    // A valid codestream in memory must not be used beyond its admitted prefix.
    const auto insufficient = decodePNJ(input.bytes, 0, 0, 4, 16);
    CHECK_FALSE(insufficient.success);
    CHECK(insufficient.pixels.empty());
    const auto full = decodePNJ(input.bytes);
    const auto reference = decodeOpenHT(input.bytes, 0);
    compareLayout(full, reference);
}

TEST_CASE("PNJ2K rejects malformed dimensions channels and recovers per request", "[alpnj2k]")
{
    requireSelected();
    const auto input = encodeTexture(4, true);
    for (auto range : {std::array<S32, 2>{-1, 4}, {8, 4}, {0, 0}, {0, -1}})
    {
        CAPTURE(range[0], range[1]);
        const auto invalid = decodePNJ(input.bytes, 0, range[0], range[1]);
        CHECK_FALSE(invalid.success);
        CHECK(invalid.pixels.empty());
    }
    const auto malformed = decodePNJ(std::vector<U8>(64, 0));
    CHECK_FALSE(malformed.success);
    CHECK(malformed.pixels.empty());

    auto giant = input.bytes;
    REQUIRE(giant.size() > 16);
    // SIZ Xsiz/Ysiz exceed every supported raw-image/resource bound. Reject
    // before allocating a decoded image, even though the body is otherwise valid.
    std::fill(giant.begin() + 8, giant.begin() + 16, U8(0xff));
    const auto oversized = decodePNJ(giant);
    CHECK_FALSE(oversized.success);
    CHECK(oversized.pixels.empty());
    const auto valid = decodePNJ(input.bytes);
    REQUIRE(valid.success);
    CHECK(valid.pixels == input.pixels);
    CHECK_FALSE(LLImageJ2C::setUsePNJ2K(false));
}

TEST_CASE("PNJ2K image requests can run concurrently without shared decoder state", "[alpnj2k]")
{
    requireSelected();
    const auto input = encodeTexture(5, true, 128, 64);
    struct WorkerResult { bool passed = true; bool threw = false; };
    std::array<WorkerResult, 4> results;
    std::vector<std::thread> threads;
    const auto primary = channelSubset(input, 0, 4);
    const auto auxiliary = channelSubset(input, 4, 1);
    for (size_t worker = 0; worker < results.size(); ++worker)
        threads.emplace_back([&, worker]
        {
            try
            {
                for (S32 repetition = 0; repetition < 8; ++repetition)
                {
                    const S32 first = repetition % 2 ? 4 : 0;
                    const auto decoded = decodePNJ(input.bytes, 0, first, 4);
                    results[worker].passed &= decoded.success &&
                        decoded.width == input.width && decoded.height == input.height &&
                        decoded.pixels == (first ? auxiliary : primary);
                }
            }
            catch (...) { results[worker].threw = true; }
        });
    for (auto& thread : threads) thread.join();
    for (const auto& result : results)
    {
        CHECK_FALSE(result.threw);
        CHECK(result.passed);
    }
}
