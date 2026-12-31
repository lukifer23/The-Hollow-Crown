# Measuring the iOS renderer

## Release simulator, initial comparison

Duo simulator, iOS 27.3, 2034 × 1398 drawable, 1729 × 1188 world,
60 Hz requested. The two runs used the same Scout UI route on this Mac.
The first 60 callbacks were excluded. Upload counts measure bytes passed
through the geometry and update paths. They omit the driver's internal work.

| Scene | Earlier mean upload per frame | With resident geometry | Resident draws per frame | CPU p95 before / after |
|---|---:|---:|---:|---:|
| Scout title | 1,351.6 KB | 264.0 KB | 79 | 2.11 / 1.23 ms |
| Hillside cottage | 558.2 KB | 314.9 KB | 1 | 1.49 / 1.35 ms |

Seven deterministic offscreen frames matched byte for byte across the change.
UI test screenshots can disrupt presentation. Short runs and simulated GPU
times do not establish phone performance. CPU covers simulation, drawing,
and scheduling presentation. GPU time comes from the last completed command
buffer for that stream slot. Submitted frames per second use the display-link
interval and successful scheduling. They cannot detect every compositor drop.

## Reproduce

```sh
SIMCTL_CHILD_DF_PROFILE=1 CONFIGURATION=Release tools/ios/run.sh
# From a second shell with SIM_UDID set
root=$(xcrun simctl get_app_container "$SIM_UDID" com.lukifer23.thehollowcrown data)
cp "$root/tmp/Dawnforge-frames.csv" build/duo.csv
python3 tools/ios/profile.py build/duo.csv
```

The opt-in CSV contains counters only. It flushes every 60 frames and on pause,
stops after 36,000 callbacks and is replaced on a new profiled launch.
Measure cold startup separately from warm play. Use the original device for
thermal, energy, audio latency, display rate and final frame-time acceptance.
Record dense crowds, Windmere, combat, snow, long sightlines, streaming,
camera rotation, saves, folded display changes and a sustained walk.

## Native resolution and real-time shadows

Release on the same Duo simulator, High quality. The Scout journey recorded
1,800 callbacks in 30.21 seconds, 665,472 new audio samples and peak sampled
resident memory of 355.4 MiB. The world and UI both ran at 2034 × 1398.
The first 60 callbacks are excluded below.

| Scene | Samples | CPU p95 | Callback p95 | Submissions/s | Upload/frame | Passes |
|---|---:|---:|---:|---:|---:|---:|
| Title | 141 | 1.49 ms | 16.67 ms | 58.75 | 269.9 KB | 3 |
| Hillside cottage | 240 | 1.29 ms | 16.67 ms | 58.77 | 314.8 KB | 2 |
| Bell board | 493 | 1.34 ms | 16.67 ms | 60.00 | 351.5 KB | 2 |

The title runs a 1024² shadow pass in addition to the world and composite
passes. Indoor views skip the sun pass. The composite and HUD share the
drawable, removing the extra presentation copy. These are short test routes
with screenshot pauses. Compare like-for-like pages before attributing changes
to the renderer. Sustained hardware performance remains unmeasured.

## Warm campaign renderer

In the 800 × 550 Metal validation sweep the same renderer passed 176
journeys and 129,330 screen samples. Peak Metal allocation was 79.6 MiB.
This measures GPU resources on the host at the stated dimensions. It
excludes the rest of the process. Use the [benchmark commands](BUILD.md)
for matched, full-resolution comparisons.
