# Assetto Corsa EVO telemetry FAQ

[SDK overview](../README.md) · [First snapshot](getting-started.md) · [Field lookup](telemetry-fields.md)

## Does Assetto Corsa EVO support shared memory?

Yes. EVO exposes Windows shared memory for physics, graphics and session metadata. EVO-XSM combines these pages with native game files so a developer can connect motion to a named opponent and its timing history. [Which source supplies each field?](native-vs-extended-telemetry.md)

## How do I get AI driver names and race positions?

Read `cars` when `grid_confirmed` is true and `identity_conflict` is false. Filter for `ai == true`. Display `driver_name` and `position` with the current `position_source`. Check `motion_matched` before associating live coordinates with a driver. [Worked example](ai-opponent-telemetry.md)

## Can I get individual AI lap times and sector splits?

Yes, when EVO logs the events. Read `laps[].time_ms` and `laps[].sectors_ms` on each car. The first sector can be calculated from the lap and two remaining sectors. Check `sector_1_source`. A missing split means unknown. [Replay coverage](validation.md#identity-and-classification)

## Why did an overtake happen before the leaderboard changed?

Standings update at timing lines. EVO can buffer its logs. On Brands Hatch GP and Monza GP, the SDK can use motion to estimate a crossing while waiting for a logged one. [How provisional positions work](live-race-positions.md)

## Can I build a race engineer or spotter?

A race engineer can report last laps, changes in recorded order and intervals at common checkpoints. Check which timing line each car has reached and suppress old data. World coordinates and straight-line distances alone cannot establish left or right overlap. The SDK supplies no ready-made spotter calls or AI pedal inputs.

## Do I install the DLL in EVO or SimHub?

No. An x64 application loads the DLL. Leave EVO's game and mods folders alone. A SimHub developer needs a plugin that consumes the SDK and publishes properties. [SimHub integration design](simhub-integration.md)

## How do I use Python, C# or C++?

Start with the [Windows x64 release](https://github.com/EWSimRacing/EVO-XSM/releases/tag/v0.1.1). Choose [Python with ctypes](python-integration.md), [C# with .NET 10](csharp-integration.md) or [C++ with the C ABI](cpp-integration.md). Each guide uses the same synthetic two-car log.

## Why is the DLL missing or failing to load?

GitHub source archives contain the source code. Download the Windows x64 SDK ZIP under release assets for the compiled DLL. Extract the entire archive. Check that the host process is x64 and run the [version check](getting-started.md) before debugging your integration.

## Why is the reader waiting or showing unnamed cars?

Use an offline Instant Race with AI. Live mode needs advancing graphics packets. Continue polling while the grid and log catch up. For anonymous motion, inspect `unmatched_motion` and check `identity_conflict`. Avoid joining by array index. Test the bundled log separately to isolate game input from DLL loading.

## Why is the race over but the result missing?

`ended` records the session phase. `results_matched` requires a compatible results file for that race. A log-only demonstration has no result file. Keep a live reader running after the finish and save the matched snapshot before reset. [Reader lifecycle](api.md#typical-use)

## Does it work in multiplayer or on every track?

The preview targets offline Instant Race. Testing used recordings from EVO 0.10.1 and 0.10.2. Online play and other modes are unverified. Other circuits can use logged crossings where available. [Test scope and limitations](validation.md)

## Is EVO-XSM free for commercial applications?

The v0.1.1 [SDK license](../LICENSE) permits paid apps without royalties. Display **EVO-XSM by EWSimRacing LLC** or equivalent credit and keep the required notices. Players running a finished app need take no action. [Attribution checklist](../ATTRIBUTION.md) · [Separate game terms](https://store.steampowered.com/eula/3058630_eula_0)

## How do I report a problem without sharing private data?

Include your SDK version, game build, session mode, circuit and a short description of what changed. Remove player names and identifiers. Use synthetic data in a [bug report](https://github.com/EWSimRacing/EVO-XSM/issues/new/choose) and follow the [security policy](../SECURITY.md) for sensitive reports.
