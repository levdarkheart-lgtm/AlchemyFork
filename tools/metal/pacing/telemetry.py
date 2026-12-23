"""Loss-aware decoder of Alchemy's bounded, opt-in JSONL sink. No viewer dependencies."""

from __future__ import annotations

import bisect
import contextlib
import csv
import gzip
import itertools
import json
import math
import statistics
import struct
from collections import Counter, defaultdict
from pathlib import Path

NS = 1_000_000_000
NA = 2**64 - 1
PHASES = [
    "outside",
    "warmup",
    "A1",
    "drain",
    "transition_B",
    "B",
    "transition_A2",
    "A2",
    "drain2",
    "transition_B2",
    "B2",
    "transition_A3",
    "A3",
    "tail",
    "done",
    "aborted",
]
STEADY = ("A1", "B", "A2", "B2", "A3")
FLAGS = [
    "quiescent",
    "probe_invalid",
    "ready",
    "membership_changed",
    "freeze_requested",
    "focus",
    "minimized",
    "camera_drift",
    "config_change",
    "world_invalid",
    "resource_reset",
    "recorder_loss",
    "degraded_readiness_timeout",
    "display_changed",
]

# Fields correspond to the producer's fixed 8-word payload. Unused trailing slots are reserved.
SCHEMA = {
    "pacing_ui_open": "command_id ui_setup_ns ui_encoder_ready_ns ui_width ui_height",
    "pacing_ui_close": "command_id ui_close_ns ui_batches ui_vertices",
    "aba_reuse": "start_ns end_ns required_serial required_frame fence_frame success",
    "aba_probe_candidate": "selected_probe_id candidate_slot candidate_flags candidate_age_ns candidate_distance_f32_bits",
    "aba_cull": "visible_list visible_groups drawable_groups visible_bridges alpha_groups rigged_alpha_groups",
    "aba_stream": "texture_requests http_requests texture_count discard_bias_f32_bits network_in_bytes fullscreen objects output_epoch",
    "aba_setting": "setting_index value_bits_double",
    "aba_transition": "phase_code phase_start_ns degraded replicate",
    "aba_work": "work_frame_id optional_cpu_ns prior_cpu_ns final_required_cpu_ns scene_bytes maintenance_bytes main_work_queue uploads_in_flight",
    "aba_system": "available_kb process_headroom_kb metal_bytes recommended_bytes allocated_kb headroom_milli potential_headroom_milli extended_dynamic_range",
    "aba_monitor": "begin_overhead_ns end_overhead_ns dropped io_errors queued written bytes_written attempted",
    "aba_phase": "phase_code phase_start_ns phase_elapsed_ns display_id iteration_id phase_flags ordinary_outstanding stable_ready_frames",
    "aba_budget": "budget_frame_id budget_interval_ns required_main_cpu_ns required_main_gpu_pressure_ns required_main_pressure_ns main_busy memory_pressure previous_main_gpu_wait_non_cpu_ns",
    "aba_load": "optional_views_this_frame optional_views_in_flight uploads upload_bytes scene_publications maintenance queued_requests pressure_requests",
    "aba_camera": "camera_hash region_change drawable_w drawable_h scene_w scene_h avatars visible_avatars",
    "aba_ready": "assigned incomplete unpublished_pairs fading main_visible default_ready layout_ready reset",
    "aba_mode": "requested_mode_reported effective_mode_reported mode_known interpolation_enabled edr vsync maximum_drawable_count surface_generation",
    "aba_stat_clock": "clock_ns enabled include_intervals fps_bits mean_bits median_bits jitter_bits interval_samples",
    "aba_probe_cpu": "manager_cpu_begin_ns manager_cpu_end_ns exit_tx next_face next_radiance update_count freeze_wanted valid_selection",
    "aba_probe_reconstructed": "transaction_id keep_published_default cube_count",
    "aba_stats": "sample_ns fps_milli mean_ns median_ns jitter_ns requested timing_requested clipped",
    "aba_queue": "boundary last_submitted in_flight maximum_in_flight max_frames_ahead completed_count failed_count",
    "aba_fence": "start_ns end_ns serial required_serial frames_ahead fence_frame actually_paced",
    "aba_probe": "manager_start_ns manager_end_ns before_flags after_flags probe_count allocated relevant entry_tx",
    "aba_probe_select": "decision reason pending_age decision_frame default_age_ns default_period_ns default_overdue selected_probe_id",
    "aba_probe_face_cpu": "transaction_id face_cpu_begin_ns face_cpu_end_ns valid_face_mask pending_sh pending_default",
    "aba_probe_stage": "transaction_id stage begin_ns end_ns success",
    "aba_hero_publish": "generation epoch begin_ns end_ns capture_complete radiance_ready",
    "aba_probe_face": "transaction_id probe_id cube face radiance face_flags face_start_ns face_end_ns",
    "aba_probe_detail": "transaction_id distance_f32_bits resolution shadow_width cascades world_begin_ns world_end_ns native_sequence",
    "aba_probe_abandon": "transaction_id face radiance",
    "aba_probe_pack": "sampled_count has_radiance has_sh automatic_spheres coverage planned_ssr",
    "aba_hero_face": "generation face dynamic started published begin_ns end_ns epoch",
    "aba_hero_select": "required held admitted reason budget_frame age generation epoch",
    "pacing_drawable": "layer_id drawable_id start_ns end_ns success generation pool_limit display_sync",
    "pacing_present": "layer_id drawable_id command_id submit_ns submit_end_ns generation fps_enabled schedule_mode",
    "pacing_presented": "layer_id drawable_id presented_bits callback_ns",
    "pacing_slot": "start_ns end_ns in_flight_before in_flight_after max_in_flight last_submitted success begin_serial",
    "pacing_slot_owner": "command_id begin_serial slot available_slots scheduler_id",
    "pacing_main_retire": "command_id ticket status pending_groups pending_commands",
    "pacing_main_wait": "group_id blocking_frame budget_frame start_ns wall_ns thread_cpu_ns valid_cpu ticket_count",
    "cpu_shadow_encoding_join": "start_ns end_ns",
    "pacing_submit": "command_id submission_serial begin_serial slot mutex_start_ns mutex_end_ns in_flight_before success",
    "pacing_retire": "submission_serial completed_through in_flight_before scheduler_id",
    "pacing_fence_wait": "start_ns end_ns in_flight_before in_flight_after serial condition_wait_called success last_submitted",
    "pacing_command": "command_id queue_mutex_start_ns queue_mutex_end_ns resource_serial queue_id resource_pass_mask",
    "pacing_main_batch": "command_id group_id ticket admission_start_ns admission_end_ns pending_groups pending_commands",
    "required_main_pressure": "budget_frame_id required_main_cpu_ns wait_wall_ns wait_thread_cpu_ns wait_non_cpu_ns required_main_pressure_ns wait_observations pressure_flags",
    "source_cache": "entries unique_resources estimated_bytes max_bytes byte_rejections entry_and_byte_rejections capacity_evictions new_retains",
    "vertex_uploads": "full_uploads partial_uploads uploaded_bytes recycled_generations leased_orphans",
    "texture_publication": "cow_attempts cow_replacements cow_encoded_bytes worker_uploads worker_batch_commits worker_batch_failures immediate_upload_commits immediate_upload_failures",
    "scene_resources": "width height tracked_texture_bytes tracked_device_bytes objects device_current_allocated_bytes committed_commands thermal_state",
    "local_light_workload": "points bounded_points inside_points bounded_rect_area_sum width height with_depth",
    "projector_workload": "projectors shadowed_projectors default_rect_projectors rect_area_sum width height with_depth needs_shadows",
    "base_lighting_features": "width height configured_probe_count hero_ready ssr_ready ssr_trace_iterations ssr_samples tile_light_map",
    "probe_candidate_decision": "schema reason_code configured_probe_count nondefault_full_rects nondefault_bounded_rects empty_rects_subset eligible_batches prepared_batches",
    "probe_candidate_pipeline_fallback": "schema missing_variant_batches",
    "cpu_shadow_invocation": "token owner_wall_ns owner_cpu_ns union_wall_ns union_cpu_ns validity canceled overlap_requested",
    "cpu_shadow_accounting": "begun finished flushed capacity_declines duplicate_declines invalid_key_declines exhausted_declines token",
    "cpu_shadow_view_counts": "index flags native_batches logical_batches overlap_denial valid canceled token",
    "cpu_shadow_view_wall_ns": "index cull_ns capture_ns serial_ns worker_ns join_ns finalize_ns token",
    "cpu_shadow_view_busy_ns": "index cull_ns capture_ns serial_ns worker_ns join_ns finalize_ns token",
    "main_spatial_scaler": "requested_mode effective_mode scene_width scene_height output_width output_height creation_attempts encoded_calls",
    "main_world_output": "source_frame color_id color_generation depth_id depth_generation width height effective_mode",
    "ui_world_source": "source_frame color_id color_generation depth_id depth_generation width height real_world",
    "main_material_sampling": "requested_mode effective_mode scene_width scene_height output_width output_height negative_bias_millionths",
    "main_temporal_scaler": "world_serial submitted_calls reset_calls creations gpu_failures width height mode",
    "simple_alpha_pso_view": "version sample_sequence probe_count shadow_flags shadow_pack_present shadowed_batches unshadowed_simple_batches unshadowed_diffuse_pair_batches",
    "simple_alpha_pso_bucket": "version sample_sequence bucket batches vertices indices high_specialized_batches diffuse_pair_specialized_batches",
    "presentation_noise": "version frame_id grain_f32_bits dither_f32_bits dither_bits grain_animated dither_animated grain_style",
    "point_lamp_depth": "lights depth_draws certificate_valid width height",
    "projector_lamp_depth": "lights depth_draws certificate_valid width height",
    "unshadowed_projectors": "lights unshadowed_draws allow_unshadowed width height high_shadow",
    "quiet_policy_config": "early_age_ns early_min_intervals late_min_age_ns decline_window_ns decline_period_ratio_milli fallback_age_ns maximum_age_ns automatic",
    "quiet_policy_stability": "adjacent_mean_tolerance_milli maximum_scene_generations",
    "quiet_scene_started": "scene_generation total_capture_attempts world_start_ns",
}
SCHEMA["pacing_shadow_batch"] = SCHEMA["pacing_main_batch"]
SCHEMA["main_aurora_reconstructor"] = SCHEMA["main_temporal_scaler"]
DECISION = [
    "none",
    "frozen",
    "bootstrap",
    "held",
    "acquired",
    "denied",
    "draining",
    "fairness",
    "repeated",
    "allocation_error",
]
FACE = [
    "default_probe",
    "manual",
    "dynamic",
    "already_complete",
    "occluded",
    "out_of_view",
    "started",
    "success",
    "new_transaction",
    "finished",
    "realtime",
]
PROBE = [
    "frozen",
    "active",
    "credit",
    "sh_pending",
    "publication_pending",
    "reset",
    "paused",
    "invalid",
    "quiescent",
    "realtime",
]
VIEWS = ("unknown", "main", "hero", "ordinary", "shadow", "upload")


def save(path: Path, rows, columns=()):
    fields = dict.fromkeys(columns)
    for row in rows:
        fields.update(dict.fromkeys(row))
    write = gzip.open if path.suffix == ".gz" else open
    with write(path, "wt", encoding="utf-8", newline="") as out:
        writer = csv.DictWriter(out, list(fields))
        writer.writeheader()
        writer.writerows(rows)


def union_ns(intervals):
    """Covered length of half-open intervals, independent of CPU callback order."""
    total, end = 0, 0
    for start, finish in sorted(intervals):
        total += max(0, finish - max(end, start))
        end = max(finish, end)
    return total


def flags(value, names, prefix=""):
    return {prefix + label: (value >> i) & 1 for i, label in enumerate(names)}


def label_for(name):
    if name.startswith("cpu_") and name not in SCHEMA:
        return "start_ns end_ns thread_cpu_ns"
    return SCHEMA.get(name, "v0 v1 v2 v3 v4 v5 v6 v7")


class Capture:
    def __init__(self):
        self.header, self.footer = {}, {}
        self.count, self.issues = Counter(), Counter()
        self.command, self.frame, self.iteration = {}, {}, {}
        self.metric, self.markers, self.wait, self.scope = defaultdict(list), [], [], []
        self.pending_wait = defaultdict(list)
        self.phases, self.present, self.quality = [], [], {}
        self.cpu_columns = set()

    def ingest(self, source, out):
        # Preserve event order, raw float precision, unfamiliar events and all losses.
        reader = gzip.open if source.suffix == ".gz" else open
        target = out / "diagnostic.jsonl.gz"
        save_input = source.resolve() != target.resolve()
        with reader(source, "rb") as stream, contextlib.ExitStack() as stack:
            raw = stack.enter_context(gzip.open(target, "wb", compresslevel=2)) if save_input else None
            for number, line in enumerate(stream, 1):
                try:
                    e = json.loads(line)
                    kind = e["event"]
                except (ValueError, KeyError) as err:
                    raise ValueError(f"Invalid record on line {number}") from err
                if raw:
                    raw.write(line)
                if number == 1:
                    if kind != "header" or e.get("schema") != 1 or e.get("cpu_clock") != "mach_absolute_time_ns":
                        raise ValueError("Expected schema 1 with mach_absolute_time_ns")
                    self.header = e
                elif self.footer or kind == "header" or e["session_id"] != self.header["session_id"]:
                    raise ValueError(f"Mixed session or data past footer at line {number}")
                if kind == "footer":
                    self.footer = e
                elif kind == "frame":
                    self.iteration[e["iteration_id"]] = e
                elif kind == "metrics":
                    values = e["values"]
                    if len(values) != 8:
                        raise ValueError(f"Invalid metric width at line {number}")
                    self.metric[e["name"]].append(
                        (e["frame_id"], e["view_kind"], e["view_index"], e["mach_ns"], e["sequence"], *values)
                    )
                elif kind == "marker":
                    self.markers.append(e)
                elif kind.startswith("command_"):
                    self.cmd_event(e)
                self.count[kind] += 1
        if not self.header:
            raise ValueError("Empty input")
        if not self.footer:
            self.issues["missing_footer"] += 1
        elif self.footer["written"] != sum(self.count.values()) - 2:
            self.issues["footer_row_mismatch"] += 1
        if not self.metric["aba_phase"]:
            raise ValueError("No experiment phase observations")
        for group in self.metric.values():
            group.sort(key=lambda t: t[3])
        self.build_phases()

    def rows(self, name):
        fields = ["frame_id", "view_kind", "view_index", "mach_ns", "sequence", *label_for(name).split()]
        for values in self.metric.get(name, ()):
            yield dict(zip(fields, values))

    def cmd_event(self, e):
        cid, t, kind = e["command_id"], e["mach_ns"], e["event"][8:]
        if kind.startswith("wait_"):
            key = (cid, e["caller_frame_id"], e["caller_view_kind"], e["caller_view_index"])
            if kind == "wait_begin":
                self.pending_wait[key].append(t)
            else:
                pending = self.pending_wait[key]
                start = pending.pop() if len(pending) == 1 else None
                if start is None:
                    self.issues["unmatched_or_ambiguous_command_wait"] += 1
                self.wait.append(
                    {
                        "wait_type": "command",
                        "frame_id": key[1],
                        "view_kind": key[2],
                        "command_id": cid,
                        "start_ns": start,
                        "end_ns": t,
                        "native_status": e["native_status"],
                    }
                )
            return
        c = self.command.setdefault(
            cid,
            {
                "command_id": cid,
                "frame_id": e["frame_id"],
                "view_kind": e["view_kind"],
                "view_index": e["view_index"],
            },
        )
        if kind + "_ns" in c:
            self.issues["duplicate_command_" + kind] += 1
        c[kind + "_ns"] = t
        for field in (
            "label",
            "created",
            "native_status",
            "native_error_code",
            "gpu_time_valid",
            "gpu_start_seconds",
            "gpu_end_seconds",
            "callback_received_ns",
            "gpu_start_bits",
            "gpu_end_bits",
        ):
            if field in e:
                c[field] = e[field]
        if e.get("gpu_time_valid"):
            c["gpu_start_ns"] = round(e["gpu_start_seconds"] * NS)
            c["gpu_end_ns"] = round(e["gpu_end_seconds"] * NS)

    def build_phases(self):
        starts, observations = {}, {}
        for e in self.rows("aba_phase"):
            code = e["phase_code"]
            if not 0 <= code < len(PHASES):
                raise ValueError(f"Unknown phase code {code}")
            start = e["phase_start_ns"]
            if start != starts.setdefault(code, start):
                raise ValueError(f"Conflicting clock origins for phase {code}")
            if e["iteration_id"] in observations:
                self.issues["duplicate_phase_iteration"] += 1
            observations[e["iteration_id"]] = e
        for event in self.rows("aba_transition"):
            code = event["phase_code"]
            if not 0 <= code < len(PHASES) or event["phase_start_ns"] != starts.setdefault(
                code, event["phase_start_ns"]
            ):
                raise ValueError(f"Inconsistent aba_transition phase {code}")
        self.starts = sorted(starts.values())
        order = sorted(starts, key=starts.get)
        if len(set(self.starts)) != len(order):
            raise ValueError("Conflicting phase transitions")
        end = self.footer.get("mach_ns", max(e["mach_ns"] for e in observations.values()))
        for i, code in enumerate(order):
            stop = self.starts[i + 1] if i + 1 < len(order) else end
            self.phases.append(
                {
                    "phase": PHASES[code],
                    "phase_code": code,
                    "start_ns": starts[code],
                    "end_ns": stop,
                    "duration_s": (stop - starts[code]) / NS,
                    "next_boundary_observed": int(i + 1 < len(order)),
                }
            )
        self.zero = self.starts[0]
        self.loop = sorted(self.iteration.values(), key=lambda item: item["start_mach_ns"])
        self.loop_starts = [e["start_mach_ns"] for e in self.loop]
        previous = None
        for it in self.loop:
            o = observations.get(it["iteration_id"])
            it["phase"] = PHASES[o["phase_code"]] if o else self.phase(it["start_mach_ns"])
            it["viewer_frame_duration_ns"] = it["end_mach_ns"] - it["start_mach_ns"]
            if previous and previous["iteration_id"] + 1 == it["iteration_id"]:
                it["loop_interval_ns"] = it["start_mach_ns"] - previous["start_mach_ns"]
            previous = it
            if o:
                for key in label_for("aba_phase").split():
                    it[key] = o[key]
                it.update(flags(o["phase_flags"], FLAGS))
                if o["display_id"] != it["end_display_frame"]:
                    self.issues["phase_display_mismatch"] += 1
            else:
                self.issues["iterations_without_phase_record"] += 1
            if it["end_display_frame"] > it["begin_display_frame"]:
                fid = it["end_display_frame"]
                if fid in self.frame:
                    self.issues["duplicate_display_id"] += 1
                self.frame[fid] = dict(it, frame_id=fid)
        self.issues["phase_record_without_iteration"] = len(observations.keys() - self.iteration.keys())

    def phase(self, t):
        if not t:
            return "unknown"
        i = bisect.bisect_right(self.starts, t) - 1
        if i >= 0 and t < self.phases[i]["end_ns"]:
            return self.phases[i]["phase"]
        return "outside"

    def caller(self, start, end):
        """For untagged **main-thread scopes only**, require full iteration containment."""
        i = bisect.bisect_right(self.loop_starts, start) - 1
        if i >= 0:
            it = self.loop[i]
            if end <= it["end_mach_ns"] and it["end_display_frame"] > it["begin_display_frame"]:
                return it["end_display_frame"]
        return None

    def export_metrics(self, out):
        with gzip.open(out / "metrics.csv.gz", "wt", newline="", compresslevel=2) as stream:
            writer = csv.writer(stream)
            writer.writerow(
                [
                    "name",
                    "frame_id",
                    "view_kind",
                    "view_index",
                    "mach_ns",
                    "sequence",
                    *[f"v{i}" for i in range(8)],
                ]
            )
            for name in sorted(self.metric):
                writer.writerows((name, *r) for r in self.metric[name])
        for file, names in {
            "shadow-cpu": tuple(n for n in self.metric if n.startswith("cpu_shadow_") and n in SCHEMA),
            "scene-complexity": (
                "aba_cull",
                "aba_ready",
                "aba_mode",
                "main_spatial_scaler",
                "base_lighting_features",
            ),
            "ui-world": ("main_world_output", "ui_world_source", "pacing_ui_open", "pacing_ui_close"),
            "frame-budget": ("aba_budget", "required_main_pressure", "aba_load", "aba_queue", "aba_work"),
            "streaming": ("aba_load", "aba_stream", "source_cache", "vertex_uploads", "texture_publication"),
            "system-samples": ("scene_resources", "aba_system", "aba_camera"),
            "events": ("aba_transition", "aba_phase", "aba_probe_abandon", "aba_setting", "aba_monitor"),
            "probe-updates": tuple(n for n in self.metric if n.startswith(("aba_probe", "aba_hero"))),
        }.items():
            data = [dict(name=name, **e) for name in names for e in self.rows(name)]
            if file == "events":
                data.extend(self.markers)
            save(out / (file + ".csv"), sorted(data, key=lambda e: e["mach_ns"]), ("name", "mach_ns", "frame_id"))
        save(out / "iterations.csv", self.loop, ("iteration_id", "phase", "start_mach_ns", "end_mach_ns"))

    def clocks(self):
        for name in self.metric:
            if not name.startswith("cpu_") or name in SCHEMA:
                continue
            for e in self.rows(name):
                e["caller_display_id"] = self.caller(e["start_ns"], e["end_ns"])
                e["name"] = name
                e["wall_ns"] = e["end_ns"] - e["start_ns"]
                self.scope.append(e)
                f = self.frame.get(e["caller_display_id"])
                if f is None:
                    self.issues["uncontained_owner_scope"] += 1
                    continue
                suffix = "_" + VIEWS[e["view_kind"]] if e["view_kind"] in (2, 3) else ""
                key = name + suffix + "_ns"
                f[key] = f.get(key, 0) + e["wall_ns"]
                self.cpu_columns.add(key)
        spans = defaultdict(list)
        for e in self.scope:
            spans[e["caller_display_id"]].append((e["start_ns"], e["end_ns"]))
        for fid, intervals in spans.items():
            if fid in self.frame:
                f = self.frame[fid]
                f["cpu_scoped_wall_ns"] = union_ns(intervals)
                f["cpu_unattributed_wall_ns"] = f["viewer_frame_duration_ns"] - f["cpu_scoped_wall_ns"]
        for frame_rows in self.scope_by_frame().values():
            # Direct child wall coverage, back-calculated by exact scope nesting.
            stack = []
            children = defaultdict(list)
            for e in sorted(frame_rows, key=lambda x: (x["start_ns"], -x["end_ns"])):
                while stack and stack[-1]["end_ns"] < e["end_ns"]:
                    stack.pop()
                if stack:
                    e["parent_sequence"] = stack[-1]["sequence"]
                    children[e["parent_sequence"]].append((e["start_ns"], e["end_ns"]))
                stack.append(e)
            for e in frame_rows:
                e["exclusive_wall_ns"] = e["wall_ns"] - union_ns(children[e["sequence"]])
        for e in self.rows("cpu_shadow_invocation"):
            f = self.frame.get(e["frame_id"])
            if f is None or e["canceled"]:
                continue
            view = VIEWS[e["view_kind"]]
            for metric, src in (("shadow_wall", "owner_wall_ns"), ("shadow_cpu", "owner_cpu_ns")):
                if metric == "shadow_cpu" and not e["validity"] & 1:
                    continue
                key = view + "_" + metric + "_ns"
                f[key] = f.get(key, 0) + e[src]
        for e in self.rows("cpu_shadow_view_counts"):
            f = self.frame.get(e["frame_id"])
            if f is not None and not e["canceled"] and e["flags"] & 1:
                key = VIEWS[e["view_kind"]] + "_shadow_batches"
                f[key] = f.get(key, 0) + e["native_batches"]

    def scope_by_frame(self):
        groups = defaultdict(list)
        for e in self.scope:
            if e.get("caller_display_id"):
                groups[e["caller_display_id"]].append(e)
        return groups

    def workload(self):
        for name in (
            "aba_mode",
            "aba_ready",
            "aba_probe_cpu",
            "aba_probe_face_cpu",
            "aba_probe_candidate",
            "aba_work",
            "aba_monitor",
            "aba_camera",
            "aba_budget",
            "aba_load",
            "aba_probe",
            "aba_probe_select",
            "aba_probe_face",
            "aba_probe_detail",
            "aba_probe_pack",
            "main_spatial_scaler",
            "base_lighting_features",
            "local_light_workload",
            "projector_workload",
        ):
            for e in self.rows(name):
                f = self.frame.get(e["frame_id"])
                if (
                    f is None
                    or name in ("base_lighting_features", "local_light_workload", "projector_workload")
                    and e["view_kind"] != 1
                ):
                    continue
                for field in label_for(name).split():
                    if field not in ("width", "height", "with_depth"):
                        f[field] = e[field]
        for e in self.rows("aba_cull"):
            f = self.frame.get(e["frame_id"])
            if f is not None:
                for key in label_for("aba_cull").split():
                    name = VIEWS[e["view_kind"]] + "_" + key
                    f[name] = f.get(name, 0) + e[key]
        for e in self.rows("aba_probe_stage"):
            f = self.frame.get(e["frame_id"])
            if f is not None:
                key = ("unknown", "downsample", "sh", "filter", "publication", "neighbors")[
                    e["stage"]
                ] + "_wall_ns"
                f[key] = f.get(key, 0) + e["end_ns"] - e["begin_ns"]
        for e in self.rows("aba_hero_face"):
            f = self.frame.get(e["frame_id"])
            if f is not None:
                f["hero_faces"] = f.get("hero_faces", 0) + e["started"]
        for e in self.rows("aba_queue"):
            f = self.frame.get(e["frame_id"])
            if f is not None:
                f["scheduler_peak"] = max(f.get("scheduler_peak", 0), e["in_flight"])
                f["scheduler_limit"] = e["maximum_in_flight"]
                f["scheduler_full"] = int(f["scheduler_peak"] >= e["maximum_in_flight"])
        for f in self.frame.values():
            if "budget_interval_ns" in f:
                interval = f["budget_interval_ns"]
                f["threshold_ns"] = interval - interval // 4
                f["reconstructed_busy"] = int(interval > 0 and f["required_main_pressure_ns"] > f["threshold_ns"])
            if "manager_start_ns" in f:
                f["manager_ns"] = f["manager_end_ns"] - f["manager_start_ns"]
                f.update(flags(f["before_flags"], PROBE, "before_"))
                f.update(flags(f["after_flags"], PROBE, "after_"))
            if "decision" in f:
                d = f["decision"]
                f["admission"] = DECISION[d] if d < len(DECISION) else "unknown"
                f["new_credit"] = int(d == 4)
                f["held_credit"] = int(d == 3)
                f["aged"] = int(d == 4 and f["reason"] == 1)
                f["deferred"] = int(d in (5, 6, 7, 8, 9))
            if "face_flags" in f:
                f.update(flags(f["face_flags"], FACE))
                f["face_ns"] = f["face_end_ns"] - f["face_start_ns"]
                f["probe_kind"] = "default" if f["default_probe"] else "scene"
            elif "decision" in f and f["decision"] not in (2, 3, 4):
                f["started"] = 0
                f["probe_kind"] = "none"
            if f.get("face_cpu_begin_ns") and f["face_cpu_end_ns"] >= f["face_cpu_begin_ns"]:
                f["face_cpu_ns"] = f["face_cpu_end_ns"] - f["face_cpu_begin_ns"]
            if "distance_f32_bits" in f:
                f["probe_distance"] = struct.unpack(">f", struct.pack(">I", f["distance_f32_bits"]))[0]
            if f.get("manager_cpu_begin_ns") and f["manager_cpu_end_ns"] >= f["manager_cpu_begin_ns"]:
                f["manager_cpu_ns"] = f["manager_cpu_end_ns"] - f["manager_cpu_begin_ns"]

    def commands(self):
        retire = {(e["scheduler_id"], e["submission_serial"]): e for e in self.rows("pacing_retire")}
        for e in self.rows("pacing_main_retire"):
            c = self.command.get(e["command_id"])
            if c is not None:
                c["main_retire_ns"] = e["mach_ns"]
        for name in (
            "pacing_ui_open",
            "pacing_ui_close",
            "pacing_slot_owner",
            "pacing_main_batch",
            "pacing_shadow_batch",
            "pacing_command",
            "pacing_submit",
        ):
            for e in self.rows(name):
                c = self.command.get(e["command_id"])
                if c is None:
                    self.issues["unjoined_" + name] += 1
                else:
                    for field in label_for(name).split():
                        c[field] = e[field]
                    if name in ("pacing_main_batch", "pacing_shadow_batch"):
                        c["batch_owner"] = name.removeprefix("pacing_").removesuffix("_batch")
                if name == "pacing_submit" and c is not None:
                    r = retire.get((c.get("scheduler_id"), e["submission_serial"]))
                    if r:
                        c.update(retire_ns=r["mach_ns"], completed_through=r["completed_through"])
                if name in ("pacing_ui_open", "pacing_ui_close", "pacing_slot_owner"):
                    continue
                k = {
                    "pacing_main_batch": "admission",
                    "pacing_shadow_batch": "admission",
                    "pacing_submit": "mutex",
                    "pacing_command": "queue_mutex",
                }[name]
                self.wait.append(dict(e, wait_type=k, start_ns=e[k + "_start_ns"], end_ns=e[k + "_end_ns"]))
        self.issues["unmatched_command_wait_starts"] += sum(map(len, self.pending_wait.values()))
        for name, kind in (
            ("pacing_slot", "slot"),
            ("pacing_drawable", "drawable"),
            ("aba_fence", "fence"),
            ("aba_reuse", "reuse"),
            ("pacing_fence_wait", "scheduler_wait"),
        ):
            for e in self.rows(name):
                self.wait.append(dict(e, wait_type=kind))
        for e in self.rows("pacing_main_wait"):
            self.wait.append(dict(e, wait_type="prior_main_group", end_ns=e["start_ns"] + e["wall_ns"]))
        for e in self.rows("cpu_shadow_encoding_join"):
            self.wait.append(dict(e, wait_type="shadow_join"))
        for e in self.wait:
            if not e.get("start_ns") or not e.get("end_ns"):
                continue
            e["duration_ns"] = e["end_ns"] - e["start_ns"]
            kind = e["wait_type"]
            if kind not in (
                "slot",
                "fence",
                "drawable",
                "scheduler_wait",
                "prior_main_group",
                "shadow_join",
                "reuse",
            ):
                continue
            # Only these synchronous main owners are assigned by containment.
            fid = e["frame_id"] or self.caller(e["start_ns"], e["end_ns"])
            e["caller_display_id"] = fid
            f = self.frame.get(fid)
            if f is not None:
                key = kind + "_ns"
                f[key] = f.get(key, 0) + e["duration_ns"]
                if kind == "fence":
                    f["actually_paced"] = e["actually_paced"]
                if kind == "slot":
                    f["in_flight_before_slot"] = e["in_flight_before"]

        presentation_ids = {row["command_id"] for row in self.rows("pacing_present") if row["command_id"]}
        spans = defaultdict(lambda: defaultdict(list))
        invalid = set()
        for c in self.command.values():
            fid = c["frame_id"]
            f = self.frame.get(fid)
            view = VIEWS[c["view_kind"]]
            c["presentation_command"] = int(c["command_id"] in presentation_ids)
            c["origin_phase"] = f["phase"] if f else "unknown"
            c["commit_phase"] = self.phase(c.get("commit_begin_ns"))
            c["gpu_start_phase"] = self.phase(c.get("gpu_start_ns"))
            c["gpu_end_phase"] = self.phase(c.get("gpu_end_ns"))
            if view == "ordinary" and f:
                for k in ("transaction_id", "probe_id", "face", "radiance"):
                    c[k] = f.get(k)
            if "create_begin_ns" not in c or "create_end_ns" not in c:
                self.issues["incomplete_command_creation"] += 1
            if "commit_begin_ns" not in c and "complete_ns" not in c:
                if c.get("created") and "abandon_ns" not in c:
                    self.issues["unsettled_command"] += 1
                continue
            if not fid or f is None:
                self.issues["unjoined_command_frame"] += 1
            if "commit_end_ns" not in c or "commit_begin_ns" not in c:
                self.issues["incomplete_command_commit"] += 1
            if not c.get("gpu_time_valid"):
                self.issues["unknown_gpu_interval"] += 1
                invalid.update(((fid, view), (fid, "all")))
                continue
            start, end = c["gpu_start_ns"], c["gpu_end_ns"]
            spans[fid][view].append((start, end))
            spans[fid]["all"].append((start, end))
            if view == "ordinary":
                for k, label in (
                    ("sh", "SH publication"),
                    ("filter", "radiance publication"),
                    ("publication", "array publication"),
                ):
                    if label in c.get("label", ""):
                        spans[fid][k].append((start, end))
            if c.get("batch_owner") == "main":
                spans[fid]["main_batch"].append((start, end))
            if c.get("batch_owner") == "shadow":
                spans[fid]["shadow_batch"].append((start, end))
            if c["presentation_command"]:
                spans[fid]["ui"].append((start, end))
        # Observed wrapper commands whose GPU work has yet to end. Separate
        # from scheduler-only in-flight counts and CPU callback retirement.
        paired = [
            (c["commit_begin_ns"], c["gpu_end_ns"])
            for c in self.command.values()
            if c.get("commit_begin_ns") and c.get("gpu_end_ns", 0) >= c["commit_begin_ns"]
        ]
        commits = sorted(start for start, _ in paired)
        ends = sorted(end for _, end in paired)
        for fid, f in self.frame.items():
            stamp = f["start_mach_ns"]
            f["committed_not_gpu_ended"] = bisect.bisect_right(commits, stamp) - bisect.bisect_right(ends, stamp)
            for kind, intervals in spans[fid].items():
                f[kind + "_timed_commands"] = len(intervals)
                if (fid, kind) not in invalid:
                    f[kind + "_gpu_ns"] = union_ns(intervals)
            if f.get("started") == 0 and not spans[fid].get("ordinary") and (fid, "ordinary") not in invalid:
                f["ordinary_gpu_ns"] = 0

    def presentations(self):
        presented, submissions, callbacks = [], defaultdict(list), defaultdict(list)
        for group, key in ((submissions, "pacing_present"), (callbacks, "pacing_presented")):
            for e in self.rows(key):
                group[(e["layer_id"], e["drawable_id"])].append(e)
        for key in sorted(callbacks.keys() | submissions.keys()):
            pairs = []
            if len(submissions[key]) == len(callbacks[key]) == 1:
                pairs.append((submissions[key][0], callbacks[key][0]))
            else:
                pairs.extend((e, None) for e in submissions[key])
                pairs.extend((None, e) for e in callbacks[key])
            for s, cb in pairs:
                p = {
                    "layer_id": key[0],
                    "drawable_id": key[1],
                    "duplicate_id": int(len(callbacks[key]) > 1 or len(submissions[key]) > 1),
                }
                if s:
                    p.update(s)
                    cmd = self.command.get(s["command_id"], {})
                    fid = s["frame_id"] or cmd.get("frame_id")
                    p["frame_join"] = "explicit"
                    if not fid:
                        fid = self.caller(s["submit_ns"], s["submit_end_ns"])
                        p["frame_join"] = "synchronous_containment" if fid else "unknown"
                    p["frame_id"] = fid
                    p["origin_phase"] = self.frame.get(fid, {}).get("phase", "unknown")
                    p["submit_phase"] = self.phase(s["submit_ns"])
                    p["commit_ns"] = cmd.get("commit_begin_ns")
                    p["present_gpu_end_ns"] = cmd.get("gpu_end_ns")
                    p["submission_serial"] = cmd.get("submission_serial")
                if cb:
                    p["callback_sequence"] = cb["sequence"]
                    p["callback_ns"] = cb["callback_ns"]
                    p["presented_bits"] = cb["presented_bits"]
                    value = struct.unpack(">d", struct.pack(">Q", p["presented_bits"]))[0]
                    p["presented_seconds"] = value
                    if math.isfinite(value) and value > 0:
                        t = round(value * NS)
                        p["status"] = "positive"
                        p["actual_ns"] = t
                        p["callback_delay_ns"] = p["callback_ns"] - t
                        if p.get("present_gpu_end_ns"):
                            p["present_minus_gpu_end_ns"] = t - p["present_gpu_end_ns"]
                        p["phase"] = self.phase(t)
                        presented.append(p)
                    else:
                        p["status"] = "zero" if value == 0 else "invalid"
                else:
                    p["status"] = "missing_callback"
                if not s:
                    self.issues["callback_without_unique_submission"] += 1
                self.present.append(p)
        presented.sort(key=lambda e: (e["actual_ns"], e["callback_sequence"]))
        self.positive = presented
        times = [e["actual_ns"] for e in presented]
        ts_count = Counter(times)
        by_frame = Counter(p.get("frame_id") for p in presented)
        prev = None
        for i, p in enumerate(presented):
            t = p["actual_ns"]
            p["duplicate_timestamp"] = int(ts_count[t] > 1)
            p["present_order"] = i
            if prev:
                p["interval_ns"] = t - prev["actual_ns"]
                p["within_phase"] = int(prev["phase"] == p["phase"])
                if "interval_ns" in prev:
                    p["interval_delta_ns"] = p["interval_ns"] - prev["interval_ns"]
                if p.get("commit_ns") and prev.get("commit_ns"):
                    p["commit_interval_ns"] = p["commit_ns"] - prev["commit_ns"]
                if p.get("present_gpu_end_ns") and prev.get("present_gpu_end_ns"):
                    p["gpu_end_interval_ns"] = p["present_gpu_end_ns"] - prev["present_gpu_end_ns"]
            lo = bisect.bisect_right(times, t - NS)
            p["rolling_fps"] = bisect.bisect_right(times, t) - lo if t - self.zero >= NS else None
            intervals = [x["interval_ns"] for x in presented[lo : i + 1] if "interval_ns" in x]
            if len(intervals) > 1 and t - self.zero >= NS:
                p["rolling_jitter_ns"] = statistics.mean(abs(a - b) for a, b in itertools.pairwise(intervals))
            fid = p.get("frame_id")
            f = self.frame.get(fid)
            if f is not None and by_frame[fid] == 1:
                for k in (
                    "layer_id",
                    "drawable_id",
                    "command_id",
                    "submission_serial",
                    "actual_ns",
                    "callback_ns",
                    "submit_ns",
                    "commit_ns",
                    "present_gpu_end_ns",
                    "interval_ns",
                    "commit_interval_ns",
                    "gpu_end_interval_ns",
                    "present_minus_gpu_end_ns",
                ):
                    f[k] = p.get(k)
                f["present_phase"] = p["phase"]
                f["presentation_in_phase"] = int(bool(p.get("within_phase")) and p["phase"] == f["phase"])
            prev = p
        self.present.sort(key=lambda p: p.get("actual_ns") or p.get("submit_ns") or p["callback_ns"])

    def ui(self):
        """Reproduce 1 s windows with both callback-time and retrospective information."""
        samples = []
        clocks = list(self.rows("aba_stat_clock"))
        clock_at = [e["mach_ns"] for e in clocks]
        ts = [e["actual_ns"] for e in self.positive]
        first_enabled = None
        for row in self.rows("aba_stats"):
            i = bisect.bisect_right(clock_at, row["mach_ns"]) - 1
            clock = clocks[i] if i >= 0 and 0 <= row["mach_ns"] - clocks[i]["mach_ns"] < 10_000_000 else {}
            now = clock.get("clock_ns") or row["sample_ns"]
            result = dict(row, phase=self.phase(now), clock_ns=now, exact_clock=int(bool(clock)))
            if row["requested"]:
                first_enabled = first_enabled or now
                result["full_observed_window"] = int(now - first_enabled >= NS)
                # Retain at most one older adjacency for accepted endpoints.
                lo, hi = bisect.bisect_right(ts, now - NS), bisect.bisect_right(ts, now)
                for full, prefix in ((False, "observed_"), (True, "retrospective_")):
                    before = lo - 1
                    while before >= 0 and not full and self.positive[before]["callback_ns"] > now:
                        before -= 1
                    selected = [p["actual_ns"] for p in self.positive[lo:hi] if full or p["callback_ns"] <= now]
                    result[prefix + "fps"] = len(selected)
                    if before >= 0:
                        selected.insert(0, ts[before])
                    intervals = [b - a for a, b in itertools.pairwise(selected)]
                    if intervals:
                        result[prefix + "mean_ns"] = statistics.mean(intervals)
                        result[prefix + "median_ns"] = statistics.median(intervals)
                    if len(intervals) > 1:
                        result[prefix + "jitter_ns"] = statistics.mean(
                            abs(b - a) for a, b in itertools.pairwise(intervals)
                        )
            else:
                first_enabled = None
            samples.append(result)
        return samples

    def transactions(self):
        transactions = {}
        for e in self.rows("aba_probe_face"):
            tx = e["transaction_id"]
            if not tx:
                self.issues["unassigned_face_transaction"] += 1
                continue
            row = transactions.setdefault(
                tx,
                {
                    "transaction_id": tx,
                    "probe_id": e["probe_id"],
                    "first_frame": e["frame_id"],
                    "first_ns": e["face_start_ns"],
                    "attempts": 0,
                    "successes": 0,
                    "new_transaction": 0,
                    "finished": 0,
                    "abandoned": 0,
                },
            )
            bits = flags(e["face_flags"], FACE)
            row["attempts"] += 1
            row["successes"] += bits["success"]
            row["new_transaction"] |= bits["new_transaction"]
            row["finished"] |= bits["finished"]
            row["last_frame"] = e["frame_id"]
            row["last_ns"] = e["face_end_ns"]
        for e in self.rows("aba_probe_abandon"):
            if e["transaction_id"] in transactions:
                transactions[e["transaction_id"]]["abandoned"] = 1
        for c in self.command.values():
            tx = transactions.get(c.get("transaction_id"))
            if tx is not None:
                for t in ("gpu_end_ns", "complete_ns", "callback_received_ns"):
                    if c.get(t):
                        k = "latest_observed_" + t
                        tx[k] = max(tx.get(k, 0), c[t])
        return list(transactions.values())

    def export(self, out):
        self.export_metrics(out)
        self.clocks()
        self.workload()
        self.commands()
        self.presentations()
        save(out / "presentations.csv", self.present, ("layer_id", "drawable_id", "status", "actual_ns"))
        save(out / "frames.csv", list(self.frame.values()), ("frame_id", "iteration_id", "phase"))
        save(out / "cpu-scopes.csv", self.scope, ("frame_id", "name", "start_ns", "end_ns"))
        save(out / "waits.csv.gz", self.wait, ("frame_id", "wait_type", "start_ns", "end_ns"))
        save(out / "command-buffers.csv.gz", list(self.command.values()), ("frame_id", "command_id", "view_kind"))
        save(out / "probe-transactions.csv", self.transactions(), ("transaction_id", "first_frame", "last_frame"))
        save(out.parent / "experiment-phases.csv", self.phases)
        self.quality.update(
            view_kinds=list(VIEWS),
            phase_flags=list(FLAGS),
            probe_flags=list(PROBE),
            face_flags=list(FACE),
            decision_codes=list(DECISION),
            phase_codes=list(PHASES),
            presentation_status=dict(Counter(e["status"] for e in self.present)),
            unpaired_positive_frame=sum(e.get("frame_id") not in self.frame for e in self.positive),
            duplicate_drawable_id_rows=sum(e["duplicate_id"] for e in self.present),
            count_of_identical_times=sum(e["duplicate_timestamp"] for e in self.positive),
            header=self.header,
            footer=self.footer,
            events=dict(self.count),
            issues=dict(self.issues),
            metric_counts={k: len(v) for k, v in self.metric.items()},
            unrecognized_metrics=[k for k in self.metric if label_for(k).startswith("v0")],
            metric_fields={k: label_for(k).split() for k in self.metric},
        )
