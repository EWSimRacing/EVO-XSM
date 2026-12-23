"""Exercise live file discovery without accessing a player's Saved Games."""
from datetime import datetime
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

from fixtures_sdk import field, results, season

with TemporaryDirectory() as folder:
    root = Path(folder)
    (root / "Logs").mkdir()
    (root / "Results").mkdir()
    log = root / "Logs/log-test.txt"
    demo = Path(__file__).resolve().parents[1] / "examples/instant-race.txt"
    log.write_bytes((b"x"*65535 + b"\n")*64 + demo.read_bytes())
    roster = root / "last_season.seasondefinition.json"
    finish = root / "Results/261220-1402_SP_Race.sessionresults"
    roster.write_bytes(season().ljust(8*1024**2 + 1))
    finish.write_bytes(results() + field(6, bytes(1024**2)))
    for path, minute, second in [(roster, 0, 0), (finish, 2, 15)]:
        stamp = datetime(2026, 12, 20, 14, minute, second).timestamp()
        os.utime(path, (stamp, stamp))
    subprocess.run([sys.argv[1], log], check=True)
