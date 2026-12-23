"""Regenerate Alchemy pacing tables and plots from one loss-aware diagnostic stream."""

from __future__ import annotations

import argparse
import json
import math
import shutil
from collections import Counter
from pathlib import Path

import numpy as np
import pandas as pd
from scipy import signal
from telemetry import FLAGS, NA, NS, STEADY, Capture, save, union_ns

MS = 1_000_000
CANDIDATES = (2, 3, 6, 8, 12, 16, 20, 24, 32, 36, 40, 48, 52, 60)
COSTS = (
    "interval_ns",
    "loop_interval_ns",
    "required_main_cpu_ns",
    "all_gpu_ns",
    "main_gpu_ns",
    "main_batch_gpu_ns",
    "shadow_batch_gpu_ns",
    "manager_cpu_ns",
    "ordinary_gpu_ns",
    "ordinary_shadow_cpu_ns",
    "slot_ns",
    "fence_ns",
    "drawable_ns",
    "new_credit",
    "required_main_pressure_ns",
    "main_busy",
    "pending_age",
)
LAGS = (
    "manager_cpu_ns",
    "committed_not_gpu_ended",
    "main_batch_gpu_ns",
    "ordinary_gpu_ns",
    "ordinary_shadow_cpu_ns",
    "main_gpu_ns",
    "commit_interval_ns",
    "scheduler_peak",
    "in_flight_before_slot",
    "slot_ns",
    "fence_ns",
    "drawable_ns",
    "required_main_pressure_ns",
    "prior_main_group_ns",
    "main_shadow_cpu_ns",
    "loop_interval_ns",
    "manager_ns",
    "upload_bytes",
    "new_credit",
)
COLUMNS = set(
    COSTS
    + LAGS
    + (
        "main_visible_list",
        "main_visible_groups",
        "ordinary_visible_list",
        "start_mach_ns",
        "end_mach_ns",
        "actual_ns",
        "presentation_in_phase",
        "frame_id",
        "transaction_id",
        "decision",
        "started",
        "face",
        "default_probe",
        "radiance",
        "dynamic",
        "held_credit",
        "aged",
        "deferred",
        "sh_wall_ns",
        "filter_wall_ns",
        "probe_id",
        "hero_faces",
        "scheduler_full",
        "reconstructed_busy",
        "budget_interval_ns",
        "optional_cpu_ns",
        "threshold_ns",
        "visible_avatars",
        "main_shadow_batches",
        "face_cpu_ns",
        "face_ns",
        "ordinary_shadow_wall_ns",
        "sh_gpu_ns",
        "filter_gpu_ns",
        "main_visible",
        "gpu_end_interval_ns",
        "present_minus_gpu_end_ns",
        "uploads",
        "memory_pressure",
        "pressure_requests",
        "queued_requests",
        "ordinary_outstanding",
        "sampled_count",
        "has_radiance",
        "has_sh",
        "configured_probe_count",
        "ssr_ready",
        "region_change",
        "after_quiescent",
        "after_frozen",
        "manager_start_ns",
        "manager_end_ns",
        "cpu_display_and_end_frame_ns",
        "gpu_end_interval_ns",
        "frame_id",
        "new_transaction",
        "main_visible",
        "hero_ready",
        "submit_ns",
        "commit_ns",
        "fading",
        "incomplete",
        "unpublished_pairs",
        "ready",
        "optional_views_in_flight",
        "ordinary_timed_commands",
        "mode_known",
        "effective_mode",
        "interpolation_enabled",
        "edr",
        "vsync",
        "assigned",
        "optional_cpu_ns",
        "manager_ns",
        "cpu_idle_ns",
        "after_invalid",
        "end_overhead_ns",
        "begin_overhead_ns",
        "queued",
        "written",
        "dropped",
        "shadow_join_ns",
        "reuse_ns",
        "cpu_unattributed_wall_ns",
        "committed_not_gpu_ended",
        "scene_w",
        "scene_h",
        "drawable_w",
        "drawable_h",
        *FLAGS,
    )
)
PRESENT_COLUMNS = (
    "actual_ns",
    "interval_ns",
    "interval_delta_ns",
    "within_phase",
    "frame_id",
    "rolling_fps",
    "rolling_jitter_ns",
    "callback_delay_ns",
    "present_minus_gpu_end_ns",
    "gpu_end_interval_ns",
    "commit_interval_ns",
    "duplicate_timestamp",
    "duplicate_id",
)


def table(records, required):
    frame = pd.DataFrame.from_records(records)
    return frame.reindex(columns=["phase", *sorted(required)])


def clean(a):
    x = np.asarray(a, dtype=float)
    return x[np.isfinite(x)]


def percentile(values, p):
    s = clean(values)
    return float(np.percentile(s, p)) if len(s) else None


def corr(x, y):
    x, y = np.asarray(x, dtype=float), np.asarray(y, dtype=float)
    ok = np.isfinite(x) & np.isfinite(y)
    n = int(ok.sum())
    if n < 3 or not np.ptp(x[ok]) or not np.ptp(y[ok]):
        return n, None
    return n, float(np.corrcoef(x[ok], y[ok])[0, 1])


def summarize(ms):
    x = clean(ms)
    r = {"intervals": len(x)}
    if not len(x):
        return r
    for p in (1, 5, 25, 50, 75, 90, 95, 99, 99.9):
        if p != 99.9 or len(x) >= 1000:
            r[f"p{p}_ms"] = np.percentile(x, p)
    slowest_mean = np.mean(np.sort(x)[-math.ceil(len(x) / 100) :])
    r.update(
        mean_ms=x.mean(),
        min_ms=x.min(),
        max_ms=x.max(),
        median_ms=r["p50_ms"],
        std_ms=x.std(),
        mad_ms=np.median(abs(x - r["p50_ms"])),
        cv=x.std() / x.mean() if x.mean() else None,
        one_percent_low_fps=1000 / slowest_mean if slowest_mean else None,
    )
    if len(x) > 1:
        r.update(jitter_ms=np.mean(abs(np.diff(x))), rms_delta_ms=np.sqrt(np.mean(np.diff(x) ** 2)))
    for threshold in (50, 66.67, 83.33, 100, 150):
        r[f"over_{threshold}_ms"] = int((x > threshold).sum())
    return r


def uncertainty(t, x, duration, seed=140):
    """Resample complete 10 s wall-clock blocks and keep adjacent deltas inside each block."""
    count = int(duration // 10)
    if count < 8:
        return {}
    blocks = [x[(10 * i <= t) & (t < 10 * (i + 1))] for i in range(count)]
    if any(len(block) < 3 for block in blocks):
        return {}
    rng = np.random.default_rng(seed)
    result = {k: [] for k in ("mean_ms", "median_ms", "p95_ms", "p99_ms", "jitter_ms")}
    for idx in rng.integers(count, size=(1000, count)):
        sample = np.concatenate([blocks[i] for i in idx])
        delta = np.concatenate([abs(np.diff(blocks[i])) for i in idx])
        median, p95, p99 = np.percentile(sample, [50, 95, 99])
        for key, value in zip(result, (np.mean(sample), median, p95, p99, delta.mean())):
            result[key].append(value)
    return {k: np.array(v) for k, v in result.items()}


def shifted(f, metric, lag):
    """Index is the true display ID. Missing frame IDs must not compress offsets."""
    return f[metric].reindex(f.index + lag).to_numpy(dtype=float)


def lags(phase, f):
    pairs = [(m, "interval_ns") for m in LAGS]
    pairs.extend(
        (m, "new_credit")
        for m in (
            "required_main_pressure_ns",
            "budget_interval_ns",
            "main_busy",
            "loop_interval_ns",
            "optional_cpu_ns",
            "manager_cpu_ns",
        )
    )
    pairs.extend(
        [
            ("manager_cpu_ns", "budget_interval_ns"),
            ("optional_cpu_ns", "budget_interval_ns"),
            ("manager_cpu_ns", "main_busy"),
            ("required_main_pressure_ns", "main_busy"),
        ]
    )
    for x, y in pairs:
        for lag in range(-15, 16):
            n, r = corr(f[x], shifted(f, y, lag))
            yield {"phase": phase, "source": x, "target": y, "lag": lag, "pairs": n, "pearson_r": r}


def periodic(phase, f, p):
    """Use complete physical presentation order or logical frame IDs. No gap filling."""
    acf, peaks, powers, phases = [], [], [], []
    for metric in COSTS:
        if metric == "interval_ns":
            data = p[["actual_ns", metric]].reset_index(drop=True)
            clock = "actual_ns"
        else:
            data = f
            clock = "start_mach_ns"
        series = data[metric].astype(float)
        valid = series.notna() & data[clock].notna()
        x = series[valid].to_numpy()
        if len(x) < 8 or not np.ptp(x):
            peaks.append({"phase": phase, "metric": metric, "n": len(x), "status": "constant_or_insufficient"})
            continue
        idx = data.index[valid].to_numpy(dtype=float)
        t = data.loc[valid, clock].to_numpy(dtype=float) / NS
        t -= t[0]
        idx -= idx[0]
        for lag in range(1, min(150, int(idx[-1])) + 1):
            n, r = corr(series, shifted(data, metric, lag))
            acf.append(
                {
                    "phase": phase,
                    "metric": metric,
                    "lag": lag,
                    "pairs": n,
                    "pearson_r": r,
                    "candidate": lag in CANDIDATES,
                }
            )
        for domain, clock_values in (("frames", idx), ("seconds", t)):
            span = clock_values[-1]
            if span <= 0 or np.any(np.diff(clock_values) < 0):
                continue
            # At least three cycles. Half the mean observation rate is a search bound,
            # not a claim of a Nyquist limit on an irregular grid.
            min_freq, max_freq = 3 / span, (len(x) - 1) / (2 * span)
            freq = np.linspace(min_freq, max_freq, min(4096, len(x)))
            candidates = [1 / a for a in CANDIDATES if min_freq <= 1 / a <= max_freq and domain == "frames"]
            freq = np.unique(np.r_[freq, candidates])
            if domain == "frames" and np.all(np.diff(idx) == 1):
                # Include the exact Nyquist point. FFT uses a rectangular window.
                z = x - x.mean()
                nfft = 2 * len(z)
                fft = np.fft.rfft(z, n=nfft)
                freq = np.fft.rfftfreq(nfft)
                power = 2 * abs(fft) ** 2 / (len(x) * np.dot(z, z))
                power[-1] *= 0.5
                power, freq = power[freq >= min_freq], freq[freq >= min_freq]
            else:
                z = x - x.mean()
                power = np.concatenate(
                    [
                        signal.lombscargle(clock_values, z, 2 * np.pi * part, normalize=True)
                        for part in np.array_split(freq, math.ceil(len(freq) / 128))
                    ]
                )
            finite = np.isfinite(power)
            power, freq = power[finite], freq[finite]
            if not len(freq):
                continue
            basis = {"phase": phase, "metric": metric, "domain": domain}
            for hz, ampl in zip(freq, power):
                powers.append(dict(**basis, frequency=hz, period=1 / hz, power=ampl))
            positions = signal.find_peaks(np.r_[-1, power, -1])[0] - 1
            top = sorted(positions, key=lambda i: -power[i])[:5]
            for rank, i in enumerate(top, 1):
                peaks.append(
                    dict(
                        **basis,
                        n=len(x),
                        rank=rank,
                        frequency=freq[i],
                        period=1 / freq[i],
                        power=power[i],
                        frequency_ratio=freq[i] / freq[top[0]],
                    )
                )
            if domain == "frames":
                for expected in CANDIDATES:
                    if not min_freq <= 1 / expected <= max_freq:
                        continue
                    i = np.argmin(abs(freq - 1 / expected))
                    peaks.append(
                        dict(
                            **basis,
                            n=len(x),
                            candidate=expected,
                            frequency=freq[i],
                            period=1 / freq[i],
                            power=power[i],
                        )
                    )
    # Relative phase of a single sinusoid fitted at the dominant delivery frequency.
    # Shared absolute clock, separate wall observation times.
    ref = next(
        (v for v in peaks if v.get("domain") == "seconds" and v.get("rank") == 1 and v["metric"] == "interval_ns"),
        None,
    )
    if ref:
        offset = None
        for metric in COSTS:
            times, values = (
                (p.actual_ns, p.interval_ns) if metric == "interval_ns" else (f.start_mach_ns, f[metric])
            )
            ok = times.notna() & values.notna()
            if ok.sum() < 8 or not np.ptp(values[ok].to_numpy()):
                continue
            angle = (times[ok].to_numpy() - p.actual_ns.iloc[0]) / NS * (2 * np.pi * ref["frequency"])
            matrix = np.column_stack((np.ones_like(angle), np.cos(angle), np.sin(angle)))
            target = values[ok].to_numpy(dtype=float)
            coeff = np.linalg.lstsq(matrix, target, rcond=None)[0]
            rad = np.arctan2(coeff[2], coeff[1])
            if offset is None:
                offset = rad
            phases.append(
                {
                    "phase": phase,
                    "metric": metric,
                    "frequency_hz": ref["frequency"],
                    "relative_peak_deg": (np.degrees(rad - offset) + 180) % 360 - 180,
                    "amplitude": np.hypot(*coeff[1:]),
                    "explained_fraction": 1 - np.var(target - matrix @ coeff) / np.var(target),
                }
            )
    return acf, peaks, powers, phases


def conditions(phase, f):
    burst = percentile(f.upload_bytes[f.upload_bytes > 0], 90)
    groups = {
        "no_capture": f.started == 0,
        "capture": f.started == 1,
        "default": f.default_probe == 1,
        "scene": f.default_probe == 0,
        "dynamic": f.dynamic == 1,
        "irradiance": f.radiance == 0,
        "radiance": f.radiance == 1,
        "sh": f.sh_wall_ns.notna(),
        "filter": f.filter_wall_ns.notna(),
        "new_transaction": f.new_transaction == 1,
        "continuation": f.new_transaction == 0,
        "deferred": f.deferred == 1,
        "aged": f.aged == 1,
        "held": f.held_credit == 1,
        "hero": f.hero_faces > 0,
        "main_busy": f.main_busy == 1,
        "main_free": f.main_busy == 0,
        "scheduler_full": f.scheduler_full == 1,
        "upload_burst": f.upload_bytes >= (burst or np.inf),
    }
    for i in range(6):
        groups[f"face_{i}"] = f.face == i
        for name, val in (("irradiance", 0), ("radiance", 1)):
            groups[f"{name}_{i}"] = (f.face == i) & (f.radiance == val)
    for lag in range(4):
        target = shifted(f, "interval_ns", lag) / MS
        for group, mask in groups.items():
            n = int(mask.sum())
            row = {
                "phase": phase,
                "cohort": group,
                "lag": lag,
                "cohort_frames": n,
                "upload_burst_threshold_bytes": burst,
            }
            x = clean(target[mask])
            row["joined_presentations"] = len(x)
            if len(x):
                row.update(mean_ms=x.mean(), median_ms=np.median(x), p95_ms=np.percentile(x, 95))
            for field in (
                "manager_cpu_ns",
                "ordinary_gpu_ns",
                "ordinary_shadow_cpu_ns",
                "main_gpu_ns",
                "main_shadow_cpu_ns",
                "required_main_cpu_ns",
                "face_cpu_ns",
                "slot_ns",
                "fence_ns",
                "drawable_ns",
                "sh_gpu_ns",
                "filter_gpu_ns",
                "loop_interval_ns",
            ):
                vals = clean(f.loc[mask, field]) / MS
                row[field + "_n"] = len(vals)
                if len(vals):
                    row[field[:-3] + "_median_ms"] = np.median(vals)
                    row[field[:-3] + "_mean_ms"] = vals.mean()
            yield row


def stratify(phase, f):
    """Within-phase workload sensitivity using matched main-shadow/visible-avatar strata."""
    df = f.copy()
    proxy = "main_visible_list" if df.main_visible_list.notna().any() else "main_shadow_batches"
    for col in ("visible_avatars", proxy):
        if not df[col].notna().any():
            return
        df[col + "_stratum"] = pd.qcut(df[col], 3, labels=False, duplicates="drop") if df[col].nunique() > 1 else 0
    for lag in range(4):
        df["y"] = shifted(df, "interval_ns", lag) / MS
        for treatment in ("started", "default_probe"):
            for (a, b), rows in df.groupby(["visible_avatars_stratum", proxy + "_stratum"]):
                x = clean(rows.y[rows[treatment] == 1])
                z = clean(rows.y[rows[treatment] == 0])
                if len(x) and len(z):
                    yield {
                        "phase": phase,
                        "lag": lag,
                        "variable": treatment,
                        "avatar_stratum": a,
                        "complexity_proxy": proxy,
                        "scene_stratum": b,
                        "n_true": len(x),
                        "n_false": len(z),
                        "mean_true_ms": x.mean(),
                        "mean_false_ms": z.mean(),
                        "mean_difference_ms": x.mean() - z.mean(),
                    }


def budgets(phase, f):
    for group, mask in {
        "all": f.index > 0,
        "busy": f.main_busy == 1,
        "free": f.main_busy == 0,
        "new_request": f.decision.isin([4, 5]),
        "continued": f.decision == 3,
        "aged": f.aged == 1,
        "pending_0_to_7": f.decision.isin([4, 5]) & (f.pending_age < 8),
        "pending_8_plus": f.decision.isin([4, 5]) & (f.pending_age >= 8),
    }.items():
        sample = f[mask]
        row = {"phase": phase, "cohort": group, "count": len(sample)}
        for key in (
            "main_busy",
            "new_credit",
            "held_credit",
            "aged",
            "deferred",
            "started",
            "memory_pressure",
            "scheduler_full",
        ):
            row[key + "_rate"] = sample[key].mean()
        valid = sample.main_busy.notna() & sample.reconstructed_busy.notna()
        row["reconstructed"] = int(valid.sum())
        row["busy_mismatch"] = int((valid & (sample.main_busy != sample.reconstructed_busy)).sum())
        for key in (
            "budget_interval_ns",
            "threshold_ns",
            "required_main_cpu_ns",
            "required_main_pressure_ns",
            "optional_cpu_ns",
            "manager_cpu_ns",
            "prior_main_group_ns",
            "loop_interval_ns",
        ):
            row[key[:-3] + "_median_ms"] = percentile(sample[key] / MS, 50)
        yield row


def refresh(phase, p, rates):
    delivery = p.interval_ns.to_numpy(dtype=float) / MS
    # Compare inter-end times only for adjacent valid deliveries in this phase.
    gpu = p.gpu_end_interval_ns.to_numpy(dtype=float) / MS
    for hz in rates or [None]:
        row = {"phase": phase, "reference_hz": hz, "n": len(delivery)}
        n, r = corr(gpu, delivery)
        row.update(
            gpu_end_pairs=n,
            gpu_end_correlation=r,
            median_after_gpu_end_ms=percentile(p.present_minus_gpu_end_ns / MS, 50),
            p95_after_gpu_end_ms=percentile(p.present_minus_gpu_end_ns / MS, 95),
        )
        if hz is not None:
            cycle = 1000 / hz
            row["cycle_ms"] = cycle
            for name, stream in (("display", delivery), ("gpu_end", gpu)):
                x = clean(stream)
                residual = abs(x - np.maximum(1, np.rint(x / cycle)) * cycle)
                for tol in (0.25, 0.5, 1):
                    row[f"{name}_fraction_within_{tol}ms"] = (residual <= tol).mean() if len(x) else None
                row[f"{name}_median_abs_residual_ms"] = percentile(residual, 50)
        yield row


def quality(c, s, f, p):
    phase, start, end = s["phase"], s["start_ns"], s["end_ns"]
    commands = [cmd for cmd in c.command.values() if cmd.get("commit_phase") == phase]
    gpu = [
        cmd
        for cmd in c.command.values()
        if cmd.get("gpu_start_ns", end) < end and cmd.get("gpu_end_ns", start) > start
    ]
    gpu_wall = union_ns((max(start, cmd["gpu_start_ns"]), min(end, cmd["gpu_end_ns"])) for cmd in gpu)
    bindings = (f.has_radiance == 1) & (f.has_sh == 1) & (f.sampled_count > 0)
    # Delivery counts are grouped by displayed time. Invalid timestamps cannot
    # be located there and are accounted separately at their submission origin.
    attempts = [item for item in c.present if item.get("submit_phase") == phase]
    status = Counter(item["status"] for item in attempts)
    r = {
        "phase": phase,
        "duration_s": s["duration_s"],
        "next_boundary_observed": s["next_boundary_observed"],
        "logical_frames": len(f),
        "iterations": sum(e["phase"] == phase for e in c.loop),
        "displayed": len(p),
        "presented_fps": len(p) / s["duration_s"] if s["duration_s"] > 0 else None,
        "submitted": len(attempts),
        "unpresented_zero": status["zero"],
        "invalid_time": status["invalid"],
        "missing_callback": status["missing_callback"],
        "duplicate_time_rows": int(p.duplicate_timestamp.sum()),
        "unjoined_positive": int(p.frame_id.isna().sum()),
        "unique_same_phase_frame_joins": int(f.interval_ns.notna().sum()),
        "commands_observed": len(commands),
        "commands_without_valid_gpu": sum(not cmd.get("gpu_time_valid") for cmd in commands),
        "commands_failed": sum(cmd.get("native_status") == 5 for cmd in commands),
        "ordinary_committed": sum(cmd["view_kind"] == 3 for cmd in commands),
        "ordinary_gpu_overlaps": sum(cmd["view_kind"] == 3 for cmd in gpu),
        "frame_tag_unknown": sum(cmd["frame_id"] == 0 for cmd in commands),
        "observed_gpu_envelope_fraction": gpu_wall / (end - start) if end > start else None,
        "ordinary_faces_attempted": int(f.face.notna().sum()),
        "ordinary_started": int(f.started.sum()),
        "ordinary_managers": int(f.manager_ns.notna().sum()),
        "frozen_observed": int(f.after_frozen.sum()),
        "ordinary_quiescent": int(((f.after_quiescent == 1) & (f.ordinary_outstanding == 0)).sum()),
        "pack_bound": int(bindings.sum()),
        "lighting_configured": int((f.configured_probe_count > 0).sum()),
        "ssr_ready_frames": int((f.ssr_ready > 0).sum()),
        "activity_missing": int(f.started.isna().sum()),
        "mode_unknown": int((f.mode_known != 1).sum()),
        "visible_avatar_median": percentile(f.visible_avatars, 50),
        "main_shadow_batch_median": percentile(f.main_shadow_batches, 50),
        "cold_probe_frames": int(((f.fading > 0) | (f.incomplete > 0) | (f.unpublished_pairs > 0)).sum()),
        "focus_lost": int((f.focus == 0).sum()),
        "flags_unknown": int(f.focus.isna().sum()),
    }
    for flag in FLAGS:
        r[flag + "_frames"] = int((f[flag] == 1).sum())
    for name in (
        "manager_cpu_ns",
        "manager_ns",
        "ordinary_shadow_cpu_ns",
        "main_shadow_cpu_ns",
        "required_main_cpu_ns",
        "ordinary_gpu_ns",
        "main_gpu_ns",
        "all_gpu_ns",
        "slot_ns",
        "drawable_ns",
        "fence_ns",
        "loop_interval_ns",
        "prior_main_group_ns",
        "shadow_join_ns",
        "reuse_ns",
        "cpu_unattributed_wall_ns",
    ):
        x = clean(f[name]) / MS
        if len(x):
            r[name + "_observations"] = len(x)
            r[name[:-3] + "_median_ms"] = percentile(x, 50)
            r[name[:-3] + "_p95_ms"] = percentile(x, 95)
    return r


def analyse(c, root, rates, draw):
    out = root / "analysis"
    ui = c.ui()
    comparisons, summary, limits, controls = [], [], {}, []
    group, matched, acf, peaks, powers, phasing, lag, budget, grid, blocks = [], [], [], [], [], [], [], [], [], []
    f0 = table(list(c.frame.values()), COLUMNS).set_index("frame_id").sort_index()
    p0 = table(c.positive, PRESENT_COLUMNS)
    # Keep every observed record in raw tables. Same-phase intervals require both
    # endpoints in the phase. Never join to another frame by nearest timestamp.
    f0.loc[f0.presentation_in_phase != 1, ["interval_ns", "commit_interval_ns"]] = np.nan
    for s in c.phases:
        phase = s["phase"]
        f = f0[f0.phase == phase]
        pp = p0[p0.phase == phase]
        p = pp[pp.within_phase == 1]
        x = p.interval_ns.to_numpy(dtype=float) / MS
        t = (p.actual_ns.to_numpy(dtype=float) - s["start_ns"]) / NS
        r = quality(c, s, f, pp)
        r.update(summarize(x))
        summary.append(r)
        if phase not in STEADY:
            continue
        limits[phase] = uncertainty(t, x, s["duration_s"], 140 + s["phase_code"])
        for i in range(math.ceil(s["duration_s"] / 10)):
            mask = (t >= i * 10) & (t < (i + 1) * 10)
            blocks.append(
                dict(
                    phase=phase, start_s=i * 10, duration_s=min(10, s["duration_s"] - i * 10), **summarize(x[mask])
                )
            )
        for dest, vals in zip((acf, peaks, powers, phasing), periodic(phase, f, p)):
            dest.extend(vals)
        lag.extend(lags(phase, f))
        budget.extend(budgets(phase, f))
        group.extend(conditions(phase, f))
        matched.extend(stratify(phase, f))
        grid.extend(refresh(phase, p, rates))
        controls.append(
            {
                "phase": phase,
                "observed_frames": len(f),
                "observer_begin_end_median_us": percentile((f.begin_overhead_ns + f.end_overhead_ns) / 1000, 50),
                "observer_begin_end_p95_us": percentile((f.begin_overhead_ns + f.end_overhead_ns) / 1000, 95),
                "queued_less_written_max": percentile(f.queued - f.written, 100),
                "global_drops_start": percentile(f.dropped, 0),
                "global_drops_end": percentile(f.dropped, 100),
            }
        )
    by = {v["phase"]: v for v in summary}
    for arm, base in (("B", "A1"), ("B", "A2"), ("A2", "A1"), ("B2", "A2"), ("B2", "A3"), ("A3", "A2")):
        if arm not in limits or base not in limits:
            continue
        for key in (
            "presented_fps",
            "mean_ms",
            "median_ms",
            "p95_ms",
            "p99_ms",
            "jitter_ms",
            "std_ms",
            "rms_delta_ms",
        ):
            a, b = by[arm].get(key), by[base].get(key)
            if a is None or b is None:
                continue
            row = {
                "arm": arm,
                "baseline": base,
                "metric": key,
                "arm_value": a,
                "baseline_value": b,
                "difference": a - b,
                "percent_difference": (a / b - 1) * 100 if b else None,
            }
            if key in limits[arm] and key in limits[base]:
                ci = np.percentile(limits[arm][key] - limits[base][key], [2.5, 97.5])
                row.update(block_bootstrap_low=ci[0], block_bootstrap_high=ci[1])
            comparisons.append(row)
    for name, rows in (
        ("phase-summary", summary),
        ("phase-comparisons", comparisons),
        ("time-blocks", blocks),
        ("conditional-costs", group),
        ("matched-costs", matched),
        ("autocorrelation", acf),
        ("periodicity", peaks),
        ("phase-relationships", phasing),
        ("lag-correlations", lag),
        ("budget-analysis", budget),
        ("refresh-analysis", grid),
        ("recorder-samples", controls),
    ):
        save(out / f"{name}.csv", rows)
    save(out / "spectra.csv.gz", powers)
    # Different clocks need distinct signed errors, expressed in displayed units.
    for item in ui:
        if not item["requested"] or not item.get("full_observed_window"):
            continue
        for metric in ("fps", "mean_ns", "median_ns", "jitter_ns"):
            actual = item["fps_milli"] / 1000 if metric == "fps" else item[metric]
            reconstructed = item.get("observed_" + metric)
            if actual != NA and reconstructed is not None:
                item["error_" + metric] = reconstructed - actual
    c.quality["ui_comparison"] = {}
    for key in ("fps", "mean_ns", "median_ns", "jitter_ns"):
        errors = [abs(e["error_" + key]) for e in ui if "error_" + key in e]
        c.quality["ui_comparison"][key] = {
            "n": len(errors),
            "absolute_median": percentile(errors, 50),
            "absolute_max": percentile(errors, 100),
        }
    save(out / "statistics-validation.csv", ui, ("sample_ns", "requested"))
    c.quality["observed_steady_phases"] = list(limits)
    c.quality["end_state"] = c.phases[-1]["phase"]
    c.quality["display_reference_hz"] = rates
    c.quality["data_policy"] = (
        "Descriptive. All positive timestamps are retained including duplicates. "
        "Two endpoints within one measured arm are required for an interval. Review flags, losses, "
        "readiness, scene drift and unpaired commands before causal interpretation."
    )
    (out / "data-quality.json").write_text(json.dumps(c.quality, indent=2, allow_nan=False) + "\n")
    for r in summary:
        print(
            r["phase"],
            "frames",
            r["logical_frames"],
            "presented",
            r["displayed"],
            "faces",
            r["ordinary_started"],
            "pack",
            r["pack_bound"],
            "jitter ms",
            r.get("jitter_ms"),
        )
    if draw:
        from figures import render

        render(root / "plots", c, f0, p0, rates, acf, powers, lag)


def run(source, root, rates=(), draw=True):
    raw, out = root / "raw", root / "analysis"
    for folder in (raw, out):
        folder.mkdir(parents=True, exist_ok=True)
    for file in ("analyse.py", "telemetry.py", "figures.py", "dictionary.md", "requirements.txt"):
        orig = Path(__file__).with_name(file)
        if orig.resolve() != (out / file).resolve():
            shutil.copyfile(orig, out / file)
    c = Capture()
    c.ingest(source, raw)
    c.export(raw)
    (out / "options.json").write_text(json.dumps({"refresh_hz": list(rates)}, indent=2) + "\n")
    analyse(c, root, rates, draw)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", type=Path, help="Path to diagnostic.jsonl or diagnostic.jsonl.gz")
    parser.add_argument("--output", type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument("--refresh-hz", action="append", type=float, help="Measured reference, repeatable")
    parser.add_argument("--no-plots", action="store_true", help="Produce tables only")
    args = parser.parse_args()
    default = args.output / "raw/diagnostic.jsonl.gz"
    options = Path(__file__).with_name("options.json")
    rates = args.refresh_hz or []
    if not rates and not args.input and options.exists():
        rates = json.loads(options.read_text())["refresh_hz"]
    if any(not (0 < hz <= 1000) for hz in rates):
        parser.error("Reference refresh rate must be in (0,1000] Hz")
    if args.input and args.output.resolve() == Path(__file__).resolve().parents[1]:
        parser.error("Specify an experiment directory with --output for fresh imports")
    run(args.input or default, args.output, rates, not args.no_plots)


if __name__ == "__main__":
    main()
