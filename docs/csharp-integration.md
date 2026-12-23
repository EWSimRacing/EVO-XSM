# Read Assetto Corsa EVO shared memory and AI timing with C#

[SDK overview](../README.md) · [C# binding](../bindings/csharp/EvoXsm.cs) · [Example project](../examples/csharp/Standings.csproj)

The supplied .NET 10 x64 console project uses `Ewsr.EvoXsm.Reader` and `System.Text.Json`. The Windows DLL runs inside your application. The process must support x64.

## Run the example

Install the .NET 10 SDK and open PowerShell in the [extracted release folder](getting-started.md).

```powershell
dotnet run --project .\examples\csharp -c Release -- .\examples\instant-race.txt
```

Expect `2 cars, 2 laps` followed by García and Player. The project links `bindings/csharp/EvoXsm.cs` and copies `bin/EVO-XSM.dll` to the application output. Mirror those settings in your own project. If you built from source, run the command from the packaged SDK folder under `dist/public`.

## Read an AI driver's best lap

This complete alternative to the sample's `Program.cs` accepts the same synthetic log argument.

```csharp
using System;
using System.IO;
using Ewsr.EvoXsm;

using var reader = new Reader(live: false);
reader.FeedLog(File.ReadAllBytes(args[0]));
using var doc = reader.Snapshot();
var race = doc.RootElement;
if (!race.GetProperty("grid_confirmed").GetBoolean() ||
    race.GetProperty("identity_conflict").GetBoolean()) return;

foreach (var car in race.GetProperty("cars").EnumerateArray())
{
    if (car.TryGetProperty("ai", out var ai) && ai.GetBoolean() &&
        car.TryGetProperty("best_lap_ms", out var best) &&
        best.ValueKind == System.Text.Json.JsonValueKind.Number)
        Console.WriteLine($"{car.GetProperty("driver_name")} {best.GetInt32()} ms");
}
```

Expect `Ana García 120000 ms`. The numeric value is in milliseconds.

## Move to live polling

Use `new Reader()` on a worker. Call `Poll()` about every 50 ms and consume `Snapshot()` only when ready. The bundled console demo performs a short one-time check without a filename. A continuous dashboard needs a loop.

Dispose each snapshot after copying the values your UI needs. A `JsonElement` depends on its owning document unless cloned. Stop polling before disposing the reader. For a plugin host with a different runtime, read the [SimHub integration notes](simhub-integration.md).
