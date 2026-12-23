# EVO-XSM for Assetto Corsa EVO · ABI 1

[SDK overview](../README.md) · [First snapshot](getting-started.md) · [Field lookup](telemetry-fields.md) · [Interpreting race positions](live-race-positions.md)

The C header defines all functions and status codes. The DLL exposes unmangled exports on Windows x64. The application owns the handle, input bytes and output buffer. Use one thread per handle or serialize calls. Different readers share no session state. No reader starts a worker thread.

## Typical use

1. Check `xsm_abi_version() == 1`. Call `xsm_create(XSM_LIVE, NULL)` or supply the UTF-8 path to a specific game log. A null result indicates failure. Automatic discovery selects the newest standard timestamped log name in the Windows Saved Games folder under `ACE\Logs`.
2. Poll repeatedly. The first active packet establishes a baseline. A subsequent changed graphics packet is required before reading the log. Each poll ingests up to 4 MiB from the log. Large histories may need multiple polls to catch up. Work runs on the calling thread, so keep it off a latency-sensitive render loop. Ignore telemetry while the reader reports waiting.
3. Call `xsm_snapshot_json(h, NULL, 0, &n)`, expecting `XSM_BUFFER`. Allocate n bytes, then call `xsm_snapshot_json(h, bytes, n, &n)`. Expect `XSM_OK`. The final byte is a NUL. Parse the preceding n−1 UTF-8 bytes. No snapshot changes occur between calls unless you update the handle.
4. Use `xsm_reset` to discard state and reread the current input, or `xsm_destroy` to release the handle. Do not use the handle after destruction.

For recorded input create a manual reader with a null path. Feed raw EVO log bytes in order through `xsm_feed_log`. Partial lines are buffered until a newline. Feed complete packet copies through `xsm_feed_memory` in chronological order if available. Graphics requires 4,900 bytes. Optional physics and static buffers require 800 and 208 bytes respectively. Pass a null pointer and zero size to omit one. A log alone cannot recreate XYZ motion. Use a separate reader or reset for each recording.

| Code | Meaning |
| --- | --- |
| 0 | Success |
| 1 | Waiting for active, advancing graphics data |
| 2 | Output size query or insufficient capacity. Destination is unchanged. |
| −1 | Invalid arguments, wrong mode, rejected manual file or oversized live file |
| −2 | Log I/O error |
| −3 | Processing error |

On a negative status, copy the text returned by `xsm_last_error` before the next operation. The library owns that string.

## Input limits and recovery

Starting with the 0.1.2 source build, live polling compares two complete copies of each page it reads. It tries up to three pairs per page. An unstable page returns `XSM_WAITING` without advancing the packet or draining the race. Missing physics and static pages remain optional. Matching copies reduce the risk of a torn read. They cannot detect a writer paused midway through an update or synchronize separate pages. Manual callers must supply stable copies themselves.

| Input | Inclusive limit | Handling |
|---|---:|---|
| Season JSON | 8 MiB (8,388,608 bytes) | Parser event depths 0 through 63, root at 0 |
| Session results | 1 MiB (1,048,576 bytes) | Up to 4,096 fields per decoded record, including unknown fields. Integer encodings use at most 10 bytes and tags fit 32 bits. |
| Live log | 64 reads of 65,536 bytes per poll | Up to 4 MiB per call. The next call resumes at the saved byte offset. |
| Individual log line | 65,536 bytes before newline | Longer lines are skipped through the next newline and counted in `rejected`. |
| Graphics, physics, static | 4,900 / 800 / 208 bytes read | Minimum supplied lengths when present. Extra manual bytes are unused. |

File limits apply to the complete input before parsing. Larger grids and two-hour races have not established a safe upper bound. Manual input returns `XSM_INVALID` with a size message or an invalid/unmatched message. Rejected input leaves previously matched data intact.

For a live file within the session time window, an oversized candidate reports `XSM_INVALID` once per file type per run. Read `xsm_last_error` immediately, log the diagnostic and continue polling the same handle. Python raises `RuntimeError` for a negative status. Catch that specific size error in your polling loop. The reader continues checking for a usable replacement. Unrelated or incomplete optional files do not establish a match. Check `season_matched` and `results_matched` before using those fields.

## Native Instant Race snapshots in 0.1.x

The DLL is read-only. Live readers automatically look beside the Logs directory for `last_season.seasondefinition.json` and the timestamped `Results/*_SP_Race.sessionresults` file. The season is optional. The DLL checks file times, venue, roster and driver assignments before merging data. A full result needs matching names, car numbers, completed lap counts, available best laps and unique positions. Partial results, unrelated files and unsupported formats are ignored. Saved Games may overwrite the roster. The reader checks for late completion for up to 15 seconds after motion stops. Cache the last result before the reader resets.

Manual readers accept `xsm_feed_season` after the completed grid and `xsm_feed_results` after the Ended phase. Pass an entire file as bytes using the caller's recorded session. These inputs cannot verify filesystem timestamps. A rejected file returns XSM_INVALID and leaves previously accepted data intact. Equivalent Python methods are `feed_season` and `feed_results`, with `FeedSeason` and `FeedResults` in C#. The functions use the same reader handle and ABI version as live polling.

### Reading standings

| Root field | Meaning |
|---|---|
| sdk_version, abi, mode | DLL version, interface version and live or manual mode |
| run, phase, ended, session | Game start time in Unix ms, latest logged phase, end indicator and session details. Includes venue, planned_laps, green_ms and end_ms. Log times are local to the recording PC. Replay using its time zone. |
| track, memory_status, motion_ms | Game metadata, graphics status and latest native packet time. Active status is 2. |
| grid_confirmed, motion_matched | Complete unique logged entries with one player, then full ID and player agreement with active graphics. A partial grid can remain anonymous during loading. |
| identity_conflict, unmatched_motion | Incompatible or ambiguous state and unattached native records. Never join by display name, proximity or array position. |
| season_matched, results_matched | Whether the optional files were accepted |
| native_event_ms, log_age_ms, log_checkpoint_ms | Latest phase or split timestamp, elapsed time between that event and the motion packet when known, and latest logged split. Age includes time spent between events. It cannot measure file latency by itself. |
| gate_track_supported, ranks_ms | Whether the track and layout have calibrated timing lines, and the time associated with the last ranking update. A zero timestamp means unavailable. |
| position_source | `grid` before timed crossings, `log_checkpoint` for logged order, `motion_gate` when any car's projected crossing contributes, `result` after verified classification |
| cars | Ordered standings or anonymous grid entries. Unsupported modes can return only anonymous data. |

The predictor tests consecutive native XYZ samples against finite directional timing lines on Brands Hatch GP and Monza GP. It interpolates crossing times and ranks by latest checkpoint, crossing time and event sequence. Grid position breaks remaining ties. A delayed logged crossing replaces an estimate at the same checkpoint. An older report cannot move the clock back. Unsupported tracks, missing metadata or uncertain identities use the last available log order. Long gaps, unusual start positions, off-track movement, changes to track geometry and missing splits can make estimates stale or incorrect. Do not use them to adjudicate a race.

### Per-car fields

| Fields | Source and units |
|---|---|
| vehicle_id, car_number, player, ai, driver_name, first_name, last_name, strength | Session vehicle ID, game number (zero is valid), identity and pre-race AI strength. Prefer driver_name for display. Name splitting is approximate until season data arrives. |
| grid, position, log_position, places_gained | One-based starting place, best current order, order without projection or result correction, and grid minus position |
| car_model, pit_slot, planned_laps, planned_fuel_raw, setup_litres | Internal model ID and pre-race setup. The fuel plan is the raw log value. Setup litres and the plan do not measure remaining fuel. |
| car_location, in_pit, location_event_ms, tyre_front, tyre_rear, tyre_event_ms | Last observed events. Pitlane means lane presence. A pit stop, tyre change or service is unconfirmed. Tyre fields are sparse. |
| driver_key, nation, nick_name, ai_profile, overall_strength, car_preset, performance_index, ballast, restrictor | Optional season data. AI settings describe configuration. They do not measure actions. Results can also supply nation and AI driver key. |
| motion.xyz, motion.relative_xyz, motion.distance_to_player_m | World XYZ, opponent minus player in world axes, and straight-line distance in metres. These are not track distance or driver-local coordinates. |
| motion.speed_kmh, motion.speed_source, motion.estimated_velocity_mps, motion.estimate_window_ms | Player physics or displacement estimate using 220–500 ms of the player's running clock. Resets, pauses and focus changes can leave estimates null. |
| laps[], last_lap_ms, best_lap_ms, last_lap_time, best_lap_time | Completed log laps, numeric milliseconds and formatted times. Each lap includes lap, time_ms, sectors_ms and sector_1_source. A first lap with pre-start time uses lap minus sectors 2 and 3. Partial splits may be missing. |
| total_laps, partial_lap, partial_sectors_ms | Completed crossings may lead the logged lap array. Partial splits omit uncertain lap-one first sectors. |
| checkpoint_source, checkpoint_lap, checkpoint_sector, checkpoint_ms, log_checkpoint_ms | Latest per-car crossing, source (`motion_gate` or `log`), sector 1–3 and times. The opening start-line crossing is lap 0, sector 0. |
| checkpoint_elapsed_ms, checkpoint_interval_ms, checkpoint_gap_ms | Time from green and differences to the car ahead or leader at a common latest checkpoint. Omitted when incomparable. Motion times can include pauses. |
| total_ms, total_time, interval_ms, gap_ms, best_sectors_ms, car_brand, car_name | Final elapsed time, formatted total, official gaps to preceding car and winner, best-lap splits and display model from the result file |

Direct physics stays with the focused player. No full-field AI pedals, steering, RPM, gear, remaining fuel, tyre wear, damage, penalties or exact continuous gaps are provided. Null and absent fields must be tolerated. The fields `seq`, `hud_stale`, `timing_ms` and `sequence_gaps` concern archived HUD records only. A missing HUD does not invalidate native data.

## Legacy HUD recording compatibility

`EWSR_HUD2` is deprecated for new integrations. The reader retains support for archived recordings and the shipped `examples/demo.txt` regression fixture. Use `examples/instant-race.txt` for new work.

Existing recordings with EWSR_HUD2 records continue to use their original board schema below. These fields and flags describe that path only. No collector or UI modifications are included in the SDK.

### Legacy snapshot fields

Times ending in `_ms` use milliseconds. Root source timestamps are Unix time. Timing strings preserve EVO formatting. Consumers should tolerate new fields, nulls and fields that are absent.

| Root field | Meaning |
| --- | --- |
| abi, mode | Schema version and live/manual mode |
| run, seq, phase, session | HUD run timestamp, message sequence, phase and raw session fields. Zero run means no HUD schema yet. |
| ended | The collector reported Ended. The last populated board is retained until reset. Cache your last complete result across disconnects. |
| track, memory_status | Available game version, track and layout, plus graphics status. Active status is 2. |
| timing_ms, ranks_ms, motion_ms | Most recent full HUD sample, rank sample and native motion packet respectively. Zero means absent. Full timing usually updates about once a second, intermediate ranks about five times a second. |
| grid_confirmed | Two matching pre-start HUD boards agree with the logged grid, focused player and starting positions. This is a candidate identity mapping. |
| motion_matched | Player ID and complete native ID set also agree. Only then is motion attached to named drivers. |
| identity_conflict, hud_stale | Ambiguity or incompatible field, and live HUD timestamps more than five seconds away from motion, including missing timestamps. Avoid combining sources while flagged. |
| rejected, sequence_gaps | Rejected or unfinished records and detected sequence discontinuities since reset. |
| cars | Most recent standings in scored order, or anonymous log grid entries before the HUD supplies a board. |
| unmatched_motion | Unassigned native vehicle data. IDs are session-scoped. Never match these by name, array index, position or proximity alone. |

### Legacy car fields

- `car_number` can be zero. Use the session and number together. `vehicle_id` is the two 64-bit halves encoded as 32 hexadecimal digits. `player`, `grid` and `position` identify the driver and one-based starting and scored positions.
- `first_name`, `last_name`, `nation`, `car_brand`, `car_name`, `tyre_compound`, `state`, `penalties`, `in_pit`, `car_location` and `num_pits` come from the HUD. Pit presence alone does not establish a stop.
- `total_laps`, `last_lap_time`, `best_lap_time`, `total_time`, `time_diff` and `relative_gap` preserve HUD scoring. Use the supplied position to break displayed ties.
- `laps[]` contains log crossings with lap, time_ms, sectors_ms and sector_1_source. Missing or inconsistent splits can produce null. When the first lap includes pre-race time, the library subtracts sectors 2 and 3 from the lap duration and labels the result `lap_minus_s2_s3`. Polling clients can deduplicate by run, vehicle ID and lap.
- `map_xy`, `angle` and optional `radar_xy` are HUD values. A car disappearing from radar does not mean it left the race.
- `motion.xyz` is in game world coordinates. `motion.speed_kmh` is nullable. `speed_source` is physics, estimated or null. Estimation uses world displacement over 220–500 ms of the player's lap clock. Pauses, resets, focus changes and gaps can interrupt estimates.
- Direct `physics` is limited to the focused player. It can include gas, brake, fuel_l, gear_raw, rpm, steering, speed_kmh, velocity, acceleration and wheel slip values. Treat gear as raw. AI pedal positions, fuel and tyre wear are unavailable.

The library expects the recorded EVO 0.10.2 layout. Its minimum buffer size checks do not establish compatibility with future releases. Revalidate when the game or loader changes.
