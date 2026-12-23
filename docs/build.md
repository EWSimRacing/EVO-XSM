# Build and verify the Windows SDK

[SDK overview](../README.md) · [Use the compiled release](getting-started.md) · [Developer FAQ](faq.md)

Use Windows x64 with Visual Studio 2022 or 2026 C++ Build Tools, a Windows SDK, CMake 3.21 or newer and PowerShell 7. Install 64-bit Python 3.10+ for the full test suite. The C# example requires the .NET 10 SDK. The native DLL uses the static MSVC runtime. Python, .NET and a game installation are unnecessary for running the compiled example.

From the repository root run

```powershell
.\build.ps1
```

The script discovers CMake on PATH or in Visual Studio, configures a Release build in `out`, runs CTest and packages the SDK in `dist/public`. The build uses the vendored JSON header and needs no network access. GitHub's automatically generated source archives contain the code rather than the release binaries.

### Verify the examples

```powershell
$dir = 'dist/public/EVO-XSM-0.1.2-win-x64'
& "$dir/bin/xsm_example.exe" --version
python -B tests/test_sdk.py "$dir/bin/EVO-XSM.dll"
python -B "$dir/examples/python/standings.py" "$dir/examples/instant-race.txt"
dotnet run --project "$dir/examples/csharp" -c Release -- "$dir/examples/instant-race.txt"
```

The local build reports version 0.1.2 and ABI 1. Both example standings put García in first place. CTest exercises page contention, recovery, file limits, malformed input, identity, timing and buffer sizing. Without Python 3.10+ local configuration warns and skips the Python suite. CI requires it.

### Verify a download

Download the published v0.1.1 ZIP and its .sha256 file into the same folder. Run this in PowerShell from that folder.

```powershell
$zip = 'EVO-XSM-0.1.1-win-x64.zip'
$expected = ((Get-Content "$zip.sha256" -Raw).Trim() -split '\s+')[0]
if ((Get-FileHash $zip -Algorithm SHA256).Hash -ne $expected) { throw 'Checksum mismatch' }
```

A checksum verifies the downloaded bytes against the published file. The binaries are unsigned.

### Redistribution

Include the [SDK license](../LICENSE) and dependency notices with the DLL. See the [attribution guide](../ATTRIBUTION.md) for the user-facing credit and file list.

### Dependencies

The vendored [nlohmann/json 3.11.3 single header](https://github.com/nlohmann/json/releases/tag/v3.11.3) has SHA-256 `9bea4c8066ef4a1c206b2be5a36302f8926f7fdc6087af5d20b417d0cf103ea6`. The SDK packages its MIT notice and [third-party notices](../THIRD_PARTY_NOTICES.md).
