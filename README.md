![EVO-XSM by EWSimRacing LLC — AI opponent telemetry for Assetto Corsa EVO](assets/github-banner.jpg)

# EVO-XSM – Assetto Corsa EVO Extended Shared Memory & AI Opponent Telemetry SDK

**Extended Shared Memory** · EWSimRacing LLC · Windows x64

[![Windows build](https://github.com/EWSimRacing/EVO-XSM/actions/workflows/windows.yml/badge.svg)](https://github.com/EWSimRacing/EVO-XSM/actions/workflows/windows.yml) [![License: EVO-XSM Attribution 1.0](https://img.shields.io/badge/license-Attribution%201.0-28775b)](LICENSE) [![SDK 0.1.1](https://img.shields.io/badge/SDK-0.1.1%20preview-155bb3)](https://github.com/EWSimRacing/EVO-XSM/releases/tag/v0.1.1)

**EVO-XSM** is a read-only Windows x64 telemetry SDK from **EWSimRacing LLC** for Assetto Corsa EVO (ACEVO). It combines the game's shared memory, logs, season data and race results to follow AI opponents in offline **Instant Race** sessions.

Build a dashboard, timing tool or race engineer in **C++, C# or Python**. Get driver names, grid positions, lap and sector times, estimated speeds and verified finishing positions as JSON. Your app loads one DLL. Players install nothing in EVO.

[Download v0.1.1](https://github.com/EWSimRacing/EVO-XSM/releases/download/v0.1.1/EVO-XSM-0.1.1-win-x64.zip) · [Getting started](docs/getting-started.md) · [FAQ](docs/faq.md) · [Telemetry fields](docs/telemetry-fields.md) · [API](docs/api.md)

## I'm a player. Do I need to download anything?

**If your app includes EVO-XSM, you're all set.** Open your app and start an offline Instant Race with AI opponents. Follow your app's instructions for selecting Assetto Corsa EVO.

Leave your EVO and mods folders alone. The DLL is a component that an app loads. It has no dashboard of its own. If your app doesn't support EVO-XSM yet, downloading the DLL alone won't add support. You can share this page with the app's developer.

## I'm a developer. How do I download it?

**Published preview v0.1.1** is the download below. The `main` branch contains [v0.1.2 changes](CHANGELOG.md) for local builds. Both use ABI 1.

**Free for personal and commercial use with credit.** When you share an app or service that uses the SDK, put **EVO-XSM by EWSimRacing LLC** in a place users can find, such as About or Credits. [Copy the credit and see what to include](ATTRIBUTION.md).

1. **[Download EVO-XSM v0.1.1 for Windows x64 (ZIP)](https://github.com/EWSimRacing/EVO-XSM/releases/download/v0.1.1/EVO-XSM-0.1.1-win-x64.zip)**. You can also open the [release page](https://github.com/EWSimRacing/EVO-XSM/releases/tag/v0.1.1) and choose `EVO-XSM-0.1.1-win-x64.zip` under **Assets**. GitHub's **Code → Download ZIP** contains source files only.
2. In File Explorer, right-click the ZIP and select **Extract All**. Open the extracted folder containing `bin` and `examples`.
3. Find `EVO-XSM.dll` inside `bin`. Keep the folders together to try the demo below, or [choose your programming language](#integrate) to add the DLL to your app.

The reader combines shared memory, game logs, season data and results on the local PC. It only reads game data and needs no HUD changes, separate service or network connection.

## Developer guides

| I want to… | Start here |
|---|---|
| Read my first standings snapshot | [Windows quick start](docs/getting-started.md) · [Troubleshooting and FAQ](docs/faq.md) |
| Choose a data source | [Native shared memory vs EVO-XSM](docs/native-vs-extended-telemetry.md) |
| Track named AI cars and individual splits | [AI opponent telemetry](docs/ai-opponent-telemetry.md) · [Field lookup](docs/telemetry-fields.md) |
| Interpret a pass, gap or finish | [Live race positions](docs/live-race-positions.md) · [Recorded race results](docs/validation.md) |
| Integrate the DLL | [Python](docs/python-integration.md) · [C#](docs/csharp-integration.md) · [C++](docs/cpp-integration.md) · [SimHub plugin design](docs/simhub-integration.md) |
| Check implementation details | [ABI and JSON reference](docs/api.md) · [Build and checksums](docs/build.md) · [Sources and acknowledgements](docs/references.md) |
| Help validate another circuit | [Calibrating a new track](docs/track-calibration.md) |

[Documentation index for AI tools](https://github.com/EWSimRacing/EVO-XSM/blob/main/llms.txt) · [Report an issue](https://github.com/EWSimRacing/EVO-XSM/issues/new/choose)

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

### What comes back?

This trimmed JSON comes from `examples/instant-race.txt`. Ana started second and finished the lap one second ahead. The log ended without an attached results file, so the order still comes from timing checkpoints.

```json
{
  "ended": true,
  "position_source": "log_checkpoint",
  "results_matched": false,
  "cars": [
    { "position": 1, "driver_name": "Ana García", "ai": true, "grid": 2, "best_lap_ms": 120000 },
    { "position": 2, "driver_name": "Example Player", "ai": false, "grid": 1, "best_lap_ms": 121000 }
  ]
}
```

Captured Python terminal output for the same simulated race

```text
> python -B .\examples\python\standings.py .\examples\instant-race.txt
Ended | 2 entries | log_checkpoint | 0 unassigned motion records
 1  Ana García                   1 logged laps  02:00.000
 2  Example Player               1 logged laps  02:01.000
```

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

**What we tested.** Across five recorded 11-car Instant Races at Brands Hatch GP and Monza GP on EVO 0.10.1 and 0.10.2, the SDK matched 150 AI laps and 450 AI sector values. Ten first-sector times were calculated. See the [replay method, results and limitations](docs/validation.md).

This developer preview still needs independent live validation. Other layouts fall back to log timing. Online races, driver swaps, pit service, lapped traffic and larger grids are unverified. Game updates may change memory layouts and file formats.

The reader works locally. Snapshots can contain player names, race history and vehicle identifiers. Redact personal data before sharing diagnostics. For vulnerabilities, see [security reporting](SECURITY.md). For changes and support, see [the changelog](CHANGELOG.md) and [contributing guide](https://github.com/EWSimRacing/EVO-XSM/blob/main/CONTRIBUTING.md).

## Telemetry Pulse artwork

[EVO-XSM logo (SVG)](assets/evo-xsm.svg) · [Pulse icon (PNG)](assets/pulse-avatar.png) · [Social preview (JPG)](assets/social-preview.jpg)

## License and game rights

The [EVO-XSM Attribution License 1.0](LICENSE) covers this version. You can modify the SDK, bundle it in a paid app and keep your own code private. There are no royalties or registration fees.

- Give users a readable credit in your interface. For tools and services without a graphical interface, use the README, help output or documentation. [Examples and checklist](ATTRIBUTION.md)
- When shipping the DLL, include `LICENSE`, `THIRD_PARTY_NOTICES.md` and `licenses/nlohmann-json.txt` from the SDK. [Dependency notices](THIRD_PARTY_NOTICES.md)
- The earlier [v0.1.0 release](https://github.com/EWSimRacing/EVO-XSM/blob/v0.1.0/LICENSE) keeps its MIT terms. The new credit requirement applies to v0.1.1 and other versions released under the attribution license.

The SDK license covers EVO-XSM only. The [Assetto Corsa EVO EULA](https://store.steampowered.com/eula/3058630_eula_0) separately governs use of the game. Sections 5 and 6 address personal use, commercial use, information extraction and confidentiality. Check those terms and obtain any required written permission from KUNOS before commercial use involving the game. This project grants no rights to the game, its data, branding or assets.

EVO-XSM is independent of KUNOS Simulazioni and 505 Games. It is not an official product or endorsed integration.
