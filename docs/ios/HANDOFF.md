# iOS handoff

Updated 2027-01-02 UTC on `ios/duo`. The port uses game **2.0 Definitive
Edition** at `844b890a`, with the new optional rival record in save format 29.
The [integration record](UPSTREAM.md) also covers the source notices
and guides at `08e996b9`. Keep iOS work and pushes on this branch.

## The Second Dawn

Use the [Living Canvas plan](ROADMAP.md#the-living-canvas),
[register](OBLIGATIONS.md), [open issues](KNOWN_ISSUES.md) and
[validated comparisons](gallery/README.md). The [January 2 archive](HANDOFF-5630ebfb.md)
keeps earlier handoffs and the installation history.

* [Travel shortcuts](VALIDATION.md#papers-on-the-bell-tower) now
  clear the [Bell board and hall](gallery/README.md#papers-on-the-bell-tower).
  Check both grips on the Duo, a sprint past Book, the corner
  above Guide and the older saved row. Avoid build
  `e4d20ce7a193992d` which can miss the board. Signed Release
  `90a5cce9229be3c7` was the first to fix it.
* Run [Hushwater](VALIDATION.md#the-lamp-in-hushwater) with the
  [two splits](VALIDATION.md#a-lamp-for-three-shadows). Pose resets,
  labels and health passed on Mac. Check with a second projectile
  and VoiceOver. Local signed Release `65a5cd6823dfa546` includes this
  and the board fix.
* [Quiet pans, crystals and Hum](VALIDATION.md#on-the-hooks)
  passed the full Mac suite, all 181 replays and four simulator
  tests. Local signed Release `a756497319b18d7a` includes those changes.
  Test an off-center hold and a missed breath with VoiceOver. The
  sleeper's lashes jump at 82,220 and 82,425 in the earned journey.
* [The small shadows and candle caps](VALIDATION.md#a-bit-of-dark-and-a-candle-cap)
  now land after a chase. [Film and warnings](gallery/README.md#a-bit-of-dark-and-a-candle-cap)
  include the spent light. Check the [jump](VALIDATION.md#the-big-dims-wave),
  the two late visitors, the boss and its copies on hardware.
* [Field magic](VALIDATION.md#cress-and-the-missing-light) fixes
  Guide spending mana and gives Guard the two gestures for the
  Windmere pip. Inspect the seed and leaf from behind the traveler.
  Try the quick beacon on both grips and test VoiceOver on hardware.
* [Eight inscriptions and a red flag](VALIDATION.md#eight-inscriptions-and-a-red-flag)
  verified the full 11-minute walk on the simulator. The
  [earlier views](gallery/README.md#eight-inscriptions-and-a-red-flag)
  record the original obstruction.
* [Five suns through the gate](gallery/README.md#five-suns-through-the-gate)
  restores the hall from the pass and the far banner from the
  lookout. The gate itself needs depth. Protect the notch in the
  lower right sun and the fallen door. Check both paths on foot.
  Prior Watch and Sailback builds predate the field changes.
* [Another Mac command](VALIDATION.md#five-suns-through-the-gate)
  failed in a fresh process with the project simulator off. Record
  allocation and resource lifetime through startup. Keep [the cold
  entry checks](BUILD.md#maps-before-the-hills), previous failures
  and recovered pictures. A successful retry cannot clear them.
* Check [the hillside](gallery/README.md#the-roots-of-the-watch)
  at the downhill edge of each trunk. Look at the [two perches](gallery/README.md#a-clear-path-at-the-perches)
  in snow. Check Dismount and Gear over the attendant.
* Resume [the 33 open touch cases](pilot-actions.tsv) with the court,
  unavailable purchases and quay. Review [the kitchen](gallery/README.md#tallas-table)
  in first person and check Cuckoo's clock and Button's hatbox.

## Play today

At 03:47:40 UTC on January 2 the Duo returned to ordinary signed
Release `7963ccceac1d534d` from `e5f85ec2` with the hand change.
[Three trips](VALIDATION.md#three-trips-on-the-cover) completed 261,960
steps. The last failed the strict audio check. All six private files
matched after each install. The app is closed and the phone is back
with the owner. Keep the earlier apps and backups outside Git.

The 14:12 UTC USB check on January 2 found the Duo disconnected.
No new installation. Verify availability, identity, closure, fresh
backups and the matching signed rollback before touching the app.
Use [the device procedure](BUILD.md#real-time-campaign-measurement)
and isolated journeys. Never overwrite newer progress.

* Build the latest ordinary and measured Releases together.
  [Sailback](VALIDATION.md#the-shepherd-in-real-time) needs all
  three flights, per-leg delivery and audio checks. [Dot's book](VALIDATION.md#a-second-book-on-the-clock)
  and [the workshop](PERFORMANCE.md#a-half-hour-in-the-workshop-campaign)
  provide extended checks. Compare to [Within reach](PERFORMANCE.md#within-reach)
  and investigate the [late refill](PERFORMANCE.md#a-refill-at-tick-107)
  with [the new audio diagnostics](VALIDATION.md#between-refills).
  Leave the regular game closed after comparing the private files.
* Recheck [the hill on resume](VALIDATION.md#remembering-the-hills),
  [distant trees](PERFORMANCE.md#one-buffer-per-tree-row) and
  [the shadow passes](PERFORMANCE.md#shadows-at-the-tree-line).
  Inspect first launch and the first frame inside each new area.
* The [audio-enabled escort](PERFORMANCE.md#the-escort-with-sound)
  finished. The [partial descent](PERFORMANCE.md#footprint-on-the-way-to-the-choir)
  stopped on deactivation before the memory jump. The [complete retry](PERFORMANCE.md#low-crypt-with-a-complete-vm-trace)
  covered all 59,386 ticks and did not reproduce the step. Compare
  repeated visits on one build before closing the investigation.
* Repeat the [weapon lesson](VALIDATION.md#an-earned-lesson) with
  [queue markers](VALIDATION.md#following-the-queue-through-a-restart)
  and [stall detection](VALIDATION.md#detecting-a-stalled-queue). Investigate
  the [1.867 s pause](PERFORMANCE.md#a-pause-in-the-queue).
  Check actual listening and score continuity across route changes.
* Observe real controls, the open display and transitions. Retain
  [cover touch timings](PERFORMANCE.md#the-warden-build) separately
  from scripted frame delivery. Longer plugged and unplugged sessions
  still need independent measurements.

## Quick checks

* The [touch guide](CONTROLS.md) covers travel, looking with one thumb,
  combat, direct taps and editing each display's grip. Test the default
  and mirrored layouts, then reload the saved custom arrangement.
* Use the isolated Scout journey in [the build guide](BUILD.md). Scout
  earned Sunsteel, Ash bow and Spark staff and completed three stories.
  Never install Scout over a player's bank or interrupt an active game.
* [Earlier checks](HANDOFF-2.0.md) include the [interior tour](HANDOFF-2.0.md#interior-checks),
  [shops](HANDOFF-2.0.md#accounts-and-storage), [combat](HANDOFF-2.0.md#touch-combat)
  and [character inspection](HANDOFF-2.0.md#character-detail).
* The [old test log](VALIDATION-1.x.md) and [2.0 log](VALIDATION.md)
  preserve historical results. Use the [gallery](gallery/README.md)
  for the actual comparisons. Record new runs with the revision and environment.

## Repeat before release

1. Run the host checks, including restart and card locks, and all 345 host
   journeys and checks. [Replay all 181 routes](BUILD.md#replaying-journeys-through-metal)
   through the persistent Metal renderer and run the strict touch audit.
   Touch branches must finish their activities on real campaign states.
2. Keep the Release simulator journeys passing on Duo, compact and
   tablet layouts. They cover new and progressed saves, movement, gear,
   casting, settings, job and flag transactions, relaunch and recovery.
   Use `DF_SESSION_SECONDS` for sustained frame sampling.
3. On the Duo, protect existing slots, verify audio and touch by
   hand and measure presentation timing, memory and thermal response on the
   exact Release revision. Check both folded and open displays.
