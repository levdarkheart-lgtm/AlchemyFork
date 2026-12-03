/**
 * @file alnative_ui_texture_binding_test.cpp
 * @brief Raw native UI textures preserve ordered binding and sampling.
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Copyright (C) 2026, Alchemy Viewer Project
 * Licensed under the GNU Lesser General Public License version 2.1 only.
 * $/LicenseInfo$
 */
#include "llfontmetal_fixture.h"
#include "../llrendertarget.h"
#include "../../almetal/almetalpipeline.h"
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <list>
#include <stdexcept>
#include <time.h>

namespace
{
    using Texels = std::array<U8, 16>;
    using Color = std::array<U8, 4>;
    constexpr Texels first_pixels{255,0,0,255, 0,255,0,255,
                                 0,0,255,255, 255,255,0,255};
    constexpr Texels second_pixels{17,33,65,255, 101,7,209,255,
                                  231,88,19,255, 41,171,98,255};
    constexpr S32 width = 48, height = 16;

    struct NativeUI : ll_test::NativeFontUI
    {
        NativeUI()
        {
            initRenderer();
            gGL.matrixMode(LLRender::MM_PROJECTION);
            gGL.loadIdentity(); gGL.ortho(0.f, F32(width), 0.f, F32(height), -1.f, 1.f);
            gGL.matrixMode(LLRender::MM_MODELVIEW);
        }
        std::unique_ptr<ALMetalTexture> texture(const Texels& pixels)
        {
            ALMetalTextureDescriptor desc;
            desc.width = 2; desc.height = 2;
            desc.format = ALMetalPixelFormat::rgba8_unorm;
            desc.storage = ALMetalStorageMode::private_gpu;
            desc.usage = ALMetalTextureUsage::shader_read;
            desc.label = "native UI asymmetric raw input";
            std::string error;
            auto result = ALMetalTexture::create(*device, desc, &error);
            INFO(error); REQUIRE(result);
            auto command = device->makeCommandBuffer("native UI raw texture upload", &error);
            REQUIRE(command);
            REQUIRE(result->upload(*command, 0, 0, {}, pixels.data(), 8, &error));
            REQUIRE(command->commitAndWait(&error));
            return result;
        }
        LLPointer<LLImageGL> image(const Texels& pixels)
        {
            LLPointer<LLImageRaw> raw = new LLImageRaw(2, 2, 4);
            std::memcpy(raw->getData(), pixels.data(), pixels.size());
            LLPointer<LLImageGL> result = new LLImageGL(raw, false);
            REQUIRE(result->getMetalTexture());
            return result;
        }
        void begin(LLRender::EMetalUICaptureMode mode = LLRender::EMetalUICaptureMode::NATIVE_AUTHORITATIVE)
        {
            REQUIRE(gGL.beginMetalUITextureCapture(ALMetalPixelFormat::rgba8_unorm,
                &gUIProgram, nullptr, nullptr, nullptr, mode));
            gGL.setViewport(0, 0, width, height);
            gUIProgram.bind();
            gGL.color4ub(255, 255, 255, 255);
        }
        static void quad(F32 left, F32 right, F32 u = .25f, F32 v = .25f)
        {
            gGL.begin(LLRender::TRIANGLES);
            for (const auto& xy : std::array<std::array<F32, 2>, 6>{{
                {left,0.f},{right,0.f},{right,F32(height)},
                {left,0.f},{right,F32(height)},{left,F32(height)}}})
            { gGL.texCoord2f(u, v); gGL.vertex2f(xy[0], xy[1]); }
            gGL.end();
        }
        std::vector<U8> finish()
        {
            gGL.flush();
            std::string error;
            LLRender::EMetalUICaptureEndState state{};
            auto result = gGL.endMetalUITextureCapture(true, false, nullptr, &error, &state);
            INFO(error); REQUIRE(state == LLRender::EMetalUICaptureEndState::COMPLETE);
            REQUIRE(result);
            std::vector<U8> pixels(width * height * 4);
            REQUIRE(result->readback(*device, 0, 0, {}, pixels.data(), width * 4, &error));
            return pixels;
        }
        static void rejected()
        {
            gGL.flush();
            std::string error;
            LLRender::EMetalUICaptureEndState state{};
            CHECK_FALSE(gGL.endMetalUITextureCapture(true, false, nullptr, &error, &state));
            CHECK(state == LLRender::EMetalUICaptureEndState::CAPTURE_INCOMPLETE);
            CHECK_FALSE(error.empty());
        }
        static void checkStripe(const std::vector<U8>& pixels, S32 left, S32 right, Color expected)
        {
            for (S32 y = 0; y < height; ++y)
                for (S32 x = left; x < right; ++x)
                {
                    INFO(x << "," << y);
                    const size_t at = (y * width + x) * 4;
                    const Color actual{pixels[at], pixels[at+1], pixels[at+2], pixels[at+3]};
                    CHECK(actual == expected);
                }
        }
    };
}

TEST_CASE("Raw native UI binding changes flush preceding texture and unbind draws solid",
          "[native_ui_texture][almetal]")
{
    NativeUI ui;
    LLGLDisable blend(GL_BLEND), cull(GL_CULL_FACE), scissor(GL_SCISSOR_TEST);
    LLGLDepthTest depth(GL_FALSE);
    auto first = ui.texture(first_pixels);
    auto second = ui.texture(second_pixels);
    auto logical = ui.image(first_pixels);
    auto* slot = gGL.getTextureSlot(0);
    for (auto mode : {LLRender::EMetalUICaptureMode::NATIVE_AUTHORITATIVE,
                      LLRender::EMetalUICaptureMode::GL_MIRROR})
    {
        INFO(U32(mode));
        ui.begin(mode);
        REQUIRE(slot->bindNative(first.get(), ALTextureSlot::TT_TEXTURE, ALSamplers::PointClamp));
        ui.quad(0, 12);
        REQUIRE(slot->bindNative(second.get(), ALTextureSlot::TT_TEXTURE, ALSamplers::PointClamp));
        ui.quad(12, 24);
        slot->unbind();
        ui.quad(24, 36);
        REQUIRE(slot->bindSampled(logical.get(), ALSamplers::PointClamp));
        ui.quad(36, 48, .75f, .75f);
        const auto pixels = ui.finish();
        ui.checkStripe(pixels, 0, 12, {255,0,0,255});
        ui.checkStripe(pixels, 12, 24, {17,33,65,255});
        ui.checkStripe(pixels, 24, 36, {255,255,255,255});
        ui.checkStripe(pixels, 36, 48, {255,255,0,255});
    }
}

TEST_CASE("Raw native UI sampler changes apply to the same resource",
          "[native_ui_texture][almetal]")
{
    NativeUI ui;
    LLGLDisable blend(GL_BLEND), cull(GL_CULL_FACE), scissor(GL_SCISSOR_TEST);
    LLGLDepthTest depth(GL_FALSE);
    auto texture = ui.texture(first_pixels);
    auto* slot = gGL.getTextureSlot(0);
    ui.begin();
    REQUIRE(slot->bindNative(texture.get(), ALTextureSlot::TT_TEXTURE, ALSamplers::PointClamp));
    ui.quad(0, 16, 1.25f);
    REQUIRE(slot->bindNative(texture.get(), ALTextureSlot::TT_TEXTURE, ALSamplers::PointWrap));
    ui.quad(16, 32, 1.25f);
    REQUIRE(slot->bindNative(texture.get(), ALTextureSlot::TT_TEXTURE, ALSamplers::BilinearClamp));
    ui.quad(32, 48, .5f, .5f);
    const auto pixels = ui.finish();
    ui.checkStripe(pixels, 0, 16, {0,255,0,255});
    ui.checkStripe(pixels, 16, 32, {255,0,0,255});
    ui.checkStripe(pixels, 32, 48, {128,128,64,255});
}

TEST_CASE("Native UI capture restores raw and image bindings including their samplers",
          "[native_ui_texture][almetal]")
{
    NativeUI ui;
    LLGLDisable blend(GL_BLEND), cull(GL_CULL_FACE), scissor(GL_SCISSOR_TEST);
    LLGLDepthTest depth(GL_FALSE);
    auto texture = ui.texture(first_pixels);
    auto logical = ui.image(first_pixels);
    auto* slot = gGL.getTextureSlot(0);
    REQUIRE(slot->bindNative(texture.get(), ALTextureSlot::TT_TEXTURE, ALSamplers::PointWrap));
    ui.begin();
    REQUIRE(slot->bindSampled(logical.get(), ALSamplers::PointClamp));
    ui.quad(0, width, 1.25f);
    ui.checkStripe(ui.finish(), 0, width, {0,255,0,255});
    CHECK(slot->getCurrImage() == nullptr);
    CHECK(slot->getCurrMetalTexture() == texture.get());
    CHECK(slot->getCurrType() == ALTextureSlot::TT_TEXTURE);
    // A mirror capture consumes the restored ordinary slot and sampler without
    // rebinding it. The original wrap selection must still sample red.
    ui.begin(LLRender::EMetalUICaptureMode::GL_MIRROR);
    ui.quad(0, width, 1.25f);
    ui.checkStripe(ui.finish(), 0, width, {255,0,0,255});

    REQUIRE(slot->bindSampled(logical.get(), ALSamplers::PointClamp));
    ui.begin();
    REQUIRE(slot->bindNative(texture.get(), ALTextureSlot::TT_TEXTURE, ALSamplers::BilinearClamp));
    ui.quad(0, width);
    gGL.flush();
    CHECK_FALSE(gGL.endMetalUITextureCapture(false));
    CHECK(slot->getCurrImage() == logical.get());
    CHECK(slot->getCurrMetalTexture() == logical->getMetalTexture());
    ui.begin(LLRender::EMetalUICaptureMode::GL_MIRROR);
    ui.quad(0, width, 1.25f);
    ui.checkStripe(ui.finish(), 0, width, {0,255,0,255});
}

TEST_CASE("Encoded raw native UI texture survives caller retirement before submission",
          "[native_ui_texture][almetal]")
{
    NativeUI ui;
    LLGLDisable blend(GL_BLEND), cull(GL_CULL_FACE), scissor(GL_SCISSOR_TEST);
    LLGLDepthTest depth(GL_FALSE);
    auto texture = ui.texture(second_pixels);
    auto* slot = gGL.getTextureSlot(0);
    slot->unbind();
    ui.begin();
    REQUIRE(slot->bindNative(texture.get(), ALTextureSlot::TT_TEXTURE, ALSamplers::PointClamp));
    ui.quad(0, width, .25f, .75f);
    gGL.flush(); // Actual encoding borrows the wrapper only through this call.
    slot->unbind();
    texture.reset(); // The command still has not been submitted by end capture.
    ui.checkStripe(ui.finish(), 0, width, {231,88,19,255});
    CHECK(slot->getCurrMetalTexture() == nullptr);
}

TEST_CASE("Authoritative raw native UI binding rejects incompatible resources and slots",
          "[native_ui_texture][almetal]")
{
    NativeUI ui;
    auto texture = ui.texture(first_pixels);
    std::string error;
    ALMetalTextureDescriptor desc;
    desc.width = 2; desc.height = 2;
    desc.usage = ALMetalTextureUsage::render_target;
    desc.label = "native UI non-sampled rejection";
    auto nonsampled = ALMetalTexture::create(*ui.device, desc, &error);
    REQUIRE(nonsampled);
    desc.usage = ALMetalTextureUsage::shader_read;
    desc.format = ALMetalPixelFormat::rgba8_uint;
    auto integer = ALMetalTexture::create(*ui.device, desc, &error);
    REQUIRE(integer);
    desc.format = ALMetalPixelFormat::rgba8_unorm;
    desc.type = ALMetalTextureType::texture_2d_array; desc.array_length = 2;
    auto layered = ALMetalTexture::create(*ui.device, desc, &error);
    REQUIRE(layered);
    auto* slot = gGL.getTextureSlot(0);
    for (unsigned invalid = 0; invalid < 6; ++invalid)
    {
        INFO(invalid);
        ui.begin();
        switch (invalid)
        {
            case 0: CHECK_FALSE(slot->bindNative(nullptr, ALTextureSlot::TT_TEXTURE, ALSamplers::PointClamp)); break;
            case 1: CHECK_FALSE(gGL.getTextureSlot(1)->bindNative(texture.get(), ALTextureSlot::TT_TEXTURE, ALSamplers::PointClamp)); break;
            case 2: CHECK_FALSE(slot->bindNative(texture.get(), ALTextureSlot::TT_CUBE_MAP, ALSamplers::PointClamp)); break;
            case 3: CHECK_FALSE(slot->bindNative(nonsampled.get(), ALTextureSlot::TT_TEXTURE, ALSamplers::PointClamp)); break;
            case 4: CHECK_FALSE(slot->bindNative(integer.get(), ALTextureSlot::TT_TEXTURE, ALSamplers::PointClamp)); break;
            case 5: CHECK_FALSE(slot->bindNative(layered.get(), ALTextureSlot::TT_TEXTURE, ALSamplers::PointClamp)); break;
        }
        ui.rejected();
    }
}

TEST_CASE("Image UI display lists reject raw bindings without caching unowned resources",
          "[native_ui_texture][almetal]")
{
    NativeUI ui;
    LLGLDisable blend(GL_BLEND), cull(GL_CULL_FACE), scissor(GL_SCISSOR_TEST);
    LLGLDepthTest depth(GL_FALSE);
    auto texture = ui.texture(first_pixels);
    auto* slot = gGL.getTextureSlot(0);
    for (auto mode : {LLRender::EMetalUICaptureMode::NATIVE_AUTHORITATIVE,
                      LLRender::EMetalUICaptureMode::GL_MIRROR})
    {
        std::list<LLVertexBufferData> list;
        ui.begin(mode);
        gGL.beginList(&list);
        CHECK_FALSE(slot->bindNative(texture.get(), ALTextureSlot::TT_TEXTURE, ALSamplers::PointClamp));
        gGL.endList();
        CHECK(list.empty());
        ui.rejected();

        ui.begin(mode);
        REQUIRE(slot->bindNative(texture.get(), ALTextureSlot::TT_TEXTURE, ALSamplers::PointClamp));
        gGL.beginList(&list); // A raw binding can also predate recording.
        ui.quad(0, width);
        gGL.endList();
        CHECK(list.empty());
        ui.rejected();
    }
}

TEST_CASE("Retained image UI replay keeps its image while an unrelated raw texture is bound",
          "[native_ui_texture][almetal]")
{
    NativeUI ui;
    LLGLDisable blend(GL_BLEND), cull(GL_CULL_FACE), scissor(GL_SCISSOR_TEST);
    LLGLDepthTest depth(GL_FALSE);
    auto logical = ui.image(first_pixels);
    auto unrelated = ui.texture(second_pixels);
    auto* slot = gGL.getTextureSlot(0);
    std::list<LLVertexBufferData> list;
    ui.begin();
    gGL.beginList(&list);
    REQUIRE(slot->bindSampled(logical.get(), ALSamplers::PointClamp));
    ui.quad(0, width, .75f, .75f);
    gGL.endList();
    REQUIRE(list.size() == 1);
    CHECK(list.front().mTexImage == logical.get());
    ui.checkStripe(ui.finish(), 0, width, {255,255,0,255});
    logical = nullptr; // The recorded image owner must keep the allocation live.
    ui.begin();
    REQUIRE(slot->bindNative(unrelated.get(), ALTextureSlot::TT_TEXTURE, ALSamplers::BilinearWrap));
    list.front().drawWithMatrix();
    ui.checkStripe(ui.finish(), 0, width, {255,255,0,255});
}

TEST_CASE("Native UI render-target binding preserves default and resolved custom samplers",
          "[native_ui_target_binding][almetal]")
{
    NativeUI ui;
    LLGLDisable blend(GL_BLEND), cull(GL_CULL_FACE), scissor(GL_SCISSOR_TEST);
    LLGLDepthTest depth(GL_FALSE);
    LLRenderTarget target;
    REQUIRE(target.allocate(2, 2, GL_RGBA8, true));
    auto* color = const_cast<ALMetalTexture*>(target.getMetalColorTexture());
    REQUIRE(color);
    std::string error;
    auto command = ui.device->makeCommandBuffer("native UI target asymmetric colors", &error);
    REQUIRE(command);
    REQUIRE(color->upload(*command, 0, 0, {}, first_pixels.data(), 8, &error));
    REQUIRE(command->commitAndWait(&error));
    auto custom = ALSamplerCache::makeDesc(ALSamplers::PointWrap);
    custom.mWrapT = ALSamplerAddressMode::clamp_to_edge;
    const U32 custom_sampler = gGL.getSampler(custom);
    REQUIRE(custom_sampler != 0);
    auto* slot = gGL.getTextureSlot(0);
    ui.begin();
    REQUIRE(slot->bind(&target)); // Target default is BilinearMirror.
    ui.quad(0, 16, .5f, .5f);
    REQUIRE(slot->bind(&target, false, gGL.getSampler(ALSamplers::PointClamp)));
    ui.quad(16, 32, 1.25f);
    REQUIRE(slot->bind(&target, false, custom_sampler));
    ui.quad(32, 48, 1.25f, 1.25f);
    const auto pixels = ui.finish();
    ui.checkStripe(pixels, 0, 16, {128,128,64,255});
    ui.checkStripe(pixels, 16, 32, {0,255,0,255});
    // Independent S-repeat/T-clamp cannot be reconstructed as one mask mode.
    ui.checkStripe(pixels, 32, 48, {0,0,255,255});

    // World metadata binding remains valid for depth; ordinary UI's float
    // colour shader intentionally cannot consume the target's depth contract.
    REQUIRE(slot->bind(&target, true));
    CHECK(slot->getCurrMetalTexture() == target.getMetalDepthTexture());
    slot->unbind();
    ui.begin();
    CHECK_FALSE(slot->bind(&target, true));
    ui.rejected();
    ui.begin();
    CHECK_FALSE(slot->bind(&target, false, 0xffffffffu));
    ui.rejected();
}

namespace ui_bind_reassert_test
{
using Clock = std::chrono::steady_clock;
constexpr unsigned quads = 128, warmups = 4, measured = 12;
enum class Cell : unsigned { same, switched, empty, srgb };
const char* cellName(Cell cell)
{
    return cell == Cell::same ? "same_font_image_list" : cell == Cell::switched ? "switched_font_image_list"
        : cell == Cell::empty ? "same_font_image_empty_list" : "same_sRGB_linear_read_list";
}
using List = std::list<LLVertexBufferData>;
using FontTexels = std::array<U8, 8>;
// Match LLFontBitmapCache::getNumComponents(Grayscale): luminance + alpha.
constexpr FontTexels first_font{211,173, 43,191, 109,127, 7,63};
constexpr FontTexels second_font{29,93, 173,191, 61,127, 239,63};
constexpr Color first_font_color{211,211,211,173}, second_font_color{29,29,29,93};

struct Fixture : NativeUI
{
    std::string library_identity;
    Fixture()
    {
        REQUIRE(device->resourcePlanningMode() == ALMetalResourcePlanMode::enabled);
        std::string error;
        library_identity = ALMetalShaderLibrary::builtinCacheIdentity(&error);
        INFO(error); REQUIRE_FALSE(library_identity.empty());
        std::cout << "UI_BIND_REASSERT_LIBRARY identity=" << library_identity << '\n';
    }
    static void inputMetadata(const LLImageGL& image, const char* role, bool eligible)
    {
        const auto* texture = image.getMetalTexture(); REQUIRE(texture);
        const auto& descriptor = texture->descriptor();
        const auto& signal = image.nativePublication();
        REQUIRE(signal.identity() != 0); REQUIRE(signal.mutationRevision() != 0); REQUIRE(signal.publishedRevision() != 0);
        REQUIRE(texture->nativeHandle() != nullptr);
        REQUIRE_FALSE(ALSamplerCache::makeDesc(ALSamplers::PointClamp).mSRGBDecode);
        if (eligible)
        {
            REQUIRE(image.getComponents() == 2); REQUIRE(image.getPrimaryFormat() == GL_RG);
            REQUIRE(descriptor.format == ALMetalPixelFormat::rg8_unorm);
            const std::array<ALMetalTextureSwizzle, 4> expected{ALMetalTextureSwizzle::red, ALMetalTextureSwizzle::red,
                ALMetalTextureSwizzle::red, ALMetalTextureSwizzle::green};
            REQUIRE(descriptor.swizzle == expected);
            REQUIRE(texture->nativeLinearHandle() == texture->nativeHandle());
        }
        else
        {
            REQUIRE(image.getComponents() == 4);
            REQUIRE(descriptor.format == ALMetalPixelFormat::rgba8_unorm_srgb);
        }
        std::cout << "UI_BIND_REASSERT_INPUT role=" << role << " eligible_font=" << eligible
            << " components=" << U32(image.getComponents()) << " typed_format=" << U32(descriptor.format)
            << " signal_identity=" << signal.identity() << " mutation=" << signal.mutationRevision()
            << " published=" << signal.publishedRevision() << " ready=1 sampler_sRGB_decode=0\n";
    }
    LLPointer<LLImageGL> fontImage(const FontTexels& pixels)
    {
        LLPointer<LLImageRaw> raw = new LLImageRaw(2, 2, 2);
        std::memcpy(raw->getData(), pixels.data(), pixels.size());
        LLPointer<LLImageGL> result = new LLImageGL(raw, false);
        inputMetadata(*result, "font", true);
        return result;
    }
};

LLPointer<LLImageRaw> fontRaw(S32 size, U8 luminance, U8 alpha)
{
    LLPointer<LLImageRaw> result = new LLImageRaw(size, size, 2);
    for (S32 i = 0; i < result->getDataSize(); i += 2)
    { result->getData()[i] = luminance; result->getData()[i + 1] = alpha; }
    return result;
}

LLPointer<LLImageRaw> solidRaw(S32 size, Color color)
{
    LLPointer<LLImageRaw> result = new LLImageRaw(size, size, 4);
    for (S32 i = 0; i < result->getDataSize(); i += 4)
        std::memcpy(result->getData() + i, color.data(), color.size());
    return result;
}
std::vector<U8> solid(Color color)
{
    std::vector<U8> result(width * height * 4);
    for (std::size_t i = 0; i < result.size(); i += 4)
        std::memcpy(result.data() + i, color.data(), color.size());
    return result;
}
struct CountedFrame
{
    CountedFrame()
    {
        REQUIRE_FALSE(ALMetalDevice::renderInfo().enabled);
        ALMetalDevice::beginRenderInfoFrame(true);
    }
    ~CountedFrame() { ALMetalDevice::beginRenderInfoFrame(false); }
};
struct DefaultImage
{
    LLImageGL* previous = LLImageGL::sDefaultGLTexture;
    DefaultImage() { LLImageGL::sDefaultGLTexture = nullptr; }
    ~DefaultImage() { LLImageGL::sDefaultGLTexture = previous; }
};
std::uint64_t cpuNS()
{
    timespec stamp{};
    if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &stamp) != 0)
        throw std::runtime_error("UI binding calling-thread CPU clock is unavailable");
    return std::uint64_t(stamp.tv_sec) * 1'000'000'000ull + std::uint64_t(stamp.tv_nsec);
}
double ms(Clock::time_point first, Clock::time_point last)
{ return std::chrono::duration<double, std::milli>(last - first).count(); }
bool enabled(const char* key)
{ const char* value = std::getenv(key); return value && *value && std::strcmp(value, "0") != 0; }
struct Phase { double wall = 0, cpu = 0; };
template<class Work> Phase timed(Work&& work)
{
    const auto cpu = cpuNS(); const auto first = Clock::now();
    work();
    const auto last = Clock::now(); const auto cpu_end = cpuNS();
    return {ms(first, last), (cpu_end - cpu) / 1e6};
}

struct Cost
{
    Cell cell = Cell::same;
    unsigned block = 0, order = 0;
    Phase encode, end_submit, wait, release;
    std::uint64_t list_records = 0, backing_creations = 0, backing_retirements = 0, buffers_created = 0;
};

// Every cell uses the same real LLRender path and records a font-style list.
// Seed rendering initializes the PSO/target/frame before the measured interval.
Cost sample(NativeUI& ui, const std::array<LLPointer<LLImageGL>, 3>& images,
            Cell cell, bool counted = false)
{
    auto* slot = gGL.getTextureSlot(0);
    const unsigned primary = cell == Cell::srgb ? 2u : 0u;
    ui.begin();
    REQUIRE(slot->bindSampled(images[primary].get(), ALSamplers::PointClamp));
    ui.quad(0, width); gGL.flush();
    List list;
    gGL.beginList(&list);
    const auto before = ui.device->uniqueResourceStats();
    const auto buffers_before = alMetalResourceAllocationStats();
    bool accepted = true;
    Cost result; result.cell = cell;
    result.encode = timed([&] {
        for (unsigned i = 0; i < quads; ++i)
        {
            const unsigned image = cell == Cell::switched ? i & 1u : primary;
            accepted &= slot->bindSampled(images[image].get(), ALSamplers::PointClamp);
            if (cell != Cell::empty) NativeUI::quad(0, width);
        }
        gGL.endList(); // Flush the final queued geometry and close recording.
        gGL.flush();
    });
    REQUIRE(accepted);
    const auto after = ui.device->uniqueResourceStats();
    const auto buffers_after = alMetalResourceAllocationStats();
    result.list_records = list.size();
    result.backing_creations = after.backing_creations - before.backing_creations;
    result.backing_retirements = after.backing_retirements - before.backing_retirements;
    result.buffers_created = buffers_after.buffers_created - buffers_before.buffers_created;
    std::uint64_t vertices = 0;
    for (const auto& entry : list)
    {
        REQUIRE(entry.mTexImage != nullptr);
        REQUIRE(entry.mTexImageOwner.notNull());
        vertices += entry.mCount;
    }
    REQUIRE(vertices == (cell == Cell::empty ? 0u : quads * 6u));
    if (cell == Cell::empty) REQUIRE(list.empty());
    else { REQUIRE_FALSE(list.empty()); REQUIRE(list.size() <= quads); }
    std::string error;
    LLRender::EMetalUICaptureEndState state{};
    std::unique_ptr<ALMetalTexture> output;
    result.end_submit = timed([&] {
        output = gGL.endMetalUITextureCapture(true, false, nullptr, &error, &state);
    });
    INFO(error); REQUIRE(state == LLRender::EMetalUICaptureEndState::COMPLETE); REQUIRE(output);
    bool complete = false;
    result.wait = timed([&] { complete = ui.frames->waitUntilIdle(10000, &error); });
    INFO(error); REQUIRE(complete);
    if (counted)
    {
        const auto info = ALMetalDevice::renderInfo();
        REQUIRE(info.enabled); REQUIRE(info.draw_calls_known); REQUIRE(info.input_elements_known);
        REQUIRE(info.draw_calls > 0);
        REQUIRE(info.input_elements == 6u + (cell == Cell::empty ? 0u : quads * 6u));
        std::cout << "UI_BIND_REASSERT_STRUCTURE cell=" << cellName(cell)
            << " native_draws_including_setup_seed=" << info.draw_calls
            << " native_input_elements_including_setup_seed=" << info.input_elements
            << " list_records=" << result.list_records << " registered_backing_creations=" << result.backing_creations
            << " typed_buffers_created=" << result.buffers_created << '\n';
    }
    result.release = timed([&] { list.clear(); });
    std::vector<U8> pixels(width * height * 4);
    REQUIRE(output->readback(*ui.device, 0, 0, {}, pixels.data(), width * 4, &error));
    const Color expected = cell == Cell::switched ? second_font_color : cell == Cell::srgb ? Color{17,33,65,255} : first_font_color;
    REQUIRE(pixels == solid(expected)); // Positive readback is outside every clock.
    return result;
}
}

TEST_CASE("Published image UI reassertions preserve sampler image raw and unbind boundaries",
          "[ui-bind-reassert][almetal]")
{
    using namespace ui_bind_reassert_test;
    Fixture ui;
    LLGLDisable blend(GL_BLEND), cull(GL_CULL_FACE), scissor(GL_SCISSOR_TEST);
    LLGLDepthTest depth(GL_FALSE);
    auto raw = ui.texture(first_pixels);
    auto* slot = gGL.getTextureSlot(0);
    for (const bool eligible : {false, true})
    {
        CAPTURE(eligible);
        auto image = eligible ? ui.fontImage(first_font) : ui.image(first_pixels);
        auto other = eligible ? ui.fontImage(second_font) : ui.image(second_pixels);
        Fixture::inputMetadata(*image, "sampler_boundary", eligible);
        ui.begin();
        REQUIRE(slot->bindSampled(image.get(), ALSamplers::PointClamp)); ui.quad(0, 8, 1.25f);
        REQUIRE(slot->bindSampled(image.get(), ALSamplers::PointClamp)); ui.quad(8, 16, 1.25f);
        REQUIRE(slot->bindSampled(image.get(), ALSamplers::PointWrap)); ui.quad(16, 24, 1.25f);
        REQUIRE(slot->bindSampled(other.get(), ALSamplers::PointClamp)); ui.quad(24, 32);
        REQUIRE(slot->bindNative(raw.get(), ALTextureSlot::TT_TEXTURE, ALSamplers::PointClamp)); ui.quad(32, 40);
        slot->unbind(); ui.quad(40, 48);
        const auto pixels = ui.finish();
        ui.checkStripe(pixels, 0, 16, eligible ? Color{43,43,43,191} : Color{0,255,0,255});
        ui.checkStripe(pixels, 16, 24, eligible ? first_font_color : Color{255,0,0,255});
        ui.checkStripe(pixels, 24, 32, eligible ? second_font_color : Color{17,33,65,255});
        ui.checkStripe(pixels, 32, 40, {255,0,0,255});
        ui.checkStripe(pixels, 40, 48, {255,255,255,255});
    }
}

TEST_CASE("Image UI reassertions consume current publication and preserve cancelled or failed uploads",
          "[ui-bind-reassert][almetal]")
{
    using namespace ui_bind_reassert_test;
    Fixture ui;
    LLGLDisable blend(GL_BLEND), cull(GL_CULL_FACE), scissor(GL_SCISSOR_TEST);
    LLGLDepthTest depth(GL_FALSE);
    auto* slot = gGL.getTextureSlot(0);
    for (const bool eligible : {false, true})
    for (unsigned outcome = 0; outcome < 3; ++outcome)
    {
        CAPTURE(eligible, outcome);
        auto image = eligible ? ui.fontImage(first_font) : ui.image(first_pixels);
        Fixture::inputMetadata(*image, "publication_before", eligible);
        auto old = image->getMetalTextureLease(); REQUIRE(old);
        const auto revision = image->nativePublication().publishedRevision();
        ui.begin();
        REQUIRE(slot->bindSampled(image.get(), ALSamplers::PointClamp)); ui.quad(0, 24);
        image->beginUpload();
        auto replacement = eligible ? fontRaw(4, 13, 159) : solidRaw(4, {13,99,211,255});
        if (outcome == 2) CHECK_FALSE(image->createMetalTexture(0, static_cast<const LLImageRaw*>(nullptr)));
        else REQUIRE(image->createMetalTexture(0, replacement.get()));
        REQUIRE(image->getMetalTextureLease() == old);
        if (outcome == 0) image->publishMetalTextureAuthoritative();
        else image->cancelUpload();
        REQUIRE(image->getMetalTexture());
        if (outcome == 0)
        {
            REQUIRE(image->getMetalTextureLease() != old);
            REQUIRE(image->nativePublication().publishedRevision() > revision);
        }
        else REQUIRE(image->getMetalTextureLease() == old);
        Fixture::inputMetadata(*image, "publication_after", eligible);
        REQUIRE(slot->bindSampled(image.get(), ALSamplers::PointClamp)); ui.quad(24, 48);
        // The preexisting contract resolves pending vertices at flush, after
        // publication, rather than pinning the backing seen when queued.
        const Color expected = outcome == 0 ? (eligible ? Color{13,13,13,159} : Color{13,99,211,255})
            : (eligible ? first_font_color : Color{255,0,0,255});
        REQUIRE(ui.finish() == solid(expected));
    }
}

TEST_CASE("Image UI reassertions reject never published withdrawn and null bindings",
          "[ui-bind-reassert][almetal]")
{
    using namespace ui_bind_reassert_test;
    Fixture ui;
    DefaultImage no_fallback;
    LLGLDisable blend(GL_BLEND), cull(GL_CULL_FACE), scissor(GL_SCISSOR_TEST);
    LLGLDepthTest depth(GL_FALSE);
    auto* slot = gGL.getTextureSlot(0);
    for (unsigned failure = 0; failure < 4; ++failure)
    {
        CAPTURE(failure);
        auto ready = ui.fontImage(first_font);
        LLPointer<LLImageGL> missing = new LLImageGL(false);
        if (failure == 1)
        {
            missing->beginUpload();
            auto raw = fontRaw(2, 13, 159);
            REQUIRE(missing->createMetalTexture(0, raw.get()));
            REQUIRE_FALSE(missing->getMetalTexture());
        }
        ui.begin(); REQUIRE(slot->bindSampled(ready.get(), ALSamplers::PointClamp)); ui.quad(0, width);
        if (failure == 2)
        {
            ready->discardMetalTexture(); REQUIRE_FALSE(ready->getMetalTexture());
            CHECK_FALSE(slot->bindSampled(ready.get(), ALSamplers::PointClamp));
        }
        else CHECK_FALSE(slot->bindSampled(failure == 3 ? nullptr : missing.get(), ALSamplers::PointClamp));
        ui.rejected();
        if (failure == 1) missing->cancelUpload();
    }
}

TEST_CASE("Image UI reassertions preserve retained lists force boundaries and automatic capacity flushes",
          "[ui-bind-reassert][almetal]")
{
    using namespace ui_bind_reassert_test;
    Fixture ui;
    LLGLDisable blend(GL_BLEND), cull(GL_CULL_FACE), scissor(GL_SCISSOR_TEST);
    LLGLDepthTest depth(GL_FALSE);
    auto image = ui.fontImage(first_font), other = ui.fontImage(second_font);
    auto* slot = gGL.getTextureSlot(0);
    List list;
    slot->unbind(); ui.begin(); gGL.beginList(&list);
    for (unsigned i = 0; i < quads; ++i)
    { REQUIRE(slot->bindSampled(image.get(), ALSamplers::PointClamp)); ui.quad(0, width); }
    gGL.endList();
    REQUIRE_FALSE(list.empty()); REQUIRE(list.size() <= quads);
    unsigned vertices = 0;
    for (const auto& entry : list)
    { REQUIRE(entry.mTexImage == image.get()); REQUIRE(entry.mTexImageOwner.notNull()); vertices += entry.mCount; }
    REQUIRE(vertices == quads * 6u);
    REQUIRE(ui.finish() == solid(first_font_color));
    std::cout << "UI_BIND_REASSERT_LIST records=" << list.size() << " input_vertices=" << vertices << '\n';
    image = nullptr; // The retained entries now own the image through replay.
    ui.begin(); REQUIRE(slot->bindSampled(other.get(), ALSamplers::PointWrap));
    for (auto& entry : list) entry.drawWithMatrix();
    REQUIRE(ui.finish() == solid(first_font_color));
    list.clear();

    ui.begin(); gGL.beginList(&list);
    REQUIRE(slot->bindSampled(other.get(), ALSamplers::PointClamp)); ui.quad(0, 24);
    REQUIRE(slot->bindSampled(other.get(), ALSamplers::PointClamp, true)); ui.quad(24, 48);
    gGL.endList(); REQUIRE(list.size() == 2); // Existing forced boundary, valid in both arms.
    REQUIRE(ui.finish() == solid(second_font_color)); list.clear();

    // Exceeds the immediate stream's primitive-aware automatic flush point;
    // do not assert that a coalesced candidate can emit this as one draw.
    {
        CountedFrame counted;
        ui.begin();
        for (unsigned i = 0; i < 400; ++i)
        { REQUIRE(slot->bindSampled(other.get(), ALSamplers::PointClamp)); ui.quad(0, width); }
        REQUIRE(ui.finish() == solid(second_font_color));
        const auto info = ALMetalDevice::renderInfo();
        REQUIRE(info.input_elements_known);
        REQUIRE(info.input_elements == 400u * 6u);
    }
}

TEST_CASE("Native image UI list bindings expose exact counted work without timing collection",
          "[ui-bind-reassert][ui-bind-reassert-counts][almetal]")
{
    using namespace ui_bind_reassert_test;
    Fixture ui;
    REQUIRE(ui.device->resourcePlanningMode() == ALMetalResourcePlanMode::enabled);
    REQUIRE_FALSE(ALMetalDevice::commandTimingEnabled());
    LLGLDisable blend(GL_BLEND), cull(GL_CULL_FACE), scissor(GL_SCISSOR_TEST);
    LLGLDepthTest depth(GL_FALSE);
    const std::array<LLPointer<LLImageGL>, 3> images{{ui.fontImage(first_font), ui.fontImage(second_font), ui.image(second_pixels)}};
    Fixture::inputMetadata(*images[2], "sRGB_slow_control", false);
    for (const auto cell : {Cell::same, Cell::switched, Cell::empty, Cell::srgb})
    { CountedFrame counted; sample(ui, images, cell, true); }
    REQUIRE_FALSE(ALMetalDevice::renderInfo().enabled);
}

TEST_CASE("Native image UI list binding CPU cost keeps switched and empty queue controls",
          "[.ui-bind-reassert-cost][almetal]")
{
    using namespace ui_bind_reassert_test;
#ifndef NDEBUG
    FAIL("UI binding cost requires optimized Release test objects and libraries");
#endif
    REQUIRE_FALSE(enabled("MTL_DEBUG_LAYER")); REQUIRE_FALSE(enabled("MTL_SHADER_VALIDATION"));
    REQUIRE_FALSE(enabled("MTL_CAPTURE_ENABLED")); REQUIRE_FALSE(enabled("MTL_HUD_ENABLED"));
    REQUIRE_FALSE(ALMetalDevice::commandTimingEnabled()); REQUIRE_FALSE(ALMetalDevice::renderInfo().enabled);
    const char* output = std::getenv("ALCHEMY_UI_BIND_COST_OUTPUT"); REQUIRE(output); REQUIRE(*output);
    const std::filesystem::path directory(output); REQUIRE(directory.is_absolute());
    std::filesystem::create_directories(directory); REQUIRE(std::filesystem::is_empty(directory));
    Fixture ui;
    REQUIRE(ui.device->resourcePlanningMode() == ALMetalResourcePlanMode::enabled);
    LLGLDisable blend(GL_BLEND), cull(GL_CULL_FACE), scissor(GL_SCISSOR_TEST);
    LLGLDepthTest depth(GL_FALSE);
    const std::array<LLPointer<LLImageGL>, 3> images{{ui.fontImage(first_font), ui.fontImage(second_font), ui.image(second_pixels)}};
    Fixture::inputMetadata(*images[2], "sRGB_slow_control", false);
    for (const auto cell : {Cell::same, Cell::switched, Cell::empty, Cell::srgb}) sample(ui, images, cell);
    constexpr std::array<std::array<Cell, 4>, 4> orders{{
        {Cell::same, Cell::switched, Cell::srgb, Cell::empty},
        {Cell::switched, Cell::empty, Cell::same, Cell::srgb},
        {Cell::empty, Cell::srgb, Cell::switched, Cell::same},
        {Cell::srgb, Cell::same, Cell::empty, Cell::switched}}};
    std::array<Cost, (warmups + measured) * 4> rows{};
    unsigned row = 0;
    for (unsigned block = 0; block < warmups + measured; ++block)
        for (unsigned order = 0; order < 4; ++order)
        {
            auto result = sample(ui, images, orders[block % orders.size()][order]);
            result.block = block; result.order = order; rows[row++] = result;
        }
    std::ofstream csv(directory / "ui-bind-cost.csv"); REQUIRE(csv.good());
    csv << std::setprecision(12)
        << "cell,phase,block,order,binds,queued_quads,encode_wall_ms,encode_thread_cpu_ms,end_submit_wall_ms,end_submit_thread_cpu_ms,wait_wall_ms,wait_thread_cpu_ms,list_release_wall_ms,list_release_thread_cpu_ms,list_records,registered_backing_creations,registered_backing_retirements,typed_buffers_created\n";
    for (const auto& result : rows)
        csv << cellName(result.cell) << ',' << (result.block < warmups ? "warmup" : "measured") << ',' << result.block << ','
            << result.order << ',' << quads << ',' << (result.cell == Cell::empty ? 0 : quads) << ','
            << result.encode.wall << ',' << result.encode.cpu << ',' << result.end_submit.wall << ',' << result.end_submit.cpu << ','
            << result.wait.wall << ',' << result.wait.cpu << ',' << result.release.wall << ',' << result.release.cpu << ','
            << result.list_records << ',' << result.backing_creations << ',' << result.backing_retirements << ',' << result.buffers_created << '\n';
    csv.close(); REQUIRE(csv.good());
    std::ofstream scope(directory / "scope.txt"); REQUIRE(scope.good());
    scope << "resource_planning=enabled\nrender_info_collector=off\ncommand_timing=off\nwidth=" << width << "\nheight=" << height
          << "\nbuiltin_library_identity=" << ui.library_identity
          << "\nbinds_per_sample=" << quads << "\nwarmups_per_cell=" << warmups << "\nmeasured_per_cell=" << measured
          << "\ncell_order=balanced_Williams_four_block_cycle_0132_1203_2310_3021\n"
             "eligible_inputs=actual_two_component_luminance_alpha_RG8_RRRG_font_contract\n"
             "sRGB_control=actual_four_component_RGBA8_sRGB_PointClamp_decode_false_conservative_slow_path\n"
             "encode_scope=actual_slot_bindSampled_LLRender_queued_geometry_and_endList_final_flush\n"
             "list_recording=active_all_cells\nsetup_seed=one_quad_and_flush_before_clock_and_allocation_snapshot\n"
             "end_submit_scope=whole_endMetalUITextureCapture_including_encoder_end_cache_state_restore_and_async_submit\n"
             "wait_scope=frame_scheduler_waitUntilIdle\nrelease_scope=recorded_list_clear_after_completion\n"
             "CPU_clock=CLOCK_THREAD_CPUTIME_ID\nregistered_backing_counters=cumulative_Plan_backing_creations_retirements_encoding_span_only\n"
             "typed_buffer_counter=cumulative_ALMetalBuffer_factory_creations_encoding_span_only\n"
             "allocation_counters_are_not_physical_memory_or_GPU_cost\npositive_exact_pixel_readback=every_sample_outside_clocks\n"
             "excluded=initial_device_images_upload_PSO_and_per_sample_target_frame_seed_readback_IO\n"
             "native_draw_counts=separate_RenderInfo_structural_case_only\nvalidation=off\ncapture=off\nHUD=off\n"
             "GPU_ms=not_measured\nviewer_FPS=not_measured\nperformance_thresholds=none\n";
    for (unsigned i = 0; i < images.size(); ++i)
    {
        const auto* texture = images[i]->getMetalTexture(); REQUIRE(texture);
        const auto& signal = images[i]->nativePublication();
        scope << "input_" << i << "_components=" << U32(images[i]->getComponents())
            << "\ninput_" << i << "_typed_format=" << U32(texture->descriptor().format)
            << "\ninput_" << i << "_signal_identity=" << signal.identity()
            << "\ninput_" << i << "_mutation=" << signal.mutationRevision()
            << "\ninput_" << i << "_published=" << signal.publishedRevision()
            << "\ninput_" << i << "_native_ready=" << (texture->nativeHandle() != nullptr) << '\n';
    }
    scope.close(); REQUIRE(scope.good());
    std::cout << "UI_BIND_REASSERT_COST rows=" << rows.size() << " output=" << directory << '\n';
}
