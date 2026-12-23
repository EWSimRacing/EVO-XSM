# How to read AI opponent names, lap times and sectors in Assetto Corsa EVO

[SDK overview](../README.md) · [Telemetry fields](telemetry-fields.md) · [Timing and standings](live-race-positions.md)

EVO-XSM joins the logged Instant Race grid to native vehicle IDs. Each entry in `cars` can include a driver name, starting position, lap history, motion and a final result. The data arrives in stages.

## Find an AI driver and inspect a lap

Run this in the [extracted SDK folder](getting-started.md). The synthetic log works without a game installation.

```powershell
$race = .\bin\xsm_example.exe .\examples\instant-race.txt | ConvertFrom-Json
if ($race.grid_confirmed -and !$race.identity_conflict) {
    foreach ($car in $race.cars | Where-Object { $_.ai -eq $true }) {
        foreach ($lap in $car.laps) {
            [pscustomobject]@{
                Driver = $car.driver_name
                Lap = $lap.lap
                Seconds = $lap.time_ms / 1000
                SectorsMs = $lap.sectors_ms -join ' / '
                FirstSectorSource = $lap.sector_1_source
            }
        }
    }
}
```

Ana García's lap takes 120 seconds, with three 40,000 ms sectors. On real laps, `sectors_ms` can be null. When `sector_1_source` is `lap_minus_s2_s3`, EVO-XSM calculated the first sector from the full lap and the other splits.

## Keep names attached to the right car

1. Wait for `grid_confirmed`. On `identity_conflict`, suppress named calls. Do not guess from car colour, position, number or proximity.
2. Key the roster by `run` and `vehicle_id`. Keep the ID as a string. A position is a rank, so using it as an identity swaps driver histories after a pass.
3. Require `motion_matched` before attributing coordinates, distances or speed to a named car. A manual log replay can still provide a named timing sheet without motion.
4. Process each logged lap once per driver and lap number. Clear cached identities and lap numbers on a new run, restart or reader reset. On a mid-race connection, load prior laps silently before triggering live alerts.

## Which AI values are available?

A matching season can supply `ai_profile` values such as aggression, consistency and strength. These describe configured traits. A high aggression rating alone cannot establish that a driver attempted a pass.

For a race engineer, a defensible call is “García's last logged lap was two minutes.” A claim that García is braking early would require AI pedal data the SDK does not provide. See [recorded race coverage](validation.md) for what was observed.
