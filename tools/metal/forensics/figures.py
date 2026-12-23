"""Generate unsmoothed forensic comparison plots, with explicit sample populations and clocks."""

from __future__ import annotations

import matplotlib as mpl

mpl.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
import pandas as pd
from matplotlib.patches import Rectangle

MS = 1e6
NAVY = "#173D5D"
TEAL = "#007E80"
BLUE = "#2166C6"
ORANGE = "#C35219"
PURPLE = "#7C4F99"
GREY = "#697B85"
GOLD = "#C08A14"
PHASE = {"L1": NAVY, "L2": BLUE, "D1": TEAL, "D2": PURPLE, "B": GOLD, "Metal": ORANGE, "Profiler": "#A6396E"}

mpl.rcParams.update(
    {
        "font.size": 10,
        "axes.spines.right": False,
        "axes.spines.top": False,
        "axes.edgecolor": "#AEC2CF",
        "axes.labelcolor": NAVY,
        "axes.titlecolor": NAVY,
        "text.color": NAVY,
        "axes.grid": True,
        "grid.alpha": 0.22,
        "savefig.dpi": 160,
        "axes.axisbelow": True,
    }
)


def panel(title, note, n=1, m=1, h=3.0):
    fig, axes = plt.subplots(n, m, figsize=(15, n * h + 1.35), layout="constrained", squeeze=False)
    fig.suptitle(title, fontsize=18, weight="bold", ha="left", x=0.008)
    fig.supxlabel(note, fontsize=9, ha="left", x=0.008, color=GREY)
    return fig, axes.ravel()


def save(fig, out, title):
    for ax in fig.axes:
        if not (ax.lines or ax.collections or ax.patches or ax.texts):
            ax.text(0.5, 0.52, "No paired observations", transform=ax.transAxes, ha="center", color=GREY)
        if ax.get_legend_handles_labels()[1]:
            ax.legend(loc="best", fontsize=8, ncol=3, framealpha=0.85)
    fig.savefig(out / (title + ".png"))
    plt.close(fig)


def numeric(series):
    return series.to_numpy(dtype=float, na_value=np.nan)


def scatter(ax, f, x, y, labels):
    for name, color in PHASE.items():
        d = f.loc[f.phase == name, [x, y]].dropna()
        if len(d):
            sx = MS if x.endswith("_ns") else 1
            sy = MS if y.endswith("_ns") else 1
            ax.scatter(numeric(d[x]) / sx, numeric(d[y]) / sy, s=8, c=color, alpha=0.48, label=name, linewidths=0)
    ax.set_xlabel(labels[0])
    ax.set_ylabel(labels[1])


def observed(db, out):
    d = db.execute("""select phase,frame_id,probe_kind,face,radiance,started,cohort,manager_cpu_ns,geometry_cpu_ns,lighting_cpu_ns,
        face_cpu_ns,max_entry_ns,max_native_ns,max_post_return_ns,max_uncovered_ns,ui_end_to_gbuffer_ns,
        next_interval_ns,next_ui_end_interval_ns,next_after_ui_ns,ui_to_next_main_ns,main_first_delay_ns,first_commit_ns
        from combined where started and probe_kind='scene' order by frame_id""").df()
    fig, a = panel(
        "Scene probe CPU, submission and delivery",
        "Each point is a captured face. Delay summaries use the maximum for that view. Ordering and shared workload can induce association.",
        4,
        2,
        2.7,
    )
    for ax, (x, y, xl, yl) in zip(
        a,
        [
            ("manager_cpu_ns", "max_native_ns", "Manager CPU (ms)", "Native commit (ms)"),
            ("manager_cpu_ns", "max_post_return_ns", "Manager CPU (ms)", "Return to GPU start (ms)"),
            ("manager_cpu_ns", "max_uncovered_ns", "Manager CPU (ms)", "Uncovered after entry (ms)"),
            ("max_entry_ns", "next_interval_ns", "Commit to GPU start (ms)", "Next delivery (ms)"),
            ("max_uncovered_ns", "next_interval_ns", "Uncovered after entry (ms)", "Next delivery (ms)"),
            ("next_ui_end_interval_ns", "next_interval_ns", "UI GPU end interval (ms)", "Next delivery (ms)"),
            ("manager_cpu_ns", "ui_to_next_main_ns", "Manager CPU (ms)", "UI to next main entry (ms)"),
            ("manager_cpu_ns", "main_first_delay_ns", "Manager CPU (ms)", "Next main first delay (ms)"),
        ],
    ):
        scatter(ax, d, x, y, (xl, yl))
    save(fig, out, "01-associations")
    fig, a = panel(
        "Where latency accumulates",
        "Observed command envelopes only. The CDF retains the entire tail. Each face point is a maximum over that face’s ordinary commands.",
        3,
        2,
        2.9,
    )
    for name, color in PHASE.items():
        dist = db.execute(
            "select entry_to_gpu_ns,native_return_to_gpu_ns from lifecycle where origin_phase=? and view_kind=3 and entry_to_gpu_ns is not null",
            [name],
        ).df()
        for ax, metric, title in zip(
            a[:2],
            ["entry_to_gpu_ns", "native_return_to_gpu_ns"],
            ["Commit entry to GPU start", "Native return to GPU start"],
        ):
            values = np.sort(numeric(dist[metric].dropna()) / MS)
            if len(values):
                ax.step(
                    values,
                    np.arange(1, len(values) + 1) / len(values),
                    where="post",
                    color=color,
                    label=name,
                    lw=1.3,
                )
            ax.set_xlabel(title + " (ms)")
            ax.set_ylabel("Cumulative fraction")
    bins = [f"{p}{i}" for p in ("I", "R") for i in range(6)]
    for ax, field, title in zip(
        a[2:5],
        ["max_entry_ns", "face_cpu_ns", "max_uncovered_ns"],
        ["Entry to GPU start", "Face CPU", "Uncovered after entry"],
    ):
        for i, k in enumerate(bins):
            x = numeric(d.loc[d.cohort == k, field].dropna()) / MS
            if len(x):
                ax.scatter(
                    i + np.sin(np.arange(len(x)) * 97) * 0.22,
                    x,
                    c=TEAL if i < 6 else ORANGE,
                    s=7,
                    alpha=0.4,
                    linewidths=0,
                )
                ax.hlines(np.median(x), i - 0.31, i + 0.31, lw=2, color=NAVY)
        ax.set_xticks(np.arange(12), bins)
        ax.set_xlabel("Irradiance and radiance face")
        ax.set_ylabel(title + " (ms)")
    gaps = db.execute("select start_ns,gap_ns,observed_state from gap_classes order by gap_id").df()
    for (state, g), color in zip(gaps.groupby("observed_state"), [TEAL, ORANGE, PURPLE, GREY]):
        a[5].scatter((g.start_ns - gaps.start_ns.min()) / 1e9, g.gap_ns / MS, c=color, s=8, alpha=0.5, label=state)
    a[5].set_xlabel("Seconds from first observed gap")
    a[5].set_ylabel("Envelope gap (ms)")
    save(fig, out, "02-latency")
    return d


def waterfall(db, out, ref, stem, title, physical):
    key, frame, commit, _start, end = ref
    if not commit or not end:
        return
    lo, hi = commit - 45_000_000, end + 55_000_000
    rows = db.execute(
        """select command_id,frame_id,label,view_kind,create_begin_ns,commit_begin_ns,native_commit_begin_ns,native_commit_end_ns,
        scheduled_callback_received_ns,gpu_start_ns,gpu_end_ns,completed_callback_received_ns
        from lifecycle where commit_begin_ns between ? and ? or gpu_end_ns>=? and commit_begin_ns<=? order by commit_begin_ns,command_id""",
        [lo, hi, lo, hi],
    ).fetchall()
    fig = plt.figure(figsize=(16, 4.0 + 0.197 * len(rows)), layout="constrained")
    fig.suptitle(f"{title}  /  command {key}  /  frame {frame}", fontsize=18, weight="bold", x=0.01, ha="left")
    fig.supxlabel(
        "Columns are observations on the same host clock. Callback delivery can be late. Pending counts require paired commit and GPU end clocks.",
        x=0.01,
        ha="left",
        fontsize=9,
        color=GREY,
    )
    ax, work, usage = fig.subplots(
        3, 1, sharex=True, gridspec_kw={"height_ratios": [max(4, len(rows) * 0.197), 1.1, 1.3]}
    )
    names = []

    def relative(t):
        return (t - commit) / MS

    for i, (cid, fid, label, view, create, enter, begin, finish, scheduled, g0, g1, handler) in enumerate(rows):
        short = (label or "unknown").replace("Alchemy native ", "").replace("Alchemy production ", "")
        names.append(f"{cid}   {fid}   {short[:48]}")
        color = {1: NAVY, 3: ORANGE, 4: PURPLE}.get(view, TEAL)
        if cid == key:
            ax.axhspan(i - 0.5, i + 0.5, color=GOLD, alpha=0.2)
        for t0, t1, c, lw, tag in [
            (create, enter, GREY, 1, "Creation to commit"),
            (begin, finish, BLUE, 4, "Native commit"),
            (g0, g1, color, 4, None),
        ]:
            if t0 and t1:
                ax.hlines(i, relative(t0), relative(t1), color=c, lw=lw, label=tag if not i else None)
        for t, marker, c, tag in [
            (enter, "|", NAVY, "Commit entry"),
            (finish, ">", BLUE, "Native return"),
            (scheduled, "v", GOLD, "Scheduled callback"),
            (handler, ".", PURPLE, "Completed callback"),
        ]:
            if t:
                ax.plot(relative(t), i, marker=marker, color=c, ms=4, label=tag if not i else None)
    ax.set_yticks(range(len(rows)), names, fontsize=7)
    ax.set_ylim(len(rows), -1)
    ax.set_title(
        "Solid GPU intervals by tag    •    navy main    •    orange ordinary    •    purple shadow    •    teal other",
        loc="left",
        fontsize=10,
    )
    ax.set_xlim(relative(lo), relative(hi))
    for j, (fid, s, e, actual) in enumerate(
        db.execute(
            """select frame_id,manager_start_ns,manager_end_ns,actual_ns from frames where
          manager_start_ns between ? and ? or actual_ns between ? and ?""",
            [lo, hi, lo, hi],
        ).fetchall()
    ):
        if s and e:
            work.hlines(1, relative(s), relative(e), color=ORANGE, lw=6, label="Manager wall" if not j else None)
        if actual:
            work.axvline(relative(actual), color=TEAL, lw=1.3, label="Displayed" if not j else None)
    work.set_yticks([])
    for y, name in enumerate(["pending", "executing"]):
        intervals = []
        for _, _, _, _, _, entry, _, _, _, g0, g1, _ in rows:
            a, b = (entry, g0) if not y else (g0, g1)
            if a and b:
                intervals.extend([(relative(a), 1), (relative(b), -1)])
        if intervals:
            x, dy = zip(*sorted(intervals))
            usage.step(x, np.cumsum(dy), where="post", color=[TEAL, NAVY][y], label=name)
    if physical is not None:
        for record in physical[(physical.start_ns <= hi) & (physical.end_ns >= lo)].itertuples():
            usage.axvspan(
                relative(record.start_ns),
                relative(record.end_ns),
                alpha=0.12,
                color=ORANGE if "idle" in str(record.state).lower() else GREY,
            )
    usage.set_ylabel("Commands")
    usage.set_xlabel("Time from selected commit entry (ms)")
    save(fig, out, stem)


def graph(db, out, key):
    commands = db.execute(
        """select command_id,predecessor_id,frame_id,substr(replace(label,'Alchemy native ',''),1,40)
       from command_basics where queue_id=(select queue_id from command_basics where command_id=?)
       and abs(preceding_commits-(select preceding_commits from command_basics where command_id=?))<=5 order by preceding_commits""",
        [key, key],
    ).fetchall()
    deps = db.execute(
        """select distinct prior_use_id,prior_writer_id,backing_identity,generation,access_flags from dependencies
              where command_id=? order by backing_identity,generation""",
        [key],
    ).fetchall()
    fig, a = panel(
        f"Observed ordering around command {key}",
        "Arrows show submission order or earlier observed access. These links cannot establish hazards, waits or a physical critical path. Sampled resource list may be incomplete.",
        1,
        2,
        h=max(6, 0.27 * len(deps)),
    )
    if commands:
        for i, (cid, prior, frame, label) in enumerate(commands):
            a[0].text(
                0.14,
                -i,
                f"{cid}   /   frame {frame}   /   {label}",
                va="center",
                color=ORANGE if cid == key else NAVY,
                weight="bold" if cid == key else "normal",
            )
            a[0].scatter(0.08, -i, color=ORANGE if cid == key else NAVY, s=32)
            if i:
                a[0].annotate(
                    "", (0.08, -i + 0.08), (0.08, -i + 0.92), arrowprops={"arrowstyle": "->", "color": GREY}
                )
        a[0].set_ylim(-len(commands), 0.7)
        a[0].set_xlim(0, 1.2)
    a[0].set_title("Same queue  /  command ID and stage", loc="left")
    a[1].set_title("Previous access, writer  →  backing and generation  →  access", loc="left")
    for i, (prior, writer, identity, generation, access) in enumerate(deps):
        a[1].text(0.01, -i, f"{prior or '—'}  /  {writer or '—'}", va="center")
        a[1].annotate("", (0.38, -i), (0.30, -i), arrowprops={"arrowstyle": "->", "color": GREY})
        a[1].text(0.4, -i, f"{identity}  /  {generation}", va="center", color=TEAL)
        a[1].annotate("", (0.81, -i), (0.73, -i), arrowprops={"arrowstyle": "->", "color": GREY})
        a[1].text(0.85, -i, {1: "read", 2: "write", 3: "both"}.get(access, "other"), va="center", color=ORANGE)
    a[1].set_ylim(-max(1, len(deps)), 0.8)
    for ax in a:
        ax.axis("off")
    save(fig, out, "05-order-and-access")


def examples(db, out, physical):
    key = db.execute("""select command_id from command_basics where gpu_time_valid and commit_begin_ns>0 and view_kind=3
         and probe_kind='scene' and origin_phase in ('L1','L2','D1','D2','Metal','Profiler')
         order by entry_to_gpu_ns desc,command_id limit 1""").fetchone()
    if not key:
        return

    def ref(cid):
        return db.execute(
            "select command_id,frame_id,commit_begin_ns,gpu_start_ns,gpu_end_ns from lifecycle where command_id=?",
            [cid],
        ).fetchone()

    waterfall(db, out, ref(key[0]), "03-worst", "Longest observed scene-probe entry delay", physical)
    fast = db.execute("select reference_id from matches where delayed_id=?", [key[0]]).fetchone()
    if fast:
        waterfall(db, out, ref(fast[0]), "04-fast", "Matched command with entry delay ≤20 ms", physical)
    graph(db, out, key[0])


def flame(ax, db, frame, title):
    scopes = db.execute(
        """select scope_id,parent_id,name,thread_cpu_begin_ns,thread_cpu_end_ns,source_line from scopes
        where frame_id=? and view_kind=3 and on_manager_thread and inclusive_cpu_ns>0 order by thread_cpu_begin_ns,scope_id""",
        [frame],
    ).fetchall()
    if not scopes:
        return
    origin = min(r[3] for r in scopes)
    length = (max(r[4] for r in scopes) - origin) / MS
    depths = {}
    for sid, parent, name, start, end, line in scopes:
        y = depths[sid] = depths.get(parent, -1) + 1
        x = (start - origin) / MS
        width = (end - start) / MS
        color = [NAVY, TEAL, ORANGE, PURPLE, BLUE][y % 5]
        ax.add_patch(Rectangle((x, y), width, 0.92, facecolor=color, edgecolor="white", linewidth=0.25))
        text = name.removeprefix("cpu2_").replace("_", " ")
        limit = int(165 * width / length)
        if limit >= 6:
            ax.text(
                x + width / 2,
                y + 0.46,
                text if len(text) < limit else text[: limit - 1] + "…",
                va="center",
                ha="center",
                color="white",
                fontsize=8,
            )
    ax.set_xlim(0, length)
    ax.set_ylim(0, max(depths.values()) + 1)
    ax.set_yticks([])
    ax.set_title(f"{title}  /  frame {frame}", loc="left")
    ax.set_xlabel("Manager thread CPU from observed root (ms)")


def cpu(db, out):
    views = db.execute(
        """select * from cpu_comparisons where view_kind=3 and probe_kind='scene' and started order by frame_id"""
    ).df()
    if not len(views):
        return
    fig, a = panel(
        "Measured CPU call hierarchy",
        "Real single-face samples on the manager thread. Width is thread CPU. Blank spans within a parent are outside timed children. See raw/cpu-scopes.csv.gz for narrow events.",
        4,
        1,
        3,
    )
    for ax, face in zip(a, [None, 0, 3, 4]):
        sample = views if face is None else views[(views.face == face) & (views.radiance == 0)]
        sample = sample.dropna(subset=["face_cpu_ns", "next_interval_ns"])
        if not len(sample):
            continue
        if face in (0, 3):
            i = sample.next_interval_ns.idxmax()
            title = f"Irradiance face {face} with longest following delivery ({sample.loc[i, 'next_interval_ns'] / MS:.1f} ms)"
        else:
            i = (sample.face_cpu_ns - sample.face_cpu_ns.median()).abs().idxmin()
            title = ("All scene faces" if face is None else "Irradiance face 4") + " near median face CPU"
        flame(ax, db, int(sample.loc[i, "frame_id"]), title)
    save(fig, out, "06-cpu-hierarchy")
    fig, a = panel(
        "Measured CPU costs by operation",
        "Manager thread only. Scope-exclusive percentages use all geometry or lighting time for ordinary captures in detailed windows. Parent remainder includes unobserved work.",
        1,
        2,
        h=7,
    )
    for ax, stage in zip(a, ["geometry", "lighting"]):
        rows = db.execute(f"""select name,percent_{stage} from hotspots where owner='ordinary' and population='all' and on_manager_thread
                        and percent_{stage} is not null order by percent_{stage} desc,name,source_line limit 16""").fetchall()
        if rows:
            labels, x = zip(*rows)
            ax.barh(range(len(x)), x, color=TEAL if stage == "geometry" else ORANGE)
            ax.set_yticks(range(len(x)), [name.removeprefix("cpu2_").replace("_", " ") for name in labels])
            ax.invert_yaxis()
            ax.set_xlabel("Share of " + stage + " CPU (%)")
    save(fig, out, "07-cpu-costs")
    fig, a = panel(
        "Detailed windows  /  CPU and observed workload",
        "Each point is a scene face. Rows and slots can repeat. Byte and cache counters cover selected paths. See the instrumentation map for exact scopes.",
        5,
        2,
        h=2.5,
    )
    charts = [
        ("probe_id", "face_cpu_ns", "Anonymous probe ID"),
        ("gdraw_indexed_draws", "detail_geometry_ns", "Indexed draws"),
        ("gdraw_material_owner_count", "detail_geometry_ns", "Material owners"),
        ("batch_texture_slots", "detail_geometry_ns", "Texture slots"),
        ("registered_resources", "face_cpu_ns", "Command resource registrations"),
        ("sort_accepted_drawables", "detail_geometry_ns", "Accepted drawables"),
        ("arena_pages_created", "detail_geometry_ns", "Arena pages created"),
        ("arena_published_bytes", "detail_geometry_ns", "Published arena bytes"),
        ("gmaterial_matches_hits", "detail_geometry_ns", "Material hits"),
        ("cache_candidate_preparations", "detail_lighting_ns", "Candidate preparations"),
    ]
    for ax, (x, y, label) in zip(a, charts):
        scatter(
            ax,
            views,
            x,
            y,
            (
                label,
                {"detail_lighting_ns": "Lighting", "detail_geometry_ns": "Geometry", "face_cpu_ns": "Face"}[y]
                + " CPU (ms)",
            ),
        )
    save(fig, out, "08-cpu-drivers")


def transactions(db, out):
    data = db.execute("""select * from transactions where distinct_succeeded=12 and start_seen and finish_seen and probe_kind='scene'
          and phase_count=1 and first_phase in ('L1','L2','D1','D2') and max_delivery_ns is not null order by max_delivery_ns,transaction_id""").df()
    if not len(data):
        return
    fig, a = panel(
        "Complete scene transactions  /  largest and smallest peak delivery interval",
        "Each point is one ordinary face. Time on each column starts at its first observed face. Only transactions spanning all twelve successful faces within one measured arm qualify.",
        4,
        2,
        h=2.3,
    )
    for i, tx in enumerate([data.iloc[-1], data.iloc[0]]):
        rows = db.execute(
            """select * from combined where transaction_id=? and succeeded order by frame_id""",
            [int(tx.transaction_id)],
        ).df()
        t = (rows.face_start_ns - rows.face_start_ns.min()) / MS
        for j, (key, label) in enumerate(
            [
                ("face_cpu_ns", "Face CPU"),
                ("max_entry_ns", "Peak delay"),
                ("max_uncovered_ns", "Uncovered"),
                ("next_interval_ns", "Next delivery"),
            ]
        ):
            ax = a[2 * j + i]
            y = numeric(rows[key]) / MS
            ax.plot(t, y, ls="-", lw=0.8, color=PHASE.get(tx.first_phase, NAVY), marker="o", ms=4)
            ax.set_ylabel(label + " (ms)")
            if not j:
                ax.set_title(f"{tx.first_phase}   /   transaction {tx.transaction_id}   /   probe {tx.probe_id}")
                for x, v, k in zip(t, y, rows.cohort):
                    if np.isfinite(v):
                        ax.annotate(k, (x, v), xytext=(0, 5), textcoords="offset points", ha="center", fontsize=8)
                ax.margins(y=0.18)
            if j == 3:
                ax.set_xlabel("Elapsed (ms)")
    save(fig, out, "09-transactions")


def render(db, root):
    out = root / "plots"
    native = root / "native/gpu-states.csv.gz"
    physical = None
    if native.exists():
        p = pd.read_csv(native)
        if {"start_ns", "end_ns", "state"} <= set(p):
            physical = p
    observed(db, out)
    examples(db, out, physical)
    clients(db, out, physical)
    cpu(db, out)
    transactions(db, out)


def observer(out, delivery):
    order = ["control1", "L1", "D1", "B", "D2", "L2", "Metal", "Profiler", "control2"]
    fig, a = panel(
        "Delivery across instrumentation windows",
        "Each point is a delivery interval with both endpoints within its window. Dark bars show medians. Metal and Profiler phases include setup and teardown. Scene content may drift.",
        2,
        1,
        h=3,
    )
    for name, x in delivery:
        if name not in order:
            continue
        i = order.index(name)
        for ax, vals, label in [
            (a[0], x, "Delivery interval (ms)"),
            (a[1], abs(np.diff(x)), "Absolute change (ms)"),
        ]:
            if not len(vals):
                continue
            ax.scatter(
                i + np.sin(np.arange(len(vals)) * 97) * 0.28,
                vals,
                s=5,
                linewidths=0,
                alpha=0.4,
                c=PHASE.get(name, GREY),
            )
            ax.hlines(np.median(vals), i - 0.34, i + 0.34, color=NAVY, lw=2)
            ax.set_ylabel(label)
            ax.set_xticks(range(len(order)), order)
    save(fig, out, "10-observer")


def clients(db, out, physical):
    if physical is None or physical.empty:
        return
    # Do not bridge the unrecorded time between separate traces or select
    # a command in a hole at the end of one recording.
    if "inside_markers" in physical:
        physical = physical.loc[physical.inside_markers.eq(True)]
    if physical.empty:
        return
    lo, hi = int(physical.start_ns.min()), int(physical.end_ns.max())
    paired = db.execute(
        """select command_id,commit_begin_ns,gpu_start_ns,gpu_end_ns,entry_to_gpu_ns from lifecycle
        where gpu_end_ns>=? and commit_begin_ns<=? order by entry_to_gpu_ns desc,command_id""",
        [lo, hi],
    ).fetchall()
    spans = physical[["start_ns", "end_ns"]].sort_values("start_ns").to_numpy()
    left, right = spans[:, 0], np.maximum.accumulate(spans[:, 1])

    def covered(t):
        j = np.searchsorted(left, t, side="right") - 1
        return j >= 0 and right[j] >= t

    focus = next((row for row in paired if row[1] and row[2] and covered(row[1]) and covered(row[2])), None)
    if focus is None:
        return
    cid, entry, _gpu, finish, delay = focus
    lo = max(lo, entry - 250000000)
    hi = min(hi, finish + 250000000)
    fig, a = panel(
        f"Observed system states and command envelopes near command {cid}",
        "Longest delay with GPU state at both entry and start. State intervals can include work from other clients. Gaps without a native row remain blank.",
        3,
        1,
        h=2.3,
    )
    for i, kind in enumerate(["Pending GPU start", "GPU envelope"]):
        samples = []
        for _, t0, t1, t2, _ in paired:
            x, y = (t0, t1) if i == 0 else (t1, t2)
            if x and y and x < hi and y > lo:
                samples.extend([(x, 1), (y, -1)])
        if samples:
            t, dy = zip(*sorted(samples))
            a[i].step((np.array(t) - entry) / MS, np.cumsum(dy), where="post", color=[TEAL, NAVY][i])
        a[i].set_ylabel(kind + "\ncommands")
    native = physical[(physical.start_ns < hi) & (physical.end_ns > lo)]
    for j, (state, v) in enumerate(native.groupby("state")):
        a[2].hlines(
            np.full(len(v), j),
            (v.start_ns - entry) / MS,
            (v.end_ns - entry) / MS,
            lw=7,
            color=[ORANGE, TEAL, NAVY, PURPLE][j % 4],
        )
    a[2].set_yticks(range(native.state.nunique()), sorted(native.state.unique()))
    for ax in a:
        ax.set_xlim((lo - entry) / MS, (hi - entry) / MS)
        ax.axvspan(0, delay / MS, color=GOLD, alpha=0.12)
    a[2].set_xlabel("Relative to commit entry (ms)")
    save(fig, out, "11-native-states")
