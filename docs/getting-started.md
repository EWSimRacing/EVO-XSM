# Read Assetto Corsa EVO telemetry on Windows with EVO-XSM

[SDK overview](../README.md) · [Field lookup](telemetry-fields.md) · [FAQ](faq.md)

You can read a sample race in PowerShell without starting EVO. This walkthrough uses the **v0.1.1 Windows x64** release. Players using an app that already bundles EVO-XSM can skip these steps.

## 1. Get the compiled SDK

Download [EVO-XSM-0.1.1-win-x64.zip](https://github.com/EWSimRacing/EVO-XSM/releases/download/v0.1.1/EVO-XSM-0.1.1-win-x64.zip). The [release page](https://github.com/EWSimRacing/EVO-XSM/releases/tag/v0.1.1) also provides a checksum. The binaries are unsigned. [Verify the ZIP](build.md#verify-a-download) before running it.

Select **Extract All**. Open the folder containing `bin`, `bindings` and `examples`. Type `powershell` in the File Explorer address bar and press Enter. The paths in these guides start in that folder.

## 2. Check the DLL and read a sample race

```powershell
.\bin\xsm_example.exe --version
$race = .\bin\xsm_example.exe .\examples\instant-race.txt | ConvertFrom-Json
$race.cars | Format-Table position, driver_name, grid, best_lap_time
```

The version line should read `EVO-XSM 0.1.1 ABI 1`. The example checks the DLL's ABI and prints the version it was built for. Check `$race.sdk_version` to see the loaded DLL's version. The synthetic log produces these standings.

| Place | Driver | Grid | Best lap |
|---|---|---|---|
| 1 | Ana García | 2 | 02:00.000 |
| 2 | Example Player | 1 | 02:01.000 |

Try `$race.position_source`. It returns `log_checkpoint`. The demo has a complete log but no official result file or live motion. This explains why `ended` is true while `results_matched` and `motion_matched` are false.

## 3. Connect to a live race

With 64-bit Python 3.10 or newer, run this from the same folder.

```powershell
python -B .\examples\python\standings.py
```

Start an offline Instant Race with AI cars in EVO. Keep the player car in focus. The script waits for advancing graphics packets and prints standings about once a second. The first log flush can take time. Keep polling through the finish to allow late results. Press Ctrl+C to stop.

Without Python, run `.\bin\xsm_example.exe` during the race for a one-time JSON check. Use a persistent reader for continuous telemetry.

## 4. Build your integration

Choose [Python](python-integration.md), [C#](csharp-integration.md) or [C++](cpp-integration.md). If you're developing a dashboard plugin, see the [SimHub design notes](simhub-integration.md). Before sharing your app, follow the [credit and redistribution checklist](../ATTRIBUTION.md).
