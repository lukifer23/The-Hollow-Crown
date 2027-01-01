# iOS handoff

Updated 2027-01-01 UTC on `ios/duo`. The port uses game **2.0 Definitive
Edition** at `844b890a`, with the new optional rival record in save format 29.
The [integration record](UPSTREAM.md) also covers the source notices
and guides at `08e996b9`. Keep iOS work and pushes on this branch.

## The Second Dawn

Follow the [current plan](ROADMAP.md) and [obligation register](OBLIGATIONS.md).
The previous plan is [preserved here](ROADMAP-2.0.md). The first
comparisons start from `aabd20e0`. Keep even the failed motion recordings
separate from the accepted checks. The first problems to investigate
are an interrupted anchor, jumps around the Low Crypt pillars and the
310-point stress layout. See [open issues](KNOWN_ISSUES.md).

## Play today

The ordinary signed build restored on January 1 UTC at 02:04 includes
the travel camera, draggable Friends models and the
[six animal upgrades](gallery/README.md#friends-at-the-hearth). It
replaced the paused measurement after 23,434 verified simulation ticks
on the physical Duo. The four save banks were identical on readback.
The [second cover measurement](PERFORMANCE.md#second-dawn-reference-on-the-cover)
reached 118.95 displayed frames/s over 49.475 seconds with both companions.
Play at a requested 120 Hz had 16.82 ms p95 submission-to-display delay.

Use [BUILD.md](BUILD.md) for setup, then run the [touch journeys](VALIDATION.md)
on a dedicated Duo simulator. Both the simulator app and the physical build
run the C game with Metal, UIKit and the original mixer. The simulator can use
a disposable test directory. The ordinary app directory holds the player's
real saves. Never copy a test directory over it.

* Outside the cottage, push right and wait for the camera to face the
  path. Slide up to keep walking that way. Hold the center of the idle
  stick until the eye appears, then drag up to see the sky. Lift and
  walk again. Try both grips and [Free camera](CONTROLS.md#turn-with-one-thumb)
  under Pause → Touch controls. Check a retreat, aiming and a manual pan.
* Walk close enough for the action prompt, then tap [Orrin or the
  papers on the bell tower](gallery/README.md#pointing-at-people-and-notice-boards)
  directly. Start a drag over a person to look or steer. In the Low Crypt,
  point at a different active foe and watch the gold arrow switch.
* In Book → Friends, turn Reed by dragging directly on the animal. Tap
  Cinder. Check both wings against the text, then open Notes. The
  `--friends` host run also checks a save with Stellum, Claude and Sasha.
  Turn through the square with Sasha beside the character. She should
  remain visible in first person and soften when she crosses the bow.
* Play Perrin’s horn with individual pedal taps. Check the brass keeper
  during its windup, strike and recovery. The [latest device sample](PERFORMANCE.md)
  includes both changes. The regular signed build was restored over the timed
  build on January 1 UTC and all four save banks matched on readback.
* Returning players can tap What was I doing? on the field to see their
  recent journey. A first-time player sees directions for the current grip.
  What next? opens suggestions when they are available.
* At the Captain's rail, choose Call for Tick. Guard, Cut, Spark and Arrow
  replace the ordinary action controls. The action side follows the current
  grip. The camera faces the ring once. Swipe to look around afterward.
* Tap an empty card to start, then choose a name and appearance. For an occupied
  card, select it and use Continue. Only a deliberate hold erases a slot.
* The progress fixture is Scout in slot 3 at Hillside cottage. The homestead
  journey earned Sunsteel, Ash bow and Spark staff and completed The Bell That
  Rang at Dawn, The Forgotten Waterworks and Seven Sails for Nell.
  No game rules, unlock checks or save checks are bypassed.
* Use Book for equipment, Map for the chart, and Pause for settings and quests.
* Pause → Touch controls → Arrange controls changes the positions, sizes and
  visibility of the live controls. The two-arrow button switches the
  stick, camera drag area and action buttons. Use Done to keep an arrangement for the
  current display and safe area. Reset then Done restores the defaults.
  Use Aa for larger icons without permanent names. The latest default
  brings Use closer to Attack and increases the center target. A saved
  arrangement stays in place. For a clean comparison use Reset and Done.
* For a quick skill check, leave the cottage with Scout and equip Spark
  staff from Gear. Hold Guard still, slide to Starweave and lift. Repeat
  with one thumb already steering. A slide into empty space should
  consume no mana. Aim, roll and check that the stick still responds.
  The space below the objective also carries combat warnings and new
  skill messages. Open Gear in both orientations and check the view while
  holding a weapon. The complete control reference is in [CONTROLS.md](CONTROLS.md).

Run `orbits`, `knocker`, `warmbrick`, `inscribe` and `kettle` for direct
taps on the shutters, seal, mirrors, lamps, rescue boards, furnace,
Sunmarks and clay. Spin the Last Bell. The entire screen should show the
inside of the case, including at the sides on the compact phone.

Run the `yard` and `hammer` replays to check direct taps on the
planks, grip previews, bellows and carts. At the trial board, look for
the gold inlays on the next reachable planks. The camera and taps share
the same projection on both sides of the cover.

At the warden's table tap the posts, then test the road. In the drowned
choir the lamp, tide and angle have their own paired buttons. At home,
tap the pet's trick and all three signs. At the bandstand try a swipe
across the keyboard and choose a learned tune from the list.

The branch also has the Guard slide and Aa setting, larger workshop
controls, and new Warm Rock and Hop Hill panels. Use `wings` to check
all five eggs, the three school sequences, the flyer picker and the
four drawers. Watch the full fall after an incorrect label.

Use `millrace` for the three board lessons and the binding bench.
Run `testTucksMirrors` on the cover. Turn a pan, reset, follow the gold
cue and preview Flash. Beacon should still say Current until Learn.
Check Flash again after returning to the title and loading the save.
The `odyssey` replay reaches the three harder mill rooms. Test the
gold hint on a mirror, a drift into a post, Undo and Reset. At the
cottage, check the four-row compact list and both paint selectors.
The [motion suite](BUILD.md#comparing-motion-at-60-and-120-hz) now
includes the lake, ferry, Cinder, teapot, leaf, winter fair and city.

For island lighting use the [sky checks](VALIDATION-1.x.md#island-skies).
Check the steam rings in flight, Um before and after remembering and
the stars before and after the last count. The cloud textures are
released below High. The quest triggers remain in the campaign code.

The lake check loads a separate earned save with eight stories and
three weapons. Run `testMirrorLake` with the same simulator script as
Cradle Hall. The glide from the pier, the bottom row, and the route
to Rime after a reload are the important views. The command replays
also check both cisterns, every pigeonhole, the loft, both growth
choices, the field guide, the fish book and the gift confirmation.
For a mirrored control check, look at the wing, the teapot and the
leaf ride as well as normal travel.

For flight, steer hard on the movement side during a race. The destination
must remain selected. Tap a destination arrow to change it. In the Sorting
Office, test lamp selection and replies in either orientation. The
simulator uses a separate campaign save for this trip. Hold Boost and
steer, then tap Flap and Loop. The camera follows the dragon's speed
while the head and tail keep moving through each wing stroke. Steady
keeps a fixed follow distance in the Weather Round. On a fast display,
look for smooth turns during a bank, through hail and over the night
ferry. The motion suite also checks the rider and both wingtips.

## Touch regression checks

The compact and cover sweeps reached zero targets below 44 points. Use
`--strict --reach` together on new recordings. The host works through both
permanent river choices in isolation, solves all three exchanges, lights
the tower lamps and delivers a meal. Three separate simulator visits
open the river compass, the first glass drum and the copper pot using
[earned test saves](BUILD.md#simulator).

Walk out of Hillside with both grips. Look above the shoulders for the
cedar awning and below the cloak for the boots. Keep walking past the
trees. The view should settle back to its ordinary distance. Repeat with
Steady camera and check the bow reticle during a draw. The first-person
and Steady views keep their previous lens and tilt.

In Hearthvale, walk past the two firs in Scout’s garden on High.
Draw the bow facing the orchard. The small leaves and needles move
with their parent trees, including their shadows. Turn near the inn
to check that the raised cedar clears the sign and that the road
stays legible when the tree enters the camera cutaway.
See [matched views](gallery/README.md#timber-stone-and-the-orchard).

## Definitive Edition checks

Use [the new simulator journeys](VALIDATION.md#definitive-edition)
for Tick's rail and Longwatch at Owlhold. They start by replaying the
ordinary stories to the relevant place. The rail trace distinguishes
actual calls from taps while Tick is still moving. Verify feedback on
the physical cover. Returning players use the same bottom strip as
nearby sites. Hold on the Loom and walk to the cottage exit. Lifting
your finger should leave you in the cottage until you tap the door.

The [seven-story traveler](BUILD.md#three-swords-and-a-cold-launch)
has all nine weapon choices. Test each named option in Pack, try a
quick change through Gear, then reopen Pack to check which sword is
still ready. The extra-short landscape stress case still needs work.

## Evidence and next work

On December 31 at 23:45 UTC the signed player build at `99c46215` was
restored after a [timed campaign on the physical cover](PERFORMANCE.md#definitive-edition-on-the-physical-cover).
The 2.0 run completed all 5,340 ticks, with 117.90 displayed frames/s
in the field and 118.47 in Cradle Hall. It used an isolated temporary
folder. The two slot-one and two slot-three banks matched on readback.
Repeat the journey after changing the keeper and scene input. Check
the full-screen and cover grips on the real hardware.

An earlier December 31 signed Release launched at 21:56 UTC includes the
two-thumb sprint and camera grip, adaptive combat arc, Guard skills,
Draw to Dodge, animated hair and eyelids, enclosed-room lighting,
polished floors, raised landings, window dust, updated tree branches,
direct weapon choices and shadows behind room fittings. Scout was
selected on launch. Try the new [haptics](CONTROLS.md#haptics)
while extending the stick and holding Draw. Switch them off in Pause
→ Touch controls and repeat. Only a physical phone can confirm the feel.
All four banks matched a fresh backup on readback after the update.
The optional frame trace now measures the layer request, streaming
buffer waits and first UIKit touch delivery to the next game step.
An earlier profiled launch with the sprint grip confirmed 2034 × 1398 on the cover, 120 Hz in play and
7.3 m/s on foot. See [performance](PERFORMANCE.md) for actual delivery
and sample lengths. The app container was
empty before seeding Scout. Both slot-three banks matched the host files
on readback. The traveler in slot one now has two banks as well. Keep all
of them when updating the app. Do not reinstall by deleting the app.
Backgrounding now releases transient Metal resources. Check the picture
after returning to an active fight and after switching display sizes.
The six-cycle audio test now separates refills during pause from playback.
Listen on the Duo for gaps when returning to the game or changing routes.
Do not use simulator timings for the phone's GPU or thermal budget.
See [VALIDATION.md](VALIDATION.md), [performance](PERFORMANCE.md),
[open issues](KNOWN_ISSUES.md) and the [plan](ROADMAP.md) for the current gates.

## Interior checks

Look up at the [palace walls and stained glass](gallery/README.md#palace-walls-and-stained-glass).
Follow each panel to the edge of the vault or the court, then compare
the well at noon and at night. Check the brass mullions and the stone
around the window as the camera turns. Run the same path on High and
Ultra. Compare the walls behind the upper landings on Low and Balanced.

Compare the [lamp shadows](gallery/README.md#shadows-from-room-lights)
in the Low Crypt, Hushwater and the Treasure Cellar on High. Walk
sideways with your eye on the edge of the light. The fixed occluder
survives a pan and the moving traveler retains contact shading.
These are also the three tightest rooms in the cache. Keep the floor
and lamp resources together on every eviction and return trip.

Look through the Drowned Choir toward the glass, then turn across the
galley stairs. Check that the specks only catch the light crossing the
window beams. Check the dark room again near midnight. Use the
`--dust` flag on the sunlight inspection to check all six rooms and
use `--pixels dust` with a matched reference from before the effect.

Use the [gallery](gallery/README.md#interiors) and the
[room sweep](VALIDATION-1.x.md#interior-coverage) as references. Check the
view immediately on entering Willowwood School, the Airing Cupboard,
the Reed Loft, the drowned stage and Under Glass. The first controllable frame used to be blank or
face a wall. Turn beside the pillars in the vault, walk into the beam at
the north arch and check the moving light on the stage. In the Snug,
change chairs and curtains and verify the new dye from both sides.
Compare High to Balanced, which limits simultaneous lamps and skips
the two shadow maps. The shadows along walls and beneath fixed
furniture should remain at Balanced. Low disables the floor texture.
At High and Ultra, turn at the lip of Rain Stair and walk down to the
drift net. Check where the floor meets a wall on both landings. In the
choir, watch the boots and pillars reflected in the marble. Check a dark
room for light below a sconce. The stitched runner at the night press
should remain matte. Reflections soften at the screen edge.
Use the physical cover to judge reach and sustained
frame delivery during combat.

The simulator has a repeatable [Cradle Hall fight](VALIDATION-1.x.md#cradle-hall-on-uikit).
It uses its own traveler. Leave the player's real slots and Scout intact on the phone.

## Current build

[The gallery](gallery/README.md) shows the equipped traveler, terrain,
villages, lighting, weather, touch activities and menus. High and Ultra
use the enhanced sky, grass, puddles and two shadow ranges. The terrain
and characters animate at the display rate while gameplay ticks at 60 Hz.
To check combat, counter from a high guard, roll away from a charging
hound and draw while turning. The camera eases behind the roll in
third person. Try Steady for direct follow. For matched samples of
these moves, rain, a walk and the hearth, run the [motion comparison](BUILD.md#comparing-motion-at-60-and-120-hz).

The compact phone runs the original five UIKit journeys with adaptive pause,
settings, board and map controls. From the village, open People and scroll,
then Map, Places and Look closer. Back returns without changing the route.
World opens the illustrated chart. Tap Places and Windmere, then return
to Hearthvale and tap Closer. Browse Stops by name. World takes you
back without placing a pin. A fresh traveler sees three destinations
and has visited one. A later traveler can use the same list at waybells.
Waypoints supports pinch, drag, trace inspection and flag editing.
Zoom in on Brindlewick to see the new map artwork. The east and south
sheet joins have automated checks at the 128 m zoom. In Work,
tap a slip to read it and use Keep job to cancel a return. The book keeps all five
tabs on the screen even while previewing gear. Try Pack, Ash bow, Equip,
then Outfits and scroll to Pretty things. Open it and try the Daisy crown.
Back returns to Outfits. Tap Friends to meet Scout's companions. Tap Quilt, Read stories, Vico and First morning to inspect a patch. Nickname edits
in the simulator tests affect only the disposable copy of Scout.
Start a new slot to see the arched fitting room. Drag to turn, tap Zoom,
then use Details to see the back of the cloak. Preview Patchwork and
turn the traveler to see how the embroidery follows the folds. On the
road with the bow equipped, look for the leather arrow case. A short press on the
erase prompt cannot substitute for the required two-second hold.

From Pack, open Moves and drag the time bar to a contact. Turn the
traveler with a drag, tap Play, then Slow motion. The test journey also
checks that the paused image stays still while game input continues.
Supplies now uses tap and scroll. Try a quick item and check Gear on
returning to the world. At a market, selecting a different row clears
the last receipt. Confirm the price with Buy one or Sell one.

Run through Brindlewick in rain. The rings and drops follow the feet.
On the White Spine, walk toward the rope maker and watch the trail change
as it crosses the road. See the [footsteps](gallery/README.md#footsteps).

Walk up the starting lane to Orrin. Tap Questions, choose a line, then
tap Stories and try both memories. Stitch this changes which side is
shown in the quilt. The [conversation captures](gallery/README.md#talking-with-orrin)
show this route. The fresh traveler simulator test walks it after the
first save, except during the long camera and jump session.

On a snowy day, walk between Izzy and the snowman and turn back toward
the weather station. The eye should stay above the low obstacles, with
a clear view of the traveler. Faces, umbrellas and coats should recede
together. Try talking to each character. The original close-ups remain.

Look at the windows in Hillside cottage and the Copper Kettle. On
High and Ultra, furnishings cast shadows across shafts of sunlight.
Try a morning visit and an evening visit. The [indoor captures](gallery/README.md#through-the-mill-windows)
compare both rooms and the view through Scout's windows after dark.
Check the [West Window, nursery and galley](gallery/README.md#light-through-the-glass)
with the cover in both orientations. Look for a moving shadow from
the skyline on the writing table, round pools under the portholes,
and cool fill after dark. In the Drowned Choir the pane colors should
follow the floor as you move past the water doors.

In the Copper Kettle, stand beside the fire and turn the camera. Crackling
follows the fireplace. UI signals and music stay centered. The simulator
test suite checks stereo samples and queue refills before muting output.
Use the normal app to listen. On a phone also try headphones, interruption
and the transition back to the speaker.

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

## Accounts and storage

In Scout's Pack, Money opens the list of businesses. Select the inn,
then Repairs and The stable. Try the same screen on the `dinah` journey,
which also shows owned repairs. `odyssey` covers both payment sources
at Iris's basket. The return to Scout never depends on this later save.

The `innkeys` and `merchant` replays exercise the inn and caravan in
person. Try the last staff member after a long swipe. In Looks, check
that each pair of arrows affects just that row. At the wagon, cancel a
price and then pay it. Check the inventory and purse. `eveningin` covers
the cottage games and paint book. `nightprint` covers dragging the plate
and turning all three pictures. See the [cover gallery](gallery/README.md).

The `casebook`, `midnight`, `thirdcup`, `trestle` and `warmbrick`
routes test each notebook, confirm a theory, open the shadow clock,
work both hoist positions and complete all three birthday activities.
Run the touch reach audit with `--page CASE_PAGE --reach` to check them.

## Touch combat

Start with the default grip. Keep the stick beyond the gold sprint
threshold. Gear should be above Attack on the same side. On the cover
drag up from Gear for Staff. Check for the same positions after
resuming and mirror the horizontal slides with the other grip.

Tap Gear. Scout should have Sword, Bow and Staff. Tap one to equip it,
then drag from Gear to another to switch with one gesture. Check that
letting go outside the buttons keeps your previous weapon. On the
simulator, `testBellMaul` uses a separate seven-story traveler from
the treasure journey. That traveler earned all four weapons. The test
switches to Bow, cancels a slide and equips the maul by dragging.
It breaks the stone and reads the clue. Keep Scout and the phone's
other slots separate from this disposable save.

Steer with the stick while holding Draw. Drag onto Dodge. Check for
**Lift to roll** below the bars and **Roll** on the button.
Lift, then try it again and move off Dodge before letting go. The first
gesture should spend stamina and leave the bow empty. The second should
fire one arrow. At low stamina **Lift to lower** puts the bow away
without a roll. Repeat in the opposite grip. The game trace can verify
each action on the simulator. Check simultaneous thumb comfort on Duo.

Leave Hillside cottage with Scout. Outside, hold Run and turn the stick
with the other thumb. Try starting those contacts in both orders.
Drag Run sideways a little and hold. Keep moving as the view turns.
Return Run to center and check the horizon. Lifting the stick first
should stop movement and leave the camera available until Run lifts. Push
just past the rim with the stick alone, back inside and lift. Repeat with
the other grip. In the [appearance preview](gallery/README.md#hair-and-equipment),
turn the knot, waves and plaits. Watch their tips through a change of
pace and check the ribbon over the quiver after a weapon switch.
An existing custom profile can retain old positions. Reset
then Done loads the new defaults. Try dragging sideways from Guard. Hold Draw and drag across the view. Wait for the gold ring and
lift to fire. Switch weapons in Gear and check both layouts. With Gear
closed, the equipped bow moves Shoot to the large button. Cast does the
same for the staff unless the shortcut is needed for Heal. With Gear open,
all the shortcuts return. Check that a camera drag can start in a shortcut’s
empty space. See the [cover and compact captures](gallery/README.md#combat-reach). Both the hold and the drag begin on the
button. The simulator suite checks the resulting movement and arrow flight
in the game frame log. Try simultaneous steering and aim on the Duo.
Run `tools/ios/check.sh --field` to repeat the focused bow, cottage,
first-person and companion tests with a temporary earned save.

## Character detail

Compare Talla at the forge, the hound winding up for a lunge and the traveler
on the gold road at each quality. At High and Ultra, check facial marks,
fur, the bow case and the outline of the hair in motion. Try the same
views after a cold launch. In the appearance close-up, watch the eyelashes
as the eyes close and reopen. Check a speaking resident for uninterrupted
jaw movement during a blink. The frame log reports rigs, subdivided actor
triangles, mesh storage and the bytes sent per frame for poses and batches.
