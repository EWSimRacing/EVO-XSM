# Assetto Corsa EVO telemetry in Python

[SDK overview](../README.md) · [Python binding](../bindings/python/evo_xsm.py) · [Standings example](../examples/python/standings.py)

Use 64-bit Python 3.10 or newer on Windows. The binding loads `EVO-XSM.dll` through the standard library's `ctypes` module. It needs no pip packages.

## Replay a race

From the [extracted v0.1.1 SDK](getting-started.md), run this in PowerShell.

```powershell
python -B .\examples\python\standings.py .\examples\instant-race.txt
```

You should see two cars and Ana García in first. To read individual AI lap times, save this as `laps.py` in the folder containing `bin` and `bindings`. Run `python -B laps.py` from that folder.

```python
from pathlib import Path
from bindings.python.evo_xsm import Reader

with Reader(live=False) as reader:
    reader.feed_log(Path("examples/instant-race.txt").read_bytes())
    race = reader.snapshot()

if race.get("grid_confirmed") and not race.get("identity_conflict"):
    for car in race["cars"]:
        if car.get("ai"):
            for lap in car["laps"]:
                print(car["driver_name"], lap["lap"], lap["time_ms"] / 1000)
```

Expected output is `Ana García 1 120.0`. The dictionary remains available after the context manager closes the reader.

## Read a live session

Run `python -B .\examples\python\standings.py` without a filename. For your own app, open `Reader()` once and call `reader.poll()` about every 50 ms on one thread. Read `reader.snapshot()` when polling returns true. A false return means the reader is waiting.

The default DLL location is relative to the binding file. If you reorganize the package, pass a trusted absolute path with `Reader(dll=path)`. Use `(car.get("motion") or {}).get("speed_kmh")` for optional speed. Only use named motion when [identities match](ai-opponent-telemetry.md).
