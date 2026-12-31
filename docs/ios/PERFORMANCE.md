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
