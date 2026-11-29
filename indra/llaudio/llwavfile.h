/**
 * @file llwavfile.h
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

#ifndef LL_WAVFILE_H
#define LL_WAVFILE_H

#include "stdtypes.h"
#include "llvorbisencode.h"

#include <span>
#include <string>
#include <vector>

namespace LLAudio
{
    // Decoder limit includes its allocation slack and the WAV header.
    inline const size_t MAX_WAV_BYTES = LLVORBIS_CLIP_REJECT_SIZE;

    struct WavFileRead
    {
        std::vector<U8> bytes;
        bool missing = false;
    };

    // An empty payload represents a failed read. Missing distinguishes an
    // absent cache entry from one that could not be read as stored.
    WavFileRead readWavFile(const std::string& filename);

    struct WavInfo
    {
        std::span<const U8> pcm;
        U16             channels        = 0;
        U32             sample_rate     = 0;
        U16             bits_per_sample = 0;
        U16             format_tag      = 0;  // 1 = PCM, 3 = IEEE float
    };

    // The returned PCM view borrows from bytes. Backends still decide which
    // WAV layouts to support.
    bool parseWav(std::span<const U8> bytes, WavInfo& out);
}

#endif
