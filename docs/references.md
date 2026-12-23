# EVO-XSM sources and acknowledgements

[SDK overview](../README.md) · [API](api.md) · [Validation](validation.md)

## Assetto Corsa EVO shared memory

Thank you to **Rwaggy505Games** for [Shared Memory Documentation](https://steamcommunity.com/sharedfiles/filedetails/?id=3707421508) on Steam. This guide was a reference during the earlier Race Cast telemetry research. It describes the physics, graphics and static memory pages, enumerations and embedded structures.

The named opponent associations, timing reconstruction and race classification checks described here are EVO-XSM functionality. The [data source comparison](native-vs-extended-telemetry.md) distinguishes information read from the game from values the SDK estimates.

## Related projects and tools

These projects offer other perspectives on EVO telemetry and integration. They are independent of EVO-XSM.

- [ACEVO Shared Memory](https://github.com/dSyncro/acevo-shared-memory) by dSyncro provides a Rust interface to EVO shared memory.
- [ACEVO SDK](https://github.com/glebulon/acevo-sdk) by glebulon provides Python tools for shared memory and logs.
- [Live Telemetry EVO](https://github.com/albertowd/live-telemetry-evo) by albertowd is another example of an EVO telemetry integration.
- [Plugin and extensions SDKs](https://github.com/SHWotever/SimHub/wiki/Plugin-and-extensions-SDKs) by Wotever documents the SimHub demo projects. See our [proposed integration](simhub-integration.md).

## How to verify EVO-XSM claims

The [replay report](validation.md) explains how EWSimRacing LLC checked five saved races, which recordings helped calibrate timing lines and what still needs live testing. The [synthetic race](../examples/instant-race.txt) lets you reproduce the two-car example without private logs. The [build guide](build.md) explains how to run the SDK tests.

For implementation details, see the [v0.1.1 source](https://github.com/EWSimRacing/EVO-XSM/tree/v0.1.1/src). See [third-party notices](../THIRD_PARTY_NOTICES.md) for the JSON dependency and [attribution](../ATTRIBUTION.md) for redistribution. Product names identify compatibility. No endorsement is implied.
