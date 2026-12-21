# EVO-XSM for Assetto Corsa EVO · Changelog

## [0.1.1](https://github.com/EWSimRacing/EVO-XSM/releases/tag/v0.1.1) — Attribution license

- Free and paid apps and services can use the SDK royalty-free with visible credit to EWSimRacing LLC. See the [license](LICENSE) and [credit examples](ATTRIBUTION.md).
- Added the attribution guide to the Windows SDK and updated the DLL's publisher and version information.
- Telemetry behavior and ABI 1 are unchanged. Version 0.1.0 retains its [original MIT license](https://github.com/EWSimRacing/EVO-XSM/blob/v0.1.0/LICENSE).

## [0.1.0](https://github.com/EWSimRacing/EVO-XSM/releases/tag/v0.1.0) — First public developer preview

- Added a Windows x64 DLL with C ABI 1, JSON snapshots and C++, C# and Python examples.
- Combined shared-memory positions, vehicle IDs, grid records and lap history for offline Instant Race.
- Added optional AI profiles, recorded setup details, location and tyre events, and matching final results.
- Added provisional timing-line detection for Brands Hatch GP and Monza GP, with logged and official standings distinguished in the API.
- Provided manual replay functions, synthetic test inputs and automated SDK tests.

See [validation and limitations](docs/validation.md) before using timing estimates. The DLL is unsigned. No game or UI modifications are included.
