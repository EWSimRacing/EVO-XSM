# EVO-XSM 0.1.x validation

[SDK overview](../README.md) · [Live race positions](live-race-positions.md) · [Sources and acknowledgements](references.md)

Windows x64 • five recorded three-lap Instant Races • ten AI opponents and one player per race

The replay harness feeds the compiled DLL game-generated gameplay and server lines plus reconstructed graphics packets. The original capture recorded world coordinates, anonymized IDs and player timing. Vehicle IDs are recovered from the log. UI and probe messages are excluded. A separate scorer compares predictions after the replay.

## Position tests

Each check compares the entire 11-car order once per second from green until overtime. A single incorrect place counts as a failed check. The reference is the chronological order of native timing-line events. The order reported between lines can differ from on-track running order.

| Session | Timing records available after green | Complete orders matching |
|---|---|---:|
| Brands Hatch GP 0.10.1, 02:28 | Withheld | 363 / 364 |
| Brands Hatch GP 0.10.1, 03:07 | Measured receipt times | 363 / 364 |
| Brands Hatch GP 0.10.2, 12:07 | Withheld | 289 / 289 |
| Brands Hatch GP 0.10.2, 14:13 | Withheld | 342 / 342 |
| Monza GP 0.10.2, 14:35 | Withheld | 438 / 438 |

The 03:07 comparison assumes the roster and grid were available before green. With the measured delivery delays, the last log order alone agreed 197/364 times (54.1%). Motion-assisted order agreed 363/364 times (99.7%). Only this run had a complete unprobed log delivery trace. A separate stress test withheld every post-start timing record on the other four runs.

On the two races with archived UI observations, the motion-only order also matched 340 of 341 full leaderboard samples at Brands Hatch and 437 of 438 at Monza. The map calibration used the Brands Hatch 12:07 recording and the Monza recording. Monza therefore still needs independent validation. The 02:28 trace exposed missing samples longer than 600 ms. The detector now permits up to 800 ms with direction, distance, height and speed checks.

## Identity and classification

The five sessions contained 50 AI entries, 150 AI laps and 450 AI sector values. Ten first sectors used lap duration minus the other two sectors. The DLL agreed with the archived AI measurements for all five races. It accepted the five matching results and rejected twenty cross-race combinations. The remaining Monza season record contained all ten AI profiles. The other four sessions used their own logs and results. Front and rear tyre identifiers were available before green for only 15 of 50 opponents.

These measurements describe offline playback. They do not establish live frame rate, game log delivery on another installation, other tracks, nonstandard starts, penalties, retirements, lapped traffic, driver swaps, pit service or online operation. The application should always expose the source and age of timing information.
