// EVO-XSM by EWSimRacing LLC. See LICENSE and ATTRIBUTION.md in the SDK.
// SPDX-License-Identifier: LicenseRef-EVO-XSM-Attribution-1.0
using System;
using System.IO;
using System.Linq;
using Ewsr.EvoXsm;

using var reader = new Reader(live: args.Length == 0);
if (args.Length > 0)
    reader.FeedLog(File.ReadAllBytes(args[0]));
else if (!reader.Poll())
{
    System.Threading.Thread.Sleep(100);
    if (!reader.Poll()) Console.Error.WriteLine("Waiting for live telemetry.");
}

using var doc = reader.Snapshot();
var cars = doc.RootElement.GetProperty("cars");
Console.WriteLine($"{cars.GetArrayLength()} cars, {cars.EnumerateArray().Sum(c => c.GetProperty("laps").GetArrayLength())} laps");
foreach (var car in cars.EnumerateArray())
    if (car.TryGetProperty("position", out var pos) && car.TryGetProperty("last_name", out var name))
        Console.WriteLine($"{pos,2}  {name}");
