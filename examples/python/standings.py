# EVO-XSM by EWSimRacing LLC. See LICENSE and ATTRIBUTION.md in the SDK.
# SPDX-License-Identifier: LicenseRef-EVO-XSM-Attribution-1.0
"""Run without arguments for live polling or pass a saved EVO log."""
import argparse
from pathlib import Path
import sys
import time

root = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(root / "bindings/python"))
from evo_xsm import Reader


def display(frame):
    cars = frame["cars"]
    print(f"{frame['phase'] or 'Waiting for phase'} | {len(cars)} entries | "
          f"{frame.get('position_source', 'unclassified')} | "
          f"{len(frame['unmatched_motion'])} unassigned motion records")
    for car in cars:
        driver = car.get("driver_name") or " ".join(car.get(k) or "" for k in ("first_name", "last_name")).strip()
        print(f"{car.get('position', '-'):>2}  {driver or '(unknown)':<27}  "
              f"{len(car['laps'])} logged laps  {car.get('best_lap_time', '')}")


def main():
    if not sys.stdout.isatty():
        sys.stdout.reconfigure(encoding="utf-8")
    parser = argparse.ArgumentParser()
    parser.add_argument("log", type=Path, nargs="?")
    parser.add_argument("--dll", type=Path)
    args = parser.parse_args()
    with Reader(args.dll, live=args.log is None) as r:
        if args.log:
            with args.log.open("rb") as f:
                while data := f.read(65536):
                    r.feed_log(data)
            display(r.snapshot())
            return
        last = 0
        print("Waiting for EVO. Press Ctrl+C to stop.")
        while True:
            if r.poll() and time.monotonic()-last >= 1:
                display(r.snapshot())
                last = time.monotonic()
            time.sleep(.05)


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        pass
