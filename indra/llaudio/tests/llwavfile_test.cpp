/**
 * @file llwavfile_test.cpp
 * @brief Decoded WAV reads, in-memory parsing and FAudio buffer ownership.
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Copyright (C) 2026, Alchemy Viewer Project.
 * Licensed under the GNU Lesser General Public License version 2.1 only.
 * $/LicenseInfo$
 */

#include "linden_common.h"
#include "../llwavfile.h"
#include "../../test/namedtempfile.h"

#include <catch2/catch_test_macros.hpp>

#if LL_FAUDIO
#include "../llaudioengine_faudio.h"
#endif

#include <utility>

namespace
{
std::vector<U8> testWav()
{
    return {
        'R','I','F','F',40,0,0,0,'W','A','V','E',
        'f','m','t',' ',16,0,0,0,
        1,0,1,0,0x44,0xac,0,0,0x88,0x58,1,0,2,0,16,0,
        'd','a','t','a',4,0,0,0,1,2,3,4
    };
}
}

TEST_CASE("Decoded WAV read distinguishes bounded data from missing or unusable files", "[audio][wav]")
{
    const auto bytes = testWav();
    NamedTempFile source("alchemy-sound", [&](std::ostream& stream)
    {
        stream.write(reinterpret_cast<const char*>(bytes.data()), bytes.size());
    });
    const auto result = LLAudio::readWavFile(source.getPath().string());
    CHECK_FALSE(result.missing);
    CHECK(result.bytes == bytes);

    const auto absent = LLAudio::readWavFile((source.getPath() / "absent.wav").string());
    CHECK(absent.missing);
    CHECK(absent.bytes.empty());

    NamedTempFile empty("alchemy-empty-sound", "");
    const auto unreadable = LLAudio::readWavFile(empty.getPath().string());
    CHECK_FALSE(unreadable.missing);
    CHECK(unreadable.bytes.empty());

    NamedTempFile oversized("alchemy-oversized-sound", [](std::ostream& stream)
    {
        stream.seekp(LLAudio::MAX_WAV_BYTES);
        stream.put(0);
    });
    const auto too_large = LLAudio::readWavFile(oversized.getPath().string());
    CHECK_FALSE(too_large.missing);
    CHECK(too_large.bytes.empty());
}

TEST_CASE("WAV parsing borrows only the declared PCM chunk and bounds all chunks", "[audio][wav]")
{
    auto bytes = testWav();
    LLAudio::WavInfo info;
    REQUIRE(LLAudio::parseWav(bytes, info));
    CHECK(info.channels == 1);
    CHECK(info.sample_rate == 44100);
    CHECK(info.bits_per_sample == 16);
    CHECK(info.format_tag == 1);
    CHECK(info.pcm.size() == 4);
    CHECK(info.pcm.data() == bytes.data() + 44);

    SECTION("odd ancillary chunks include one padding byte")
    {
        const std::vector<U8> ancillary = {'J','U','N','K',1,0,0,0,7,0};
        bytes.insert(bytes.begin() + 12, ancillary.begin(), ancillary.end());
        bytes[4] += ancillary.size();
        REQUIRE(LLAudio::parseWav(bytes, info));
        CHECK(info.pcm.data() == bytes.data() + 44 + ancillary.size());
        CHECK(info.pcm.size() == 4);
    }
    SECTION("a truncated RIFF rejects the borrowed view")
    {
        bytes.pop_back();
        CHECK_FALSE(LLAudio::parseWav(bytes, info));
        CHECK(info.pcm.empty());
    }
    SECTION("a declared data extent beyond the RIFF rejects the borrowed view")
    {
        bytes[40] = 5;
        CHECK_FALSE(LLAudio::parseWav(bytes, info));
        CHECK(info.pcm.empty());
    }
    SECTION("an oversized fmt chunk is rejected without allocating its claimed size")
    {
        bytes[19] = 0xff;
        CHECK_FALSE(LLAudio::parseWav(bytes, info));
        CHECK(info.pcm.empty());
    }
}

#if LL_FAUDIO
TEST_CASE("FAudio takes ownership of WAV memory and submits only the PCM payload", "[audio][wav][faudio]")
{
    auto bytes = testWav();
    const U8* pcm = bytes.data() + 44;
    LLAudioBufferFAudio buffer;
    REQUIRE(buffer.loadWAV(std::move(bytes)));
    const auto& native = buffer.getFAudioBuffer();
    // Copy fields out of FAudio's packed structures before Catch binds references.
    const auto native_pcm = native.pAudioData;
    const auto native_bytes = native.AudioBytes;
    const auto sample_rate = buffer.getFormat().nSamplesPerSec;
    CHECK(native_pcm == pcm);
    REQUIRE(native_bytes == 4);
    CHECK(native_pcm[0] == 1);
    CHECK(native_pcm[3] == 4);
    CHECK(buffer.getLength() == 2);
    CHECK(sample_rate == 44100);
    CHECK(buffer.getBytesPerFrame() == 2);

    CHECK_FALSE(buffer.loadWAV({}));
    CHECK(buffer.getLength() == 0);
}
#endif
