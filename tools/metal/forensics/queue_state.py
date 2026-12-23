"""Chronological sweep of observable command states, independent of callback or recorder order."""

from __future__ import annotations

import csv
import gzip

# Start and end are half-open. Avoid retaining unpaired callbacks or incomplete timings as known states.
STATES = {
    "encoder_envelope": ("first_encoder_begin_ns", "last_encoder_end_ns"),
    "created_uncommitted": ("create_end_ns", "coalesce(commit_begin_ns,abandon_ns)"),
    "inside_native": ("native_commit_begin_ns", "native_commit_end_ns"),
    "pending_gpu": ("commit_begin_ns", "gpu_start_ns"),
    "native_returned_pending_gpu": ("native_commit_end_ns", "gpu_start_ns"),
    "scheduled_handler_pending": ("native_commit_begin_ns", "scheduled_callback_received_ns"),
    "executing_envelope": ("gpu_start_ns", "gpu_end_ns"),
    "completion_pending": ("gpu_end_ns", "completed_callback_received_ns"),
    "retirement_pending": ("gpu_end_ns", "retirement_end_ns"),
    "outstanding": ("commit_begin_ns", "gpu_end_ns"),
}


def sweep(db, path):
    # The active sets are normally small even on multi-million-event inputs.
    # Incomplete spans stay unknown. Keep them out of the definite counts.
    db.execute("""create temp table boundaries as
       with earlier as (
          select c.command_id,c.create_begin_ns,c.first_encoder_begin_ns,c.commit_begin_ns,c.commit_end_ns,
             c.native_commit_begin_ns,c.native_commit_end_ns,c.scheduled_callback_received_ns,
             i.ui_gpu_end_ns as preceding_ui_end_ns,c.gpu_start_ns,c.gpu_end_ns
          from (select * from lifecycle where longest_delay_ns>20000000) c
          asof left join ui i on i.ui_entry_ns<c.commit_begin_ns
       )
       select command_id,boundary,stamp from earlier unpivot(stamp for boundary in
            (create_begin_ns,first_encoder_begin_ns,commit_begin_ns,commit_end_ns,native_commit_begin_ns,
             native_commit_end_ns,scheduled_callback_received_ns,preceding_ui_end_ns,gpu_start_ns,gpu_end_ns))
       where stamp>0""")
    # Keep a lean projection to avoid rescanning the wide lifecycle for each state.
    db.execute("""create temp table clocks as select command_id,queue_id,first_encoder_begin_ns,last_encoder_end_ns,
       create_end_ns,abandon_ns,commit_begin_ns,native_commit_begin_ns,native_commit_end_ns,scheduled_callback_received_ns,
       completed_callback_received_ns,gpu_start_ns,gpu_end_ns,retirement_end_ns from lifecycle""")
    streams = []
    for i, (start, end) in enumerate(STATES.values()):
        for instant, op in [(start, 1), (end, 0)]:
            streams.append(f"""select {instant} as stamp,{op} as op,{i} as category,command_id,
                   queue_id,null::varchar as marker from clocks where {start}>0 and {end}>{start}""")
    streams.extend(
        [
            "select gpu_end_ns,2,0,command_id,null,null from clocks where gpu_end_ns>0",
            "select mach_ns,3,available_slots::bigint,command_id,null,'assignment' from pacing_slot_owner",
            "select admission_end_ns,4,pending_groups::bigint,command_id,pending_commands::bigint,'admission' from pacing_main_batch",
            "select mach_ns,4,pending_groups::bigint,command_id,pending_commands::bigint,'retirement' from pacing_main_retire",
            "select stamp,5,null,command_id,null,boundary from boundaries",
            "select start_ns,6,null,gap_id,null,'gap' from gaps",
        ]
    )
    db.execute(" union all ".join(streams) + " order by stamp,op,command_id,category,marker")
    names = list(STATES)
    live = [{} for _ in names]
    depth = {}
    complete = 0
    slots = (None, None)
    tickets = (None, None, None)
    with gzip.open(path, "wt", compresslevel=2, newline="") as stream:
        writer = csv.writer(stream)
        writer.writerow(
            [
                "kind",
                "command_or_gap_id",
                "boundary",
                "mach_ns",
                "ended",
                "latest_assignment_ns",
                "free_slots_at_assignment",
                "main_sample_ns",
                "pending_main_groups",
                "pending_main_commands",
                "queue_depth",
                "oldest_outstanding",
                *names,
                *[name + "_ids" for name in names],
            ]
        )
        while batch := db.fetchmany(65536):
            for stamp, op, category, cid, queue, marker in batch:
                if op in (0, 1):
                    if op:
                        live[category][cid] = stamp
                    else:
                        del live[category][cid]
                    if category == len(names) - 1:
                        depth[queue] = depth.get(queue, 0) + (1 if op else -1)
                elif op == 2:
                    complete += 1
                elif op == 3:
                    slots = stamp, category
                elif op == 4:
                    tickets = stamp, category, queue
                else:
                    writer.writerow(
                        [
                            "command" if op == 5 else "gap",
                            cid,
                            marker,
                            stamp,
                            complete,
                            *slots,
                            *tickets,
                            " ".join(f"{key}={value}" for key, value in depth.items() if value),
                            next(iter(live[-1]), None),
                            *map(len, live),
                            *[" ".join(map(str, group)) for group in live],
                        ]
                    )
    db.execute(
        """create temp table snapshots as select kind,command_or_gap_id::bigint as ref,boundary,mach_ns,
       outstanding::bigint as outstanding,executing_envelope::bigint as executing,
       pending_gpu::bigint as pending_gpu,native_returned_pending_gpu::bigint as returned_pending,
       completion_pending::bigint as completion_pending,retirement_pending::bigint as retirement_pending
       from read_csv(?,header=true,all_varchar=true)""",
        [str(path)],
    )
    db.execute("""create table gap_classes as select g.*,s.outstanding,s.executing,s.pending_gpu,s.returned_pending,
          case when s.returned_pending>0 then 'observed native return awaiting GPU'
               when s.pending_gpu>0 then 'observed commit entry awaiting GPU'
               when s.outstanding=0 then 'no paired pending work observed' else 'unknown' end as observed_state
        from gaps g left join snapshots s on s.kind='gap' and s.ref=g.gap_id""")
