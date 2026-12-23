"""Portable Alchemy pacing export tests. Synthetic clocks, no live measurements."""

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

TOOLS = Path(__file__).resolve().parents[1] / "pacing"
sys.path.insert(0, str(TOOLS))
import telemetry as tx

sys.path.pop(0)
MS = 1_000_000


def bits(value):
    return struct.unpack(">Q", struct.pack(">d", value))[0]


def stream(n=12, terminal=True):
    rows = [{"event": "header", "schema": 1, "session_id": 1, "cpu_clock": "mach_absolute_time_ns"}]

    def emit(event, t, **extra):
        e = {
            "event": event,
            "session_id": 1,
            "sequence": len(rows),
            "mach_ns": t,
            "frame_id": fid,
            "view_kind": 1,
            "view_index": -1,
        }
        e.update(extra)
        rows.append(e)

    def metric(name, t, values, view=1):
        emit("metrics", t, name=name, values=values + [0] * (8 - len(values)), view_kind=view)

    fid, t = 0, 100 * tx.NS
    for phase in (2, 5, 7):
        start = t
        metric("aba_transition", t, [phase, t])
        for k in range(n):
            fid += 1
            duration = (60 + (0 if phase == 5 else 20 * (k % 12 < 4))) * MS
            end = t + duration
            metric("aba_phase", end, [phase, start, t - start, fid, fid, 37, 0, 120])
            emit(
                "frame",
                end,
                start_mach_ns=t,
                end_mach_ns=end,
                begin_display_frame=fid - 1,
                end_display_frame=fid,
                iteration_id=fid,
            )
            metric("aba_budget", t, [fid, duration, duration // 2, 0, duration // 2, 0, 0, 0])
            metric("aba_load", t, [0, 0, k % 3, k % 3 * 32768])
            metric("aba_camera", t, [tx.NA - 1, 0, 96, 64, 72, 48, 15, k % 3])
            metric("aba_queue", t, [1, fid - 1, k % 3, 3])
            metric("aba_probe_pack", t, [2, 1, 1, 1, 3, 1])
            active = phase != 5 and k % 12 < 4
            metric(
                "aba_probe",
                end,
                [t + 50 * MS, t + (58 if active else 51) * MS, 0, 257 if phase == 5 else 0, 2, 2, 2],
                3,
            )
            metric("aba_probe_cpu", end, [t, t + (7 if active else 1) * MS], 3)
            metric("aba_probe_select", end, [4 if active else 1, 0, k % 8, fid], 3)
            if active:
                metric("aba_probe_face", end, [fid, 3, 1, k % 6, 0, 448, t + 50 * MS, t + 58 * MS], 3)
                metric("cpu_shadow_invocation", end, [fid, 4 * MS, 3 * MS, 0, 0, 1], 3)
            metric("cpu_shadow_view_counts", end, [0, 1, 1024 + k % 8])
            metric("cpu_idle", t + 10 * MS, [t, t + 10 * MS])
            metric("cpu_world_update", t + 8 * MS, [t + MS, t + 8 * MS])
            metric("aba_fence", end, [t + 40 * MS, t + 40 * MS + k * 100, fid, fid - 1])
            metric("pacing_slot", t, [t, t + k % 10, 2, 2])
            metric("pacing_drawable", t, [1, fid, t, t + k, 1])
            emit("command_create_begin", t, command_id=fid, label="other_command")
            emit("command_create_end", t + MS, command_id=fid, created=True)
            metric("pacing_present", t + 5 * MS, [1, fid, fid, t + 4 * MS, t + 5 * MS])
            emit("command_commit_begin", t + 6 * MS, command_id=fid)
            emit("command_commit_end", t + 7 * MS, command_id=fid)
            emit(
                "command_complete",
                t + 42 * MS,
                command_id=fid,
                native_status=4,
                gpu_time_valid=True,
                gpu_start_seconds=(t + 8 * MS) / tx.NS,
                gpu_end_seconds=(t + 40 * MS) / tx.NS,
            )
            metric("pacing_presented", t + 46 * MS, [1, fid, bits((t + 43 * MS) / tx.NS), t + 46 * MS], 0)
            metric("aba_stats", t + 48 * MS, [t + 48 * MS, 10_000, 66 * MS, 60 * MS, 5 * MS, 1, 1])
            t = end
    if terminal:
        metric("aba_transition", t, [14, t])
        rows.append({"event": "footer", "mach_ns": t + 1, "session_id": 1, "written": len(rows) - 1})
    return rows


class TestDecoder(unittest.TestCase):
    def decode(self, rows):
        with tempfile.TemporaryDirectory() as folder:
            out = Path(folder) / "raw"
            out.mkdir()
            source = out / "input"
            source.write_text("".join(json.dumps(row) + "\n" for row in rows))
            c = tx.Capture()
            c.ingest(source, out)
            c.export(out)
            with gzip.open(out / "diagnostic.jsonl.gz", "rb") as f:
                self.assertEqual(f.read(), source.read_bytes())
            return c

    def test_irregular_order_and_phase_edges(self):
        rows = stream()
        c = self.decode([rows[0], *reversed(rows[1:-1]), rows[-1]])
        self.assertEqual(c.phases[-1]["phase"], "done")
        self.assertEqual(c.positive[0]["frame_id"], 1)
        self.assertEqual(c.positive[12]["within_phase"], 0)
        self.assertEqual(c.frame[1]["main_gpu_ns"], 32 * MS)
        self.assertEqual(c.frame[1]["cpu_scoped_wall_ns"], 10 * MS)
        self.assertEqual(c.frame[1]["ordinary_shadow_cpu_ns"], 3 * MS)
        self.assertEqual(c.frame[13]["ordinary_gpu_ns"], 0)
        self.assertEqual(tx.union_ns([(5, 15), (3, 8), (20, 21)]), 13)

    def test_missing_duplicate_zero_invalid(self):
        rows = stream(terminal=False)
        callbacks = [r for r in rows if r.get("name") == "pacing_presented"]
        callbacks[1]["values"][2] = callbacks[0]["values"][2]
        callbacks[2]["values"][2] = bits(0.0)
        callbacks[3]["values"][2] = bits(float("nan"))
        rows.remove(callbacks[4])
        c = self.decode(rows)
        self.assertEqual(c.issues["missing_footer"], 1)
        self.assertEqual(c.positive[1]["interval_ns"], 0)
        self.assertEqual(c.positive[1]["duplicate_timestamp"], 1)
        self.assertEqual([p["status"] for p in c.present][2:5], ["zero", "invalid", "missing_callback"])

    def test_mixed_session_fails(self):
        rows = stream()
        rows[2]["session_id"] = 2
        with self.assertRaisesRegex(ValueError, "Mixed session"):
            self.decode(rows)

    def test_phase_conflict_fails(self):
        rows = stream()
        next(r for r in rows if r.get("name") == "aba_phase")["values"][1] += 1
        with self.assertRaisesRegex(ValueError, "Conflicting"):
            self.decode(rows)

    def test_ambiguous_callback_never_borrows_frame(self):
        rows = stream(terminal=False)
        rows.append(next(r for r in rows if r.get("name") == "pacing_presented"))
        c = self.decode(rows)
        self.assertEqual(c.issues["callback_without_unique_submission"], 2)
        self.assertNotIn("actual_ns", c.frame[1])

    @unittest.skipUnless(
        all(importlib.util.find_spec(m) for m in ("pandas", "numpy", "scipy")),
        "Install tools/metal/pacing/requirements.txt for scientific replay",
    )
    def test_scientific_replay(self):
        with tempfile.TemporaryDirectory() as folder:
            out = Path(folder)
            source = out / "input"
            source.write_text("".join(json.dumps(row) + "\n" for row in stream(n=120)))

            def invoke(script, *args):
                subprocess.run([sys.executable, script, "--no-plots", *args], check=True, capture_output=True)

            invoke(TOOLS / "analyse.py", "--input", source, "--output", out)
            package = out / "analysis"

            def rows(name):
                with (package / name).open(newline="") as stream:
                    return list(csv.DictReader(stream))

            summary = rows("phase-summary.csv")
            self.assertEqual(summary[1]["ordinary_started"], "0")
            self.assertEqual(summary[1]["intervals"], "119")
            self.assertEqual(float(summary[1]["jitter_ms"]), 0)
            peaks = {
                r["domain"]: float(r["period"])
                for r in rows("periodicity.csv")
                if r["metric"] == "interval_ns" and r["phase"] == "A1" and r["rank"] == "1"
            }
            self.assertAlmostEqual(peaks["frames"], 12, delta=0.2)
            self.assertAlmostEqual(peaks["seconds"], 0.8, delta=0.04)
            invoke(package / "analyse.py")
            self.assertEqual(summary, rows("phase-summary.csv"))


if __name__ == "__main__":
    unittest.main()
