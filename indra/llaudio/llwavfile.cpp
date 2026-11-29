/**
 * @file llwavfile.cpp
 * @brief Tiny RIFF/WAVE loader shared by audio backends.
 *
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Alchemy Viewer Source Code
 * Copyright (C) 2026, Rye <rye@alchemyviewer.org>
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
 * $/LicenseInfo$
 */

#include "linden_common.h"

#include "llwavfile.h"

#include "llfile.h"

#include <cstring>
#include <new>

namespace
{
    inline U16 read_u16_le(const U8* p) { return (U16)p[0] | ((U16)p[1] << 8); }
    inline U32 read_u32_le(const U8* p)
    {
        return (U32)p[0] | ((U32)p[1] << 8) | ((U32)p[2] << 16) | ((U32)p[3] << 24);
    }
}

LLAudio::WavFileRead LLAudio::readWavFile(const std::string& filename)
{
    std::error_code error;
    LLFile file(filename, LLFile::in | LLFile::binary, error);
    if (!file)
    {
        return {{}, error == std::errc::no_such_file_or_directory || error == std::errc::not_a_directory};
    }

    const S64 size = file.size(error);
    if (error || size <= 0 || size > static_cast<S64>(MAX_WAV_BYTES))
    {
        return {};
    }

    WavFileRead result;
    try
    {
        result.bytes.resize(static_cast<size_t>(size));
    }
    catch (const std::bad_alloc&)
    {
        return {};
    }

    S64 offset = 0;
    while (offset < size)
    {
        const S64 got = file.read(result.bytes.data() + offset, size - offset, error);
        if (error == std::errc::interrupted)
        {
            continue;
        }
        if (got <= 0 || error)
        {
            return {};
        }
        offset += got;
    }

    return result;
}

bool LLAudio::parseWav(std::span<const U8> bytes, WavInfo& out)
{
    out = {};
    if (bytes.size() < 12 || bytes.size() > MAX_WAV_BYTES ||
        std::memcmp(bytes.data(), "RIFF", 4) != 0 ||
        std::memcmp(bytes.data() + 8, "WAVE", 4) != 0)
    {
        return false;
    }

    const size_t riff_size = read_u32_le(bytes.data() + 4);
    if (riff_size < 4 || riff_size > bytes.size() - 8)
    {
        return false;
    }

    WavInfo wav;
    auto chunks = bytes.subspan(12, riff_size - 4);
    while (chunks.size() >= 8)
    {
        const U8* header = chunks.data();
        const size_t size = read_u32_le(header + 4);
        chunks = chunks.subspan(8);
        if (size > chunks.size())
        {
            return false;
        }

        if (std::memcmp(header, "fmt ", 4) == 0)
        {
            if (size < 16)
            {
                return false;
            }
            wav.format_tag      = read_u16_le(chunks.data());
            wav.channels        = read_u16_le(chunks.data() + 2);
            wav.sample_rate     = read_u32_le(chunks.data() + 4);
            wav.bits_per_sample = read_u16_le(chunks.data() + 14);
        }
        else if (std::memcmp(header, "data", 4) == 0)
        {
            if (size == 0 || wav.channels == 0 || wav.sample_rate == 0)
            {
                return false;
            }

            wav.pcm = chunks.first(size);
            out = wav;
            return true;
        }

        const size_t padded_size = size + (size & 1);
        if (padded_size > chunks.size())
        {
            return false;
        }
        chunks = chunks.subspan(padded_size);
    }
    return false;
}
