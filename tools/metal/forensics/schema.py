"""Private forensic session schema. The imported A/B/A map documents shared numeric lanes."""

from __future__ import annotations

import importlib.util
from pathlib import Path

HERE = Path(__file__).resolve().parent
BASE = HERE / "base_telemetry.py" if (HERE / "base_telemetry.py").exists() else HERE.parent / "pacing/telemetry.py"
spec = importlib.util.spec_from_file_location("base_telemetry", BASE)
base = importlib.util.module_from_spec(spec)
spec.loader.exec_module(base)

PHASES = {
    1: "warmup",
    2: "L1",
    3: "drain",
    4: "transition_B",
    5: "B",
    6: "transition_D2",
    7: "L2",
    13: "tail",
    14: "done",
    15: "aborted",
    16: "D1",
    17: "D2",
    18: "Metal",
    19: "Profiler",
    20: "recovery",
    21: "settle",
    22: "baseline",
}

FIELDS = {
    "fx_submit": "command_id outer_start_ns native_commit_begin_ns native_commit_end_ns outer_end_ns submit_cpu_begin_ns submit_cpu_end_ns signpost_host_ns",
    "fx_threads": "command_id creation_thread_id encoding_thread_id submission_thread_id create_native_start_ns create_native_end_ns tier submission_lock_released_ns",
    "fx_encode": "command_id first_encoder_begin_ns last_encoder_end_ns passes_begun passes_ended resource_serial queue_id queue_submission_index",
    "fx_scheduled": "command_id scheduled_callback_received_ns scheduled_callback_thread_id scheduled_status",
    "fx_completed": "command_id completed_callback_received_ns completion_callback_thread_id completion_status kernel_start_bits kernel_end_bits error_code_bits outstanding_after",
    "fx_retire": "command_id retirement_begin_ns retirement_end_ns retirement_thread_id owner_kind",
    "fx_resources": "command_id total_distinct read_count write_count pass_count opaque sampled_count queue_id",
    "fx_use": "command_id backing_identity generation access_flags pass_bits first_pass last_pass resource_class",
    "fx_allocation": "backing_identity generation resource_class start_ns end_ns allocated_size declared_size thread_id",
    "fx_commit_cpu": "command_id native_cpu_start_ns native_cpu_end_ns resource_prepare_start_ns resource_prepare_end_ns resource_publish_start_ns resource_publish_end_ns fx_inflight_before",
    "fx_writer": "now_ns cumulative_writer_cpu_ns thread_id ring_depth sampled_peak_reserved written_rows written_bytes capacity",
    "fx_signal": "command_id signal_value",
    "fx_storage": "backing_identity resource_class storage_mode hazard_mode resource_options heap_backed generation queue_id",
    "fx_texture": "backing_identity width height array_length mips sample_count pixel_format usage",
    "cpu2_command": "scope_id command_id",
}
SCOPE = "scope_id parent_id thread_id source_line wall_begin_ns wall_end_ns thread_cpu_begin_ns thread_cpu_end_ns"
COUNTERS = {}
LOCATIONS = {}


def fields(name):
    if name in FIELDS:
        return FIELDS[name]
    if name.startswith("cpu2_"):
        return SCOPE
    if name.startswith("cnt2_"):
        return "scope_id " + COUNTERS.get(name, "lane1 lane2 lane3 lane4 lane5 lane6 lane7")
    return base.label_for(name)


EVENTS = {
    "VARCHAR": "event name label",
    "UBIGINT[]": "values",
    "UBIGINT": "session_id gpu_start_bits gpu_end_bits",
    "BOOLEAN": "created gpu_time_valid native_exact",
    "DOUBLE": "gpu_start_seconds gpu_end_seconds",
    "BIGINT": "sequence mach_ns frame_id view_kind view_index reason command_id native_status native_error_code callback_received_ns caller_frame_id caller_view_kind caller_view_index iteration_id begin_display_frame end_display_frame start_mach_ns end_mach_ns begin_startup_state end_startup_state begin_flags end_flags drawable_width drawable_height quality begin_teleport_state end_teleport_state outcome",
}

SUBSETS = {
    "events": "aba_phase aba_transition aba_monitor aba_setting",
    "system-samples": "aba_system scene_resources aba_camera aba_mode aba_stream",
    "streaming": "aba_load aba_stream texture_publication vertex_uploads source_cache",
    "command-groups": "pacing_main_batch pacing_shadow_batch pacing_main_wait pacing_main_retire",
    "frame-budget": "aba_budget aba_load aba_work required_main_pressure aba_queue",
    "queue-samples": "aba_queue pacing_submit pacing_slot_owner pacing_slot pacing_retire",
    "synchronization": "pacing_main_wait pacing_fence_wait pacing_slot pacing_submit pacing_command aba_reuse aba_fence cpu_shadow_encoding_join",
    "probe-updates": "aba_probe aba_probe_cpu aba_probe_detail aba_probe_face aba_probe_face_cpu aba_probe_pack aba_probe_stage aba_probe_select aba_probe_candidate aba_hero_select aba_hero_face aba_hero_publish aba_probe_abandon aba_probe_reconstructed",
}

FIELDS.update(
    {
        "fx_marker": "marker_id host_ns kind transaction_id probe_id face radiance phase_code",
        "fx_pipeline": "pipeline_kind start_ns end_ns thread_id success cache_enabled",
        "fx_attachment": "command_id backing_identity generation pass_index slot mip slice load_store",
        "fx_attachment_meta": "command_id backing_identity width height array_length mips sample_count pixel_format",
        "fx_attachment_storage": "command_id backing_identity storage_mode hazard_mode resource_options heap_backed usage allocated_size",
    }
)

COUNTERS.update(
    {
        "cnt2_cull": "spatial_partitions_visited octree_nodes_visited early_rejected frustum_rejected object_groups_tested object_groups_passed vo_cache_partitions",
        "cnt2_sort": "drawable_sort_calls accepted_drawables accepted_faces accepted_avatars render_map_entries render_map_types visible_bridges",
        "cnt2_maps": "simple simple_rigged material_rigged_pbr mask grass pbr mask_pbr",
        "cnt2_points": "nearby tested accepted bounded_or_shadowed vector_capacity_bytes packet_bytes position_color_hash",
        "cnt2_projectors": "nearby tested accepted bounded_or_shadowed vector_capacity_bytes packet_bytes position_color_hash",
        "cnt2_scene": "batches references cohorts draw_order avatar_palettes width height",
        "cnt2_batch": "rows_examined vertex_count index_count texture_slots material_slots pbr_slots rigged_rows",
        "cnt2_family": "alpha_rows terrain_rows impostor_rows water_rows haze_rows native_material_rows native_resource_rows",
        "cnt2_signature": "geometry_fp material_fp texture0_fp view_fp nonzero_material_revision_rows geometry_rows texture0_rows",
        "cnt2_arena": "published_bytes reused_bytes pages_created pages_reused record_publications record_reuses retired_pages_end",
        "cnt2_cache": "body_record_publications body_record_reuses terrain_publications terrain_reuses candidate_preparations candidate_reuses published_mask_bytes",
        "cnt2_gconstants": "bindings reused_bindings material_source_draws material_fallback_draws scalar_common_builds scalar_recipe_reads scalar_common_reuses",
        "cnt2_animated": "direct_draws direct_recipe_reads direct_common_builds direct_common_reuses direct_pose_cache_hits direct_pose_publications cohort_draws",
    }
)

COUNTERS.update(
    {
        "cnt2_shadow": "width height destination_slice batch_count source_batch_count early_merged_source_count visibility_query_count",
        "cnt2_shadow_done": "encoded_records coalesced_draws covered_input_draws covered_coalesced_draws opaque_considered opaque_encoded bulk_draw_count",
        "cnt2_gscene": "width height draw_count cohort_count visibility_query_count validated_shape frame_data",
        "cnt2_gprep": "sealed_static_skips animated_skips terrain_factor_bytes terrain_factor_capacity_bytes palette_storage_count palette_buffer_count palette_buckets",
        "cnt2_gdraw": "indexed_draws indexed_triangles terrain_source_draws terrain_fallback_draws constant_size material_owner_count encoded",
        "cnt2_gcull": "groups coarse_tests fine_tests culled_draws unknown_draws routed_cpu routed_scalar",
        "cnt2_gmaterial": "matches_checked matches_hits owner_inserts owner_growths owner_capacity_bytes",
        "cnt2_local": "light_count bounded_count draws depth_draws light_bytes uniform_bytes light_fp",
        "cnt2_projector": "light_count draws bounded_draws shadowed_draws depth_draws unshadowed_specialized_draws uniform_bytes",
        "cnt2_projector_sig": "light_fp cookie_fp shadow_bytes",
        "cnt2_fprep": "width height batch_count palette_comparisons palette_write_bytes palette_storage_count palette_pointer_capacity_bytes",
        "cnt2_fdraw": "nondefault_bias_rows alpha_draws water_exclusion_draws glow_draws other_indexed_draws probe_count encoded",
        "cnt2_map": "width height directional_shadows ssao constants_bytes",
        "cnt2_base": "width height tile_light_map use_ssr_tile candidate_masks generate_brdf_lut depth_bounds",
        "cnt2_base_inputs": "constant_size probe_size hero_size ssr_size reflection_probes hero_probe ssr",
    }
)

FIELDS.update(
    {
        "fx_wait": "command_id start_ns end_ns thread_id wait_kind status waiting_frame_id",
        "fx_retire": "command_id retirement_begin_ns retirement_end_ns retirement_thread_id owner_kind scheduler_id submission_serial",
        "fx_scheduler_lock": "command_id scheduler_id submission_serial successful_release_ns",
    }
)
