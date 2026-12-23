"""Tabular reports for lane counters, signed timings and matched comparisons."""

from __future__ import annotations

import json
from pathlib import Path

import schema

ROOT = Path(__file__).resolve().parent


def cpu(db):
    locations = json.loads((ROOT / "locations.json").read_text())
    db.execute(
        "create temp table locations(name varchar,source_file varchar,source_function varchar,category varchar)"
    )
    db.executemany(
        "insert into locations values(?,?,?,?)",
        [(k, v["file"], v["function"], v["category"]) for k, v in locations.items()],
    )
    # Only reduce additive counts. Fingerprints stay at the originating scope.
    terms = []
    for name, labels in schema.COUNTERS.items():
        for i, col in enumerate(labels.split(), 1):
            if col.endswith(("_fp", "_hash")) or col in ("width", "height", "destination_slice"):
                continue
            field = name[5:] + "_" + col
            terms.append(f"""sum(v{i}) filter(name='{name}') as "{field}" """)
    db.execute(f"""create table operation_counts as select frame_id,view_kind,{",".join(terms)}
        from metrics where starts_with(name,'cnt2_') group by frame_id,view_kind""")
    db.execute((ROOT / "cpu.sql").read_text())


def summaries(db):
    view_fields = [r[0] for r in db.execute("describe cpu_comparisons").fetchall()]
    skip = {
        "frame_id",
        "view_kind",
        "probe_id",
        "transaction_id",
        "face",
        "radiance",
        "phase",
        "exposure",
        "started",
        "probe_kind",
        "cohort",
        "owner",
        "comparison",
        "delivery_group",
        "delay_group",
    }
    metrics = [m for m in view_fields if m not in skip]
    db.execute(f"""create table cpu_measures as
      select phase,owner,comparison,delivery_group,frame_id,metric,amount from cpu_comparisons
         unpivot(amount for metric in ({",".join(m + "::double as " + m for m in metrics)}))""")
    db.execute("""create table cpu_distributions as
       select phase,owner,comparison,metric,count(*) as samples,avg(amount) as mean,median(amount) as median,
       quantile_cont(amount,.9) as p90,quantile_cont(amount,.95) as p95,quantile_cont(amount,.99) as p99,
       max(amount) as maximum from cpu_measures group by all""")
    db.execute("""create table drivers as
       with linked as (
         select m.phase,m.owner,m.comparison,m.metric,m.amount,c.detail_geometry_ns,c.detail_lighting_ns,c.face_cpu_ns,
           c.max_entry_ns,c.next_interval_ns
         from cpu_measures m join cpu_comparisons c on m.frame_id=c.frame_id and m.owner=c.owner
         where m.owner='ordinary' and c.probe_kind='scene' and c.started
       )
       select phase,coalesce(comparison,'all_scene') as face_pass,metric,count(*) as samples,
         corr(amount,detail_geometry_ns) as with_geometry_cpu,corr(amount,detail_lighting_ns) as with_lighting_cpu,
         corr(amount,face_cpu_ns) as with_face_cpu,corr(amount,max_entry_ns) as with_delay,
         corr(amount,next_interval_ns) as with_next_interval
       from linked group by grouping sets ((phase,comparison,metric),(phase,metric))
       having count(*)>=5 and max(amount)>min(amount)""")
    delays = ["entry_to_gpu_ns", "return_to_gpu_ns", "native_entry_to_gpu_ns", "native_return_to_gpu_ns"]
    db.execute(f"""create table thresholds as
        with delay_rows as (unpivot command_basics on {",".join(delays)} into name metric value delay_ns)
        select commit_phase,view_kind,metric,count(*) as valid,countif(delay_ns<0) as negative,
        {",".join(f"countif(delay_ns>{ms * 1000000}) as over_{ms}_ms" for ms in [20, 40, 60, 80, 100])},
        median(delay_ns) as median_ns,quantile_cont(delay_ns,.95) as p95_ns,quantile_cont(delay_ns,.99) as p99_ns,max(delay_ns) as max_ns
        from delay_rows group by all""")
    # Compact grouping by one dimension at a time avoids direct comparisons across labels.
    measures = [
        "creation_to_commit_ns",
        "encoding_ns",
        "admission_ns",
        "queue_lock_ns",
        "native_commit_ns",
        "native_cpu_ns",
        "return_to_scheduled_ns",
        "entry_to_gpu_ns",
        "native_return_to_gpu_ns",
        "gpu_execution_ns",
        "kernel_ns",
        "gpu_to_callback_ns",
        "retirement_span_ns",
        "uncovered_since_entry_ns",
        "fx_inflight_before",
        "pending_writers",
        "total_distinct",
        "preceding_commits",
        "allocation_events",
        "pipeline_events",
    ]
    extra = []
    for field in measures:
        extra.extend(
            [
                f"count({field}) as n_{field}",
                f"median({field}) as median_{field}",
                f"quantile_cont({field},.95) as p95_{field}",
                f"max({field}) as max_{field}",
            ]
        )
    db.execute("""create table comparison_rows as select c.*,a.allocation_events,a.pipeline_events
                   from command_basics c left join activity a using (command_id) where c.commit_begin_ns>0""")
    db.execute(f"""create table command_groups as
        select origin_phase,label,view_kind,probe_kind,radiance,face,probe_id,new_transaction,delivery_group,latency_group,
               grouping_id(face,probe_id,new_transaction,delivery_group,latency_group) as grouping_mask,
               count(*) as commands,{",".join(extra)} from comparison_rows
         group by origin_phase,label,view_kind,probe_kind,radiance,grouping sets (
             (latency_group),(face,latency_group),(probe_id,latency_group),(delivery_group),(new_transaction))
         """)


def quality(db):
    def as_dict(query):
        cursor = db.execute(query)
        labels = [r[0] for r in cursor.description]
        return [dict(zip(labels, row)) for row in cursor.fetchall()]

    return {
        "phase_quality": as_dict("""select phase,count(*) as frames,countif(not native_exact) as noncurrent,
       countif(phase_flags & 32=0) as no_focus,countif(phase_flags & 128>0) as drift,
       countif(phase_flags & 2048>0) as recorder_loss,countif(phase_flags & 4096>0) as degraded,
       countif(phase_flags & 8192>0) as changed_surface,countif(phase_flags & 256>0) as config_changed,
       countif(phase_flags & 512>0) as invalid_world,countif(phase_flags & 1024>0) as reset,
       countif(phase_flags & 2>0) as invalid_probe,countif(phase_flags is null) as no_phase_tag,
       countif(packs_bound>0) as bound,countif(started) as starts,countif(started is null) as missing_activity,
       countif(ordinary_outstanding=0 and after_flags & 256>0) as quiescent,
       countif(ordinary_outstanding>0) as outstanding,countif(mode_known=0) as unknown_mode,
       countif(ui_command_id is null) as no_ui_command,countif(actual_ns is null) as no_delivery,
       countif(attempts>1) as multiple_attempts
       from frames group by phase order by min(frame_id)"""),
        "command_quality": as_dict("""select commit_phase,count(*) as commands,countif(frame_id=0) as no_frame,
        countif(native_status=5) as failed,countif(gpu_start_ns is null) as no_gpu,countif(native_commit_ns is null) as no_native,
        countif(scheduled_callback_received_ns is null) as no_scheduled,countif(kernel_ns is null) as no_kernel,
        countif(completed_callback_received_ns is null) as no_handler,countif(queue_id is null) as no_queue,
        countif(command_id in (select command_id from fx_submit)) as fx_submit,
        countif(encoding_ns is null) as no_encoder_envelope,countif(total_distinct is null or opaque=2) as untracked,
        countif(passes_ended<>passes_begun) as pass_mismatch,countif(duplicates>0 or tags>1) as ambiguous_wrapper,
        countif(native_commit_ns<0) as negative_native,countif(native_return_to_gpu_ns<0) as negative_post,
        countif(kernel_ns<0) as negative_kernel,countif(view_kind=3) as ordinary_commands
        from lifecycle where commit_begin_ns>0 group by commit_phase order by min(commit_begin_ns)"""),
        "delivery_quality": as_dict("""select status,count(*) as records,countif(duplicate_time) as duplicate_times,
            countif(registrations>1 or callbacks>1) as ambiguous_keys from presentations group by status order by status"""),
        "scope_quality": as_dict("""select phase,count(*) as scopes,countif(id_rows<>1) as duplicate_ids,
        countif(not valid_children) as invalid_children,countif(inclusive_cpu_ns is null) as missing_cpu,
        countif(exclusive_cpu_ns<0) as negative_exclusive,countif(source_file is null) as unmapped_sources,
        countif(parent_id>0 and parent_id not in (select scope_id from scopes)) as missing_parents
        from scopes group by phase order by phase"""),
    }


QUERIES = {
    "raw/cpu-scopes": "select * from scopes order by sequence",
    "raw/cpu-counters": "select * from counters order by sequence",
    "raw/cpu-command-links": "select * from cpu2_command order by sequence",
    "raw/native-waits": "select * from fx_wait order by sequence",
    "raw/scheduler-locks": "select * from fx_scheduler_lock order by sequence",
    "raw/writer": "select * from fx_writer order by sequence",
    "raw/shared-signals": "select * from fx_signal order by sequence",
    "raw/view-measurements": "select * from cpu_comparisons order by frame_id,view_kind",
    "analysis/cpu-hotspots": "select * from hotspots order by owner,population,cost_rank",
    "analysis/geometry-breakdown": "select * from hotspots where parent_stage='cpu2_geometry' order by owner,population,cost_rank",
    "analysis/lighting-breakdown": "select * from hotspots where parent_stage='cpu2_lighting' order by owner,population,cost_rank",
    "analysis/cpu-cost-drivers": "select * from drivers order by phase,face_pass,metric",
    "analysis/cpu-comparisons": "select * from cpu_distributions order by phase,owner,comparison,metric",
    "analysis/input-matches": "select * from repeated_inputs order by frame_id,counter,operation,source_line,occurrence",
    "analysis/latency-thresholds": "select * from thresholds order by commit_phase,view_kind,metric",
    "analysis/command-comparisons": "select * from command_groups order by origin_phase,label,view_kind,probe_kind,radiance,face,probe_id,new_transaction,delivery_group,latency_group,grouping_mask",
    "analysis/latency-breakdown": """select c.*,s.outstanding,s.executing,s.pending_gpu,s.returned_pending,s.completion_pending,s.retirement_pending
             from comparison_rows c left join snapshots s on s.kind='command' and s.ref=c.command_id and s.boundary='commit_begin_ns'
             where c.longest_delay_ns>60000000 order by c.longest_delay_ns desc,c.command_id""",
    "analysis/gap-classification": """select origin_phase,observed_state,count(*) as gaps,sum(gap_ns)/1e6 as total_ms,
       median(gap_ns)/1e6 as median_ms,max(gap_ns)/1e6 as max_ms from gap_classes group by all order by origin_phase,observed_state""",
    "analysis/resource-analysis": """select origin_phase,label,view_kind,latency_group,count(*) as commands,
       count(total_distinct) as with_plan,sum(sampled_count) as declared_samples,sum(use_rows) as sampled_uses,
       sum(total_distinct) as distinct_registrations,sum(reused_uses) as with_prior_sample,sum(pending_writers) as earlier_writers_pending,
       sum(pending_prior_uses) as prior_pending,sum(allocation_events) as allocations_inside_windows,
       sum(pipeline_events) as pipeline_inside_windows
       from comparison_rows group by all order by origin_phase,label,view_kind,latency_group""",
}


def delivery(db, root):
    import csv

    import numpy as np

    stats = []
    observed = []

    def record(label, lo, hi, stamps):
        x = np.diff(stamps) / 1e6
        if not len(x):
            return
        stats.append(
            {
                "phase": label,
                "start_ns": lo,
                "end_ns": hi,
                "duration_s": (hi - lo) / 1e9,
                "deliveries": len(stamps),
                "fps": len(stamps) * 1e9 / (hi - lo) if hi > lo else None,
                "median_ms": np.median(x),
                "p90_ms": np.percentile(x, 90),
                "p95_ms": np.percentile(x, 95),
                "p99_ms": np.percentile(x, 99),
                "maximum_ms": max(x),
                "jitter_ms": np.mean(abs(np.diff(x))) if len(x) > 1 else None,
                "over_40": int(sum(x > 40)),
                "over_60": int(sum(x > 60)),
                "over_80": int(sum(x > 80)),
            }
        )
        observed.append((label, x))

    for k in (1, 2):
        file = root / "raw" / f"control{k}.csv"
        if file.exists():
            with file.open() as stream:
                data = list(csv.DictReader(stream))
            if data:
                lo, hi = int(data[0]["start_ns"]), int(data[0]["end_ns"])
                stamps = sorted(
                    round(float(r["presented_seconds"]) * 1e9) for r in data if float(r["presented_seconds"]) > 0
                )
                record(f"control{k}", lo, hi, [s for s in stamps if lo <= s < hi])
    for phase, lo, hi in db.execute("select phase,start_ns,end_ns from phases order by start_ns").fetchall():
        stamps = [
            row[0]
            for row in db.execute(
                "select actual_ns from presentations where actual_ns>=? and actual_ns<? order by actual_ns",
                [lo, hi],
            ).fetchall()
        ]
        record(phase, lo, hi, stamps)
    with (root / "analysis/phase-summary.csv").open("w", newline="") as stream:
        writer = csv.DictWriter(stream, list(stats[0]) if stats else ["phase"])
        writer.writeheader()
        writer.writerows(stats)
    return observed


def command_validation(db):
    result = []
    db.execute("""create temp table fx_joins as select name,v0::bigint as id,count(*) as records
        from metrics where name in ('fx_submit','fx_encode','fx_commit_cpu','fx_resources','fx_threads',
             'fx_scheduled','fx_completed','fx_use') group by name,v0""")
    for kind in (
        "fx_submit",
        "fx_encode",
        "fx_commit_cpu",
        "fx_resources",
        "fx_threads",
        "fx_scheduled",
        "fx_completed",
    ):
        missing, duplicate, orphan = db.execute(
            """select
           countif(w.command_id is not null and j.id is null),
           countif(j.records>1),countif(w.command_id is null)
           from (select command_id from wrapper where commit_begin_ns>0) w
           full join (select id,records from fx_joins where name=?) j on j.id=w.command_id""",
            [kind],
        ).fetchone()
        result.append(
            {"name": kind, "missing_for_commit": missing, "duplicate_ids": duplicate, "without_commit": orphan}
        )
    resource = db.execute("""select count(*) from fx_resources r left join (select id,records from fx_joins where name='fx_use') j
                      on j.id=r.command_id where coalesce(j.records,0)<>r.sampled_count""").fetchone()[0]
    return {"command_joins": result, "resource_sample_mismatches": resource}
