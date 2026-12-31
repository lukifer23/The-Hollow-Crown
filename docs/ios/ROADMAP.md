# iOS delivery plan

The game reference is 1.106. The iOS work includes visual enhancements now.
Keep all code, validation and release notes on `ios/duo`.

| Work | Progress | Exit evidence |
|---|---|---|
| Native engine | Running | App launches the real game with its data and existing saves |
| Touch and menus | Core paths pass | Every interactive screen reachable, cancelable and legible without controller legends |
| Game audio | Mixing and queuing | Device listening, route recovery and interruption checks |
| Visual pass | In progress | Matched captures for menus, village, travel, weather, action, foliage, light and shadows |
| Performance | Initial counters recorded | Warm and cold comparisons, memory stability and on-device sustained frame pacing |
| Save integrity | Original banks retained | Migration and failure suite, progress readback, relaunch and physical device backup |
| Release | Open | Full game, device, battery, accessibility and distribution review |

## Next iterations

1. Use the remaining simulator time to improve typography, scene detail, lighting,
   animation and effects. Compare against the first playable build and measure
   the cost. Keep the original low-poly silhouettes, palette and readable HUD.
2. Test both fresh and progressed journeys. Extend input coverage beyond the
   main screens, cover destructive confirmations with disposable saves and
   investigate the outstanding host combat test.
3. Repeat the checks at multiple aspect ratios. Protect the player's existing
   saves on reconnection. Verify the exact Release build on the Duo before
   making device-specific quality or frame-rate claims.

Track current findings in [KNOWN_ISSUES.md](KNOWN_ISSUES.md). Update
[HANDOFF.md](HANDOFF.md) and [VALIDATION.md](VALIDATION.md) at each milestone.
