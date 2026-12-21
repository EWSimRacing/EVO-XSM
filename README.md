# EVO-XSM for Assetto Corsa EVO

**Extended Shared Memory** · EWSimRacing LLC · Windows x64

[![Windows build](https://github.com/EWSimRacing/EVO-XSM/actions/workflows/windows.yml/badge.svg)](https://github.com/EWSimRacing/EVO-XSM/actions/workflows/windows.yml) [![License: EVO-XSM Attribution 1.0](https://img.shields.io/badge/license-Attribution%201.0-28775b)](LICENSE) [![SDK 0.1.1](https://img.shields.io/badge/SDK-0.1.1%20preview-155bb3)](https://github.com/EWSimRacing/EVO-XSM/releases/tag/v0.1.1)

EVO-XSM lets dashboards, race engineers and timing apps follow AI opponents in **Assetto Corsa EVO** offline Instant Races on 64-bit Windows.

## I'm a player. Do I need to download anything?

**If your app includes EVO-XSM, you're all set.** Open your app and start an offline Instant Race with AI opponents. Follow your app's instructions for selecting Assetto Corsa EVO.

Leave your EVO and mods folders alone. The DLL is a component that an app loads. It has no dashboard of its own. If your app doesn't support EVO-XSM yet, downloading the DLL alone won't add support. You can share this page with the app's developer.

## I'm a developer. How do I download it?

**Free for personal and commercial use with credit.** When you share an app or service that uses the SDK, put **EVO-XSM by EWSimRacing LLC** in a place users can find, such as About or Credits. [Copy the credit and see what to include](ATTRIBUTION.md).

1. **[Download EVO-XSM v0.1.1 for Windows x64 (ZIP)](https://github.com/EWSimRacing/EVO-XSM/releases/download/v0.1.1/EVO-XSM-0.1.1-win-x64.zip)**. You can also open the [release page](https://github.com/EWSimRacing/EVO-XSM/releases/tag/v0.1.1) and choose `EVO-XSM-0.1.1-win-x64.zip` under **Assets**. GitHub's **Code → Download ZIP** contains source files only.
2. In File Explorer, right-click the ZIP and select **Extract All**. Open the extracted folder containing `bin` and `examples`.
3. Find `EVO-XSM.dll` inside `bin`. Keep the folders together to try the demo below, or [choose your programming language](#integrate) to add the DLL to your app.

The reader combines shared memory, game logs, season data and results on the local PC. It only reads game data and needs no HUD changes, separate service or network connection.

[API and fields](docs/api.md) · [Validation](docs/validation.md) · [Report an issue](https://github.com/EWSimRacing/EVO-XSM/issues/new/choose)

## Try it in a minute

You can try a simulated two-car race without installing EVO or Python. In the folder containing `bin` and `examples`, click the File Explorer address bar, type `powershell` and press Enter. Paste this command into PowerShell and press Enter.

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

The [EVO-XSM Attribution License 1.0](LICENSE) covers this version. You can modify the SDK, bundle it in a paid app and keep your own code private. There are no royalties or registration fees.

- Give users a readable credit in your interface. For tools and services without a graphical interface, use the README, help output or documentation. [Examples and checklist](ATTRIBUTION.md)
- When shipping the DLL, include `LICENSE`, `THIRD_PARTY_NOTICES.md` and `licenses/nlohmann-json.txt` from the SDK. [Dependency notices](THIRD_PARTY_NOTICES.md)
- The earlier [v0.1.0 release](https://github.com/EWSimRacing/EVO-XSM/blob/v0.1.0/LICENSE) keeps its MIT terms. The new credit requirement applies to v0.1.1 and other versions released under the attribution license.

The SDK license covers EVO-XSM only. The [Assetto Corsa EVO EULA](https://store.steampowered.com/eula/3058630_eula_0) separately governs use of the game. Sections 5 and 6 address personal use, commercial use, information extraction and confidentiality. Check those terms and obtain any required written permission from KUNOS before commercial use involving the game. This project grants no rights to the game, its data, branding or assets.

EVO-XSM is independent of KUNOS Simulazioni and 505 Games. It is not an official product or endorsed integration.
