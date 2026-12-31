# iOS performance

No iOS measurements exist yet.

## Targets for physical hardware

Stable 60 FPS where achievable with fixed 60 Hz simulation independent of
refresh rate; no persistent shader/compile stalls, no systematic save freezes,
no sustained memory growth, no simulation while inactive, controlled thermal
and battery behavior. 120 Hz is optional only after reliable 60 FPS.

## Known upstream pressure points to benchmark

Windmere, the caravan, dense settlements/Hearthvale crowds, submitted triangle
counts, first-use geometry, long sight lines, interiors, dungeons, large combat,
weather-heavy scenes, mounted/dragon travel, scene transitions, saves during
play, and heavily progressed traveler state. See upstream `docs/PERFORMANCE.md`.

## Measurement plan

Cold start, resume, frame percentiles (p50/p95/p99/max), simulation/draw/GPU/
present time, draw calls, triangles, save stages, memory peak/sustained, thermal
state, battery under controlled runs. Use Instruments and release builds; never
report simulator figures as device results. Synchronous save latency is profiled
before considering an asynchronous writer.
