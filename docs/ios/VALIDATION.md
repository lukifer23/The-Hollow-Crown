# Validation record

Only record commands actually run. Keep large logs out of this file; they stay
under ignored `build/` directories.

## 2026-12-30 — macOS host bootstrap

Environment: arm64 macOS 27.4, Apple Clang 21.0.0, GNU make 4.4.1 (Homebrew),
Python 3.13.18 + Pillow 12.1.0, GitHub CLI authenticated. Xcode absent.

### Engine build

Command:

```sh
PATH="/opt/homebrew/opt/make/libexec/gnubin:$PATH" ./build.sh headless
```

Result: **passed** after the portability edits in this branch. All canonical
simulation/save/replay C sources and the existing headless test runner compiled;
`build/adventure` linked and ran.

Portability edits required on macOS:

* GNU linker `--wrap=interact,--wrap=askForStory` is unavailable on Darwin.
  `tests/observe.c` now registers a weak `crownPicked` hook on Apple; `interact`
  and `askForStory` call it when present. Linux keeps the existing wrap.
* Four tests used a static helper `wait()` that collides with POSIX `wait()`
  from Darwin headers; renamed to `waitTicks` (`tests/visits.c`,
  `tests/hophill.c`, `tests/postroads.c`, `tests/parlor.c`).
* `tools/survey.sh` used GNU-only `mv -T`; replaced with portable `mv -f`.
* macOS `/usr/bin/make` 3.81 cannot parse grouped `&:` rules; build uses
  Homebrew GNU make 4.4.1.

### Smoke run

```sh
d=$(mktemp -d); build/adventure "$d" groups >/tmp/groups.out; build/adventure "$d" check0; rm -rf "$d"
```

Result: `groups` passed (exit 0, printed the journey roster). On the same
macOS build, `check0` and `check1` both passed (exit 0), each printing
`PASS check N of 157` and zero flag/coin/XP delta as expected for those rules.

## Not yet run

* Full `build/adventure` check/journey roster on macOS.
* Save failure/migration/sanitizer suites.
* Any iOS build, simulator launch, device build, rendering screenshot, audio,
  touch, lifecycle or performance measurement.

## 2026-12-31 — Xcode installed, Metal renderer, Xcode project

Environment added: Xcode 27.3 (27C47), iOS 27.3 SDK, Simulator runtime 27.3.
License accepted and developer directory selected. Apple M3 Pro.

### Real rendering on macOS (Metal GL-subset backend)

Host runner `build/df_render_host` links the canonical game/render objects and
`ios/Rendering/DFMetalGL.mm`, then draws through Metal with generated assets.

Commands:

```sh
./tools/ios/gen-assets.sh
# host compile/link commands are recorded in build/ios-render-host.log
build/df_render_host title build/ios-captures "$PWD/ios/Generated/DawnforgeData" 8
build/df_render_host world build/ios-captures "$PWD/ios/Generated/DawnforgeData" 10
```

Result: **passed**. Real title screen and Hearthvale village rendered with
original art, fonts, HUD, traveler, buildings and terrain. Images and PNG
conversions are under ignored `build/ios-captures/`. These are macOS host
frames, not simulator/device performance or parity acceptance.
Findings fixed while proving it: Metal vertex uniform buffer collided with the
vertex stream (moved uniforms to buffer 1), missing depth-stencil state caused
far terrain to overwrite scene, and Apple bundles needed runtime map pointer
initialization plus manifest-name-to-symbol aliases.

### Xcode builds

```sh
xcodegen generate --spec ios/project.yml --project ios
./tools/ios/build.sh simulator   # BUILD SUCCEEDED
./tools/ios/build.sh device      # BUILD SUCCEEDED (unsigned generic iOS compile)
```

Outputs: `build/DerivedData/Build/Products/Debug-iphonesimulator/TheHollowCrown.app`
and `Debug-iphoneos/TheHollowCrown.app`. No signing identity is installed;
the device artifact is a compile check, not an installable signed build.

### Not passed yet

* Simulator launch: runtime boot reported `Data Migration Failed`; install
  rejected the (valid) bundle as `Missing bundle ID`. No app launch yet.
* Physical device: no USB device seen by macOS/Xcode; no install, launch,
  input, audio, save or performance test.

## 2026-12-31 — Physical iPhone Duo launch

Device: Luke's iPhone (iPhone19,4), iOS 27.3.1, Apple A20 Pro GPU. Signed
development build `com.lukifer23.thehollowcrown.dev`, Personal Team, installed
with `devicectl`.

Fixes required before launch:
* Added `UISceneDelegate` (`DFSceneDelegate`) and `UIApplicationSceneManifest`;
  iOS 27 traps the legacy app-delegate window lifecycle (crash log showed
  `UIApplicationEvaluateRuntimeIssueForNoSceneLifecycleAdoption`).
* Assigned the renderer's actual `MTLDevice` to `CAMetalLayer.device`.
* Retained/released command buffers and render encoders across run-loop
  autorelease pools (first launch crashed in `startEncoder` on a dangling
  encoder pointer).
* Renamed the bundled generated resource folder from `Resources` to
  `DawnforgeData`; `codesign` rejected the nested `Resources` directory.

Result: **signed build installed, launched and stayed running.** Device log:
`Metal (Apple A20 Pro GPU) | Metal`, Hearthvale geometry/horizon warmed up, and
`docs/ios/gallery/device-iphone-duo-title.jpg` is the actual phone display
showing the original title screen (initial 4:3 letterbox). No input, audio,
save or performance validation on device yet.

## 2026-12-31 UTC · interactive port

The original physical title screenshot above predates the interactive work.
A later signed touch build ran on the phone before disconnection. The results
below use the Mac and a dedicated iPhone Duo simulator. They supersede the
earlier pending simulator checks.

* `tools/ios/check.sh` passed. The original homestead route produced Scout
  with three weapons and three completed stories. Save readback, tap
  navigation, map movement and zoom, gear, settings, scroll boundaries,
  input reset, controller handoff and Metal readback ran against real data.
  The audio sweep mixed 13,776.91 seconds of the original score.
* `tools/ios/ui-test.sh` passed both Release UI tests on the iOS 27.3 simulator.
  The new traveler flow names Duo, enters Brindlewick, opens the map, moves a
  waypoint, changes zoom and saves to a new slot. The second flow continues
  Scout, equips the Ash bow, scrolls settings, opens the quest list and switches
  between notices and work. AudioQueue counters advanced with output gain
  muted on the simulator. Listening on hardware is still required.
* The initial UI run found missing accessibility elements and a stationary
  settings viewport. The passing run includes fixes for both. It used
  full-screen XCTest attachments to avoid a landscape crop.
* Seven images from the offscreen checks compared byte for byte before and
  after changing persistent vertex storage. See [the frame report](PERFORMANCE.md)
  for counters.
* The native journey sweep with `-ffp-contract=off` still has one failing
  combat route, `snaffles`. The same failure occurs in a clean copy at
  `04842ece`. See [open issues](KNOWN_ISSUES.md).
* The unsigned Release build for the generic iOS device SDK passed.
  `python3 tests/action.py` and `python3 tests/docs.py` passed.

## 2026-12-31 UTC · native resolution and lighting

* The full host suite passed all 334 routes and checks including migration.
  In `snaffles` the arm64 pilot could reach sword range across a boulder
  and swing at an occluded enemy. The Apple test pilot now uses the same
  line check as the weapon before stopping. The game rules and assertions
  are unchanged.
* `MTL_DEBUG_LAYER=1 tools/ios/check.sh` passed with Metal API validation
  enabled. All 448 terrain pages, 16 neighbor masks, two levels of detail,
  paired edges and 192 test lenses passed. Peak near geometry was 7,945
  triangles per page. Hearthvale generated 134,502 landscape triangles.
  The worst measured static geometry allocation was 16,592 KiB.
* Both Release simulator touch journeys passed after the typography,
  geometry, lighting and presentation changes. See the [gallery](gallery/README.md)
  and [measurements](PERFORMANCE.md). Generic unsigned iOS Release also built.
* The existing 1× symbol sheet remained byte-identical. The Apple bundle
  uses the separate 4× sheet with the original logical positions.

## 2026-12-31 UTC · motion and lifecycle

* The Metal host rendered one second each at 30, 60, 80, 90 and 120 callbacks
  per second. All five advanced exactly 60 gameplay ticks. At 120 Hz there
  were 60 in-between poses. This tests timing with controlled intervals.
  The simulator reports 60 Hz and cannot demonstrate 120 Hz delivery.
* Verified angle wrapping, camera cuts, teleport rejection, immutable game
  state during interpolation, the six-step stall limit, suspension, thermal
  and Low Power Mode caps and camera displacement after a large touch delta.
* All three Release UI tests passed together in 122 seconds. Rio traveled toward the bell, jumped, rotated the
  camera, opened Gear, switched to Settings and returned. It saved, terminated
  and reopened Rio, checked protection against a short press, deliberately
  erased the disposable slot and restored it. Scout remained in slot 3.
  The initial simulated Home press left the scene active. Activating a second
  app produced a verified background state before resuming.

## 2026-12-31 UTC · full Metal replay and touch dispatch

* `MTL_DEBUG_LAYER=1 REVIEW_WIDTH=800 REVIEW_HEIGHT=550 ./tools/ios/replay.sh --all`
  verified 176 command journeys, 7,062,930 fixed ticks and 16,410 named
  checkpoints. Each route had its own writable card. Keeping Metal alive
  across all 176 journeys produced a peak of 81,536 KiB allocated by Metal.
  Earlier sweeps launching a new validation process per route twice failed
  with a command buffer memory error at startup on different routes. Each
  route passed on its own. The shared session completed.
* `tools/ios/audit.py` in strict mode passed on 129,330 screen samples across
  130 game pages. The trace contains 1,439,182 rendered strings and 774,382
  targets. No checked controller legend, obscured target center, sustained
  input gap, action overlap or out-of-bounds text or hit area was reported.
  The runner checked 419,596 action dispatches, including 6,315 two-tick
  holds with releases. It also opened, scrolled and chose from clustered map
  lists of 24 and 16 places.
* Review diagnostics still include 1,478 command differences and 45 samples
  without a visible target. For example, a tap on Resume is equivalent to
  the pause shortcut and several timed interludes advance without input.
  These are separate from the strict checks. Scripted journey completion
  measures command parity. Real UIKit coverage is narrower.
* Release simulator tests passed all three journeys in 146.6 seconds. The map
  test placed the Blue shell flag, canceled removal and removed it. Scout
  accepted and returned A pot of blue. The travel test recovered Rio and
  retained Scout. The session activation warnings seen before moving audio
  session work off the main thread were absent. The host terrain, mixer
  and menu checks passed. The generic unsigned device Release build passed.

## 2026-12-31 UTC · terrain, water and direct input

* The 25-resource bundle includes a generated terrain swatch. Release
  simulator and unsigned iPhone SDK builds succeeded. The Duo simulator
  passed all three UI journeys again in 148.0 seconds.
* The renderer passed 176 pilot journeys with Metal validation enabled.
  It verified 16,410 checkpoints over 7,062,930 fixed ticks. There were
  129,453 sampled screens across 130 pages, 1,440,764 text runs, 778,381
  targets and 422,113 action probes including 8,079 holds and releases.
  The stricter standalone button-letter check caught missing touch support
  for quilt questions and Paper Lock before the fixes. The rerun passed
  the strict legend, overlap, bounds, covered target and hold checks.
* In additional branches from the live pilot, the host delivered the
  letter with ten taps on basins and completed the Eighth Window with
  nine ring and light taps. It hooked, released, dragged the band,
  landed a fish and exited at four waters. Each branch runs real ticks
  on a copy and leaves the original pilot and its save intact.
* Remaining advisory samples include 1,479 differences in command
  availability and 45 timed screens without a target. Ten fishing result
  samples retained the pilot's held reel while the game waited for a
  fresh tap. The host checked return after release. These scripted
  controls do not cover every physical touch gesture.
* Six inset and aspect combinations passed projection checks. The
  [gallery](gallery/README.md) and [timings](PERFORMANCE.md) include the
  new materials and four quality presets.

## 2026-12-31 UTC · buildings, trees and compact phone

* The Duo passed the eight-minute simulator test at `d5d72543` and
  continued through flag placement, removal and save. See the
  [recorded measurements](PERFORMANCE.md#sustained-simulator-session).
* The first pass at the new tree meshes tripped the static geometry
  limit. Trimming the small branches left room for rounded crowns.
  The revised Hearthvale mesh uses 541,575 of 600,000 corners before
  welding. Worst cached geometry is 18,279 KiB of 20 MiB. The 448
  terrain pages still peak at 7,945 triangles.
* Metal validation, the original audio bank and the new material
  assertions passed. The nine house meshes contain 10,392 snow-bearing
  roof triangles. The generated resource manifest now has 26 entries.
  The latest [gallery](gallery/README.md) includes the revised captures.
* A dedicated iPhone 13 mini simulator on iOS 27.3 passed all three
  UIKit journeys in the first building pass. Visual inspection found
  the Map button over the goal distance despite successful input.

## 2026-12-31 UTC · control spacing and scene restart

* The revised 13 mini run passed all three UIKit tests in 153.824
  seconds. The tests now check every reported control frame against
  the status and goal readouts in Brindlewick, in the cottage and with
  Gear open. See the [compact captures](gallery/README.md#compact-phone).
* Host checks exercised 62,586 button arrangements from 320 to 920
  points of safe height, with and without margins, equipped weapons,
  the home actions and the expanded Gear row. The checks cover
  containment, button separation, 44-point minimum play controls
  and both status readouts. They exclude the smaller panel rows.
* An in-process host test caught the save directory still locked after
  shutdown. After fixing cleanup it reacquired the directory after
  shutdown and a failed load, then repeated renderer startup, Scout
  reload and teardown twice. Metal API validation and all 334
  gameplay, migration and failure checks passed.

## 2026-12-31 UTC · route inspection and tablet

* The first iPad mini (A17 Pro) run caught a portrait-coordinate swipe
  in a landscape scene. The simulator runner now sets the physical
  orientation before launch. The three Release tests then passed in
  167.290 seconds, including the two Settings swipes, work and notices.
* The route test enters Trace route from Waypoints, drags the progress
  indicator to an intermediate percentage, steps through the route and
  verifies zero and 100 percent. The host also taps a point halfway
  along the underlying path, checks the discrete stops, backs out and
  checks player, zoom and cursor positions. All 334 host routes and
  checks still pass, including the existing flags test.
* See the [tablet gallery](gallery/README.md#tablet). The iPad test
  covers full-screen landscape only.

## 2026-12-31 UTC · local lighting and particles

* The Mac Metal renderer with API validation completed all 176 journeys
  with 7,062,930 fixed steps and 16,410 verified markers. The audit checked
  129,453 screens across 130 pages, 1,441,006 strings and 778,744 targets.
  The 422,355 dispatch probes include 8,079 holds. Strict checks passed.
  The shortcut differences, timed gaps and fresh fishing presses remain
  advisory categories. Peak reported allocation at 800 × 550 was 92.1 MiB.
* The host exercised cottage lamps at every preset. The same view retained
  one visible halo and selected 0, 2, 4 and 4 lights. The transaction,
  mesh, restart, clock and 141-track audio checks passed. The release
  iPhone SDK build compiled without device signing.
* The Duo simulator ran the three Release UI journeys with zero failures
  in 170.934 seconds, including route inspection, day-one movement,
  Scout's loadout, notices, app switching and restore. Captures of the
  working forge, window light and a parry are in the [gallery](gallery/README.md).

## 2026-12-31 UTC · characters, projectiles and field gear

* The original 512 × 512 portrait output matched its previous SHA-256.
  The new Apple sheet is 9,437,184 bytes before Metal builds its mip chain.
  Matched views of the same close conversation showed distinct iris strokes
  and freckles. See the [images](gallery/README.md#character-detail).
* Ultra at 800 × 550 passed all 176 routes with Metal validation enabled.
  The 7,062,930 ticks, 16,410 markers, 129,453 sampled screens and 422,355
  probes matched the previous run. Peak reported allocation was 109.5 MiB.
  A separate host test fires an arrow and staff shot using the combat code,
  advances the game and checks launch and four phases of the next tick,
  including byte comparison of the live simulation. The host and unsigned
  Release device build passed.
* The fourth Duo test ran on its own in 47.913 seconds. Scout walked back
  to the cottage door, tapped Back to Brindlewick, cycled through all three
  earned weapons and used Guard, Attack, Shoot, Cast and Dodge. The test
  read the equipment names through the live vitals. The captures exposed
  the wide site prompt crowding Shoot and the movement pad, and hints
  still mentioning directional buttons. Both need a touch layout pass.

## 2026-12-31 UTC · shoulder view, activities and purchasing

* The host walks Scout to the cottage exit at the Duo's safe-area settings.
  At the wall the camera arm was 1.648 meters. The raised view moved
  the projected head below the message area. The test checks clearance,
  then walks away and checks the return to the original eye position.
  PNG captures at 2034 × 1398 use the real offscreen drawable.
* Tested all 62,586 travel layouts with the site action clearance checks.
  The site action is at least 44 points high. The game and UIKit share
  the same position, including when Gear is expanded.
* Added required offscreen branches to the campaign replay. These solved
  the three night roads in two, three and four taps plus confirmation and
  tried both lamp replies before sending one. They sewed three frames,
  threaded four eyes, served bread and stew, ferried passengers in rain
  and in dry weather, and turned the two Sundrift clocks. They opened
  all three water latches in 13 moves and previewed both gardens before
  sending water. In Room to grow they declined a purchase, confirmed at
  the quoted price, scrolled and changed the roof and wall colors back.
* All 334 host journeys and checks passed again, including migration.
  The full audio pass mixed 13,776.91 seconds of the game's own bank.
* The full Metal pass at 800 × 550 with API validation on completed
  176 routes, 7,062,930 ticks and 16,410 markers. The first pass caught
  overlapping supper boat arrows at the top berth. After adjusting the
  hit areas, the repeat passed the stricter legend and geometry checks
  on 129,815 screens, 130 pages, 1,417,590 strings and 809,666 targets
  with 424,218 action probes, of which 8,079 exercised holds. Peak
  reported allocation was 103.4 MiB. Advisory counts were 1,479 pilot
  shortcut differences, 45 frames without a target and ten fresh touches
  required after reeling. These counts are separate from the direct play
  checks. The sweep does not establish full UIKit coverage.
* The Release Duo simulator passed all four UIKit journeys in 220.177
  seconds. The field test took 49.210 seconds and checked alignment and
  size of both site actions against UIKit's reported button rectangles.
  See the [doorway captures](gallery/README.md#doorway-framing).

## 2026-12-31 UTC · shadow filtering and hardware paths

* Before the shadow change the iPhone 13 mini simulator passed four
  journeys in 214.935 seconds. The new renderer passed the unsigned
  iOS Release build and the Metal host tests on both submission paths.
* The host selected High, Ultra, both lower profiles and High again
  during the same active outdoor journey. The tests verify the cascade
  count, map resolution, caster submission and a return to rendering
  after the low power limit. Indoor views skip the shadow pass.
* Layered and separate High captures agreed on 17,061,191 of 17,061,192
  pixels across six views. One pixel near the forge canopy differed by
  up to six channel levels. The strict equality test correctly rejected
  this difference. The two lower presets matched their corresponding
  pre-change views exactly. See [performance](PERFORMANCE.md#two-shadow-ranges)
  for timing and allocation results.
* With both shadow ranges active the iPad mini simulator passed all four
  Release UI journeys in 224.041 seconds, including the three weapon types
  outside the cottage, the notice board and a cold save recovery.

* Ultra replay with Metal validation passed 176 routes and 16,410
  markers at 800 × 550 with 7,062,930 simulation ticks and a peak
  112,240 KiB Metal allocation. The strict audit covered 129,815
  sampled screens and 424,218 dispatch probes.

## 2026-12-31 UTC · moving ground cover

* Metal host checks covered planted positions across all 448 field
  pages and the five non-flooded upland areas. All 299,811 grasses,
  41,322 ferns and 23,741 daisies matched terrain height and avoided
  the routes and water tested. The host verified indexed triangles,
  stationary roots and identical placement after cache eviction.
* The village switched from High to Ultra, through both reduced tiers
  and back to High. It drew 64, 107, 0, 0 and 64 plants in those frames.
  The host measured six views per tier with 120 samples each, described
  in [performance](PERFORMANCE.md#ground-cover).
* With instanced shadow casters at Ultra the layered and separate paths
  agreed on 17,061,190 of 17,061,192 pixels in six drawable-sized images.
  The two remaining pixels differed by a single channel level.
* The Duo simulator passed the four Release touch tests in 218.756 seconds.
  The unsigned device build also passed. The High replay passed all 176
  routes and the strict audit. Of 129,815 samples, 47,362 drew extra plants,
  with at most 171 per sample and three plant draws. The peak reported
  allocation was 105,808 KiB on the Mac at 800 × 550.

## 2026-12-31 UTC · weather and camera motion

* Metal validation passed on the host with the weather textures changing
  quality tiers. Scout walked out of the cottage at 1.648 m camera distance
  and regained the full 4.450 m view in the garden. The original clearance
  test caught excessive pull-in after leaving the porch. The final version
  tapers the probe near the end of the camera arm.
* The Ultra replay with weather ran 176 routes and 16,410 markers, with
  118,432 KiB reported at peak on the Mac at 800 × 550. Of 129,815 samples,
  1,032 submitted new rain or snow instances. The maximum was 665 of 768.
* The [motion suite](BUILD.md#comparing-motion-at-60-and-120-hz) passed
  on High at 864 × 594 with Metal validation. Every common tick matched
  in pose, position, eye and original BGRA pixels. There were no adjacent
  repeated frames at either rate.

| Journey | Shared ticks | 120 Hz frames | Largest camera step at 60 / 120 Hz |
|---|---:|---:|---:|
| West road | 180 | 360 | 0.2589 / 0.1295 m |
| Rain and windsock | 132 | 264 | 0.2398 / 0.1204 m |
| Forest parry | 120 | 240 | 0.1260 / 0.0630 m |

The former camera step at the windsock was 1.5038 m with a repeated
frame at 120 Hz. Sampling hand and body smoothing twice per tick also
changed the traveler's pose on the road. The comparison now uses a
30-tick lead-in. A direct cold jump from the previous marker can still
load terrain a frame earlier at 120 Hz. The cold road run after the pose
fix matched 178 of 180 shared frames. Keep cold streaming tests separate
from steady animation comparisons.

The subsequent High sweep with the weather height cache passed 176
journeys, 7,062,930 ticks and 16,410 markers. The strict audit accepted
1,417,590 strings and 809,666 targets across 130 pages, with 424,218
action probes including 8,079 holds. Peak reported allocation on the
800 × 550 host was 112,064 KiB. This sweep preceded the final doorway
taper, which was verified separately by the cottage and motion tests.

## 2026-12-31 UTC · panels and map lists

The host draws live screens with the Duo cutout on either side, a compact
phone, tablet, a 667 × 375 layout and the 640 × 480 reference surface.
It checks named 44-point targets, safe bounds, center hits and overlap
on Pause, settings, quests, notices, jobs, village and regional maps,
People, Places, empty filters, Waypoints, the route inspector, flag screens
and the home route. Overlapping pin centers must resolve to the same picker
layer. A separate campaign branch scrolls the crowded picker and selects a
real location. Scrolling through people and jumping across two place filters
must leave the destination intact. Chart widths, zoom scales, traces and
waypoint hit frames are compared with the same geometry used to render.

The wide 928 × 480 High run on the first panel pass replayed all 176 routes.
It inspected 129,815 screens and 810,381 targets with 423,884 action probes
and 8,079 hold tests. It caught no strict audit failures after correcting a
controller instruction inside a job and its destination text.

With People and Places added, the 800 × 550 High replay reached all
16,410 markers in 7,062,930 ticks. The strict audit passed on 1,384,795
strings, 810,267 targets and 423,848 action probes. The input comparison
still lists 1,483 shortcut differences, 45 automatic transitions and ten
reel releases for manual review. High peak tracked Metal memory was
112,064 KiB. The host passed again with Metal validation after moving the
sheet-turn buttons in from the upper screen edge.

Release on the iPhone 13 mini simulator passed all four UIKit journeys in
242.826 seconds. These included scrolling People, changing Places filters,
changing region sheets, canceling and confirming a job return, saving and
keeping or removing a flag. A visual review spotted a story signature
being expanded as a command. The host now checks Burdock's signed notice
against the actual story text. See the [compact captures](gallery/README.md#compact-touch-panels).

## 2026-12-31 UTC · native map and texture compression

* The Release Duo simulator completed four journeys in 252.779 seconds,
  including the new close zoom and a [signed notice](gallery/README.md#survey-and-route-detail).
  Those captures use the ASTC chart and the previous face texture.
* Metal validation and an unsigned Release build against the phone SDK
  passed with both ASTC sheets enabled. The host points at actual field
  locations, zooms to 128 m, reads back the 2034 × 1398 Metal target and
  scans 17 lines across the joins at world x = 256 and z = −232.
  Moving the map cursor must preserve both the player and the pin.
* Two independent map generations produced identical block bytes. See
  [texture memory and the matched comparison](PERFORMANCE.md#map-art-and-facial-ink)
  for the expression checks and the allocation change.
* High at 928 × 480 passed all 176 routes, 16,410 markers and the strict
  audit on 129,815 screens. It checked 1,382,496 strings, 810,104 targets
  and 423,848 action probes. All required touch branches passed. The
  tablet simulator also completed the new journey and chart test.

## 2026-12-31 UTC · travelers and the book

* With compressed charts and expressions, the iPad mini completed all
  four Release journeys in 252.183 s. After the new mirror and title
  controls, the compact iPhone completed all four in 262.626 s. The
  short hold left Rio intact, the long hold set Rio aside and recovery
  brought Rio back. The test expects two buttons for the erase question
  and three for recovery. Both forms check every button's actual frame.
* The 800 × 550 High sweep before the book changes passed all 176 routes,
  129,815 screens and 426,985 action checks including 8079 holds.
* The compact simulator completed the expanded Scout journey in 77.771 s.
  This includes equipping the Ash bow, opening and hiding a hint, tapping
  Magic, swiping through outfits, renaming Cinder to Fen, viewing notes
  and Quilt, settings, board acceptance, canceling and returning a job.
* The offscreen Metal test visited every book tab, a locked outfit,
  Pretty things, both pets, lodgers, a nickname edit and cancel, and
  the quilt. It checks safe areas, minimum tap sizes, unique hits and
  disjoint buttons on six layouts. Preview checks cover dragging through
  a turn, a large flick, 32 moving half-steps, the 13-tick zoom curve,
  the normal idle refresh limit and an unchanged save.
* The wide 928 × 480 High sweep with the book passed all 176 routes and
  the strict checks across 129,815 screens. It covered 1,386,741 strings,
  817,882 targets and 415,843 action probes. The advisory report still
  includes shortcuts and passive scenes.

## 2026-12-31 UTC · terrain at 60 and 120 Hz

Before the fix, starting a clip on the road without any lead-in gave two
different frames at the same ticks. The first two display samples loaded
two different pages. The next correction kept the far bands at the same
starting point for both display samples. Without that change the colors
matched but the horizon submitted 41 more triangles at 60 Hz.

The Metal validation run at 864 × 594 on High produced 1626 frames across
the cold road (110 ticks), warmed road (180), rain (132) and parry (120).
All 542 shared ticks agreed on raw BGRA, view, plants, terrain uploads,
total triangles and shadow triangles. No adjacent RGB frame repeated in
either cadence. No tick uploaded two terrain patches. This is an offline
correctness test, independent of the time it takes the phone to draw them.

## 2026-12-31 UTC · fabric and texture stability

* The previous fitting room and book update passed all four Duo UIKit
  journeys in 296.891 seconds. The compact phone had already covered the
  book in a separate run. Both runs used the simulator.
* The host renders all 20 wardrobe entries at all four presets. The
  largest moving batches in the latest pass had 3,189 triangles on High
  and 6,525 on Ultra. Inspecting outfits did not change the saved player
  except for 81 ticks of reading time, including the fractional remainder.
* The Ultra Metal replay at 812 × 558 with the new fabric completed
  7,062,930 ticks on 176 routes with 16,410 verified markers. It audited
  129,815 views on 130 pages, 1,390,970 strings and 818,908 targets.
  The strict checks passed with 415,843 action probes including 8,079
  press and release cases. Tracked peak Metal allocation was 118,272 KiB.
  This run preceded the change to texture filtering.
* At tick 762 on the west road, repeated frames occasionally changed
  seven channel values by one at the gate. Using the same texture data
  with explicit in-pixel gradients fixed the repeat case. After extending
  the change to the adjoining trees and buildings, six runs in two groups
  of three concurrent hosts at 864 × 594 compared 11,820 frames without a
  single changed BGRA byte. See the [repeat test](BUILD.md).
* The final filtered shader passed the 60 and 120 Hz motion comparison
  on all 542 shared ticks. All 1,626 frames advanced without adjacent
  RGB repeats. The Release build launched on the Duo simulator with Scout
  selected. The generic unsigned device Release build also compiled.

## 2026-12-31 UTC · move guide, supplies and markets

* The host tried 18 lessons with the normal and slow clocks. It sought
  each contact, paused, stepped the VoiceOver control, resumed and replayed
  the lesson. Two draws two game steps apart matched every byte at 640 × 480
  while paused. This caught an independent blink clock in the staff lesson.
  The 60 and 120 Hz comparison passed all 542 common ticks and all 1,626
  frames advanced visually. There were no adjacent RGB repeats.
* Scout's 71 coins became 66 after buying Honeycomb and 68 after selling
  it back. Picking a row left the balance alone. The test also checked a
  refused purchase, a quick item change, the anvil, both ingredients of
  the Bell maul and a kitchen recipe. The [gallery](gallery/README.md)
  shows the guide and the forge. The full host mixer test passed.
* High at 928 × 480 with Metal validation completed 176 routes, 7,062,930
  ticks and 16,410 verified markers. The strict audit covered 129,824
  screens, 817,703 touch regions and 415,536 action probes, including
  8,079 holds. No tracked legend, clipping, overlap, cover or hold errors.
  There were 1,482 input advisories, 45 timed screens without targets and
  ten fishing releases. The separate migration and adventure suite passed
  all 334 checks. The unsigned Release device build compiled.
* The Duo simulator passed all five Release journeys in 338.096 s. The
  guide test turned the paused bow lesson, sought along the timeline,
  changed speed, returned to the bag and scrolled to stored Sky glass.

## 2026-12-31 UTC · accessories and fitting room

* The Compact Release simulator passed the expanded book and notices
  journey in 93.834 seconds. A real swipe reaches Pretty things and a
  tap previews Daisy crown. Full view, Turn, Where to buy and Back
  returned to the correct row in Outfits.
* The offscreen Metal host checked all 25 accessories on six layouts,
  including the five wearer and camera combinations at both distances.
  A full browse changed only the two elapsed-time counters. At Vico's
  counter the test changed rows during a quote, canceled a second quote,
  scrolled away from a third, bought the Red bow for 20 coins and took
  it off and put it back on. Save readback retained the bow and 48 coins.
  The disposable test does not change the 71-coin Scout installation.
* The highest triangle count among the 25 Duo views was 3,371 for the
  Straw hat on High. The host checked both light layers in all 20 outfit
  previews and that the lower settings skip the shadows. The generic
  device Release compiled. See the [comparison](PERFORMANCE.md).

## 2026-12-31 UTC · accounts and storage

* Scout checked the inn estimate without changing the pin or purse, then
  scrolled to the final distant shop. The cupboard test refused a missing
  item, stored two Sun teas and took the stack back. Account, estimate
  and pantry controls passed the six safe-area checks.
* On `dinah`, taps selected the remaining jobs with the same route and
  187 coins. Find this job set the garden pin. On `odyssey` the test
  chose two Honey cordials, reviewed the bill and went back without a
  deduction. It then bought them on two separate branches. Each put
  two on the shelf. One deducted 16 from the purse and the other 16
  from wagon earnings. Neither changed the pack. These checks are now
  required by the full replay. See the [gallery](gallery/README.md).
* The iPad mini Release simulator passed all five journeys in 359.870
  seconds, including the quote on the inn, companion previews and
  relaunch. Ultra at 892 × 614 under Metal validation passed all 176
  routes and 16,410 markers. The strict audit covered 129,855 screens,
  819,318 targets and 415,655 action probes, including 8,079 holds, with
  no tracked failures. Remaining advisories cover 1,482 input shortcuts,
  45 timed screens and ten fishing releases.

## 2026-12-31 · Stereo and foreground recovery

* The stereo comparison rendered 605,306 frames of real game audio.
  The average of each left and right pair matched the original sample.
  455,506 frames had distinct channels. The maximum difference was 5,000
  sample units. This includes facing away from a hearth, gain changes,
  irregular packet sizes and 1,161 released tails. All 141 tracks passed
  the 13,776.91-second offline sweep. The 334 host journeys and checks
  passed. With the iOS flag off, the optimized mixer and scene objects
  matched the pre-change objects byte for byte on this Mac.
* On the Duo simulator, all five Release journeys passed in 362.283
  seconds. The six launches queued 7,515,904 frames. 4,399,760 had
  different left and right samples. The active session resumed after
  switching apps and delivered another 94,208 nonzero frames before the
  cold relaunch. The slowest refill interval was 32.01 ms. No intervals
  exceeded the full source queue and no enqueue errors were recorded.
  The generic device Release build passed. Speaker playback, physical
  latency and route recovery remain unverified.
* The compact simulator passed the five journeys in 354.509 seconds.
  It used the earlier build without the per-launch CSV path. Its
  post-test export failed, so the queue measurements above come only
  from the subsequent full Duo run.

## 2026-12-31 · Indoor light and fittings

* The offscreen game rendered Scout's room at 09:00, noon, 16:00, 19:00
  and 23:00 on copies advanced with the game clock. The test verifies
  the visual change in the rendered pixels and checks that the original
  save stays byte-identical. It checks both shadow maps in daylight,
  zero at night and zero below High, with no indoor precipitation.
* The layered and separate shadow paths matched across 14 High views.
  All 39,809,448 pixels were identical, with Metal validation enabled.
  The new hearth movement clip extends the 60/120 Hz comparison to
  1,770 frames. All 590 shared ticks matched camera, state and BGRA
  data. No adjacent images repeated. These are rendered images on a
  Mac. Delivery at 120 Hz on the Duo is a separate check.
* The compact Release simulator repeated all five journeys in 354.775
  seconds with the separate trace paths. All six traces passed. Of
  7,300,352 frames, 68,096 new nonzero frames were queued after resume
  before the app was cold-launched. There were no recorded queue errors
  or gaps longer than the queue. The generic device Release build passed
  after the final furniture and fire changes.

## 2026-12-31 · Ground contacts

* The preceding room build passed 176 routes, 7,062,930 ticks, 16,410
  checkpoints and the strict audit on High at 832 × 572. The 129,855
  screens had 819,318 targets and 415,655 action probes. The advisory
  counts stayed at 1,482 inputs, 45 timed screens and ten releases.
* With the contact effects enabled, the seven 60/120 Hz pairs matched
  on all 916 shared ticks under Metal validation. The run compared
  pixels, player and camera positions, terrain uploads, plants, shadow
  triangles and counts for the new ground effects. None of the 2,748
  frames repeated its immediate neighbor. The host tests passed.
* A separate 267-tick clip at the weather station matched at both
  rates but included a sudden camera contraction by the forecaster.
  The weathered road, snow, gravel and return after a thaw were
  checked in stills from the same routes.

## 2026-12-31 · Weather station camera

* At tick 14644 in `weatherbook`, the earlier walking camera moved
  about 3.03 m in one tick. Over the 267-tick pass from 14551 to 14817
  the new maximum is 0.2851 m at 60 Hz and 0.1446 m at 120 Hz. The
  camera remains above low obstacles. A foreground hat, coat and printed
  face recede together. The [gallery](gallery/README.md#passing-the-weather-station)
  shows the turn and the return.
* Eight pairs at 864 × 594 under Metal validation passed 1,183 shared
  ticks and 3,549 frame checks. The last pair requires both body and
  face coverage. The host checks, 334 journeys and migration checks
  and unsigned Release build for the iPhone SDK passed.
* After narrowing the fade on the far side of the camera, the same
  267 ticks matched again at 1080 × 742 and 2034 × 1398. No recurring
  adjacent frames or out-of-range camera steps occurred.

## 2026-12-31 · Conversation cards

* Ultra at 892 × 614 completed all 176 pilots after the indoor,
  footfall and camera changes. The strict audit passed. High at
  812 × 375 points with 50-point horizontal and 21-point bottom insets
  then passed those pilots with the new dialogue. There were 129,855
  screens, 800,898 targets and 413,321 action probes, including 8,079
  holds. The 19,500 dialogue screens had 37,476 targets. Each had a
  safe reading frame and controls at least 44 points across.
* The literal question about five crooked letters in Una's register
  used to change the letter Y into Jump. The test now distinguishes
  that exact printed question and button pair from a controller prompt.
  It still reports other bare key names. The 1,482 input advisories,
  45 timed screens and ten fishing releases remain for manual review.
* The four pilots `adventure`, `quilt`, `social` and `buttonline` ran
  with six screen and point-scale combinations, including both leading
  and trailing insets. Each run checked 326 dialogue frames and 885
  targets, asked a question and verified the heard mark, switched the
  stitched side of a story, previewed and confirmed the brass mark
  and painted the cups. Branch saves never reach the pilot card.
* The extended fresh journey passed on the Duo in 133.632 seconds
  and the compact phone in 128.907 seconds. The iPad mini passed in
  138.368 seconds. The test resumes the saved
  character, follows the lane by touch, talks to Orrin, asks a question,
  hears both memories, stitches the other side and leaves.
  One refill interval on the iPad mini reached 51.06 ms while other
  rendering work was running, above the 34.83 ms queue. The longest
  mix took 1.931 ms. This is a scheduling warning. The trace cannot
  establish whether an audible gap occurred.
  The isolated iPad mini repeat passed in 135.385 seconds. The longest
  refill interval was 23.18 ms and the mix peaked at 1.148 ms over
  2,873,344 stereo frames. No refill exceeded the queue on this run.

## World chart and local stops

* The map, world list, Closer, local Stops and selected landmark passed
  the six point-size and safe-area checks on the Scout save. The Duo
  simulator traversed World, Places and Windmere in the extended fresh
  journey in 147.908 seconds. Its longest refill interval was 21.73 ms.
  The compact run added Closer, Stops and Overview. It passed in 148.281
  seconds with a maximum refill interval of 22.12 ms.
  The iPad mini completed that path in 150.246 seconds. The longest
  interval there was 21.76 ms.
* The day-out route opened a waybell with 32 visible stops and 23
  visited places. The test scrolled the alphabetical list and inspected
  a destination before ringing. At Duo size it traveled from the White
  Spine to Halfway Rock. The compact sheet displayed fewer rows and the
  last eligible visible entry took the same character to Emberfall.
* A separate copy of that journey put the bell down, entered through
  Pause and inspected 344 entries on all 23 available local charts.
  Every sheet listed the same number of rows as the game. The test
  inspected a named stop and swiped to the next sheet, returned to the
  original map and verified the player's location and pin throughout.
* Compact High with 50-point side insets and a 21-point bottom inset
  passed the strict replay audit for 176 routes, 129,855 screens, 130
  pages, 1,353,520 strings and 808,488 targets. There were 413,323
  action probes, including 8,079 held inputs. All 2,589 world chart
  frames checked stop visibility, safe bounds, card separation, center
  hits and a minimum target of 44 points. This run also reached the
  second late-game save with 407 local entries on 23 sheets.

## Quilt reader

The Scout Metal check selected each of 26 patches, inspected both sides
and verified that viewing leaves the saved stitches intact. The quilt
route changed a heard story and checked the single changed bit and the
save request. The quilt and another-dawn pilots passed 2,709 screens
and 8,263 action probes at Duo point scale. The Duo simulator selected
Vico and Pip by touch, changed sides and continued to the notice board.
That journey passed in 103.299 seconds.

## Curved Metal meshes

* `MTL_DEBUG_LAYER=1 tools/ios/check.sh` passed with 20 outfits at four
  qualities. High and Ultra character peaks on the outfit screen were
  12,986 and 15,967 triangles. All batched previews stayed below three
  uploaded pose and batch bytes per subdivided triangle.
* `tools/ios/check-motion.sh` with Metal validation compared eight pairs
  at 60 and 120 Hz. All 1,183 shared samples matched in state, camera and
  raw image. Separate and layered shadows matched exactly on 39,809,448
  pixels in 14 rooms and indoor scenes.
* [Performance](PERFORMANCE.md) compares 25 High and Ultra views before
  and after the change. [Gallery](gallery/README.md) includes Talla, Ivi,
  the hound warning and a traveler carrying the Ash bow.

## Combat gestures on the touch screen

* `tools/ios/check.sh` passed under Metal validation. The 62,586 safe
  layouts include Draw outside the cottage and Room inside. The Scout
  test held a draw for 72 ticks, adjusted both axes, checked a single
  charged arrow in the facing direction and repeated a guard, dodge and
  quick shot. The progress strip stays inside the vitals rectangle.
* `tools/ios/ui-test.sh -only-testing:DuoTouchTests/DuoTouchTests/testWeaponsOutsideCottage`
  passed on iPhone 13 mini (63.059 s), Duo (61.605 s) and iPad mini
  (61.069 s). Each trace reached 7.30 m/s, moved under guard for 0.85 s
  and held full draw for 1.97 s. The camera turned 11.2 degrees with a
  7.3 to 7.4 degree pitch change. `tools/ios/combat_report.py` checked
  arrow and staff flight, parry timing and the later dodge.
* The [held-bow images](gallery/README.md) came from the corresponding
  simulators during the drag. The test presses one finger at a time.
  Simultaneous two-thumb handling remains a physical check.

## Lens clearance on the cottage path

`MTL_DEBUG_LAYER=1 tools/ios/check.sh --field` uses a newly earned
homestead save. It opens the cottage door, draws, aims, fires, guards,
dodges and shoots again. A 480-frame check turns the camera, changes
to first person via Pause and Settings, turns while aiming, sprints
across both pets and restores the original view. The full check uses
the same route. Both passed. The hare stayed solid while passing
underneath the camera at 0.467 m horizontal separation. The drake
reached 0.576 m and passed through 16 partially covered frames and
a full fade. Marker height passed 3,599 depths at 24 focal lengths.

The compact High Metal replay of the combat controls passed the strict
audit on 176 routes, 129,855 screens and 418,982 action probes, with
8,079 hold and release checks. The 1,487 alternate input observations,
45 timed screens and ten reel releases are advisory. A follow-up replay
of `hammer weave hunt` verified the separate field and workshop wording.

## 2026-12-31 · Physical Duo return

A signed Release with the companion clearance pass installed under the
existing development bundle identifier. The new container was empty.
Copied only the two earned Scout banks to slot three and compared the
files byte for byte on readback. The phone initially denied launch.
The game later ran from the home screen and wrote both banks in slot
one. This manual launch did not have frame profiling enabled. Keep the
slot-one traveler and Scout on every subsequent update.

## 2026-12-31 · Thumb placement

The host passed 68,508 layouts across the full six control states,
plus 1,160 cover combinations for leading and trailing camera openings.
Tests include button centers and edges, the station prompt, status and
objective clearance, minimum target size, invalid positions and collisions.
The ordinary Metal validation and all 141 audio tracks passed.

On the Duo simulator, turning the display with the game open preserved
access to Gear, Pause and Resume. The placement test dropped Dodge on
Jump, used Undo, swapped again, tried an invalid drop, moved the stick,
reduced the main target and selected 80% visibility. It verified these
positions in play and after relaunch, canceled a reset, then applied one.

An early run found a 9.5-point error from starting drag measurement at
gesture recognition. The editor now keeps the original finger offset.
A second run caught a 1,008.15 ms draw while the opaque editor covered
the Metal layer. Queue refills continued during that wait. Suspending
Metal submission while editing reduced the maximum controls-page draw
to 1.61 ms on the Duo simulator. The 78.138 s repeat verified two launches
and 33.47 seconds of mixer progress during the longest editor visit.
The largest audio callback interval was 22.52 ms. Both traces stayed
within the queue duration. The layout report rejects the earlier trace.

The same placement, rotation and weapon tests passed on the compact
iPhone and iPad mini simulators. Each device recorded four audio traces
with no refill interval longer than the queue. The longest editor visits
were 32.32 and 34.24 seconds. The two charged releases came after 1.95
and 1.98 seconds with 11.2° of horizontal aim adjustment on each.

## 2026-12-31 · Guard, turn and release

Eleven pairs in `tools/ios/check-motion.sh` passed under Metal validation
at 864 × 594 on High. All 1,639 common ticks agreed in camera, state,
submitted geometry and raw color. Across 4,917 frames the continuous
clips had no adjacent RGB repeats. The dodge's peak camera step was
298.5 mm at 60 Hz and 149.3 mm at 120 Hz.

At 120 Hz the trace measures both final hand grips and the neck in
world space. The last column measures the largest distance of the
extra sample from the midpoint between its two adjacent full ticks.

| Action | Peak step before | Peak step after | Midpoint error after |
|---|---:|---:|---:|
| High guard to counter | 393 mm | 156.3 mm | 29.7 mm |
| Hound dodge to bow | 278 mm | 149.3 mm | 47.3 mm |
| Turn to Glasswing | 851 mm | 144.6 mm | 30.5 mm |
| Charged bell shot | 144 mm | 124.4 mm | 33.3 mm |

The counter hit at age five. All four ordinary arrows and the charged
arrow launched on the recorded contact ticks. Character and game
headings agreed at contact. The motion check rejects a missing character,
a joint step above 190 mm or a midpoint deviation above 65 mm on those
moves. These are offline comparisons. A preliminary replay encountered
a Mac Metal allocation failure on a page transition with three simulators
booted. After shutting down the two idle test devices both the affected
pair and the full suite passed. Phone memory and pacing need device traces.

## 2026-12-31 · Cover screen and travel messages

Two Metal sweeps each completed 176 routes and 129,855 screens across
130 pages. Each used the cover's 678 × 466 point geometry at 1.5 pixels
per point, with a 140-pixel camera inset and 30-pixel bottom inset.
High used the leading camera and Ultra used the trailing camera.
Both strict audits passed. Of 972,670 targets per run, the host exercised
419,036 actions including 8,133 hold and release checks.

The new check compares the text and hit rectangles on 27,447 travel
frames with the outer rectangles of the full armed layout and the Gear
tray. Dedicated brake, cart and flight interfaces have separate controls.
An earlier sweep had 13 intersections involving the merchant's Put back,
the white stag and a saved sketch. Moving the first to the context row
and sizing the study meter to that row cleared all 13. VoiceOver receives
separate labels and frames for the transient messages. The manual review
list still includes 1,487 input differences, 45 timed screens and 10 reel
releases per run. These are scripted command comparisons. Test physical
reach and simultaneous gestures separately.

The Release app on the Duo simulator completed all seven UIKit journeys
in 525.752 s. The new snapshot checks compare the Brindlewick introduction
and the Exploration rank alert with the actual UIKit buttons and readouts
in the same frame. They passed. The editor trace showed 31.86 s of
continuous audio and a longest controls-page draw of 1.40 ms.

Nine audio traces showed nonzero PCM, unequal left and right samples
and no queue errors. One trace first reported a 42.44 ms refill interval
on the frame where audio resumed, beyond the 34.83 ms queue span.
That is a scheduling risk. The trace cannot establish an audible dropout.
The prior seven-test pass (526.234 s) had no intervals over the queue.

## Repeated audio transitions on the Duo cover

A single repeat produced a 42.73 ms interval on the first frame after
a return. Six app switches reproduced five long intervals. The largest
was 42.97 ms and its callback arrived while paused. The new profiler
keeps every paused return in a separate series, including late returns.

Two Release runs switched between the game and Settings six times each,
alternating active play and the pause page. Both observed seven starts,
six returns with fresh nonzero samples and zero queue errors.

| Test time | Queued stereo frames | Longest active refill | Paused returns | Paused intervals over 34.83 ms | Longest paused interval |
|---|---:|---:|---:|---:|---:|
| 37.622 s | 592,640 | 21.60 ms | 17 | 4 | 53.44 ms |
| 36.367 s | 565,248 | 21.56 ms | 16 | 1 | 42.74 ms |

The simulator reported a 10 ms I/O buffer. The wait for a first refill
after resume ranged from 33.25 to 62.71 ms. The source queue remains
three buffers of 256 frames. The simulator muted its output gain, so
device listening and physical route changes still need verification.

## Cover activities

Metal validation on the host with the Duo cover dimensions and a left
camera inset passed `keeper`, `flyinglessons`, `onesong` and `wings`.
The four replays covered 167,362 simulation ticks and 2,589 screen
checks. Interactive activity targets had to fit the safe bounds, span
44 points on both axes, stay separate and pick their own centers.

* The three night roads, both great lamp choices, three reflected-light
  puzzles, their hints, resets and the last inscription passed. The
  light test used 25 moves including the three deliberate resets.
* Three pets completed three tricks each. The test used 54 sign taps
  across the lessons and repeats.
* Each of the eight bandstand lessons accepted an extra key and then
  the rest of its tune. Free play covered all eight practice cards, a
  forward and backward sweep in two movement events, a repeated key,
  a canceled sweep, instrument changes, dancing and leaving. The
  compact phone geometry also passed the instrument checks.
* These inputs went through the iOS hit, navigation and game code on
  the Mac. A physical swipe and speaker audition remain device checks.

The compact 176-route sweep passed strict review with 129,855 screens,
962,379 targets, 415,744 action probes and 8,133 hold/release checks.
All 31 additional screens without targets on the water wall were the
automatic 80-tick reveal. The game ignores commands during this interval.

## Two grips on the cover

* The host checked 137,016 layout and equipment combinations, plus
  2,320 cover cases spanning camera positions, both grips and bottom
  insets. Each cover case switched sides and back. The cottage exit
  tested both shoulder directions and an unobstructed path to the lens.
* The first simulator pass (71.652 s) found that combat on the left
  obscured the traveler. After changing the view, the Release pass
  (74.105 s) checked moving controls, undo, cold relaunch, the cottage
  prompt, open Gear, Prev before Next, the bow, free look and reset.
  The trace recorded a 4.40 m/s walk, 1.97 s at full draw, a positive
  11.2° change in heading during the drag and one charged arrow on
  release. The drag on open glass then turned the camera 29.4°.
* The signed Release installed over the previous development build on
  the physical Duo after its game process had closed. All four banks
  in slots one and three matched the pre-install backup byte for byte.
  The phone was locked during installation.
* A replay with the stick on the right exposed the falling-wing warning
  behind a control during the rescue. It now appears below the objective.
  With that fix, both cover orientations passed strict replay review at
  1017 × 699, scale 1.5, with a 140-pixel side inset and 30 at the bottom.
  Each run checked 176 routes, 129,855 screens and 969,433 targets,
  including 8,130 hold and release tests. Neither run found an obscured
  travel message or an overlapping action. The phone subsequently ran
  the installed build with the cover active. That build predates the
  warning fix. The manual launch had no frame trace.

## Suspension and Metal memory

* Running a long Metal replay and a second offscreen renderer together
  on this Mac triggered GPU resource exhaustion. Repeated each workload
  separately and bounded the command-line touch runner's Objective-C
  temporaries to one frame. The [memory comparison](PERFORMANCE.md)
  used three isolated runs of the cottage test. All ten saved images
  matched byte for byte, including the title and both shoulder views.
* With Metal validation enabled, the full host check passed. At the
  cottage it dropped from 134,976 to 88,336 KiB of Metal allocations
  and returned to 134,976 KiB. The test paused, discarded frame resources
  twice, resumed and rendered at Balanced and Low before restoring High.
  The original and restored 2034 × 1398 frames matched over 11,374,128
  bytes. Save data, camera and game tick stayed unchanged.
* The Release Duo simulator completed six trips to Settings and back in
  43.470 s. All seven audio starts produced samples. The longest refill
  interval during playback was 21.56 ms against 34.83 ms queued. Four
  returns while pausing or paused exceeded that, peaking at 42.82 ms.
  This exercise covers background release and resume. Neither a physical
  iOS memory warning nor GPU allocation failure was forced.

## Flight and night mail

* The initial steering probe reproduced a destination change from 0 to 1
  and race cancellation on the first full stick input. Repeating the test
  after separating steering from navigation kept the race active until a
  deliberate arrow tap. Next and previous then changed and restored the
  selected destination. Checked both on the normal side and with the
  movement stick on the right.
* The three routes `nightpost`, `crosswinds` and `kite` checked the
  cover at 2034 × 1398 and scale 3. The 433 weather and mail screens
  contained 3,273 actions including 1,137 hold and release probes. All
  met 44 points. The thunder puzzle checked 75 regions over 12 screens.
  Seven automatic perch animations had no buttons. The help pilot used
  Back, equivalent to tapping Carry on.
* Starting at the first night map, the Metal runner changed dragons,
  switched routes, solved 18 lamp positions, repeated six signals,
  and used touch input to defend every delivery. It turned each reply
  over twice and read it again. Three flames remained after each escort.
  The thunder challenge allowed choosing all six answers before a
  separate confirmation.
* The first Release Duo simulator run delivered a reply through UIKit
  and reloaded it after quitting (60.709 s). Xcode moved the container
  between installs. Reacquired the data path, checked both traces,
  then corrected the script to use the refreshed path for collection.
* Running Switch sides immediately before Weapons uncovered a shared
  autosave. Scout crossed the cottage door and the next test loaded
  outdoors. Gave each journey an independent pair of banks and control
  settings. The Release Duo simulator passed night mail, Switch sides
  and field weapons in sequence in 191.569 s. Both archery checks and
  all five audio traces passed, including the two cold launches.

## 2026-12-31 UTC · flight motion

The initial 120 Hz recordings repeated every second frame in the
Weather Round, night flight, brass hawk and storm. The new 17-pair
[Metal motion comparison](BUILD.md#comparing-motion-at-60-and-120-hz)
rendered 6,519 samples, with zero repeats and 2,173 exact common
ticks. Six aerial pairs contribute 534 of those ticks. In a loop the
boom moved up to 0.6239 m at 60 Hz and 0.3121 m at 120 Hz just as
the passenger view released. After easing that automatic return,
the peak fell to 0.3605 m and 0.1806 m. Rechecked the loop, race
and hail with the new camera. All 255 common ticks matched.

The live race check taps Flap after steering and switching destinations.
Through the stroke and return to a glide, the largest tip and camera
steps at 120 Hz were 0.3342 m and 0.1765 m. Each mount now reports
the rider's waist and the actual outer spar joints. These are offline
frame comparisons. The physical display cadence remains unmeasured.

## 2026-12-31 — Inn, caravan and activities

The High Metal run at 812 × 375, safe insets 50 / 0 / 50 / 21, passed
`replay.sh --all` with the debug layer and `audit.py --strict`.
It measured 176 journeys, 129,964 screens, 964,424 targets and 417,012
action probes including 8,170 holds. No detected legends, overlaps
between actions, bounds failures, covered prompts or failed holds.
The separate reach check still found 19,716 appearances under 44 pt.
The largest group came from the casebook.

* Taps in the inn changed and restored all three decorations. Scrolling
  reached the last hiring row without wrapping. The till and larder
  remained on the same tab. Tests canceled, changed payment type and
  paid the quoted prices at both counters, including a real stock purchase.
* At the table, tests used 12 swaps, turned both the 12 and 20 card
  layouts and dropped eight apples. They tried six colors on each
  furnishing and restored the originals. All three night glass pictures
  passed the misalignment, rotation, drag, nudge and print checks.
* The cover capture run used 2034 × 1398, scale 3, insets 279 / 0 / 0 / 60
  on the Metal host. It covered 3,327 screens on five journeys. It preceded
  the extra tab probes. The compact run repeated them with those probes.
* The 334 headless checks, host checks, documentation and action tests
  passed. Release device signing succeeded. No physical performance result
  is implied by the host measurements.

## 2026-12-31 — Two-thumb sprint and physical cover

* Installed the signed Release on the unlocked Duo after confirming that
  the game was closed. All four bank files matched the preinstall copy
  byte for byte. Launched with `DF_PROFILE` and Scout selected. The device
  delivered [120 Hz gameplay samples](PERFORMANCE.md) in the cottage
  and field. On-foot speed reached 7.3 m/s.
* The host tested 137,016 general layouts and 2,320 cover geometries.
  Run and Guard must be opposite the movement thumb with Gear open
  and closed. The field test walked, held Run while steering, extended
  and retracted the stick, checked stamina and released both ways.
* Release Duo simulator passed SwitchedSides, ThumbLayout, TravelOrientation
  and WeaponsOutsideCottage. The stick alone reached 4.40 m/s, stopped,
  reached 7.30 m/s and stopped again in both grips. The speed check now
  uses the stop to separate a sustained walk from acceleration through
  walking speed. Both traces passed after that correction. The bow
  reached full draw for 1.97 s in both grips. Six audio traces passed.
  These are single-contact XCTest gestures. The joined holds also have
  an input and gameplay check on the Metal host.

## 2026-12-31 — Investigations and compact controls

* The five investigation journeys reached 673 casebook screens on
  both cover and compact. All casebook targets passed the 44-point
  checks. On the cover 4,193 targets and 2,140 action probes were
  recorded. The pilot still uses 10 menu or back commands while
  the answers and footers offer direct taps.
* Branches from actual case states checked each of the six matching
  rules, end scrolling, pinning, unpinning, changing an answer twice
  and submitting. They also moved both clock hands and opened the
  clock, reset and solved the hoist and finished all three birthdays.
* The compact simulator passed both grips, both orientations, layout
  editing and combat in four tests. Six audio traces passed.

## Interior coverage

Run from the iOS worktree after the host setup. Choose a fresh output
directory for each comparison. The second command uses the Python
environment with Pillow.

```sh
MTL_DEBUG_LAYER=1 REVIEW_WIDTH=2034 REVIEW_HEIGHT=1398 \
  REVIEW_SCALE=3 REVIEW_INSETS=279,0,0,60 REVIEW_QUALITY=2 \
  REVIEW_DIR=build/rooms-high REVIEW_BENCH=32 \
  tools/ios/replay.sh --interiors --all
.venv-ios/bin/python tools/ios/rooms.py build/rooms-high --all --fields --quality 2
```

The pilot drives the real routes. The replay checks all markers and
renders the first PLAY frame it reaches in each enclosed area. This
includes special puzzle rooms and omits exterior areas, open air and
the flight course. The run fails on an unvisited interior. The report
checks 122 distinct entries, room materials, shadow sizes, active
casters and local light limits. A contrast check divides the center
of each image into 32 tiles to catch a black cut or a single wall
behind the HUD. It detected five bad views in the earlier renderer.
Review the images too. A detailed wall could pass this check.

Use `--fields` to require a floor visibility texture for each room and
check its use against the selected quality. Low keeps the data ready
for a settings change. Balanced, High and Ultra sample it even in rooms
without direct sun. Set `DF_REPORT_ROOMS=1` on the replay to see
construction time and allocated bytes for individual entries.

Repeat with quality 0, 1 and 3. For the separate shadow encoder path
set `DF_SEPARATE_SHADOWS=1`. To compare repeated draws, enable
`REVIEW_STABILITY=1` and use at least 43 measured frames. For a matched
run add `--reference build/rooms-before` to the Python command.
The reference must use the same visits, ticks and render sizes.

The 2026-12-31 cover runs visited all 122 areas at each setting.
With contact shading enabled all four runs reported 122 fields, with
0 active at Low and 122 each at Balanced, High and Ultra. An Ultra
run on the Mac during other tests returned a Metal out-of-memory error
in room 9. After shutting down the simulator, the same path completed
all 122 rooms with 976 warm frames and a 140.4 MiB peak. The cause of
the first failure is unconfirmed. See [timings](PERFORMANCE.md#floor-shading-in-enclosed-rooms).
Low had no active lights or maps. Balanced used one or two lights.
High and Ultra drew two depth maps in each captured room. Ultra on
the separate encoder path repeated 1,586 settled frames without a
pixel change. A separate High review of 51 named campaign moments
compared another 1,479 stable frames. See [interiors](gallery/README.md#interiors).

The motion checks pair 60 and 120 Hz passages into the vault, archive
and schoolroom with movement in the shield room. At a door only the
actual change of area can cut. The first playable eye must be within
six metres of the player. The four pairs matched across 440 common
ticks, including the schoolroom entry after the page change.

## Cradle Hall on UIKit

```sh
tools/ios/ui-test.sh -only-testing:DuoTouchTests/DuoTouchTests/testCradleHall
```

Set `SIM_UDID` first. The real journey stops before the Sun stone in
Cradle Hall. Its own traveler has three weapons and two puzzle lights.
After reloading, the test taps the third stone, checks the warning
against the live controls, holds Cast, holds Shoot, verifies the nest
objective, saves to title and checks the same objective on reload.
`vault_report.py` checks the recorded encounter, projectiles, damage,
windup, victory and the shadow and light data in the playable frames.

On December 31 the Release Duo simulator completed this journey in
27.321 s. There were 1,122 playable frames in the trace, 333 with the
Brass keeper selected, two 1024² shadow maps and four lights. The
traveler finished with 79 health. The compact phone simulator also
passed in 28.503 s. Its trace had 1,122 playable frames, 332 with the
keeper selected. The separate 60 and 120 Hz motion
pair around `adventure clock` matched at 158 shared ticks with no
adjacent repeats. The other 21 pairs matched at 2,613 shared ticks.
[Inspect both approaches](gallery/README.md#cradle-hall-on-the-cover).

### Guard slide and button names

Run `tools/ios/check.sh --field` with Metal validation. The December 31
run checked a moving Guard with both grips, a slide to Scout's learned
staff technique, a single attack edge with Guard still held, no second
parry, a changing counter target and cancellation on touch loss, loss
of focus and screen change. The parry clock advances before the game
reads the attack. A one-tick remainder no longer offers Counter.

The Release Duo simulator passed GuardSkills, ThumbLayout, SwitchedSides
and WeaponsOutsideCottage. The first journey walks out from home, equips
Spark staff, cancels a slide and commits another. The trace recorded
one complete Starweave without a second attack or walking. The layout
journeys exercised Aa, larger icons, VoiceOver names, Undo, Cancel,
Reset, reloading and switching sides. The weapon run reached 7.30 m/s
and included a 1.97 s full draw and 0.85 s of moving guard.
[See the captures](gallery/README.md#one-thumb-for-guard-and-skills).

The compact phone repeated the four control journeys after the
counter timing change. All four passed. The trace measured 1.98 s
at full draw and 0.87 s of moving guard, with 7.30 m/s peak sprint.

### Emberfall and the Warden's Trials

The Metal runs of `hammer` and `yard` passed at 812 × 375 and 678 × 466
points. The smaller layout also passed `shortstraw`. The replay taps
actual hit centers and checks their safe bounds, separation and
44-point minimum. Three forge jobs took 11 pulls. Three cart boards
took 12 moves after trying both carts and returning a weight to the
ground. Both completion flags and the resulting save passed validation.

Each bridge started at the trial board. The replay rested, resumed
and restarted, then followed the paths from `tests/yard.c` through the
projected planks. The crossings took 12, 16 and 18 steps. The lamp
crossing took 20 steps, 11 switches and three braces. Both walkers
finished on goal diamonds. A separate run previewed all three grips,
entered practice and returned to the bench without spending gold.
The reach audit passed for CART_SCALES, FORGE_HEAT and YARD_PAGE.
Its input notes include equivalent actions such as exiting the log
with Put it back and pausing with Rest.
[View the boards](gallery/README.md#gold-corners-and-emberfall).

### Hatchlings and flight selection

The December 31 Metal replays passed for `warmrock` and `wings` on
the compact layout and `wings` at cover size. The offscreen runner
checked a wrong choice followed by comfort at all five nests. Every
lesson rejected an incorrect move and played the complete sequence
with 46 ticks for the pupils to copy each step. The replay selected
all seven flyers, checked takeoff availability against the campaign
and departed with Cinder. Each of the four drawers took the right
label. Incorrect tags fell and left the quest state unchanged.
All four pages passed the 44-point audit. The cover-size `warmrock`
route also passed at all four quality levels.
[Captures](gallery/README.md#warm-rock-and-hop-hill) and
[render costs](PERFORMANCE.md#warm-rock-nest-close-up).

## River, books and Mirror Lake

The December 31 compact replay at 812 × 375 points passed all 176 routes,
129,964 screens and 130 page types with Metal validation. It inspected
1,366,917 strings and 979,995 targets. It tested 417,091 actions, including
8,395 holds and releases. The new strict check found no partial caption
overlaps with the footer buttons. The separate reach report still found
3,585 appearances under 44 points, down from 16,603 on the earlier
layout. Repeated views count each time. Run the strict and reach reports
separately. Keep testing timed activities and alternate actions by hand.

* The river checks exit a partial board with progress intact. They open
  the west and east cisterns in 10 and 9 turns with hints, check the
  flow at the outlet and verify the experience and save flags.
* The postal test tries an incorrect hole, then completes all six letters.
  The teapot test checks cancellation, steering and arrival for six stops.
  The leaf test selects all four branches, rides, jumps and pauses.
* The book probes turn both ways, read an entry and scroll to the last
  outing. The fish test selects all 20 entries. The cottage test changes
  spots and pieces on both shelves and nooks. The title test cycles the
  four gifts, selects the hold row and backs out before starting over.
* The lake test checks the pier, exit and a complete solution. The
  simulator version loads a normal traveler with eight stories and three
  weapons from `playtime`. A recording stops at Yara's skates. The
  simulator starts there with two verified banks in its own directory.

```sh
tools/ios/ui-test.sh -only-testing:DuoTouchTests/DuoTouchTests/testMirrorLake
```

Set `SIM_UDID` to the dedicated simulator. The Release cover test mixed
eight strokes and two button taps, collected all three suns and confirmed
the wind dragon objective after saving and reloading in 36.980 s. Guard
skills, changing sides and the layout editor also passed. Total time
was 225.567 s for four tests. See the
[cover captures](gallery/README.md#skating-travel-and-the-river).

## Island skies

Run each quality at the same cover size. Use the Python environment
from the build guide for the final command.

```sh
for level in 0 1 2 3
do
    MTL_DEBUG_LAYER=1 REVIEW_SCALE=3 REVIEW_INSETS=279,0,0,60 \
        REVIEW_WIDTH=2034 REVIEW_HEIGHT=1398 REVIEW_QUALITY="$level" \
        REVIEW_MARKS=ringsOfSteam,starlessIsle,everythingThereIs,um,allOfIt \
        REVIEW_DIR="build/sky-$level" tools/ios/replay.sh --capture hereicome
done
.venv-ios/bin/python tools/ios/skies.py build/sky-{0,1,2,3}
```

On December 31, each of the four runs saw 434 sky frames across ten
areas and eight palettes. The check samples the clear left edge of
the teapot flight. The previous gradient used 31 luminance values and
jumped by up to 2 levels between adjacent rows on High. The updated
shader produced 41, 41, 42 and 43 levels respectively with a maximum
jump of 1. The sampled star field was empty at arrival. The High
capture after the reveal had 2,792 bright pixels, the same count as
the earlier capture. All four settings passed the gray and restored
color checks for Um. [Pictures](gallery/README.md#island-skies).

## Rides and the Three Schools

The `check-motion.sh` run paired 29 clips, including 3,489 shared
simulation ticks and 6,978 samples at 120 Hz. All common ticks matched
on the Mac Metal backend, down to the uncompressed BGRA frames. The
seven new comparisons account for 718 shared ticks. Each pose clock
advanced at display cadence without adjacent frame repeats. The city
model's largest camera steps were 0.4321 m at 60 Hz and 0.2161 m at
120 Hz. All positions were within 0.1 mm of the intended orbit. This
checks rendering cadence on recorded input. It does not measure the
Duo's sustained refresh rate.

`millrace` and `odyssey` on the compact surface solved each lesson and
each corresponding race through the rendered cells. The tests used
the hint, reset, mirror turns, lane picks, and an undo on each channel.
All three school tabs, four binding choices and both technique cards
opened and backed out without changing the equipment. The 789,034-tick
campaign verified all 2,014 markers. The standard host journey now
checks the Guard slide after resuming with the Ash bow and the shorter
field journey checks it with Sunsteel. The full host checks mixed all
141 tracks and the independent game suite passed all 334 jobs.

The compact High replay with 50-point side insets sampled 129,964
screens and 981,022 targets on 176 routes. All 417,399 action probes,
including 8,406 checks of holding and releasing, passed. The first
pass showed 199 appearances of Afterlight overlapping the utility row.
Moving that button up by six design units cleared all overlaps on a
fresh pass. The strict audit passed. The separate size report still
identified 1,918 appearances under 44 points, down from 3,585. The
remaining groups include Farstep, the palace and the workshop.

### Mirror lesson and technique readback

The Release cover simulator ran Cradle Hall, Guard while moving, Mirror
Lake and Tuck's mirrors together on 2026-12-31. All four passed.
The mirror case starts before the lesson in a separate copy of the
campaign. It taps the second pan, resets and follows both hints. While
Flash is selected, Beacon still reports Current. It then learns Flash,
saves, returns to the title, reloads and checks that Flash is both
selected and equipped. See the [gallery](gallery/README.md).

### Combat reach, puzzle interaction and the display case

Release UIKit on the Duo cover and the iPhone 13 mini simulator passed
six tests apiece. These exercised weapon changes, a draw while moving, a
cancelled Guard slide and a completed Starweave, both stick sides, saved
layouts, rotation, and the Brass Keeper fight through reload. Measured
movement reached 4.40 m/s at walk and 7.30 m/s at sprint. See the
[layout comparisons](gallery/README.md#combat-reach).

With Metal validation enabled, the compact 1624 × 750 replay passed the
strict audit over 176 routes, 129,964 screens, 130 pages, 983,479 targets
and 417,694 action probes, including 8,406 hold and release probes. A
separate size check found 689 appearances under 44 points across 17 page
types. None were in free play. The host also selects pieces by their
displayed targets and plays through consequences, including a failed seal
and retry, pottery choices, mirror turns, the two White Road rescues,
warmth and payment, and reading a keepsake. No progress is injected.

Mac Metal at 864 × 594 compared 19 shared ticks of Lamplighter's Needle
and 73 of the gold band. Every shared tick matched in pixels, camera and
state, with zero adjacent RGB repeats at either rate. During the turn the
object advances 0.037 radians per simulation tick, half that per 120 Hz
sample. The band displays its inscription at the original angle and stops
on the first tick after release. The host check also passed its save,
layout, rendering and 141-track mixer passes. These are host and simulator
results. The physical phone last received the build from `09c7376e`.

### Minimum tap size and timed interactions

Metal validation on the Mac passed all 176 routes, 129,964 screens and
130 page types on each layout. The 44-point report and the strict tests
passed with zero undersized targets, including the 17 previously flagged
page types. Counts include repeated appearances.

| View | Quality | Drawable | Points per pixel | Targets | Action probes | Holds |
|---|---|---|---:|---:|---:|---:|
| Compact | High | 812 × 375 | 1 | 985,947 | 417,553 | 8,482 |
| Cover | Ultra | 1017 × 699 | 2/3 | 994,073 | 417,553 | 8,482 |
| Cover, right stick and opposite inset | High | 1017 × 699 | 2/3 | 994,073 | 417,553 | 8,482 |

The third sweep also ran the new timed-transition check. All 31 waits
at Water Light and 13 night-mail landings reached the next interaction
in the expected number of ticks. The audit still reports 1,451 raw
key differences for review. A different menu path, direct target or
swipe can replace the pilot's console command. Ten fishing result
transitions require releasing the reel before tapping. The coverage
numbers apply to those recorded screens. Other states still need playtesting.

The host selected both river branches, including changing the destination
during review. It turned all three exchanges through 5, 8 and 10 taps,
sent the refusal, played seven pipes, set both brake weights, rotated
three panes and followed the three tower bearings in reverse order.
The recipe check scrolls both lists to the bottom and back, sells Star
jam and checks the exact resources before and after.

The Release Duo cover and iPhone 13 mini simulators both passed Copper
Pot, Glass Drum and River Compass. The host check and the signed device
Release build also passed. Installation of these changes is pending.
A second launch showed the school story from the saved branch. Separate
weapon and opposite-grip journeys passed with the new porch camera.
See [captures](gallery/README.md#cooking-glass-and-the-river-compass).

### Full motion comparison with keepsakes

The Metal validation run of `tools/ios/check-motion.sh` passed all
34 pairs at 60 and 120 Hz, including the three glazed rooms below.
The 4,017 shared ticks matched game state, camera coordinates and
uncompressed BGRA with the closer camera and window projections.

### Window projections

Use the cover surface and a fresh review directory to compare the same
first playable pose at 09:00, 12:00, 16:00 and 23:00.

```sh
MTL_DEBUG_LAYER=1 REVIEW_WIDTH=2034 REVIEW_HEIGHT=1398 \
  REVIEW_SCALE=3 REVIEW_INSETS=279,0,0,60 REVIEW_QUALITY=2 \
  REVIEW_DIR=build/glass REVIEW_SUNLIGHT=1 REVIEW_BENCH=2 \
  tools/ios/replay.sh --interiors odyssey
.venv-ios/bin/python tools/ios/rooms.py build/glass --quality 2 --fields --sunlight
```

The pilot completes all 789,034 ticks. The replay advances a copy with
`passTime` and keeps the view, furnishing choices and gear unchanged.
The comparison checks for light moving between morning and afternoon
and tests whether evening leaves the scene readable. In the West
Window it excludes the painted skyline. The source check separately
requires three colored choir pictures, three round galley portholes,
four nursery panels, paired Reed Loft arches, the West Window and
the door crack in the Back of the Cupboard. The Sorting Office, the
Airing Cupboard and the Bookbinder must register their fixtures.

High and Ultra each passed all 24 images. On High, average luma
ranged from 101 to 146 at noon and 82 to 120 at night on the 0–255
scale. The choir, nursery and galley motion runs add 436 common
ticks. Each pair had identical BGRA samples at the shared ticks and
distinct intermediate frames at 120 Hz. Each displayed frame also
had shadow casters in the correct area. Compare the [gallery](gallery/README.md#light-through-the-glass).

### Run and camera

The `tools/ios/check.sh --field` journey starts outside Hillside cottage
with Scout. In both grips it exercises both starting orders, a short
direction change, 18 game ticks of a held camera deflection, and both
release orders. It checks the real travel speed, stamina, camera yaw
and pitch, preservation of the stick vector and a single sprint edge.
The camera input returns to neutral on recentering, a context change,
loss of focus and touch cancellation. The host checks passed. This
covers the shared drag calculation and game input. Confirm the
simultaneous physical contacts on the cover as described in the
[handoff](HANDOFF.md#touch-combat).

The signed iOS build passed. The Release Duo cover simulator passed
all six selected journeys covering Cradle Hall, Guard skills, switching
hands, the layout editor, orientation and the weapons outside Hillside.
The UI gestures test each drag independently. The host exercises the
combined input.

## 2026-12-31 — Hair and hoods

The High fitting room test selects each of the seven hairstyles by
touch and inspects the near mesh at two angles. Knot, waves and plaits
keep their roots pinned and move the ends. The other four styles
have no tip movement. Cycling the styles and turning for the captures
returns to the same save bytes.

The full motion suite passed 34 paired runs and 4,017 shared ticks.
The initial hair measurement followed a guest when the traveler
shared the frame. Restricting the probe to the traveler's own batch
left the nursery render hashes unchanged. With the corrected probe,
ten pairs matched at all 1,434 common ticks in state, camera and raw
pixels. Across the seven loose-hair pairs every adjacent sample
moved relative to the head at both rates. The largest step was
44.6 mm at 60 Hz and 22.9 mm at 120 Hz. The three hood pairs recorded
no tip movement. Use `tools/ios/check-motion.sh` to repeat these checks.

## 2026-12-31 — Portrait motion

The signed Release build and Metal host passed. During a continuous
120 Hz rotation of the High appearance preview at cover resolution, the
test visited all nine lid positions, reached full closure and reopened.
It verifies direction, maximum step, camera angle and save bytes. The
atlas now has 5,091,840 bytes including four mip levels. Rebuilding the
console sheet gave the same SHA-256 before and after the iOS change
(`c3b4a5de39b6fd55dd8caab44b7ee8f1a68ca7409bd4a4f2ec0bd4e9914b7e37`).

## 2026-12-31 — Polished stone, boards and raised floors

The signed build and all 122 High and Ultra arrivals passed. At High,
ten additional reads per settled frame gave 1,220 identical comparisons.
In 24 alternate-hour checks the light moved in all six glazed rooms.
The first reflection-only comparison at Balanced left all 26 matched
rooms byte-identical in RGB. The later ramp fix also affects Balanced.

Compared with the High captures before the floor pass, 121 entry
views changed. The island at Um stayed matte. Of the changed pixels,
6,684,862 differed by six or more levels in at least one RGB channel.
No channel in the upper fifth of the images changed by two or more.
The host checked the six grades against collision heights, including
both landings. The camera and controls used the same grip throughout.

```sh
export REVIEW_WIDTH=2034 REVIEW_HEIGHT=1398 REVIEW_SCALE=3
export REVIEW_INSETS=279,0,0,60 REVIEW_QUALITY=2 REVIEW_BENCH=40
export REVIEW_STABILITY=1 REVIEW_SUNLIGHT=1 REVIEW_DIR=build/polished
MTL_DEBUG_LAYER=1 tools/ios/replay.sh --interiors --all
.venv-ios/bin/python tools/ios/rooms.py "$REVIEW_DIR" --quality 2 --all --fields --sunlight
```

For an A/B comparison, capture the same arrivals on `232619af` in
a separate directory. Add `--reference build/before --pixels floor`
to the analysis command. Use `--pixels exact` when identical output
is expected. The tool rejects mismatched routes, ticks or dimensions.

## 2026-12-31 — Draw to Dodge and the Duo update

The Metal gameplay check passed with the original Scout state. Both
grips used one held draw plus an independent movement input, a fully
nocked arrow and a directional roll with the correct stamina charge.
Repeated rolls spent enough stamina to reach **Lift to lower**. That
gesture lowered the bow without a roll, stamina charge or shot.

The Release Duo cover simulator passed `testSwitchedSides` and
`testWeaponsOutsideCottage`. In both UIKit traces the last drawn frame
was followed by a roll 16.7 ms later and no arrow appeared. A separate
aiming drag fired one charged shot. Walking reached 4.4 m/s, stick
sprint reached 7.3 m/s and lifting ended movement. These tests use
one contact at a time. The host checked simultaneous steering.

The signed Release was installed in place on the idle Duo at 20:39 UTC.
All four save banks were backed up immediately beforehand and their
readback matched byte for byte. The app launched with `--df-scout`.
See [the cover measurements](PERFORMANCE.md#later-duo-build-with-the-new-lighting-and-controls).
The physical session includes the field and Bellwater.

## December 31 · Display scheduling and touch delivery

* All 17 Release Duo simulator methods passed. The test runner script
  changed during execution, interrupting the reporting step after the
  successful XCTest result. The reports were run separately on the
  same 22 traces. Seven sessions resumed audio. Both stick sides reached
  4.40 m/s on foot and 7.30 m/s sprinting. Each canceled a drawn arrow
  and started rolling 16.7 ms after release. The Cradle Hall visitor
  completed the fight and reloaded with 79 health.
* The 34 movement pairs matched the camera, game state and rendered
  pixels at all 4,017 common ticks. The full Metal host and mixer checks
  passed. The signed update preserved the four files on the physical
  Duo. Its new measurements currently cover the title screen.
* The compact simulator passed the weapon test once with the layer and
  once at each Metal display-link latency. The one-frame setting also
  passed rotation and six background audio resumes. See
  [the comparison](PERFORMANCE.md#display-scheduling-comparison).

## December 31 · Dust in the window light

The High run covered 122 arrival views at 2034 × 1398 and 24 alternate
lighting captures. Only 31 arrivals changed against the previous build.
All rooms without a window projection matched exactly. Across the six
dedicated reviews every 09, 12 and 16 hour capture had visible changes.
The 23 hour images matched their references pixel for pixel. The
corresponding draws submitted no window particles at night.

The Ultra repeat test covered the same 122 arrivals. All 732 repeated
images were identical to their settled reference at the same game tick.
All six rooms also passed the four-hour checks on Ultra.

```sh
export REVIEW_WIDTH=2034 REVIEW_HEIGHT=1398 REVIEW_SCALE=3
export REVIEW_INSETS=279,0,0,60 REVIEW_SUNLIGHT=1 MTL_DEBUG_LAYER=1
export REVIEW_QUALITY=3 REVIEW_STABILITY=1 REVIEW_DIR=build/window-air REVIEW_BENCH=36
tools/ios/replay.sh --interiors --all
.venv-ios/bin/python tools/ios/rooms.py "$REVIEW_DIR" --all --quality 3 --fields --dust
```

For a matched comparison against a run without window dust, include
`--reference path/to/earlier --pixels dust`. Use the same preset,
resolution, insets and sunlight flag in both runs.

## December 31 · Direct weapon selection

The compact Release simulator switched Scout among the three earned
weapons. The blade, bow and staff controls stayed at their original
centers. The maul was absent. The staff still supported Guard and
Starweave. The field check reached 7.30 m/s sprinting, held a charged
arrow for 1.98 seconds and entered a roll after a canceled draw without
firing. All three initial audio traces passed.

A second pilot started the treasure journey without the maul and had
Talla forge it. A copy of that seven-story traveler reloaded with four
weapons at the rock by the river. The simulator switched from the maul
to Bow, lifted a Gear drag over empty space, checked that the bow was
still selected and dragged through the tray to Maul. An ordinary attack
opened the stone. Tapping the rock revealed the spoon clue. See
[the captures](gallery/README.md#choosing-a-weapon).

The Metal host selected weapons while walking and checked each next
simulation tick. The test rejected a locked maul, two conflicting
choices and a change at the same time as Pause. The layout sweep passed
137,016 cases. Eight additional checks put existing controls at the new
weapon locations on both grips. Existing controls retained their positions
and sizes, and the added slots found open space. Invalid layouts were
rejected. All 334 journey and migration jobs passed. The signed Release
installed and launched on the physical Duo
at 21:18 UTC with all four save files byte-identical on readback.

## Hearthvale tree attachments and compact campaign

On December 31 the Metal host verified 98,470 tip attachments, including
rebuilds, against exact vertices from the same tree. Each axis differed
by less than half a millimetre. The 448 terrain pages remained within
their 8,000-triangle page limit, peaking at 7,945. Both branch meshes
passed the index and nonzero-area checks. The porch, bow and return
to the normal travel lens passed on the cover layout.

The iPhone 13 mini Release run with direct weapon selection passed
all 18 touch tests before the tree change. Both grips walked at
4.40 m/s and sprinted at 7.30 m/s on the stick alone. Both aimed
rolls started in 16.7 ms and spent no arrow. The Brass keeper test
recorded 1,224 playable frames with two 1024² maps and local lights.
The audio report found continued playback in seven resumed sessions
across 23 simulator traces.

## Shadows from local lights in all interiors

The December 31 replay reached 122 distinct interiors across 176
routes. On High and Ultra every arrival used both the floor field and
the eight-band lamp volume. All six repeats at the same simulation tick
matched on Ultra in each room, 732 comparisons in total. Balanced used
the floor field alone. Low bound neither field. Both smaller presets
passed 732 warmed draws each.

To reproduce the High pass, render a baseline at 117f570f into
`build/prelamps` with the same camera, scale and arrivals. Run the
following from the iOS worktree with the lamp changes.

```sh
REVIEW_WIDTH=2034 REVIEW_HEIGHT=1398 REVIEW_QUALITY=2 REVIEW_SCALE=3 \
REVIEW_INSETS=279,0,0,60 REVIEW_DIR=build/lamps REVIEW_BENCH=36 \
REVIEW_SUNLIGHT=1 MTL_DEBUG_LAYER=1 DF_REPORT_ROOMS=1 \
./tools/ios/replay.sh --interiors --all
.venv-ios/bin/python tools/ios/rooms.py build/lamps --all --fields \
  --lamps --quality 2 --sunlight --dust --reference build/prelamps --pixels lamps
```

All floor allocations matched the baseline. Shadows darkened
20,031,529 pixels across 91 first views, including 6,139,295 by
at least six channel levels. None brightened. The remaining 31
views matched exactly. For the Ultra stability run use a fresh
directory, `REVIEW_QUALITY=3 REVIEW_STABILITY=1` and `--quality 3`
without the baseline arguments. The [lamp comparisons](gallery/README.md#shadows-from-room-lights)
show the Low Crypt and Boat House at the same tick.

## Haptics, cover and preserved saves

Release on the Duo simulator passed all 18 journeys after the tree
update. The Cradle Hall check covered 1,248 playable frames with two
1024² maps. The keeper appeared in 390 of them. The audio check found
seven resumed sessions across 23 traces.

With the lamp shadows and haptics enabled, the cover then passed the
maul, Guard skills, switched sides, layout and cottage weapon tests.
The two stick tests walked at 4.40 m/s and sprinted at 7.30 m/s.
Both canceled the charged arrow into a roll in 16.7 ms. The original
grip also guarded while moving for 0.83 seconds. The new
`tools/ios/feedback_report.py` checked all seven launches by journey.
Each grip requested two full draw taps, one cancel tick and one sprint
tick. Great Toll requested one tap, inside its timing window. Skill
and Gear slides generated selection ticks. The Haptics switch stayed
off through a cold launch and requested one tick when re-enabled.

At 21:56 UTC on December 31, the signed build with these changes
launched on the physical cover with Scout selected. All four save
files matched the backup from just before the in-place update. Test
the strength and timing by hand. A request in the trace cannot prove
that the system delivered it.

## The Abbey, works and palace

On December 31 the High and Ultra Metal replays each drew the first
playable frame inside all 122 rooms. Each repeated that frame six times
after warming the scene, for 732 exact matches at each quality. All
176 routes completed. Low and Balanced have separate lighting limits.

The additional window review exercises the Glass Abbey, prism walk,
sounding well, First Furnace, sunken store, Under the crocuses, relay
room, Inverted Court, plumb vault, both regulators and House of Winter.
Each checks the number of projected openings, the shape of the arches
and changing light on the lower four fifths of the picture. The plumb
vault has three projected openings and the other eleven have four each.
The original six window checks run alongside them. Across the eighteen
rooms the test captures 09:00, noon, 16:00 and 23:00 by advancing a
copy of the arrival save. It requires moving daylight and a readable
night scene, with light shaft particles only during the day.

```sh
REVIEW_WIDTH=2034 REVIEW_HEIGHT=1398 REVIEW_SCALE=3 REVIEW_QUALITY=2 \
REVIEW_INSETS=279,0,0,60 REVIEW_DIR=build/abbey REVIEW_BENCH=36 \
REVIEW_STABILITY=1 REVIEW_SUNLIGHT=1 REVIEW_CASEMENTS=1 \
MTL_DEBUG_LAYER=1 DF_REPORT_ROOMS=1 ./tools/ios/replay.sh --interiors --all
.venv-ios/bin/python tools/ios/rooms.py build/abbey --quality 2 --all \
  --fields --lamps --sunlight --dust --casements
```

Repeat in a new directory with `REVIEW_QUALITY=3` and `--quality 3`
for Ultra. The [paired views](gallery/README.md#palace-walls-and-stained-glass)
show the first approach. Also look down through the council ring
and check the moving valves and the inscriptions after solving the nave.

## Gear on the action side

On the Duo cover simulator all 18 Release tests passed. Tapping and
flicking worked in both grips. The Bell maul test opened the stone and
read the clue. The stick reached 4.40 m/s walking and 7.30 m/s sprinting,
then stopped on release. Sliding Draw to Dodge rolled in one simulation
tick without firing. All five feedback checks passed. The audio queue
advanced across 23 traces including seven resumptions.

The host field check also equips weapons in motion. It keeps the stick
extended and verifies that the player continues sprinting during a
switch. The reach check covers 137,016 layouts and 2,320 additional
cutout cases. It checks distance from Attack as well as target size.
The compact High, Duo Ultra and mirrored Duo High route audits each
covered 176 journeys, 129,964 screens, 417,553 action probes and 8,482
hold and release tests. The new [cover examples](gallery/README.md#changing-weapons-while-steering)
show the two arrangements. Physical thumb comfort still needs a play test.

## Campaign performance run

Build the opt-in Release measurement and pass the UDID of the simulator.
It installs with its own bundle ID. Use a simulator with no UI test running.

```sh
tools/ios/measure-build.sh simulator
tools/ios/measure-sim.sh "$SIM"
```

The pilot records ordinary commands from the beginning of a story through
Cradle Hall and the return trip. A separate game on the host plays the
commands and records the expected page, area, health, attack counter,
puzzle state and position after every tick. The app compares these after
stepping the simulation on the display clock. A discrepancy, interruption
or early stop invalidates the run. The result and frame timings go in a
new directory under `build/profiles`. Compare the Vault and Keeper lines
with the full timing report. Use the touch tests to check the controls.
The performance recording starts at the simulation command boundary.

The normal build contains no player for this recording. A device measurement
requires the opt-in `device-signed` build, a fresh UUID in `DF_MEASURE_TOKEN`,
`DF_PROFILE=1` and the `--df-measure-journey` argument. Use the same developer
team and development bundle ID as the signed port. Only start from an idle
phone after backing up the banks. The app writes to `tmp/<UUID>` in its
container. Retrieve `status` and `frames.csv` together. Run
`python3 tools/ios/journey_report.py <directory>` and
`python3 tools/ios/profile.py <directory>/frames.csv`.
The Stop button returns to ordinary play. Once the recording has finished,
Back to title has the same effect. Leave the regular build installed.

The 1.106 baseline on the cover simulator ran 5,340 verified ticks in
89.06 seconds. Of 5,270 callbacks, 880 showed playable Cradle Hall and
412 faced the keeper. Fight p95 was 1.329 ms for drawing and 0.520 ms on
the simulator GPU. These are host timings. Several callbacks arrived
after their target timestamp. Measure displayed frames on the phone.

## Definitive Edition

Integration baseline `844b890a` on 2026-12-31. The 345 campaign
routes and checks passed, including migration. The first complete
compact Metal replay passed 16,846 checkpoints in 7,286,798 game
ticks across 181 journeys. The separate text audit found the flight
instruction Hold Down in the sky. The touch version now uses Home.

The signed iOS app's existing slot 1 generations 14 and 15 and slot 3
generations 19 and 20 were read separately from a local backup.
The 1.106 and 2.0 readers produced matching progress and identical
fresh banks for each input. The [independent bank check](BUILD.md#check-a-local-traveler-backup)
then read and rewrote all four on 2.0 with identical first and second
exports. The Scout had three completed stories and three weapons.
The host also wrote and read all four detail presets and checked the
High default. These checks never write to the phone.

The first compact run reported a Metal command buffer out of memory
after 115 routes while Xcode built a simulator image. The same
`smallcircus` route ran alone and then passed in the full replay
without the concurrent build. That rules out an always-failing
scene. The cause of the original error is unconfirmed.

The Ultra replay at the cover aspect used a 1,017 × 699 offscreen
target at 1.5 pixels per point, with 140 pixels kept clear on the
left and 30 below. All 181 routes and the strict reach audit passed
after the flight change. This covered 132,956 screens, 130 pages,
1,418,276 displayed strings, 1,021,489 touch regions, 427,304 action
probes including 9,044 holds, and 46 timed transitions. Peak Metal
allocation was 134,416 KiB. The audit still reports 1,511 differences
from pilot button sequences and ten releases at the end of fishing.
These are review leads. A direct tap can take a different route from
a scripted sequence. This run measures coverage and layout on the Mac.

Two Release UIKit tests passed on the Duo simulator. In
[testComingBack](gallery/README.md#longwatch-and-the-returning-traveler)
a real onelamp traveler used the field recap, followed Help, Step
and Notes and resumed with Longwatch still equipped. In
[testCallForTick](gallery/README.md#calling-for-tick) the simulation
accepted Guard, Spark, Arrow and Cut in order, took one feather
and emitted four confirmation requests. The trace had 642 frames at
the rail. Gear and Draw went away and returned after the bout.
The simulator does not establish how the feedback feels in a hand.

## Choosing earned weapons directly

After the 2.0 merge the mirrored High layout passed all 181 Metal
routes and the strict reach audit with the camera inset on the right.
It recorded 132,956 screen samples and 1,021,489 touch targets. This
was before adding named weapon choices.

The next field check put a finger on the loom, backed up until the
cottage door was in range and tried releasing on the reused action
slot. The traveler stayed home. A fresh tap opened the door. The
345 native checks passed with absolute weapon selection enabled.
In Release on the cover simulator, testComingBack passed in 35.810 s
and testScoutJournalAndNotices in 103.871 s. The return prompt sat
below the traveler's legs. Switching from a bow to a stowed Longwatch
through its named button worked.

The [combined journey](BUILD.md#three-swords-and-a-cold-launch)
finished at Owlhold with 7 stories, 1,401 XP, 728 gold and 61 health.
The case earned Longwatch and all four treasure weapons through
play. The [simulator test](gallery/README.md#all-nine-weapons)
took 53.225 s. Each original and alternate was equipped in the test,
including Longwatch directly to Bodkin. Bodkin stayed ready and both
other swords were available after a cold launch.

## Direct scene touch and the 2.0 hardware baseline

* The pre-scene-tap Release suite on the Duo simulator passed all 21
  tests in 1,159.565 seconds. It covered a cold three-sword reload,
  the recap and Tick's rail. Each test now prepares its own route
  and check directory, including both tests that use the lamp.
  After the tests, an edit to the running shell script shifted its
  read position. Running the remaining reports on the same 27 traces
  passed their checks, including all seven resumed audio sessions.
* Signed Release `99c46215` completed the 5,340-tick timed journey
  on the Duo. [Actual display intervals and frame costs](PERFORMANCE.md#definitive-edition-on-the-physical-cover)
  use callback IDs matched to their original submissions. A second
  check of the four player banks matched after restoring the regular
  signed app. The measurement used muted output.
* `MTL_DEBUG_LAYER=1 tools/ios/check.sh --scene` prepares five
  independent real saves. It opens each from the title and tests
  six safe areas. Orrin starts the correct conversation. In Cradle
  Hall the traveler's body hides the base, leaving the Sun stone
  available. A Low Crypt player selects the farther of two sentinels
  with the same name and then switches back. Lifting over the wrong
  one fails. Hearthvale opens the list of leads and Owlhold opens
  work. Every visit tests cancellation before a successful tap.
* The Duo simulator ran the village, posted leads and vault fight
  in Release. A long press and a drag over Orrin left play active.
  Tapping him opened Questions and Stories. The notice test selected
  a lead, swiped, followed the new choice and returned to play from
  the route map. Tapping the raised symbol woke the keeper and the
  player won with Cast and Shoot, then reloaded on the other side.
* In a separate High run at 812 × 375 with 44-point side insets
  and 21 points below, all 181 Metal journeys passed. The host ran
  7,286,798 ticks, 16,846 markers, 132,956 screens on 130 pages,
  1,012,878 targets and 427,156 action probes. `--strict --reach`
  passed with 8,500 hold-and-release probes, 1,511 input differences
  and ten reel releases to review. The latter two counts describe
  differences from a scripted button sequence. Screen targets met
  the 44-point minimum in this layout.
* With the locator and haptics enabled, each of these three simulator
  journeys emitted exactly one scene tap request. Touching Orrin for
  longer than the tap window and dragging across him added none.
  Verify intensity and timing on the physical controls.

## January 1 UTC · Pedals, keeper and camera

* The two UIKit simulator journeys for Perrin’s horn and Cradle Hall passed.
  The horn check uses separate contacts on the center pedal and the named
  keys, checks progress through two notes and verifies the text response to
  a wrong note. The hall journey enters combat,
  defeats the keeper and checks the saved outcome.
* Matched 60 and 120 Hz Metal captures of the keeper shared 217 game ticks.
  The hit ticks were 3,448 and 3,575. Folding away the tall obstruction
  after the vault puzzle reduced the maximum camera step from 0.547 to
  0.164 m over 158 shared frames. The road past Perrin’s horn now peaks
  at 0.259 m. All 132 rainy-road frames matched at common ticks.
* The [device campaign](PERFORMANCE.md) finished on the physical Duo.
  The measurement wrote a disposable journey. The regular signed build
  replaced it after completion. Four real save banks matched before
  and after both installations. The app was never uninstalled.
* A separate stress sweep on 812 × 375 points with 44 left, 44 top and
  21 bottom insets found undersized puzzle controls. The first three
  routes after the new gutters, shelf and field book changes had 10,626
  reachable targets across 1,205 screens. Broader testing is still open.
  When running many separate host processes, some Metal command buffers
  reported insufficient memory. Preserve failed runs and retest in isolation.

The standard compact pass used High at 812 × 375 points with safe
insets 44, 0, 44, 21. Metal validation and the mandatory touch journeys
passed on all 181 routes. The strict reach audit of 132,956 screens,
130 pages and 1,012,877 targets found no target below 44 points, blocked
button, legacy legend or out-of-bounds text. The report includes 427,155
action probes and 8,500 hold checks. The 1,511 input differences compare
button masks with direct commands, and ten reel releases require a fresh
tap. They remain separate from the geometry checks.

## 2027-01-01 UTC — Touch steering and stationary look

* `MTL_DEBUG_LAYER=1 ./tools/ios/check.sh --field` passed. The real
  homestead traveler held both side directions and both diagonals. Peak
  camera turn was 0.048 radians per tick. Worst heading error while
  holding the stick was 0.000002 radians. Guard, bow draw, retreat,
  controller priority, a manual pan, recentering and both transfer orders
  for Run passed.
* The Duo simulator passed OneThumbCamera, SwitchedSides, ThumbLayout and
  WeaponsOutsideCottage. `tools/ios/camera_report.py` measured 90.00°,
  −90.00° and 45.14° across the held drags. Free camera and the cottage
  retreat turned 0°. Sprint reached 7.30 m/s. Stationary look gave −20.2°
  and 20.7° of tilt and 54.8° of turn. Check the relaunch as well as the
  first launch. The report needs both traces to verify the setting.
* The serial Metal motion run passed 35 clips with 4,234 common moments
  matching at 60 and 120 Hz. This was the comparison after the previous
  host memory error. Its scripted inputs exercise game and render timing.
  The UIKit gestures above exercise the new stick.

## 2027-01-01 UTC — Friends and camera install

* `MTL_DEBUG_LAYER=1 tools/ios/check.sh --friends` ran both the friends
  and homestead routes. Each of six portraits passed the 44-point and
  non-overlap checks on six layouts and four successive quarter turns
  on the cover. All save fields matched the elapsed visit clock. Include
  the clock in comparisons because a turn can span a tenth of a second.
  Saying hello triggered each of the three household pets' real responses.
* The signed Release app included the new camera and portrait controls.
  Verified the code signature, license files and identical device data
  before and after the in-place install. No timed run used this build.

The Duo simulator also passed ScoutJournalAndNotices with a drag between
the Companions and Turn Cinder screenshots. The second frame showed
Cinder in profile and kept the same actions and book tab.

## Six animals and the long walk

* Run `MTL_DEBUG_LAYER=1 tools/ios/check.sh --friends`. Two real saves
  provide the six [portrait subjects](gallery/README.md#friends-at-the-hearth).
  Each turn keeps the original player heading and pitch. The check compares
  every save field after accounting for the visit timer.
* Both wings held 12 joined edges across 512 poses with 0.729 mm maximum
  pivot error. At one and three pixels per point the hare submitted
  4,126 and 16,504 figure triangles. The bellwing submitted 5,342 and
  21,368. The full cover portraits took six Metal draw calls each.
* The separate household stream used 2,622 triangles for Stellum,
  5,968 for Claude, 3,332 for Sasha and 2,201 for Andarna. The per-frame
  limit is 8,192. The check requires finite vertices, a single material
  per triangle, removal at the lower quality cap and recovery at High.
* A 475-frame walk test turns through the square with Sasha and Stellum,
  draws the bow and changes view in Options. Sasha remained solid for
  81 third-person frames and 260 first-person frames. A clear view of
  her coat and a fully faded view were both required. All 134 partially
  or fully faded frames left no detached coat. `--field` separately
  takes Reed and Cinder past the camera, through aim and into a sprint.

For the extended real-time route set `MEASURE_ROUTE=companions` when
running `tools/ios/measure-build.sh` with the chosen destination. Use
`python3 tools/ios/journey_report.py <directory> --companions` after
retrieving the completed recording. It checks the vault, keeper, audio,
full tick count, both companions in the field for at least 1,600 ticks,
sprint and moving guard. The default vault recording remains 5,340 ticks.
The longer one replays the homestead pilot, then uses commands from the
touch adapter. Neither substitutes for a UIKit gesture test.

The first 23,434-tick Duo run completed the simulation but exhausted the
36,000-callback capture after 19,721 ticks. The report rejected it.
Measured routes now reserve up to three display callbacks per simulation
tick when needed. The ordinary profile limit remains 36,000. A premature
cutoff in measurement mode reports an error.

The rerun reached all 23,434 ticks. The report checked all 43,125 callbacks,
1,686 vault frames, 741 with the keeper and 5,907 with both companions
in the field. The traveler returned to the field with 79 health.
[See physical display timings](PERFORMANCE.md#walking-with-reed-and-cinder).
The complete Metal host check passed, including the stereo mixer sweep
of 13,776.91 seconds of game audio.

## Second Dawn cover reference

On January 1 UTC the 01:57–02:04 physical replay at `aabd20e0` passed
23,434 of 23,434 ticks with 79 health remaining. The private route used
the same [two companions](#six-animals-and-the-long-walk) and a fresh
isolated card. The profile and final status were retrieved after the
run finished. `journey_report.py --companions` passed and
[`profile.py` separated play from the menus](PERFORMANCE.md#second-dawn-reference-on-the-cover).
The measured executable SHA-256 was
`38925058cca7e83b923cd8cb4b83b325a2f22d3f0ba95552e60ba09f1b0f8844`.
The regular executable was
`e807b91b9a288797ac532b85c7efc5910cc3cbb2d216df5ff172ebd461939d94`.
After checking the paused measurement process and unchanged player
profile twice, the regular signed build was restored in place at 02:04.
All four bank files matched before and after the measurement and again
after the regular installation. Player files and device details stay private.
