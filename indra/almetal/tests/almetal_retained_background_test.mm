/**
 * @file almetal_retained_background_test.mm
 * @brief Real GPU regressions for retained pre-UI color/depth ownership.
 *
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Alchemy Viewer Source Code
 * Copyright (C) 2026, Alchemy Viewer Project
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation;
 * version 2.1 of the License only.
 * $/LicenseInfo$
 */
#include "../almetalretainedbackground.h"
#include "../almetaluirenderer.h"
#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <limits>
#include <memory>
#include <vector>

// Invoke the production compositor without exposing or duplicating Impl.
struct ALMetalUIRendererTestAccess
{
    static bool replay(ALMetalUIRenderer& ui, ALMetalRenderTarget& generated,
                       std::string* error)
    {
        return ui.replayUIOntoGenerated(generated, error);
    }
};

namespace
{
using Backing = ALMetalRetainedBackground;
struct Fixture
{
    std::string error;
    std::unique_ptr<ALMetalDevice> device;
    std::unique_ptr<ALMetalFrameScheduler> scheduler;
    std::unique_ptr<ALMetalUIRenderer> ui;
    std::unique_ptr<ALMetalBuffer> vertices, indices;
    std::unique_ptr<ALMetalShaderLibrary> pattern_library;
    std::unique_ptr<ALMetalRenderPipeline> pattern_pipeline;
    std::unique_ptr<ALMetalDepthStencilState> pattern_depth;
    Fixture()
    {
        device = ALMetalDevice::create(&error); INFO(error); REQUIRE(device);
        scheduler = ALMetalFrameScheduler::create(*device, 3, &error); REQUIRE(scheduler);
        ui = ALMetalUIRenderer::createForTexture(*device, *scheduler,
            ALMetalPixelFormat::bgra8_unorm, &error); INFO(error); REQUIRE(ui);
        const float positions[3][4]={{-1,-1,0,1},{3,-1,0,1},{-1,3,0,1}};
        std::array<std::uint8_t, 84> data{};
        std::memcpy(data.data(), positions, sizeof(positions));
        std::memset(data.data()+72,255,12);
        ALMetalBufferDescriptor bd; bd.length=data.size();
        bd.storage=ALMetalStorageMode::shared; bd.label="Retained UI fullscreen SoA";
        vertices=ALMetalBuffer::create(*device,bd,&error); REQUIRE(vertices);
        REQUIRE(vertices->write(0,data.data(),data.size(),&error));
        const std::array<std::uint16_t,3> ids{0,1,2};
        bd.length=sizeof(ids); bd.label="Retained UI HUD indexed triangle";
        indices=ALMetalBuffer::create(*device,bd,&error); REQUIRE(indices);
        REQUIRE(indices->write(0,ids.data(),sizeof(ids),&error));
    }
    Backing::Context context(bool reverse=false, std::uint32_t w=32,
                             std::uint32_t h=16, std::uint64_t generation=1)
    {
        // A headless compatibility token, not a simulated CAMetalLayer resize.
        return {device.get(),this,generation,w,h,reverse};
    }
    ALMetalRenderTargetDescriptor descriptor(const Backing::Context& c)
    {
        ALMetalRenderTargetDescriptor d; d.width=c.width; d.height=c.height;
        d.colors[0].format=c.color_format;
        d.depth_stencil_format=ALMetalPixelFormat::depth32_float_stencil8;
        d.depth_stencil_shader_read=true; d.label="Retained immutable world pair";
        return d;
    }
    void clearWorld(ALMetalRenderTarget& target, bool reverse)
    {
        ALMetalRenderPassConfig pc;
        pc.colors[0].clear={0,0,1,1};
        pc.depth_store=ALMetalStoreAction::store;
        pc.stencil_store=ALMetalStoreAction::store;
        pc.clear_depth=reverse?.625:.375;
        auto pass=target.makeRenderPass(pc,&error); REQUIRE(pass);
        auto command=device->makeCommandBuffer("Retained world GPU producer",&error); REQUIRE(command);
        auto encoder=ALMetalRenderEncoder::begin(*command,*pass,"World clear",&error); REQUIRE(encoder);
        REQUIRE(encoder->end(&error)); REQUIRE(command->commit(&error));
    }
    static std::array<std::uint8_t,4> pattern(unsigned x,unsigned y)
    {
        return {static_cast<std::uint8_t>((x%4)*64),
            static_cast<std::uint8_t>((y%4)*64),
            static_cast<std::uint8_t>(((x/4+y/4)%2)*128),255};
    }
    void patternWorld(ALMetalRenderTarget& target)
    {
        if (!pattern_pipeline)
        {
            pattern_library=ALMetalShaderLibrary::loadBuiltin(*device,&error); REQUIRE(pattern_library);
            ALMetalRenderPipelineDescriptor pd;
            pd.library=pattern_library.get(); pd.vertex_function="almetal_resample_vertex";
            pd.fragment_function="almetal_ui_depth_clear_fragment";
            pd.colors[0].format=ALMetalPixelFormat::bgra8_unorm;
            pd.colors[0].write_mask=ALMetalColorWriteMask::none;
            pd.depth_stencil_format=ALMetalPixelFormat::depth32_float_stencil8;
            pd.label="Retained resize independent quadrant depth producer";
            pattern_pipeline=ALMetalRenderPipeline::create(*device,pd,&error); REQUIRE(pattern_pipeline);
            ALMetalDepthStencilDescriptor dd; dd.depth_compare=ALMetalCompareFunction::always;
            dd.label="Retained quadrant depth write";
            pattern_depth=ALMetalDepthStencilState::create(*device,dd,&error); REQUIRE(pattern_depth);
        }
        const auto w=target.descriptor().width,h=target.descriptor().height;
        std::vector<std::uint8_t> color(w*h*4);
        for(unsigned y=0;y<h;++y) for(unsigned x=0;x<w;++x)
        {
            const auto p=pattern(x,y);
            std::copy(p.begin(),p.end(),color.begin()+(y*w+x)*4);
        }
        auto command=device->makeCommandBuffer("Retained patterned source",&error); REQUIRE(command);
        // This target owns mutable storage; the target accessor is read-only
        // because ordinary render consumers do not upload attachment pixels.
        REQUIRE(const_cast<ALMetalTexture*>(target.colorTexture(0))->upload(
            *command,0,0,{},color.data(),w*4,&error));
        ALMetalRenderPassConfig pc; pc.colors[0].load=ALMetalLoadAction::load;
        pc.depth_store=ALMetalStoreAction::store; pc.stencil_store=ALMetalStoreAction::store;
        auto pass=target.makeRenderPass(pc,&error); REQUIRE(pass);
        auto encoder=ALMetalRenderEncoder::begin(*command,*pass,"Quadrant raw depth",&error); REQUIRE(encoder);
        REQUIRE(encoder->setPipeline(*pattern_pipeline,&error));
        REQUIRE(encoder->setDepthStencilState(pattern_depth.get(),&error));
        REQUIRE(encoder->setViewport({0,0,static_cast<double>(w),static_cast<double>(h),0,1},&error));
        REQUIRE(encoder->setCullMode(ALMetalCullMode::none,&error));
        for(unsigned q=0;q<4;++q)
        {
            const float z=.125f+.25f*q;
            REQUIRE(encoder->setScissor({(q%2)*(w/2),(q/2)*(h/2),w/2,h/2},&error));
            REQUIRE(encoder->setFragmentBytes(0,&z,sizeof(z),&error));
            REQUIRE(encoder->draw(ALMetalPrimitiveType::triangle,0,3,1,&error));
        }
        REQUIRE(encoder->end(&error)); REQUIRE(command->commit(&error));
    }
    std::vector<std::uint8_t> compose(const Backing::Lease& record,
        ALMetalScissorRect region, const std::array<float,4>& color,
        bool hud=false, bool occlusion=false)
    {
        REQUIRE(record); const auto& c=record->context;
        REQUIRE(ui->setFrameBackground(record->colorTexture(),&error));
        REQUIRE(ui->setFrameDepth(record->depthTexture(),&error));
        const ALMetalScissorRect full{0,0,c.width,c.height};
        REQUIRE(ui->clearFrameDepthRects(&full,1,c.reverse_z?0.f:1.f,&error));
        REQUIRE(ui->restoreFrameDepthRects(&full,1,ALMetalCompareFunction::always,&error));
        ALMetalUIBatch batch; batch.vertices=vertices.get();
        batch.texcoord_offset=48; batch.color_offset=72; batch.vertex_count=3;
        batch.shader=ALMetalUIShader::uniform_color; batch.blend.enabled=false;
        batch.depth.enabled=true; batch.depth.write_enabled=false;
        batch.depth.reverse_z=c.reverse_z; batch.depth.compare=ALMetalCompareFunction::always;
        if(occlusion) batch.depth.compare=c.reverse_z
            ? ALMetalCompareFunction::greater_equal:ALMetalCompareFunction::less_equal;
        batch.target_width=c.width; batch.target_height=c.height;
        batch.viewport={0,0,static_cast<double>(c.width),static_cast<double>(c.height),0,1};
        batch.scissor=region; std::copy(color.begin(),color.end(),batch.solid_color);
        for(unsigned i=0;i<4;++i)
        {
            batch.matrices.modelview[i*4+i]=1; batch.matrices.projection[i*4+i]=1;
            batch.matrices.modelview_projection[i*4+i]=1;
            batch.matrices.inverse_projection[i*4+i]=1; batch.matrices.texture0[i*4+i]=1;
        }
        if(occlusion) batch.matrices.modelview_projection[14]=c.reverse_z?.5f:0.f;
        bool drawn=false;
        if (hud)
        {
            ALMetalHUDIndexedBatch attached;
            attached.vertices=vertices.get(); attached.vertex_count=3;
            attached.indices=indices.get(); attached.index_count=3;
            attached.shader=ALMetalHUDShader::debug;
            attached.matrices=batch.matrices; attached.blend=batch.blend;
            attached.depth=batch.depth; attached.viewport=batch.viewport;
            attached.scissor=batch.scissor; attached.target_width=c.width;
            attached.target_height=c.height; attached.double_sided=true;
            std::copy(color.begin(),color.end(),attached.highlight_color);
            drawn=ui->drawHUDIndexed(attached,&error);
        }
        else
        {
            drawn=ui->draw(batch,&error);
        }
        INFO(error);
        REQUIRE(drawn);
        REQUIRE(ui->endFrame(&error));
        std::vector<std::uint8_t> pixels(c.width*c.height*4);
        REQUIRE(ui->outputTexture()->readback(*device,0,0,{},pixels.data(),c.width*4,&error));
        std::vector<float> source_depth(c.width*c.height), output_depth(c.width*c.height);
        REQUIRE(record->depthTexture()->readback(*device,0,0,{},source_depth.data(),c.width*4,&error));
        REQUIRE(ui->outputDepthTexture()->readback(*device,0,0,{},output_depth.data(),c.width*4,&error));
        CHECK(output_depth==source_depth); // Actual localized clear+restore path, no epsilon.
        return pixels;
    }
    void check(const Backing::Context& c, const std::vector<std::uint8_t>& pixels,
        ALMetalScissorRect region, std::array<std::uint8_t,4> overlay,
        std::array<std::uint8_t,4> world={255,0,0,255})
    {
        for(unsigned y=0;y<c.height;++y) for(unsigned x=0;x<c.width;++x)
        {
            const auto expected=x>=region.x&&x<region.x+region.width&&
                y>=region.y&&y<region.y+region.height?overlay:world;
            for(unsigned k=0;k<4;++k) CHECK(pixels[(y*c.width+x)*4+k]==expected[k]);
        }
    }
};
}

namespace
{
struct UIReplayFixture : Fixture
{
    Backing::Context c;
    std::shared_ptr<ALMetalBuffer> owned_vertices, owned_indices;
    std::shared_ptr<ALMetalTexture> coverage, white;
    std::unique_ptr<ALMetalRenderTarget> world, generated;
    std::unique_ptr<ALMetalUIRenderer> reference;
    std::vector<std::uint8_t> world_pixels;
    std::vector<float> world_depth;
    std::size_t pixel_bytes;

    UIReplayFixture(bool linear, bool reverse)
        : c(context(reverse, 16, 8)), pixel_bytes(linear ? 8 : 4)
    {
        c.color_format = linear ? ALMetalPixelFormat::rgba16_float : ALMetalPixelFormat::rgba8_unorm;
        c.linear_display = linear;
        ui = ALMetalUIRenderer::createForTexture(*device, *scheduler, c.color_format, &error, false, linear);
        reference = ALMetalUIRenderer::createForTexture(*device, *scheduler, c.color_format, &error, false, linear);
        INFO(error); REQUIRE(ui); REQUIRE(reference);
        owned_vertices = std::move(vertices);
        owned_indices = std::move(indices);
        // The real UI layout: float4 positions, float2 UVs, then uchar4 tint.
        // Varying sampled alpha plus vertex opacity exercises AA-like edges.
        std::array<std::uint8_t, 84> bytes{};
        const float positions[3][4] = {{-1,-1,0,1},{3,-1,0,1},{-1,3,0,1}};
        const float uv[3][2] = {{0,0},{2,0},{0,2}};
        const std::uint8_t tint[3][4] = {{255,255,255,192},{255,255,255,192},{255,255,255,192}};
        std::memcpy(bytes.data(), positions, sizeof(positions));
        std::memcpy(bytes.data() + 48, uv, sizeof(uv));
        std::memcpy(bytes.data() + 72, tint, sizeof(tint));
        REQUIRE(owned_vertices->write(0, bytes.data(), bytes.size(), &error));
        world = ALMetalRenderTarget::create(*device, descriptor(c), &error);
        generated = ALMetalRenderTarget::create(*device, descriptor(c), &error);
        REQUIRE(world); REQUIRE(generated);
        auto command = device->makeCommandBuffer("UI replay same-world input producer", &error);
        REQUIRE(command);
        for (auto* target : {world.get(), generated.get()})
        {
            ALMetalRenderPassConfig config;
            config.colors[0].clear = linear ? ALMetalClearColor{4,2,1,1} : ALMetalClearColor{.25,.5,.75,1};
            config.depth_store = config.stencil_store = ALMetalStoreAction::store;
            config.clear_depth = reverse ? .625 : .375;
            auto pass = target->makeRenderPass(config, &error); REQUIRE(pass);
            auto encoder = ALMetalRenderEncoder::begin(*command, *pass, "Identical real/generated world clear", &error);
            REQUIRE(encoder); REQUIRE(encoder->end(&error));
        }
        ALMetalTextureDescriptor texture;
        texture.width = 4; texture.height = 1;
        texture.format = ALMetalPixelFormat::rgba8_unorm;
        texture.storage = ALMetalStorageMode::private_gpu;
        texture.usage = ALMetalTextureUsage::shader_read;
        coverage = ALMetalTexture::create(*device, texture, &error); REQUIRE(coverage);
        white = ALMetalTexture::create(*device, texture, &error); REQUIRE(white);
        const std::array<std::uint8_t,16> alpha_pixels{255,255,255,0, 255,255,255,85, 255,255,255,170, 255,255,255,255};
        std::array<std::uint8_t,16> white_pixels; white_pixels.fill(255);
        REQUIRE(coverage->upload(*command,0,0,{},alpha_pixels.data(),16,&error));
        REQUIRE(white->upload(*command,0,0,{},white_pixels.data(),16,&error));
        REQUIRE(command->commit(&error));
        world_pixels = readColor(world->colorTexture(0));
        world_depth = readDepth(world->depthStencilTexture());
        CHECK(readColor(generated->colorTexture(0)) == world_pixels);
        CHECK(readDepth(generated->depthStencilTexture()) == world_depth);
    }
    std::vector<std::uint8_t> readColor(const ALMetalTexture* texture)
    {
        REQUIRE(texture);
        std::vector<std::uint8_t> result(c.width*c.height*pixel_bytes);
        REQUIRE(texture->readback(*device,0,0,{},result.data(),c.width*pixel_bytes,&error));
        return result;
    }
    std::vector<float> readDepth(const ALMetalTexture* texture)
    {
        REQUIRE(texture);
        std::vector<float> result(c.width*c.height);
        REQUIRE(texture->readback(*device,0,0,{},result.data(),c.width*sizeof(float),&error));
        return result;
    }
    static ALMetalColorWriteMask rgbMask()
    {
        return static_cast<ALMetalColorWriteMask>(static_cast<std::uint8_t>(ALMetalColorWriteMask::red) |
            static_cast<std::uint8_t>(ALMetalColorWriteMask::green) | static_cast<std::uint8_t>(ALMetalColorWriteMask::blue));
    }
    ALMetalUIBatch batch(ALMetalScissorRect scissor, std::array<float,4> color)
    {
        ALMetalUIBatch value;
        value.vertices = owned_vertices.get(); value.vertex_lease = owned_vertices;
        value.vertex_count = 3; value.texcoord_offset = 48; value.color_offset = 72;
        value.shader = ALMetalUIShader::uniform_color;
        value.target_width = c.width; value.target_height = c.height;
        value.viewport = {0,0,double(c.width),double(c.height),0,1}; value.scissor = scissor;
        value.blend.write_mask = rgbMask();
        std::copy(color.begin(), color.end(), value.solid_color);
        for (unsigned i=0;i<4;++i)
        {
            value.matrices.modelview_projection[i*4+i]=1;
            value.matrices.texture0[i*4+i]=1;
        }
        return value;
    }
    void start(ALMetalUIRenderer& renderer, bool replay)
    {
        renderer.setInterpolationUIReplayRequested(replay);
        REQUIRE(renderer.setFrameBackground(world->colorTexture(0), &error));
        REQUIRE(renderer.setFrameDepth(world->depthStencilTexture(), &error));
    }
    void orderedDraws(ALMetalUIRenderer& renderer)
    {
        auto menu = batch({0,6,16,2}, {.1f,.15f,.25f,.6f});
        REQUIRE(renderer.draw(menu, &error));
        auto aa = batch({0,3,16,3}, {1,1,1,1});
        aa.shader = ALMetalUIShader::textured;
        aa.texture = coverage.get(); aa.texture_lease = coverage;
        aa.sampler.min_filter = aa.sampler.mag_filter = ALMetalSamplerFilter::nearest;
        REQUIRE(renderer.draw(aa, &error));
        auto multiply = batch({8,0,8,3}, {.5f,.75f,.25f,1});
        multiply.blend.source_rgb = ALMetalBlendFactor::destination_color;
        multiply.blend.destination_rgb = ALMetalBlendFactor::source_color;
        REQUIRE(renderer.draw(multiply, &error));

        const ALMetalScissorRect hud_rect{0,0,8,3};
        auto under = batch(hud_rect, {1,0,0,1});
        under.blend.enabled = false;
        under.depth.enabled = true; under.depth.reverse_z = c.reverse_z;
        under.depth.compare = c.reverse_z ? ALMetalCompareFunction::greater_equal : ALMetalCompareFunction::less_equal;
        under.matrices.modelview_projection[14] = c.reverse_z ? .75f : -.5f;
        REQUIRE(renderer.draw(under, &error));
        REQUIRE(renderer.clearFrameDepthRects(&hud_rect,1,c.reverse_z?0.f:1.f,&error));
        ALMetalHUDIndexedBatch hud;
        hud.vertices = owned_vertices.get(); hud.vertex_lease = owned_vertices;
        hud.indices = owned_indices.get(); hud.index_lease = owned_indices;
        hud.vertex_count = 3; hud.index_count = 3; hud.texcoord_offset = 48; hud.color_offset = 72;
        hud.textures[0] = white.get(); hud.texture_leases[0] = white; hud.texture_count = 1;
        hud.double_sided = true; hud.blend = under.blend; hud.blend.enabled = true;
        hud.depth = under.depth; hud.depth.write_enabled = true;
        hud.matrices = under.matrices; hud.target_width = c.width; hud.target_height = c.height;
        hud.viewport = under.viewport; hud.scissor = {0,0,4,3};
        hud.matrices.modelview_projection[14] = c.reverse_z ? .875f : -.75f;
        REQUIRE(renderer.drawHUDIndexed(hud,&error));
        // This half lies behind the original world: only the ordered localized
        // clear permits it. The following restore must hide the later probe.
        hud.scissor = {4,0,4,3};
        hud.matrices.modelview_projection[14] = c.reverse_z ? .5f : 0.f;
        REQUIRE(renderer.drawHUDIndexed(hud,&error));
        REQUIRE(renderer.restoreFrameDepthRects(&hud_rect,1,under.depth.compare,&error));
        auto hidden_probe = under;
        hidden_probe.solid_color[0]=0; hidden_probe.solid_color[1]=1; hidden_probe.solid_color[2]=0;
        hidden_probe.matrices.modelview_projection[14] = c.reverse_z ? .55f : -.1f;
        REQUIRE(renderer.draw(hidden_probe,&error));
    }
    bool changedAt(const std::vector<std::uint8_t>& pixels, unsigned x, unsigned y)
    {
        const auto offset=(y*c.width+x)*pixel_bytes;
        return !std::equal(pixels.begin()+offset,pixels.begin()+offset+pixel_bytes,world_pixels.begin()+offset);
    }
};
}

TEST_CASE("Generated UI replay matches real ordered blend and HUD depth pixels exactly",
          "[almetal][retained-background][interpolation-ui-replay]")
{
    for (bool linear : {false,true}) for (bool reverse : {false,true})
    {
        INFO("linear display=" << linear << ", reverse Z=" << reverse);
        UIReplayFixture f(linear,reverse);
        f.start(*f.reference,false);
        f.orderedDraws(*f.reference);
        REQUIRE(f.reference->endFrame(&f.error));
        const auto expected=f.readColor(f.reference->outputTexture());
        const auto expected_depth=f.readDepth(f.reference->outputDepthTexture());
        CHECK(f.changedAt(expected,1,7)); // RGB-only menu really draws.
        CHECK_FALSE(f.changedAt(expected,1,4)); // Zero coverage AA texel.
        CHECK(f.changedAt(expected,5,4)); // Partial coverage plus foreground opacity.
        CHECK(f.changedAt(expected,12,1)); // Destination-dependent blend.
        CHECK(f.changedAt(expected,1,1)); CHECK(f.changedAt(expected,6,1)); // Both HUD depth halves.
        CHECK(expected_depth[1*f.c.width+1] == (reverse ? .875f : .125f));
        CHECK(expected_depth[1*f.c.width+6] == (reverse ? .625f : .375f));
        f.start(*f.ui,true);
        f.orderedDraws(*f.ui);
        REQUIRE(ALMetalUIRendererTestAccess::replay(*f.ui,*f.generated,&f.error));
        REQUIRE(f.ui->hasOpenFrame()); // Production helper restores the active real pass.
        REQUIRE(f.ui->endFrame(&f.error));
        const auto real=f.readColor(f.ui->outputTexture());
        const auto generated=f.readColor(f.generated->colorTexture(0));
        CHECK(real==expected); CHECK(generated==expected); // Every stored byte, including FP16 and alpha.
        CHECK(f.readDepth(f.ui->outputDepthTexture())==expected_depth);
        CHECK(f.readDepth(f.generated->depthStencilTexture())==expected_depth);
        CHECK(f.readColor(f.world->colorTexture(0))==f.world_pixels);
        CHECK(f.readDepth(f.world->depthStencilTexture())==f.world_depth);
        for (unsigned p=0;p<f.c.width*f.c.height;++p)
        {
            if (!linear) CHECK(real[p*4+3]==255);
            else
            {
                std::uint16_t alpha;
                std::memcpy(&alpha,real.data()+p*8+6,sizeof(alpha));
                CHECK(alpha==0x3c00); // RGB-only UI/HUD must preserve world alpha 1.
            }
        }
    }
}

TEST_CASE("Incomplete generated UI replay keeps real raw and unsupported HUD draws intact",
          "[almetal][retained-background][interpolation-ui-replay]")
{
    for (bool skinned : {false,true})
    {
        INFO("unsupported skinned HUD=" << skinned);
        UIReplayFixture f(false,false);
        std::shared_ptr<ALMetalBuffer> rigged;
        std::array<float,16> palette{0,0,0,0, 1,0,0,0, 0,1,0,0, 0,0,1,0};
        if (skinned)
        {
            const float data[24]={-1,-1,0,1, 3,-1,0,1, -1,3,0,1,
                                 .5f,0,0,0, .5f,0,0,0, .5f,0,0,0};
            ALMetalBufferDescriptor descriptor; descriptor.length=sizeof(data);
            descriptor.storage=ALMetalStorageMode::shared;
            rigged=ALMetalBuffer::create(*f.device,descriptor,&f.error); REQUIRE(rigged);
            REQUIRE(rigged->write(0,data,sizeof(data),&f.error));
        }
        const auto draw=[&](ALMetalUIRenderer& renderer) {
            auto prefix=f.batch({0,6,16,2},{1,0,0,.5f});
            REQUIRE(renderer.draw(prefix,&f.error));
            if (!skinned)
            {
                auto raw=f.batch({0,0,16,3},{1,1,1,1}); raw.shader=ALMetalUIShader::textured;
                raw.texture=f.coverage.get(); // Borrowed native texture, deliberately no replay lease.
                REQUIRE(renderer.draw(raw,&f.error));
            }
            else
            {
                ALMetalHUDIndexedBatch hud;
                hud.shader=ALMetalHUDShader::debug_skinned;
                hud.vertices=rigged.get(); hud.vertex_lease=rigged;
                hud.vertex_count=3; hud.weight_offset=48;
                hud.indices=f.owned_indices.get(); hud.index_lease=f.owned_indices; hud.index_count=3;
                hud.skin_palette=palette.data(); hud.skin_palette_float_count=palette.size(); hud.skin_joint_count=1;
                hud.double_sided=true; hud.blend.enabled=false;
                hud.target_width=f.c.width; hud.target_height=f.c.height;
                hud.viewport={0,0,double(f.c.width),double(f.c.height),0,1}; hud.scissor={0,0,8,3};
                for(unsigned i=0;i<4;++i) hud.matrices.modelview_projection[i*4+i]=1;
                hud.highlight_color[0]=0; hud.highlight_color[1]=1; hud.highlight_color[2]=0;
                REQUIRE(renderer.drawHUDIndexed(hud,&f.error));
            }
            auto suffix=f.batch({8,3,8,3},{0,0,1,1}); suffix.blend.enabled=false;
            REQUIRE(renderer.draw(suffix,&f.error));
        };
        f.start(*f.reference,false); draw(*f.reference); REQUIRE(f.reference->endFrame(&f.error));
        const auto expected=f.readColor(f.reference->outputTexture());
        CHECK(f.changedAt(expected,1,7)); CHECK(f.changedAt(expected,12,4));
        CHECK(f.changedAt(expected,skinned?1:5,1)); // The rejected replay operation still renders its real feature.
        f.start(*f.ui,true); draw(*f.ui);
        CHECK_FALSE(ALMetalUIRendererTestAccess::replay(*f.ui,*f.generated,&f.error));
        CHECK_FALSE(f.error.empty()); f.error.clear();
        REQUIRE(f.ui->hasOpenFrame()); REQUIRE(f.ui->endFrame(&f.error));
        CHECK(f.readColor(f.ui->outputTexture())==expected);
        CHECK(f.readColor(f.generated->colorTexture(0))==f.world_pixels); // No accepted prefix may leak into G.
        CHECK(f.readDepth(f.generated->depthStencilTexture())==f.world_depth);
    }
}

TEST_CASE("almetal: half and double world resolutions preserve color rows and nearest HUD depth",
          "[almetal][retained-background]")
{
    Fixture f; Backing cache;
    for(bool reverse:{false,true}) for(bool doubled:{false,true})
    {
        const auto c=f.context(reverse);
        const auto source_context=f.context(reverse,doubled?64:16,doubled?32:8);
        std::shared_ptr<ALMetalRenderTarget> source=
            ALMetalRenderTarget::create(*f.device,f.descriptor(source_context),&f.error);
        REQUIRE(source); f.patternWorld(*source);
        REQUIRE(cache.publish(c,100,source,source,&f.error));
        auto retained=cache.find(c); REQUIRE(retained);
        CHECK(retained->colorTexture()->descriptor().width==c.width);
        CHECK(retained->depthTexture()->descriptor().height==c.height);
        CHECK(retained->colorTexture()->nativeHandle()!=source->colorTexture(0)->nativeHandle());
        source.reset(); // The scaler command owns the producer until completion.
        const auto w=source_context.width,h=source_context.height;
        std::vector<std::uint8_t> color(c.width*c.height*4);
        std::vector<float> depth(c.width*c.height);
        REQUIRE(retained->colorTexture()->readback(*f.device,0,0,{},color.data(),c.width*4,&f.error));
        REQUIRE(retained->depthTexture()->readback(*f.device,0,0,{},depth.data(),c.width*4,&f.error));
        const auto mirror=[](int n,int size){return n<0?-n-1:n>=size?2*size-n-1:n;};
        bool exact=true;
        for(unsigned y=0;y<c.height;++y) for(unsigned x=0;x<c.width;++x)
        {
            const float sx=(x+.5f)*w/c.width-.5f,sy=(y+.5f)*h/c.height-.5f;
            const int ix=static_cast<int>(std::floor(sx)),iy=static_cast<int>(std::floor(sy));
            const float fx=sx-ix,fy=sy-iy;
            const auto a=f.pattern(mirror(ix,w),mirror(iy,h));
            const auto b=f.pattern(mirror(ix+1,w),mirror(iy,h));
            const auto d=f.pattern(mirror(ix,w),mirror(iy+1,h));
            const auto e=f.pattern(mirror(ix+1,w),mirror(iy+1,h));
            for(unsigned k=0;k<4;++k)
            {
                const auto expected=static_cast<std::uint8_t>(std::lround(
                    (a[k]*(1-fx)+b[k]*fx)*(1-fy)+(d[k]*(1-fx)+e[k]*fx)*fy));
                exact=exact&&color[(y*c.width+x)*4+k]==expected;
            }
            const unsigned nx=static_cast<unsigned>((x+.5f)*w/c.width);
            const unsigned ny=static_cast<unsigned>((y+.5f)*h/c.height);
            const float expected_z=.125f+.25f*((nx>=w/2)+2*(ny>=h/2));
            exact=exact&&depth[y*c.width+x]==expected_z;
        }
        CHECK(exact); // All bytes and depth values, no tolerance or Y flip.
        const auto composed=f.compose(retained,{0,0,c.width,c.height},{1,0,0,1},true,true);
        unsigned visible=0,hidden=0; bool hud_exact=true;
        for(unsigned p=0;p<c.width*c.height;++p)
        {
            const bool passes=reverse?.5f>=depth[p]:.5f<=depth[p];
            passes?++visible:++hidden;
            for(unsigned k=0;k<4;++k)
                hud_exact=hud_exact&&composed[p*4+k]==(passes?std::array<std::uint8_t,4>{0,0,255,255}[k]:color[p*4+k]);
        }
        CHECK(visible>0); CHECK(hidden>0); CHECK(hud_exact);
    }
}

TEST_CASE("almetal: retained world remains immutable while fresh UI moves",
          "[almetal][retained-background]")
{
    Fixture f;
    for(bool reverse:{false,true})
    {
        const auto c=f.context(reverse);
        auto pool=ALMetalRenderTargetPool::create(*f.device,4*1024*1024); REQUIRE(pool);
        std::shared_ptr<ALMetalRenderTarget> world=pool->acquire(f.descriptor(c),&f.error); REQUIRE(world);
        f.clearWorld(*world,reverse);
        const void* original=world->colorTexture(0)->nativeHandle();
        std::weak_ptr<ALMetalRenderTarget> weak=world;
        Backing cache; REQUIRE(cache.publish(c,42,world,world,&f.error));
        auto retained=cache.find(c); REQUIRE(retained);
        CHECK(retained->colorTexture()->nativeHandle()==original);
        world.reset(); CHECK_FALSE(weak.expired()); CHECK(pool->cachedTargetCount()==0);
        // A retained pool lease cannot be recycled for an unrelated frame.
        auto other=pool->acquire(f.descriptor(c),&f.error); REQUIRE(other);
        CHECK(other->colorTexture(0)->nativeHandle()!=original);
        const ALMetalScissorRect a{0,0,8,16},b{24,0,8,16},d{12,0,8,16};
        f.check(c,f.compose(retained,a,{1,0,0,1}),a,{0,0,255,255});
        // No new world publication: the previous UI MUST disappear.
        f.check(c,f.compose(cache.find(c),b,{0,1,0,1}),b,{0,255,0,255});
        f.check(c,f.compose(cache.find(c),d,{1,1,0,1}),d,{0,255,255,255});
        auto mismatch=c; ++mismatch.surface_generation; CHECK_FALSE(cache.find(mismatch));
        mismatch=c; ++mismatch.width; CHECK_FALSE(cache.find(mismatch));
        mismatch=c; mismatch.reverse_z=!reverse; CHECK_FALSE(cache.find(mismatch));
        CHECK_FALSE(cache.publish(c,99,{}, {},&f.error));
        CHECK(cache.find(c)==retained);
        cache.clear(); CHECK_FALSE(weak.expired());
        retained.reset(); CHECK(weak.expired());
        CHECK(pool->cachedTargetCount()==1);
        const auto reuses=pool->stats().reuses;
        auto recycled=pool->acquire(f.descriptor(c),&f.error); REQUIRE(recycled);
        CHECK(recycled->colorTexture(0)->nativeHandle()==original);
        CHECK(pool->stats().reuses==reuses+1);
    }
}

TEST_CASE("almetal: retained aliases outlive borrowed wrappers and resize uses fresh clear depth",
          "[almetal][retained-background]")
{
    Fixture f; const auto c=f.context();
    auto external=ALMetalRenderTarget::create(*f.device,f.descriptor(c),&f.error); REQUIRE(external);
    f.clearWorld(*external,false);
    auto d=f.descriptor(c); d.colors[0].texture=external->colorTexture(0);
    d.depth_stencil_texture=external->depthStencilTexture();
    std::shared_ptr<ALMetalRenderTarget> borrowed=ALMetalRenderTarget::create(*f.device,d,&f.error); REQUIRE(borrowed);
    Backing cache; REQUIRE(cache.publish(c,7,borrowed,borrowed,&f.error));
    auto lease=cache.find(c); REQUIRE(lease);
    borrowed.reset(); external.reset(); // Raw borrowed pointers are now dead.
    const ALMetalScissorRect block{0,0,8,16};
    f.check(c,f.compose(lease,block,{1,0,0,1}),block,{0,0,255,255});
    for(bool reverse:{false,true})
    {
        const auto resized=f.context(reverse,40,20,2);
        CHECK_FALSE(cache.find(resized));
        auto cleared=Backing::makeCleared(resized,&f.error); INFO(f.error); REQUIRE(cleared);
        CHECK(cleared->source_frame==std::numeric_limits<std::uint64_t>::max());
        CHECK(cache.find(c)==lease); // Cleared backing does not replace world publication.
        const ALMetalScissorRect right{32,0,8,20},left{0,0,8,20};
        f.check(resized,f.compose(cleared,right,{0,1,0,1}),right,{0,255,0,255},{0,0,0,255});
        f.check(resized,f.compose(cleared,left,{1,0,0,1},true),left,{0,0,255,255},{0,0,0,255});
        std::vector<float> depth(resized.width*resized.height);
        REQUIRE(cleared->depthTexture()->readback(*f.device,0,0,{},depth.data(),resized.width*4,&f.error));
        for(float z:depth) CHECK(z==(reverse?0.f:1.f));
    }
}

TEST_CASE("almetal: retained linear display color preserves highlights and rejects stale output epochs",
          "[almetal][retained-background][edr]")
{
    Fixture f;
    auto c=f.context(false,8,4);
    c.color_format=ALMetalPixelFormat::rgba16_float;
    c.linear_display=true;
    c.output_epoch=7;
    auto small=c; small.width=4; small.height=2;
    auto world=std::shared_ptr<ALMetalRenderTarget>(
        ALMetalRenderTarget::create(*f.device,f.descriptor(small),&f.error));
    REQUIRE(world);
    ALMetalRenderPassConfig pc;
    pc.colors[0].clear={4.0,2.0,1.0,1.0};
    pc.depth_store=ALMetalStoreAction::store;
    pc.stencil_store=ALMetalStoreAction::store;
    pc.clear_depth=.375;
    auto pass=world->makeRenderPass(pc,&f.error); REQUIRE(pass);
    auto command=f.device->makeCommandBuffer("EDR retained highlight producer",&f.error);
    REQUIRE(command);
    auto encoder=ALMetalRenderEncoder::begin(*command,*pass,"EDR world clear",&f.error);
    REQUIRE(encoder); REQUIRE(encoder->end(&f.error)); REQUIRE(command->commit(&f.error));

    Backing cache;
    REQUIRE(cache.publish(c,81,world,world,&f.error));
    auto retained=cache.find(c); INFO(f.error); REQUIRE(retained);
    CHECK(retained->colorTexture()->descriptor().format==ALMetalPixelFormat::rgba16_float);
    std::vector<std::uint16_t> color(c.width*c.height*4);
    REQUIRE(retained->colorTexture()->readback(*f.device,0,0,{},color.data(),c.width*8,&f.error));
    const auto widen=[](std::uint16_t bits) {
        __fp16 value; std::memcpy(&value,&bits,sizeof(value)); return float(value);
    };
    for(unsigned i=0;i<c.width*c.height;++i)
    {
        CHECK(widen(color[i*4])==4.f);
        CHECK(widen(color[i*4+1])==2.f);
        CHECK(widen(color[i*4+2])==1.f);
        CHECK(widen(color[i*4+3])==1.f);
    }
    auto mismatch=c; ++mismatch.output_epoch; CHECK_FALSE(cache.find(mismatch));
    mismatch=c; mismatch.linear_display=false; CHECK_FALSE(cache.find(mismatch));
    CHECK_FALSE(Backing::makeCleared(mismatch,&f.error));
    mismatch=c; mismatch.color_format=ALMetalPixelFormat::bgra8_unorm;
    CHECK_FALSE(cache.find(mismatch));
    CHECK_FALSE(Backing::makeCleared(mismatch,&f.error));
    CHECK(cache.find(c)==retained);
    auto clear=Backing::makeCleared(c,&f.error); REQUIRE(clear);
    CHECK(clear->colorTexture()->descriptor().format==ALMetalPixelFormat::rgba16_float);
    REQUIRE(clear->colorTexture()->readback(*f.device,0,0,{},color.data(),c.width*8,&f.error));
    for(unsigned i=0;i<c.width*c.height;++i)
    {
        CHECK(widen(color[i*4])==0.f);
        CHECK(widen(color[i*4+1])==0.f);
        CHECK(widen(color[i*4+2])==0.f);
        CHECK(widen(color[i*4+3])==1.f);
    }
}

TEST_CASE("almetal: linear display UI keeps reference white and blends over extended world color",
          "[almetal][retained-background][edr]")
{
    Fixture f;
    CHECK_FALSE(ALMetalUIRenderer::createForTexture(*f.device,*f.scheduler,
        ALMetalPixelFormat::rgba16_float,&f.error));
    CHECK_FALSE(ALMetalUIRenderer::createForTexture(*f.device,*f.scheduler,
        ALMetalPixelFormat::bgra8_unorm,&f.error,false,true));
    auto ui=ALMetalUIRenderer::createForTexture(*f.device,*f.scheduler,
        ALMetalPixelFormat::rgba16_float,&f.error,false,true);
    INFO(f.error); REQUIRE(ui);
    auto c=f.context(false,8,4);
    c.color_format=ALMetalPixelFormat::rgba16_float;
    c.linear_display=true;
    c.output_epoch=3;
    auto world=std::shared_ptr<ALMetalRenderTarget>(
        ALMetalRenderTarget::create(*f.device,f.descriptor(c),&f.error));
    REQUIRE(world);
    ALMetalRenderPassConfig pc;
    pc.colors[0].clear={4.0,2.0,1.0,1.0};
    pc.depth_store=ALMetalStoreAction::store;
    pc.stencil_store=ALMetalStoreAction::store;
    pc.clear_depth=.375;
    auto pass=world->makeRenderPass(pc,&f.error); REQUIRE(pass);
    auto command=f.device->makeCommandBuffer("EDR UI world producer",&f.error); REQUIRE(command);
    auto encoder=ALMetalRenderEncoder::begin(*command,*pass,"EDR UI clear",&f.error);
    REQUIRE(encoder); REQUIRE(encoder->end(&f.error)); REQUIRE(command->commit(&f.error));
    Backing backing; REQUIRE(backing.publish(c,90,world,world,&f.error));
    auto record=backing.find(c); REQUIRE(record);
    const auto draw=[&](unsigned x,const std::array<float,4>& rgba,bool blend) {
        ALMetalUIBatch batch; batch.vertices=f.vertices.get(); batch.vertex_count=3;
        batch.shader=ALMetalUIShader::uniform_color;
        batch.blend.enabled=blend;
        batch.target_width=c.width; batch.target_height=c.height;
        batch.viewport={0,0,double(c.width),double(c.height),0,1};
        batch.scissor={x,0,2,c.height};
        std::copy(rgba.begin(),rgba.end(),batch.solid_color);
        for(unsigned i=0;i<4;++i)
            batch.matrices.modelview_projection[i*4+i]=1;
        REQUIRE(ui->draw(batch,&f.error));
    };
    const auto check=[&] {
        std::vector<std::uint16_t> pixels(c.width*c.height*4);
        REQUIRE(ui->outputTexture()->readback(*f.device,0,0,{},pixels.data(),c.width*8,&f.error));
        for(unsigned y=0;y<c.height;++y) for(unsigned x=0;x<c.width;++x)
        {
            const std::array<float,4> expected=x<2 ? std::array<float,4>{1,1,1,1}
                : x<4 ? std::array<float,4>{.21404114f,.21404114f,.21404114f,1}
                : x<6 ? std::array<float,4>{2.5f,1.5f,1,.75f}
                : std::array<float,4>{4,2,1,1};
            for(unsigned k=0;k<4;++k)
            {
                __fp16 value;
                std::memcpy(&value,&pixels[(y*c.width+x)*4+k],sizeof(value));
                // One FP16 render-store quantum; distinct from any SDR oracle.
                CHECK(std::abs(float(value)-expected[k])<=.001f);
            }
        }
        std::vector<float> old_depth(c.width*c.height), new_depth(c.width*c.height);
        REQUIRE(record->depthTexture()->readback(*f.device,0,0,{},old_depth.data(),c.width*4,&f.error));
        REQUIRE(ui->outputDepthTexture()->readback(*f.device,0,0,{},new_depth.data(),c.width*4,&f.error));
        CHECK(old_depth==new_depth);
    };
    const auto compose=[&] {
        REQUIRE(ui->setFrameBackground(record->colorTexture(),&f.error));
        REQUIRE(ui->setFrameDepth(record->depthTexture(),&f.error));
        draw(0,{1,1,1,1},false);
        draw(2,{.5,.5,.5,1},false);
        draw(4,{1,1,1,.5},true);
        REQUIRE(ui->endFrame(&f.error));
        check();
    };
    compose();
    const auto generation=ui->shaderGeneration();
    REQUIRE(ui->reloadShaders(&f.error));
    CHECK(ui->shaderGeneration()==generation+1);
    compose();
}

TEST_CASE("almetal: HUD emboss neutral multiplier preserves SDR and extended display color",
          "[almetal][retained-background][edr][emboss]")
{
    for(bool linear_display:{false,true})
    {
        INFO("linear display: " << linear_display);
        Fixture f;
        auto c=f.context(false,8,4);
        if(linear_display)
        {
            c.color_format=ALMetalPixelFormat::rgba16_float;
            c.linear_display=true;
            c.output_epoch=17;
        }
        auto ui=ALMetalUIRenderer::createForTexture(*f.device,*f.scheduler,
            c.color_format,&f.error,false,linear_display);
        INFO(f.error); REQUIRE(ui);
        auto world=std::shared_ptr<ALMetalRenderTarget>(
            ALMetalRenderTarget::create(*f.device,f.descriptor(c),&f.error));
        REQUIRE(world);
        ALMetalTextureDescriptor td;
        td.width=2; td.height=1;
        td.format=ALMetalPixelFormat::rgba8_unorm;
        td.storage=ALMetalStorageMode::private_gpu;
        td.usage=ALMetalTextureUsage::shader_read;
        td.label="HUD emboss alpha coefficients";
        auto bump=ALMetalTexture::create(*f.device,td,&f.error); REQUIRE(bump);
        const std::array<std::uint8_t,8> texels{0,0,0,255,0,0,0,0};
        auto command=f.device->makeCommandBuffer("HUD emboss background and coefficients",&f.error);
        REQUIRE(command);
        REQUIRE(bump->upload(*command,0,0,{},texels.data(),8,&f.error));
        ALMetalRenderPassConfig pc;
        pc.colors[0].clear=linear_display ? ALMetalClearColor{4,2,1,1}
            : ALMetalClearColor{.125,.25,.5,1};
        pc.depth_store=ALMetalStoreAction::store;
        pc.stencil_store=ALMetalStoreAction::store;
        pc.clear_depth=.375;
        auto pass=world->makeRenderPass(pc,&f.error); REQUIRE(pass);
        auto encoder=ALMetalRenderEncoder::begin(*command,*pass,"Emboss background",&f.error);
        REQUIRE(encoder); REQUIRE(encoder->end(&f.error)); REQUIRE(command->commit(&f.error));
        Backing backing; REQUIRE(backing.publish(c,101,world,world,&f.error));
        auto record=backing.find(c); REQUIRE(record);
        const std::size_t pixel_bytes=linear_display?8:4;
        std::vector<std::uint8_t> before(c.width*c.height*pixel_bytes);
        REQUIRE(record->colorTexture()->readback(*f.device,0,0,{},before.data(),
            c.width*pixel_bytes,&f.error));

        // Two constant coordinate streams let the control exercise the same
        // actual shader/pipeline with a non-neutral multiplier.
        const float data[24]={
            -1,-1,0,1, 3,-1,0,1, -1,3,0,1,
            .25f,.5f, .25f,.5f, .25f,.5f,
            .75f,.5f, .75f,.5f, .75f,.5f};
        ALMetalBufferDescriptor bd;
        bd.length=sizeof(data); bd.storage=ALMetalStorageMode::shared;
        bd.label="HUD emboss independent UV streams";
        auto vertices=ALMetalBuffer::create(*f.device,bd,&f.error); REQUIRE(vertices);
        REQUIRE(vertices->write(0,data,sizeof(data),&f.error));
        const auto compose=[&](bool neutral) {
            REQUIRE(ui->setFrameBackground(record->colorTexture(),&f.error));
            REQUIRE(ui->setFrameDepth(record->depthTexture(),&f.error));
            ALMetalHUDIndexedBatch batch;
            batch.vertices=vertices.get(); batch.vertex_count=3;
            batch.texcoord_offset=48; batch.texcoord1_offset=neutral?48:72;
            batch.indices=f.indices.get(); batch.index_count=3;
            batch.shader=ALMetalHUDShader::emboss;
            batch.textures[0]=bump.get(); batch.texture_count=1;
            batch.double_sided=true;
            batch.target_width=c.width; batch.target_height=c.height;
            batch.viewport={0,0,double(c.width),double(c.height),0,1};
            batch.scissor={0,0,c.width,c.height};
            // Actual BT_MULT_X2 factors and their alpha counterparts.
            batch.blend.source_rgb=ALMetalBlendFactor::destination_color;
            batch.blend.destination_rgb=ALMetalBlendFactor::source_color;
            batch.blend.source_alpha=ALMetalBlendFactor::destination_alpha;
            batch.blend.destination_alpha=ALMetalBlendFactor::source_alpha;
            batch.sampler.min_filter=batch.sampler.mag_filter=ALMetalSamplerFilter::nearest;
            for(unsigned i=0;i<4;++i)
            {
                batch.matrices.modelview_projection[i*4+i]=1;
                batch.matrices.texture0[i*4+i]=1;
            }
            REQUIRE(ui->drawHUDIndexed(batch,&f.error));
            REQUIRE(ui->endFrame(&f.error));
            std::vector<std::uint8_t> pixels(before.size());
            REQUIRE(ui->outputTexture()->readback(*f.device,0,0,{},pixels.data(),
                c.width*pixel_bytes,&f.error));
            return pixels;
        };
        const auto neutral=compose(true);
        // Equal bump samples emit0.5: 0.5*D + D*0.5 must preserve every stored
        // component, including values above SDRwhite in the float target.
        CHECK(neutral==before);
        const auto changed=compose(false);
        CHECK_FALSE(std::equal(changed.begin(),changed.begin()+(linear_display?6:3),before.begin()));
        CHECK(ui->stats().batches==2);
    }
}

TEST_CASE("almetal: encoded premultiplied UI storage keeps texture association separate from foreground opacity",
          "[almetal][retained-background][edr][premultiplied-ui]")
{
    for(bool linear_display:{false,true})
    {
        INFO("linear display: " << linear_display);
        Fixture f;
        auto c=f.context(false,8,4);
        if(linear_display)
        {
            c.color_format=ALMetalPixelFormat::rgba16_float;
            c.linear_display=true;
            c.output_epoch=21;
        }
        auto ui=ALMetalUIRenderer::createForTexture(*f.device,*f.scheduler,
            c.color_format,&f.error,false,linear_display);
        INFO(f.error); REQUIRE(ui);
        auto world=std::shared_ptr<ALMetalRenderTarget>(
            ALMetalRenderTarget::create(*f.device,f.descriptor(c),&f.error));
        REQUIRE(world);
        ALMetalTextureDescriptor td;
        td.width=td.height=1;
        td.format=ALMetalPixelFormat::rgba8_unorm;
        td.storage=ALMetalStorageMode::private_gpu;
        td.usage=ALMetalTextureUsage::shader_read;
        td.label="Known encoded premultiplied color-glyph sample";
        auto texture=ALMetalTexture::create(*f.device,td,&f.error); REQUIRE(texture);
        const std::array<std::uint8_t,4> sample{64,32,0,128};
        auto command=f.device->makeCommandBuffer("Premultiplied UI input and world",&f.error);
        REQUIRE(command);
        REQUIRE(texture->upload(*command,0,0,{},sample.data(),4,&f.error));
        ALMetalRenderPassConfig pc;
        pc.colors[0].clear=linear_display ? ALMetalClearColor{4,2,1,1}
            : ALMetalClearColor{.125,.25,.5,1};
        pc.depth_store=ALMetalStoreAction::store;
        pc.stencil_store=ALMetalStoreAction::store;
        pc.clear_depth=.375;
        auto pass=world->makeRenderPass(pc,&f.error); REQUIRE(pass);
        auto encoder=ALMetalRenderEncoder::begin(*command,*pass,"Premultiplied UI world",&f.error);
        REQUIRE(encoder); REQUIRE(encoder->end(&f.error)); REQUIRE(command->commit(&f.error));
        Backing backing; REQUIRE(backing.publish(c,111,world,world,&f.error));
        auto record=backing.find(c); REQUIRE(record);
        const std::size_t pixel_bytes=linear_display?8:4;
        const auto read=[&](const ALMetalTexture& input) {
            std::vector<std::uint8_t> bytes(c.width*c.height*pixel_bytes);
            REQUIRE(input.readback(*f.device,0,0,{},bytes.data(),c.width*pixel_bytes,&f.error));
            return bytes;
        };
        const auto value=[&](const std::vector<std::uint8_t>& bytes,unsigned pixel,unsigned channel) {
            if(!linear_display)
                return float(bytes[pixel*4+(channel<3?2-channel:3)])/255.f;
            __fp16 half;
            std::memcpy(&half,bytes.data()+pixel*8+channel*2,sizeof(half));
            return float(half);
        };
        const auto before=read(*record->colorTexture());
        std::array<std::unique_ptr<ALMetalBuffer>,2> vertices;
        for(unsigned opacity=0;opacity<2;++opacity)
        {
            std::array<std::uint8_t,84> bytes{};
            const float positions[3][4]={{-1,-1,0,1},{3,-1,0,1},{-1,3,0,1}};
            std::memcpy(bytes.data(),positions,sizeof(positions));
            std::memset(bytes.data()+72,255,12);
            for(unsigned vertex=0;vertex<3;++vertex)
                bytes[72+vertex*4+3]=opacity?128:255;
            ALMetalBufferDescriptor bd;
            bd.length=bytes.size(); bd.storage=ALMetalStorageMode::shared;
            bd.label="Color-glyph foreground opacity independent of atlas alpha";
            vertices[opacity]=ALMetalBuffer::create(*f.device,bd,&f.error);
            REQUIRE(vertices[opacity]);
            REQUIRE(vertices[opacity]->write(0,bytes.data(),bytes.size(),&f.error));
        }
        const auto decode=[](float encoded) {
            return encoded<=.04045f?encoded/12.92f:std::pow((encoded+.055f)/1.055f,2.4f);
        };
        const auto compose=[&] {
            REQUIRE(ui->setFrameBackground(record->colorTexture(),&f.error));
            REQUIRE(ui->setFrameDepth(record->depthTexture(),&f.error));
            for(unsigned cell=0;cell<4;++cell)
            {
                ALMetalUIBatch batch;
                batch.vertices=vertices[cell%2].get(); batch.vertex_count=3;
                batch.texcoord_offset=48; batch.color_offset=72;
                batch.texture=texture.get(); batch.shader=ALMetalUIShader::textured;
                batch.texture_premultiplied_color=cell<2;
                batch.target_width=c.width; batch.target_height=c.height;
                batch.viewport={0,0,double(c.width),double(c.height),0,1};
                batch.scissor={cell*2,0,2,c.height};
                for(unsigned i=0;i<4;++i)
                    batch.matrices.modelview_projection[i*4+i]=1;
                REQUIRE(ui->draw(batch,&f.error));
            }
            REQUIRE(ui->endFrame(&f.error));
            const auto pixels=read(*ui->outputTexture());
            unsigned associated_differences=0, straight_differences=0;
            float first_expected=0, first_actual=0;
            unsigned first_x=0, first_channel=0;
            for(unsigned y=0;y<c.height;++y) for(unsigned x=0;x<c.width;++x)
            {
                const unsigned cell=x/2;
                const bool associated=cell<2;
                const float vertex_alpha=cell%2?128.f/255.f:1.f;
                const float texture_alpha=float(sample[3])/255.f;
                const float coverage=texture_alpha*vertex_alpha;
                for(unsigned channel=0;channel<4;++channel)
                {
                    float source=coverage;
                    if(channel<3)
                    {
                        source=float(sample[channel])/255.f;
                        if(linear_display)
                            source=associated?decode(source/texture_alpha)*texture_alpha:decode(source);
                    }
                    // Retain the application's existing source-alpha equation,
                    // including its inherited extra weighting of atlas coverage.
                    const float expected=source*coverage+
                        value(before,y*c.width+x,channel)*(1.f-coverage);
                    const float actual=value(pixels,y*c.width+x,channel);
                    const float tolerance=linear_display?.002f:1.f/255.f;
                    if(std::abs(actual-expected)>tolerance)
                    {
                        if(associated_differences+straight_differences==0)
                        {
                            first_expected=expected; first_actual=actual;
                            first_x=x; first_channel=channel;
                        }
                        if(associated)++associated_differences; else ++straight_differences;
                    }
                }
                if(!linear_display && x<4)
                {
                    // Source association adds no SDR shader variant or pixel
                    // change, even at partial foreground opacity.
                    const auto first=pixels.begin()+(y*c.width+x)*pixel_bytes;
                    const auto control=pixels.begin()+(y*c.width+x+4)*pixel_bytes;
                    CHECK(std::equal(first,first+pixel_bytes,control));
                }
                else if(linear_display && x<4)
                {
                    // Storage association never changes source coverage.
                    const auto alpha=pixels.begin()+(y*c.width+x)*pixel_bytes+6;
                    const auto control=pixels.begin()+(y*c.width+x+4)*pixel_bytes+6;
                    CHECK(std::equal(alpha,alpha+2,control));
                }
            }
            INFO("first x/channel " << first_x << "/" << first_channel
                << ", expected " << first_expected << ", actual " << first_actual);
            CHECK(associated_differences==0);
            CHECK(straight_differences==0);
            CHECK(ui->stats().pipeline_states==(linear_display?2:1));
        };
        compose();
        REQUIRE(ui->reloadShaders(&f.error));
        compose();
        CHECK(ui->stats().batches==8);
    }
}
