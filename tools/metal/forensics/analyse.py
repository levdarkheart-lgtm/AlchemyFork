"""Regenerate the Phase 2 command, probe and queue evidence from a bounded recorder stream."""

from __future__ import annotations

import argparse
import gzip
import json
import shutil
import tempfile
import time
from pathlib import Path

import duckdb
import queue_state
import reports
import schema as s

HERE = Path(__file__).resolve().parent


def quoted(string):
    return "'" + str(string).replace("'", "''") + "'"


def log(msg):
    print(time.strftime("%H:%M:%S"), msg, flush=True)


def copy(db, path, query):
    db.execute(f"COPY ({query}) TO {quoted(path)} (FORMAT CSV,HEADER true)")


def scalar(db, sql):
    return db.execute(sql).fetchone()[0]


def view(db, name, query):
    db.execute(f'create or replace temp view "{name}" as {query}')


def archive(source, target):
    # Keep the original JSON integers and any unfamiliar event payloads.
    if source.resolve() != target.resolve():
        if source.suffix == ".gz":
            shutil.copyfile(source, target)
        else:
            with source.open("rb") as src, gzip.open(target, "wb", compresslevel=2) as dst:
                shutil.copyfileobj(src, dst, length=1024**2)
    with gzip.open(target, "rb") as stream:
        return json.loads(stream.readline())


def ingest(db, source, root):
    raw = root / "raw"
    src = raw / "diagnostic.jsonl.gz"
    header = archive(source, src)
    if (
        header.get("event") != "header"
        or header.get("schema") != 1
        or header.get("cpu_clock") != "mach_absolute_time_ns"
    ):
        raise ValueError("Expected recorder schema 1 with mach_absolute_time_ns")
    types = {field: t for t, fields in s.EVENTS.items() for field in fields.split()}
    columns = ",".join(f"{quoted(field)}:{quoted(t)}" for field, t in types.items())
    db.execute(f"""create table events as select * from read_json(
       {quoted(src)},format='newline_delimited',columns={{{columns}}},auto_detect=false)""")
    counts = dict(db.execute("select event,count(*) from events group by event order by event").fetchall())
    if (
        counts.get("header") != 1
        or counts.get("footer", 0) > 1
        or scalar(db, f"select count(*) from events where session_id is distinct from {int(header['session_id'])}")
    ):
        raise ValueError("Duplicate headers, multiple footers or mixed sessions")
    if scalar(db, "select count(*) from events where event='metrics' and len(values) is distinct from 8"):
        raise ValueError("Malformed metric width")
    # Validate that a claimed terminal footer is the last record. Read it without a second JSON parse.
    footer = {}
    if counts.get("footer"):
        with gzip.open(src, "rb") as stream:
            last = b""
            while chunk := stream.read(2**20):
                last = (last + chunk)[-65536:]
            footer = json.loads(last.rstrip().splitlines()[-1])
            if footer.get("event") != "footer":
                raise ValueError("Records past footer")
    lanes = ",".join(f'"values"[{i + 1}] as v{i}' for i in range(8))
    db.execute(f"""create table metrics as select name,frame_id,view_kind,view_index,mach_ns,sequence,
       {lanes} from events where event='metrics' order by name,sequence""")
    observed = dict(db.execute("select name,count(*) from metrics group by name order by name").fetchall())
    fields = {name: s.fields(name).split() for name in observed}
    for name in s.base.SCHEMA.keys() | s.FIELDS.keys():
        projections = []
        for i, col in enumerate(s.fields(name).split()):
            signed = col.endswith(("_ns", "_id")) or col in ("queue_submission_index", "thread_id", "phase_code")
            cast = "::bigint" if signed else ""
            projections.append(f'v{i}{cast} as "{col}"')
        # Repeated lifecycle metadata would multiply command joins. Keep every
        # occurrence in raw metrics and suppress ambiguous fields in derived rows.
        unique = {
            "fx_threads",
            "fx_encode",
            "fx_submit",
            "fx_completed",
            "fx_commit_cpu",
            "fx_scheduled",
            "fx_resources",
            "pacing_command",
            "pacing_submit",
        }
        guard = " qualify count(*) over(partition by v0)=1" if name in unique else ""
        view(
            db,
            name,
            f"""select frame_id as tag_frame,view_kind,view_index,mach_ns,sequence,{",".join(projections)}
                 from metrics where name={quoted(name)}{guard}""",
        )
    db.execute("create temp table phase_labels(phase_code bigint, phase varchar)")
    db.executemany("insert into phase_labels values (?,?)", sorted(s.PHASES.items()))
    if not observed.get("aba_phase"):
        raise ValueError("No phase samples")
    if scalar(
        db,
        """select count(*) from (select phase_code from (
        select phase_code,phase_start_ns from aba_phase union all select phase_code,phase_start_ns from aba_transition)
        left join phase_labels using (phase_code) group by phase_code having count(distinct phase_start_ns)>1 or count(phase)=0)""",
    ):
        raise ValueError("Unknown phase or conflicting phase clocks")
    db.execute("""create macro seconds_ns(bits) as case when (bits >> 52) between 1 and 2046 then
         try_cast(round((1+(bits & 4503599627370495::ubigint)::double/4503599627370496.0)*power(2.0,(bits >> 52)::int-1023)*1e9) as bigint) end""")
    db.execute("create macro elapsed(t0,t1) as nullif(t1,0)::bigint-nullif(t0,0)::bigint")
    return {
        "header": header,
        "footer": footer,
        "event_counts": counts,
        "metric_counts": observed,
        "metric_fields": fields,
        "recorder_row_mismatch": footer.get("written") != sum(counts.values()) - 2,
        "unrecognized_metrics": [k for k in observed if s.fields(k).startswith("v0")],
        "view_kind": s.base.VIEWS,
        "phase_flags": s.base.FLAGS,
        "probe_flags": s.base.PROBE,
        "face_flags": s.base.FACE,
        "decision_codes": s.base.DECISION,
    }


def raw_exports(db, root):
    raw = root / "raw"
    copy(db, raw / "metrics.csv.gz", "select * from metrics order by name,sequence")
    for file, names in s.SUBSETS.items():
        labels = ",".join(quoted(name) for name in names.split())
        copy(db, raw / (file + ".csv.gz"), f"select * from metrics where name in ({labels}) order by sequence")
    copy(
        db,
        raw / "markers.csv.gz",
        "select sequence,mach_ns,frame_id,view_kind,view_index,name,reason from events where event='marker' order by sequence",
    )
    copy(
        db,
        raw / "principal-scopes.csv.gz",
        """select sequence,mach_ns,frame_id,view_kind,view_index,name,v0 as start_ns,v1 as end_ns,
        nullif(v2,0) as thread_cpu_ns from metrics where starts_with(name,'cpu_') and
        (not starts_with(name,'cpu_shadow_') or name='cpu_shadow_preparation') order by sequence""",
    )
    copy(
        db,
        raw / "command-events.csv.gz",
        """select sequence,mach_ns,event,frame_id,view_kind,view_index,command_id,label,created,
          caller_frame_id,caller_view_kind,caller_view_index,native_status,native_error_code,gpu_time_valid,
          gpu_start_seconds,gpu_end_seconds,gpu_start_bits,gpu_end_bits,callback_received_ns
          from events where starts_with(event,'command_') order by sequence""",
    )
    copy(db, root / "experiment-phases.csv", "select * from phases order by start_ns")
    for file, query in EXPORTS.items():
        copy(db, root / (file + ".csv" + (".gz" if file.startswith("raw/") else "")), query)


EXPORTS = {
    **reports.QUERIES,
    "analysis/matched-faces": "select * from probe_pairs order by id_i,id_r",
    "raw/geometry-counters": "select * from counters where starts_with(name,'cnt2_g') or starts_with(name,'cnt2_f') or name in ('cnt2_batch','cnt2_signature','cnt2_scene','cnt2_cull','cnt2_sort','cnt2_maps') order by sequence",
    "raw/lighting-counters": "select * from counters where starts_with(name,'cnt2_base') or starts_with(name,'cnt2_projector') or name in ('cnt2_points','cnt2_local','cnt2_map') order by sequence",
    "raw/cache-counters": "select * from counters where name in ('cnt2_arena','cnt2_cache','cnt2_gconstants','cnt2_animated','cnt2_gmaterial') order by sequence",
    "raw/command-buffers": "select * from command_basics order by command_id",
    "raw/resource-objects": "select * from fx_storage order by sequence",
    "raw/resource-textures": "select * from fx_texture order by sequence",
    "raw/resource-dependencies": "select * from dependencies order by sequence",
    "raw/pipeline-events": "select * from fx_pipeline order by sequence",
    "raw/attachments": "select * from fx_attachment order by sequence",
    "raw/attachment-meta": "select * from fx_attachment_meta order by sequence",
    "raw/attachment-storage": "select * from fx_attachment_storage order by sequence",
    "raw/trace-markers": "select * from fx_marker order by sequence",
    "raw/probe-transactions": "select * from transactions order by first_frame",
    "raw/event-index": "select * from event_index order by sequence",
    "analysis/matched-comparisons": "select * from matches order by delayed_ns desc,delayed_id",
    "analysis/pathological-events": "select * from cases order by start_ns,case_id",
    "cases/case-index": "select * from cases order by start_ns,case_id",
    "analysis/gpu-gaps": "select * from gap_classes order by gap_id",
    "raw/iterations": "select * from iterations order by iteration_id",
    "raw/frames": "select * from combined order by frame_id",
    "raw/presentations": "select * from presentations order by actual_ns,callback_sequence,sequence",
    "raw/command-lifecycle": "select * from lifecycle order by command_id",
    "raw/resource-uses": "select * from fx_use order by sequence",
    "raw/resource-retirement": "select * from fx_retire order by sequence",
    "raw/allocation-events": "select * from fx_allocation order by sequence",
    "raw/signposts": "select command_id,frame_id,queue_id,signpost_host_ns from lifecycle where signpost_host_ns>0 order by command_id",
    "raw/waits": "select * from waits order by sequence",
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", type=Path)
    parser.add_argument("--output", type=Path)
    parser.add_argument("--no-plots", action="store_true")
    args = parser.parse_args()
    if not args.output and (args.input or not (HERE.parent / "raw/diagnostic.jsonl.gz").is_file()):
        parser.error("Supply --input and --output for a new import")
    run(args.input, args.output or HERE.parent, not args.no_plots)


def run(source, root, plots=True):
    for subdir in ("raw", "analysis", "plots", "cases"):
        (root / subdir).mkdir(parents=True, exist_ok=True)
    for src in [
        *HERE.glob("*.sql"),
        *(
            HERE / name
            for name in (
                "analyse.py",
                "schema.py",
                "figures.py",
                "queue_state.py",
                "reports.py",
                "locations.json",
                "requirements.txt",
            )
        ),
    ]:
        dst = root / "analysis" / src.name
        if src.resolve() != dst.resolve():
            shutil.copyfile(src, dst)
    base = root / "analysis/base_telemetry.py"
    guide = HERE / "dictionary.md"
    if guide.exists():
        shutil.copyfile(guide, root / "data-dictionary.md")
    if s.BASE.resolve() != base.resolve():
        shutil.copyfile(s.BASE, base)
    with (
        tempfile.TemporaryDirectory(dir=root) as scratch,
        duckdb.connect(
            str(Path(scratch) / "scratch.db"),
            config={"threads": 4, "memory_limit": "12GB", "preserve_insertion_order": False},
        ) as db,
    ):
        log("Decoding recorder")
        qa = ingest(db, source or root / "raw/diagnostic.jsonl.gz", root)
        for sql in ("frames", "lifecycle", "delay"):
            log(sql)
            db.execute((HERE / (sql + ".sql")).read_text())
        log("CPU attribution")
        reports.cpu(db)
        reports.summaries(db)
        qa.update(reports.quality(db))
        qa.update(reports.command_validation(db))
        log("Queue states")
        queue_state.sweep(db, root / "raw/queue-snapshots.csv.gz")
        log("Exporting tables")
        raw_exports(db, root)
        observed = reports.delivery(db, root)
        if plots:
            import figures

            figures.observer(root / "plots", observed)
            figures.render(db, root)
        (root / "analysis/data-quality.json").write_text(json.dumps(qa, indent=2, allow_nan=False) + "\n")


if __name__ == "__main__":
    main()
