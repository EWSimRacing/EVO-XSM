"""Pass the built DLL path as argv[1]. Tests are local and never start EVO."""
import ctypes as c
import json
from pathlib import Path
import struct
import subprocess
import sys
import unittest
from fixtures_sdk import field, results, season

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "bindings/python"))
from evo_xsm import Reader

DLL = Path(sys.argv.pop(1)).resolve()
DEMO = (ROOT / "examples/demo.txt").read_bytes()
NATIVE = (ROOT / "examples/instant-race.txt").read_bytes()
A = 0x1111111111111111, 1
B = 0x2222222222222222, 2


def packet(clock, x, ai=B, focus=A, lap=0):
    g = bytearray(4900)
    struct.pack_into("<iiQQQQ", g, 0, clock, 2, *focus, *A)
    struct.pack_into("<i", g, 188, clock)
    struct.pack_into("<i", g, 2384, lap)
    # Deliberately reverse slot and grid order.
    struct.pack_into("<QQQQ", g, 3940, *ai, *A)
    struct.pack_into("<6f", g, 3124, x, 2, 3, 7, 8, 9)
    p = bytearray(800)
    struct.pack_into("<ifffii2f", p, 0, clock, .75, 0, 12, 4, 4400, -.2, 151)
    return g, p


class Tests(unittest.TestCase):
    def test_input_lengths(self):
        with Reader(DLL, live=False) as rd:
            rd.feed_log(b"x"*65536 + b"\n")
            self.assertEqual(rd.snapshot()["rejected"], 0)
            rd.feed_log(b"x"*65537 + b"\n")
            self.assertEqual(rd.snapshot()["rejected"], 1)
            pages = [bytes(4900), bytes(800), bytes(208)]
            rd.feed_memory(1, *pages)
            rd.feed_memory(2, *(p+b"x" for p in pages))
            for i in range(3):
                short = pages.copy()
                short[i] = short[i][:-1]
                with self.assertRaises(RuntimeError):
                    rd.feed_memory(3, *short)

    def test_file_limits(self):
        with Reader(DLL, live=False) as rd:
            rd.feed_log(NATIVE)
            for name, limit, make, feed in [
                ("season", 8, lambda n: season().ljust(n), rd.feed_season),
                # Unknown field with one tag byte and a three-byte length.
                ("results", 1, lambda n: results() + field(6, bytes(n-len(results())-4)), rd.feed_results),
            ]:
                for delta in (-1, 0, 1):
                    size = limit * 1024**2 + delta
                    data = make(size)
                    self.assertEqual(len(data), size)
                    if delta <= 0:
                        feed(data)
                        accepted = rd.snapshot()
                        self.assertTrue(accepted[name + "_matched"])
                    else:
                        with self.assertRaisesRegex(RuntimeError, f"exceeds? {limit} MiB"):
                            feed(data)
                        self.assertEqual(rd.snapshot(), accepted)
            self.assertEqual(accepted["position_source"], "result")

    def test_file_structure_and_atomicity(self):
        with Reader(DLL, live=False) as rd:
            rd.feed_log(NATIVE)
            rd.feed_season(season(63))
            full = results() + field(6, 0) * (4096 - 5)
            rd.feed_results(full)
            accepted = rd.snapshot()
            for feed, data in [(rd.feed_season, season(64)), (rd.feed_season, season()[:-1]),
                               (rd.feed_results, full + field(6, 0)), (rd.feed_results, results()[:-1]),
                               (rd.feed_results, results().replace(b"Monza", b"Other")),
                               (rd.feed_season, season().replace(b"Monza", b"Other"))]:
                with self.assertRaisesRegex(RuntimeError, "Invalid or unmatched"):
                    feed(data)
                self.assertEqual(rd.snapshot(), accepted)

    def test_utf8_and_chunks(self):
        with Reader(DLL, live=False) as r:
            for i in range(0, len(DEMO), 13):
                r.feed_log(DEMO[i:i+13])
            result = r.snapshot()
            self.assertTrue(result["ended"])
            self.assertEqual(result["rejected"], 0)
            self.assertEqual(result["cars"][0]["last_name"], "Garc\u00eda")
            self.assertEqual(result["cars"][0]["laps"][0]["sectors_ms"], [30000]*3)
            self.assertEqual([c["grid"] for c in result["cars"]], [2, 1])
            self.assertEqual([c["position"] for c in result["cars"]], [1, 2])
            r.reset()
            self.assertFalse(r.snapshot()["cars"])

    def test_identity_physics_and_wrap(self):
        with Reader(DLL, live=False) as r:
            # Stop before the Ended phase so an ID change is a live conflict.
            r.feed_log(b"".join(DEMO.splitlines(True)[:-1]))
            self.assertFalse(r.snapshot()["ended"])
            r.feed_memory(1000, *packet(100, 10))
            r.feed_memory(1250, *packet(350, 20))
            data = r.snapshot()
            self.assertTrue(data["motion_matched"])
            ai, me = data["cars"]
            self.assertEqual(me["physics"]["rpm"], 4400)
            self.assertNotIn("physics", ai)
            self.assertEqual(ai["motion"]["speed_source"], "estimated")
            self.assertEqual(ai["motion"]["speed_kmh"], 144)
            self.assertEqual(me["motion"]["speed_kmh"], 151)
            r.feed_memory(1350, *packet(10, 25, lap=1))
            self.assertIsNone(r.snapshot()["cars"][0]["motion"]["speed_kmh"])
            r.feed_memory(1450, *packet(110, 30, focus=B))
            self.assertIsNone(r.snapshot()["cars"][1]["physics"])
            r.feed_memory(1500, *packet(160, 31, ai=(15, 16)))
            data = r.snapshot()
            self.assertTrue(data["identity_conflict"])
            self.assertFalse(data["motion_matched"])
            self.assertTrue(all(c["motion"] is None for c in data["cars"]))
            self.assertEqual(len(data["unmatched_motion"]), 2)

    def test_after_finish_new_motion_is_separate(self):
        with Reader(DLL, live=False) as r:
            r.feed_log(DEMO)
            r.feed_memory(2000, *packet(100, 1, ai=(15, 16)))
            data = r.snapshot()
            self.assertTrue(data["ended"])
            self.assertFalse(data["motion_matched"])
            self.assertEqual([len(c["laps"]) for c in data["cars"]], [1, 1])
            self.assertTrue(all(c["motion"] is None for c in data["cars"]))
            self.assertEqual(len(data["unmatched_motion"]), 2)

    def test_missing_grid(self):
        with Reader(DLL, live=False) as r:
            r.feed_log(b"".join(line for line in DEMO.splitlines(True) if b"RACE GRID" not in line))
            r.feed_memory(1000, *packet(100, 10))
            data = r.snapshot()
            self.assertFalse(data["grid_confirmed"])
            self.assertEqual(len(data["cars"]), 2)
            self.assertEqual(len(data["unmatched_motion"]), 2)

    def test_malformed_frame_and_isolation(self):
        with Reader(DLL, live=False) as a, Reader(DLL, live=False) as b:
            a.feed_log(b"[x] [gameface] [info] EWSR_HUD2 1 1 1 sample 0 1|oops|END\n")
            self.assertEqual(a.snapshot()["rejected"], 1)
            a.feed_log(DEMO)
            self.assertFalse(b.snapshot()["cars"])
            self.assertTrue(a.snapshot()["grid_confirmed"])
            self.assertEqual(b.snapshot()["rejected"], 0)
            with self.assertRaises(RuntimeError):
                a.feed_memory(1, b"short")
            with self.assertRaises(RuntimeError):
                a.poll()

    def test_small_buffer(self):
        with Reader(DLL, live=False) as r:
            dst = c.create_string_buffer(b"abc")
            before = dst.raw
            size = c.c_size_t()
            code = r._dll.xsm_snapshot_json(r._h, dst, len(dst), c.byref(size))
            self.assertEqual(code, 2)
            self.assertGreater(size.value, len(dst))
            self.assertEqual(before, dst.raw)

    def test_native_grid_and_timing(self):
        with Reader(DLL,live=False) as rd:
            for i in range(0,len(NATIVE),17):
                rd.feed_log(NATIVE[i:i+17])
            frame=rd.snapshot()
            self.assertTrue(frame["grid_confirmed"] and frame["ended"])
            self.assertEqual(frame["position_source"],"log_checkpoint")
            self.assertEqual(frame["rejected"],0)
            ai,player=frame["cars"]
            self.assertEqual((ai["grid"],ai["car_number"],ai["position"]),(2,8,1))
            self.assertEqual(ai["driver_name"],"Ana García")
            self.assertEqual(ai["setup_litres"],30)
            self.assertEqual(ai["planned_fuel_raw"],4.75)
            self.assertEqual(ai["best_lap_ms"],120000)
            self.assertFalse(ai["in_pit"])
            self.assertEqual(player["checkpoint_interval_ms"],1000)
            self.assertNotIn("tyre_front",ai)
            for data in [b'{}',b'{',b'\xff'*50,b'\x52\xfe\xff\x00']:
                with self.assertRaises(RuntimeError):
                    rd.feed_season(data)
                with self.assertRaises(RuntimeError):
                    rd.feed_results(data)
            self.assertEqual(rd.snapshot(),frame)
            rd.feed_log(NATIVE[:NATIVE.index(b'[server]')].rsplit(b'\n',1)[0]+b'\n')
            self.assertFalse(rd.snapshot()['cars'])

    def test_motion_gate_and_reconciliation(self):
        for layout,correct in [(b"GP",True),(b"Other",False)]:
            with Reader(DLL,live=False) as rd:
                lines=NATIVE.splitlines(True)
                rd.feed_log(b''.join(lines[:12]))
                d=rd.snapshot()
                start=d["session"]["green_ms"]
                self.assertEqual(d["position_source"],"grid")
                meta=bytearray(208)
                struct.pack_into("33s33s",meta,136,b"Monza",layout)
                for dt,x in [(10,230),(640,242)]:
                    g,p=packet(dt,x)
                    struct.pack_into("<fff",g,3124,x,49,-977)
                    rd.feed_memory(start+dt,g,p,meta)
                frame=rd.snapshot()
                self.assertTrue(frame["motion_matched"])
                self.assertEqual(frame["cars"][0]["car_number"],8 if correct else 0)
                self.assertEqual(frame["position_source"],"motion_gate" if correct else "grid")
                self.assertEqual(frame["cars"][0]["log_position"],2 if correct else 1)
                # Simulate a delayed log reporting the opposite order at the same gate.
                rd.feed_log(lines[13].replace(b'51.000',b'49.000')+lines[12])
                self.assertEqual(rd.snapshot()["position_source"],"log_checkpoint")
                self.assertEqual(rd.snapshot()["cars"][0]["car_number"],0)
                rd.feed_memory(start+850,*packet(850,245,ai=(1,2)))
                frame=rd.snapshot()
                self.assertTrue(frame["identity_conflict"])
                self.assertFalse(frame["motion_matched"])
                self.assertTrue(all(c["motion"] is None for c in frame["cars"]))

    def test_native_incomplete_identity(self):
        with Reader(DLL,live=False) as rd:
            rd.feed_log(NATIVE.replace(b"car_number 8",b"car_number 0"))
            rd.feed_memory(1000,*packet(300,20))
            d=rd.snapshot()
            self.assertFalse(d["grid_confirmed"])
            self.assertFalse(d["motion_matched"])
            self.assertEqual(len(d["unmatched_motion"]),2)
            self.assertTrue(all(c["car_number"] is None for c in d["cars"]))

    def test_version(self):
        version = subprocess.check_output([DLL.parent / "xsm_example.exe", "--version"]).decode().strip()
        with Reader(DLL, live=False) as r:
            self.assertEqual(version, f"EVO-XSM {r.snapshot()['sdk_version']} ABI 1")

    def test_cpp_example(self):
        output = subprocess.check_output([DLL.parent / "xsm_example.exe", ROOT / "examples/demo.txt"])
        self.assertEqual(json.loads(output)["cars"][0]["last_name"], "Garc\u00eda")


if __name__ == "__main__":
    unittest.main()
