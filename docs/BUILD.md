# Building and recording The Hollow Crown

Run these commands in the project root. `./build.sh` builds the **Tekko One ARMv7 game**. See [Tekko instructions](TEKKO.md) for the SDK and [Play on Linux](../README.md#play) for the optional desktop game. The release host uses Linux to generate art, check shared gameplay under sanitizers and render the handheld picture offscreen.

The Linux build reads `LiberationSans-Bold.ttf` and `LiberationSerif-Bold.ttf` from the same directory. If your fonts are elsewhere, point `FONT_DIR` at it. Packaged art and music are built locally. The Linux build needs no handheld SDK.

```sh
./build.sh desktop
./build/crown
```

For a disposable Linux traveler, create a fresh directory with `profile=$(mktemp -d)` and use `./build/crown --data "$profile"`. The normal desktop path comes from [SDL_GetPrefPath in main.c](../src/platform/main.c). Keep personal data outside the repository. See [the Tekko instructions](TEKKO.md#keeping-your-place) for the separate handheld location.

Run `python3 tests/docs.py` after changing the front page, the current release or a relative link. It checks the release label against the changelog and the evidence, reads the story and people counts from the headers, and verifies the archived text.

Use ./build.sh for one target at a time. Its advisory lock covers assets, objects, traces and packaging on a host with flock. Inspect direct make processes too. Direct make bypasses build/.lock. A second file lock coordinates recording generation.

When two builds request recordings, `tools/trace.sh` serializes generation with `flock` on Linux. Each recording and its index are prepared under `build/` and individually renamed into place on that filesystem. On systems without `flock` run one producer at a time. Wait for it to finish before reading a recording with its index.

## Release checks

The damaged-save sweep plays every journey and reads back each good save. Within one worker and one invocation, a later recording can use results from a matching opening. [The runner](../tests/battered.py) checks whole command lines. [The simulator](../tests/battered.c) requires the same tick, save number, bank bytes, attempt count and random state from the very first save. A mismatch fails the check. A failed route cannot supply results. In a release, the fixed eight attempts and the seeded 25 attempts share the clean walk. They keep separate random streams, scratch banks, proofs and totals. Neither trial results nor proofs cross seeds or releases. Standalone checks still run separately. Use `BATTERED_SEPARATE=1 ./build.sh check-battered` to run each independently. [Short comparisons](../tests/prefixes.py) check every result and deliberately break the match.

Use `CHECK_SEED=1611 ./build.sh check-release` once for a release, choosing a new seed for the next one. The [release graph](../tests/release.mk) queues the longest checks early. Make has four jobs, with bounded pools inside the tests. Every run gets its own evidence folder. Look in `check-pictures.log` for completed journeys, `emulate.log` for the ARM tests and `summary.json` for start offsets, durations in seconds and the exit code. Stage times overlap. Wall time starts once the lock is acquired. Keep the first failure and the evidence for any focused reruns. Compare failed commands against the log for each target. Two views can independently catch the same broken line. For a reliability release run the whole schedule on the corrected artifacts.

Run the language, field book and board checks as soon as their inputs exist. After recording, check the reading breaks and the native matrix. All five must pass before the long gameplay and render jobs start. A failure blocks those dependent jobs even with make -k. Other checks still report. A partial run always fails qualification. With valid inputs, ARM gameplay, pictures, flashing and the archive open the long run. ARM sound and capacity remain independent. Standalone `emulate` includes both. [Scheduling tests](../tests/checkplan.py) run the actual dependency graph with fake commands, reject each early group in turn and require each dependent replay once on success.

The native group uses three workers. The ARM and sanitizer groups each have two, with historical migration first in the same bounded queue. One-worker runs keep migration last for diagnosis. A failed case still leaves an independent result for the bank series. See [the runner](../tests/run.sh) and [the qualification record](archive/releases/1.65.md#qualification).

A native recording already plays its journey and checks its result. After a byte-identical relink, dates alone cannot force another run. At the point of reuse, `tests/run.sh --recorded build/adventure` asks `tools/trace.sh --verify` to match the entire set again. A missing index, partial manifest, substituted link or change to the program, roster, recipe or recordings fails without regenerating evidence. Use `RECORD_AGAIN=1 ./build.sh trace` for a fresh recording.

Each named fixture or producer must exit successfully and print its own completion line exactly once. Native still exercises numbered fixtures, extra scenarios and migration. ARM and sanitizer runs cover the entire roster independently. Look for `Long case` in each target log to identify slow journeys. Those whole-second intervals overlap. The migration time includes old travelers, damaged saves and records from newer versions. Use the release summary for elapsed time.

ARM [migration](../tests/migration.py) keeps one emulator and one static world per repeated damaged-bank series. Every request forks **before** opening the save directory. The parent holds no player data or bank lock. Python waits for a numbered success after child exit before changing either bank. The worker must finish cleanly. Fresh folders, actual recoveries, migrations, native and sanitizer checks still launch separately. To compare after changes to world initialization, input grouping or storage, use the same built program and SDK environment with and without `--separate` in `python3 tests/migration.py --separate qemu-arm-static -L "$ARM_ROOT" build/arm-test`. Compare every input and resulting bank, including absent banks. Keep that comparison outside routine qualification.

The [plan comparison](../tests/release.py) expands the release and independent checks without running them. Each entire recording gets one verified [480-wide playback](../tests/presentation.py) with the [joint observer](../tests/jerks.c) attached. That single run supplies the requested views, frame counts, save timings, geometry and optimized half of visibility. Missing reports, extra replays and alternate widths fail. The full-scene reference and small camera shifts for flashing measure different things and run separately.

For the ARM and sanitizer matrices [one itinerary](../tests/itinerary.inc) identifies exact shared calls. Separate processes still run each runtime. A worker can start a common journey once, [fork at the split](../tests/itinerary.c) and copy every regular file including both banks to a fresh private directory. Children run one at a time inside that worker. Every destination owes its own named completion. A failed exit, missing result, extra result or duplicate fails the group. Nothing crosses invocations. Keep different calls, arguments, starting states, times and seeds separate.

When changing these routes, schedules or state, compare against independent runs. `./build.sh check-branches` checks every joined journey on the host. For the ARM comparison run `./build.sh build/arm-branch-proof` then `BRANCH=tern python3 tests/branches.py qemu-arm-static -L "$ARM_ROOT" build/arm-branch-proof` with the same sysroot. Omit the selector for all families. [The comparison](../tests/branches.py) checks commands, simulation, the save pairs at every write and terminal results. Use `bash tests/run.sh --separate build/sanitize` to diagnose in isolation. Recordings always play each full route from the beginning. A similar view, actor or destination carries no implication of shared state.

Only the hidden reference and flashing tools use `PICTURE_REVIEW`. Between requested views they advance the game, scenery, terrain selection, character poses and direction arrows without drawing unused pictures. Flash checks still render each sample and its confirmation views. `check-sharing` compares sampled pixels with full playback using `CROWN_ALL_DRAWS=1`. Run it again when a draw changes state used by a later frame.

For each frame the flash test lets the ordinary terrain streamer request its next upload. Keep those same rows resident across the stability check and the four nudges. The next live frame can advance the queue. [Old Marmalade](archive/releases/1.86.md#a-flag-over-old-marmalade) must include both a loading skyline and the settled one. If journey timing changes, find the same arrival in the new recording and check that the two samples still straddle the uploads.

The [unseen mesh filter](../tests/unseen.c) only skips immediate model packing inside a disposable scene. A retained mesh miss resumes normal packing for the rest of the frame. Keep `drawModel` free of side effects beyond emitting vertices, or revise this shortcut. The paired test requires zero omissions on direct playback, real omissions on both probes and equality of images and flash panels. The [motion check](../tests/jerks.c) visits all poses, takes the square root of the largest squared distance once, rolls back each changed tally on a camera cut and fails if a crowd exceeds its buffers.

[Backface generation](../tools/backs.c) stops a visibility test as soon as the final threshold is certain. Keep the open sheet, winding, degenerate and invalid cases in [geometry qualification](../tests/backfaces.py). Compare generated headers byte for byte after a change to sampling, the rays or the triangle order.

When carrying a sharing result into a release, fingerprint its actual inputs at the end of that run. Compare the recording receipt, generator, `build/direct`, `build/observed`, `build/fullview` and `build/twice` against the corresponding final artifacts. The standalone `build/jerks` links separately for pictures. Record it after that build. An older copy can legitimately change before the pictures run. Repeat a comparison if its inputs changed and keep any failed check in the evidence.

For a long recording, build the four comparison programs as for check-sharing. To inspect a few named views on a full journey, run **python3 tests/same.py odyssey --views lateBalance glassPetals rootsAndGlass**. The names come from the point sheet. A selection must name one route and 1–512 distinct known views. The command reports the fraction sampled. No views argument means the entire picture list must fit. Compare every frame’s commands, state and geometry even between saved pictures.

Use `./build.sh check-sharing` after changes to shared playback, simulation or rendering. [Compare](../tests/same.py) a small sample directly and with observation on fresh synthetic profiles. Check the commands, clock, poses, sound cues, wildlife seeds, story, banks, geometry and pixels. This deliberate comparison stays outside the regular release. The Tekko normally draws a 480×360 world under a 640×480 interface. Use `./build.sh check-presets` for changes affecting other handheld settings. It includes the previous mixed-width galleries and bell sightlines at 320, 400 and 640 wide. `WIDTHS="320 400 480 640" ./build.sh benchmark` explicitly compares all four.

[Compiler recipes](../tools/compile.mk) own the object dependencies. A change to the [release schedule](../tests/release.mk) alone leaves existing objects current. Changing compiler options in the recipe or changing the local SDK configuration rebuilds them. Use a fresh build directory after changing external toolchains or environment flags.

Use `./build.sh check-presentation` to isolate the full player and visibility sweep. `./build.sh check-flashes`, `check-jerks`, `check-mash`, `check-battered` and `check-nosy` isolate the other long jobs. Standalone `check-jerks` still follows the whole roster. For release images and movement results read `check-pictures.log`. See [release evidence](VALIDATION.md#how-to-check-a-release) for the remaining steps.

All named [controller routes](../tests/routes.txt), the two-part adventure and the visor camera variant ship with the standalone validation build. Run `ROUTE=score WIDTHS=480 ./build.sh benchmark` for the record hunt, or `ROUTE=market ./build.sh capture` for trading and cooking. Use `ROUTE=kettle ./build.sh capture` for a trip to the salt pools from a fresh slot. This makes `build/kettle.mp4` with the game's audio, plus reading time while the game is paused. `python3 tools/tour.py --route kettle --out build/kettle` exports the named moments at 640×480.

```sh
./build.sh headless      # build the simulation test runner
./build.sh test          # native, sanitizer, virtual pad and image checks
./build.sh check-routes  # render and verify every packaged command trace
./build.sh debug         # build/debug with ASan + UBSan
./build.sh benchmark     # Tekko default width, CSV under build/run.*
./build.sh check-visibility  # compare to full terrain submission
./build.sh check-map     # extended navigation sample at riding width
# Optionally log endpoints, metres, turns, peak A* visits and CPU microseconds.
# Choose an unused filename. The logger refuses to overwrite an existing file.
MAP_REPORT=build/walks.csv ./build.sh check-map
python3 tools/tour.py --route decorator --out build/decorator
ROUTE=decorator ./build.sh capture  # build/decorator.mp4, a new traveler earns the cottage
python3 tools/tour.py --route tern --out build/tern
ROUTE=tern ./build.sh capture  # build/tern.mp4, from the village to tea in Saltwake
python3 tools/tour.py --route flags --out build/flags
ROUTE=flags ./build.sh capture
# Walk both sides of the Last Watch, share the clue at Saltwake, return home.
ROUTE=watch ./build.sh capture
# Sketch the four wild subjects, visit Ivi, study a hound without fighting.
ROUTE=leaves ./build.sh benchmark
ROUTE=leaves ./build.sh capture
python3 tests/folio.py
# Compare the wildlife columns of any set of desktop or device traces.
python3 tools/census.py build/run.XXXXXX/480.csv   # use the printed run directory

# Prove the prints, check actual alpha in the round lamps and follow a notice.
SDL_VIDEODRIVER=offscreen build/crown --proof-book --hidden
python3 tools/tour.py --route notices --out build/bell-board pinnedNotes easternLead leadMap goalZoom
ROUTE=notices ./build.sh capture
ROUTE=lamps ./build.sh capture
python3 tools/tour.py --route lamps --out build/tor drawFirst owlPattern oneReady gooseKept
# Walk to the great hall from the first lane and try all four rooms.
ROUTE=refusal ./build.sh capture
python3 tools/tour.py --route refusal --out build/watch-rooms emptyHall wax boots smithFalls twoGuests doorway
ROUTE=refusal bash tools/record.sh
# A fresh traveler solves both houses, reopens the post and tries Vesper without a weapon.
python3 tools/tour.py --route orbits --out build/upper firstSky pocketChart windward herRider
python3 tools/tour.py --route vesper --out build/lower vesper mirrorPlan sunFan returnedRay lowWave wingsInCourt
ROUTE=vesper ./build.sh capture
ROUTE=vesper WIDTHS=480 ./build.sh benchmark
# Fresh traveler, two ways into the market and back home.
python3 tools/tour.py --route amber --out build/underfair chalkBeetle heelPrint marketStairs lastBundle twoLamps
python3 tools/tour.py --route barge --out build/other-door lockedHatch firstHome
ROUTE=amber ./build.sh capture
ROUTE=amber WIDTHS=480 ./build.sh benchmark
# Business and bedding each include the rescue.
python3 tools/tour.py --route merchant --out build/partners emptyBooks firstRun fishOrder ourStall ourShare storefront
python3 tools/tour.py --route basket --out build/beetle bedNotice lenNest sweetDreams
ROUTE=merchant ./build.sh capture
ROUTE=merchant WIDTHS=480 ./build.sh benchmark
python3 tools/tour.py --route listener --out build/hollow antlerLight underBough oneWinter groveChart whitePage leafBack mudTrail
ROUTE=listener WIDTHS=480 ./build.sh benchmark
ROUTE=listener bash tools/record.sh
# Take the unarmed route to the Night Printer, then check the armed return.
python3 tools/tour.py --route nightprint --out build/printer
# Act IV from the board and from Joss's quilt square, in opposite orders.
python3 tools/tour.py --route knock --out build/exchange copperRoad fourDoors glassHint falseReceipt twoCircuits silkDoor returnCut
python3 tools/tour.py --route tideletter --out build/boatworks keel elevenSteps threeLow blueCup hotMeal roundTripMap
ROUTE=knock WIDTHS=480 ./build.sh benchmark
ROUTE=knock ./build.sh capture
# Owlhold, the three lamp maps, the great lamp and Dumpling's rounds.
python3 tools/tour.py --route owlhold --out build/owlhold-tour oneLamp dumpling longHall longGold blueBlink fourPotatoes wolfSits
# The March, a rope board, the slate, Sedge, the bell, the cup after dark and Dot's round.
python3 tools/tour.py --route march --out build/march-tour marchFirst rowLast blinkSlate sedge greatBell bellCut cupGlow lampOne
python3 tools/tour.py --route footprints --out build/road-tour prints whoStood owlLens mothLens otterLens ottersCut
python3 tools/tour.py --route wardens --out build/warden-tour wardenWork kevinWalks eastWolf
python3 tools/tour.py --route keeper --out build/choir-tour choirFirst smallCup fiveBells waterLight bothAreKind smallProudBell keeperCut
python3 tools/tour.py --route riverjobs --out build/river-tour riverWork spoonFollows riverThanks
python3 tools/tour.py --route lowcrypt --out build/crypt-tour lowDoor safeLamp sentinelSwing wispSpark anchorSwing cryptMap
python3 tools/tour.py --route briar --out build/briar-tour frozenTub sevenStones redSign lampPost rakeSwing slowPuff bigArms briarMap
python3 tools/tour.py --route thorncourt --out build/thorn-tour thistle rattleRun twoPuffs longRake threeTicks kingRuns roseArch wildMap
python3 tools/tour.py --route roadhouse --out build/inn-tour forSale hettie areYouSure biscuit bram ledger fullHouse cellarLine lidThrow ourInn innOnMap
python3 tools/tour.py --route emberfall --out build/ember-tour warmDoor emberfall bellows forgeLit twoCarts levelBridge breathingWall slowPull extraStool nubsSign workLine colossus bigSitDown
python3 tools/tour.py --route underdeep --out build/deep-tour knittedLid hushwater quietPans darkLake firstGlow lakePatch blueLake letterRack thePillow lowSong goldEye newGap smallSign unlitLine bigDim smallDim
python3 tools/tour.py --route glasscoast --out build/coast-tour glassCoast marram uncleBoom patientGull tideTurning lowTide tideCaves doorRaft kingsRest observatory turnedMirror sixChairs lookSign lookLine tallMirror calmMirror
python3 tools/tour.py --route kingsrest --out build/city-tour kingsRestQuay posy warmPipe cityClock palaceHall readForty theVoice bigRing sunComesIn emptyThrone stripeOfSun armorySign armoryLine emptyArmor offDuty
python3 tools/tour.py --route meeting --out build/meeting-tour rimeOnTheQuay sedgeInTown yaraInTown everybodyFits hollowKing itsWarm sunStore daylightInTheSquare untiedRope finaleDawn chairsOutside badWinter snowdrops
python3 tools/tour.py --route anotherdawn --out build/again-tour finishedTravels whatComesAlong setOff sameFace littleLight rememberThis lightsSoFar windmereLight
# The 45-story route includes the five lines, stag, projector, a call to the March, the night road and the bell.
python3 tools/tour.py --route odyssey --out build/late-book heronCut pennyCut stagCut pressCut returnCut allThirtySeven allThirtyEight allThirtyNine allForty insideTheRim orrinMark
python3 tools/tour.py --route odyssey --out build/return allThirtyOne allThirtyTwo allThirtyThree glowFromIris fullCompany theCompany mist twoCopies heronTailor
ROUTE=sail ./build.sh capture    # The Shadow Shepherd and two flights
CPU_LIST=0,2 ./build.sh endurance  # 12 circuits, sanitized simulation + desktop GPU
python3 tools/views.py   # capture menus and arrival under build/views
./build.sh tour          # named scenes and contact sheet in build/tour
python3 tools/tour.py --route bellcut --out build/bellcut
ROUTE=bellcut ./build.sh capture
ROUTE=line ./build.sh capture
python3 tools/tour.py --route hedges --out build/hedges
python3 tools/tour.py --route wedding --out build/wedding
ROUTE=pasture ./build.sh capture   # The return to Gannet, with time to read
ROUTE=wedding ./build.sh capture
python3 tools/tour.py --route odyssey --out build/odyssey lightInGold engraving sevenNames
ROUTE=odyssey WIDTHS=480 ./build.sh benchmark
python3 tools/tour.py --route naturalist --out build/naturalist barley flint locket paperOwl window
ROUTE=naturalist ./build.sh capture
python3 tools/tour.py --route detour --out build/detour orchardArch summitArch bellArch fallsArch wickArch
python3 tools/tour.py --route homestead --out build/homestead paperSun riverLights classOfSeven
ROUTE=homestead ./build.sh capture  # from the mill to a decorated cottage
python3 tools/tour.py --route livingday --out build/town bridgePatrol people fieldStudy dusk
python3 tools/tour.py --route village --out build/village
python3 tools/lines.py --out build/lines
python3 tools/tour.py --route quilt --out build/quilt
ROUTE=quilt ./build.sh capture
python3 tools/tour.py --route lark --out build/lark
ROUTE=lark ./build.sh capture
python3 tools/tour.py --route visitors --out build/visitors
ROUTE=visitors ./build.sh capture
python3 tools/tour.py --route lamp --out build/lamp
python3 tools/tour.py --route hunt --out build/hunt
python3 tools/tour.py --route score --out build/song
python3 tools/tour.py --route roads --out build/roads
python3 tools/tour.py --route ride --out build/ride
python3 tools/tour.py --route wild --out build/wild
python3 tools/tour.py --route river --out build/river
python3 tools/looks.py --trims --out build/threads
# For an art change, capture the first set before the edit and retain the same commands.
python3 tools/castbook.py --out build/before
# After rebuilding, compare every marked frame or name specific groups.
python3 tools/castbook.py --out build/after --before build/before
# corral follows a post road restart with a walk, trot, gallop, jump and reversal.
# quarry puts the traveler at Glass Ford before drawing the staff.
python3 tools/castbook.py --out build/hooves ride corral wedding wild pasture quarry parade
# Follow both wings through a bank, greet Reed and fly down to the empty shell.
python3 tools/castbook.py --out build/wings kite lake pinions steadyflight lamp eggshell alight hightower score
# Rowan from behind, Reed in profile, every stage of furnishing and the inn rug.
python3 tools/castbook.py --out build/footfalls corral haunch burrow sidelong decor cottage kitchen
# Supply a saved earlier desktop binary for the left half. Each must verify the same trip.
CROWN_BEFORE=build/archive/crown060 ROUTE=village ./build.sh capture
CROWN_BEFORE=build/archive/crown062 ROUTE=kite ./build.sh capture
python3 tools/looks.py --close
python3 tools/looks.py --field --reverse --width 320
python3 tools/outfits.py --style 3 --coat 1 --width 320
python3 tools/moves.py pack cut sun draw cast slip mend wheel weave guard
python3 tools/tour.py --route weave --out build/weave
python3 tools/tour.py --route forest --out build/forest
python3 tools/tour.py --route glide --out build/glide
python3 tools/tour.py --route kestrel --out build/kestrel
python3 tools/footwork.py swoop --first --out build/swoop
python3 tools/branches.py --width 320
python3 tools/footwork.py weave --first --width 320
python3 tools/footwork.py kindle --first
ROUTE=weave ./build.sh capture
python3 tools/footwork.py wheel --width 320 --first
python3 tools/footwork.py reverse --direction 90 --out build/footwork-reverse
python3 tools/footwork.py chain --width 320
python3 tools/footwork.py switch --angle 180
python3 tools/footwork.py quick --first
python3 tools/footwork.py cancel
python3 tools/footwork.py wall --first --direction 180 --angle 180
python3 tools/visor.py --width 320
ROUTE=visor WIDTHS=480 SYNC_GPU=1 ./build.sh benchmark
python3 tools/footwork.py hop --angle 90 --direction 0 --weapon 1 --out build/leap
python3 tools/tour.py --route snow --out build/snow
python3 tools/tour.py --route kite --out build/kite
python3 tools/tour.py --route trail --out build/trail
python3 tools/footwork.py sight --first --weapon 1 --width 320
python3 tools/moves.py sight
ROUTE=trail WIDTHS=480 SYNC_GPU=1 ./build.sh benchmark
ROUTE=trail ./build.sh capture
python3 tools/tour.py --route unmarked --out build/unmarked sightReed sightWheel wren
python3 tools/tour.py --route mill --out build/mill
python3 tools/tour.py --route school --out build/school
python3 tools/reel.py trail build/shots.mp4 sunstring,54,108 windstring,54,118 eaststring,46,126
ROUTE=kite WIDTHS=480 SYNC_GPU=1 ./build.sh benchmark
python3 tools/tour.py --route spar --out build/spar
python3 tools/tour.py --route foundry --out build/foundry
python3 tools/footwork.py swing --weapon 3 --width 320
python3 tools/footwork.py toll --weapon 3 --first --out build/toll
ROUTE=foundry WIDTHS=480 SYNC_GPU=1 ./build.sh benchmark
python3 tools/tour.py --route parade --out build/parade
ROUTE=parade WIDTHS=480 SYNC_GPU=1 ./build.sh benchmark
python3 tools/tour.py --route inscribe --out build/inscribe
ROUTE=inscribe WIDTHS=480 SYNC_GPU=1 ./build.sh benchmark
ROUTE=spar WIDTHS=480 SYNC_GPU=1 ./build.sh benchmark
ROUTE=snow WIDTHS=480 ./build.sh benchmark
ROUTE=ridge ./build.sh capture      # Wick's route and the glide
ROUTE=crossing WIDTHS=480 ./build.sh benchmark  # Rowan, boundary saves, arrow and dive
ROUTE=longroad ./build.sh capture  # uninterrupted circuit with sound
./build.sh capture       # build/First-Light.mp4, requires FFmpeg and libx264
ROUTE=river ./build.sh capture  # 640x480 with the same mix as the game
./build.sh music         # 15 pieces in build/score.wav with FFmpeg
./build.sh package       # build/First-Light.tar.gz with the ARM SDK configured
./build.sh emulate       # QEMU functional checks with the ARM sysroot
```

Music changes with the area, time of day and nearby threats. Settings has master, music and effects levels. Set the master to zero to mute. Pip's lesson quiets the score so you can hear each chime.

Use F12 for a desktop BMP. For a paced desktop run use `./build/crown --tekko --width 480` or `--half`. The default game width is 480. Pick 320, 400, 480 or 640 in Settings. For a bounded benchmark try `CPU_LIST=0,1 WIDTHS=480 PACE=--tekko ./build.sh benchmark`. Use `SYNC_GPU=1` for benchmarks that wait for GPU completion after each frame. This reports the wait separately and includes it in draw time. The optional VM_KIB limit constrains virtual address space, which desktop GPU drivers can reserve in large amounts. It is not an RSS limit or a CPU emulator.

On a recording miss, [trace.sh](../tools/trace.sh) gives each synthetic traveler a private directory under `TMPDIR` (usually `/tmp`). Save and reload still go through normal storage. Each finished trace and index travels to a staging folder under `build`. Publish by rename with the verified set stamp last. For storage timings use the intended filesystem. A RAM-backed recording run measures controller generation only.

To retain a few PNGs from the normal 480-wide run, set `CROWN_KEEP_SHOTS="pail/meetJemima odyssey/readTheRut" ./build.sh check-release`. Choose names already sampled by the presentation and visibility checks. See the pictures log for a fresh `build/stills.*` directory. An unknown or unobserved view fails the request. These files are for visual review only. No later check takes them as input.

Before a long release, you can check a selection against the full-geometry comparisons. After `make trace`, run `python3 tests/visibility.py --review pail/marketTurn march/cupGlow`. It prints the frame for each name. A marker can exist in a recording and still be absent from the pictures. This quick check covers the comparison set only. Additional gallery frames in [graphics.py](../tests/graphics.py) remain eligible. The actual replay still has to produce every requested picture.

Build the ARM capacity inputs alongside the ARM test program. Keep the group near the front of the worker queue after package verification. It can overlap independent groups. Check the printed start offsets alongside total wall time. [The plan test](../tests/checkplan.py) protects this order and the independent coverage. A failed save during a button walk fails that walk immediately. Keep the seed, first tick, last good banks and input recording for reproduction.

### Save checks on common roads

The [save tests](../tests/save_matrix.py) group long identical openings **within each runtime**. The [runner](../tests/save_matrix.c) checks complete command lines again. At each split it copies both live and comparison directories, including earlier banks. Each ending needs its own journal, slot rotation, exact tick count and result. Warmbrick’s equipment tests and Odyssey’s capacity work start separately. A failed branch fails the test.

After changes to playback, state ownership or the comparison itself, run `./build.sh compare-save-openings` and `./build.sh compare-arm-save-openings`. These extra audits compare every eligible branch against direct replay. Check every saved pair, final bank bytes, journal reports and ending. Use `--separate` before the runner in the [matrix command](../tests/capacity.mk) to diagnose one route. Keep differential work outside routine releases. [Plan tests](../tests/checkplan.py) require one invocation per program and matching route sets on native, sanitized and ARM builds.

## Repeat a late test without replaying the whole game on the handheld

Use a fresh test folder and an idle, positively identified development unit. [Device safety and recovery](TEKKO.md) come first. The installed game and its profiles stay outside this procedure.

1. Build the exact package and native tools. Check the package before copying anything. The game, desktop player and route must come from this checkout.

```sh
./build.sh desktop
./build.sh package
./build.sh check-package
./build.sh build/segment
python3 tools/segment.py odyssey sixDays build/storm-check
```

2. [segment.py](../tools/segment.py) locks the build and compares the recording with its packaged copy. [The simulator](../tests/segment.c) starts fresh, finds a real return to the title before the named moment and saves all synthetic generations. It repeats the remaining commands in a clean directory and requires the final banks to match byte for byte. A 480-wide rendered replay then reloads and verifies rewards. An unsuitable cut or stale build must fail. Choose a new output directory for each proof.
3. Match the manifest’s executable hash to the exact isolated package. Verify the seed, trace, length and every checksum on arrival. Supply `--seed` with that temporary directory together with `--trace`, `--frames` and the manifest’s verification name under the usual supervisor. Keep logs and seed in disposable locations away from real profiles. Require a normal exit, full expected frame count and reward verification.
4. Record which suffix ran. Repeat a full relevant journey for a release, a new entry path or a shared-system change. Timings from a cold restart halfway through a game cannot directly replace full-route timings.

For several disjoint windows of **one** long recording, give each an inclusive end. For example, `python3 tools/segment.py odyssey bothAreKind build/roads --through sheStays+10 --also greenLintel:yardGate` walks the prefix once. Use a fresh output path. Each part has its own starting banks and input range. Treat a partial stretch as a diagnostic, never as the journey’s final reward check.

### Compare a stretch of road

Use the same locked build, verified controller recording and synthetic travelers as above. Recheck all hashes before using the results. [segment.c](../tests/segment.c) accepts up to eight `frame:end` windows on one journey. In an empty working folder, supply an absolute recording path, the journey ID and zero-based windows with exclusive ends. It verifies the entire story, takes the last title restart through each requested frame, replays from each `seed-N` and checks progress and both banks at the cut. Its output rows give start frame, frame count and byte offset. Copy exactly twice that many lines at the offset. Recompute windows when a recording changes. These partial replays measure a section only.

* `./build.sh build/roadcost` or `./build.sh build/arm/roadcost` measures CPU time per query. Pass an isolated completed Odyssey folder with its slot zero pair. Compare the same query and check value across builds.
* `./build.sh build/fieldprobe` and `./build.sh build/arm/fieldprobe` measure drawing. Start with `fieldprobe NAME.csv 0 N 1 --bench NAME.frames.csv --trace PATH --frames N --scene-times --save-times NAME.saves.csv`. Add a seed for a window. Use the usual supervised handheld flags including `--card-test`, or offscreen desktop playback. Keep width 480. Change NAME for every run. Repeat with a final `--omit party`, for example, to omit just companion drawing. Keep gameplay, population, camera and weather identical. Only the diagnostic executable accepts this option.
* Compare up to 8,192 consecutive frames from zero with `python3 tools/field_report.py --frames N --area AREA FULL_PREFIX OTHER_PREFIX`. Keep all three CSVs per prefix. The first run must draw everything. Compare matched clocks, saves, party and geometry before considering timing. Include the control and instrument overhead in reports. [Worked examples](archive/releases/1.63.md).

## Timing the save path

```sh
./build.sh build/saveprobe
./build.sh build/arm/saveprobe
out=$(mktemp -d)
frames=$(( $(wc -l <build/peak.txt) / 2 ))
build/saveprobe "$out/stages.csv" "$out/frames.csv" build/peak.txt "$frames" peak 480
python3 tools/save_report.py "$out/frames.csv" "$out/stages.csv"
```

Generate the route first with ./build.sh trace. Use unused paths. The diagnostic build substitutes four instrumented objects and reuses the remaining production objects. The host runs with a disposable profile. The optional final argument `--tekko` enables a real card test. Use that only in an isolated supervised folder after checking space and identity. Collect both files. The detailed log can stay in memory. Record when a long frame log shares the card with the test profile. Keep timing builds out of installed packages.
