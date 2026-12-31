# iOS delivery plan

The game reference is 1.106. The iOS work includes visual enhancements now.
Keep all code, validation and release notes on `ios/duo`.

| Work | Progress | Exit evidence |
|---|---|---|
| Native engine | Running | App launches the real game with its data and existing saves |
| Touch and menus | Simulator, hold checks and campaign replays | Every interactive screen reachable, cancelable and legible without controller legends |
| Game audio | Mixing and queuing | Device listening, route recovery and interruption checks |
| Visual pass | In progress | Matched captures for menus, village, travel, weather, action, foliage, light and shadows |
| Performance | Matched views and an eight-minute simulator run | Warm and cold comparisons, memory stability and on-device sustained frame pacing |
| Save integrity | Original banks retained | Migration and failure suite, progress readback, relaunch and physical device backup |
| Release | Open | Full game, device, battery, accessibility and distribution review |

## Next iterations

1. The visual pass covers native text, terrain, lighting, shadows, higher
   refresh rates, weather-driven clothing, gravel, meadow relief, animated
   water, fishing, architecture, foliage, bark, animated smoke and fire,
   local lighting, combat particles, flying projectiles, character meshes,
   weapon finishes and detailed facial expressions. Continue with motion,
   vegetation and shadow stability. Measure the cost against
   the [current results](PERFORMANCE.md).
2. The simulator covers fresh, progressed and recovery journeys, flags and
   job transactions. Use the Metal campaigns to check optional activities
   after touch changes. The host also completes two puzzles and lands fish
   through converted touches. Extend UIKit testing to more field mechanics
   and more side activities. The compact phone and iPad now check control
   placement against the status and objective. The tablet also checks
   the route inspector. Keep the migration suite passing.
3. Repeat the checks at multiple aspect ratios. Protect the player's existing
   saves on reconnection. Verify the exact Release build on the Duo before
   making device-specific quality or frame-rate claims.

Track current findings in [KNOWN_ISSUES.md](KNOWN_ISSUES.md). Update
[HANDOFF.md](HANDOFF.md) and [VALIDATION.md](VALIDATION.md) at each milestone.
