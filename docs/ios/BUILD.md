# Build and run on Apple platforms

Use the `ios/duo` checkout. The checked-in Xcode project is generated from
`ios/project.yml`. The minimum deployment target is iOS 17. Development here
uses Apple Silicon, Xcode 27.3 and the iOS 27.3 simulator runtime.

## Setup

Use full Xcode with the iOS platform, a simulator runtime and the Metal
compiler. Install GNU make 4, XcodeGen and Python 3.13. The bootstrap script
sets up Pillow and fetches the two Liberation Bold fonts used by the original
generators. Their license lives in `packaging/FONT-LICENSE`. If the Metal
component is missing, run `xcodebuild -downloadComponent MetalToolchain`.

```sh
git branch --show-current
tools/ios/bootstrap.sh
tools/ios/check.sh
```

The full host check also verifies the [subject index](CANVAS.md#subject-index),
including source symbols, game table links, entrance labels and scoped evidence.

The asset build runs generators with the macOS SDK. Xcode's
`xcrun textureconverter` builds the ASTC mip levels for map art and
portrait ink. The build checks format, dimensions and level sizes before
staging. Use Apple Silicon for the offscreen Metal tests. The build serializes concurrent
Xcode launches using a file lock and stages the manifest and resource bytes
in the ignored `ios/Generated/DawnforgeData` folder. Regenerate after changes
to target membership, build flags or frameworks with
`xcodegen generate --spec ios/project.yml --project ios`.

## Simulator

Choose an available simulator by identifier. Use a dedicated device for UI
tests since Xcode terminates any running copy of this bundle on that simulator.
These commands require no signing account.

```sh
xcrun simctl list devices available
export SIM_UDID="the chosen simulator identifier"
export DESTINATION="platform=iOS Simulator,id=$SIM_UDID"
export CONFIGURATION=Release
tools/ios/build.sh simulator
tools/ios/ui-test.sh
tools/ios/run.sh
```

`tools/ios/test.sh` runs the offline checks and either UI tests when
`SIM_UDID` is set or a Release simulator build otherwise. The UI suite uses
`Dawnforge/UI-Tests` inside the simulator and resets only that directory.
Each method gets independent banks, a replay directory, a validation
directory and a separate control preference key.
Most start with Scout. A cold relaunch sees its own autosaves.
Within one UI test run the preparation script records each ordered
itinerary once. Only recorded input is reused. Each visit replays
from a separate empty directory, writes two new test banks and
checks Continue. The next invocation starts fresh. `testGrowing`,
`testRightGarden` and `testApplePip` use `odyssey`. `testLightInIce`
uses `millrace` so that the traveler reaches the pipe with both lessons.

The adjustment test restores the default layout. For the night post test, the host replays the campaign
up to the Sorting Office table. It writes two banks to a new folder,
loads them from the title screen and checks the action before the
script moves them to `UI-Tests/testNightPost`. The simulator-only selector
chooses this directory for the test and its relaunch. The same readback
check prepares `testCradleHall` from the two-part opening journey.
The pilot stops before pressing the last stone. The UI test must
solve it, fight and save through the actual interface. The same process
prepares a visit to Tuck before the mirror lesson in `millrace`.
Three more visits replay `homestead` for the compass, `potluck` for the
copper pot and `knock` for the glass drum. Each stops just before the
interaction, writes two banks and reopens the visitor from the title.
The tests enter the activity through the normal action prompt.
For `testSailback`, the `sail` pilot frees the flint kid and walks
to the low perch. The visitor must still be waiting to learn the whistle
when loaded. The test earns the reward with a tap, stays, calls again,
looks around on the crossing, lands and returns via the high perch.
For `testRowan` and `testRightRein`, the `ride` pilot earns the
courier whistle in Windmere. Each visitor must load on foot outside
the orchard. The second case switches grips in the layout editor.
`mount_report.py` checks both rides against their own traces.

Run individual journeys with a dedicated simulator selected in the environment.

```sh
tools/ios/ui-test.sh -only-testing:DuoTouchTests/DuoTouchTests/testRowan \
    -only-testing:DuoTouchTests/DuoTouchTests/testRightRein
tools/ios/ui-test.sh -only-testing:DuoTouchTests/DuoTouchTests/testSailback
tools/ios/ui-test.sh -only-testing:DuoTouchTests/DuoTouchTests/testTucksMirrors
tools/ios/ui-test.sh -only-testing:DuoTouchTests/DuoTouchTests/testRiverCompass
tools/ios/ui-test.sh -only-testing:DuoTouchTests/DuoTouchTests/testCopperPot
tools/ios/ui-test.sh -only-testing:DuoTouchTests/DuoTouchTests/testGlassDrum
tools/ios/ui-test.sh -only-testing:DuoTouchTests/DuoTouchTests/testBellMaul
```

The maul check replays `treasures` through Talla’s forge. It writes a
separate test card at the first rock on the Number Nine trail and
requires the real title screen to restore the interaction before the
simulator receives a copy.

The normal app reads `Dawnforge/HollowCrown` under Application Support.
`--df-scout` selects a matching existing slot. It never writes a save.
`SIMCTL_CHILD_DF_AUDIO_SILENT=1` silences simulator output while the mixer
and output queue keep running. Use [PERFORMANCE.md](PERFORMANCE.md) for capture.

Each test launch writes a separate CSV in the disposable test directory.
The UI script preserves these under `build/ios-frames.*`. Run
`python3 tools/ios/audio_report.py <directory> --require-resume` to
check the whole suite again. Omit the last flag for a single journey.
The report checks the generated PCM before simulator output gain is muted.
It cannot establish how the physical speakers sound.

### Output queue checks

Run `tools/ios/check-queue.sh` with Metal and an available Mac
output device for the [queue volume check](VALIDATION.md#returning-from-a-muted-measurement)
and [score continuity](VALIDATION.md#keeping-the-bar-through-a-rebuild).
The tests use real queues and bundled audio. Game volume stays at zero
outside the muted measurement portion of this check.

To exercise repeated background transitions, use a dedicated simulator.
The test opens Settings and returns to the game six times.

```sh
tools/ios/ui-test.sh -only-testing:DuoTouchTests/DuoTouchTests/testAudioTransitions
```

Rerun the report on the printed trace directory with `--min-resumes 6`.
Include `--no-gaps` to fail on an active refill interval beyond the queue
duration. Each resume needs another half second of queued samples and
new nonzero PCM. The report also lists returns during pause. With
event markers present, a device route change alone cannot pass the
resumption check. It needs a resign, activation and a running queue.
The labels group events between recorded frames. The ordering of
labels on one line has no timing significance.

After the queue test, use the same decision code on previous recordings.
An expected count is optional. The command below checks a known clean
file. A UI trace must have its complete header. A partial final row on
exit can be ignored.

```sh
python3 tools/ios/queue_timing.py --expect 0 "$CAPTURE/frames.csv"
```

The [watchdog replay](VALIDATION.md#detecting-a-stalled-queue)
reports where it would request a restart. Earlier files lack the
running flag, so it assumes each start remained active. These results
do not predict output during an actual phone call or route change.

### Reading a refill interval

Use `audio_report.py` for UIKit traces and `journey_report.py` for
journeys. In either case retain the original recording and apply the
strict gap check. For a late refill check the start count and how
quickly another enqueue reached the game. This is time by display
targets, independent of the interval between callback starts.

A recording with `audio_syncs` separates the sum of waits to enter the
serial queue from the work inside each frame's game updates. Zero
calls means there was no handoff on that frame. For the longest
active refill interval, look for a matching `audio_interval_us` on
the next available update. The previous fill includes its mix and
enqueue. Add only the intervening game work. The remaining time can
include dispatch, scheduling, driver pacing, preemption and rounding.
The statistics exclude priming. An interruption or a stop can leave
the final interval without a matching update. Repeat the measurement
if the report says it lacks that handoff.

### Three swords and a cold launch

`tools/ios/ui-test.sh -only-testing:DuoTouchTests/DuoTouchTests/testAllWeapons`
runs the treasure journey, visits the Low Crypt and completes the lamp
story in the same playthrough. The native pilot checks both campaign
end states. The visitor replays that recording to a quiet point in
Owlhold. The simulator test equips the named weapons, exits and
reopens to check that Bodkin and both alternatives are still available.
The script uses disposable storage separate from the player and Scout.

### Four ways back

Run `tools/ios/check.sh --scene` for all four saved approaches,
walks to Dot’s lamp and direct exits. To record a single 240-frame
turn on the host, run `MTL_DEBUG_LAYER=1 tools/ios/pressure.sh poolpath`.
The other visits are `fieldpath`, `snowpath` and `harppath`.
The same command without an argument still records 528 pump frames.
Look for the eye coordinates, heading, pitch and gate coverage
in `check.log` beside the movie. The cover simulator cases are
`testFieldReturn`, `testPoolReturn`, `testCorrieReturn` and
`testHarpReturn`. These launch from separate, earned departures.
Compare the [turns and returns](gallery/README.md#four-ways-back).

### The Spout

Run `MTL_DEBUG_LAYER=1 tools/ios/check-motion.sh --spout` for the
continuous pump, drain, return and tipping pail at 30, 60 and 120 Hz.
For a fixed following angle on an earned route use
`REVIEW_SCENE_ONLY=1 REVIEW_HOLLOW=front tools/ios/motion.sh dotsbook downTheDrain 232 654 60`.
The host also accepts rear, side and left. Omit both variables and use
`tools/ios/motion.sh dotsbook downTheDrain 400 720 60` for the
ordinary play camera.

`MTL_DEBUG_LAYER=1 tools/ios/pressure.sh` saves 528 consecutive frames
at 960 × 660 from the entrance through the first three releases.
The script uses the same ffmpeg and ffprobe as the motion checks.
`tools/ios/check.sh --scene` includes both normal and Frost timing and the
tappable pail. [What to look for](gallery/README.md#the-spout).

### Four hidden finds

Run `MTL_DEBUG_LAYER=1 tools/ios/check-motion.sh --finds`. Dot's full
journey supplies four short clips at each of 30, 60 and 120 Hz.
Keep the default 864 × 594 High profile for comparison. The
[checks](../../tools/ios/find_motion.py) compare common pixels and
camera state, single credit, clock, visible edges and hinge tracks.
`tools/ios/check.sh --scene` also exercises the four finds, inventory
limits, cancellation and return in first and third person. For UIKit
use the four matching test names under [direct taps](#direct-scene-taps).

### Old Harrow

Run `MTL_DEBUG_LAYER=1 tools/ios/check-motion.sh --harrow` at High.
This checks all four rushes and both waves in Dot's fight, wheel travel
from the brass pegs, the first warning, hay cutaway and the last corner
at 30, 60 and 120 Hz. Separately, `tools/ios/check.sh --scene` continues
a traveler earned at the field entrance. Touch steers the second run
into the western stack and checks both wheels throughout the stun.

### The Corrie door

Run `MTL_DEBUG_LAYER=1 tools/ios/check-motion.sh --corrie` for the live
stun on Dot’s route. The check measures the knob and pivot, latch and
prompt, cutaway and return, with matching common frames at 30, 60 and
120 Hz. The independent touch cases below reload earned travelers.
The Draught returns to its nest on load and may approach at a different
time. Keep the successful stun check on the uninterrupted route.
In `tools/ios/check.sh --scene`, a second copy of the earned Corrie
arrival also tries a [late slam](VALIDATION.md#space-after-a-fight).
For the safe-area counts look for `Hollow` rows in the same run.

### Direct scene taps

```sh
MTL_DEBUG_LAYER=1 tools/ios/check.sh --scene
MTL_DEBUG_LAYER=1 tools/ios/check.sh --doors
tools/ios/ui-test.sh \
  -only-testing:DuoTouchTests/DuoTouchTests/testCorrieDoor \
  -only-testing:DuoTouchTests/DuoTouchTests/testLostLunch \
  -only-testing:DuoTouchTests/DuoTouchTests/testWishes \
  -only-testing:DuoTouchTests/DuoTouchTests/testPumpBucket \
  -only-testing:DuoTouchTests/DuoTouchTests/testFrozenPicnic \
  -only-testing:DuoTouchTests/DuoTouchTests/testHarpSeat \
  -only-testing:DuoTouchTests/DuoTouchTests/testRiverChest \
  -only-testing:DuoTouchTests/DuoTouchTests/testSugarDoor \
  -only-testing:DuoTouchTests/DuoTouchTests/testHandInReach \
  -only-testing:DuoTouchTests/DuoTouchTests/testActionInReach \
  -only-testing:DuoTouchTests/DuoTouchTests/testClockDoor \
  -only-testing:DuoTouchTests/DuoTouchTests/testClockExit \
  -only-testing:DuoTouchTests/DuoTouchTests/testTouchVillage \
  -only-testing:DuoTouchTests/DuoTouchTests/testBellBoardByTouch \
  -only-testing:DuoTouchTests/DuoTouchTests/testCradleHall
```

Including `testClockDoor` also runs `tools/ios/layout_report.py --doors`
on the captured traces. Keep the Use press through the exit and the
following tap. A repeat layout of an unchanged grip or loss of a Room
layout on a cottage crossing fails the check.

The host also tests selecting a farther sentinel by identity, changing
back to the near one and opening the Wardens' board. It uses the
ordinary title screen with journey saves generated for each check.

## Replaying journeys through Metal

Run these from the repository root after setup. The first command generates
the real pilot commands, starts an offscreen Metal session and replays every
route. The measurements go into ignored paths under `build/`.

```sh
MTL_DEBUG_LAYER=1 REVIEW_WIDTH=800 REVIEW_HEIGHT=550 ./tools/ios/replay.sh --all
python3 tools/ios/audit.py build/ios-reviews --examples build/review.tsv --strict --reach
python3 tools/ios/gestures.py build/ios-reviews --check
```

For a frame comparison, select named checkpoints and keep each experiment
in its own directory. Omit `REVIEW_MARKS` for all pictures in the named
journeys. The default quality follows the save. Set `REVIEW_QUALITY` to
0, 1, 2 or 3 for a forced preset. Add `REVIEW_INSETS=279,0,0,60` to test
an asymmetric safe area. Values are left, top, right and bottom in
pixels at the specified drawable size. Set `REVIEW_SCALE` to the number of
drawable pixels per point when checking touch sizes. It defaults to one.
For example, `REVIEW_SCALE=3` with that inset and a 2034 × 1398 image
reproduces the Duo cover layout. Set `REVIEW_RIGHT_STICK=1` to reserve
the alternate grip. The `quilt`, `social` and `buttonline`
pilots exercise story cards, questions and both design choices.

For a size check, run a replay with the intended pixel density, then
`python3 tools/ios/audit.py build/ios-reviews --reach --page ROUND_PAGE`.
The replay records the minimum game-space span of a 44-point tap.
The size report can check a single panel or every page, including holds,
list rows and drag regions. Older captures lack this measurement. The
strict replay check separately enforces route coverage, bounds, control
legends and action placement. For a panel with no controls, the host
plays out the remaining timer on a copy and records the actual delay in
`WAIT`. Water Light must advance in at most 80 ticks, and a night-mail
landing in at most 50. Recreate old captures for this check. A raw
`input` diagnostic compares a console key to the actions exposed by a
touch interface. It can include gestures or menu shortcuts.

```sh
REVIEW_WIDTH=2034 REVIEW_HEIGHT=1398 REVIEW_DIR=build/village \
REVIEW_MARKS=bellkeeper,fall ./tools/ios/replay.sh --capture village
```

The tool validates the route name, gives each pilot and replay separate new
card directories and checks positions, areas, pages and final results. It
keeps one renderer alive across the run. Each trace includes rendered strings,
hit boxes, the selected action at a box's center, scene dimensions, draws,
triangles, uploads and shadows. A failed run leaves any previous published
traces alone. Check the exit status before using a directory again.
A full sweep also requires the live touch branches to finish, including
both dry and rainy ferry crossings, all three sewing frames, the night
roads and the two garden previews. Individual capture lists run only
the checks reached by their pilots.

For a host timing comparison, set `REVIEW_BENCH=40` alongside
`--capture`. This records 40 samples per named checkpoint after ten warm-up
frames. Run `python3 tools/ios/benchmark.py build/village` or add
`--reference build/previous` to compare the same routes, ticks and sizes.
Keep other GPU work idle when comparing timings. CPU submission, GPU
timestamps and synchronous wall time refer to the Mac.

To test an individual view for changes at a fixed game tick, use a fresh
capture directory and at least 31 repetitions. The comparison begins on
frame 40, including the ten warm-up frames. Every subsequent BGRA byte
must match. This mode reads back on every frame. Time a separate run
without `REVIEW_STABILITY` for performance results.

```sh
MTL_DEBUG_LAYER=1 REVIEW_STABILITY=1 REVIEW_BENCH=2000 \
  REVIEW_MARKS=goldroad REVIEW_QUALITY=2 REVIEW_WIDTH=864 REVIEW_HEIGHT=594 \
  REVIEW_DIR=build/steady-road ./tools/ios/replay.sh --capture trail
```

For an image check, capture the same named views twice in separate
directories. Set `DF_SEPARATE_SHADOWS=1` on the second host capture to
exercise the single-layer fallback. Compare using the project's Python
environment. The tool checks the page, area, tick and resolution before
reporting differences. Use `--max-changed 0` for a strict equality test.

```sh
.venv-ios/bin/python tools/ios/pixels.py build/layered build/separate
```

### Pose sanitizers

Use a separate Mac replay executable to check the hand and body filters,
canine joints and their callers on real journeys. The normal replay objects stay intact.

```sh
REVIEW_POSE_SANITIZERS=1 REVIEW_WIDTH=864 REVIEW_HEIGHT=594 \
  REVIEW_QUALITY=2 MTL_DEBUG_LAYER=1 DF_METAL_DIAGNOSTICS=1 \
  tools/ios/replay.sh onesong sevenwishes captainsround wardens foundry parade
```

See [scripted poses](VALIDATION.md#scripted-poses) for the affected
translation units and results. Keep instrumented timings separate.

## At the map desk

Run `MTL_DEBUG_LAYER=1 tools/ios/check-motion.sh --guests`. The extended
`stride` route looks in on Hollis at the map desk and then returns
from the bridge to speak to them. The two gestures each have five
fixed cameras and three display rates. Two extra 60 Hz captures check
that the play HUD leaves the pose unchanged. Rerun the analysis with
`python3 tools/ios/guest_motion.py build/motion/check.XXXXX` using
the directory printed at the start. Keep the default High profile and
864 × 594 for the comparisons. The host includes a gesture and a
turn check in `tools/ios/check.sh --field`.

For a single half of the [comparison](gallery/README.md#at-the-map-desk)
use a new motion directory for each capture. Match the first six
settings on both builds.

```sh
export REVIEW_QUALITY=2 REVIEW_WARMUP=30 REVIEW_WIDTH=864 REVIEW_HEIGHT=594
export REVIEW_LOSSLESS=1 REVIEW_SCENE_ONLY=1
REVIEW_GUEST_VIEW=front tools/ios/motion.sh stride byTheMapmaker 236 4 60
REVIEW_GUEST_VIEW=left tools/ios/motion.sh stride greetingHollis 128 90 60
unset REVIEW_QUALITY REVIEW_WARMUP REVIEW_WIDTH REVIEW_HEIGHT REVIEW_LOSSLESS REVIEW_SCENE_ONLY
```

`REVIEW_SCENE_ONLY=1` is optional for host captures. It omits the
last HUD batches during play, wing travel and airborne Kite Sea letters.
Guidance and touch logic still run. Other menus remain visible. Keep
ordinary captures for UI and performance comparisons. Other map desk views are `right`, `back` and `field`.

## Nine front doors

Use the same settings before and after a change. Give the second run
a new directory, then compare the two with the benchmark tool.

```sh
REVIEW_HOUSES=1 REVIEW_SCENE_ONLY=1 REVIEW_BENCH=42 REVIEW_STABILITY=1 \
  REVIEW_WIDTH=1152 REVIEW_HEIGHT=792 REVIEW_QUALITY=2 MTL_DEBUG_LAYER=1 \
  DF_METAL_DIAGNOSTICS=1 REVIEW_DIR=build/doors-first \
  REVIEW_MARKS=leavingTheBell,besideTheRoad tools/ios/replay.sh --capture stride
python3 tools/ios/benchmark.py build/doors-next --reference build/doors-first
```

This keeps the two road pictures and adds 57 views on copies of the
traveler at tick 2,300. Each home has a doorstep, street, elevated,
night and first-person view with the current weapon. Only the last
uses the first-person lens. The cottage adds all six paints with and
without the porch and boxes. These are staged inspection pictures.
The replay still has to finish with its own clock, gear and rewards.
Inspect the actual frames for obstructions. Comparison checks the
lens, time, preset, light, weather, coat, weapon and actor count.
Keep stability checks separate from ordinary play timing.

### Back through the shop

Keep the same width, height, diagnostics and sampling options as above,
then use `--capture opendoors` with
`REVIEW_MARKS=sugarMouse,tallasKitchen,torsRoom,sleepyPaw,lostProperty,clockHouse`.
`REVIEW_HOUSES=1` adds the last live pose before each of twelve crossings.
The run fails if any direction is missing. For a light check use a new
output directory per preset and leave out the marker list.

```sh
for q in 0 1 2 3
do
  REVIEW_WIDTH=1152 REVIEW_HEIGHT=792 REVIEW_QUALITY=$q \
    MTL_DEBUG_LAYER=1 DF_METAL_DIAGNOSTICS=1 REVIEW_DIR=build/return-$q \
    REVIEW_HOUSES=1 REVIEW_SUNLIGHT=1 tools/ios/replay.sh --interiors opendoors || break
  .venv-ios/bin/python tools/ios/rooms.py build/return-$q --quality $q --returns --fields --lamps || break
done
```

Inspect the six room entries, six doors from each side and four hours
per return. The checker uses the final drawable size. Low and Balanced
scale the scene before adding the HUD. The hour changes run on isolated copies. The original journey
must still pass its 28 markers. Use `tools/ios/check.sh --doors` for
first-person and third-person views with the equipped Scout.

### Talla's table

Run [Six hiding places](#six-hiding-places) with fresh cards. For the
matched film, keep a copy of the `opendoors` pilot and its points.
The three extra marks in this pilot are compatible with the earlier
Metal program. Keep each program beside its own `default.metallib`.
Record `breadKitten` with 97 ticks before and nine after, and
`emberfall footbath` with 120 before and 59 after. Use High, 960 × 660,
60 Hz, left grip, third person, normal camera, API validation and
encoder reports. Also repeat `breadKitten` at 30 Hz on the right.
Alternate which build runs first. Check the eye, lens, position,
command tick, pose time and page on every frame before comparing
GPU statistics. Compare the raw output of repeated runs of each build.

### The Sleepy Paw

Run `tools/ios/check.sh --scene` for the baskets, the feather,
the floor sweep and all three cadences. For the two UIKit checks
on the isolated simulator, pass these filters to `tools/ios/ui-test.sh`.

```sh
-only-testing:DuoTouchTests/DuoTouchTests/testBaskets
-only-testing:DuoTouchTests/DuoTouchTests/testFeather
```

To inspect a separate 60 Hz film after the checks, use a private,
new directory. This creates an earned traveler from the campaign.
No phone or personal save is involved. Substitute `nose` for `eye`
for first person. Use `3>/dev/null` without the pipe and command
after it for a run with readback and no encoder.

```sh
set -o pipefail
d=$(mktemp -d build/paw.XXXXXX)
mkdir "$d/route" "$d/frames"
build/adventure "$d/route" opendoors route
build/ios-host/visit nursery "$d/route/route" "$d/card" "$d/guest"
MTL_DEBUG_LAYER=1 DF_METAL_DIAGNOSTICS=1 DF_PROBE_INTERRUPTION=1 \
  DF_PAW_FILM=eye build/ios-host/check "$d/guest" "$d/frames" --scene paw60 \
  3>&1 >"$d/results" 2>&1 | ffmpeg -v error -f rawvideo -pix_fmt bgra \
  -s 960x660 -r 60 -i - -c:v libx264 -pix_fmt yuv420p -crf 16 "$d/play.mp4"
```

Use Bash or turn off zsh multios for the stream. Check for
`PASS feather` in the results. Each invocation needs a fresh card.
`PAW` records frame, pose tick, remaining time, interpolation offset,
draws, triangles, reported KiB and GPU milliseconds. `HUNT` and
`FEET` record paths and joint positions in metres.

### Six hiding places

Use the same checks for **Taste the stew** with `testStew`.
The traveler stops on the earned approach to the bin, turns towards
the pot and saves on a new card. `serve-0` through `serve-2` keep
the three views. `stew` looks back along the ladle in a copy of
the kitchen. Check both sides of the wood for steam and the handle
itself for sharp edges.

Each kitten case is the first eligible pickup on the earned `opendoors`
journey. Use `tools/ios/check.sh --scene` for the seven-layout tests.
On the disposable simulator run `tools/ios/ui-test.sh` with
`-only-testing:DuoTouchTests/DuoTouchTests/testHumbug`. Add a flag
for each of Crumb, Shadow, Upstairs, Button and Cuckoo in place of
Humbug. Each starts with its own copy. Inspect the controls around
the kitten and check that the empty hiding place loses the action.

```sh
REVIEW_WIDTH=960 REVIEW_HEIGHT=660 MTL_DEBUG_LAYER=1 DF_METAL_DIAGNOSTICS=1 \
  tools/ios/check-motion.sh --shelves
REVIEW_RAFTERS=1 REVIEW_QUALITY=2 REVIEW_WIDTH=960 REVIEW_HEIGHT=660 \
  MTL_DEBUG_LAYER=1 DF_METAL_DIAGNOSTICS=1 REVIEW_DIR=build/timber \
  tools/ios/replay.sh --interiors --all
.venv-ios/bin/python tools/ios/rooms.py build/timber --all --quality 2 --fields --lamps
```

Use a fresh output directory per run. The motion check keeps the
walk, reply and first steps afterwards for all six kittens on both
grips at 30, 60 and 120 Hz. Use `breadKitten` to inspect the handoff
from the stew to the bread bin. The second command sweeps a copy of each first visit under
a timber roof. Inspect the first live view separately from the
additional camera positions, which produce measurements only.

### The Sugar Mouse

`tools/ios/check.sh --doors` checks the support and clearance of the
jars, the counter, the cushion and both lighting fields. It retains
`sugar-*.png` in `build/ios-host/gallery`. The first view is from the
door. The other eight use a first-person lens on a copy. Check the
shelf both at noon and by lamplight and look along the counter from
the west. Use [the six returns](#back-through-the-shop) for the live
arrival, exit and four quality settings. Compare the two camera
types separately. Keep the equipment identical within each pair.

### Plants by the door

For a matched review add `REVIEW_FLOWERS=1` to the six-house
`--capture opendoors` command above, with `REVIEW_HOUSES=1` and
`REVIEW_SCENE_ONLY=1`. Two staged views each in rooms 58, 60 and 61
look across and down into the pot. Check the full doorway in the
ordinary return as well. All six extra views use the current time and
outfit from a copy of the tick before leaving.

## From bell to bridge

`stride` starts with the ordinary wolfpack route through the reload and
thirteen-coin payout. The same traveler walks from the bell along the
bridge road with Sunsteel equipped. The iOS input code consumes stick
positions and held actions through `dfInputBuild` during pilot recording.
It checks five speeds from 0.52 through 7.30 m/s, sprint release, both
guarded sidesteps, backing away, two about-turns and a running jump.
At `onTheBank` raise the shield before leaving rest, stop and go in
each direction, then lower it. This adds two markers and 154 ticks.
Neither path sets the traveler's state directly. Both the pilot and the
Metal replay verify the hunt. Keep the route out of the original 181.
This tests game input after touch mapping. Device finger placement and
gesture comfort need separate checks.

Run `MTL_DEBUG_LAYER=1 ./tools/ios/check-motion.sh --stride` for all
four angles at 30, 60 and 120 Hz. Keep each complete replay and its
original marker verification. Reuse the twelve output folders in the
same order with `tools/ios/stride_motion.py` to check existing traces.
The final three front views cover [the shield on the bridge](VALIDATION.md#shield-on-the-bridge).
Pass those folders in rate order to `tools/ios/stride_motion.py --bank`.
It also checks the traveler's bone lengths, knee and elbow changes,
sole drift, support overlap, sprint flight, jump, and sword carry
against the [bell road measurements](VALIDATION.md#weight-on-the-road).

Run `MTL_DEBUG_LAYER=1 tools/ios/check-motion.sh --threads` for the
[cloak and hair comparison](VALIDATION.md#the-mantle-and-knot). Use High
(default) or Ultra. This adds two host cameras, `shoulder` and `profile`,
2.02 m from the traveler, alongside the rear and gameplay views. The
recordings omit the play HUD. Keep the same setting on both sides.
`REVIEW_THREADS=1` extends the walk trace with ends, collar and hem.
Rerun `python3 tools/ios/cloth_motion.py build/motion/check.XXXXX`
with the actual completed directory. For one lossless clip use

```sh
REVIEW_WALK=1 REVIEW_THREADS=1 REVIEW_WALK_VIEW=shoulder REVIEW_SCENE_ONLY=1 \
  REVIEW_WIDTH=864 REVIEW_HEIGHT=594 REVIEW_QUALITY=2 REVIEW_WARMUP=30 \
  REVIEW_LOSSLESS=1 tools/ios/motion.sh stride onTheBank 580 64 60
```

For normal framing leave `REVIEW_WALK_VIEW` unset. With `REVIEW_WALK=1`,
optional `rear`, `right`, `front` or `left` views track the same road
at 2.66 m from the player on the host only. They change the sightline
before projection. `walk.csv` locates each hinge, the end of the shin
and the ankle independently, and samples the bottom rim of the leather
boot at the heel, ball and toe against the actual terrain.

```sh
MTL_DEBUG_LAYER=1 REVIEW_WALK=1 REVIEW_WALK_VIEW=right REVIEW_WARMUP=30 \
  REVIEW_WIDTH=1080 REVIEW_HEIGHT=742 REVIEW_QUALITY=2 \
  ./tools/ios/motion.sh stride leavingTheBell 24 808 60
```

## At the ford and the parade

Use the earned branch of `stride` for the bite. The other two pilots
keep their normal paths. [What the clips cover](VALIDATION.md#at-the-ford-and-the-parade).

```sh
export REVIEW_HOUNDS=play REVIEW_WIDTH=864 REVIEW_HEIGHT=594
export REVIEW_QUALITY=2 REVIEW_WARMUP=30 MTL_DEBUG_LAYER=1
tools/ios/motion.sh stride houndBite 152 150 60
tools/ios/motion.sh foundry hunt 110 76 60
tools/ios/motion.sh parade lane 48 106 60
```

For a fixed angle, use `REVIEW_HOUNDS=profile`, `side`, `front` or
`rear` and set `REVIEW_SCENE_ONLY=1`. The lens follows the encounter
position without rotating with the head. Use the same framing, rate,
warm-up, resolution and quality on each side of a comparison. Unset
both variables to return to the ordinary pilots and HUD.

Run `MTL_DEBUG_LAYER=1 tools/ios/check-motion.sh --hounds` in a
fresh shell for both cameras, all three refresh rates, full contact
and joint tests and the cut through Continue. `REVIEW_POSE_SANITIZERS=1`
also works with the motion commands. The [films](gallery/README.md#the-ford-and-the-winding-key)
use two sets of the same 60 Hz recordings. For example, using matching
profile directories on disk, with a new output path each time,

```sh
python3 tools/ios/paired_motion.py build/bite-review.mp4 --width 576 \
  --shot "$before"/stride-houndBite-60Hz.* "$after"/stride-houndBite-60Hz.* 3382 3579
```

Repeat `--shot` to join more pairs. The endpoints are inclusive.
The tool checks the sample, camera, traveler position, weapon, action
and frame count. Also verify the source build, weather, population,
time of day, quality, HUD and pilot. Those cannot all be inferred from
the CSV. Review the actual pictures before accepting a change.

## Sailback camera

Run `MTL_DEBUG_LAYER=1 tools/ios/check-motion.sh --shepherd`.
It records twelve clips at 30, 60 and 120 Hz. `sailback.csv` tracks
contact, joints, facial movement and the two corners of the mantle.
The markers are `herdSong`, `gather`,
`liftOff` and `rideAlong`. Check the [motion comparison](VALIDATION.md#crossing-the-valley)
and inspect the videos. The cover simulator test also checks the
actual pan, tilt, Center, earned reward and both early arrivals
with `mount_report.py`.

The host makefile reuses Mac game objects where the source has
no iOS-specific behavior. Keep the shared structures identical
for both sets of Mac compiler flags. `layout-ref` and `layout-ios`
compare key sizes and offsets before linking either group into a host
test. If these disagree, correct the declarations. A clean rebuild
alone will still mix incompatible objects.

## Comparing motion at 60 and 120 Hz

Install FFmpeg with `ffmpeg` and `ffprobe` for these optional checks.
The suite includes 30 Hz for the Low Crypt. Use the second command for a
longer crossing with doors, dialogue, the title and a reload. The third
checks four [wolf routes](VALIDATION.md#four-paws). The final command
makes a single clip around a marker.

```sh
MTL_DEBUG_LAYER=1 ./tools/ios/check-motion.sh
MTL_DEBUG_LAYER=1 ./tools/ios/check-motion.sh --passage
MTL_DEBUG_LAYER=1 ./tools/ios/check-motion.sh --wolves
MTL_DEBUG_LAYER=1 ./tools/ios/check-motion.sh --hill
REVIEW_WIDTH=1280 REVIEW_HEIGHT=880 REVIEW_QUALITY=2 \
  ./tools/ios/motion.sh trail goldroad 100 80 120
```

The arguments are route, unique marker, ticks before, ticks starting
at the marker and frames per game second. The game runs at 60 ticks
per second. Each directory in `build/motion` contains a silent MP4,
a measurement CSV, hashes of the original BGRA frames and a replay log.
The 30 Hz recorder advances every simulation tick and draws alternate
ticks, including the first. Use `motion.py --hz30 DIR30 DIR60 DIR120`.
`--crypt` checks the matching enemy rig in `actors.csv`, its attack and
the lights going out on defeat. `--passage` checks the traveler's
visibility, the shadow casters and camera motion throughout ordinary
play in the Low Crypt. Each new scene starts on the new pose. The two
120 Hz samples on that one tick must agree. The raw comparison includes
the cuts, menus and the intervening title at every shared tick.

The comparison suite pairs a cold road arrival with ten continuous
clips covering a walk, rain, a parry, a dodge under a lunging hound,
a turning bow shot, a charged release, the approach to the hearth,
a run through wet Brindlewick, the walk to Yara's skates and a turn
between Izzy and the snowman. Six more pairs cover the Weather Round,
Rime over the islands, night mail, the brass hawk, hail and a loop.
Seven more test skating, a ferry, Cinder's first glide, the teapot,
a leaf run, the winter hoops and the turning model of the Drowned March.
Two display case comparisons check the angle at each sample. The gold band
must reveal the inscription on the original game tick and stop at release.
Three doorway pairs check the first frame and the steps on either side.
Two more clips cover the clock and the shield room.
The wet and icy walks require both ground marks and foot particles.
The snowman comparison uses `--crossing`
to require ordered coverage on both meshes and portrait ink.
The host normally renders 30 preceding ticks where available to
let streamed cells settle. Set `REVIEW_WARMUP=0` to inspect a cold jump, or
`REVIEW_LOSSLESS=1` to encode RGB losslessly for image analysis.
The script checks decoded length and requires the whole journey to finish.

`tools/ios/motion.py` accepts a 60 Hz directory and its 120 Hz partner.
It compares complete source frames, the presentation state, plant and
triangle counts, shadow triangles and total terrain uploads at every
common tick. It also rejects a second country upload in one tick. Use `--continuous` only for uninterrupted movement. It
rejects adjacent RGB repeats and camera steps over 0.32 m per tick
scaled to the sample rate. For rides, `--activity ride` also requires a
continuous pose clock on one page in one area. The `forest tide 65 59`
clip uses `--activity city`. It checks the camera against the 14.15 m
orbit, the automatic reveal and the player's turn at each sample.
The four `--combat` clips measure both wrists
and the neck on each 120 Hz frame and compare all common samples.
They also check that the character turns to the attack heading in time,
that the counter connects and that the bow releases on the right tick.
The `--flight` checks follow the mounted rider's waist, both wingtips
and the flight path. They allow 0.64 m per tick for faster aerial
cameras and check that intermediate world positions lie within
0.05 mm of their expected midpoints. Encoding and readback are
offline. Measure real frame delivery separately.

## Metal recovery checks

Run these separately from other builds and measurements.

```sh
MTL_DEBUG_LAYER=1 DF_METAL_DIAGNOSTICS=1 tools/ios/check.sh --field
MTL_DEBUG_LAYER=1 DF_METAL_DIAGNOSTICS=1 tools/ios/check.sh --scene
```

For a repeated cold entry run
`MTL_DEBUG_LAYER=1 tools/ios/check.sh --cold-flights 4`.
Four rounds launch twelve independent processes. Each uses a fresh
copy of an earned, temporary traveler. The starting scene rotates
between Rime, Hop Hill and the Sorting Office. Per-visit screenshots
and logs go to a new `build/cold-flights.*` directory. On a real
interruption inspect the encoder states and `recovered-*.png` when
available. The script counts failed launches even after a successful
rebuild and exits unsuccessfully if any check failed. Keep these
runs separate from performance timing.

Each field and scene test recreates the full scene and checks game bytes, raw pixels
and allocation behavior across three rebuilds. Set
`DF_PROBE_INTERRUPTION=1` on the test host to attempt recovery after an
actual command failure. This option leaves the check failed and logs
the result before exiting. It never induces memory pressure. Use
`DF_METAL_DIAGNOSTICS` only for diagnosis. Metal's
[encoder reporting](https://developer.apple.com/documentation/metal/mtlcommandbufferdescriptor/erroroptions)
can add overhead. See [the design](ARCHITECTURE.md#aborted-uploads-and-recovery).

### Cold hollow entries

From the repository root, with the iOS asset environment installed,
run each batch by itself. Keep the printed directory from the first
batch as `baseline`. Run the comparison after a relevant change.

```sh
.venv-ios/bin/python tools/ios/cold_entries.py 4 --pair-depth
.venv-ios/bin/python tools/ios/cold_entries.py 8 --pair-depth --baseline "$baseline"
```

Each round opens four fresh Mac processes, twice that with paired depth.
Optionally add `--gap-ms 1500` to space the trials. The script builds
the host and earns four disposable visits via Dot's Book. It rotates
the starting scene and alternates the order of default and private
presentation depth. Find the actual mode, command errors, incomplete
encoders and pixel counts in `report.tsv`. Logs, images, binary hashes
and local arguments stay under `build/cold-entries.*`.

A trial reads the final frame only. After the trials a reference process
per scene reads every frame from the title through tick 14. A second
attempt can supply a missing reference. Every failure still fails the
batch. Any recovered image must match the corresponding reference
at the same page, tick and step. A baseline adds an independent
[64-frame comparison](VALIDATION.md#the-first-submission) between builds.
Keep API validation, encoder reports and the recovery probe on. The
reference process also sets `DF_STARTUP_REPORT` on the audit host.
Do not use these instrumented sessions for phone timing.

### Maps before the hills

Use the [cold entry tool](#cold-hollow-entries). `--travelers` uses
the earned White Spine, Hop Hill, night post and Friends saves.
The default group is the four hollows. Keep separate baseline
folders for each set. Use the checkout's own resources and
unchanged camera, quality and display settings between builds.

```sh
.venv-ios/bin/python tools/ios/cold_entries.py 8 --travelers --profile-start --pair-depth
.venv-ios/bin/python tools/ios/cold_entries.py 2 --travelers --before-title pause --pair-depth
.venv-ios/bin/python tools/ios/cold_entries.py 2 --travelers --before-title rebuild --pair-depth
```

Use `--village` for Orrin, Talla's stew, Crumb and Cuckoo. To
release and recreate the renderer after play frames 1, 9 and
15, each in a fresh process, run

```sh
.venv-ios/bin/python tools/ios/cold_entries.py 1 --village --pair-depth --after-entry 1 9 15
```

Pass all 15 numbers to test every callback. Keep the original
`arrival.png` and compare it with the corresponding frame from a
clean process. The game stays frozen while the host fills any
missing country pages (`resident.png`) and then releases and
restarts Metal (`rebuilt.png`). Both resident views must match
in scene and shadow triangle counts and every BGRA byte.
With no outstanding pages the arrival must match too.
`report.tsv` records pending pages and changed RGB pixels
during refill separately from recovery differences. The last
frame of play must still match the uninterrupted process.

Repeat without `--travelers` or `--village` for the hollows. Pass
`--baseline "$previous"` to compare all 64 reference pictures from
an earlier run of the same set. A bad or missing frame fails
the comparison. Do not reuse a different traveler's title.

* `--before-title` interrupts the upload before the first display
  callback. It either pauses and drops disposable frame resources
  or releases the entire renderer, pauses and rebuilds it. All
  16 images per trial must match an uninterrupted reference.
* `--profile-start` reports elapsed time from Metal initialization
  through the end of the first offscreen frame and the memory
  readings at four boundaries in `startup.tsv`. A process may
  reach its peak between samples. The elapsed values are cumulative.
  The regular trial reads back only the last frame.
* Use `report.tsv` to find all errors, incomplete encoders,
  recovered frames, and the wall-clock start and end of each
  process in nanoseconds. Timing summaries exclude failed or
  mismatched launches. Keep the raw output in the ignored folder.
  Compare pressure events within a launch interval. System logs
  can include other work and must stay private.

## One buffer per tree row

For a storage change that should preserve every tree, use the
[previous host](#the-road-to-gannet) with the additional
`--resident` check. Start with `tools/ios/check.sh --field`.
It now checks the complete rows, offsets, index values and both
size fallbacks as part of `--mesh`.

```sh
.venv-ios/bin/python tools/ios/treeline.py --prior "$prior" --direct --resident --pairs 4
.venv-ios/bin/python tools/ios/treeline.py --prior "$prior" --direct --resident --pairs 4 --layered
```

Each pair must have an identical final image, unchanged camera,
triangle and draw counts throughout, no added upload bytes at
any tick and a smaller peak Metal allocation. To cover first
entry and interrupted loads, keep the earlier full series and
use [the cold-entry comparison](#maps-before-the-hills).

## The road to Gannet

Build the host with `tools/ios/check.sh --field` and run

```sh
build/ios-host/check --mesh
.venv-ios/bin/python tools/ios/treeline.py
.venv-ios/bin/python tools/ios/treeline.py --layered
```

The field check also loads all six outdoor districts in both
replaceable slots for twelve cycles. The host unpacks all the
16-bit indices against their original vertices. To repeat just
that part, pass a fresh private test directory as in
`build/ios-host/check "$(mktemp -d build/packing.XXXXXX)" --districts`.
Each `Packed` line gives cycle, area, source corners, packed
vertices, uploaded vertex bytes, props, ground, landmarks and
packing times in ms. The corner verification follows the packing
timer. The district buffer has 229,376 vertex slots.

The mesh command measures every terrain row including the trunk
pass. It compares the actual vertices of each tree or rock against
the two horizon passes and checks paired leaf edges in the valley
and other outdoor surveys. The other commands include the
[shadow checks](#shadows-at-the-tree-line). They also freeze the
arrival before filling in the nearby pages. A change above 64 in
any RGB channel on at least 0.1% of this frame fails either visit.

For a change to the scenery itself, retain both files from the
previous host **before** recompiling. Use the same generated assets
and pilot. After the new build, run the two timing commands.

```sh
prior=$(mktemp -d build/earlier-grove.XXXXXX)
cp build/ios-host/check build/ios-host/default.metallib "$prior/"
# Switch to the new iOS sources here.
.venv-ios/bin/python tools/ios/treeline.py --prior "$prior" --pairs 6 --direct
.venv-ios/bin/python tools/ios/treeline.py --prior "$prior" --pairs 6 --direct --layered
```

`--prior` uses ordinary bounded shadows on both revisions. The
report requires matching ticks, camera and lens, then counts RGB
changes. Keep the separate full-depth and single-build timing
comparisons when changing the renderer.

## Shadows at the tree line

From the project root with the host and Pillow set up, run

```sh
.venv-ios/bin/python tools/ios/treeline.py
.venv-ios/bin/python tools/ios/treeline.py --layered
.venv-ios/bin/python tools/ios/treeline.py --pairs 4 --direct
.venv-ios/bin/python tools/ios/treeline.py --pairs 4 --direct --layered
```

The first two compare every stored depth sample with and without
bounds. The extra passes, readbacks, 8 or 18 MiB buffer and waits
are for the Mac audit only. The program requires the requested
shadow mode. In `build/treeline.*`, see `build.txt`, the two
`run.log` files and the four photos for each earned save. Compare
`arrival` with `resident` for streaming changes at the same tick.
For motion use `DF_CHECK_TERRAIN_SHADOWS=1 tools/ios/check-motion.sh --hill`
and repeat with `DF_LAYERED_SHADOWS=1 REVIEW_QUALITY=3`.

Run timing separately with the GPU free. `--pairs` alternates
which process goes first. With `--direct` each plays 240 steps
without an intervening photo or forced refill, checks that the
pages have arrived and saves the final view. Without it the timing
covers 60 steps following the resident image. Compare within the
same mode. Inspect `timings.tsv` alongside the per-run median and
P95 printed in the terminal. These are offscreen command times.

## Real-time campaign measurement

Use a dedicated simulator with no other UI test running. The measurement
app uses a separate bundle there. Build one route at a time. Each build
regenerates the reference in `build/DFMeasuredJourney.h`.

```sh
MEASURE_ROUTE=lowcrypt tools/ios/measure-build.sh simulator
tools/ios/measure-sim.sh "$SIM_UDID"
```

For an exact simulator comparison on the road to the Last Watch, run

```sh
MEASURE_ROUTE=watch tools/ios/measure-build.sh simulator
REVIEW_TICK=7161 REVIEW_DISPLAY=1 tools/ios/measure-sim.sh "$SIM_UDID"
```

Choose the active screen from `xcrun simctl io "$SIM_UDID" enumerate`.
Omit `REVIEW_DISPLAY` with a single default. The review runs one
simulation step per callback from the beginning, then drains Metal
and saves the UIKit and game view together as `tick-7161.png` in
the printed result directory. Keep the same starting grip, settings
and screen. Compare the status, final frame and campaign reference
across builds before judging an image. A review stops at **PICTURE**,
keeps the Stop control and is ineligible for timing or audio reports.
Omit `REVIEW_TICK` to measure the complete journey in real time.

Use `vault` for the 5,340-tick Cradle Hall trip, `companions` for
23,434 ticks ending with both companions, or `lowcrypt` for 59,386
ticks through Undertow and back. Allow about 17 minutes for Low Crypt.
Use `MEASURE_ROUTE=wardens` for 24,560 ticks through Owlhold,
Kevin's escort, a visit to Talla and the eastern hunt. Allow seven minutes.
The `--wardens` report checks the den, escort and encounter separately.
The `wolves` column is a bit set of submitted models. Bits 0–4 identify
Dumpling and her pups, bit 5 is Kevin on the road, and bits 6–17
follow the order of the two ash wolves in each den.

Use `MEASURE_ROUTE=sail` to record The Shadow Shepherd from the
opening, with a loop from the reel, one rescue and both crossings.
Allow about 145 seconds plus load time. Check the saved capture with

```sh
python3 tools/ios/journey_report.py "$CAPTURE" --sail --continuous-audio
```

Keep the usual play and Sailback summaries separate. The second
uses page 45 and splits the rescue, ascent and descent. Compare
the shorter Watch groups with the [Mac windows](#limestone-over-the-laurel-stair)
at 7262–7475 and 7795–8444, inclusive. A real-time callback can
submit two views of a tick or skip a view. Compare presentation
intervals within each view and retain counts of reported GPU
and display times. The command table checks the intermediate ticks
even when the display cannot show them all.

Use `MEASURE_ROUTE=underdeep` for [the lamp in Hushwater](VALIDATION.md#the-lamp-in-hushwater).
The 89,672 steps take nearly 25 minutes. Allow time to restore
the regular signed app and compare all private files. With a
complete isolated capture, run

```sh
python3 tools/ios/journey_report.py "$CAPTURE" --underdeep --continuous-audio
python3 tools/ios/test_journey.py --underdeep "$CAPTURE/frames.csv"
```

The first command checks timing and the recorded route. The
second changes one observation at a time in memory to check
the verifier. Retain the original log even on failure. Compare
the two puffs at 84,704–85,327 with the [matched motion study](#a-bit-of-dark-and-a-candle-cap).
The Big Dim splits twice here. For its wave, use the separate
[Jump test](VALIDATION.md#the-big-dims-wave).

Use `MEASURE_ROUTE=watch` for the [Last Watch on foot](VALIDATION.md#eight-inscriptions-and-a-red-flag).
It takes about 11 minutes 10 seconds. The traveler places a
red flag, finds the eight inscriptions, reads two map sheets,
collects six answers, reloads and returns to the bell. Run

```sh
python3 tools/ios/journey_report.py "$CAPTURE" --watch --continuous-audio
```

Check the [four gate windows](#limestone-over-the-laurel-stair)
against Mac replay at the same ticks. Keep submissions, GPU
samples and displayed intervals separate. `DF_MEASURE_WATCH`
adds the flag, map view, discoveries and four readers' counts
to this route only. Use its own command layout for memory
comparisons. As with Sailback, restore the ordinary app after
the measured run and check private files again.

Use `MEASURE_ROUTE=dotsbook` for the 75,022-tick trip from a new
traveler to Dot's four keepsakes in Owlhold. Allow 21 minutes of play.
Run `python3 tools/ios/journey_report.py "$CAPTURE" --dotsbook --continuous-audio`.
Only this build adds `DF_MEASURE_BOOK` and the four extra comparisons
on every tick. The route covers the Briar Edge, Thornwild, all four
hollows, one sung resolution and a successful door stun. Use the frame
groups to distinguish each trip from the long approach.

On timed routes the report lists the three longest gaps above 1.5
requested periods for each refresh and drawable size. Read the frame
and command numbers on both sides. The display target interval, draw time,
GPU duration, drawable wait and delay describe the later submission.
The gap can include unshown work in between. It does not assign a
cause. Comparisons never cross a page, area, refresh, drawable size or
audio restart. The total can include pairs across five-minute window
edges, which the individual windows exclude.

For the [hand caption comparison](PERFORMANCE.md#within-reach), keep
`build/DFMeasuredJourney.h` with each private capture before the next
measurement build. The host writes `DFMeasuredOffers.csv` beside it.
Neither file belongs in Git. To analyze an older recording, preserve
the original header and regenerate the same route with today's host.
The last argument below is the original header from that build.

```sh
python3 tools/ios/journey_report.py "$CAPTURE" --dotsbook --continuous-audio \
    --offers build "$ORIGINAL/DFMeasuredJourney.h"
```

The headers must match byte for byte. The report also checks the
command count and each recorded page and area against the host.
It groups displayed intervals by whether the earlier submission
changed the caption. It separates changes within a visit from the
first submission after changing area in play. That interval starts at
the first shown frame of the new area when the submission has a timestamp.
Keep the gap across the boundary itself out of both visits.
For adjacent long intervals that start away from both changes, the
report lists up to three examples per size and refresh rate. Match
display and GPU records to the original frame and compare [spacing
and delay](PERFORMANCE.md#two-gaps-in-bellbough). Host spacing requires
the same clock target for display time and deadline.
An offer can change between two presentations.
Use the number of measured pairs for rates. Keep the number of
changes separate. A recording lacks evidence for the missing pairs.

For the [grip check](VALIDATION.md#crossing-a-threshold) use a fixed
display and keep the entire trace. Run after the route check. This
works without physical presentation timestamps.

```sh
python3 tools/ios/layout_report.py "$CAPTURE" --dotsbook
```

The route crosses 46 area boundaries in play. Expect one rebuild
on leaving each of the four settled hollows to restore the attacks.
Keep the other 42 layouts. When the last submission in the old area
is the first after dialogue, count that restore separately. The report
also checks every pair of play submissions inside a visit. The only
four changes should follow the 48-tick fades in the four hollows.
Recheck the settlement ticks against the command sequence if the
route changes.

Use `MEASURE_ROUTE=hammer` for a 111,916-tick run (31 min 5 s at
60 ticks per second). The reference starts with a new traveler,
visits Talla, tries and pays for equipment, swaps the spare, and earns
the first clean round in Owlhold. It then uses `YardRun.h` and the
real input adapter to alternate 12 inspections with 12 more clean
rounds before returning to the same reward, save, reload and visit to
Dot. Each result stays up at least one second. No card is preloaded.
Only this reference includes `DF_MEASURE_YARD`. The added fields
increase its executable and trace size. Use the same route when
comparing memory measurements.

```sh
MEASURE_ROUTE=hammer tools/ios/measure-build.sh simulator
tools/ios/measure-sim.sh "$SIM_UDID"
python3 tools/ios/journey_report.py "$CAPTURE" --hammer --continuous-audio
```

The simulator uses muted output. Its timeout is 40 minutes. Read
`CAPTURE` from the printed journey directory. A queue trace there
measures refill continuity. Evaluate listening separately on hardware.

The device checks the original traveler and economy fields on every
tick, plus hammer progress and the spare roll. On workshop ticks it
also checks position, the mechanism, hands, outcome and credit.
Inspect the result cards, the first and last four pairs and both live
activities separately. The per-page interval check excludes other
panels, rate changes and restarts. The ordinary play total excludes
the workshop. Use the separate [touch checks](#under-the-hammer) for
gesture drift and cancellation.

Use `MEASURE_ROUTE=hands` for an earned homestead trip with Reed and
Cinder, a camera change through Settings and practice with three weapons.
Allow about seven minutes. Run `journey_report.py "$CAPTURE" --hands`.
The reference checks camera choice every tick. A separate count records
the actual foreground triangles, including the shield, weapon and arms.
The exercise includes moving guard, sunsteel cuts, quick arrows, a full
draw, staff fire, walking and the return to the field camera. The host
records commands from the input adapter. It cannot measure human aim.

For recordings longer than 18,000 ticks, the report separates successive
five-minute spans of simulation. It groups presentations by requested
rate and drawable size, dropping pairs across page and room changes.
A long interval within one visit still counts. Each line includes
the number above 1.5 display periods. Use the separate device samples
for elapsed time, power and temperature.

Use `MEASURE_ROUTE=stride` for the 3,264-tick wolf contract, five
paces, guard, turn, jump and bridge crossing. The `--stride` report
checks the finished job, paces, weapon, both stops and resumption.
To check a change in size, switch displays while the traveler holds
the shield on the road (ticks 2,689–2,862) or the bridge (3,111–3,232).
Allow for simulator response time. Then run the stricter check.

```sh
python3 tools/ios/journey_report.py "$CAPTURE" --guard-resize
```

This requires a size change with the shield fully up either side.
Check the tick numbers it prints. The opt-in Stop control takes the
disabled Pause position during play. Switch to the ordinary build for
gesture tests. The journeys use recorded commands and compare each
tick against a second C game.

For a physical run, follow the [device precautions](#check-a-local-traveler-backup)
and use the `device-signed` destination. Confirm the paired device,
unlocked and available with no game in progress. Retain a matching normal
signed app, back up and validate every bank, then compare the complete
save directory before and after each in-place install. Never uninstall.
The measurement build requires `DF_PROFILE=1`, `DF_MEASURE_TOKEN` set
to a fresh UUID, and the argument `--df-measure-journey`. Use
`DF_AUDIO_SILENT=1` for a muted run. Keep this distinct from listening
tests. The run writes only to its own `tmp/<UUID>` directory.

Retrieve `status`, `device.csv` and `frames.csv` from that directory
after the run stops. Check the result before changing the installation.

```sh
python3 tools/ios/journey_report.py "$CAPTURE" --crypt
python3 tools/ios/profile.py "$CAPTURE/frames.csv"
```

Add `--continuous-audio` to the journey report to require active
refills inside the queue budget, nonzero output and no observed
enqueue stall longer than one second. Also read the event markers,
including device changes and watchdog restarts. A foreground
interruption invalidates the journey even if the queue later restarts.
New measurement builds sample VM counters once per 60 frames.
A negative reading means unavailable. The crypt report isolates play
at 59,066–59,178 and shows the independent VM samples bracketing
59,046–59,178 when present. Compare raw traces at the same tick ranges
and separate device conditions. Leave the final return free of live copies.

The report reads command array geometry from new measurements.
For the [original longer run](PERFORMANCE.md#a-half-hour-in-the-workshop-campaign)
only, use the arm64 record size of 172 bytes, a 16,384-byte page and
13,664 bytes of the first page available from the start of the array.
These values came from compiling the original command structure for
arm64, the retained binary's `_dfJourney` symbol offset and the observed
16 KiB steps. Do not reuse these numbers for a different executable.
The reader rejects conflicting recorded values.

```sh
python3 tools/ios/journey_report.py "$CAPTURE" --hammer --continuous-audio \
    --reference-layout 172 16384 13664
python3 tools/ios/test_journey.py
```

Use `--companions` for the paired walk. With no flag, the report reads
the recorded route automatically. Interruption, thermal stop and failed
commands invalidate the run. Set `DF_METAL_DIAGNOSTICS=1` for
`measure-sim.sh` to request command encoder status and retain
`simulator.stderr` beside the trace. Keep these diagnostics private
and distinguish such runs from normal timing results. Leave an active player alone. Otherwise
restore the normal signed build in place after verifying the same idle
measurement session, then compare all banks and settings again.
Keep the measurement process ID. A passing measurement now writes a
matching `paused` record next to `status`. **Back to title** removes
it before opening player storage. Recheck both the process and this
file before an in-place update, since a player can resume in the same
process. If the game has closed, verify it stays closed until install.
Keep traces, backups, identifiers and signed apps outside Git.

## Sustained simulator run

To run a longer test on a dedicated simulator, set `SIM_UDID` as above
and use `DF_SESSION_SECONDS=480 ./tools/ios/ui-test.sh`. A nonzero
duration up to 540 seconds selects the fresh journey, repeatedly turns
the camera and jumps in Brindlewick, then exercises the map and saves.
A successful run copies the frame counters to `build/ios-session.*.csv`
and checks the duration, audio sample progression and frame submission.

## Check a local traveler backup

Each traveler record has a variable length up to the 8,192-byte
ceiling in `src/platform/savebounds.h`. Keep the complete directory,
including the separate settings record. Never pad or truncate a bank.
Run `./tools/ios/banks.sh path/to/backup` against a directory containing
`dawn-0-0.save` and any other backed-up traveler banks. The script
works on isolated temporary copies. Each generation has to load and
validate alone. It writes two new generations to a fresh folder, reloads
them, writes another pair and compares their complete encodings. It
also compares the input copy with the original. Empty directories and
unreadable banks fail. Keep personal backups outside version control.
A settings bank belongs to the preferences tests.

## Device build

```sh
CONFIGURATION=Release tools/ios/build.sh device
```

This compiles for the generic iOS device SDK with signing off. An actual install
requires a developer team and an authorized device. Use the existing bundle ID
to keep a traveler's progress accessible. The separate `device-signed` target
accepts `DEVELOPMENT_TEAM`, `IOS_BUNDLE_ID` and `DEVICE_UDID` from the shell.

For a frame trace, set `DF_PROFILE=1` in the process environment on
launch. The trace is `tmp/Dawnforge-frames.csv` inside the app container.
Copy the file before the next profiling launch. Run
`python3 tools/ios/profile.py path/to/Dawnforge-frames.csv`. See
[the measurement guide](PERFORMANCE.md#reproduce) for the timing columns.

An optional display comparison also requires `DF_PROFILE=1`.
Set `DF_METAL_LINK=1` or `DF_METAL_LINK=2` for the respective
[frame latency](https://developer.apple.com/documentation/quartzcore/cametaldisplaylink/preferredframelatency).
The simulator test runner already requests profiling. Repeat this
on a dedicated simulator with the variable unset, then with 1 and 2.

```sh
DF_METAL_LINK=1 tools/ios/ui-test.sh \
  -only-testing:DuoTouchTests/DuoTouchTests/testWeaponsOutsideCottage
```

Pass the printed directory's `trace-*.csv` files to `tools/ios/profile.py`.
A launch without the profiling environment uses the standard display link.

Check that the signed app bundle contains LICENSE, NOTICE, THIRD_PARTY.md
and FONT-LICENSE from this branch. Xcode copies them directly as resources.
The two Liberation faces in the generated game atlas use the license
in `ios/ThirdParty/fonts`.

## Travel shortcuts

Check both grips on a dedicated simulator with

```sh
tools/ios/ui-test.sh \
  -only-testing:DuoTouchTests/DuoTouchTests/testTravelShortcuts \
  -only-testing:DuoTouchTests/DuoTouchTests/testTravelOrientation \
  -only-testing:DuoTouchTests/DuoTouchTests/testThumbLayout
```

Drag off each shortcut towards the stick and check that the room
stays visible. Tap each, return to the room, switch sides and repeat.

## Archery on both grips

For [archery on both grips](VALIDATION.md#drawing-between-shots), run
the host field checks and both UIKit journeys on a dedicated simulator.
Keep the traces. The combat report checks the turn and shot counts.

```sh
MTL_DEBUG_LAYER=1 tools/ios/check.sh --field
tools/ios/ui-test.sh \
  -only-testing:DuoTouchTests/DuoTouchTests/testWeaponsOutsideCottage \
  -only-testing:DuoTouchTests/DuoTouchTests/testSwitchedSides
```

## Repository hygiene

Never commit saves, generated resources, device IDs, provisioning profiles,
DerivedData, signing credentials, fetched fonts or local settings. Two tracked
paths differ only by case (`docs/shots/bellKeeper.png` and `bellkeeper.png`).
On a case-insensitive disk stage explicit paths and leave that existing change
alone. Publish with `git push origin HEAD:refs/heads/ios/duo`.

## Checking shadow passes on a Mac

Run these separately. Each launch replays the earned Owlhold route
through an isolated card. The check verifies the requested path,
shadow resolution, geometry, draws and journey completion. It keeps
failures in the result even if following runs succeed.

```sh
MTL_DEBUG_LAYER=1 tools/ios/check-shadows.sh 6
MTL_DEBUG_LAYER=1 tools/ios/check-shadows.sh --layered 6
```

For an individual host capture use `DF_LAYERED_SHADOWS=1` to request
the device path. `DF_SEPARATE_SHADOWS=1` still takes precedence.
`DF_METAL_DIAGNOSTICS=1` records the selected path and encoder status.
Use `DF_PROBE_INTERRUPTION=1` with the host field check to observe
recovery after a real interruption. See [the results](VALIDATION.md#cold-launches-and-shadow-maps).

## Check mounted movement

Run `MTL_DEBUG_LAYER=1 tools/ios/check-motion.sh --rowan`. The suite
records seven passages on Mac Metal at 30, 60 and 120 Hz. Keep the
default 30 ticks of warm-up for comparison. For an individual take,
run `REVIEW_ROWAN=play REVIEW_QUALITY=2 tools/ios/motion.sh bridle underTheSun 180 170 120`.
Use `side`, `front`, `rear` or `close` instead of `play` and set
`REVIEW_SCENE_ONLY=1` to inspect a pose. Those tracking views can
pass behind scenery. Use the play camera for obstruction checks.
`rowan.csv` contains the actual hoof, leg, rider, tail, bell, rein,
stirrup and cloth transforms alongside `frames.csv`. When changing `sunhart.py`, run the reduced
models too. Use `REVIEW_QUALITY=0 tools/ios/replay.sh wedding listener wild ride crossing bridle sail parade wolfpack hunt`
and repeat with `REVIEW_QUALITY=1`. Compare the per-rig face counts to
the generated models before changing a compact budget.

`bridle` extends the earned `ride` pilot on isolated
cards, then verifies the original ride conditions again after Continue.
These inputs exercise the engine and stick path. Run the separate
`testRowan` and `testRightRein` for UIKit.

## Compiler warnings

Capture a full device build in a private log. A fresh output directory
keeps existing signed products and test runs available.

```sh
umask 077
mkdir -p build
ddir=$(mktemp -d "$PWD/build/diagnostics.XXXXXX")
xcodebuild -project ios/TheHollowCrown.xcodeproj -scheme TheHollowCrown \
  -configuration Release -sdk iphoneos -destination generic/platform=iOS \
  -derivedDataPath "$ddir" CODE_SIGNING_ALLOWED=NO build >"$ddir/build.log" 2>&1 &&
  python3 tools/ios/build_warnings.py "$ddir/build.log" --strict-ios
```

The report separates warning volume from unique sites by path, line,
column and flag. It lists the largest contributors and repeated sites.
It requires a successful build with compiler actions. The optional
`--strict-ios` check also fails on compiler warnings under `ios/`.
Inspect other diagnostics separately. An incremental build does not
exercise unchanged files. Keep raw logs private.

## Dragon controls and flight coverage

Run `MTL_DEBUG_LAYER=1 tools/ios/check.sh --flights` with an idle GPU.
This earns three journeys, opens the Weather Round, Kite Sea and night
run, then checks seven safe areas and both stick sides. Rime also
tests the three letters, address privacy, stale presses, pinning and
an orchard delivery. `testSkyCourier` starts with the mills instead.
`mount_report.py` checks all five stops, the landing and XP through
eleven reading and decision sequences.
For actual UIKit events on a **dedicated simulator**, use

```sh
tools/ios/ui-test.sh -only-testing:DuoTouchTests/DuoTouchTests/testRime \
  -only-testing:DuoTouchTests/DuoTouchTests/testSkyCourier \
  -only-testing:DuoTouchTests/DuoTouchTests/testHopHill \
  -only-testing:DuoTouchTests/DuoTouchTests/testRightWing \
  -only-testing:DuoTouchTests/DuoTouchTests/testNightPost
```

For matched HUD measurements set a fresh output directory in each
build. Use the same marks, pixel size, quality and default zero insets.
Capture once before a HUD change, repeat after, then repeat that build
with `REVIEW_SCENE_ONLY=1`. Keep the three directories separate. Only
compare builds with the same underlying scene and camera. Review the
images alongside the counts.

```sh
export REVIEW_MARKS=wings,profile,hoop,letter,onTopOfAllTheCloud,nobodyToldTheGeese,threadTheNeedle,fiveSqualls,overTheFerry,underTheWing
export REVIEW_WIDTH=1152 REVIEW_HEIGHT=792 REVIEW_QUALITY=2
REVIEW_DIR=build/air-after tools/ios/replay.sh --capture kite crosswinds nightpost
REVIEW_DIR=build/air-clean REVIEW_SCENE_ONLY=1 tools/ios/replay.sh --capture kite crosswinds nightpost
python3 tools/ios/flight_coverage.py build/air-before build/air-after build/air-clean
```

ImageMagick reads the original PNGs. Count each pixel whose RGB differs
from the same clean frame once, even if several layers touched it. The
central area spans the middle 40% of both axes rounded outward. Hit
coverage uses the whole drawable even when panel widths differ. UIKit
and fingers stay outside the Mac measurement. The renderer still emits
all hit regions during a clean capture.

## Checking Rime in flight

Run `MTL_DEBUG_LAYER=1 tools/ios/check-motion.sh --rime` for the High
camera orbit, guided bank, overlapping feather boosts and approach.
Repeat with `REVIEW_QUALITY=0`, `1` or `3` for the other presets. Each
run follows the actual Kite Sea pilot and records twelve silent clips,
four markers at 30, 60 and 120 Hz. `REVIEW_RIME=1` selects the optional
`rime.csv` joint, rider, cloth and pressure trace in `motion.sh`. Use
the same empty review directory per set of clips. Keep the console
failure and partial evidence if any playback or comparison stops.
Compare the [matched views](gallery/README.md#rime-in-flight), then
try the same orbit, climb, letter selection and arrival with the full
HUD, each stick side and both display sizes.

## White Spine and cloud sea

The iOS generator builds `spinewind.bin` and `cloudsea.bin` together
and stages both through `DFArt`. Run `tools/ios/check.sh --flights`
to exercise the wrap and preset changes. For the matched campaign
views run the following with an unused review folder.

```sh
REVIEW_DIR=build/spine-review REVIEW_WIDTH=1152 REVIEW_HEIGHT=792 \
REVIEW_QUALITY=2 REVIEW_SCENE_ONLY=1 REVIEW_BENCH=42 REVIEW_STABILITY=1 \
REVIEW_MARKS=liftOff,wings,profile,saddle,hoop,airborne,aerie,eggs,cold,banking,sails,flag,pears,hearth,fire,seventh,swift,gate \
MTL_DEBUG_LAYER=1 DF_METAL_DIAGNOSTICS=1 tools/ios/replay.sh --capture kite
```

Inspect the whole orbit and descent with `check-motion.sh --rime`
before judging seams. On the device, keep the post visible behind
the HUD and time both the first departure and the first frame back
on the ground.

## A wing over the mills

Run the [flight checks](#dragon-controls-and-flight-coverage) twice
in succession, first with no override and then with
`DF_LAYERED_SHADOWS=1` on a Mac supporting layered rendering. Inspect
the 72 pairs and both map sizes. Use the [White Spine stills](#checking-rime-in-flight)
and the following motion samples from the same commit on each side
of a change. Use separate output directories. Save original logs.

```sh
export REVIEW_WIDTH=864 REVIEW_HEIGHT=594 REVIEW_QUALITY=2 REVIEW_WARMUP=30
export REVIEW_SCENE_ONLY=1 DF_METAL_DIAGNOSTICS=1 MTL_DEBUG_LAYER=1
export REVIEW_DIR=$(mktemp -d "$PWD/build/post.XXXXXX")
tools/ios/motion.sh kite sails 176 78 60
tools/ios/motion.sh kite eggs 178 5 60
tools/ios/motion.sh kite pears 171 34 60
tools/ios/motion.sh kite fire 32 84 60
tools/ios/motion.sh kite gate 215 1 60
```

Group by page before timing. Mail and reply cards interrupt four of
the recordings. Check the [scene-only intervals](PERFORMANCE.md#a-wing-over-the-mills)
against the original trace and review a full uncut flight with the HUD.

To see the replies in place, use the same motion settings and capture
each pair to its own directory. Compare matching ticks and cameras.

```sh
for ink in 0 1
do
    export REVIEW_DIR=$(mktemp -d "build/letters-$ink.XXXXXX")
    export REVIEW_SCENE_ONLY=$ink
    tools/ios/motion.sh kite hatchlings 3 179 60
    tools/ios/motion.sh kite lanterns 3 179 60
done
```

## Limestone over the Laurel Stair

Build the [two host trees](#timing-the-five-approaches) with
`tools/ios/replay.sh sail` and matching generated data. Keep the
previous host binary, library and manifest together. On an idle Mac
run these in sequence from the new tree.

```sh
build/ios-host/check --mesh
python3 tools/ios/flight_benchmark.py --watch "$REFERENCE_TREE"
REVIEW_WIDTH=864 REVIEW_HEIGHT=594 REVIEW_QUALITY=2 tools/ios/check-motion.sh --shepherd
```

At High or Ultra with the cover proportions and at least 864
pixels of width, the shepherd check also decodes seven 60 Hz
frames to check [mist and snow contrast](VALIDATION.md#the-mist-below-the-watch).
Inspect the camera before changing those windows.

For the [walks at the perches](VALIDATION.md#a-clear-path-at-the-perches)
use `python3 tools/ios/flight_benchmark.py --perches "$REFERENCE_TREE"`.
Same route and resolution. Checks the walk to the whistle,
landing and reload above the gate and the return below it.
Only field play at 6790–6928, 7723, 7730–7786 and 8449–8558
contributes GPU times. Inspect the turn back toward the gold
feathers. The mesh check covers both detail levels at both perches.

For [the gate](VALIDATION.md#five-suns-through-the-gate)
use `python3 tools/ios/flight_benchmark.py --gate "$REFERENCE_TREE"`.
This uses the earned `watch` route on foot. Time 6686–6787,
7093–7296, 7909–8294 and 8550–8618 at 2034 × 1398 on High.
Require field play for every sample. Inspect `gateGlass` at
6340 separately for both banners. Look through the arch at
7257 and 7258 on `theWayIn`. The full hall should be in view
on both steps. Run the mesh test for the missing bite.

The [Watch check](VALIDATION.md#the-roots-of-the-watch) also
interpolates the actual distant triangles at every recorded trunk
and boulder. Confirm the valley seam at both detail thresholds.
The mesh check samples the playable grade at each unique point and
compares the packed direction at every shared corner. The benchmark
replays all 8,666 ticks and reads back ticks 7262–7475 and 7795–8444
at 2034 × 1398, High, 60 Hz with the game HUD. Both windows stay
on the flight page. It compares the rider, camera, wing and body
records across four alternating pairs, retaining the [timing report](PERFORMANCE.md#limestone-over-the-laurel-stair).
Review the [film](gallery/README.md#limestone-over-the-laurel-stair)
alongside all three rates from the motion check. Check the road
edge, the ground under the birches and the pass from both sides.

## Timing the five approaches

Use two trusted local builds of the iOS branch with matching game
assets. From each source tree first run `tools/ios/replay.sh kite` to
generate the resources and build the host replay and pilot. The
reference can be an isolated source snapshot. Include the Makefile,
content, src, tests, tools, ios, packaging, licenses and the local
Python environment. Keep both binaries and both shader libraries.
Run from the newer source tree on an idle Mac.

```sh
python3 tools/ios/flight_benchmark.py "$REFERENCE_TREE"
```

Each side receives the same isolated pilot. The script alternates
before/after, after/before, after/before, before/after. It rotates the
order of the five post approaches, reads every frame and omits the
video encoder. It compares the tick, pose, character, camera, equipment,
mount and flight phase across runs. A missing sample, zero GPU time
or different resource manifest fails the comparison. The private
`build/flight-pair.*` directory contains executables, shaders, hashes,
CSV files and logs. `inputs.txt` records the pilot, manifest,
executable and shader hashes before the first pair. `report.txt` is
written only for a complete comparison. On failure preserve the
printed log and directory. Match the failed submission and tick to
the [startup investigation](VALIDATION.md#before-the-descent).
Inspect every pass, including
spikes, alongside the [motion comparison](#a-wing-over-the-mills).

## Reading from the saddle

After `tools/ios/check.sh --flights`, inspect `first-fire-short.png`
and `first-fire-overhead.png` under `build/ios-host/gallery`. Exercise
the sky gesture with `testSkyCourier` on the isolated simulator.
For the full route use the same flight settings as above.

```sh
for clean in 0 1
do
    export REVIEW_DIR=$(mktemp -d "build/first-fire-$clean.XXXXXX")
    export REVIEW_SCENE_ONLY=$clean
    for hz in 60 120
    do
        tools/ios/motion.sh kite lanterns 3 124 "$hz"
        tools/ios/motion.sh kite story 32 141 "$hz"
    done
done
```

Look for the first flash at the center of the sun, the fire breaking
the rim of the bowl and the lanterns catching. Check the fractional
poses in `frames.csv` only during the reveal. Keep standard output and
diagnostics off descriptor 3. In particular use the Bash wrapper to
avoid splitting shell output into the video pipe. It checks the
decoded count, pose rows, source timestamps and complete BGRA packet
sizes before keeping the film.

## Back to the Spine

Run both variants of the flight checks. Inspect the four
`south-gate-*.png` files in `build/ios-host/gallery`. They use a
copied flight and four headings at 951 × 669. To compare the return
with the same earned camera, using the flight settings above, run

```sh
export REVIEW_DIR=$(mktemp -d build/return-flight.XXXXXX)
REVIEW_SCENE_ONLY=1 tools/ios/motion.sh kite gate 270 65 60
```

Keep the orange guide visible until close. Check the cable and
the space below the arch. In the simulator, keep the two landing
buttons in view when dragging the sky. In `testSkyCourier` both must
survive the first lift, followed by Keep flying, a new Land and a
deliberate Return to the pass.

## On the hooks

On a dedicated simulator with its UDID set as described above,
use the earned visits for [the shore](VALIDATION.md#on-the-hooks).

```sh
tools/ios/ui-test.sh \
  -only-testing:DuoTouchTests/DuoTouchTests/testQuietPans \
  -only-testing:DuoTouchTests/DuoTouchTests/testCrystals \
  -only-testing:DuoTouchTests/DuoTouchTests/testLowSong
```

The host check shares a single Underdeep command recording for
`pans`, `crystals`, `hum` and `wave`. Keep each visit's private save
directory separate. To reproduce the [matched views](gallery/README.md#on-the-hooks)
use a fresh capture directory.

```sh
REVIEW_DIR="$(mktemp -d)" REVIEW_WIDTH=1280 REVIEW_HEIGHT=880 \
REVIEW_QUALITY=2 REVIEW_MARKS=caughtIt,quietPans,lakePatch,lowSong,goldEye \
MTL_DEBUG_LAYER=1 tools/ios/replay.sh --capture underdeep
```

## A lamp for three shadows

Run `MTL_DEBUG_LAYER=1 tools/ios/check-motion.sh --shades`
for the two splits, genuine follow-up strikes, visible health
and the text used for accessibility. This uses the same motion
tools as the next section. A fourth 60 Hz pass drops the
Unlit Rooms pose history midway through four hit flashes.
The [check](../../tools/ios/shades_motion.py) compares submitted
poses, health and hit records as well as raw frame hashes, actors
and projectile traces. The extra pass tests a loss of pose
history. Only an actual Metal failure can test driver recovery.

## A bit of dark and a candle cap

Use the same `underdeep` commands and the default High profile.
The two markers cover the walk between the door and the crystals,
then the visit during the Big Dim's second split.

```sh
MTL_DEBUG_LAYER=1 tools/ios/check-motion.sh --unlit
```

The first recording uses the play camera. `unlit_motion.py` compares
the joint positions, planted soles, handle seam, tip at launch,
visible warnings, landing surfaces and common Metal frames at
30, 60 and 120 Hz. The second holds the camera by the right wall
from before the extra dimlings appear through their departure.
`unlit.csv` records submitted actors. An entry can be out of sight
and still contribute to a shadow.

For a single shot use a new folder and a fixed bearing. Choose
`front`, `side`, `left` or `rear` after an encounter ID in this
room. The creature can turn away from the camera. Use
`REVIEW_UNLIT=1` without scene-only for play.

```sh
REVIEW_DIR=build/puff-front REVIEW_WARMUP=30 REVIEW_QUALITY=2 \
REVIEW_WIDTH=1016 REVIEW_HEIGHT=698 REVIEW_UNLIT=76-front REVIEW_SCENE_ONLY=1 \
MTL_DEBUG_LAYER=1 tools/ios/motion.sh underdeep snufferPuff 64 109 60
```

## Millstone imp

Use `MTL_DEBUG_LAYER=1 tools/ios/check-motion.sh --patrol` in a fresh
shell. It now checks both gameplay cameras including shield contact
in the visor. Set `REVIEW_QUALITY=0` for the smaller meshes. For the matched
films use a separate empty folder per view. For example,

```sh
REVIEW_DIR=build/mill-side REVIEW_WARMUP=30 REVIEW_QUALITY=2 \
REVIEW_WIDTH=960 REVIEW_HEIGHT=660 REVIEW_SIGNAL=imp-side REVIEW_SCENE_ONLY=1 \
MTL_DEBUG_LAYER=1 tools/ios/motion.sh hunt parry 180 96 60
```

Use `imp-front`, `imp-left`, `imp-side` or `imp-rear` to track with
a fixed bearing. Set `REVIEW_SIGNAL=play` for the gameplay camera and
add `REVIEW_FIRST_PERSON=1` for the visor. Run each at 30, 60 and
120 Hz in a clean directory, then pass the three recording paths in
that order to `python3 tools/ios/patrol_motion.py parry` for gameplay.
Keep the ninth output stream free of other actor reviews.

## Hostile trails

`MTL_DEBUG_LAYER=1 tools/ios/check-motion.sh --trails` records
`hunt arrow`, `weave visorLash` and `lowcrypt wispSpark` in a clean
folder. It checks each hostile tip and tail, the six release slots
and the return through the title. The first frame sampled at 30 Hz
can be one tick after the actual launch. Inspect the [side view](gallery/README.md#the-trail-at-release)
with `REVIEW_SIGNAL=glass-side` on `hunt arrow 123 128 60`.

## Checking lantern flight

Run `MTL_DEBUG_LAYER=1 tools/ios/check-motion.sh --wings`. Repeat
with `REVIEW_QUALITY=0` and with `REVIEW_POSE_SANITIZERS=1`.
This records `hunt arrow 123 128`, `parade kites 12 227` and
`weave visorLash 61 161` at all three cadences. The extra ticks
after the visor shot include Peal's last warning and complete dissolve.

For the [gallery](gallery/README.md#the-lantern-and-the-kites), use
the [patrol](#millstone-imp) recording dimensions and warmup above.
Set `REVIEW_SIGNAL` to `glass-front`, `peal-side`, `chime-rear` or
any of those subjects with the other two bearings. For normal play
use `REVIEW_SIGNAL=wings` without `REVIEW_SCENE_ONLY`. Keep descriptor
9 free. The separate signal ledger includes joint positions, rendered
mesh sizes, ribbon measurements, charge, release and dissolve.

## A gap in the fir

Use separate clean output directories at `d27921d3` and at the revision
being checked. Generate the assets in each tree and run both recordings
from its root. Keep the full pilot, third-person camera and High profile.

```sh
export REVIEW_WIDTH=960 REVIEW_HEIGHT=660 REVIEW_WARMUP=30 REVIEW_QUALITY=2
export MTL_DEBUG_LAYER=1 DF_METAL_DIAGNOSTICS=1 REVIEW_LOSSLESS=1
export REVIEW_FIRST_PERSON=0 REVIEW_SIGNAL=play
tools/ios/motion.sh hunt parry 180 96 60
tools/ios/motion.sh hunt arrow 123 128 60
```

Use the two printed capture directories for each marker. From the newer
tree, run the following with `old` and `new` set to each pair in turn.

```sh
.venv-ios/bin/python tools/ios/sight_compare.py parry "$old" "$new"
.venv-ios/bin/python tools/ios/sight_compare.py arrow "$old" "$new"
```

The check decodes BGRA, verifies every source frame hash, compares
the camera and all original scene fields except image change and GPU
timings, then examines the area around the projected aim. Review
the film for edge shimmer and trunk visibility. Also run
`tools/ios/check-motion.sh --patrol` and
`tools/ios/check-motion.sh --wings` across 30, 60 and 120 Hz.

## The river chest

Run `MTL_DEBUG_LAYER=1 tools/ios/check.sh --scene` to have the pilot defeat
the imp and reload by the mill. Check cancellation, inventory limits
and the reward. Run `MTL_DEBUG_LAYER=1 tools/ios/check-motion.sh --coffer`
for both gameplay cameras. Keep the even start tick. The first frame of
the reply must show a closed shutter with the reward already committed,
then show the edge rotating around the same axle. To compare with
`e627b9aa`, make the following recording in each checkout.

```sh
REVIEW_WIDTH=960 REVIEW_HEIGHT=660 REVIEW_WARMUP=30 REVIEW_QUALITY=2 \
  REVIEW_SIGNAL=play REVIEW_LOSSLESS=1 tools/ios/motion.sh hunt hoard 197 72 60
```

Only pair frames with identical eyes and pose. Show the new dialogue
view separately.

## Checking alternate gestures

Run the [full sweep](#replaying-journeys-through-metal) in an empty
review directory. The default replay uses a disposable pilot and
disposable card. `tools/ios/PilotTouch.c` records an `EDGE` alongside
each unmatched command or fishing result. `gestures.py` checks the
masks, tapped regions and outcomes and compares all groups to
[the index](pilot-actions.tsv). Omit `--check` for a partial set.
To investigate a changed result, keep the previous trace and run

```sh
python3 tools/ios/gestures.py build/ios-reviews --export build/proposed.tsv
diff -u docs/ios/pilot-actions.tsv build/proposed.tsv
```

Check each change in the app before updating the index. Keep raw
differences in `audit.py`. A different command may be intentional.
`open` includes unsupported actions and cases that need multiple
gestures or another kind of input.

## Under the hammer

Run the [bench checks](#from-the-string) with separate copies of the
`tread` traveler for `yard30`, `yard60`, `yard120` and `tread`.
The first three run the same 320 inspection and 400 fight ticks
through actual touch regions. The last checks pauses, both grips,
two panels at seven sizes and an early shield lift. Use
`DF_TREAD_FILM=1` with descriptor 3 for 960 × 660 BGRA frames at
the named rate. Save stdout separately. Compare the first 18 values
after `TREAD` at equal refresh before comparing motion or timing.
Run `OwlholdFloor` for the cover simulator test.

## From the string

Run `tools/ios/check.sh --scene`. The `hammer` route supplies the
`fitting` visitor at Talla and `tread` at Owlhold. Use separate
copies of the former for `range30`, `range60` and `range120`.
For a film set `DF_RANGE_FILM=1` on the host check and pipe descriptor
3 as 960 × 660 BGRA at that scene's rate. Each two-second trial holds
Shoot for one second. Compare the frame rows prefixed `RANGE` before
comparing the pictures. Run `TallasBench` for the UIKit visit.

## Return to play

The full `tools/ios/check.sh` makes a new copy of the Homestead
traveler as Scout for `--scene returngame`. It tries the old Buy, Sell,
Use, quick item and pantry controls after a row change. Then it tries
fresh commands, leaves a lesson mid-turn and checks the workshop
pages. The workshop modes here isolate layout and exits. The
`hammer` and `odyssey` routes reach the actual yard. The normal
navigation suite also checks the quilt's page turns and sound cues.
Run `CombatGuideAndSupplies` on the cover simulator to test the
return paths with UIKit.

## Glaze and fire

Run `MTL_DEBUG_LAYER=1 DF_METAL_DIAGNOSTICS=1 tools/ios/check.sh`
for both regressions. [Crabs](#a-house-with-legs) includes
`eveningPaint` on the 60 Hz daytime journey. It draws noon and
23:00 on disposable copies at each graphics preset. Look for
`PASS honey glaze`. The cottage check in `sunlight` compares four
powered lamps, an empty list and four lights at zero energy on the
same pose at 23:00. Look for `Cottage lamp test`. The light override
and per-material readback only compile in the offline review build.

## The coast and the pass

The full `tools/ios/check.sh` compares the two terrain paths on the
Apple Silicon host. To keep the evidence, run this from the root and
choose a new directory each time.

```sh
MTL_DEBUG_LAYER=1 DF_PROBE_INTERRUPTION=1 \
  .venv-ios/bin/python tools/ios/terrain.py build/terrain-compare
```

The check expects B5G6R5 on the native Mac. It starts a second process
with the audit-only `DF_EXPAND_TERRAIN=1`. Both runs exercise Kettle,
Watch, Detour and Footprints in order. It checks the first and last
upload state, stability at 15 marks, exact camera, clock, pose and
draw counts on the 14 play views and final RGB differences. For the
[frame series](gallery/README.md#the-coast-and-the-pass), use
`REVIEW_COUNTRY_FRAMES=kettleBank` with the
[residency trace](#a-house-with-legs). This writes one PNG per draw
at the specified tick. Leave this off when collecting timings.
For the old build carry only the per-draw writer over to `ca4fb353`.
The old stability check fails after the images are written.

## A House with Legs

`tools/ios/check.sh --scene` runs the normal `crabs` visit and four
fresh copies. `pots30`, `pots60` and `pots120` step through all offers,
the lamp and reload checks at each display rate. `potsquiet` covers
both comfort settings and quick dismissal. On the isolated cover
simulator run `BorrowedPots` through Back after lighting the lamp.
For a matched movie, first build the host tools and then run

```sh
d=$(mktemp -d "$PWD/build/pots.XXXXXX")
mkdir "$d/pilot" "$d/gallery"
build/adventure "$d/pilot" kettle route
build/ios-host/visit crabs "$d/pilot/route" "$d/verify" "$d/visitor"
set -o pipefail
for film in SHELL LAMP; do
  cp -R "$d/visitor" "$d/$film"
  env DF_METAL_DIAGNOSTICS=1 MTL_DEBUG_LAYER=1 DF_PROBE_INTERRUPTION=1 \
    "DF_${film}_FILM=1" build/ios-host/check "$d/$film" "$d/gallery" \
    --scene pots60 3>&1 >"$d/$film.log" 2>&1 |
    ffmpeg -v error -f rawvideo -pix_fmt bgra -s 960x660 -r 60 -i - \
      -an -c:v libx264 -crf 10 -pix_fmt yuv444p "$d/$film.mp4"
done
```

Use a fresh directory per build. Compare the first five values after
`POTS` or `LIGHT` for every frame. These identify frame, pose tick,
seat, countdown and borrower bits. The rest give draws, triangles,
shadow triangles, Metal allocation in KiB and GPU milliseconds.
`DF_LAMP_NIGHT=1` advances this disposable host copy to 23:00 before
lighting. Keep that series separate. The shore film uses
`tools/ios/motion.sh kettle kettleBank 130 340 60` at High, 960 × 660,
30 warmup frames. On `bafc898d` carry over only the visit recorder,
film and dispatch, omitting checks that require the new rig.

To trace a change during a stationary capture, use a fresh directory
with `REVIEW_RESIDENCY=1 REVIEW_STABILITY=1 REVIEW_BENCH=42`,
`REVIEW_WIDTH=800 REVIEW_HEIGHT=550` and
`REVIEW_MARKS=byTheBells,kettleBank,shellEyes` on
`tools/ios/replay.sh --capture kettle`. The country log prints the
current cell and row counts paired with loads, the current sheet
paired with bytes sent and each backlog. It also prints resident
draws, triangles and shadow triangles. Time another run without
logging. Keep the frame-40 baseline.

## The washing line

Run `tools/ios/check.sh --scene` for touch visits and synthetic
commission checks. The earned visits use
`goodhands` for `cargo`, `washing` and `mistake`, and `captainsround`
for `captain`. Each reopens just before using the board.
`belljobs` and `owljobs` run on separate temporary copies. Use
`WindmillLunch`, `WashingLine`, `AnotherSlip`, `ScoutJournalAndNotices`
and `TouchVillage` on the dedicated simulator.

Record the same slips on both builds with

```sh
REVIEW_DIR=$(mktemp -d "$PWD/build/jobs.XXXXXX") \
  REVIEW_WIDTH=800 REVIEW_HEIGHT=550 REVIEW_BENCH=8 \
  REVIEW_MARKS=whichBasket,thisBasket,goodBasket,whoWasIt,wrongThief,anotherSlip,captainsSlip,afterCopy \
  tools/ios/replay.sh --capture goodhands captainsround notices
```

Use all 181 journeys to check the gesture index. Keep the same
`REVIEW_MARKS` and replace the three route names with `--all` to
limit PNG output while keeping the full set of action probes.

## The back of the crown

`tools/ios/check.sh --scene` includes `crown`, `crabs`, `needle` and
`orchard`. They use earned visits in Odyssey, Kettle and Warmbrick.
Use the isolated UI tests `TurnTheCrown` and `BorrowedPots` for actual
touch delivery on the cover simulator. The separate Mac comparison
uses 96 Metal readbacks. After building the host tools, run

```sh
d=$(mktemp -d "$PWD/build/crown.XXXXXX")
mkdir "$d/pilot" "$d/gallery"
build/adventure "$d/pilot" odyssey route
build/ios-host/visit crown "$d/pilot/route" "$d/verify" "$d/visitor"
MTL_DEBUG_LAYER=1 DF_METAL_DIAGNOSTICS=1 DF_PROBE_INTERRUPTION=1 \
  build/ios-host/check "$d/visitor" "$d/gallery" --scene stroke >"$d/turn.log" 2>&1
```

Run each build with a fresh visitor. Match the sample number, game
tick and pose clock in every `TURN` row. The remaining columns give
the rotation, clue state, draw count, triangles, shadow triangles,
Metal allocation in KiB and reported GPU milliseconds. Compare
the end of the stroke with the old camera input path on `cdc63bcd`
by carrying over just the stroke recorder and its dispatch. The old
build should fail the final mark assertion after writing all frames.

## The Drowned Stage

`MTL_DEBUG_LAYER=1 tools/ios/check.sh --scene` stops the earned
`footlights` recording at the prompt box, red rail and last seat in
separate test cards. Only the branches after reloading use touch.
Keep the other interaction tests in the same run. For the simulator
set `SIM_UDID` as above and run

```sh
tools/ios/ui-test.sh \
  -only-testing:DuoTouchTests/DuoTouchTests/testShutters \
  -only-testing:DuoTouchTests/DuoTouchTests/testStageRules \
  -only-testing:DuoTouchTests/DuoTouchTests/testLastSeat
```

Check the arrows and fixed pipes on the last board, the empty
square of paper and the singer above the choices.

Capture the controller-driven reference views with the regular
iOS renderer in a fresh output directory.

```sh
REVIEW_WIDTH=800 REVIEW_HEIGHT=550 REVIEW_BENCH=12 \
  REVIEW_MARKS=thePromptBox,pairedWheels,twoReversals,followTheWater,flowToTheWheel,fullHead,atTheSource,redAndBlue,howToBrace,keepOneEmpty,theLastToArrive,aBoardInTheWings,houseLightsUp,holdTheNote,aFanOfReeds,stageLeft \
  tools/ios/replay.sh --capture odyssey footlights
```

Use a full `--capture --all` pass for the gesture index. Do not
combine partial traces from different builds.
