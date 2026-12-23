# Live race positions, overtakes and gaps in Assetto Corsa EVO

[SDK overview](../README.md) · [Field lookup](telemetry-fields.md) · [Replay measurements](validation.md)

EVO-XSM reports the best available **timing-line order** for an offline Instant Race. Cars can pass between timing lines. A change in `position` identifies a change in reported order, without establishing the exact moment or location of a pass.

## Decide what to display

Read `position_source` on each snapshot. The source may change as delayed events arrive.

| Source | Suggested label | Interpretation |
|---|---|---|
| `grid` | Starting grid | Starting places before timed crossings |
| `log_checkpoint` | Last recorded order | Crossings received from the game log |
| `motion_gate` | Estimated order | At least one crossing used an estimate from motion |
| `result` | Final classification | Use when `results_matched` is true |

On Brands Hatch GP and Monza GP, the SDK can interpolate when a car passed a calibrated line between two XYZ samples. A later log entry at that checkpoint replaces the estimate. Inspect each car's `checkpoint_source` to see which crossing was estimated. On other layouts expect logged timing updates. Missing packets, pauses or changes to the circuit can reduce accuracy.

## Why did the gap disappear?

Suppose P1 has just crossed sector 2 and P2 is still approaching it. Comparing P1's sector 2 time to P2's sector 1 time would exaggerate the gap. The SDK omits an interval when the crossings are incomparable. Show a dash until a common checkpoint is available. Keep a genuine zero as zero.

- `checkpoint_gap_ms` compares with the leader. `checkpoint_interval_ms` compares with the preceding car.
- `motion.distance_to_player_m` is straight-line separation. On a hairpin, two close cars may be far apart along the lap.
- `log_age_ms` includes time between events. It cannot by itself tell you how long the game delayed a write.

## When can a race engineer announce the result?

Treat estimates as provisional. Avoid replaying pass calls when a buffered log corrects an estimate. After `ended`, keep polling. The live reader allows up to 15 seconds after motion stops for late completion. Cache a verified result before reset. If the classification never matches, label the last known standings as provisional.

The [validation report](validation.md#position-tests) compares complete orders against recorded checkpoints. Those figures measure replay agreement. They do not measure the time between an on-track overtake and a spoken call.
