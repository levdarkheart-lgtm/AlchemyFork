/**
 * @file almetal_tile_sampling_test.mm
 * @brief Raw-HDR rough-SSR characterization, independent of reconstruction/effects.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 *
 * Authored camera/bright-history primitives adapt the paired-publication fixture
 * in almetal_ssr_temporal_coordinates_test.mm. This is not an owner-scene replay.
 * A real constant-material PBR draw excludes normal/ORM texture detail as the
 * source of measured variation. The high-budget arm uses the same stochastic
 * SSR shader, not a physically exact or independent reflection oracle.
 */
#include "almetal_world_inputs_fixture.h"
#include "../almetaltemporalworldhistory.h"
#include "../almetalstagetiming.h"
#include "../almetalprobecandidates.h"
#include <catch2/generators/catch_generators.hpp>
#include <simd/simd.h>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>

namespace
{
constexpr unsigned TW = 96, TH = 64, TP = 18;
using TilePixel = std::array<float,4>;
using TileHalf = std::array<__fp16,4>;
using TileImage = std::vector<TilePixel>;
using TileBits = std::vector<std::array<std::uint16_t,4>>;

std::array<float,16> tileInverse(const std::array<float,16>& value)
{
    simd_float4x4 matrix; std::memcpy(&matrix,value.data(),sizeof(matrix));
    const auto inverse=simd_inverse(matrix);
    std::array<float,16> result; std::memcpy(result.data(),&inverse,sizeof(inverse));
    return result;
}

struct TileSsrFixture : Fixture
{
    std::array<float,16> projection{}, inverse{};
    ALMetalWorldReflectionProbes probes;
    ALMetalWorldScreenSpaceReflectionHistory history;
    const ALMetalTexture* light_map=nullptr;
    unsigned data_world=0;
    bool reverse_z=true;

    const ALMetalTexture* image(ALMetalTextureDescriptor d,const void* bytes,unsigned row)
    {
        d.usage=ALMetalTextureUsage::shader_read;
        std::shared_ptr<ALMetalTexture> value=ALMetalTexture::create(*device,d,&error);
        INFO(error); REQUIRE(value);
        auto command=device->makeCommandBuffer("Tile characterization authored texture",&error); REQUIRE(command);
        const unsigned faces=d.type==ALMetalTextureType::texture_cube_array ? 6u:1u;
        for(unsigned face=0;face<faces;++face)
            REQUIRE(value->upload(*command,0,face,{},bytes,row,&error));
        REQUIRE(command->commitAndWait(&error)); resources->textures.push_back(value);
        return value.get();
    }

    explicit TileSsrFixture(bool infinite_history = false, bool reverse_depth = true)
        : reverse_z(reverse_depth)
    {
        const float near=.1f,far=10.f,cot=1.f/std::tan(.5f);
        projection[0]=projection[5]=cot; projection[10]=near/(far-near);
        projection[11]=-1.f; projection[14]=far*near/(far-near);
        if (!reverse_z)
        {
            projection[10]=-(far+near)/(far-near);
            projection[14]=-2.f*far*near/(far-near);
        }
        if (infinite_history)
        {
            projection[10] = 0.f;
            projection[14] = reverse_z ? near : -2.f*near;
            projection[10] = reverse_z ? 0.f : -1.f;
            inverse[0] = inverse[5] = 1.f / cot;
            inverse[11] = reverse_z ? 1.f/near : -1.f/(2.f*near);
            inverse[14] = -1.f;
            inverse[15] = reverse_z ? 0.f : 1.f/(2.f*near);
        }
        else
        {
            inverse=tileInverse(projection);
        }
        ALMetalTextureDescriptor d;
        d.type=ALMetalTextureType::texture_cube_array;
        d.width=d.height=d.array_length=1; d.format=ALMetalPixelFormat::rgba16_float;
        const TileHalf blue{.125f,.375f,.75f,1.f};
        probes.radiance_texture=image(d,blue.data(),8);
        d.type=ALMetalTextureType::texture_2d;d.width=4;d.height=1;
        d.format=ALMetalPixelFormat::rgba32_uint;
        std::array<std::uint32_t,16> coefficients{};
        std::array<std::uint16_t,4> packed;std::memcpy(packed.data(),blue.data(),sizeof(blue));
        coefficients[0]=packed[0]|(std::uint32_t(packed[1])<<16);coefficients[1]=packed[2];
        probes.irradiance_texture=image(d,coefficients.data(),64);
        probes.constants.config[0]=1.f;probes.constants.ref_sphere[0][3]=100.f;
        probes.constants.ref_params[0][0]=probes.constants.ref_params[0][1]=probes.constants.ref_params[0][2]=1.f;
        probes.constants.ref_params[0][3]=-100.f;probes.constants.ref_index[0][1]=-1;
        d.width=TW;d.height=TH;d.format=ALMetalPixelFormat::rg8_unorm;
        const std::vector<std::uint8_t> lit(TW*TH*2,255);
        light_map=image(d,lit.data(),TW*2);
        publishBrightHistory();
    }

    void publishBrightHistory()
    {
        ALMetalTextureDescriptor d;d.width=TW;d.height=TH;d.format=ALMetalPixelFormat::rgba16_float;
        std::vector<TileHalf> pattern(TW*TH);
        for(unsigned y=0;y<TH;++y)for(unsigned x=0;x<TW;++x)
        {
            const float u=(x+.5f)/TW,v=(y+.5f)/TH;
            const float stripe=std::max(0.f,1.f-std::abs(u-.36f)/.055f);
            const float short_stripe=std::max(0.f,1.f-std::abs(v-.73f)/.08f)*(u>.55f&&u<.8f);
            pattern[y*TW+x]={__fp16(.05f+4.f*stripe),__fp16(.04f+2.f*short_stripe),__fp16(.02f),__fp16(1.f)};
        }
        const auto* texture=image(d,pattern.data(),TW*8);
        struct Card {float p[4][4],uv[4][2];std::uint8_t color[4][4];} card{};
        // The receiver is a front-facing grazing floor. Its reflected rays
        // travel farther into the view, so their visible history plane must
        // be behind the receiver, rather than the legacy fixture's near card.
        constexpr float distance=1.3f;
        const float extent=distance/projection[0];
        const float corners[4][2]{{-extent,-extent},{extent,-extent},{extent,extent},{-extent,extent}};
        for(unsigned i=0;i<4;++i)
        {
            card.p[i][0]=corners[i][0];card.p[i][1]=corners[i][1];card.p[i][2]=-distance;card.p[i][3]=1.f;
            card.uv[i][0]=i==1||i==2;card.uv[i][1]=i>=2;std::fill_n(card.color[i],4,255);
        }
        const std::uint16_t index[6]{0,1,2,0,2,3};
        ALMetalWorldSimpleBatch draw;draw.vertices=buffer(&card,sizeof(card));draw.indices=buffer(index,sizeof(index));
        draw.vertex_count=4;draw.index_count=6;draw.texcoord_offset=offsetof(Card,uv);
        draw.color_offset=offsetof(Card,color);draw.normal_offset=sizeof(card)+16;
        draw.texture_count=1;draw.diffuse_textures[0]=texture;draw.impostor_fullbright=true;
        std::copy(projection.begin(),projection.end(),draw.modelview_projection);
        identity(draw.modelview);identity(draw.texture_matrix);
        data->beginFrame(++data_world);
        auto lighting=renderer->prepareTemporalTarget(TW,TH,false,&error);REQUIRE(lighting);
        REQUIRE(renderer->beginCommandBatch("Tile characterization real bright source",&error));
        auto empty=scene();empty.width=TW;empty.height=TH;empty.hdr=empty.normal_hdr=true;empty.reverse_z=reverse_z;
        auto g=renderer->render(empty,&error);INFO(error);REQUIRE(g);
        REQUIRE(renderer->resolveTemporalColor(*g,*g,*lighting,&error));
        ALMetalWorldOpaquePostDeferredScene forward;
        forward.gbuffer=g.get();forward.composed_lighting=lighting.get();forward.batches=&draw;forward.batch_count=1;
        forward.width=TW;forward.height=TH;forward.hdr=true;forward.reverse_z=reverse_z;
        forward.publish_screen_space_reflection_history=true;
        auto source=renderer->renderOpaquePostDeferred(forward,&error);INFO(error);REQUIRE(source);
        const auto completion=renderer->commandBatchCompletion();REQUIRE(completion);
        REQUIRE(renderer->commitCommandBatch(&error));REQUIRE(completion->waitUntilCompleted(&error));
        ALMetalWorldScreenSpaceReflectionCoordinates coordinates;
        std::copy(projection.begin(),projection.end(),coordinates.projection);
        std::copy(inverse.begin(),inverse.end(),coordinates.inverse_projection);
        identity(coordinates.modelview);coordinates.camera_generation=coordinates.source_world=1;coordinates.reverse_z=reverse_z;
        REQUIRE(renderer->updateScreenSpaceReflectionHistory(*source,true,coordinates,history,&error));
        REQUIRE(history.valid());
    }

    ALMetalWorldSimpleBatch receiverBatch(float roughness,float angle)
    {
        auto geometry=this->geometry;
        const float s=std::sin(angle),c=std::cos(angle);
        // Intersect authored screen-corner rays with n·(p-(0,0,-1))=0.
        // This is genuine perspective floor geometry, not a normal-only tilt.
        // The measured interior lies inside its common footprint at both
        // angles; limiting its upper extent avoids the plane's horizon.
        const float xy[4][2]{{-1.05f,-.72f},{1.05f,-.72f},{1.05f,.72f},{-1.05f,.72f}};
        for(unsigned i=0;i<4;++i)
        {
            const float distance=c/(c-s*xy[i][1]/projection[5]);
            REQUIRE(distance>.1f);REQUIRE(distance<10.f);
            geometry.positions[i][0]=xy[i][0]*distance/projection[0];
            geometry.positions[i][1]=xy[i][1]*distance/projection[5];
            geometry.positions[i][2]=-distance;geometry.positions[i][3]=1.f;
            geometry.normals[i][0]=0.f;geometry.normals[i][1]=s;geometry.normals[i][2]=c;
            geometry.tangents[i][0]=1.f;geometry.tangents[i][1]=geometry.tangents[i][2]=0.f;geometry.tangents[i][3]=1.f;
            geometry.uv[i][0]=i==1||i==2;geometry.uv[i][1]=i>=2;std::fill_n(geometry.colors[i],4,255);
        }
        const std::uint16_t index[6]{0,1,2,0,2,3};
        auto draw=batch(2);draw.vertices=buffer(&geometry,sizeof(geometry));draw.indices=buffer(index,sizeof(index));
        draw.index_count=6;identity(draw.texture_matrix);
        const std::uint8_t gray[4]{180,180,180,255},white_orm[4]{255,255,255,255};
        draw.diffuse_textures[0]=texture(ALMetalPixelFormat::rgba8_unorm_srgb,1,gray,4);
        auto& material=draw.pbrSlots()[0];material.orm_texture=texture(ALMetalPixelFormat::rgba8_unorm,1,white_orm,4);
        material.roughness_factor=roughness;material.metallic_factor=1.f;
        std::fill_n(material.emissive_color,4,0.f);
        return draw;
    }

    std::unique_ptr<ALMetalRenderTarget> receiver(ALMetalWorldSimpleBatch draw,const std::array<float,16>& raster,bool hdr=true)
    {
        std::copy(raster.begin(),raster.end(),draw.modelview_projection);
        auto g=scene();g.width=TW;g.height=TH;g.hdr=hdr;g.normal_hdr=true;g.reverse_z=reverse_z;
        g.material_mip_bias=std::log2(2.f/3.f)-1.f; // Constant 1x1 maps deliberately isolate SSR.
        g.batches=&draw;g.batch_count=1;
        auto target=renderer->render(g,&error);INFO(error);REQUIRE(target);return target;
    }

    void checkReceiver(const ALMetalRenderTarget& target,float roughness)
    {
        std::vector<std::array<std::uint16_t,4>> normals(TW*TH);
        std::vector<std::array<std::uint8_t,4>> orm(TW*TH);
        REQUIRE(target.colorTexture(2)->readback(*device,0,0,{},normals.data(),TW*8,&error));
        REQUIRE(target.colorTexture(1)->readback(*device,0,0,{},orm.data(),TW*4,&error));
        // Establish that every measured pixel is the authored PBR surface,
        // rather than relying on a nonempty target or finite BASE output.
        for(unsigned y=12;y<TH-12;++y)for(unsigned x=12;x<TW-12;++x)
            REQUIRE(std::abs(normals[y*TW+x][3]/65535.f-.67f)<.01f);
        const auto& center=orm[(TH/2)*TW+TW/2];
        const float actual_roughness=center[1]/255.f+center[3]/(255.f*255.f);
        REQUIRE(std::abs(actual_roughness-roughness)<1.f/255.f);
    }

    TileImage consume(const ALMetalRenderTarget& g,const std::array<float,16>& raster,unsigned budget,
                      bool stratified = false, TileBits* raw_bits = nullptr)
    {
        ALMetalWorldScreenSpaceReflections ssr;
        ssr.constants.trace[0]=25.f;ssr.constants.trace[1]=.1f;
        ssr.constants.trace[2]=.04f;ssr.constants.trace[3]=.001f;
        ssr.constants.sampling[0]=float(budget);ssr.constants.sampling[1]=1.6f;
        ssr.constants.config[2]=stratified;
        std::array<float,16> camera_inverse{};identity(camera_inverse.data());const double origin[3]{};
        REQUIRE(history.bind(ssr,camera_inverse.data(),origin,&error));
        ALMetalWorldBaseLightingScene base;base.gbuffer=&g;base.light_map=light_map;
        base.reflection_probes=&probes;base.hdr=true;base.screen_space_reflections=budget?&ssr:nullptr;
        const auto current_inverse=tileInverse(raster);
        std::copy(current_inverse.begin(),current_inverse.end(),base.constants.inverse_projection);
        base.constants.config[0]=reverse_z;base.constants.light_direction[2]=1.f;base.constants.surface[1]=1.f;
        auto output=renderer->renderBaseLighting(base,&error);INFO(error);REQUIRE(output);
        std::vector<TileHalf> halves(TW*TH);
        REQUIRE(output->colorTexture(0)->readback(*device,0,0,{},halves.data(),TW*8,&error));
        if (raw_bits)
        {
            static_assert(sizeof(TileHalf) == sizeof(TileBits::value_type));
            raw_bits->resize(halves.size());
            std::memcpy(raw_bits->data(), halves.data(), halves.size() * sizeof(TileHalf));
        }
        TileImage result(halves.size());
        for(unsigned i=0;i<halves.size();++i)for(unsigned channel=0;channel<4;++channel)
        {result[i][channel]=halves[i][channel];REQUIRE(std::isfinite(result[i][channel]));}
        return result;
    }
};

struct TileMetrics {double mean=0,mae=0,centered_rms=0,gradient_rms=0,luminance_bias=0;};
TileMetrics tileMetrics(const TileImage& actual,const TileImage& reference)
{
    REQUIRE(actual.size()==TW*TH);REQUIRE(reference.size()==actual.size());
    constexpr unsigned margin=12;constexpr double samples=(TW-2*margin)*(TH-2*margin)*3;
    TileMetrics result;double sum=0,square=0,gradient=0;unsigned gradients=0;
    constexpr double luminance[3]{.2126,.7152,.0722};
    for(unsigned y=margin;y<TH-margin;++y)for(unsigned x=margin;x<TW-margin;++x)for(unsigned c=0;c<3;++c)
    {
        const auto i=y*TW+x;const double d=actual[i][c]-reference[i][c];
        result.mean+=actual[i][c]/samples;result.mae+=std::abs(d)/samples;sum+=d;square+=d*d;
        result.luminance_bias+=d*luminance[c]/(samples/3.);
        for(unsigned offset:{1u,TW})
        {const double e=(actual[i+offset][c]-reference[i+offset][c])-d;gradient+=e*e;++gradients;}
    }
    result.centered_rms=std::sqrt(std::max(0.,square/samples-(sum/samples)*(sum/samples)));
    result.gradient_rms=std::sqrt(gradient/gradients);return result;
}
void tileSave(const std::filesystem::path& path,const TileImage& values)
{
    std::ofstream file(path,std::ios::binary);REQUIRE(file.good());
    file.write(reinterpret_cast<const char*>(values.data()),values.size()*sizeof(TilePixel));REQUIRE(file.good());
}
}

TEST_CASE("Constant PBR receivers characterize rough SSR before reconstruction and presentation",
          "[metal][tile-sampling][tile-rough-ssr]")
{
    TileSsrFixture f;
    std::filesystem::path directory;
    if(const char* p=std::getenv("ALCHEMY_TILE_SAMPLING_OUTPUT"))
    {directory=p;std::filesystem::create_directories(directory);}
    std::ofstream csv;
    if(!directory.empty())
    {
        csv.open(directory/"tile-rough-ssr.csv");REQUIRE(csv.good());csv<<std::setprecision(17);
        csv<<"case,roughness,angle_radians,world,phase,jitter_x,jitter_y,low_mean,reference_mean,low_vs_reference_mae,centered_residual_rms,residual_gradient_rms,low_ssr_contribution,reference_ssr_contribution,matched_phase_mae\n";
        std::ofstream metadata(directory/"metadata.json");REQUIRE(metadata.good());
        metadata<<"{\"scope\":\"authored raw HDR SSR characterization; no owner-scene attribution\","
                <<"\"input_width\":"<<TW<<",\"input_height\":"<<TH
                <<",\"jitter_policy_output_width\":"<<TW*3/2<<",\"jitter_policy_output_height\":"<<TH*3/2
                <<",\"phases\":"<<TP<<",\"worlds_per_case\":"<<TP*2
                <<",\"budgets\":[0,4,128],\"roughness\":[0.15,0.35],\"plane_tilt_degrees\":[60,65],"
                <<"\"material_mip_bias\":"<<std::setprecision(17)<<std::log2(2.f/3.f)-1.f
                <<",\"constant_material_maps\":true,\"reconstruction_encoded\":false,"
                <<"\"display_presentation_encoded\":false,\"reference_is_same_shader_high_budget\":true,"
                <<"\"storage\":\"lower-row-first RGBA32Float dumps\",\"rgb_roi_margin\":12}\n";
        REQUIRE(metadata.good());
    }
    unsigned case_index=0;
    for(float roughness:{.15f,.35f})for(float angle:{1.0471975512f,1.1344640138f})
    {
        CAPTURE(roughness,angle);auto draw=f.receiverBatch(roughness,angle);
        ALMetalTemporalWorldHistory phases;std::array<TileImage,TP> first_cycle;
        double maximum_contribution=0,mean_error=0,mean_grain=0,maximum_luminance_bias=0;
        for(unsigned world=0;world<TP*2;++world)
        {
            ALMetalTemporalWorldHistory::FrameInput input;input.world_id=world+1;
            input.input_width=TW;input.input_height=TH;input.output_width=TW*3/2;input.output_height=TH*3/2;
            input.mode=8;input.reverse_z=true;input.jitter_phase_count=TP;
            std::copy(f.projection.begin(),f.projection.end(),input.camera_mvp);
            REQUIRE(phases.beginFrame(input,&f.error));
            ALMetalWorldGBufferScene opaque;opaque.width=TW;opaque.height=TH;
            ALMetalWorldOpaquePostDeferredScene forward;forward.width=TW;forward.height=TH;
            REQUIRE(phases.stage(opaque,forward,&f.error));const auto jitter=phases.jitterPixels();
            auto raster=f.projection;alMetalApplyTemporalJitter(raster.data(),jitter[0],jitter[1],TW,TH);
            f.data->beginFrame(++f.data_world);auto receiver=f.receiver(draw,raster);
            if(world==0)f.checkReceiver(*receiver,roughness);
            const auto off=f.consume(*receiver,raster,0),low=f.consume(*receiver,raster,4),reference=f.consume(*receiver,raster,128);
            const auto metric=tileMetrics(low,reference),control=tileMetrics(low,off),reference_control=tileMetrics(reference,off);
            maximum_contribution=std::max(maximum_contribution,control.mae);
            mean_error+=metric.mae/(TP*2);mean_grain+=metric.gradient_rms/(TP*2);
            maximum_luminance_bias=std::max(maximum_luminance_bias,std::abs(metric.luminance_bias));
            double matched=0;
            if(world<TP)first_cycle[world]=low;
            else {matched=tileMetrics(low,first_cycle[world%TP]).mae;CHECK(matched==0.);}
            REQUIRE(phases.commit(world+1,&f.error));
            if(csv.is_open())
                csv<<case_index<<','<<roughness<<','<<angle<<','<<world<<','<<world%TP<<','<<jitter[0]<<','<<jitter[1]<<','
                   <<metric.mean<<','<<tileMetrics(reference,off).mean<<','<<metric.mae<<','<<metric.centered_rms<<','<<metric.gradient_rms<<','
                   <<control.mae<<','<<reference_control.mae<<','<<matched<<'\n';
            if(!directory.empty())
            {
                const auto prefix="case-"+std::to_string(case_index)+"-world-"+std::to_string(world);
                tileSave(directory/(prefix+"-ssr-off.rgba32f"),off);
                tileSave(directory/(prefix+"-budget4.rgba32f"),low);
                tileSave(directory/(prefix+"-budget128-reference.rgba32f"),reference);
            }
        }
        INFO("Raw HDR tile characterization roughness="<<roughness<<" angle="<<angle
             <<" maxSSRcontribution="<<maximum_contribution<<" budget4/reference MAE="<<mean_error
             <<" residual gradient RMS="<<mean_grain);
        std::cout<<std::setprecision(10)<<"Raw HDR tile SSR: roughness="<<roughness<<" angle="<<angle
                 <<" maximum contribution="<<maximum_contribution<<" budget4/reference MAE="<<mean_error
                 <<" residual gradient RMS="<<mean_grain<<'\n';
        // This guards the experiment, not a quality pass: no SSR hit means
        // nothing was characterized. Do not turn the measured residual into
        // an owner-scene attribution or a passing reconstruction threshold.
        REQUIRE(maximum_contribution>1.e-5);
        // Frozen authored-signal quality limits: baseline budget4's one-ray
        // .15 cases measured gradient RMS .05672/.08372, versus .02386/.03797
        // with four rays. The absolute .045 limit retains headroom and makes
        // both original counterexamples fail. The .01 MAE limit additionally
        // rejects its .01678 worst-angle error. These are fixture limits, not
        // claims of Native parity or acceptance of the owner's actual tiles.
        if(roughness<.2f)
        {
            CHECK(mean_grain<.045);
            CHECK(mean_error<.01);
        }
        // A uniform fade or removal of SSR cannot qualify by reducing edge
        // energy: preserve mean luminance against the same high-budget arm
        // for every phase, within .001 linear HDR (~.6% of this signal).
        CHECK(maximum_luminance_bias<.001);
        ++case_index;
    }
}

TEST_CASE("Stratified four-ray SSR is deterministic and leaves other ray counts unchanged",
          "[metal][tile-sampling][ssr-stratified-four]")
{
    const bool reverse = GENERATE(false, true);
    TileSsrFixture f(false, reverse);
    for (const float angle : {1.0471975512f, 1.1344640138f})
    {
        CAPTURE(reverse, angle);
        auto receiver = f.receiver(f.receiverBatch(.20075f, angle), f.projection);
        f.checkReceiver(*receiver, .20075f);
        const auto off = f.consume(*receiver, f.projection, 4, false);
        const auto on = f.consume(*receiver, f.projection, 4, true);
        CHECK(on != off);
        CHECK(f.consume(*receiver, f.projection, 4, true) == on);
        CHECK(f.consume(*receiver, f.projection, 4, false) == off);
        const auto no_ssr = f.consume(*receiver, f.projection, 0);
        CHECK(tileMetrics(on, no_ssr).mae > 1.e-5);
        const auto reference = f.consume(*receiver, f.projection, 128);
        const auto before = tileMetrics(off, reference), after = tileMetrics(on, reference);
        // Characterization, not an acceptance threshold or an in-world result.
        std::cout << "Four-ray SSR comparison: reverse=" << reverse << " angle=" << angle
                  << " referenceMAE=" << before.mae << " stratifiedMAE=" << after.mae
                  << " referenceGrain=" << before.gradient_rms
                  << " stratifiedGrain=" << after.gradient_rms
                  << " stratifiedLuminanceBias=" << after.luminance_bias << '\n';
        for (const unsigned budget : {0u, 1u, 3u})
        {
            CAPTURE(budget);
            CHECK(f.consume(*receiver, f.projection, budget, true) ==
                  f.consume(*receiver, f.projection, budget, false));
        }
        // A larger budget that actually selects six rays retains the reference.
        auto six = f.receiver(f.receiverBatch(.35f, angle), f.projection);
        CHECK(f.consume(*six, f.projection, 16, true) ==
              f.consume(*six, f.projection, 16, false));
        auto mirror = f.receiver(f.receiverBatch(0.f, angle), f.projection);
        CHECK(f.consume(*mirror, f.projection, 4, true) ==
              f.consume(*mirror, f.projection, 4, false));

        // Legacy deferred materials can select four rough rays too. Their
        // default glossiness .5 is below the opaque SSR threshold, so use
        // .8 and require a real reflection before accepting this control.
        auto legacy_draw = f.receiverBatch(.20075f, angle);
        legacy_draw.pbr_slot_count = 0;
        legacy_draw.material_slot_count = 1;
        auto& legacy = legacy_draw.materialSlots()[0];
        legacy.normal_texture = f.flat;
        legacy.specular_texture = f.orm;
        legacy.specular_color[0] = .5f;
        legacy.specular_color[1] = .7f;
        legacy.specular_color[2] = .3f;
        legacy.specular_color[3] = .8f;
        legacy.env_intensity = .8f;
        auto legacy_receiver = f.receiver(legacy_draw, f.projection);
        TileBits legacy_off_bits, legacy_on_bits;
        const auto legacy_off = f.consume(*legacy_receiver, f.projection, 4, false, &legacy_off_bits);
        f.consume(*legacy_receiver, f.projection, 4, true, &legacy_on_bits);
        CHECK(legacy_on_bits == legacy_off_bits);
        CHECK(tileMetrics(legacy_off, f.consume(*legacy_receiver, f.projection, 0)).mae > 1.e-5);
    }
}

TEST_CASE("Stratified SSR disabled preserves the accepted shader library output",
          "[metal][tile-sampling][.ssr-stratified-reference]")
{
    const char* baseline = std::getenv("ALCHEMY_SSR_REFERENCE_LIBRARY");
    REQUIRE(baseline);
    REQUIRE(std::filesystem::is_regular_file(baseline));
    const bool reverse = GENERATE(false, true);
    TileSsrFixture f(false, reverse);
    for (const float angle : {1.0471975512f, 1.1344640138f})
    {
        CAPTURE(reverse, angle);
        auto receiver = f.receiver(f.receiverBatch(.20075f, angle), f.projection);
        TileBits candidate, accepted, restored;
        f.consume(*receiver, f.projection, 4, false, &candidate);
        REQUIRE(f.renderer->reloadShaders(std::string(baseline), &f.error));
        f.consume(*receiver, f.projection, 4, false, &accepted);
        CHECK(candidate == accepted);
        std::array<ALMetalWorldGBufferRenderer*, 1> owners{{f.renderer.get()}};
        REQUIRE(ALMetalWorldGBufferRenderer::reloadSharedShaders(*f.data, owners, &f.error));
        f.consume(*receiver, f.projection, 4, false, &restored);
        CHECK(restored == accepted);
    }
}

TEST_CASE("Memoryless SSR preserves serial main lighting and its published history",
          "[metal][main-lighting-renderpass][ssr-tile-parity]")
{
    const bool infinite_history = GENERATE(false, true);
    const bool stratified = GENERATE(false, true);
    const bool reverse = GENERATE(false, true);
    CAPTURE(infinite_history, stratified, reverse);
    TileSsrFixture f(infinite_history, reverse);
    if (f.device->info().highest_apple_family < 7)
        SKIP("The tile SSR layout requires Apple GPU family 7 or later");
    f.data->beginFrame(++f.data_world);
    auto receiver = f.receiver(f.receiverBatch(.21f, 1.1344640138f), f.projection);
    f.checkReceiver(*receiver, .21f);

    ALMetalRenderPassConfig stencil_stamp;
    for (auto& color : stencil_stamp.colors)
    {
        color.load = ALMetalLoadAction::load;
        color.store = ALMetalStoreAction::store;
    }
    stencil_stamp.depth_load = ALMetalLoadAction::load;
    stencil_stamp.depth_store = ALMetalStoreAction::store;
    stencil_stamp.stencil_load = ALMetalLoadAction::clear;
    stencil_stamp.stencil_store = ALMetalStoreAction::store;
    stencil_stamp.clear_stencil = 0x5a;
    auto pass = receiver->makeRenderPass(stencil_stamp, &f.error);
    REQUIRE(pass);
    auto stamp = f.device->makeCommandBuffer("Tile SSR stencil sentinel", &f.error);
    REQUIRE(stamp);
    auto encoder = ALMetalRenderEncoder::begin(*stamp, *pass, "Tile SSR stencil sentinel", &f.error);
    REQUIRE(encoder);
    REQUIRE(encoder->end(&f.error));
    REQUIRE(stamp->commitAndWait(&f.error));

    const auto read_bits = [&](const ALMetalTexture& texture)
    {
        std::vector<std::uint32_t> bits(TW * TH);
        REQUIRE(texture.readback(*f.device, 0, 0, {}, bits.data(), TW * sizeof(bits[0]), &f.error));
        return bits;
    };
    const auto read_hdr = [&](const ALMetalRenderTarget& target)
    {
        std::vector<std::array<std::uint16_t, 4>> bits(TW * TH);
        REQUIRE(target.colorTexture(0)->readback(*f.device, 0, 0, {}, bits.data(), TW * sizeof(bits[0]), &f.error));
        return bits;
    };
    const auto read_stencil = [&]()
    {
        const auto row = (TW + 255u) & ~255u;
        id<MTLDevice> native = (__bridge id<MTLDevice>)f.device->nativeHandle();
        id<MTLBuffer> staging = [native newBufferWithLength:row * TH options:MTLResourceStorageModeShared];
        REQUIRE(staging);
        auto command = f.device->makeCommandBuffer("Read tile SSR stencil", &f.error);
        REQUIRE(command);
        id<MTLCommandBuffer> native_command = (__bridge id<MTLCommandBuffer>)command->nativeHandle();
        id<MTLBlitCommandEncoder> blit = [native_command blitCommandEncoder];
        [blit copyFromTexture:(__bridge id<MTLTexture>)receiver->depthStencilTexture()->nativeHandle()
            sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0, 0, 0)
            sourceSize:MTLSizeMake(TW, TH, 1) toBuffer:staging destinationOffset:0
            destinationBytesPerRow:row destinationBytesPerImage:row * TH
            options:MTLBlitOptionStencilFromDepthStencil];
        [blit endEncoding];
        REQUIRE(command->commitAndWait(&f.error));
        std::vector<std::uint8_t> result(TW * TH);
        for (unsigned y = 0; y < TH; ++y)
            std::memcpy(result.data() + y * TW, static_cast<const std::uint8_t*>(staging.contents) + y * row, TW);
        return result;
    };
    const auto depth_before = read_bits(*receiver->depthStencilTexture());
    const auto stencil_before = read_stencil();
    REQUIRE(std::all_of(stencil_before.begin(), stencil_before.end(),
        [](std::uint8_t value) { return value == 0x5a; }));

    ALMetalWorldScreenSpaceReflections ssr;
    ssr.constants.trace[0] = 25.f;
    ssr.constants.trace[1] = .1f;
    ssr.constants.trace[2] = .04f;
    ssr.constants.trace[3] = .001f;
    ssr.constants.sampling[0] = 4.f;
    ssr.constants.sampling[1] = 1.6f;
    ssr.constants.config[2] = stratified;
    float camera_inverse[16];
    identity(camera_inverse);
    const double origin[3]{};
    REQUIRE(f.history.bind(ssr, camera_inverse, origin, &f.error));
    REQUIRE(ssr.scene_depth->descriptor().format == ALMetalPixelFormat::r32_float);
    const auto raw_before = read_bits(*ssr.scene_depth);
    const auto history_color_before = read_bits(*ssr.scene_color);
    const auto history_generation = f.history.generation();
    REQUIRE(history_generation > 0);
    const auto history_coordinates = *f.history.coordinates();

    ALMetalWorldBaseLightingScene base;
    base.gbuffer = receiver.get();
    base.light_map = f.light_map;
    base.reflection_probes = &f.probes;
    base.screen_space_reflections = &ssr;
    base.hdr = base.carry_depth = base.borrow_depth = base.depth_stencil_shader_read = true;
    base.diagnostic_view.view_kind = 1;
    std::copy(f.inverse.begin(), f.inverse.end(), base.constants.inverse_projection);
    base.constants.config[0] = reverse;
    base.constants.light_direction[2] = 1.f;
    base.constants.surface[1] = 1.f;
    base.constants.sky[0] = base.constants.sky[1] = 1;

    ALMetalWorldModernSkyScene sky;
    sky.width = TW;
    sky.height = TH;
    std::copy(f.inverse.begin(), f.inverse.end(), sky.constants.inverse_projection);
    for (unsigned axis = 0; axis < 3; ++axis)
        sky.constants.eye_to_sky[axis][axis] = sky.constants.hdri_rotation[axis][axis] = 1.f;
    sky.constants.config[0] = 128;
    sky.constants.config[1] = sky.constants.config[2] = 1;
    sky.constants.dome.camera_local[3] = 15000.f;
    ALMetalTextureDescriptor hdr_map;
    hdr_map.width = hdr_map.height = 1;
    hdr_map.format = ALMetalPixelFormat::rgba16_float;
    const TileHalf blue{.125f, .25f, .75f, 1.f};
    sky.hdri_texture = f.image(hdr_map, blue.data(), sizeof(blue));

    ALMetalWorldLocalLight light;
    light.position_radius[2] = .5f;
    light.position_radius[3] = 3.f;
    light.color_falloff[0] = .08f;
    light.color_falloff[1] = .06f;
    light.color_falloff[2] = .04f;
    ALMetalWorldLocalLightingScene local;
    local.gbuffer = receiver.get();
    local.lights = &light;
    local.light_count = 1;
    local.additive_pass_count = 2;
    local.hdr = true;
    local.reverse_z = reverse;
    std::copy(f.inverse.begin(), f.inverse.end(), local.inverse_projection);

    ALMetalWorldProjectorLight beam;
    beam.cookie_texture = sky.hdri_texture;
    beam.position_radius[2] = .5f;
    beam.position_radius[3] = 3.f;
    beam.color_falloff[0] = .12f;
    beam.color_falloff[1] = .08f;
    beam.color_falloff[2] = .06f;
    beam.projector_matrix[0] = beam.projector_matrix[5] = .25f;
    beam.projector_matrix[12] = beam.projector_matrix[13] = .5f;
    beam.projector_matrix[14] = beam.projector_matrix[15] = 1.f;
    beam.projector_normal[2] = -1.f;
    beam.projector_normal[3] = 2.f;
    beam.projector_origin[2] = .5f;
    beam.projector_origin[3] = 2.f;
    beam.sampling[0] = 1.f;
    ALMetalWorldProjectorLightingScene projector;
    projector.gbuffer = receiver.get();
    projector.lights = &beam;
    projector.light_count = 1;
    projector.additive_pass_count = 2;
    projector.hdr = projector.normal_hdr = true;
    projector.reverse_z = reverse;
    std::copy(f.inverse.begin(), f.inverse.end(), projector.inverse_projection);

    struct RestoreTiming
    {
        bool old = ALMetalDevice::commandTimingEnabled();
        RestoreTiming() { ALMetalDevice::setCommandTimingEnabled(true); }
        ~RestoreTiming() { ALMetalDevice::setCommandTimingEnabled(old); }
    } restore_timing;
    const auto render = [&](bool compound, bool reflections)
    {
        base.screen_space_reflections = reflections ? &ssr : nullptr;
        REQUIRE(f.renderer->beginCommandBatch("Tile SSR full-lighting parity", &f.error));
        std::unique_ptr<ALMetalRenderTarget> output;
        std::unique_ptr<ALMetalStageTimingWindow> timing;
        if (compound)
        {
            timing = ALMetalStageTimingWindow::create(*f.device, 16, &f.error, true);
            REQUIRE(timing);
            ALMetalStageTimingScope scope(timing.get(), 1, 1, -1);
            auto result = f.renderer->renderMainLightingChain(base, &sky, local, projector, &f.error);
            INFO(f.error);
            REQUIRE(result.status == ALMetalWorldLightingChainStatus::encoded);
            output = std::move(result.target);
        }
        else
        {
            output = f.renderer->renderBaseLighting(base, &f.error);
            INFO(f.error);
            REQUIRE(output);
            REQUIRE(f.renderer->compositeModernSky(*output, *receiver->depthStencilTexture(), sky, &f.error));
            REQUIRE(f.renderer->accumulateLocalLights(*output, local, &f.error));
            REQUIRE(f.renderer->accumulateProjectorLights(*output, projector, &f.error));
        }
        const auto completion = f.renderer->commandBatchCompletion();
        REQUIRE(completion);
        REQUIRE(f.renderer->commitCommandBatch(&f.error));
        REQUIRE(completion->waitUntilCompleted(&f.error));
        if (timing)
        {
            REQUIRE(timing->seal(&f.error));
            std::vector<ALMetalStageTimingResult> passes;
            REQUIRE(timing->poll(passes, &f.error));
            CHECK(timing->isFinished());
            const auto used_bounds = std::any_of(passes.begin(), passes.end(), [](const auto& entry) {
                return entry.compute && std::any_of(entry.pipelines.begin(), entry.pipelines.end(), [](const auto& pipeline) {
                    return pipeline.compute == "almetal_world_ssr_build_bounds";
                });
            });
            // The production certificate admits only infinite reverse-Z.
            // Forward depth deliberately retains the unbounded producer.
            const bool bounded_history = infinite_history && reverse;
            CHECK(used_bounds == bounded_history);
            const auto* expected_producer = bounded_history
                ? "almetal_world_ssr_tile_bounded_producer_fragment"
                : "almetal_world_ssr_tile_producer_fragment";
            const auto used_producer = std::any_of(passes.begin(), passes.end(), [&](const auto& entry) {
                return std::any_of(entry.pipelines.begin(), entry.pipelines.end(), [&](const auto& pipeline) {
                    return pipeline.fragment == expected_producer;
                });
            });
            CHECK(used_producer);
        }
        REQUIRE(output);
        REQUIRE(output->descriptor().color_attachment_count == 1);
        REQUIRE(output->depthStencilTexture() == receiver->depthStencilTexture());
        return read_hdr(*output);
    };
    const auto off = render(false, false);
    const auto start_serial = ALMetalDevice::encodedDrawCallCount();
    const auto serial = render(false, true);
    const auto serial_draws = ALMetalDevice::encodedDrawCallCount() - start_serial;
    for (const auto tile_size : {ALMetalRasterTileSize::automatic, ALMetalRasterTileSize::tile16})
    {
        CAPTURE(static_cast<int>(tile_size));
        base.lighting_raster_tile_size = tile_size;
        const auto start_chain = ALMetalDevice::encodedDrawCallCount();
        const auto chain = render(true, true);
        CHECK(ALMetalDevice::encodedDrawCallCount() - start_chain == serial_draws + 1);
        CHECK(chain == serial);
    }
    bool reflected_increase = false;
    for (unsigned pixel = 0; pixel < serial.size(); ++pixel)
        for (unsigned channel = 0; channel < 3; ++channel)
            reflected_increase |= serial[pixel][channel] > off[pixel][channel];
    CHECK(reflected_increase);
    CHECK(read_bits(*receiver->depthStencilTexture()) == depth_before);
    CHECK(read_stencil() == stencil_before);
    CHECK(read_bits(*ssr.scene_depth) == raw_before);
    CHECK(read_bits(*ssr.scene_color) == history_color_before);
    CHECK(f.history.generation() == history_generation);
    CHECK(f.history.coordinates()->source_world == history_coordinates.source_world);
    CHECK(f.history.coordinates()->camera_generation == history_coordinates.camera_generation);
    ALMetalWorldScreenSpaceReflections rebound;
    REQUIRE(f.history.bind(rebound, camera_inverse, origin, &f.error));
    CHECK(rebound.scene_color == ssr.scene_color);
    CHECK(rebound.scene_depth == ssr.scene_depth);
    CHECK(rebound.constants.config[1] == ssr.constants.config[1]);
}

TEST_CASE("Direct probe walk exercises the main SSR specialization with matching HDR lighting",
          "[metal][main-lighting-renderpass][probe-direct-walk]")
{
    const bool reverse=GENERATE(false,true);
    const bool hdr=GENERATE(false,true);
    const bool classic=GENERATE(false,true);
    const bool pbr=GENERATE(false,true);
    CAPTURE(reverse,hdr,classic,pbr);
    TileSsrFixture f(true,reverse);
    if(f.device->info().highest_apple_family<7)
        SKIP("The tile SSR layout requires Apple GPU family 7 or later");
    auto library=f.data->builtinLibrary(&f.error);REQUIRE(library);
    REQUIRE(library->hasFunction("almetal_world_probe_candidate_tiles_tight"));
    REQUIRE(library->hasBoolFunctionConstant("almetal_world_ssr_tile_base_candidates_fragment",11,
        "almetal_probe_direct_walk"));
    f.data->beginFrame(++f.data_world);
    auto draw=f.receiverBatch(.21f,1.0471975512f);
    if(!pbr)
    {
        draw.pbr_slot_count=0;draw.material_slot_count=1;
        auto& material=draw.materialSlots()[0];
        material.normal_texture=f.flat;material.specular_texture=f.orm;
        material.specular_color[0]=.5f;material.specular_color[1]=.7f;
        material.specular_color[2]=.3f;material.env_intensity=.8f;
    }
    auto receiver=f.receiver(draw,f.projection,hdr);REQUIRE(receiver);
    const auto stamp_stencil=[&]()
    {
        ALMetalRenderPassConfig stencil_stamp;
        for(auto& color:stencil_stamp.colors){color.load=ALMetalLoadAction::load;color.store=ALMetalStoreAction::store;}
        stencil_stamp.depth_load=ALMetalLoadAction::load;stencil_stamp.depth_store=ALMetalStoreAction::store;
        stencil_stamp.stencil_load=ALMetalLoadAction::clear;stencil_stamp.stencil_store=ALMetalStoreAction::store;
        stencil_stamp.clear_stencil=0x5a;
        auto sentinel_pass=receiver->makeRenderPass(stencil_stamp,&f.error);REQUIRE(sentinel_pass);
        auto sentinel_command=f.device->makeCommandBuffer("Direct walk stencil sentinel",&f.error);REQUIRE(sentinel_command);
        auto sentinel_encoder=ALMetalRenderEncoder::begin(*sentinel_command,*sentinel_pass,"Direct walk stencil sentinel",&f.error);
        REQUIRE(sentinel_encoder);REQUIRE(sentinel_encoder->end(&f.error));REQUIRE(sentinel_command->commitAndWait(&f.error));
    };
    stamp_stencil();
    // Distinct HDR probe layers make missing/extra taps observable. Uniform
    // single-layer fixtures can pass even when traversal selects the wrong set.
    ALMetalTextureDescriptor descriptor;
    descriptor.type=ALMetalTextureType::texture_cube_array;
    descriptor.width=descriptor.height=1;descriptor.array_length=4;
    descriptor.format=ALMetalPixelFormat::rgba16_float;
    auto radiance=ALMetalTexture::create(*f.device,descriptor,&f.error);REQUIRE(radiance);
    descriptor={};descriptor.width=4;descriptor.height=4;
    descriptor.format=ALMetalPixelFormat::rgba32_uint;
    auto irradiance=ALMetalTexture::create(*f.device,descriptor,&f.error);REQUIRE(irradiance);
    auto upload=f.device->makeCommandBuffer("Direct walk authored HDR probes",&f.error);REQUIRE(upload);
    std::array<std::uint32_t,64> sh{};
    const TileHalf colors[4]{{.125f,.25f,.5f,1.f},{4.f,.125f,.25f,1.f},
        {.25f,2.f,.125f,1.f},{.125f,.25f,3.f,1.f}};
    for(unsigned layer=0;layer<4;++layer)
    {
        for(unsigned face=0;face<6;++face)
            REQUIRE(radiance->upload(*upload,0,layer*6+face,{},colors[layer].data(),8,&f.error));
        std::uint16_t halves[4];std::memcpy(halves,colors[layer].data(),sizeof(halves));
        sh[layer*16]=std::uint32_t(halves[0])|(std::uint32_t(halves[1])<<16);
        sh[layer*16+1]=halves[2];
    }
    REQUIRE(irradiance->upload(*upload,0,0,{},sh.data(),64,&f.error));
    REQUIRE(upload->commitAndWait(&f.error));
    f.probes.radiance_texture=radiance.get();f.probes.irradiance_texture=irradiance.get();
    ALMetalWorldScreenSpaceReflections ssr;
    ssr.constants.trace[0]=25.f;ssr.constants.trace[1]=.1f;
    ssr.constants.trace[2]=.04f;ssr.constants.trace[3]=.001f;
    ssr.constants.sampling[0]=4.f;ssr.constants.sampling[1]=1.6f;
    float camera_inverse[16];identity(camera_inverse);const double origin[3]{};
    REQUIRE(f.history.bind(ssr,camera_inverse,origin,&f.error));
    ALMetalWorldBaseLightingScene base;
    base.gbuffer=receiver.get();base.light_map=f.light_map;base.reflection_probes=&f.probes;
    base.screen_space_reflections=&ssr;base.hdr=hdr;
    base.carry_depth=base.borrow_depth=base.depth_stencil_shader_read=true;
    base.diagnostic_view.view_kind=1;base.projection_valid=true;
    std::copy(f.projection.begin(),f.projection.end(),base.projection);
    std::copy(f.inverse.begin(),f.inverse.end(),base.constants.inverse_projection);
    base.constants.config[0]=reverse;base.constants.config[1]=classic;
    base.constants.light_direction[2]=1.f;base.constants.surface[1]=1.f;
    ALMetalWorldLocalLightingScene local;local.gbuffer=receiver.get();local.hdr=hdr;local.reverse_z=reverse;
    std::copy(f.inverse.begin(),f.inverse.end(),local.inverse_projection);
    ALMetalWorldProjectorLightingScene projector;projector.gbuffer=receiver.get();
    projector.hdr=hdr;projector.normal_hdr=true;projector.reverse_z=reverse;
    std::copy(f.inverse.begin(),f.inverse.end(),projector.inverse_projection);
    struct RestoreTiming
    {
        bool old=ALMetalDevice::commandTimingEnabled();
        RestoreTiming(){ALMetalDevice::setCommandTimingEnabled(true);}
        ~RestoreTiming(){ALMetalDevice::setCommandTimingEnabled(old);}
    } restore_timing;
    struct Arm
    {
        std::vector<std::array<std::uint16_t,4>> color;
        std::vector<std::uint32_t> depth;
        std::vector<std::uint8_t> stencil;
        std::vector<ALMetalStageTimingResult> passes;
    };
    const auto render=[&](bool enabled)
    {
        base.probe_direct_walk=enabled;
        REQUIRE(f.renderer->beginCommandBatch("Main SSR direct walk parity",&f.error));
        auto timing=ALMetalStageTimingWindow::create(*f.device,16,&f.error,true);REQUIRE(timing);
        std::unique_ptr<ALMetalRenderTarget> output;
        {
            ALMetalStageTimingScope scope(timing.get(),1,1,-1);
            auto result=f.renderer->renderMainLightingChain(base,nullptr,local,projector,&f.error);
            INFO(f.error);REQUIRE(result.status==ALMetalWorldLightingChainStatus::encoded);
            output=std::move(result.target);
        }
        auto completion=f.renderer->commandBatchCompletion();REQUIRE(completion);
        REQUIRE(f.renderer->commitCommandBatch(&f.error));REQUIRE(completion->waitUntilCompleted(&f.error));
        Arm arm;REQUIRE(timing->seal(&f.error));REQUIRE(timing->poll(arm.passes,&f.error));
        CHECK(timing->isFinished());REQUIRE(output);
        arm.color.resize(TW*TH);arm.depth.resize(TW*TH);
        REQUIRE(output->colorTexture(0)->readback(*f.device,0,0,{},arm.color.data(),TW*8,&f.error));
        REQUIRE(receiver->depthStencilTexture()->readback(*f.device,0,0,{},arm.depth.data(),TW*4,&f.error));
        constexpr unsigned stencil_row=(TW+255u)&~255u;
        id<MTLDevice> native=(__bridge id<MTLDevice>)f.device->nativeHandle();
        id<MTLBuffer> staging=[native newBufferWithLength:stencil_row*TH options:MTLResourceStorageModeShared];REQUIRE(staging);
        auto copy=f.device->makeCommandBuffer("Read direct walk stencil",&f.error);REQUIRE(copy);
        id<MTLBlitCommandEncoder> blit=[(__bridge id<MTLCommandBuffer>)copy->nativeHandle() blitCommandEncoder];REQUIRE(blit);
        [blit copyFromTexture:(__bridge id<MTLTexture>)receiver->depthStencilTexture()->nativeHandle()
            sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0) sourceSize:MTLSizeMake(TW,TH,1)
            toBuffer:staging destinationOffset:0 destinationBytesPerRow:stencil_row destinationBytesPerImage:stencil_row*TH
            options:MTLBlitOptionStencilFromDepthStencil];
        [blit endEncoding];REQUIRE(copy->commitAndWait(&f.error));arm.stencil.resize(TW*TH);
        for(unsigned y=0;y<TH;++y)std::memcpy(arm.stencil.data()+y*TW,
            static_cast<const std::uint8_t*>(staging.contents)+y*stencil_row,TW);
        return arm;
    };
    const auto used_kernel=[](const Arm& arm,const char* name)
    {
        for(const auto& pass:arm.passes)for(const auto& pipeline:pass.pipelines)
            if(pipeline.compute==name)return true;
        return false;
    };
    const auto base_pso=[](const Arm& arm)
    {
        for(const auto& pass:arm.passes)for(const auto& pipeline:pass.pipelines)
            if(pipeline.fragment=="almetal_world_ssr_tile_base_candidates_fragment")
                return pipeline.native_pipeline;
        return std::uintptr_t{};
    };
    for(unsigned layout=0;layout<6;++layout)
    {
        CAPTURE(layout);
        auto& pack=f.probes.constants;pack={};
        const unsigned count=layout==2?35:layout>=4?4:5;
        pack.config[0]=float(count);pack.config[2]=layout==0||layout==2?1.f:0.f;
        for(unsigned axis=0;axis<3;++axis)pack.env_matrix[axis][axis]=1.f;
        for(unsigned index=0;index<count;++index)
        {
            pack.ref_index[index][0]=index%4;pack.ref_index[index][1]=-1;
            pack.ref_sphere[index][2]=-1.f;
            pack.ref_sphere[index][3]=index==0?100.f:index==1||layout==2?2.f:index==2?.82f:.7f;
            pack.ref_params[index][0]=pack.ref_params[index][1]=pack.ref_params[index][2]=1.f;
            pack.ref_params[index][3]=-pack.ref_sphere[index][2]-pack.ref_sphere[index][3];
        }
        // A bounded remote probe keeps today's candidate path active, so OFF
        // and ON compare the same fragment entry rather than different owners.
        const unsigned remote=count-1;
        pack.ref_sphere[remote][0]=20.f;pack.ref_sphere[remote][2]=-4.f;
        pack.ref_sphere[remote][3]=.1f;pack.ref_params[remote][3]=3.9f;
        if(layout==1||layout==3)
        {
            pack.ref_index[2][3]=-1;
            // In the admitted mixed layout, leave outer receiver tiles clear
            // of manual volumes while automatic local1 still contributes.
            const float half[3]{layout==1?.08f:.5f,layout==1?.08f:.4f,layout==1?.08f:.5f};
            for(unsigned axis=0;axis<3;++axis)pack.ref_box[2][axis*5]=1.f/half[axis];
            pack.ref_box[2][14]=1.f/half[2];pack.ref_box[2][15]=1.f;
            pack.ref_index[3][3]=1;
            if(layout==1)
            {
                pack.ref_sphere[2][3]=.14f;pack.ref_params[2][3]=.86f;
                pack.ref_sphere[3][3]=.1f;pack.ref_params[3][3]=.9f;
            }
        }
        if(layout>=4)
        {
            // The review's admitted loose-box counterexample needs a valid
            // preceding pivot. Without that pivot the original strict seed
            // depth stop must remain strict, even inside the outward guard.
            constexpr float distance=8.99975f;
            auto geometry=f.geometry;
            const float xy[4][2]{{-1.05f,-.95f},{1.05f,-.95f},{1.05f,.95f},{-1.05f,.95f}};
            for(unsigned index=0;index<4;++index)
            {
                geometry.positions[index][0]=xy[index][0]*distance/f.projection[0];
                geometry.positions[index][1]=xy[index][1]*distance/f.projection[5];
                geometry.positions[index][2]=-distance;geometry.positions[index][3]=1.f;
                geometry.normals[index][0]=geometry.normals[index][1]=0.f;geometry.normals[index][2]=1.f;
                geometry.uv[index][0]=index==1||index==2;geometry.uv[index][1]=index>=2;
                std::fill_n(geometry.colors[index],4,255);
            }
            draw.vertices=f.buffer(&geometry,sizeof(geometry));
            receiver=f.receiver(draw,f.projection,hdr);REQUIRE(receiver);stamp_stencil();
            base.gbuffer=local.gbuffer=projector.gbuffer=receiver.get();
            const float cx=((TW/2+.5f)/TW*2.f-1.f)*distance/f.projection[0];
            const float cy=((TH/2+.5f)/TH*2.f-1.f)*distance/f.projection[5];
            pack.ref_sphere[1][0]=layout==4?cx:100.f;pack.ref_sphere[1][1]=cy;
            pack.ref_sphere[1][2]=-10.f;pack.ref_sphere[1][3]=2.f;pack.ref_params[1][3]=8.f;
            pack.ref_sphere[2][0]=cx;pack.ref_sphere[2][1]=cy;
            pack.ref_sphere[2][2]=-10.f;pack.ref_sphere[2][3]=1.f;pack.ref_params[2][3]=9.f;
            pack.ref_index[2][3]=-1;
            pack.ref_box[2][0]=pack.ref_box[2][5]=10000.f;
            pack.ref_box[2][10]=1.f/1.0005f;pack.ref_box[2][12]=-cx*10000.f;
            pack.ref_box[2][13]=-cy*10000.f;pack.ref_box[2][14]=10.f/1.0005f;pack.ref_box[2][15]=1.f;
            pack.ref_sphere[remote][2]=-20.f;pack.ref_params[remote][3]=19.9f;
        }
        unsigned cursor=0;
        for(unsigned index=1;index<count;++index)
        {
            pack.ref_index[index][1]=cursor/4;unsigned entries=0;
            for(unsigned other=1;other<count;++other)
                if(other!=index&&index!=remote&&other!=remote)
                {pack.ref_neighbor[cursor+entries]=other;++entries;}
            if(entries)pack.ref_index[index][2]=entries;else pack.ref_index[index][1]=-1;
            cursor=(cursor+entries+3u)&~3u;
        }
        for(auto& bucket:pack.ref_bucket)bucket[0]=1;
        if(layout==3) // missing reciprocal neighbor must decline the entire fast path
            pack.ref_index[1][2]=1;
        f.data->beginFrame(++f.data_world);
        const auto off=render(false);
        const auto before_on=f.data->stats();
        const auto on=render(true);
        const auto after_on=f.data->stats();
        const auto off_again=render(false);
        CHECK(off.color==off_again.color);CHECK(off.depth==on.depth);CHECK(off.depth==off_again.depth);
        CHECK(off.stencil==on.stencil);CHECK(off.stencil==off_again.stencil);
        CHECK(std::all_of(off.stencil.begin(),off.stencil.end(),[](std::uint8_t value){return value==0x5a;}));
        REQUIRE(base_pso(off)!=0);REQUIRE(base_pso(on)!=0);
        const bool admitted=layout<2||layout>=4;
        CHECK(after_on.direct_probe_requests==before_on.direct_probe_requests+1);
        CHECK(after_on.direct_probe_admissions==before_on.direct_probe_admissions+unsigned(admitted));
        if(!admitted)
        {
            const auto reason=layout==2?ALMetalProbeDirectWalkReason::overlap_limit:ALMetalProbeDirectWalkReason::neighbor_missing;
            const auto index=static_cast<std::size_t>(reason);
            CHECK(after_on.direct_probe_declines[index]==before_on.direct_probe_declines[index]+1);
        }
        CHECK((base_pso(off)!=base_pso(on))==admitted);
        CHECK(used_kernel(on,"almetal_world_probe_candidate_tiles_tight")==admitted);
        if(!admitted)CHECK(on.color==off.color);
        else
        {
            // A different addition order may round by one stored half step;
            // inspect unclamped linear HDR, retaining bright values above one.
            bool nonzero=false;
            for(unsigned pixel=0;pixel<on.color.size();++pixel)for(unsigned channel=0;channel<3;++channel)
            {
                __fp16 a,b;std::memcpy(&a,&on.color[pixel][channel],2);std::memcpy(&b,&off.color[pixel][channel],2);
                REQUIRE(std::isfinite(float(a)));REQUIRE(std::isfinite(float(b)));
                REQUIRE(a>=0);REQUIRE(b>=0);
                CHECK(std::abs(int(on.color[pixel][channel])-int(off.color[pixel][channel]))<=1);
                nonzero|=b>__fp16(.01f);
            }
            CHECK(nonzero);
            for(unsigned pixel=0;pixel<on.color.size();++pixel)CHECK(on.color[pixel][3]==off.color[pixel][3]);
        }
        if(layout==1)
        {
            constexpr unsigned witness_x=8,witness_y=TH/2,witness=witness_y*TW+witness_x;
            const auto mapping=alMetalCertifyBaseProbeMapping(f.projection,f.inverse,reverse,TW,TH);
            REQUIRE(mapping.certified);
            ALMetalProbeCandidateTight tight;
            REQUIRE(alMetalBuildProbeCandidateTight(pack,f.inverse,mapping.pixel_guard,tight)==ALMetalProbeDirectWalkReason::admitted);
            ALMetalProbeCandidateView view;view.width=TW;view.height=TH;
            view.raster_mapping_certified=true;view.pixel_guard=mapping.pixel_guard;
            std::copy(f.projection.begin(),f.projection.end(),view.projection);
            std::array<ALMetalProbeCandidateSphere,256> spheres{};
            for(unsigned index=0;index<count;++index)
            {
                std::copy_n(pack.ref_sphere[index],4,spheres[index].center_radius);
                spheres[index].priority=pack.ref_index[index][3];
            }
            const auto packet=alMetalBuildProbeCandidates(spheres,pack.config[0],view);
            REQUIRE(packet.config[3]==1);
            ALMetalComputePipelineDescriptor kernel_descriptor;
            kernel_descriptor.library=library.get();kernel_descriptor.function="almetal_world_probe_candidate_tiles_tight";
            kernel_descriptor.label="Mixed main receiver automatic tile witness";
            auto kernel=ALMetalComputePipeline::create(*f.device,kernel_descriptor,&f.error);INFO(f.error);REQUIRE(kernel);
            const std::array<std::uint32_t,4> grid{(TW+15)/16,(TH+15)/16,TW,TH};
            const auto* packet_buffer=f.buffer(&packet,sizeof(packet));
            const auto* tight_buffer=f.buffer(&tight,sizeof(tight));
            std::vector<std::uint32_t> masks(grid[0]*grid[1]*8);
            ALMetalBufferDescriptor mask_descriptor;mask_descriptor.length=masks.size()*sizeof(masks[0]);
            mask_descriptor.storage=ALMetalStorageMode::shared;
            auto mask_buffer=ALMetalBuffer::create(*f.device,mask_descriptor,&f.error);REQUIRE(mask_buffer);
            auto command=f.device->makeCommandBuffer("Mixed main automatic tile witness",&f.error);REQUIRE(command);
            auto encoder=ALMetalComputeEncoder::begin(*command,"Mixed main automatic tile witness",&f.error);REQUIRE(encoder);
            REQUIRE(encoder->setPipeline(*kernel,&f.error));
            REQUIRE(encoder->setBuffer(0,*packet_buffer,0,&f.error));
            REQUIRE(encoder->setBuffer(1,*mask_buffer,0,&f.error));
            REQUIRE(encoder->setBytes(2,grid.data(),sizeof(grid),&f.error));
            REQUIRE(encoder->setBuffer(3,*tight_buffer,0,&f.error));
            REQUIRE(encoder->dispatch(grid[0],grid[1],1,8,1,1,&f.error));
            REQUIRE(encoder->end(&f.error));REQUIRE(command->commitAndWait(&f.error));
            REQUIRE(mask_buffer->read(0,masks.data(),mask_descriptor.length,&f.error));
            const auto word=(witness_y/16*grid[0]+witness_x/16)*8;
            REQUIRE((masks[word]&1u)==0); // Generic FC11 must recurse to automatic evaluation here.
            REQUIRE((masks[word]&2u)!=0); // A local automatic probe is present, in addition to default0.

            float depth;std::memcpy(&depth,&on.depth[witness],sizeof(depth));
            const float q[4]{(witness_x+.5f)/TW*2.f-1.f,(witness_y+.5f)/TH*2.f-1.f,
                reverse?depth:depth*2.f-1.f,1.f};
            float eye[4]{};
            for(unsigned row=0;row<4;++row)for(unsigned column=0;column<4;++column)
                eye[row]=std::fma(f.inverse[column*4+row],q[column],eye[row]);
            float square=0;
            for(unsigned row=0;row<3;++row)
            {
                const float delta=eye[row]/std::max(eye[3],.000001f)-pack.ref_sphere[1][row];
                square=std::fma(delta,delta,square);
            }
            REQUIRE(square<pack.ref_sphere[1][3]*pack.ref_sphere[1][3]);

            // A valid bound history requires config[1]==1. Zero iterations is
            // the supported no-hit control: keep that readiness certificate,
            // the main SSR owner and specialized PSO while preventing SSR
            // from replacing probe gloss in every material/depth cell.
            const auto saved_iterations=ssr.constants.trace[0];ssr.constants.trace[0]=0.f;
            const auto local_light=render(true);
            const auto saved_scale=pack.ref_params[1][1];pack.ref_params[1][1]=0.f;
            const auto local_dark=render(true);
            pack.ref_params[1][1]=saved_scale;ssr.constants.trace[0]=saved_iterations;
            CHECK(base_pso(local_light)==base_pso(on));CHECK(base_pso(local_dark)==base_pso(on));
            bool local_contribution=false;
            for(unsigned channel=0;channel<3;++channel)
            {
                __fp16 lit,dark;std::memcpy(&lit,&local_light.color[witness][channel],2);
                std::memcpy(&dark,&local_dark.color[witness][channel],2);
                REQUIRE(std::isfinite(float(lit)));REQUIRE(std::isfinite(float(dark)));
                local_contribution|=float(lit)>float(dark)+.0001f;
            }
            CHECK(local_contribution);
            CHECK(local_light.depth==local_dark.depth);CHECK(local_light.stencil==local_dark.stencil);
        }
    }
}
