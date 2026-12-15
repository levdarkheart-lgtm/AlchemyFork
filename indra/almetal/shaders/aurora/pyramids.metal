// GENERATED from Aurora ee458fbf1d95e98c5b3a55c0027a523bb28d7e7f + scoped PR6141 e5b5a8bc7f95410e826e55721b830fb8879beae3 / pinned Naga 6c13013.
// FidelityFX SDK 1.1.4 / MIT: see tools/metal/aurora-evaluation/vendor/aurora/NOTICE.md.
// language: metal4.0
#include <metal_stdlib>
#include <simd/simd.h>

using metal::uint;

struct FsrParams {
    metal::float4x4 motion_reproj;
    metal::int2 render_size;
    metal::int2 prev_render_size;
    metal::int2 upscale_size;
    metal::int2 prev_upscale_size;
    metal::int2 max_render_size;
    metal::int2 max_upscale_size;
    metal::float4 device_to_view;
    metal::float2 jitter;
    metal::float2 prev_jitter;
    metal::float2 downscale;
    float jitter_sequence_length;
    float delta_pre_exposure;
    float frame_index;
    float velocity_factor;
    float accumulation_added_per_frame;
    float min_disocclusion_accumulation;
    float exposure;
    float rcas;
    float view_to_meters;
    float motion_on;
    float reactive_on;
    float composition_on;
    float pad1_;
    float pad2_;
};
struct VsOut {
    metal::float4 clip;
};
struct Bilinear {
    metal::int2 base;
    char _pad1[8];
    metal::float4 weights;
};
struct type_10 {
    metal::int2 inner[4];
};
struct RectificationBox {
    metal::float3 center;
    metal::float3 vec_;
    metal::float3 aabb_min;
    metal::packed_float3 aabb_max;
    float center_weight;
};
struct LumaSet {
    float s0_;
    float s1_;
    float s2_;
    float s3_;
    float s4_;
};
struct Walk {
    float min_diff;
    int a;
    int b;
};
constant float FP16_MIN = 0.000061;
constant float FP16_MAX = 65504.0;
constant float EPSILON = 0.000061;
constant float TONEMAP_EPSILON = 0.000061;
constant float FP32_MAX = 340282350000000000000000000000000000000.0;
constant float FP32_MIN = 0.000000000000000000000000000000000000011754944;
constant float RECONSTRUCTED_DEPTH_BILINEAR_WEIGHT_THRESHOLD = 0.00061;
constant float UPSAMPLE_LANCZOS_WEIGHT_SCALE = 0.0625;
constant float AVERAGE_LANCZOS_WEIGHT_PER_FRAME = 0.04625;
constant float LOCK_THRESHOLD = 1.0;
constant float LOCK_MAX = 2.0;
constant int REACTIVE = 0;
constant int DISOCCLUSION = 1;
constant int SHADING_CHANGE = 2;
constant int ACCUMULATION = 3;
constant type_10 BILINEAR_OFFSETS = type_10 {{metal::int2(0, 0), metal::int2(1, 0), metal::int2(0, 1), metal::int2(1, 1)}};
constant float REACTIVE_SCALE = 1.0;
constant float REACTIVE_THRESHOLD = 0.2;
constant float REACTIVE_BINARY_VALUE = 0.9;

metal::int2 naga_f2i32(metal::float2 value) {
    return static_cast<metal::int2>(metal::clamp(value, -2147483600.0, 2147483500.0));
}

metal::int2 px_of(
    VsOut in_5
) {
    return naga_f2i32(in_5.clip.xy);
}

float sat(
    float x
) {
    return (x != x) ? 0.0 : metal::clamp(x, 0.0, 1.0);
}

metal::float3 sat3_(
    metal::float3 v
) {
    float _e2 = sat(v.x);
    float _e4 = sat(v.y);
    float _e6 = sat(v.z);
    return metal::float3(_e2, _e4, _e6);
}

metal::float2 render_size(
    constant FsrParams& fsr
) {
    metal::int2 _e2 = fsr.render_size;
    return static_cast<metal::float2>(_e2);
}

metal::int2 shading_change_render_size(
    constant FsrParams& fsr
) {
    metal::int2 _e2 = fsr.render_size;
    return naga_f2i32(static_cast<metal::float2>(_e2) * 0.5);
}

metal::int2 shading_change_max_render_size(
    constant FsrParams& fsr
) {
    metal::int2 _e2 = fsr.max_render_size;
    return naga_f2i32(static_cast<metal::float2>(_e2) * 0.5);
}

float reconstructed_depth_mv_px_threshold(
    float nearest_depth_in_meters
) {
    float _e3 = sat(nearest_depth_in_meters / 100.0);
    return metal::mix(0.25, 0.75, _e3);
}

float get_4k_velocity(
    metal::float2 mv
) {
    return metal::length(mv * metal::float2(3840.0, 2160.0));
}

float min_divided_by_max_or(
    float v0_,
    float v1_,
    float on_zero
) {
    float m = metal::max(v0_, v1_);
    return (m != 0.0) ? (metal::min(v0_, v1_) / m) : on_zero;
}

float min_divided_by_max(
    float v0_1,
    float v1_1
) {
    float _e3 = min_divided_by_max_or(v0_1, v1_1, 0.0);
    return _e3;
}

metal::float3 ycocg_to_rgb(
    metal::float3 c
) {
    return metal::float3((c.x + c.y) - c.z, c.x + c.z, (c.x - c.y) - c.z);
}

metal::float3 rgb_to_ycocg(
    metal::float3 c_1
) {
    return metal::float3(((0.25 * c_1.x) + (0.5 * c_1.y)) + (0.25 * c_1.z), (0.5 * c_1.x) - (0.5 * c_1.z), ((-0.25 * c_1.x) + (0.5 * c_1.y)) - (0.25 * c_1.z));
}

float rgb_to_luma(
    metal::float3 c_2
) {
    return metal::dot(c_2, metal::float3(0.2126, 0.7152, 0.0722));
}

metal::float3 tonemap(
    metal::float3 c_3
) {
    return c_3 / metal::float3(metal::max(metal::max(0.0, c_3.x), metal::max(c_3.y, c_3.z)) + 1.0);
}

metal::float3 inverse_tonemap(
    metal::float3 c_4
) {
    return c_4 / metal::float3(metal::max(TONEMAP_EPSILON, 1.0 - metal::max(c_4.x, metal::max(c_4.y, c_4.z))));
}

bool is_uv_inside(
    metal::float2 uv
) {
    bool local = {};
    bool local_1 = {};
    bool local_2 = {};
    if (uv.x >= 0.0) {
        local = uv.x <= 1.0;
    } else {
        local = false;
    }
    bool _e10 = local;
    if (_e10) {
        local_1 = uv.y >= 0.0;
    } else {
        local_1 = false;
    }
    bool _e17 = local_1;
    if (_e17) {
        local_2 = uv.y <= 1.0;
    } else {
        local_2 = false;
    }
    bool _e24 = local_2;
    return _e24;
}

metal::int2 clamp_load(
    metal::int2 p,
    metal::int2 offset,
    metal::int2 size
) {
    return metal::clamp(as_type<metal::int2>(as_type<metal::uint2>(p) + as_type<metal::uint2>(offset)), metal::int2(0), as_type<metal::int2>(as_type<metal::uint2>(size) - as_type<metal::uint2>(metal::int2(1))));
}

metal::float2 clamp_uv(
    metal::float2 uv_1,
    metal::int2 texture_size,
    metal::int2 resource_size
) {
    metal::float2 location = uv_1 * static_cast<metal::float2>(texture_size);
    metal::float2 clamped = metal::max(metal::float2(0.5), metal::min(location, static_cast<metal::float2>(texture_size) - metal::float2(0.5)));
    return clamped / static_cast<metal::float2>(resource_size);
}

bool is_on_screen(
    metal::int2 p_1,
    metal::int2 size_1
) {
    return metal::all(static_cast<metal::uint2>(p_1) < static_cast<metal::uint2>(size_1));
}

metal::int2 compute_hr_pos_from_lr_pos(
    metal::int2 lr,
    constant FsrParams& fsr
) {
    metal::float2 _e7 = fsr.jitter;
    metal::float2 jittered = (static_cast<metal::float2>(lr) + metal::float2(0.5)) - _e7;
    metal::float2 _e9 = render_size(fsr);
    metal::int2 _e13 = fsr.upscale_size;
    metal::float2 in_hr = (jittered / _e9) * static_cast<metal::float2>(_e13);
    return naga_f2i32(metal::floor(in_hr));
}

float view_space_depth(
    float device_depth,
    constant FsrParams& fsr
) {
    float _e4 = fsr.device_to_view.y;
    float _e8 = fsr.device_to_view.x;
    return _e4 / (device_depth - _e8);
}

float view_space_depth_in_meters(
    float device_depth_1,
    constant FsrParams& fsr
) {
    float _e1 = view_space_depth(device_depth_1, fsr);
    float _e4 = fsr.view_to_meters;
    return _e1 * _e4;
}

Bilinear bilinear_data(
    metal::float2 uv_2,
    metal::int2 size_2
) {
    Bilinear b = {};
    metal::float2 p_3 = (uv_2 * static_cast<metal::float2>(size_2)) - metal::float2(0.5);
    metal::float2 f = metal::fract(p_3);
    b.base = naga_f2i32(metal::floor(p_3));
    b.weights = metal::float4((1.0 - f.x) * (1.0 - f.y), f.x * (1.0 - f.y), (1.0 - f.x) * f.y, f.x * f.y);
    Bilinear _e34 = b;
    return _e34;
}

float lanczos2_no_clamp(
    float x_1
) {
    if (metal::abs(x_1) < EPSILON) {
        return 1.0;
    }
    return (metal::sin(3.1415927 * x_1) / (3.1415927 * x_1)) * (metal::sin((0.5 * 3.1415927) * x_1) / ((0.5 * 3.1415927) * x_1));
}

float lanczos2_(
    float x_2
) {
    float _e4 = lanczos2_no_clamp(metal::min(metal::abs(x_2), 2.0));
    return _e4;
}

float lanczos2_approx_sq(
    float x2_in
) {
    float x2_ = metal::min(x2_in, 4.0);
    float a = (0.4 * x2_) - 1.0;
    float b_3 = (0.25 * x2_) - 1.0;
    return (((1.5625 * a) * a) - 0.5625) * (b_3 * b_3);
}

void box_add_sample(
    bool initial,
    thread RectificationBox& b_1,
    metal::float3 c_5,
    float w
) {
    metal::float3 weighted = c_5 * w;
    if (initial) {
        b_1.aabb_min = c_5;
        b_1.aabb_max = c_5;
        b_1.center = weighted;
        b_1.vec_ = c_5 * weighted;
        b_1.center_weight = w;
        return;
    } else {
        metal::float3 _e13 = b_1.aabb_min;
        b_1.aabb_min = metal::min(_e13, c_5);
        metal::float3 _e17 = b_1.aabb_max;
        b_1.aabb_max = metal::max(_e17, c_5);
        metal::float3 _e20 = b_1.center;
        b_1.center = _e20 + weighted;
        metal::float3 _e23 = b_1.vec_;
        b_1.vec_ = _e23 + (c_5 * weighted);
        float _e27 = b_1.center_weight;
        b_1.center_weight = _e27 + w;
        return;
    }
}

void box_compute_variance(
    thread RectificationBox& b_2
) {
    float _e2 = b_2.center_weight;
    float _e4 = b_2.center_weight;
    float w_3 = (metal::abs(_e4) > FP32_MIN) ? _e2 : 1.0;
    b_2.center_weight = w_3;
    metal::float3 _e12 = b_2.center;
    b_2.center = _e12 / metal::float3(w_3);
    metal::float3 _e16 = b_2.vec_;
    b_2.vec_ = _e16 / metal::float3(w_3);
    metal::float3 _e21 = b_2.vec_;
    metal::float3 _e23 = b_2.center;
    metal::float3 _e25 = b_2.center;
    b_2.vec_ = metal::sqrt(metal::abs(_e21 - (_e23 * _e25)));
    return;
}

metal::float3 safe_color(
    metal::float3 c_6
) {
    return metal::select(metal::min(c_6, metal::float3(65504.0)), metal::float3(0.0), c_6 != c_6);
}

LumaSet sort_set(
    LumaSet s
) {
    float a0_ = metal::min(s.s0_, s.s3_);
    float d0_ = metal::max(s.s0_, s.s3_);
    float b0_ = metal::min(s.s1_, s.s4_);
    float e0_ = metal::max(s.s1_, s.s4_);
    float a1_ = metal::min(a0_, s.s2_);
    float c0_ = metal::max(a0_, s.s2_);
    float b1_ = metal::min(b0_, d0_);
    float d1_ = metal::max(b0_, d0_);
    float a2_ = metal::min(a1_, b1_);
    float b2_ = metal::max(a1_, b1_);
    float c1_ = metal::min(c0_, e0_);
    float e1_ = metal::max(c0_, e0_);
    float b3_ = metal::min(b2_, c1_);
    float c2_ = metal::max(b2_, c1_);
    float d2_ = metal::min(d1_, e1_);
    float e2_ = metal::max(d1_, e1_);
    float c3_ = metal::min(c2_, d2_);
    float d3_ = metal::max(c2_, d2_);
    return LumaSet {a2_, b3_, c3_, d3_, e2_};
}

float set_sample(
    LumaSet s_1,
    int i
) {
    return (i >= 4) ? s_1.s4_ : ((i == 3) ? s_1.s3_ : ((i == 2) ? s_1.s2_ : ((i == 1) ? s_1.s1_ : s_1.s0_)));
}

Walk walk_sets(
    Walk w_1,
    LumaSet set0_,
    LumaSet set1_
) {
    Walk o_1 = {};
    float diff = {};
    o_1 = w_1;
    if (w_1.min_diff < FP16_MAX) {
        float _e8 = set_sample(set0_, w_1.a);
        float _e10 = set_sample(set1_, w_1.b);
        diff = _e8 - _e10;
        float _e13 = diff;
        if (metal::abs(_e13) > FP16_MIN) {
            float _e17 = diff;
            float _e19 = min_divided_by_max(_e8, _e10);
            diff = metal::sign(_e17) * (1.0 - _e19);
            float _e25 = diff;
            float _e26 = diff;
            o_1.min_diff = (metal::abs(_e26) < metal::abs(w_1.min_diff)) ? _e25 : w_1.min_diff;
            o_1.a = as_type<int>(as_type<uint>(w_1.a) + as_type<uint>(static_cast<int>(_e8 < _e10)));
            int _e40 = o_1.a;
            float _e41 = set_sample(set0_, _e40);
            o_1.b = as_type<int>(as_type<uint>(w_1.b) + as_type<uint>(static_cast<int>(_e41 >= _e10)));
        } else {
            o_1.min_diff = FP16_MAX;
        }
    }
    Walk _e47 = o_1;
    return _e47;
}

float minimum_difference(
    LumaSet set0_in,
    LumaSet set1_in
) {
    Walk w_2 = Walk {65503.0, 0, 0};
    LumaSet _e2 = sort_set(set0_in);
    LumaSet _e3 = sort_set(set1_in);
    float fmax = metal::min(_e2.s4_, _e3.s4_);
    if (fmax > FP32_MIN) {
        Walk _e14 = w_2;
        Walk _e15 = walk_sets(_e14, _e2, _e3);
        w_2 = _e15;
        Walk _e16 = w_2;
        Walk _e17 = walk_sets(_e16, _e2, _e3);
        w_2 = _e17;
        Walk _e18 = w_2;
        Walk _e19 = walk_sets(_e18, _e2, _e3);
        w_2 = _e19;
        Walk _e20 = w_2;
        Walk _e21 = walk_sets(_e20, _e2, _e3);
        w_2 = _e21;
        Walk _e22 = w_2;
        Walk _e23 = walk_sets(_e22, _e2, _e3);
        w_2 = _e23;
    }
    float _e25 = w_2.min_diff;
    float _e27 = w_2.min_diff;
    return _e25 * static_cast<float>(_e27 < 65503.0);
}

float current_luma(
    metal::int2 base,
    int x_3,
    int y,
    constant FsrParams& fsr,
    metal::texture2d<float, metal::access::sample> src0_
) {
    metal::int2 _e6 = fsr.render_size;
    metal::int2 _e7 = clamp_load(base, metal::int2(x_3, y), _e6);
    uint clamped_lod_e10 = metal::min(uint(0), src0_.get_num_mip_levels() - 1);
    metal::float4 _e10 = src0_.read(metal::min(metal::uint2(_e7), metal::uint2(src0_.get_width(clamped_lod_e10), src0_.get_height(clamped_lod_e10)) - 1), clamped_lod_e10);
    float _e14 = fsr.exposure;
    return metal::max(_e10.x * _e14, EPSILON);
}

float previous_luma(
    metal::int2 base_1,
    int x_4,
    int y_1,
    constant FsrParams& fsr,
    metal::texture2d<float, metal::access::sample> src1_
) {
    metal::int2 _e6 = fsr.prev_render_size;
    metal::int2 _e7 = clamp_load(base_1, metal::int2(x_4, y_1), _e6);
    uint clamped_lod_e10 = metal::min(uint(0), src1_.get_num_mip_levels() - 1);
    metal::float4 _e10 = src1_.read(metal::min(metal::uint2(_e7), metal::uint2(src1_.get_width(clamped_lod_e10), src1_.get_height(clamped_lod_e10)) - 1), clamped_lod_e10);
    float _e14 = fsr.delta_pre_exposure;
    float _e18 = fsr.exposure;
    return metal::max((_e10.x * _e14) * _e18, EPSILON);
}

float luma_difference(
    metal::int2 p_2,
    metal::float2 uv_3,
    metal::float2 mv_1,
    constant FsrParams& fsr,
    metal::texture2d<float, metal::access::sample> src0_,
    metal::texture2d<float, metal::access::sample> src1_
) {
    metal::float2 _e5 = fsr.jitter;
    metal::float2 _e6 = render_size(fsr);
    metal::float2 _e9 = render_size(fsr);
    metal::int2 c_7 = naga_f2i32(metal::floor((uv_3 + (_e5 / _e6)) * _e9));
    float _e15 = current_luma(c_7, 0, 0, fsr, src0_);
    float _e18 = current_luma(c_7, -1, 0, fsr, src0_);
    float _e21 = current_luma(c_7, 1, 0, fsr, src0_);
    float _e24 = current_luma(c_7, 0, -1, fsr, src0_);
    float _e27 = current_luma(c_7, 0, 1, fsr, src0_);
    LumaSet current = LumaSet {_e15, _e18, _e21, _e24, _e27};
    metal::int2 _e31 = fsr.prev_render_size;
    metal::float2 prev_size = static_cast<metal::float2>(_e31);
    metal::float2 _e35 = fsr.prev_jitter;
    metal::float2 reprojected = (uv_3 + (_e35 / prev_size)) + mv_1;
    bool _e39 = is_uv_inside(reprojected);
    if (!(_e39)) {
        return 0.0;
    }
    metal::int2 q_1 = naga_f2i32(metal::floor(reprojected * prev_size));
    float _e47 = previous_luma(q_1, 0, 0, fsr, src1_);
    float _e50 = previous_luma(q_1, -1, 0, fsr, src1_);
    float _e53 = previous_luma(q_1, 1, 0, fsr, src1_);
    float _e56 = previous_luma(q_1, 0, -1, fsr, src1_);
    float _e59 = previous_luma(q_1, 0, 1, fsr, src1_);
    LumaSet previous = LumaSet {_e47, _e50, _e53, _e56, _e59};
    float _e61 = minimum_difference(current, previous);
    return _e61;
}

metal::float2 shading_change_at(
    metal::int2 q,
    constant FsrParams& fsr,
    metal::texture2d<float, metal::access::sample> src0_,
    metal::texture2d<float, metal::access::sample> src1_,
    metal::texture2d<float, metal::access::sample> src2_
) {
    uint clamped_lod_e3 = metal::min(uint(0), src2_.get_num_mip_levels() - 1);
    metal::float4 _e3 = src2_.read(metal::min(metal::uint2(q), metal::uint2(src2_.get_width(clamped_lod_e3), src2_.get_height(clamped_lod_e3)) - 1), clamped_lod_e3);
    metal::float2 mv_2 = _e3.xy;
    metal::float2 _e9 = render_size(fsr);
    metal::float2 uv_4 = (static_cast<metal::float2>(q) + metal::float2(0.5)) / _e9;
    float _e11 = luma_difference(q, uv_4, mv_2, fsr, src0_, src1_);
    return metal::float2(_e11, (_e11 != 0.0) ? metal::sign(_e11) : 0.0);
}

float shading_change_level(
    float change_1,
    metal::float2 mip_uv,
    float level,
    metal::sampler lin,
    metal::texture2d<float, metal::access::sample> src0_
) {
    metal::float4 _e5 = src0_.sample(lin, mip_uv, metal::level(level));
    metal::float2 s_2 = _e5.xy;
    float v_1 = metal::abs(s_2.x * s_2.y);
    return (v_1 > 0.0) ? metal::max(change_1, v_1) : change_1;
}

struct vs_fsrInput {
};
struct vs_fsrOutput {
    metal::float4 clip [[position]];
};
vertex vs_fsrOutput vs_fsr(
  uint vi [[vertex_id]]
) {
    VsOut o = {};
    float x_5 = static_cast<float>((vi << 1u) & 2u);
    float y_2 = static_cast<float>(vi & 2u);
    o.clip = metal::float4((x_5 * 2.0) - 1.0, (y_2 * 2.0) - 1.0, 0.0, 1.0);
    VsOut _e22 = o;
    const auto _tmp = _e22;
    return vs_fsrOutput { _tmp.clip };
}


struct fs_farthest_depth_mip1_Input {
};
struct fs_farthest_depth_mip1_Output {
    metal::float4 member_1 [[color(0)]];
};
fragment fs_farthest_depth_mip1_Output fs_farthest_depth_mip1_(
  metal::float4 clip [[position]]
, constant FsrParams& fsr [[buffer(0)]]
, metal::texture2d<float, metal::access::sample> src0_ [[texture(2)]]
) {
    const VsOut in = { clip };
    float sum = 0.0;
    metal::int2 _e1 = px_of(in);
    metal::int2 p_4 = as_type<metal::int2>(as_type<metal::uint2>(_e1) * as_type<uint>(2));
    float _e6 = sum;
    metal::int2 _e13 = fsr.render_size;
    metal::int2 _e14 = clamp_load(p_4, metal::int2(0, 0), _e13);
    uint clamped_lod_e16 = metal::min(uint(0), src0_.get_num_mip_levels() - 1);
    metal::float4 _e16 = src0_.read(metal::min(metal::uint2(_e14), metal::uint2(src0_.get_width(clamped_lod_e16), src0_.get_height(clamped_lod_e16)) - 1), clamped_lod_e16);
    sum = _e6 + _e16.x;
    float _e19 = sum;
    metal::int2 _e26 = fsr.render_size;
    metal::int2 _e27 = clamp_load(p_4, metal::int2(1, 0), _e26);
    uint clamped_lod_e29 = metal::min(uint(0), src0_.get_num_mip_levels() - 1);
    metal::float4 _e29 = src0_.read(metal::min(metal::uint2(_e27), metal::uint2(src0_.get_width(clamped_lod_e29), src0_.get_height(clamped_lod_e29)) - 1), clamped_lod_e29);
    sum = _e19 + _e29.x;
    float _e32 = sum;
    metal::int2 _e39 = fsr.render_size;
    metal::int2 _e40 = clamp_load(p_4, metal::int2(0, 1), _e39);
    uint clamped_lod_e42 = metal::min(uint(0), src0_.get_num_mip_levels() - 1);
    metal::float4 _e42 = src0_.read(metal::min(metal::uint2(_e40), metal::uint2(src0_.get_width(clamped_lod_e42), src0_.get_height(clamped_lod_e42)) - 1), clamped_lod_e42);
    sum = _e32 + _e42.x;
    float _e45 = sum;
    metal::int2 _e52 = fsr.render_size;
    metal::int2 _e53 = clamp_load(p_4, metal::int2(1, 1), _e52);
    uint clamped_lod_e55 = metal::min(uint(0), src0_.get_num_mip_levels() - 1);
    metal::float4 _e55 = src0_.read(metal::min(metal::uint2(_e53), metal::uint2(src0_.get_width(clamped_lod_e55), src0_.get_height(clamped_lod_e55)) - 1), clamped_lod_e55);
    sum = _e45 + _e55.x;
    float _e58 = sum;
    return fs_farthest_depth_mip1_Output { metal::float4(_e58 * 0.25, 0.0, 0.0, 0.0) };
}


struct fs_shading_change_mip0_Input {
};
struct fs_shading_change_mip0_Output {
    metal::float4 member_2 [[color(0)]];
};
fragment fs_shading_change_mip0_Output fs_shading_change_mip0_(
  metal::float4 clip_1 [[position]]
, constant FsrParams& fsr [[buffer(0)]]
, metal::texture2d<float, metal::access::sample> src0_ [[texture(2)]]
, metal::texture2d<float, metal::access::sample> src1_ [[texture(3)]]
, metal::texture2d<float, metal::access::sample> src2_ [[texture(4)]]
) {
    const VsOut in_1 = { clip_1 };
    metal::float2 sum_1 = metal::float2(0.0);
    metal::int2 _e1 = px_of(in_1);
    metal::int2 p_5 = as_type<metal::int2>(as_type<metal::uint2>(_e1) * as_type<uint>(2));
    metal::float2 _e7 = sum_1;
    metal::int2 _e13 = fsr.render_size;
    metal::int2 _e14 = clamp_load(p_5, metal::int2(0, 0), _e13);
    metal::float2 _e15 = shading_change_at(_e14, fsr, src0_, src1_, src2_);
    sum_1 = _e7 + _e15;
    metal::float2 _e17 = sum_1;
    metal::int2 _e23 = fsr.render_size;
    metal::int2 _e24 = clamp_load(p_5, metal::int2(1, 0), _e23);
    metal::float2 _e25 = shading_change_at(_e24, fsr, src0_, src1_, src2_);
    sum_1 = _e17 + _e25;
    metal::float2 _e27 = sum_1;
    metal::int2 _e33 = fsr.render_size;
    metal::int2 _e34 = clamp_load(p_5, metal::int2(0, 1), _e33);
    metal::float2 _e35 = shading_change_at(_e34, fsr, src0_, src1_, src2_);
    sum_1 = _e27 + _e35;
    metal::float2 _e37 = sum_1;
    metal::int2 _e43 = fsr.render_size;
    metal::int2 _e44 = clamp_load(p_5, metal::int2(1, 1), _e43);
    metal::float2 _e45 = shading_change_at(_e44, fsr, src0_, src1_, src2_);
    sum_1 = _e37 + _e45;
    metal::float2 _e47 = sum_1;
    return fs_shading_change_mip0_Output { metal::float4(_e47 * 0.25, 0.0, 0.0) };
}


struct fs_downsampleInput {
};
struct fs_downsampleOutput {
    metal::float4 member_3 [[color(0)]];
};
fragment fs_downsampleOutput fs_downsample(
  metal::float4 clip_2 [[position]]
, metal::texture2d<float, metal::access::sample> src0_ [[texture(2)]]
) {
    const VsOut in_2 = { clip_2 };
    metal::float2 sum_2 = metal::float2(0.0);
    metal::int2 size_3 = static_cast<metal::int2>(metal::uint2(src0_.get_width(), src0_.get_height()));
    metal::int2 _e4 = px_of(in_2);
    metal::int2 p_6 = as_type<metal::int2>(as_type<metal::uint2>(_e4) * as_type<uint>(2));
    metal::float2 _e10 = sum_2;
    metal::int2 _e15 = clamp_load(p_6, metal::int2(0, 0), size_3);
    uint clamped_lod_e17 = metal::min(uint(0), src0_.get_num_mip_levels() - 1);
    metal::float4 _e17 = src0_.read(metal::min(metal::uint2(_e15), metal::uint2(src0_.get_width(clamped_lod_e17), src0_.get_height(clamped_lod_e17)) - 1), clamped_lod_e17);
    sum_2 = _e10 + _e17.xy;
    metal::float2 _e20 = sum_2;
    metal::int2 _e25 = clamp_load(p_6, metal::int2(1, 0), size_3);
    uint clamped_lod_e27 = metal::min(uint(0), src0_.get_num_mip_levels() - 1);
    metal::float4 _e27 = src0_.read(metal::min(metal::uint2(_e25), metal::uint2(src0_.get_width(clamped_lod_e27), src0_.get_height(clamped_lod_e27)) - 1), clamped_lod_e27);
    sum_2 = _e20 + _e27.xy;
    metal::float2 _e30 = sum_2;
    metal::int2 _e35 = clamp_load(p_6, metal::int2(0, 1), size_3);
    uint clamped_lod_e37 = metal::min(uint(0), src0_.get_num_mip_levels() - 1);
    metal::float4 _e37 = src0_.read(metal::min(metal::uint2(_e35), metal::uint2(src0_.get_width(clamped_lod_e37), src0_.get_height(clamped_lod_e37)) - 1), clamped_lod_e37);
    sum_2 = _e30 + _e37.xy;
    metal::float2 _e40 = sum_2;
    metal::int2 _e45 = clamp_load(p_6, metal::int2(1, 1), size_3);
    uint clamped_lod_e47 = metal::min(uint(0), src0_.get_num_mip_levels() - 1);
    metal::float4 _e47 = src0_.read(metal::min(metal::uint2(_e45), metal::uint2(src0_.get_width(clamped_lod_e47), src0_.get_height(clamped_lod_e47)) - 1), clamped_lod_e47);
    sum_2 = _e40 + _e47.xy;
    metal::float2 _e50 = sum_2;
    return fs_downsampleOutput { metal::float4(_e50 * 0.25, 0.0, 0.0) };
}


struct fs_shading_changeInput {
};
struct fs_shading_changeOutput {
    metal::float4 member_4 [[color(0)]];
};
fragment fs_shading_changeOutput fs_shading_change(
  metal::float4 clip_3 [[position]]
, constant FsrParams& fsr [[buffer(0)]]
, metal::sampler lin [[sampler(0)]]
, metal::texture2d<float, metal::access::sample> src0_ [[texture(2)]]
) {
    const VsOut in_3 = { clip_3 };
    float change = {};
    metal::int2 _e1 = px_of(in_3);
    metal::int2 _e2 = shading_change_render_size(fsr);
    bool _e3 = is_on_screen(_e1, _e2);
    if (!(_e3)) {
        return fs_shading_changeOutput { metal::float4(0.0) };
    }
    metal::float2 _e15 = fsr.jitter;
    metal::float2 _e16 = render_size(fsr);
    metal::float2 uv_5 = ((static_cast<metal::float2>(_e1) + metal::float2(0.5)) / static_cast<metal::float2>(_e2)) + (_e15 / _e16);
    metal::float2 _e23 = clamp_uv(uv_5, _e2, static_cast<metal::int2>(metal::uint2(src0_.get_width(0), src0_.get_height(0))));
    float _e26 = shading_change_level(0.0, _e23, 0.0, lin, src0_);
    change = _e26;
    float _e28 = change;
    float _e30 = shading_change_level(_e28, _e23, 1.0, lin, src0_);
    change = _e30;
    float _e31 = change;
    float _e33 = shading_change_level(_e31, _e23, 2.0, lin, src0_);
    change = _e33;
    float _e34 = change;
    float _e35 = sat(_e34);
    return fs_shading_changeOutput { metal::float4(_e35, 0.0, 0.0, 0.0) };
}


struct fs_autogen_reactiveInput {
};
struct fs_autogen_reactiveOutput {
    metal::float4 member_5 [[color(0)]];
};
fragment fs_autogen_reactiveOutput fs_autogen_reactive(
  metal::float4 clip_4 [[position]]
, constant FsrParams& fsr [[buffer(0)]]
, metal::texture2d<float, metal::access::sample> src0_ [[texture(2)]]
, metal::texture2d<float, metal::access::sample> src1_ [[texture(3)]]
) {
    const VsOut in_4 = { clip_4 };
    metal::int2 _e1 = px_of(in_4);
    metal::int2 _e6 = fsr.render_size;
    metal::int2 _e7 = clamp_load(_e1, metal::int2(0), _e6);
    uint clamped_lod_e12 = metal::min(uint(0), src0_.get_num_mip_levels() - 1);
    metal::float4 _e12 = src0_.read(metal::min(metal::uint2(_e7), metal::uint2(src0_.get_width(clamped_lod_e12), src0_.get_height(clamped_lod_e12)) - 1), clamped_lod_e12);
    metal::float3 _e14 = safe_color(_e12.xyz);
    metal::float3 _e16 = tonemap(metal::max(metal::float3(0.0), _e14));
    uint clamped_lod_e21 = metal::min(uint(0), src1_.get_num_mip_levels() - 1);
    metal::float4 _e21 = src1_.read(metal::min(metal::uint2(_e7), metal::uint2(src1_.get_width(clamped_lod_e21), src1_.get_height(clamped_lod_e21)) - 1), clamped_lod_e21);
    metal::float3 _e23 = safe_color(_e21.xyz);
    metal::float3 _e25 = tonemap(metal::max(metal::float3(0.0), _e23));
    metal::float3 delta = metal::abs(_e25 - _e16);
    float _e37 = fsr.reactive_on;
    float v_2 = (metal::max(delta.x, metal::max(delta.y, delta.z)) * REACTIVE_SCALE) * _e37;
    return fs_autogen_reactiveOutput { metal::float4((v_2 < REACTIVE_THRESHOLD) ? 0.0 : REACTIVE_BINARY_VALUE, 0.0, 0.0, 0.0) };
}
