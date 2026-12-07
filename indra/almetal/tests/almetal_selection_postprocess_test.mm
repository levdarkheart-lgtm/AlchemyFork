/**
 * @file almetal_selection_postprocess_test.mm
 * @brief Native SDR/EDR selection color, metadata and retained-depth contracts.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "../almetaldevice.h"
#include "../almetalframe.h"
#include "../almetalpipeline.h"
#include "../almetalresource.h"
#include "../almetaluirenderer.h"

#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace
{
constexpr std::uint32_t width=48, height=32;
constexpr std::array<float,16> projection{
    1,0,0,0, 0,1,0,0, 0,0,0,-1, 0,0,1,0};
constexpr std::array<float,16> inverse_projection{
    1,0,0,0, 0,1,0,0, 0,0,0,1, 0,0,-1,0};

float decode(float value)
{
    return value<=.04045f?value/12.92f:std::pow((value+.055f)/1.055f,2.4f);
}
std::uint16_t halfBits(float value)
{
    const __fp16 half=value;
    std::uint16_t bits; std::memcpy(&bits,&half,sizeof(bits)); return bits;
}
float halfValue(const std::uint8_t* bytes)
{
    __fp16 half; std::memcpy(&half,bytes,sizeof(half)); return float(half);
}

struct Fixture
{
    std::string error;
    std::unique_ptr<ALMetalDevice> device;
    std::unique_ptr<ALMetalFrameScheduler> scheduler;
    std::unique_ptr<ALMetalBuffer> vertices,indices;
    std::shared_ptr<ALMetalRenderTarget> world;
    std::vector<std::uint8_t> original;
    std::array<std::uint8_t,256*2*4> palette{};
    std::size_t pixel_bytes=0;
    bool linear=false;

    explicit Fixture(bool linear_display):linear(linear_display)
    {
        device=ALMetalDevice::create(&error); INFO(error); REQUIRE(device);
        scheduler=ALMetalFrameScheduler::create(*device,3,&error); REQUIRE(scheduler);
        const float data[18]={
            -1.f,-.8f,-2.f,1.f, 1.f,-.8f,-2.f,1.f, 0.f,.8f,-2.f,1.f,
            .5f,.5f, .5f,.5f, .5f,.5f};
        ALMetalBufferDescriptor bd;
        bd.storage=ALMetalStorageMode::shared; bd.length=sizeof(data);
        bd.label="EDR selection triangle and UVs";
        vertices=ALMetalBuffer::create(*device,bd,&error); REQUIRE(vertices);
        REQUIRE(vertices->write(0,data,sizeof(data),&error));
        const std::array<std::uint16_t,3> values{0,1,2};
        bd.length=sizeof(values); bd.label="EDR selection triangle indices";
        indices=ALMetalBuffer::create(*device,bd,&error); REQUIRE(indices);
        REQUIRE(indices->write(0,values.data(),sizeof(values),&error));

        ALMetalRenderTargetDescriptor target;
        target.width=width; target.height=height;
        target.colors[0].format=linear?ALMetalPixelFormat::rgba16_float:ALMetalPixelFormat::bgra8_unorm;
        target.depth_stencil_format=ALMetalPixelFormat::depth32_float_stencil8;
        target.depth_stencil_shader_read=true;
        target.label="Selection retained world and readable reverse depth";
        world=ALMetalRenderTarget::create(*device,target,&error); REQUIRE(world);
        pixel_bytes=linear?8:4;
        original.resize(width*height*pixel_bytes);
        for(unsigned y=0;y<height;++y) for(unsigned x=0;x<width;++x)
        {
            auto* pixel=original.data()+(y*width+x)*pixel_bytes;
            if(linear)
            {
                // The selected triangle and its contrast neighborhood see
                // linear .3 gray. A distant bright strip witnesses >1 survival.
                const std::array<float,4> color=x>=44
                    ?std::array<float,4>{4,2,1,1}:std::array<float,4>{.3f,.3f,.3f,1};
                for(unsigned channel=0;channel<4;++channel)
                {
                    const auto bits=halfBits(color[channel]);
                    std::memcpy(pixel+channel*2,&bits,sizeof(bits));
                }
            }
            else
            {
                // 149/255 is the SDR-encoded counterpart of linear .3.
                std::fill(pixel,pixel+3,x>=44?255:149); pixel[3]=255;
            }
        }
        auto command=device->makeCommandBuffer("Selection world initialization",&error);
        REQUIRE(command);
        ALMetalRenderPassConfig pc;
        pc.depth_store=pc.stencil_store=ALMetalStoreAction::store;
        pc.clear_depth=.25; pc.clear_stencil=37;
        auto pass=world->makeRenderPass(pc,&error); REQUIRE(pass);
        auto encoder=ALMetalRenderEncoder::begin(*command,*pass,"Selection retained depth",&error);
        REQUIRE(encoder); REQUIRE(encoder->end(&error));
        REQUIRE(const_cast<ALMetalTexture*>(world->colorTexture(0))->upload(
            *command,0,0,{},original.data(),width*pixel_bytes,&error));
        REQUIRE(command->commitAndWait(&error));
        for(unsigned row=0;row<2;++row)
        {
            const auto offset=(row*256+1)*4;
            palette[offset]=palette[offset+1]=palette[offset+2]=128;
            palette[offset+3]=255;
        }
    }

    void run(bool wire,bool contrast)
    {
        INFO("linear/wire/contrast " << linear << "/" << wire << "/" << contrast);
        auto ui=ALMetalUIRenderer::createForTexture(*device,*scheduler,
            world->colorTexture(0)->descriptor().format,&error,false,linear);
        INFO(error); REQUIRE(ui);
        REQUIRE(ui->setFrameBackground(world->colorTexture(0),&error));
        REQUIRE(ui->setFrameDepth(world->depthStencilTexture(),&error));
        ALMetalSelectionIDBatch batch;
        batch.vertices=vertices.get(); batch.vertex_count=3; batch.texcoord_offset=48;
        batch.indices=indices.get(); batch.index_count=3;
        batch.id=1; batch.priority=1; batch.double_sided=true;
        std::copy(projection.begin(),projection.end(),batch.modelview_projection);
        ALMetalSelectionIDScene ids;
        ids.batches=&batch; ids.batch_count=1; ids.width=width; ids.height=height;
        ids.reverse_z=true; ids.use_scene_depth=true;
        std::copy(inverse_projection.begin(),inverse_projection.end(),ids.inverse_projection);
        REQUIRE(ui->drawSelectionIDs(ids,&error));
        ALMetalSelectionContourScene contour;
        contour.palette_rgba8=palette.data(); contour.palette_bytes=palette.size();
        contour.palette_width=256; contour.palette_height=2;
        contour.width=width; contour.height=height; contour.reverse_z=true;
        contour.contour_enabled=!wire;
        contour.outline_width=contour.inner_width=2;
        contour.rim_width=0; contour.contrast_shift=contrast;
        if(wire)
        {
            contour.wire_batches=&batch; contour.wire_batch_count=1;
            contour.wire_width=4;
        }
        std::copy(inverse_projection.begin(),inverse_projection.end(),contour.inverse_projection);
        REQUIRE(ui->drawSelectionContour(contour,&error));
        REQUIRE(ui->endFrame(&error));

        std::vector<std::uint8_t> pixels(original.size());
        REQUIRE(ui->outputTexture()->readback(*device,0,0,{},pixels.data(),width*pixel_bytes,&error));
        std::vector<std::uint8_t> id_pixels(width*height*4);
        REQUIRE(ui->selectionIDTexture()->readback(*device,0,0,{},id_pixels.data(),width*4,&error));
        std::vector<float> old_depth(width*height),new_depth(width*height);
        REQUIRE(world->depthStencilTexture()->readback(*device,0,0,{},old_depth.data(),width*4,&error));
        REQUIRE(ui->outputDepthTexture()->readback(*device,0,0,{},new_depth.data(),width*4,&error));
        CHECK(new_depth==old_depth);
        CHECK(std::all_of(new_depth.begin(),new_depth.end(),[](float z){return z==.25f;}));

        unsigned selected=0,changed=0,opaque_color=0,untouched=0;
        const float expected=contrast?0.f:(linear?decode(128.f/255.f):128.f/255.f);
        for(unsigned y=0;y<height;++y) for(unsigned x=0;x<width;++x)
        {
            const auto index=y*width+x;
            const auto* pixel=pixels.data()+index*pixel_bytes;
            const auto* before=original.data()+index*pixel_bytes;
            if(id_pixels[index*4]||id_pixels[index*4+1])++selected;
            const bool same=std::equal(pixel,pixel+pixel_bytes,before);
            if(same)++untouched; else ++changed;
            if(x>=44)
            {
                CHECK(same);
                if(linear)CHECK(halfValue(pixel)==4.f);
            }
            const float alpha=linear?halfValue(pixel+6):float(pixel[3])/255.f;
            CHECK(alpha==1.f);
            bool core=true;
            for(unsigned channel=0;channel<3;++channel)
            {
                const float value=linear?halfValue(pixel+channel*2):float(pixel[channel])/255.f;
                CHECK(std::isfinite(value));
                const float tolerance=linear?.001f:1.f/255.f;
                core=core&&std::abs(value-expected)<=tolerance;
                // Without contrast, source-over of the calibrated midtone
                // cannot be darker than that authored color. This also rejects
                // an accidental second decode hidden among anti-aliased pixels.
                if(!contrast)CHECK(value>=expected-tolerance);
            }
            if(core)++opaque_color;
        }
        CHECK(selected>0);
        CHECK(changed>0);
        CHECK(untouched>0);
        CHECK(opaque_color>0);
        CHECK(ui->stats().frames==1);
        CHECK(ui->stats().batches>=2);
        // Contrast shifts the calibrated 128-gray line against brighter .3
        // linear /149-SDR gray to black. Writing raw linear .3 into the SDR
        // backdrop metadata would instead select a lighter line, and fail the
        // opaque_color witness. No private diagnostic getter is needed.
    }
};
}

TEST_CASE("almetal: SDR and EDR wire and contour retain color and contrast metadata",
          "[almetal][selection-postprocess][edr]")
{
    @autoreleasepool
    {
        for(bool linear:{false,true})
        {
            Fixture fixture(linear);
            for(bool wire:{false,true}) for(bool contrast:{false,true})
                fixture.run(wire,contrast);
        }
    }
}
