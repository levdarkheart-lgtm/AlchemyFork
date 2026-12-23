"""Portable Phase 2 telemetry tests using a synthetic session with delayed commands."""

import csv
import gzip
import importlib.util
import json
import struct
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPT = Path(__file__).resolve().parents[1] / "forensics" / "analyse.py"
MS = 10**6


def f64(ns):
    return struct.unpack("=Q", struct.pack("=d", ns / 1e9))[0]


def synthetic(n=48):
    session = 33
    start = 300_000_000_000
    rows = [{"event": "header", "schema": 1, "session_id": session, "cpu_clock": "mach_absolute_time_ns"}]

    def emit(event, t, view=3, **fields):
        rows.append(
            dict(
                session_id=session,
                sequence=len(rows),
                mach_ns=t,
                event=event,
                frame_id=fid,
                view_kind=view,
                view_index=-1,
                **fields,
            )
        )

    def metric(name, t, *args, view=3):
        emit("metrics", t, view, name=name, values=[*args, *([0] * (8 - len(args)))])

    t = start
    fid = 1
    metric("aba_transition", start, 16, start)
    for k in range(n):
        fid = k + 1
        face = k % 6
        radiance = int(k % 12 >= 6)
        delayed = k in (12, 15)
        interval = (130 if delayed else 30) * MS
        transaction = k // 12 + 1
        end = t + interval
        metric("aba_phase", end, 16, start, t - start, fid, fid, 37, 0, 120)
        emit(
            "frame",
            end,
            1,
            iteration_id=fid,
            begin_display_frame=fid - 1,
            end_display_frame=fid,
            start_mach_ns=t,
            end_mach_ns=end,
            native_exact=True,
        )
        metric("aba_probe", end, t + MS, t + 11 * MS, 0, 0, 12, 11, 10)
        metric("aba_probe_cpu", end, t, t + 9 * MS)
        metric(
            "aba_probe_face",
            end,
            transaction,
            37,
            2,
            face,
            radiance,
            192 + 256 * (k % 12 == 0) + 512 * (k % 12 == 11),
            t + MS,
            t + 10 * MS,
        )
        metric("aba_probe_face_cpu", end, transaction, t, t + 8 * MS)
        metric("aba_probe_select", end, 4 if not k % 12 else 3)
        metric("aba_camera", end, 2**64 - 1, 0, 1600, 1000, 1200, 750, 14, 2)
        for offset, name, parent, lo, hi in [
            (1, "manager", 0, 1, 11),
            (2, "face", 1, 1, 10),
            (3, "geometry", 2, 2, 7),
            (4, "g_draws", 3, 3, 6),
            (5, "lighting", 2, 7, 9),
            (6, "base_lighting", 5, 7, 8),
        ]:
            metric(
                "cpu2_" + name,
                t + hi * MS,
                10 * fid + offset,
                10 * fid + parent if parent else 0,
                455,
                44,
                t + lo * MS,
                t + hi * MS,
                t + lo * MS,
                t + hi * MS,
            )
        metric("cnt2_gdraw", end, 10 * fid + 4, 200 + k, 5000, 0, 0, 18, 14)
        metric("cnt2_signature", end, 10 * fid + 4, 2**63 + 42, 26, 9912, 322)
        for view, label, st, gt, duration in [
            (1, "Alchemy production UI frame", 0, 1, 12),
            (3, "Alchemy native world G-buffer bootstrap", 6, 100 if delayed else 14, 3),
        ]:
            cid = k * 2 + (1 if view == 1 else 2)
            commit = t + st * MS
            gpu = t + gt * MS
            finish = gpu + duration * MS
            emit("command_create_begin", commit - 7000, view, command_id=cid, label=label)
            emit("command_create_end", commit - 6000, view, command_id=cid, created=True)
            emit("command_commit_begin", commit, view, command_id=cid)
            emit("command_commit_end", commit + 2000, view, command_id=cid)
            emit(
                "command_complete",
                finish + 10000,
                view,
                command_id=cid,
                native_status=4,
                gpu_time_valid=True,
                gpu_start_seconds=gpu / 1e9,
                gpu_end_seconds=finish / 1e9,
                callback_received_ns=finish + 9000,
            )
            metric(
                "fx_submit",
                commit + 2200,
                cid,
                commit - 500,
                commit + 100,
                commit + 1100,
                commit + 2100,
                7000,
                9500,
                0,
                view=view,
            )
            metric(
                "fx_threads",
                commit + 2300,
                cid,
                455,
                455,
                455,
                commit - 6900,
                commit - 6100,
                2,
                commit + 2050,
                view=view,
            )
            metric("fx_encode", commit + 2400, cid, commit - 5000, commit - 900, 2, 2, cid, 1, cid, view=view)
            metric(
                "fx_completed",
                finish + 9000,
                cid,
                finish + 9000,
                551,
                4,
                f64(commit + 50),
                f64(commit + 600),
                view=view,
            )
            metric("fx_scheduled", commit + 700, cid, commit + 700, 788, 3, view=view)
            metric("fx_use", commit + 2300, cid, 99, 1, 2 if view == 1 else 1, 1, 0, 0, 1, view=view)
            metric("fx_retire", finish + 8000, cid, finish + 6000, finish + 8000, 551, 1, view=view)
            if view == 1:
                metric("pacing_present", commit - 1000, 2, k, cid, commit - 2000, commit - 1000, 1, 1, 0, view=1)
                metric("pacing_presented", finish + MS, 2, k, f64(finish + 500000), finish + MS, view=0)
        t = end
    metric("aba_transition", t, 14, t)
    rows.append({"event": "footer", "session_id": session, "mach_ns": t + 1, "written": len(rows) - 1})
    return rows


@unittest.skipUnless(
    importlib.util.find_spec("duckdb"), "Install tools/metal/forensics/requirements.txt for engine-dependent tests"
)
class TestForensics(unittest.TestCase):
    def invoke(self, root, events, fail=False):
        source = root / "input.jsonl"
        source.write_text("".join(json.dumps(e) + "\n" for e in events))
        result = subprocess.run(
            [sys.executable, SCRIPT, "--input", source, "--output", root, "--no-plots"],
            check=False,
            capture_output=True,
            text=True,
        )
        self.assertEqual(bool(result.returncode), fail, result.stderr)
        self.assertFalse(any(p.name.startswith("tmp") for p in root.iterdir()))
        return result

    def test_signed_lifecycle_coverage_and_replay(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            self.invoke(root, synthetic())

            def raw(name):
                with gzip.open(root / "raw" / (name + ".csv.gz"), "rt") as stream:
                    return list(csv.DictReader(stream))

            command = raw("command-buffers")[25]
            self.assertEqual(int(command["entry_to_gpu_ns"]), 94 * MS)
            self.assertEqual(int(command["native_commit_ns"]), 1000)
            self.assertEqual(int(command["return_to_scheduled_ns"]), -400)
            self.assertEqual(int(command["uncovered_since_entry_ns"]), 87 * MS)
            self.assertEqual(int(command["callback_to_retire_ns"]), -3000)
            self.assertEqual(int(command["kernel_ns"]), 550)
            self.assertEqual(int(command["pending_writers"]), 1)
            geometry = next(e for e in raw("cpu-scopes") if e["name"] == "cpu2_geometry")
            self.assertEqual(int(geometry["exclusive_cpu_ns"]), 2 * MS)
            self.assertTrue(any(r["native_returned_pending_gpu_ids"] == "26" for r in raw("queue-snapshots")))
            result = subprocess.run(
                [sys.executable, root / "analysis/analyse.py", "--no-plots"],
                check=False,
                capture_output=True,
                text=True,
            )
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(raw("command-buffers")[25], command)

    def test_missing_and_invalid_records(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            events = synthetic(2)
            events[2]["session_id"] = 42
            self.assertIn("mixed sessions", self.invoke(root, events, True).stderr)
            rows = [
                r
                for r in synthetic(2)[:-1]
                if r.get("name") != "fx_submit" and r.get("event") != "command_complete"
            ]
            self.invoke(root, rows)
            qa = json.loads((root / "analysis/data-quality.json").read_text())
            self.assertFalse(qa["footer"])
            self.assertEqual(qa["command_quality"][0]["no_native"], 4)


if __name__ == "__main__":
    unittest.main()
