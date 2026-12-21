/**
 * @file llimagej2coj.cpp
 * @brief OpenHTJ2K pixel decoding with OpenJPEG header and encoding support.
 *
 * $LicenseInfo:firstyear=2006&license=viewerlgpl$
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

#if defined(AL_EXPERIMENTAL_OPENHTJ2K) && !AL_EXPERIMENTAL_OPENHTJ2K
#error "Alchemy requires OpenHTJ2K texture pixel decoding; the retired AL_EXPERIMENTAL_OPENHTJ2K option cannot be OFF"
#endif

#include "linden_common.h"
#include "llimagej2coj.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <memory>
#include <vector>

#include "decoder.hpp"
#include <limits>
#include <stdexcept>

#if defined(AL_EXPERIMENTAL_PNJ2K) && AL_EXPERIMENTAL_PNJ2K
#include "pnj2k.h"
#endif

// this is defined so that we get static linking.
#include "openjpeg.h"

namespace
{
constexpr U8 DECODE_PNJ2K = 1;
constexpr U8 DECODE_FROZEN = 2;
std::atomic<U8> sDecodeBackend{0};

bool freezeDecodeBackend()
{
    return (sDecodeBackend.fetch_or(DECODE_FROZEN, std::memory_order_relaxed) & DECODE_PNJ2K) != 0;
}
}

// The startup setting is deliberately not consulted from a frame/update loop.
bool LLImageJ2C::setUsePNJ2K(bool enabled)
{
    if (enabled && !isPNJ2KAvailable()) return false;
    U8 state = sDecodeBackend.load(std::memory_order_relaxed);
    for (;;)
    {
        if (bool(state & DECODE_PNJ2K) == enabled) return true;
        if (state & DECODE_FROZEN) return false;
        const U8 desired = enabled ? DECODE_PNJ2K : 0;
        if (sDecodeBackend.compare_exchange_weak(state, desired, std::memory_order_relaxed)) return true;
    }
}

bool LLImageJ2C::isUsingPNJ2K()
{
    return (sDecodeBackend.load(std::memory_order_relaxed) & DECODE_PNJ2K) != 0;
}

bool LLImageJ2C::isPNJ2KAvailable()
{
#if defined(AL_EXPERIMENTAL_PNJ2K) && AL_EXPERIMENTAL_PNJ2K
    return true;
#else
    return false;
#endif
}

const char* LLImageJ2C::getRawCacheSuffix()
{
    // Compressed bytes keep getCacheInfo(); only decoded preview pixels need
    // their own namespace. Establishing that namespace also binds the backend.
    return freezeDecodeBackend() ? ".pnj2k-0.3.0-float-v1" : "";
}

// Factory function: see declaration in llimagej2c.cpp
LLImageJ2CImpl* fallbackCreateLLImageJ2CImpl()
{
    return new LLImageJ2COJ();
}

std::string LLImageJ2COJ::getEngineInfo() const
{
    if (LLImageJ2C::isUsingPNJ2K())
    {
        return std::string("pnj2k 0.3.0 floating-point decode (Experimental); ") + getCacheInfo();
    }
    return std::string("OpenHTJ2K 0.27.0 decode; ") + getCacheInfo();
}

std::string LLImageJ2COJ::getCacheInfo() const
{
#ifdef OPENJPEG_VERSION
    return std::string("OpenJPEG: " OPENJPEG_VERSION ", Runtime: ")
        + opj_version();
#else
    return std::string("OpenJPEG runtime: ") + opj_version();
#endif
}

#if WANT_VERBOSE_OPJ_SPAM
// Return string from message, eliminating final \n if present
static std::string chomp(const char* msg)
{
    // stomp trailing \n
    std::string message = msg ? msg : "";
    if (!message.empty())
    {
        size_t last = message.size() - 1;
        if (message[last] == '\n')
        {
            message.resize(last);
        }
    }
    return message;
}
#endif

class JPEG2KBase
{
public:
    JPEG2KBase() = default;

    U8*         buffer = nullptr;
    OPJ_SIZE_T  size = 0;
    OPJ_OFF_T   offset = 0;
    // Recent OpenJPEG error/warning messages, captured by error_callback and
    // warning_callback so they can be propagated to LLImageJ2C::setLastError.
    // We keep the last few because an error is almost always preceded by a
    // warning that identifies the marker / state — that's what tells us
    // *which* of the 9 "Stream too short" sites in j2k.c actually fired.
    std::vector<std::string> message_log;

    void appendMessage(const char* msg)
    {
        std::string m = msg ? msg : "";
        if (!m.empty() && m.back() == '\n')
            m.pop_back();
        if (m.empty())
            return;
        message_log.push_back(std::move(m));
        constexpr size_t MAX_KEPT = 4;
        if (message_log.size() > MAX_KEPT)
            message_log.erase(message_log.begin(),
                              message_log.begin() + (message_log.size() - MAX_KEPT));
    }

    std::string joinedMessages() const
    {
        std::string out;
        for (size_t i = 0; i < message_log.size(); ++i)
        {
            if (i) out += " | ";
            out += message_log[i];
        }
        return out;
    }
};

/**
 * OpenJPEG callbacks. client_data is the owning JPEG2KBase* so messages get
 * threaded into its ring buffer for later propagation. Always on (no
 * WANT_VERBOSE_OPJ_SPAM guard) — release builds still want to know why a
 * decode failed.
 */
void error_callback(const char* msg, void* client_data)
{
    if (client_data)
    {
        static_cast<JPEG2KBase*>(client_data)->appendMessage(msg);
    }
#if WANT_VERBOSE_OPJ_SPAM
    LL_WARNS() << "LLImageJ2COJ: " << chomp(msg) << LL_ENDL;
#endif
}
void warning_callback(const char* msg, void* client_data)
{
    if (client_data)
    {
        static_cast<JPEG2KBase*>(client_data)->appendMessage(msg);
    }
#if WANT_VERBOSE_OPJ_SPAM
    LL_WARNS() << "LLImageJ2COJ: " << chomp(msg) << LL_ENDL;
#endif
}
void info_callback(const char* msg, void*)
{
#if WANT_VERBOSE_OPJ_SPAM
    LL_INFOS() << "LLImageJ2COJ: " << chomp(msg) << LL_ENDL;
#endif
}

// Divide a by 2 to the power of b and round upwards
int ceildivpow2(int a, int b)
{
    return (a + (1 << b) - 1) >> b;
}

static OPJ_SIZE_T opj_read(void * buffer, OPJ_SIZE_T bytes, void* user_data)
{
    llassert(user_data && buffer);

    JPEG2KBase* jpeg_codec = static_cast<JPEG2KBase*>(user_data);

    if (jpeg_codec->offset < 0 || static_cast<OPJ_SIZE_T>(jpeg_codec->offset) >= jpeg_codec->size)
    {
        jpeg_codec->offset = jpeg_codec->size;
        return static_cast<OPJ_SIZE_T>(-1); // Indicate EOF
    }

    OPJ_SIZE_T remainder = jpeg_codec->size - static_cast<OPJ_SIZE_T>(jpeg_codec->offset);
    OPJ_SIZE_T to_read = (bytes < remainder) ? bytes : remainder;

    memcpy(buffer, jpeg_codec->buffer + jpeg_codec->offset, to_read);
    jpeg_codec->offset += to_read;

    return to_read;
}

static OPJ_SIZE_T opj_write(void * buffer, OPJ_SIZE_T bytes, void* user_data)
{
    llassert(user_data && buffer);

    JPEG2KBase* jpeg_codec = static_cast<JPEG2KBase*>(user_data);
    OPJ_OFF_T required_offset = jpeg_codec->offset + static_cast<OPJ_OFF_T>(bytes);

    // Overflow check
    if (required_offset < jpeg_codec->offset)
        return 0; // Overflow detected

    // Resize if needed (exponential growth)
    if (required_offset > static_cast<OPJ_OFF_T>(jpeg_codec->size))
    {
        OPJ_SIZE_T new_size = jpeg_codec->size ? jpeg_codec->size : 1024;
        while (required_offset > static_cast<OPJ_OFF_T>(new_size))
            new_size *= 2;

        const OPJ_SIZE_T MAX_BUFFER_SIZE = 512 * 1024 * 1024; // 512 MB, increase if needed
        if (new_size > MAX_BUFFER_SIZE) return 0;

        U8* new_buffer = (U8*)ll_aligned_malloc_16(new_size);
        if (!new_buffer) return 0; // Allocation failed

        if (jpeg_codec->offset > 0)
            memcpy(new_buffer, jpeg_codec->buffer, static_cast<size_t>(jpeg_codec->offset));

        ll_aligned_free_16(jpeg_codec->buffer);
        jpeg_codec->buffer = new_buffer;
        jpeg_codec->size = new_size;
    }

    memcpy(jpeg_codec->buffer + jpeg_codec->offset, buffer, static_cast<size_t>(bytes));
    jpeg_codec->offset = required_offset;
    return bytes;
}

static OPJ_OFF_T opj_skip(OPJ_OFF_T bytes, void* user_data)
{
    llassert(user_data);
    JPEG2KBase* jpeg_codec = static_cast<JPEG2KBase*>(user_data);

    OPJ_OFF_T new_offset = jpeg_codec->offset + bytes;

    if (new_offset < 0 || new_offset > static_cast<OPJ_OFF_T>(jpeg_codec->size))
    {
        // Clamp and indicate EOF or error
        jpeg_codec->offset = llclamp<OPJ_OFF_T>(new_offset, 0, static_cast<OPJ_OFF_T>(jpeg_codec->size));
        return (OPJ_OFF_T)-1;
    }

    jpeg_codec->offset = new_offset;
    return bytes;
}

static OPJ_BOOL opj_seek(OPJ_OFF_T offset, void * user_data)
{
    llassert(user_data);
    JPEG2KBase* jpeg_codec = static_cast<JPEG2KBase*>(user_data);

    if (offset < 0 || offset > static_cast<OPJ_OFF_T>(jpeg_codec->size))
        return OPJ_FALSE;

    jpeg_codec->offset = offset;
    return OPJ_TRUE;
}

static void opj_free_user_data(void * user_data)
{
    llassert(user_data);

    JPEG2KBase* jpeg_codec = static_cast<JPEG2KBase*>(user_data);
    // Don't free, data is managed externally
    jpeg_codec->buffer = nullptr;
    jpeg_codec->size = 0;
    jpeg_codec->offset = 0;
}

static void opj_free_user_data_write(void * user_data)
{
    llassert(user_data);

    JPEG2KBase* jpeg_codec = static_cast<JPEG2KBase*>(user_data);
    // Free, data was allocated here
    if (jpeg_codec->buffer)
    {
        ll_aligned_free_16(jpeg_codec->buffer);
        jpeg_codec->buffer = nullptr;
    }
    jpeg_codec->size = 0;
    jpeg_codec->offset = 0;
}


// OpenJPEG main-header parsing only. Texture pixels always use OpenHTJ2K.
class JPEG2KDecode : public JPEG2KBase
{
public:

    JPEG2KDecode(S8 discardLevel)
    {
        memset(&parameters, 0, sizeof(opj_dparameters_t));
        opj_set_default_decoder_parameters(&parameters);
        parameters.cp_reduce = discardLevel;
    }

    ~JPEG2KDecode()
    {
        if (decoder)
        {
            opj_destroy_codec(decoder);
        }
        decoder = nullptr;

        if (image)
        {
            opj_image_destroy(image);
        }
        image = nullptr;

        if (stream)
        {
            opj_stream_destroy(stream);
        }
        stream = nullptr;

        if (codestream_info)
        {
            opj_destroy_cstr_info(&codestream_info);
        }
        codestream_info = nullptr;
    }

    bool readHeader(
        U8* data,
        U32 dataSize,
        S32& widthOut,
        S32& heightOut,
        S32& components)
    {
        parameters.flags |= OPJ_DPARAMETERS_DUMP_FLAG;

        decoder = opj_create_decompress(OPJ_CODEC_J2K);

        /* catch events using our callbacks and give a local context */
        opj_set_error_handler(decoder, error_callback, this);
        opj_set_warning_handler(decoder, warning_callback, this);
        opj_set_info_handler(decoder, info_callback, this);

        if (!opj_setup_decoder(decoder, &parameters))
        {
            return false;
        }

        if (stream)
        {
            opj_stream_destroy(stream);
        }

        stream = opj_stream_create(dataSize, OPJ_TRUE);
        if (!stream)
        {
            return false;
        }

        opj_stream_set_user_data(stream, this, opj_free_user_data);
        opj_stream_set_user_data_length(stream, dataSize);
        opj_stream_set_read_function(stream, opj_read);
        opj_stream_set_write_function(stream, opj_write);
        opj_stream_set_skip_function(stream, opj_skip);
        opj_stream_set_seek_function(stream, opj_seek);

        buffer = data;
        size = dataSize;
        offset = 0;

        // enable decoding partially loaded images
        opj_decoder_set_strict_mode(decoder, OPJ_FALSE);

        /* Read the main header of the codestream and if necessary the JP2 boxes*/
        if (!opj_read_header(stream, decoder, &image))
        {
            // On failure, OpenJPEG may have already destroyed *p_image.
            // Null it out so our destructor doesn't double-free.
            image = nullptr;
            return false;
        }

        codestream_info = opj_get_cstr_info(decoder);

        if (!codestream_info)
        {
            return false;
        }

        U32 tileDimX = codestream_info->tdx;
        U32 tileDimY = codestream_info->tdy;
        U32 tilesW = codestream_info->tw;
        U32 tilesH = codestream_info->th;

        widthOut = S32(tilesW * tileDimX);
        heightOut = S32(tilesH * tileDimY);
        components = codestream_info->nbcomps;

        return true;
    }


    std::string getLastError() const { return joinedMessages(); }


private:
    opj_dparameters_t         parameters;
    opj_image_t*              image = nullptr;
    opj_codec_t*              decoder = nullptr;
    opj_stream_t*             stream = nullptr;
    opj_codestream_info_v2_t* codestream_info = nullptr;

};

class JPEG2KEncode : public JPEG2KBase
{
public:
    const OPJ_UINT32 TILE_SIZE = 64 * 64 * 3;

    JPEG2KEncode(const char* comment_text_in, bool reversible)
    {
        memset(&parameters, 0, sizeof(opj_cparameters_t));

        opj_set_default_encoder_parameters(&parameters);
        parameters.cod_format = OPJ_CODEC_J2K;
        // Match KDU's default progression order (LRCP). With byte-range
        // streaming (the SL fetch model), LRCP gives the decoder a rough
        // quality across all resolutions from the first packets, which is
        // what KDU-encoded server textures produce and what the texture
        // system expects. RLCP (resolution-major) would deliver full
        // quality of the lowest resolution first, then nothing for the
        // higher resolutions until enough bytes arrive -- a structurally
        // different partial-decode experience.
        parameters.prog_order = OPJ_LRCP;
        parameters.cp_disto_alloc = 1;    // enable rate allocation by distortion
        parameters.max_cs_size = 0;       // do not cap max size because we're using tcp_rates and also irrelevant with lossless.

        // 5-3 wavelet for reversible (lossless) mode, 9-7 for irreversible.
        // Layer rates and layer count are computed in encode() once the image
        // dimensions are known (KDU-parity byte-budget tiers).
        parameters.irreversible = reversible ? 0 : 1;

        comment_text = comment_text_in ? strdup(comment_text_in) : nullptr;

        parameters.cp_comment = comment_text ? comment_text : (char*)"no comment";
        llassert(parameters.cp_comment);
    }

    ~JPEG2KEncode()
    {
        if (encoder)
        {
            opj_destroy_codec(encoder);
        }
        encoder = nullptr;

        if (image)
        {
            opj_image_destroy(image);
        }
        image = nullptr;

        if (stream)
        {
            // opj_stream_destroy invokes opj_free_user_data_write, which frees
            // buffer and nulls it. The buffer-free guard below catches the
            // path where we allocated buffer but stream creation failed before
            // it was attached.
            opj_stream_destroy(stream);
        }
        stream = nullptr;

        if (buffer)
        {
            ll_aligned_free_16(buffer);
            buffer = nullptr;
        }

        if (comment_text)
        {
            free(comment_text);
        }
        comment_text = nullptr;
    }

    bool encode(const LLImageRaw& rawImageIn, LLImageJ2C &compressedImageOut)
    {
        LLImageDataCopyLock lock(&rawImageIn, &compressedImageOut);

        if (!setImage(rawImageIn))
        {
            return false;
        }

        encoder = opj_create_compress(OPJ_CODEC_J2K);

        /* catch events using our callbacks and give a local context */
        opj_set_error_handler(encoder, error_callback, this);
        opj_set_warning_handler(encoder, warning_callback, this);
        opj_set_info_handler(encoder, info_callback, this);

        // Enable the irreversible color transform (YCbCr) for RGB/RGBA. OpenJPEG
        // applies it to the first three components only, leaving alpha alone.
        // Grayscale (1) and gray+alpha (2) have no color transform.
        parameters.tcp_mct = (image->numcomps >= 3) ? 1 : 0;

        // KDU-parity perceptual band weighting (approximation). KDU's
        // Cband_weights:Ck=... assigns a per-subband importance scalar that
        // biases rate-distortion allocation toward bands the eye is most
        // sensitive to. The Alchemy OJ patch exposes a coarser
        // per-component weighting via opj_set_component_weights() -- the
        // dominant perceptual effect is "luma matters more than chroma at
        // the same byte budget," which a per-component scalar captures.
        // Numbers below are the average of KDU's per-band weights for the
        // EPFL-15cm/300dpi profile, normalised so luma=1.0. Lossless
        // (irreversible=0) skips weighting -- it'd just slow down the
        // encoder without changing the bit-exact output.
        if (parameters.irreversible && image->numcomps >= 3)
        {
            const OPJ_UINT32 nw = (image->numcomps < 4U) ? image->numcomps : 4U;
            OPJ_FLOAT32 weights[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
            weights[0] = 1.00f; // Y / luma
            weights[1] = 0.30f; // Cb / blue-chroma
            weights[2] = 0.30f; // Cr / red-chroma
            if (nw >= 4)
            {
                weights[3] = 1.00f; // alpha (not part of MCT/YCC)
            }
            opj_set_component_weights(encoder, nw, weights);
        }


        // KDU-parity byte-budget layer scheme. Each entry in layer_bytes is
        // the cumulative number of compressed bytes the decoder needs to
        // reconstruct that quality layer.
        //
        //   layer 0  = FIRST_PACKET_SIZE (600 bytes) -- enough for a coarse
        //              preview right after the main header is parsed.
        //   layer i+ = MIN_LAYER_SIZE (2000), then *4 each step, until the
        //              total target byte budget is reached.
        //
        // For reversible mode KDU appends a final 0 (lossless) layer for
        // images large enough to make the final lossless layer worth its
        // bookkeeping; smaller images stop at the truncated layer.
        //
        // OJ's tcp_rates[] uses compression RATIO per layer where the target
        // bytes for layer i = raw_size / tcp_rates[i]. Converting:
        //   tcp_rates[i] = raw_bytes / layer_bytes[i]
        //   tcp_rates[lossless_layer] = 0.0f  (OJ convention: 0 = no limit)
        //
        // This replaces the prior ratio-curve approach (estimate_num_layers
        // + set_tcp_rates) which made the first quality layer be ~100KB
        // rather than 600 bytes -- so partial-decode previews of OJ-encoded
        // textures needed orders of magnitude more bytes downloaded before
        // showing anything. After this change OJ-encoded and KDU-encoded
        // textures stream up in roughly the same byte-budget tiers.
        {
            const U32 raw_bytes = (U32)rawImageIn.getWidth() *
                                  (U32)rawImageIn.getHeight() *
                                  (U32)rawImageIn.getComponents();
            const F32 target_rate = DEFAULT_COMPRESSION_RATE; // 1/8 by default
            const U32 max_bytes = (U32)((F32)raw_bytes * target_rate);

            S32 nb_layers = 0;
            U32 layer_bytes[MAX_NB_LAYERS] = { 0 };

            layer_bytes[nb_layers++] = (U32)FIRST_PACKET_SIZE; // 600
            U32 b = (U32)MIN_LAYER_SIZE;                       // 2000
            while (b < max_bytes && nb_layers < (MAX_NB_LAYERS - 1))
            {
                layer_bytes[nb_layers++] = b;
                b *= 4;
            }
            if ((U32)layer_bytes[nb_layers - 1] < max_bytes &&
                nb_layers < MAX_NB_LAYERS)
            {
                layer_bytes[nb_layers++] = max_bytes;
            }
            if (!parameters.irreversible &&
                (rawImageIn.getWidth() >= 32 || rawImageIn.getHeight() >= 32) &&
                nb_layers < MAX_NB_LAYERS)
            {
                // KDU adds a final 0 (lossless) layer for reversible mode on
                // anything bigger than 32px on the long side.
                layer_bytes[nb_layers++] = 0;
            }

            parameters.tcp_numlayers = nb_layers;
            for (S32 i = 0; i < nb_layers; ++i)
            {
                if (layer_bytes[i] == 0 || layer_bytes[i] >= raw_bytes)
                {
                    // OJ treats rate 0 (or 1) as "no truncation" / lossless.
                    parameters.tcp_rates[i] = 0.0f;
                }
                else
                {
                    parameters.tcp_rates[i] = (F32)raw_bytes /
                                              (F32)layer_bytes[i];
                }
            }
        }

        U32 width_tiles = (rawImageIn.getWidth() >> 6);
        U32 height_tiles = (rawImageIn.getHeight() >> 6);

        // Allow images with a width or height that are MIN_IMAGE_SIZE <= x < 64
        if (width_tiles == 0 && (rawImageIn.getWidth() >= MIN_IMAGE_SIZE))
        {
            width_tiles = 1;
        }
        if (height_tiles == 0 && (rawImageIn.getHeight() >= MIN_IMAGE_SIZE))
        {
            height_tiles = 1;
        }

        if (width_tiles == 1 || height_tiles == 1)
        {
            // Images with either dimension less than 32 need fewer resolutions
            // or OpenJPEG will refuse to encode them. Cap the default rather
            // than overwrite it so larger images don't get *more* resolutions
            // than intended.
            int min_dim = rawImageIn.getWidth() < rawImageIn.getHeight() ? rawImageIn.getWidth() : rawImageIn.getHeight();
            int max_res = 1 + (int)floor(log2(min_dim));
            if (max_res < (int)parameters.numresolution)
            {
                parameters.numresolution = max_res;
            }
        }

        if (!opj_setup_encoder(encoder, &parameters, image))
        {
            return false;
        }

        U32 tile_count = width_tiles * height_tiles;
        if (tile_count == 0)
        {
            // Image is smaller than MIN_IMAGE_SIZE on at least one axis; refuse
            // to encode rather than walk a zero-sized buffer.
            return false;
        }
        U32 data_size_guess = tile_count * TILE_SIZE;

        // will be freed in opj_free_user_data_write (or by the dtor if stream setup fails)
        buffer = (U8*)ll_aligned_malloc_16(data_size_guess);
        if (!buffer)
        {
            return false;
        }
        size = data_size_guess;
        offset = 0;

        memset(buffer, 0, data_size_guess);

        if (stream)
        {
            opj_stream_destroy(stream);
        }

        stream = opj_stream_create(data_size_guess, OPJ_FALSE);
        if (!stream)
        {
            return false;
        }

        opj_stream_set_user_data(stream, this, opj_free_user_data_write);
        opj_stream_set_user_data_length(stream, data_size_guess);
        opj_stream_set_read_function(stream, opj_read);
        opj_stream_set_write_function(stream, opj_write);
        opj_stream_set_skip_function(stream, opj_skip);
        opj_stream_set_seek_function(stream, opj_seek);

        OPJ_BOOL started = opj_start_compress(encoder, image, stream);

        if (!started)
        {
            return false;
        }

        if (!opj_encode(encoder, stream))
        {
            return false;
        }

        OPJ_BOOL encoded = opj_end_compress(encoder, stream);

        // if we successfully encoded, then stream out the compressed data...
        if (encoded)
        {
            // "append" (set) the data we "streamed" (memcopied) for writing to the formatted image
            // with side-effect of setting the actually encoded size  to same
            compressedImageOut.allocateData((S32)offset);
            memcpy(compressedImageOut.getData(), buffer, offset);
            compressedImageOut.updateData(); // update width, height etc from header
        }
        return encoded;
    }

    bool setImage(const LLImageRaw& raw)
    {
        S32 numcomps = raw.getComponents();
        S32 width    = raw.getWidth();
        S32 height   = raw.getHeight();

        if (numcomps <= 0 || width <= 0 || height <= 0)
        {
            return false;
        }

        std::vector<opj_image_cmptparm_t> cmptparm(numcomps);

        for (S32 c = 0; c < numcomps; c++)
        {
            cmptparm[c].prec = 8; // replaces .bpp
            cmptparm[c].sgnd = 0;
            cmptparm[c].dx = parameters.subsampling_dx;
            cmptparm[c].dy = parameters.subsampling_dy;
            cmptparm[c].w = width;
            cmptparm[c].h = height;
        }

        // sRGB only applies to 3/4-component images; grayscale (and gray+alpha)
        // must use GRAY so downstream decoders interpret the channels correctly.
        OPJ_COLOR_SPACE colorspace = (numcomps >= 3) ? OPJ_CLRSPC_SRGB : OPJ_CLRSPC_GRAY;

        image = opj_image_create(numcomps, cmptparm.data(), colorspace);
        if (!image)
        {
            return false;
        }

        image->x1 = width;
        image->y1 = height;

        const U8 *src_datap = raw.getData();

        S32 i = 0;
        for (S32 y = height - 1; y >= 0; y--)
        {
            const U8* row = src_datap + (size_t)y * width * numcomps;
            for (S32 x = 0; x < width; x++)
            {
                const U8 *pixel = row + (size_t)x * numcomps;
                for (S32 c = 0; c < numcomps; c++)
                {
                    image->comps[c].data[i] = *pixel;
                    pixel++;
                }
                i++;
            }
        }

        return true;
    }

    opj_image_t* getImage() { return image; }
    std::string getLastError() const { return joinedMessages(); }

private:
    opj_cparameters_t   parameters;
    opj_image_t*        image = nullptr;
    opj_codec_t*        encoder = nullptr;
    opj_stream_t*       stream = nullptr;
    char*               comment_text = nullptr;
};


LLImageJ2COJ::LLImageJ2COJ()
    : LLImageJ2CImpl()
{
}


LLImageJ2COJ::~LLImageJ2COJ()
{
}

bool LLImageJ2COJ::initDecode(LLImageJ2C &base, LLImageRaw &raw_image, int discard_level, int* region)
{
    base.mDiscardLevel = discard_level;
    return false;
}

bool LLImageJ2COJ::initEncode(LLImageJ2C &base, LLImageRaw &raw_image, int blocks_size, int precincts_size, int levels)
{
    LL_PROFILE_ZONE_SCOPED_CATEGORY_TEXTURE;
    // No specific implementation for this method in the OpenJpeg case
    return false;
}

#if defined(AL_EXPERIMENTAL_PNJ2K) && AL_EXPERIMENTAL_PNJ2K
namespace
{
U8 decodePNJ2KPixels(const U8* bytes, size_t byte_count, U8 requested_discard,
                    LLImageRaw& raw_image, S32 first_channel, S32 max_channel_count)
{
    static const bool matching_abi = pnj2k_abi_version() == PNJ2K_ABI_VERSION;
    if (!matching_abi) throw std::runtime_error("pnj2k C ABI mismatch");
    std::unique_ptr<pnj2k_decoder, decltype(&pnj2k_decoder_free)>
        decoder(pnj2k_decoder_new(nullptr), pnj2k_decoder_free);
    if (!decoder) throw std::runtime_error("pnj2k decoder allocation failed");
    const auto check = [&](pnj2k_status status)
    {
        if (status != PNJ2K_OK)
        {
            const char* message = pnj2k_decoder_last_error(decoder.get());
            throw std::runtime_error(message && *message ? message : pnj2k_status_message(status));
        }
    };

    pnj2k_parse_params parse{};
    parse.struct_size = sizeof(parse);
    // Keep the viewer's component limit, including five-channel bakes and the
    // four auxiliary channels of an eight-component image. Remaining PNJ limits
    // bound hostile layouts/sample memory before any pixel allocation.
    parse.max_components = MAX_IMAGE_COMPONENTS;
    pnj2k_codestream* parsed = nullptr;
    check(pnj2k_codestream_parse(decoder.get(), bytes, byte_count, &parse, &parsed));
    std::unique_ptr<pnj2k_codestream, decltype(&pnj2k_codestream_free)>
        stream(parsed, pnj2k_codestream_free);
    pnj2k_info info{};
    info.struct_size = sizeof(info);
    check(pnj2k_codestream_info(stream.get(), &info));
    if (U32(first_channel) >= info.components)
        throw std::runtime_error("Requested first_channel beyond decoded components");
    const U32 channels = llmin<U32>(info.components - U32(first_channel), U32(max_channel_count));
    if (!channels || channels > MAX_IMAGE_COMPONENTS)
        throw std::runtime_error("Invalid decoded component count");

    pnj2k_decode_params params{};
    params.struct_size = sizeof(params);
    params.reduce = llmin<U32>(requested_discard, info.max_reduce);
    params.first_component = U32(first_channel);
    params.component_count = channels;
    params.flags = PNJ2K_FLOATING_POINT;
    params.threads = 1; // ImageDecode owns concurrency; no codec worker pool.

    bool direct_pixels = channels <= 4;
    for (U32 c = 0; c < channels; ++c)
    {
        pnj2k_component component{};
        component.struct_size = sizeof(component);
        check(pnj2k_codestream_component(stream.get(), U32(first_channel) + c, &component));
        direct_pixels = direct_pixels && component.precision == 8 && !component.is_signed;
    }

    const auto resize = [&](U32 width, U32 height)
    {
        const U64 size = U64(width) * height * channels;
        if (!width || !height || width > std::numeric_limits<U16>::max() ||
            height > std::numeric_limits<U16>::max() || size > MAX_IMAGE_DATA_SIZE)
            throw std::runtime_error("Decoded dimensions exceed raw image limits");
        if (!raw_image.resize(U16(width), U16(height), S8(channels)) || !raw_image.getData())
            throw std::runtime_error("Raw image allocation failed");
    };

    if (direct_pixels)
    {
        constexpr U32 formats[] = {PNJ2K_FORMAT_AUTO, PNJ2K_FORMAT_GRAY8,
            PNJ2K_FORMAT_GRAY_ALPHA8, PNJ2K_FORMAT_RGB8, PNJ2K_FORMAT_RGBA8};
        params.format = formats[channels];
        params.flags |= PNJ2K_FLIP_ROWS;
        pnj2k_image image{};
        image.struct_size = sizeof(image);
        check(pnj2k_codestream_image_info(decoder.get(), stream.get(), &params, &image));
        if (image.format != params.format || image.stride != size_t(image.width) * channels ||
            image.size != image.stride * image.height)
            throw std::runtime_error("Unexpected pnj2k output layout");
        resize(image.width, image.height);
        // The synchronous call borrows the locked LLImageRaw allocation. No
        // callback or decoder-owned pixel pointer survives this function.
        image.pixels = raw_image.getData();
        image.size = raw_image.getDataSize();
        check(pnj2k_codestream_decode(decoder.get(), stream.get(), bytes, byte_count, &params, &image));
        if (image.pixels != raw_image.getData() || image.release || image.capacity)
            throw std::runtime_error("Unexpected pnj2k output ownership");
    }
    else
    {
        // The pixel-format API scales non-eight-bit samples. Preserve the
        // viewer's existing integer-to-U8 conversion and arbitrary channel
        // slices through PNJ's unscaled integer planes instead.
        // Query each component's shape before allocating/decoding planes: the
        // interleaved API itself cannot describe more than four components.
        U32 expected_width = 0, expected_height = 0;
        for (U32 c = 0; c < channels; ++c)
        {
            pnj2k_decode_params shape_params = params;
            shape_params.first_component = U32(first_channel) + c;
            shape_params.component_count = 1;
            shape_params.format = PNJ2K_FORMAT_GRAY8;
            pnj2k_image shape{};
            shape.struct_size = sizeof(shape);
            check(pnj2k_codestream_image_info(decoder.get(), stream.get(), &shape_params, &shape));
            if (c == 0)
            {
                expected_width = shape.width;
                expected_height = shape.height;
            }
            else if (shape.width != expected_width || shape.height != expected_height)
                throw std::runtime_error("Requested components have incompatible dimensions");
        }
        resize(expected_width, expected_height);
        pnj2k_planes* decoded = nullptr;
        check(pnj2k_codestream_decode_planes(decoder.get(), stream.get(), bytes, byte_count, &params, &decoded));
        std::unique_ptr<pnj2k_planes, decltype(&pnj2k_planes_free)> planes(decoded, pnj2k_planes_free);
        if (pnj2k_planes_count(planes.get()) != channels)
            throw std::runtime_error("Unexpected pnj2k plane count");
        std::array<pnj2k_plane, MAX_IMAGE_COMPONENTS> layout{};
        for (U32 c = 0; c < channels; ++c)
        {
            auto& plane = layout[c];
            plane.struct_size = sizeof(plane);
            check(pnj2k_planes_get(planes.get(), c, &plane));
            const size_t sample_size = plane.sample_type == PNJ2K_SAMPLES_I32 ? sizeof(S32) : sizeof(S64);
            if (!plane.samples || (plane.sample_type != PNJ2K_SAMPLES_I32 && plane.sample_type != PNJ2K_SAMPLES_I64) ||
                plane.stride < size_t(plane.width) * sample_size ||
                plane.width != expected_width || plane.height != expected_height)
                throw std::runtime_error("Requested components have incompatible dimensions or sample types");
        }
        const U32 width = layout[0].width, height = layout[0].height;
        U8* raw = raw_image.getData();
        for (U32 y = 0; y < height; ++y)
            for (U32 x = 0; x < width; ++x)
                for (U32 c = 0; c < channels; ++c)
                {
                    const auto& plane = layout[c];
                    const auto* row = static_cast<const U8*>(plane.samples) + size_t(height - 1 - y) * plane.stride;
                    raw[(size_t(y) * width + x) * channels + c] = plane.sample_type == PNJ2K_SAMPLES_I32
                        ? U8(reinterpret_cast<const S32*>(row)[x]) : U8(reinterpret_cast<const S64*>(row)[x]);
                }
    }
    return U8(params.reduce);
}
}
#endif

bool LLImageJ2COJ::decodeImpl(LLImageJ2C &base, LLImageRaw &raw_image, F32 decode_time, S32 first_channel, S32 max_channel_count)
{
    LLImageDataLockPair lock(&base, &raw_image);

    if (!mDecodeBackendCaptured)
    {
        mDecodeUsePNJ2K = freezeDecodeBackend();
        mDecodeBackendCaptured = true;
    }

    /* Extract metadata */
    /* ---------------- */
     U8* c_data = base.getData();
     size_t c_size =  base.getDataSize();
     size_t position = 0;

     // NOTE: this is a byte-by-byte heuristic scan rather than a proper JP2K
     // segment walk, so it can in principle match `FF 64` inside another
     // segment's payload. The Lcom sanity cap plus the "next byte is FF" check
     // make false positives unlikely in practice; revisit if this ever
     // misfires.
     while (c_data && c_size >= 7 && position < 1024 && position + 7 < c_size) // the comment field should be in the first 1024 bytes.
    {
         if (c_data[position] == 0xff && c_data[position + 1] == 0x64)
         {
             U8 high_byte = c_data[position + 2];
             U8 low_byte = c_data[position + 3];
             S32 c_length = (high_byte * 256) + low_byte; // This size also counts the markers, 00 01 and itself
             if (c_length < 4 || c_length > 200) // sanity check
             {
                 // Lcom must cover at least itself (2) + Rcom (2). Comments can
                 // technically be very long, but anything beyond 200 is suspect.
                 break;
             }

            if (position + 2 + (size_t)c_length > c_size)
            {
                // comment extends past end of data, corruption, or all data not retrived yet.
                break;
            }

            // if the comment block does not end at the end of data, check to see if the next
            // block starts with 0xFF
            if (position + 2 + (size_t)c_length < c_size && c_data[position + 2 + c_length] != 0xff)
            {
                // invalied comment block
                break;
            }

            // extract the comment minus the markers, 00 01
            raw_image.mComment.assign((char*)(c_data + position + 6), c_length - 4);
            break;
        }
        ++position;
    }

    // Keep the original per-call byte limit and raw-image contract. The outer
    // ImageDecode pool owns parallelism; each codec stays on its calling thread.
    try
    {
        const S32 data_size = base.getDataSize();
        const S32 max_bytes = llmin(base.getMaxBytes() ? base.getMaxBytes() : data_size, data_size);
        if (!base.getData() || max_bytes <= 0 || first_channel < 0 || max_channel_count <= 0)
        {
            throw std::runtime_error("Invalid input bytes or channel range");
        }

        const U8 requested_discard = llmin<U8>(U8(base.mDiscardLevel), 31);
#if defined(AL_EXPERIMENTAL_PNJ2K) && AL_EXPERIMENTAL_PNJ2K
        if (mDecodeUsePNJ2K)
        {
            static const bool announced = []
            {
                LL_INFOS("Texture") << "JPEG2000 pixel decoder: pnj2k 0.3.0 floating-point (Experimental); "
                                    << "one caller thread per image" << LL_ENDL;
                return true;
            }();
            (void)announced;
            base.setDiscardLevel(decodePNJ2KPixels(base.getData(), size_t(max_bytes), requested_discard,
                                                  raw_image, first_channel, max_channel_count));
            return true;
        }
#endif
        static const bool announced = []
        {
            LL_INFOS("Texture") << "JPEG2000 pixel decoder: OpenHTJ2K 0.27.0; "
                                << "one caller thread per image" << LL_ENDL;
            return true;
        }();
        (void)announced;
        open_htj2k::openhtj2k_decoder decoder(base.getData(), size_t(max_bytes), requested_discard, 1);
        decoder.parse();
        const U8 effective_discard = llmin(requested_discard, decoder.get_max_safe_reduce_NL());
        if (effective_discard != requested_discard)
        {
            decoder.init(base.getData(), size_t(max_bytes), effective_discard, 1);
            decoder.parse();
        }

        const S32 image_channels = decoder.get_num_component();
        const S32 channels = llmin(image_channels - first_channel, max_channel_count);
        if (channels <= 0)
        {
            throw std::runtime_error("Requested first_channel beyond decoded components");
        }

        struct DecodedPlanes
        {
            std::vector<int32_t*> data;
            ~DecodedPlanes() { for (auto* plane : data) delete[] plane; }
        } planes;
        std::vector<uint32_t> widths, heights;
        std::vector<uint8_t> depths;
        std::vector<bool> signs;
        decoder.invoke_line_based(planes.data, widths, heights, depths, signs);
        // A truncated codestream is a valid progressive preview, not a failure.
        if (planes.data.size() != size_t(image_channels) || widths.size() != planes.data.size() ||
            heights.size() != planes.data.size())
        {
            throw std::runtime_error("Incomplete decoded component layout");
        }
        const U32 width = widths[first_channel];
        const U32 height = heights[first_channel];
        if (!width || !height || width > std::numeric_limits<U16>::max() ||
            height > std::numeric_limits<U16>::max())
        {
            throw std::runtime_error("Decoded dimensions exceed raw image limits");
        }
        for (S32 dest = 0; dest < channels; ++dest)
        {
            const S32 source = first_channel + dest;
            if (!planes.data[source] || widths[source] != width || heights[source] != height)
            {
                throw std::runtime_error("Requested components have incompatible dimensions");
            }
        }
        if (!raw_image.resize(U16(width), U16(height), S8(channels)) || !raw_image.getData())
        {
            throw std::runtime_error("Raw image allocation failed");
        }

        U8* raw = raw_image.getData();
        for (U32 y = 0; y < height; ++y)
        {
            const size_t source_row = size_t(height - 1 - y) * width;
            const size_t destination_row = size_t(y) * width * channels;
            for (U32 x = 0; x < width; ++x)
            {
                for (S32 dest = 0; dest < channels; ++dest)
                {
                    // Preserve the viewer's integer-to-U8 conversion and channel
                    // ordering, including the separately requested bake aux data.
                    raw[destination_row + size_t(x) * channels + dest] =
                        U8(planes.data[first_channel + dest][source_row + x]);
                }
            }
        }
        base.setDiscardLevel(effective_discard);
    }
    catch (const std::exception& error)
    {
        const char* engine = mDecodeUsePNJ2K ? "pnj2k" : "OpenHTJ2K";
        base.setLastError(std::string(engine) + " decode failed: " + error.what());
        base.decodeFailed();
        LL_DEBUGS("Texture") << engine << " decode failed: " << error.what() << LL_ENDL;
    }
    return true; // done; LLImageJ2C deletes raw data when decodeFailed() was set
}


bool LLImageJ2COJ::encodeImpl(LLImageJ2C &base, const LLImageRaw &raw_image, const char* comment_text, F32 encode_time, bool reversible)
{
    if (raw_image.isBufferInvalid())
    {
        base.setLastError("Invalid input, no buffer");
        return false;
    }

    JPEG2KEncode encode(comment_text, reversible);
    bool encoded = encode.encode(raw_image, base);
    if (!encoded)
    {
        std::string opj_err = encode.getLastError();
        base.setLastError(opj_err.empty() ? std::string("OpenJPEG encode failed") : opj_err);
        LL_WARNS() << "OpenJPEG encoding failed: "
                   << (opj_err.empty() ? "(no message)" : opj_err) << LL_ENDL;
    }
    return encoded;
}

bool LLImageJ2COJ::getMetadata(LLImageJ2C &base)
{
    LLImageDataLock lock(&base);

    JPEG2KDecode decode(0);

    S32 width = 0;
    S32 height = 0;
    S32 components = 0;

    U32 dataSize = base.getDataSize();
    U8* data = base.getData();
    bool header_read = decode.readHeader(data, dataSize, width, height, components);
    if (!header_read)
    {
        std::string opj_err = decode.getLastError();
        base.setLastError(opj_err.empty() ? std::string("OpenJPEG header parse failed") : opj_err);
        return false;
    }

    base.setSize(width, height, components);

    return true;
}
