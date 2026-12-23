"""Portable, deterministic static figures for the private pacing evidence packet."""

from __future__ import annotations

import matplotlib as mpl

mpl.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
import pandas as pd
from telemetry import NS, STEADY

MS = 1e6
NAVY, TEAL, ORANGE, PURPLE, GREY = "#153B5E", "#008171", "#C9541D", "#7056A2", "#718292"
COLORS = dict(zip(STEADY, (NAVY, TEAL, ORANGE, PURPLE, "#9A4862")))
mpl.rcParams.update(
    {
        "font.size": 10,
        "font.family": "DejaVu Sans",
        "axes.edgecolor": "#BBC9CE",
        "axes.spines.right": False,
        "axes.spines.top": False,
        "axes.grid": True,
        "axes.axisbelow": True,
        "axes.labelcolor": NAVY,
        "text.color": NAVY,
        "xtick.color": NAVY,
        "ytick.color": NAVY,
        "grid.color": "#DFE7EA",
        "grid.linewidth": 0.55,
        "axes.titleweight": "bold",
        "axes.titlelocation": "left",
        "legend.frameon": False,
        "legend.fontsize": 9,
        "savefig.dpi": 175,
        "savefig.bbox": "tight",
        "savefig.pad_inches": 0.19,
        "path.simplify": False,
    }
)


def caption(fig, title, note):
    fig.suptitle(title, x=0.01, ha="left", fontsize=17, weight="bold")
    fig.supxlabel(note, x=0.01, ha="left", fontsize=9, color="#51655E")


def stack(rows, title, note, h=1.5):
    fig, axes = plt.subplots(rows, figsize=(15, rows * h + 1.5), sharex=True, layout="constrained")
    caption(fig, title, note)
    axes = np.atleast_1d(axes)
    for ax in axes:
        ax.ticklabel_format(useOffset=False, style="plain")
        ax.locator_params(axis="y", nbins=4)
    return fig, axes


def emit(fig, path):
    fig.savefig(path)
    plt.close(fig)


def series(ax, t, y, color=NAVY, label=None, dots=False):
    if not np.isfinite(np.asarray(y, dtype=float)).any():
        return
    ax.plot(
        t,
        y,
        color=color,
        label=label,
        linewidth=0 if dots else 0.7,
        marker="o",
        markersize=2.3 if dots else 1.7,
        alpha=0.9,
    )


def shade(ax, c, labels=False):
    for entry in c.phases:
        phase = entry["phase"]
        start, stop = ((entry[k] - c.zero) / NS for k in ("start_ns", "end_ns"))
        tint = COLORS.get(phase, GREY)
        ax.axvspan(start, stop, color=tint, lw=0, alpha=0.06 if phase in STEADY else 0.14)
        if labels and (phase in STEADY or phase == "warmup"):
            ax.text(
                (start + stop) / 2,
                1.02,
                phase,
                color=tint,
                weight="bold",
                transform=ax.get_xaxis_transform(),
                ha="center",
                va="bottom",
            )


def finalize_axes(axes):
    for ax in axes:
        if not len(ax.lines) and not len(ax.collections):
            ax.text(0.5, 0.45, "No observations", transform=ax.transAxes, ha="center", color=GREY)
        if ax.get_legend_handles_labels()[1]:
            ax.legend(loc="upper left", bbox_to_anchor=(1, 1), borderaxespad=0)


def delivery(out, c, p):
    fig, a = stack(
        5,
        "Observed drawable delivery",
        "Positive presentedTime observations. Rolling windows end at the plotted timestamp. "
        "Grey bands show warm-up, transitions and drain periods.",
        h=1.75,
    )
    for i, (key, divisor, unit) in enumerate(
        (
            ("interval_ns", MS, "Interval\nms"),
            ("rolling_fps", 1, "Last 1 s\nFPS"),
            ("rolling_jitter_ns", MS, "Last 1 s jitter\nms"),
            ("callback_delay_ns", MS, "Callback delay\nms"),
            ("present_minus_gpu_end_ns", MS, "Present − GPU end\nms"),
        )
    ):
        a[i].set_ylabel(unit)
        shade(a[i], c, not i)
        for phase, d in p.groupby("phase", sort=False):
            series(a[i], (d.actual_ns - c.zero) / NS, d[key] / divisor, COLORS.get(phase, GREY), dots=True)
    a[-1].set_xlabel("Elapsed time since warm-up began (s)")
    finalize_axes(a)
    emit(fig, out / "01-delivery.png")


def aligned(out, c, f, p, phase=None):
    if phase:
        record = next(s for s in c.phases if s["phase"] == phase)
        start = (record["start_ns"] - c.zero) / NS + max(0, (record["duration_s"] - 20) / 2)
        stop = start + min(20, record["duration_s"])
        f = f[((f.start_mach_ns - c.zero) / NS).between(start, stop)]
        p = p[((p.actual_ns - c.zero) / NS).between(start, stop)]
    name = f" • {phase} central window" if phase else " • entire recording"
    fig, a = stack(
        13,
        "Delivery and associated work" + name,
        "Display points use the observed presentation time. Work and wait values use their originating "
        "viewer iteration start. GPU values are tagged command interval unions.\n"
        "A wait span can include runnable work. Scheduler occupancy counts submissions. "
        "Probe CPU and shadow CPU overlap. Missing measurements stay blank.",
        h=1.22,
    )
    if not phase:
        for i, ax in enumerate(a):
            shade(ax, c, i == 0)
    t = (f.start_mach_ns - c.zero) / NS

    def track(i, key, color, label=None, divisor=MS, dots=False):
        series(a[i], t, f[key] / divisor, color, label, dots or not phase)

    series(a[0], (p.actual_ns - c.zero) / NS, p.interval_ns / MS, COLORS.get(phase, NAVY), dots=not phase)
    track(1, "main_gpu_ns", NAVY)
    track(2, "ordinary_gpu_ns", ORANGE)
    track(3, "manager_cpu_ns", TEAL)
    track(4, "ordinary_shadow_cpu_ns", ORANGE, "Probe", dots=True)
    track(4, "main_shadow_cpu_ns", NAVY, "Main", dots=True)
    for i, (field, value, label, color) in enumerate(
        (
            ("default_probe", 1, "Default", TEAL),
            ("default_probe", 0, "Scene", ORANGE),
            ("radiance", 0, "Irradiance", PURPLE),
            ("radiance", 1, "Radiance", NAVY),
        )
    ):
        mask = f[field] == value
        series(a[5 + i // 2], t[mask], f["probe_id" if i < 2 else "face"][mask], color, label, True)
    a[6].set_yticks(range(6))
    track(7, "required_main_pressure_ns", NAVY, "Pressure")
    track(7, "threshold_ns", ORANGE, "Threshold")
    for d, label, color in ((1, "Frozen", GREY), (3, "Held", TEAL), (4, "Admit", NAVY), (5, "Denied", ORANGE)):
        mask = f.decision == d
        series(a[8], t[mask], f.decision[mask], color, label, True)
    a[8].set_yticks([1, 3, 4, 5])
    track(9, "committed_not_gpu_ended", NAVY, "GPU pending", 1)
    track(9, "scheduler_peak", TEAL, "Scheduler peak", 1)
    track(10, "slot_ns", TEAL, "Slot")
    track(10, "fence_ns", ORANGE, "Fence")
    track(11, "drawable_ns", NAVY)
    track(12, "upload_bytes", TEAL, "Admitted", 1024**2)
    for ax, label in zip(
        a,
        (
            "Presented\nms",
            "Main-tag GPU\nms",
            "Probe GPU\nms",
            "Manager CPU\nms",
            "Shadow CPU\nms",
            "Probe ID",
            "Cube face",
            "Budget\nms",
            "Decision",
            "In flight\ncount",
            "Wait span\nms",
            "Drawable\nms",
            "Uploads\nMiB",
        ),
    ):
        ax.set_ylabel(label)
    if phase:
        a[0].set_xlim(start, stop)
    a[-1].set_xlabel("Elapsed time since warm-up began (s)")
    finalize_axes(a)
    emit(fig, out / ("02-aligned.png" if not phase else f"03-detail-{phase}.png"))


def workload(out, c, f):
    fig, a = stack(
        10,
        "Admission, streaming and scene observations",
        "Each point uses its viewer iteration start. Pending age counts budget frames. "
        "The shadow batch count is a main-view workload proxy. Camera drift uses the recorder tolerance.",
    )
    charts = (
        ("main_busy", "Main busy", 1),
        ("pending_age", "Request age\nframes", 1),
        ("held_credit", "Continuation", 1),
        ("aged", "Aged admit", 1),
        ("uploads", "Texture uploads\ncount", 1),
        ("upload_bytes", "Texture uploads\nMiB", 2**20),
        ("main_shadow_batches", "Shadow batches\ncount", 1),
        ("visible_avatars", "Visible avatars\ncount", 1),
        ("main_visible", "Visible probes\ncount", 1),
        ("camera_drift", "Camera drift", 1),
    )
    for i, (key, ylab, div) in enumerate(charts):
        shade(a[i], c, labels=i == 0)
        a[i].set_ylabel(ylab)
        for phase, d in f.groupby("phase", sort=False):
            series(a[i], (d.start_mach_ns - c.zero) / NS, d[key] / div, COLORS.get(phase, GREY), dots=True)
    a[-1].set_xlabel("Elapsed time since warm-up began (s)")
    finalize_axes(a)
    emit(fig, out / "04-workload.png")


def distributions(out, p, rates):
    d = p[p.phase.isin(STEADY) & (p.within_phase == 1)]
    if not len(d):
        return
    fig, a = plt.subplots(2, 1, figsize=(12, 8), layout="constrained")
    caption(
        fig,
        "Delivered frame interval distributions",
        "Every positive presentation with a predecessor in the same arm. Histograms use shared bins and within-arm probabilities.",
    )
    bins = np.histogram_bin_edges(d.interval_ns / MS, bins=min(300, max(40, len(d) // 20)))
    for phase, v in d.groupby("phase", sort=False):
        x = np.sort(v.interval_ns.to_numpy() / MS)
        a[0].hist(
            x,
            bins=bins,
            weights=np.ones(len(x)) / len(x),
            histtype="step",
            linewidth=1.65,
            color=COLORS[phase],
            label=f"{phase}  n={len(x):,}",
        )
        a[1].step(
            x, np.arange(1, len(x) + 1) / len(x), where="post", linewidth=1.6, color=COLORS[phase], label=phase
        )
    a[0].set_ylabel("Fraction per bin")
    a[1].set_ylabel("Cumulative fraction")
    for ax in a:
        ax.set_xlabel("Presented interval (ms)")
        ax.legend()
    emit(fig, out / "05-distributions.png")

    fig, a = stack(
        d.phase.nunique(),
        "Refresh alignment and present-command GPU completion",
        "0.5 ms bins with full samples. Vertical guides use the supplied refresh references. "
        "GPU end is a proxy for readiness. Tick alignment does not identify a fixed display rate.",
        h=2.6,
    )
    max_ms = max(120, np.ceil(np.percentile(d.interval_ns / MS, 99.9) / 20) * 20)
    bins = np.arange(0, min(500, max_ms) + 0.5, 0.5)
    for ax, (phase, v) in zip(a, d.groupby("phase", sort=False)):
        ax.set_ylabel(phase + "\ncount")
        for hz in rates:
            for i, line in enumerate(np.arange(1000 / hz, bins[-1], 1000 / hz)):
                ax.axvline(line, color=GREY, lw=0.9, ls="--", label=f"{hz:g} Hz" if not i else None)
        for key, color, title in (
            ("gpu_end_interval_ns", GREY, "GPU end"),
            ("interval_ns", COLORS[phase], "Displayed"),
        ):
            x = v[key].dropna().to_numpy() / MS
            if len(x):
                outside = int(((x < 0) | (x > bins[-1])).sum())
                ax.hist(x, bins=bins, color=color, histtype="step", lw=1.2, label=f"{title} ({outside} outside)")
    a[-1].set_xlabel("Interval (ms)")
    finalize_axes(a)
    emit(fig, out / "06-refresh-grid.png")


def spectral(out, acf, powers):
    keys = [
        ("interval_ns", "Presentation"),
        ("loop_interval_ns", "Loop"),
        ("ordinary_gpu_ns", "Probe GPU"),
        ("manager_cpu_ns", "Manager CPU"),
        ("new_credit", "New credit"),
        ("required_main_pressure_ns", "Pressure"),
    ]
    for name, records, field, domain, title, xlabel, note in (
        (
            "07-autocorrelation",
            acf,
            "pearson_r",
            None,
            "Frame autocorrelation",
            "Lag (frames)",
            "Pearson correlation of observed pairs. Presentation lags use delivery order. Other lags use display IDs.",
        ),
        (
            "08-frame-spectrum",
            powers,
            "power",
            "frames",
            "Frame-index spectra",
            "Period (frames, logarithmic)",
            "Mean-centred periodograms. Missing frame IDs use Lomb–Scargle. See periodicity.csv for peaks and tested periods.",
        ),
        (
            "09-wall-spectrum",
            powers,
            "power",
            "seconds",
            "Wall-clock spectra",
            "Period (seconds, logarithmic)",
            "Lomb–Scargle using actual event times, with at least three cycles per arm. Peaks are descriptive.",
        ),
    ):
        if not records:
            continue
        df = pd.DataFrame(records)
        if domain:
            df = df[df.domain == domain]
        fig, a = stack(len(keys), title, note, h=1.65)
        for ax, (key, label) in zip(a, keys):
            ax.set_ylabel(label + ("\npower" if domain else "\nr"))
            for phase in STEADY:
                d = df[(df.metric == key) & (df.phase == phase)]
                if len(d):
                    ax.plot(d.period if domain else d.lag, d[field], lw=1.05, color=COLORS[phase], label=phase)
            if domain:
                ax.set_xscale("log")
            else:
                ax.axhline(0, color=GREY, lw=0.7)
        a[-1].set_xlabel(xlabel)
        finalize_axes(a)
        emit(fig, out / f"{name}.png")


def correlations(out, lag):
    if not lag:
        return
    df = pd.DataFrame(lag)
    d = df[df.target == "interval_ns"]
    fig, axes = plt.subplots(d.phase.nunique(), 1, figsize=(13, 4.5 * d.phase.nunique() + 1), layout="constrained")
    caption(
        fig,
        "Work and delivered intervals at different offsets",
        "Positive lag pairs work in frame i with the interval ending at presentation of i + lag. "
        "Grey means unavailable or constant. Associations do not establish cause.",
    )
    labels = d.source.unique()
    cmap = mpl.colormaps["RdBu_r"].with_extremes(bad="#E6EBF0")
    for (phase, v), ax in zip(d.groupby("phase", sort=False), np.atleast_1d(axes)):
        values = v.pivot(index="source", columns="lag", values="pearson_r").reindex(labels)
        im = ax.imshow(values.to_numpy(dtype=float), vmin=-1, vmax=1, cmap=cmap, aspect="auto")
        ax.grid(False)
        ax.set_yticks(range(len(labels)), [s.removesuffix("_ns").replace("_", " ") for s in labels])
        ax.set_xticks(range(len(values.columns)), values.columns)
        ax.set_title(phase + "   /   logical frame offset")
        fig.colorbar(im, ax=ax, label="Pearson r", aspect=30, shrink=0.8)
    emit(fig, out / "10-lag-correlation.png")


def waterfall(out, c, f, p):
    # Pick disjoint 1 s observations nearest the fast and slow deciles, retaining tails elsewhere.
    phase_list = [entry for entry in c.phases if entry["phase"] in STEADY]
    for entry in phase_list:
        phase, start = entry["phase"], entry["start_ns"]
        x = p[(p.phase == phase) & (p.within_phase == 1)]
        windows = x.groupby(((x.actual_ns - start) // NS).astype(int)).interval_ns.agg(["count", "mean"])
        windows = windows[(windows["count"] >= 3) & (windows.index < int(entry["duration_s"]))]
        if not len(windows):
            continue
        fig, axes = plt.subplots(2, 1, figsize=(15, 8), layout="constrained")
        caption(
            fig,
            phase + "   /   CPU, GPU and presentation overlap",
            "One-second windows nearest the 10th and 90th percentiles of block mean interval. "
            "Intervals at the edges are clipped. Work can overlap within each GPU row.",
        )
        for ax, q in zip(axes, (0.1, 0.9)):
            k = (windows["mean"] - windows["mean"].quantile(q)).abs().idxmin()
            t0, t1 = start + k * NS, start + (k + 1) * NS
            ax.set_title(
                f"Block P{q * 100:.0f}   /   {k:g}–{k + 1:g} s into {phase}   /   mean delivery {windows.loc[k, 'mean'] / MS:.2f} ms"
            )
            bars = [[] for _ in range(8)]

            def segment(row, b, e, bars=bars, t0=t0, t1=t1):
                if not pd.isna(b) and not pd.isna(e) and b < t1 and e > t0:
                    bars[row].append(((b - t0) / MS, (e - b) / MS))

            for _, r in f[(f.end_mach_ns > t0) & (f.start_mach_ns < t1)].iterrows():
                segment(0, r.start_mach_ns, r.end_mach_ns)
                segment(1, r.manager_start_ns, r.manager_end_ns)
            for cmd in c.command.values():
                if cmd.get("gpu_time_valid"):
                    idx = 5 if cmd.get("presentation_command") else {1: 2, 3: 3, 4: 4}.get(cmd["view_kind"], 6)
                    segment(idx, cmd["gpu_start_ns"], cmd["gpu_end_ns"])
            for idx, intervals in enumerate(bars[:-1]):
                ax.broken_barh(
                    intervals,
                    (idx - 0.34, 0.68),
                    facecolors=(NAVY, ORANGE, NAVY, ORANGE, PURPLE, TEAL, GREY)[idx],
                    edgecolors="white",
                    linewidths=0.35,
                )
            visible = p[(p.actual_ns >= t0) & (p.actual_ns < t1)]
            for t in (visible.actual_ns - t0) / MS:
                ax.axvline(t, color=COLORS[phase], alpha=0.3, lw=0.85)
                ax.scatter(t, 7, color=COLORS[phase], marker="D", s=18)
            ax.set_yticks(
                range(8),
                [
                    "Viewer wall",
                    "Probe manager wall",
                    "GPU · main tag",
                    "GPU · ordinary",
                    "GPU · shadow worker",
                    "GPU · present",
                    "GPU · other",
                    "Presented",
                ],
            )
            ax.set_ylim(7.7, -0.7)
            ax.set_xlim(0, 1000)
            ax.set_xlabel("Time within selected window (ms)")
        emit(fig, out / f"11-overlap-{phase}.png")


def render(out, c, f, p, rates, acf, powers, lag):
    out.mkdir(parents=True, exist_ok=True)
    if not len(f) or not len(p):
        return
    delivery(out, c, p)
    aligned(out, c, f, p)
    for phase in STEADY:
        if (f.phase == phase).any():
            aligned(out, c, f, p, phase)
    workload(out, c, f)
    distributions(out, p, rates)
    spectral(out, acf, powers)
    correlations(out, lag)
    waterfall(out, c, f, p)
