# Can I use EVO-XSM in a SimHub plugin?

[SDK overview](../README.md) · [C# guide](csharp-integration.md) · [SimHub plugin SDK documentation](https://github.com/SHWotever/SimHub/wiki/Plugin-and-extensions-SDKs)

**EVO-XSM v0.1.1 is a developer SDK.** A developer could write a SimHub plugin to publish Assetto Corsa EVO opponent data. The release contains no ready-to-install SimHub plugin. Copying the native DLL alone into SimHub will not create dashboard properties.

The design below is a proposal. It has not been validated inside SimHub. EVO-XSM is an independent EWSimRacing LLC project.

## A small first integration

Start with SimHub's `User.PluginSdkDemo` project. Check the host process architecture and target framework. EVO-XSM requires Windows x64. The shipped C# example targets .NET 10. Check that the binding and JSON dependencies work with the plugin host before choosing an in-process design. An incompatible host could communicate with a separate x64 reader that you build.

1. Load the bundled synthetic log in manual mode. Publish the leader's name and timing source before testing live input.
2. For live use, give one worker ownership of the reader. Poll about every 50 ms. Publish a small snapshot for the plugin to read without blocking the dashboard.
3. Clear stale data when the game disconnects or the run changes. Stop the worker and dispose the reader when the plugin unloads.

## Example properties a plugin author could define

These names are illustrative. They are not built-in SimHub properties.

| Proposed property | SDK value | When to show it |
|---|---|---|
| `EvoXsm.Leader` | `driver_name` for `position == 1` | Confirmed grid, no identity conflict and a known order source |
| `EvoXsm.OrderSource` | `position_source` | Label provisional order separately from a verified result |
| `EvoXsm.PlayerIntervalSeconds` | Player's `checkpoint_interval_ms / 1000` | Only if the interval exists |
| `EvoXsm.Final` | `results_matched` | True when the SDK accepted the official classification |

With the synthetic log, expect Ana García, `log_checkpoint`, a one-second player interval and a false final flag. Try a missing interval and a disconnected reader before using the data for voice prompts. [Timing limitations](live-race-positions.md) · [Credit requirements](../ATTRIBUTION.md)
