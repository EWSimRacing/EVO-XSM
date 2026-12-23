# Calibrating a new track

[SDK overview](../README.md) · [Recorded validation](validation.md) · [Position sources](live-race-positions.md)

Only Brands Hatch GP and Monza GP have calibrated motion gates. A gate estimates when a car crosses a timing line between two motion samples. The native log supplies checkpoint timing and matched results supply the final order.

## Record two separate offline Instant Races

1. Record the exact track and layout strings, EVO build, SDK version, grid size including the player, planned and completed laps, start type and any restarts, pauses or pit visits. Start recording before the grid and continue through classification. Keep one race separate for validation.
2. Preserve these files **locally** under the Windows Saved Games folder in `ACE` before another race overwrites them.
   - `Logs/log-<timestamp>.txt` for grid, start, split, lap and end events. Record local time zone and log arrival times separately when possible.
   - `last_season.seasondefinition.json` if present, for roster checks.
   - `Results/YYMMDD-HHMM_SP_Race.sessionresults` for the matching finish, if present.
3. A log alone cannot locate the timing lines. A recording app must also save a timestamped motion trace. The SDK does not automatically create one. Keep the original samples and document gaps. Use Unix milliseconds on the same clock as log receipt, including during pauses.
4. For replay, keep the graphics page (4,900 bytes), static page (208 bytes) and optional physics page (800 bytes) locally. A derived trace should retain a consistent anonymous car label, sample time, XYZ, player and focus labels, lap and game clock. In graphics, focus and player IDs start at offsets 8 and 24, clock at 188 and lap at 2384. For slots 0–59, XYZ is three floats at `3124 + 12 × slot` and vehicle ID is two 64-bit values at `3940 + 16 × slot`. Associate by ID across frames. Track and layout start at static offsets 136 and 169.

## Estimate and verify the lines

The [current implementation](https://github.com/EWSimRacing/EVO-XSM/blob/main/src/native.cpp) identifies the calibration recordings and crossing checks. The following fitting procedure is a suggested method. The original fitting steps are not recorded in the source.

- Align several cars' paths with S1, S2 and finish events using event time. Check clock offsets and delayed log delivery. Estimate a central XYZ crossing and normalized XZ direction of travel for each line. Verify whether the first crossing after green is the finish line or S1.
- Inspect crossings from the negative to the nonnegative side of the line. The current reader interpolates between samples at most 800 ms apart and checks speed, height and proximity. The interpolated crossing must be within 16 m of the center in XZ.
- Freeze the proposed gates before scoring the second race. Withhold post-start timing events from the candidate and compare the full order once per second against the original log. Report matches, total checks, missing samples and false or missed crossings. Score delayed log corrections separately. Monza still needs this independent check.

## Submit a redacted report

Open a [GitHub issue](https://github.com/EWSimRacing/EVO-XSM/issues/new/choose) titled **Track calibration — track and layout**. Include session metadata, sample rate, longest gap, available file types, proposed gate coordinates and validation counts if available. A short example can use relative milliseconds and fictional car labels. If you have no motion capture, submit metadata and describe what you observed.

Do not upload raw files, player names, vehicle IDs, account details, game assets or private paths. Share only measurements you have permission to contribute.
