# Assetto Corsa EVO shared memory vs EVO-XSM

[SDK overview](../README.md) · [AI opponent telemetry](ai-opponent-telemetry.md) · [Sources](references.md)

If you need only focused-player physics, the game's native shared memory may already cover your use case. EVO-XSM helps when you want to answer a question such as **which AI driver set that lap time, and where did they finish?** It joins records from multiple sources and returns a JSON snapshot to your application.

## Which source supplies each value?

| Question | Source EVO-XSM uses | What to check |
|---|---|---|
| What is the player's RPM? | Physics page while focused on the player | `physics.rpm` can be absent |
| Where is a car right now? | Graphics page with IDs and world coordinates | Wait for `motion_matched` before attaching a name |
| Which track and layout are active? | Static page | Check `track` and `gate_track_supported` |
| Who started in P2? | Native game log roster and grid | `grid_confirmed` and `grid` |
| How fast is the AI car moving? | Displacement over time from successive packets | `motion.speed_source` and `motion.estimate_window_ms` |
| What was its last lap? | Logged lap and split events | `laps` can update late |
| What AI traits were configured? | Matching season definition | `season_matched` and optional `ai_profile` |
| Who won? | Matching race classification file | `results_matched` and `position_source` |

## Where does the SDK read from?

The live reader opens `Local\acevo_pmf_graphics`, `Local\acevo_pmf_physics` and `Local\acevo_pmf_static` read-only. It uses the Windows Saved Games folder for these local files.

- `ACE\Logs\log-*.txt` supplies native events.
- `ACE\last_season.seasondefinition.json` can enrich a matching roster.
- `ACE\Results\*_SP_Race.sessionresults` supplies the final classification when verified.

The app loads `EVO-XSM.dll` and calls its [C API](api.md). The SDK does not create an additional global shared-memory page. Each application owns its reader. No HUD loader, game injection or separate service is required.

## What remains unknown?

An AI car's speed estimate cannot tell you its throttle or brake inputs. A fuel plan cannot tell you how much fuel remains. A shared timing line gives an interval at a crossing. [Live order and gaps](live-race-positions.md) explains when that interval can be used.
