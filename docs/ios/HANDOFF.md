# iOS handoff

Updated 2026-12-31 UTC on `ios/duo`. The port uses game 1.106 at
`3e16d37b` and the original save format. See [upstream](UPSTREAM.md) for the
separate history of the console release. Keep all work and pushes on this branch.

## Play today

Use [BUILD.md](BUILD.md) for setup, then run the [touch journeys](VALIDATION.md)
on a dedicated Duo simulator. Both the simulator app and the physical build
run the C game with Metal, UIKit and the original mixer. The simulator can use
a disposable test directory. The ordinary app directory holds the player's
real saves. Never copy a test directory over it.

* Tap an empty card to start, then choose a name and appearance. For an occupied
  card, select it and use Continue. Only a deliberate hold erases a slot.
* The progress fixture is Scout in slot 3 at Hillside cottage. The homestead
  journey earned Sunsteel, Ash bow and Spark staff and completed The Bell That
  Rang at Dawn, The Forgotten Waterworks and Seven Sails for Nell.
  No game rules, unlock checks or save checks are bypassed.
* Use Book for equipment, Map for the chart, and Pause for settings and quests.
  The complete control reference is in [CONTROLS.md](CONTROLS.md).

## Evidence and next work

An earlier signed touch build ran on the physical Duo before disconnection.
Subsequent testing uses a dedicated simulator and offscreen Metal on macOS.
Do not use simulator timings for the phone's GPU or thermal budget.
See [VALIDATION.md](VALIDATION.md), [performance](PERFORMANCE.md),
[open issues](KNOWN_ISSUES.md) and the [plan](ROADMAP.md) for the current gates.

The [current gallery](gallery/README.md) shows full-resolution High mode,
sharper text, shadowed landscapes, richer terrain, touch menus, draggable maps
and the equipped traveler. All 334 host journeys and checks now pass.
High-refresh sampling and heat limits are wired up. A third simulator journey
walks, jumps, turns, switches apps and recovers Rio from an erased slot.
The Duo UI tests also set and remove a flag and accept and return a job.
[Replay all 176 routes](BUILD.md#replaying-journeys-through-metal) to check
the campaign through Metal. A single session traverses the renderer caches
with fresh pilot and player directories for each route.

Recent work adds a mipmapped ground material, animated water, direct
fishing, puzzle controls and safe-area corrections. The campaign runner
can also finish the lock, the rose window and catches by sending touch
input from the panels. The latest [gallery](gallery/README.md) includes
these frames. For longer UIKit profiling use `DF_SESSION_SECONDS` with
the simulator script.

The village now has raised frames, overlapping slates, stone, timber,
plaster and fuller trees. The Duo completed an eight-minute session and
the compact simulator passed the three UIKit journeys. Map now
moves below Pause to clear the direction strip when needed. The host
tests restart the renderer and check card locks on success and failure.
The iPad mini also passes the three journeys. Trace route now supports
a draggable distance indicator and projection onto the path. Interior
materials, lit windows, moving fire, smoke and combat sparks now run on
Metal. Use the named profile columns to see lights, particles, shadows and ground cover.
High and Ultra now draw the detailed gear on the road. The expression
sheet, face contours and flying projectiles use the same game state.
The fourth simulator test leaves home and cycles all three weapons.
The site button now fits between the movement and combat controls. A short
outdoor camera arm shifts the view over one shoulder. See [touch controls](CONTROLS.md)
for the new activities and [the gallery](gallery/README.md#touch-activities)
for examples. The full replay must finish the touch checks on live game
states. High and Ultra now draw both a close and a landscape shadow map.
The compact phone passed all four UIKit journeys before the shadow change.
The iPad mini passed all four with the dual shadow maps active.
See [ground cover](gallery/README.md#ground-cover) for the outdoor changes.
High and Ultra use instanced grass, ferns and daisies with moving shadows.
All four touch tests passed on the Duo simulator with these changes.
The [weather views](gallery/README.md#weather) now include drifting clouds,
rain on gravel and snow. Run [the motion suite](BUILD.md#comparing-motion-at-60-and-120-hz)
after changes to animation or streaming. It checks a parry, a walk and a
turn past a windsock at 60 and 120 Hz. The host verifies the original
journeys after recording. Continue with compact menus and sustained
frame pacing. When the Duo returns,
protect the existing slots and verify audio, comfort, folding and sustained frame
delivery with the same Release revision.
