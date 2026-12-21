# EVO-XSM for Assetto Corsa EVO

**Extended Shared Memory** · EWSimRacing · Windows x64

[![Windows build](https://github.com/EWSimRacing/EVO-XSM/actions/workflows/windows.yml/badge.svg)](https://github.com/EWSimRacing/EVO-XSM/actions/workflows/windows.yml) [![License: MIT](https://img.shields.io/badge/license-MIT-28775b)](LICENSE) [![SDK 0.1.0](https://img.shields.io/badge/SDK-0.1.0%20preview-155bb3)](https://github.com/EWSimRacing/EVO-XSM/releases/tag/v0.1.0)

EVO-XSM is a read-only Windows x64 telemetry SDK for offline Instant Race. It lets dashboards, race engineers and timing tools follow individual AI opponents from the starting grid to the final classification.

Your application loads one DLL. The reader combines EVO's existing Windows shared memory with local game logs, season data and race results. **Users install nothing in EVO.** There is no game injection, HUD modification, launcher, background service or network connection from the reader.

[Download the Windows x64 SDK](https://github.com/EWSimRacing/EVO-XSM/releases/download/v0.1.0/EVO-XSM-0.1.0-win-x64.zip) · [API and fields](docs/api.md) · [Validation](docs/validation.md) · [Report an issue](https://github.com/EWSimRacing/EVO-XSM/issues/new/choose)

## Try it in a minute

Download and extract the SDK. Open PowerShell in the extracted `EVO-XSM-0.1.0-win-x64` folder and run the compiled example. The bundled two-car race is synthetic and works without a game installation.

```powershell
.\bin\xsm_example.exe .\examples\instant-race.txt | ConvertFrom-Json |
    Select-Object -ExpandProperty cars |
    Format-Table position, driver_name, grid, best_lap_time
```

Ana García should finish first from second on the grid. For a live display, start the following command with 64-bit Python 3.10+ and drive an offline Instant Race. The script waits for EVO and prints the standings once a second. Press Ctrl+C to exit.

```powershell
python -B .\examples\python\standings.py
```

Building from GitHub source? Follow the [build guide](docs/build.md). The DLL is in the release SDK, separately from GitHub's source archives.

## What the SDK reads

| Data | Availability |
|---|---|
| Driver name, AI flag, car number, model, starting place | Logged vehicle and roster records |
| World XYZ, player-relative offsets and distance | Shared memory when the full set of vehicle IDs matches |
| Opponent speed and velocity | Estimated from motion over 220–500 ms |
| Lap history, sector splits and best laps | Logged events. Some first sectors are calculated from the lap and remaining splits |
| Running order, interval and gap at a timing line | Logged checkpoints with provisional motion estimates on Brands Hatch GP and Monza GP |
| AI traits, nationality, setup, pit-lane and tyre information | Conditional on a matching season file or an observed event. Tyre coverage is sparse |
| Official order, elapsed time and final gaps | Matching race result file |

EVO can buffer log entries. Standings change at timing lines, so a physical pass may happen before a position update. The reader does not supply a continuous official gap, direct AI pedal inputs, remaining AI fuel, tyre wear or damage.

## Integrate

- **C and C++** — Include [evo_xsm.h](include/evo_xsm.h), link `lib/EVO-XSM.lib` and ship `bin/EVO-XSM.dll` beside the x64 executable. See the [C++ example](examples/cpp/main.cpp).
- **C#** — Include [EvoXsm.cs](bindings/csharp/EvoXsm.cs) and deploy the DLL with your application. The [example project](examples/csharp/Standings.csproj) targets .NET 10 x64.
- **Python** — Use [evo_xsm.py](bindings/python/evo_xsm.py) with the [standings example](examples/python/standings.py). Pass an explicit DLL path if you change the SDK layout.

Create a live reader, poll it about every 50 ms on a single thread and parse the UTF-8 JSON snapshot when ready. Keep anonymous motion separate until `motion_matched` is true. Suppress identity-specific calls when `identity_conflict` is true. Check `position_source` before announcing standings.

| Source | Meaning |
|---|---|
| `grid` | Starting order |
| `log_checkpoint` | Latest recorded crossings |
| `motion_gate` | At least one crossing is estimated from XYZ movement |
| `result` | Official classification passed the reader's identity and timing checks |

Continue polling after the finish and save the last snapshot with `results_matched` set. Missing fields are unknown. See [the API guide](docs/api.md) for timestamps, units, lifecycle and error codes.

## Compatibility and privacy

The initial developer preview targets Windows x64. Five saved races on EVO 0.10.1 and 0.10.2 informed testing. The release has not been validated in a fresh live race. Other layouts fall back to log timing. Online races, driver swaps, pit service, lapped traffic and larger grids are unverified. Game updates may change memory layouts and file formats.

The reader works locally. Snapshots can contain player names, race history and vehicle identifiers. Redact personal data before sharing diagnostics. For vulnerabilities, see [security reporting](SECURITY.md). For changes and support, see [the changelog](CHANGELOG.md) and [contributing guide](https://github.com/EWSimRacing/EVO-XSM/blob/main/CONTRIBUTING.md).

## License and game rights

EWSimRacing releases its original SDK code and examples under the [MIT License](LICENSE). You may modify and redistribute that code in free or paid applications. Keep the MIT copyright and permission notice. For binary distribution include `LICENSE`, `THIRD_PARTY_NOTICES.md` and `licenses/nlohmann-json.txt` from the SDK. See [dependency notices](THIRD_PARTY_NOTICES.md).

The MIT grant covers the SDK only. The [Assetto Corsa EVO EULA](https://store.steampowered.com/eula/3058630_eula_0) separately governs use of the game. Sections 5 and 6 address personal use, commercial use, information extraction and confidentiality. Check those terms and obtain any required written permission from KUNOS before commercial use involving the game. This project grants no rights to the game, its data, branding or assets.

EVO-XSM is independent of KUNOS Simulazioni and 505 Games. It is not an official product or endorsed integration.
