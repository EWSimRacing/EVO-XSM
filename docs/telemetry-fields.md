# Assetto Corsa EVO telemetry fields by use case

[SDK overview](../README.md) · [Full ABI 1 reference](api.md) · [Data sources](native-vs-extended-telemetry.md)

This lookup covers native offline Instant Race snapshots from EVO-XSM v0.1.1. Paths in the table start at the snapshot root. `cars[]` means an entry in the standings array. Fields can be missing or null. Preserve the difference between zero and unknown.

| I need… | JSON path | Interpretation |
|---|---|---|
| Session identity | `run`, `session.venue`, `session.planned_laps` | Start timestamp in Unix ms, venue and scheduled laps |
| Stable vehicle identity | `cars[].vehicle_id` | 32 hexadecimal characters within a session. Keep as text |
| Driver or AI status | `cars[].driver_name`, `cars[].ai`, `cars[].player` | Use a confirmed roster. A missing AI flag is unknown |
| Car identity | `cars[].car_number`, `cars[].car_model` | Zero is a valid number. Model is an internal name |
| Grid and order | `cars[].grid`, `cars[].position`, `cars[].log_position` | One-based. Check `position_source` before displaying |
| Positions gained | `cars[].places_gained` | Grid minus current rank. Negative means places lost |
| Completed lap time | `cars[].laps[].lap`, `cars[].laps[].time_ms` | Logged lap number and duration. Divide ms by 1,000 for seconds |
| Individual sectors | `cars[].laps[].sectors_ms`, `cars[].laps[].sector_1_source` | Three durations in ms when available. Check for reconstructed sector 1 |
| Best lap | `cars[].best_lap_ms`, `cars[].best_lap_time` | Use the numeric field for comparison and the formatted field for display |
| Current checkpoint | `cars[].checkpoint_lap`, `cars[].checkpoint_sector` | Opening crossing can be 0/0. Normal sector numbers are 1–3 |
| Checkpoint gap | `cars[].checkpoint_gap_ms`, `cars[].checkpoint_interval_ms` | To leader and to preceding car, respectively, at comparable checkpoints |
| World position | `cars[].motion.xyz`, `cars[].motion.relative_xyz` | World coordinates and opponent minus player in world axes |
| Proximity | `cars[].motion.distance_to_player_m` | Straight-line distance in metres |
| Speed | `cars[].motion.speed_kmh`, `cars[].motion.speed_source` | km/h, from focused player physics or estimated movement |
| AI tendencies | `cars[].strength`, `cars[].ai_profile` | Pre-race rating and optional season configuration |
| Fuel planning | `cars[].planned_fuel_raw`, `cars[].setup_litres` | Plan and setup quantities. Neither measures fuel remaining |
| Pit lane and tyre observations | `cars[].in_pit`, `cars[].tyre_front`, `cars[].tyre_rear` | Last observed events. No confirmation of a service or tyre change |
| Final result | `cars[].position`, `cars[].total_ms`, `cars[].gap_ms`, `cars[].interval_ms` | Use with `results_matched` for rank, elapsed time and final gaps |

## Inspect a real response shape

This excerpt comes from the bundled synthetic race. It shows why a missing motion sample still permits a lap-time display.

```json
{
  "position_source": "log_checkpoint",
  "grid_confirmed": true,
  "motion_matched": false,
  "results_matched": false,
  "cars": [
    {
      "driver_name": "Ana García",
      "grid": 2,
      "position": 1,
      "motion": null,
      "laps": [
        {"lap": 1, "time_ms": 120000, "sectors_ms": [40000, 40000, 40000], "sector_1_source": "log"}
      ]
    }
  ]
}
```

[Generate the complete two-car response](getting-started.md) · [Understand order changes](live-race-positions.md) · [Handle incomplete identities](ai-opponent-telemetry.md)
