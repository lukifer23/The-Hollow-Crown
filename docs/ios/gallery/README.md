# iOS visual evidence gallery

Actual game output only. Host captures are not phone captures.

[By subject and dimension](../CANVAS.md#subject-index) · [Laurel Stair](#limestone-over-the-laurel-stair) · [Talla's table](#tallas-table) · [Every entrance](#arrivals) · [High Tide and the Old Post Road](#over-the-reef) ·
[The Sugar Mouse](#the-sugar-mouse) · [Crooked Field](#the-crooked-field) · [Old Harrow](#one-last-corner) · [Hidden finds](#four-hidden-finds) · [After the fight](#space-after-a-fight) · [The Spout](#the-spout) · [Four ways back](#four-ways-back) · [Keepsakes, stories and pots](#the-back-of-the-crown) · [Notice boards](#the-washing-line) · [Crabs and lamp](#a-house-with-legs) · [Coast and pass](#the-coast-and-the-pass) · [Glaze and fire](#glaze-and-fire) · [Return to play](#return-to-play) · [From the string](#from-the-string) · [Under the hammer](#under-the-hammer) · [Within reach](#within-reach) · [Clock house](#crossing-a-threshold) · [Review priorities](../CANVAS.md#ten-views-to-improve)

| File | Platform | Build | Game | Size after scaling | Scene / limitations |
|---|---|---|---|---|---|
| `host-macos-title.jpg` | macOS arm64, Metal GL-subset backend, offscreen host runner | iOS 0.1.0 (pre-release) | 1.106 | 960 × 720 | Original title, generated title background. Host-only evidence, no on-screen window. |
| `host-macos-hearthvale.jpg` | macOS arm64, Metal GL-subset backend, offscreen host runner | iOS 0.1.0 (pre-release) | 1.106 | 960 × 720 | Hearthvale village at the opening position with real traveler/HUD. Host-only evidence. |
| `device-iphone-duo-title.jpg` | Physical iPhone Duo (iPhone19,4), iOS 27.3.1, Apple A20 Pro GPU | Debug signed dev build `com.lukifer23.thehollowcrown.dev` | 1.106 | 1200 × 825 | Original title actually presented on the phone's display. Initial 4:3 presentation with side letterbox; no touch input wired yet. |

Raw first-generation captures stay in ignored `build/ios-captures/`. Full-resolution
device screenshot: 2034 × 1398 pixels (landscape). No personal player data is shown.

## On the hooks

[The shelf, the dark lake and the Pillow](on-the-hooks.jpg) ·
[Validation](../VALIDATION.md#on-the-hooks) ·
[Cost](../PERFORMANCE.md#on-the-hooks)

Read across each pair. The Mac replay of `underdeep` uses
High at 1280 × 880, on `607601e5` (executable `97858d037033aa24`)
and `c5512d3f4bac00c6`. The steps and view match. From top to bottom

* At 77,778 the copper pan nearly crushed the small one. Put back
  returns it to the hob. The drainer has a wire rack.
* At 78,092 a star marks the shelf for the next pan. Look for
  the pan sizes and the different handles.
* At 78,862 two sleepy neighbors share the gold threads with an
  awake crystal. The facets and closed lids help distinguish them.
* At 81,592 the third bell is gold. Hold Hum and watch the blue
  bar fill between the two controls.

The smallest numerals and the star against an open eye need
another look in bright light on the physical cover. See also
[the earlier Hushwater walk](#the-lamp-in-hushwater).

## A lamp for three shadows

[Both splits and the next real hit](lamp-shadows.mp4) ·
[Checks](../VALIDATION.md#a-lamp-for-three-shadows) ·
[Cost](../PERFORMANCE.md#a-lamp-for-three-shadows)

Sunfall lands just before the first split. On the left, watch
the white flash move to a new hiding place. On the right, all
three watch the traveler in the dark. At the second split the
left bar fills completely. The right remains at 56 of 230 and
keeps the last blow visible. The later Crosscut still lights
up the real one.

Same recorded fight on Mac Metal, High, 864 × 594 per view.
Previous replay `473ddc378327f2db`, revised `97858d037033aa24`,
steps 87,665–87,916, 60 Hz shown at half speed. Both views
include the in-game messages. Touch buttons are a separate
UIKit layer. The worried eyebrows and crooked patches are
readable, but the shoulder and fingers are still angular.
Watch the copy by the lens as the traveler raises the staff.

## Papers on the bell tower

[Before and after at the board](bell-papers.jpg) ·
[Before and after at the gate](watch-edge.jpg) ·
[Verification](../VALIDATION.md#papers-on-the-bell-tower)

In Hearthvale, Map and Book sat over the two left sheets. All
five papers are now in the open. The upper picture comes from
the failed direct tap, the lower one from the same saved approach
immediately before opening the board. The blue pin is a useful
landmark. The planks and lettering still look flat.

Cover simulator, 2034 × 1398. UIKit builds `d843df46579c9d70`
and `d0322bcaea71d53a` used the same visitor and camera. These
are separate real-time launches, with small differences in idle
movement. The second pair uses the exact step instead. Compare
the original row `fb0cfb316123131f` to `1d9ead4344b1db2c` on
the same road at step 7,161. Guide, Map and Book now sit along
the outside of the pier. Both comparisons include the whole
screen and both are scaled to fit.

## A clear path to the Watch

[Matched cover views](watch-shortcuts.jpg) · [Gesture checks](../VALIDATION.md#a-clear-path-to-the-watch)
· [Space for the camera](../PERFORMANCE.md#a-clear-path-to-the-watch)

Guide, Map and Book crossed the windows on the road to the red flag.
The top view uses the old row. The lower one puts the shortcuts
above the stick, revealing the dial through the gate. The left pier
still cuts across it. The fir to the right looks stiff from here.
Inspect the tower masonry and silhouetted branches on the way back.

These are full simulator views at step 7,161 with the Stop button,
the same traveler, incoming light, camera and distance of 43 m.
Release builds `fb0cfb316123131f` and `082ef0f2ea83c30b`, High,
2034 × 1398 pixels each, shown at half size.

## The lamp in Hushwater

[Cover simulator journey](hushwater.jpg) · [Checks](../VALIDATION.md#the-lamp-in-hushwater)

Quiet pans, the lake, the low song, two puffs and the
second split. The first three are activities on the way
to the optional rooms. The last view catches a misleading
full health bar after the Big Dim has already taken six
blows.

Isolated simulator Release `1ba4a2fd0519c859` with the Stop
button, High at 2034 × 1398. The first pan could use a proper
rolled rim. At the lake, look for the difference between the
little open eyes and the selection. Both puzzles need direct
taps. The snuffer warnings already follow the light. Check them
with a real thumb. These are six different moments on the same
journey.

## A bit of dark and a candle cap

[Watch the seven paired shots](candle-cap.mp4) · [Contact and timing](../VALIDATION.md#a-bit-of-dark-and-a-candle-cap) · [GPU cost](../PERFORMANCE.md#a-bit-of-dark-and-a-candle-cap)

![The dimling comes to rest, a snuffer draws breath, the warning changes after Glow goes out and the cap lands on its rim.](candle-cap.jpg)

Old on the left, new on the right. Watch the dimling's ears and
paws as it gathers itself. The cap draws back, blows through its
nozzle, folds an arm and catches the floor. Its old repair is on
the back. At the very end, the visitor at the right wall drifts
towards the ceiling. The play view includes the game HUD. UIKit
adds the thumb controls on iOS.

The fixed views catch things easy to miss during combat. With the
play camera the brass reads more clearly in the dark. The tiny
stars and rivets are mostly visible in close-up. The older Big
Dim still has a sharp ridge across its middle.

## The Big Dim's wave

[Watch the crossing](big-dim-wave.mp4) · [Open both pairs](big-dim-wave.jpg)
· [Reproduce the fight](../VALIDATION.md#the-big-dims-wave)

![The same attack from behind the traveler. The left column offers Glow during the wave. The right column warns first and then offers a jump.](big-dim-wave.jpg)

The left capture uses `08bb1751`. The right uses the new timing.
Watch the second row under the health strip. A dimling starts an
attack, the Big Dim takes focus, then a snuffer calls for the shield.
The gold ring reaches the traveler seven steps after takeoff.
Offscreen Metal host, four seconds at game speed. The thumb controls
are separate UIKit views. These pictures show the game HUD only.

## Cress and the missing light

[Guide, Glow and Grow on the cover simulator](field-spells.jpg)
· [Test record](../VALIDATION.md#cress-and-the-missing-light)
· [How to cast](../CONTROLS.md#skills-without-a-third-finger)

At Windmere the traveler's right thumb can slide from Guard to
either of the two purple spells. The pip needs Tuck's Glow first.
The middle row shows the new tree and the valve in Emberfall.
The last row shows Shelter on both grips in Hearthvale.

The tree is easy to miss behind the cloak. The ring by the
traveler's feet is dim against the grass. Compare from the
same place after improving the growth and the edge of the light.
The held view comes from the first run's recorded frames.
The other five come from the passing UI suite. Use these
as gesture references. Camera positions and timing differ.

## Eight inscriptions and a red flag

[On the cover simulator](watch-screens.jpg) · [Checks](../VALIDATION.md#eight-inscriptions-and-a-red-flag)

Walking in, the gate, the fallen door, five cups at the table,
the Valley sheet and Bess at dusk. The first view shows the
shortcuts across the hall. Look for the same little bite
in one of the five circles on the table.

Six stills from the real-time `watch` test. Release
`3e430609789defcb`, 2034 × 1398 cover simulator with the
ordinary touch layout and the measurement Stop control.
These are different moments on one journey.

## Five suns through the gate

[Lookout and arrival](five-suns.jpg) · [Walking up the pass](five-suns.mp4) · [Checks](../VALIDATION.md#five-suns-through-the-gate) · [Cost](../PERFORMANCE.md#five-suns-through-the-gate)

Look through the blue glass. Follow the right banner to the
plate between the towers. Count the suns. The little bite out
of one of them is there on purpose. Look ahead through the
arch on the approach. The hall's windows and doors used to
appear together in a single step.

Mac Metal High, 864 × 594, replay HUD. Left `5630ebfb`, right
`d4c5a2f8a34af9a6`. Same traveler, gear, weather, camera,
pilot and time. Stills at 6340 and 7256. Half speed at 30 fps
from 7135 through 7296. The old hall changes at 7258. Both
views agree from there. The gate still looks flat up close.

## A clear path at the perches

[Landing and return](perch-lane.jpg) · [The walk back](perch-lane.mp4) · [Checks](../VALIDATION.md#a-clear-path-at-the-perches) · [Cost](../PERFORMANCE.md#a-clear-path-at-the-perches)

Look just below the traveler's cloak at the high perch. One
of the shepherd's shed feathers seemed to grow out of it.
Now the traveler steps between two banks of swept gold quills.
Turn back toward the flint kid and watch the split edges lift.

Mac Metal High, 864 × 594, ordinary replay HUD. Left `800152a3`,
right `ec9ce68a7e927460`. Same world, rider, clothes, camera,
light and time. Stills at 7723, 8449 and 7773. The half-speed
film plays the matched 60 Hz walks from 7730–7783 after reload
and 8449–8558 on descent. Some tips still enter the corners
on a turn. The arch over the path needs its own review.

## The mist below the Watch

[The pass and the valley](watch-mist.jpg) · [Watch the descent](watch-mist.mp4) · [Tests](../VALIDATION.md#the-mist-below-the-watch) · [GPU cost](../PERFORMANCE.md#the-mist-below-the-watch)

Follow the birches below the dark blue range, then look past
the wing at the snow line. The range now recedes in layers and
the mist rolls over the tops of the distant trees. There is still
a change in the colour of some nearby slopes as detail comes in.

Left `59fc556c`, right Mac replay `cf5d6a63e686e5f6`. Matched High
864 × 594, full controls, camera, equipment, time and weather.
Stills at 7795 and 8010. Silent film from 7895 through 8087,
640 × 440 per side at half the original 60 Hz.

## The roots of the Watch

[Leave the perch](cliff-footing.jpg) · [Two turns in flight](cliff-footing.mp4) · [Cost](../PERFORMANCE.md#the-roots-of-the-watch) · [Tests](../VALIDATION.md#the-roots-of-the-watch)

Watch the blue fir just right of the rider against the central
peak. Then follow the tips of the dark rock past the yellow
birches. The distant rock keeps its creases and reaches the feet
of trees that previously stood clear of the slope. Some of the
trunks still meet the rock awkwardly at their downhill edges.

Mac Metal High, 864 × 594. The left side is `b820ac6d`, the
right is replay `0202dce2323c0b32`. Same shader library, route,
camera, gear, time, weather and game HUD. Stills at 7795 and
8247. The silent 60 Hz pair plays at half speed, 640 × 440 per
side, ticks 7796–7875 and 8281–8364.

## Limestone over the Laurel Stair

[The two perches](laurel-stair.jpg) · [Climb and bank](laurel-stair.mp4) · [GPU cost](../PERFORMANCE.md#limestone-over-the-laurel-stair) · [Checks](../VALIDATION.md#limestone-over-the-laurel-stair)

Follow the ochre road up to the Citadel, then look back from
the high perch. A pale seam now turns around the shoulders
of the ridge. On the way down, the blue firs stand out against
the warm rock. Some trunks still look perched on the wall.

Left is `1c1e50de`. Right is replay `35441040f47365d8` with
library `5db9ec92a0683a4c`. High on Mac Metal, 864 × 594, with
the game HUD. Same ride, player, equipment, weather, time and
camera. The stills show ticks 7337, 7795 and 8248. The silent
film pairs ticks 7271–7402 and 8110–8297. Each side scales to
640 × 440 and plays the 60 Hz capture at half speed. Inspect
the lip by the cart track as the wingtip crosses it. UIKit and
real finger placement need a separate check.

## The road to Gannet

[The sign, the bell and the hill](the-road-to-gannet.jpg) · [Continue, Rowan and the flight](the-road-to-gannet.mp4) · [Validation](../VALIDATION.md#the-road-to-gannet) · [Performance](../PERFORMANCE.md#the-road-to-gannet)

On the left is `48361318`, on the right the new grove. Look above
the sign just after Continue. The trees beyond it used to change
species in a single frame. Look for the same pale bark and autumn
colours from the saddle in Sunhart meadow and on the descent from
the mountains.

* The still starts with the entire 2034 × 1398 arrival scaled to
  672 × 462. Below are three native crops from the same size
  frames. The two travelers have different journeys. Compare
  across each row. The last pair is the title panorama.
* The silent film starts with the first 15 gameplay frames at
  640 × 480, one twelfth speed. Watch the top right corner and
  the verge on the left. At three seconds Rowan takes the first
  gates (ride, ticks 2018–2243). The flight follows (sail,
  ticks 7883–8366). Both play at 60 Hz with each 864 × 594 view
  scaled to 640 × 440. The two sides match in state, route,
  equipment, time, weather and camera. High, Mac Metal with the
  game HUD. UIKit and real thumbs are outside these captures.

The verge still fills in. The near sprays on a fir have more
folds than its distant shape. Some trees on the steep banks look
precarious. The streaks in this flight prompted the
[Laurel Stair review](#limestone-over-the-laurel-stair).

## Talla's table

[Crumb in the bread bin](tallas-table.jpg) · [The walk past the stew and the spring](tallas-table.mp4) · [Cost](../PERFORMANCE.md#tallas-table) · [Checks](../VALIDATION.md#tallas-table)

The still puts the previous kitchen above the new one. Look for
the trail from the rolls to the open bin, the torn crust and Pip's
dumpling. Both views use the first earned pickup, the original
camera and the cover layout on Mac Metal. Each 2034 × 1398 frame
is reduced to 960 × 660.

The silent film runs the old view on the left and the new view on
the right. In the first 106 frames the kitten disappears exactly
as the reply opens. At Emberfall, watch the far rim as the traveler
turns. Three opaque columns used to cut across it. The new
mist sits close to the water. The pool edge and the stair
treads on the far wall still look mechanical.

High, left grip, 60 Hz replay with the game HUD, no UIKit.
Each 960 × 660 view is scaled to 736 × 506. The two pairs use
identical per-frame camera positions, inputs and ticks. The
new shoulder view for a player looking *at* the pot needs a
separate check. Neither clip aims directly at the stew.

## The Sleepy Paw

[Watch the feather game in both views](the-feather-game.mp4) ·
[Cost and settings](../PERFORMANCE.md#the-sleepy-paw) ·
[What we tested](../VALIDATION.md#the-sleepy-paw)

![Six matched pairs from the original hiding places](tibbs-six-guests.jpg)

First-person crops at the same position, angle, time and pixel scale
for each pair. Read across each name. Look for Humbug's closed eyes,
Shadow's gold irises, Button's ears and Cuckoo's stripes. The rim still
swallows Button's socks. The bread bin and clock case need their own
pass, and Upstairs could give the traveler a better look down from
the wardrobe.

In the [motion comparison](the-feather-game.mp4), watch the orange
kitten on the right of the screen. Crumb used to appear by the
feather while still asleep in the row. Now the guests come running
from the baskets, take turns and hurry back. Cuckoo keeps the red
chair. The same camera input shows the new shoulder offset in the
first half. The second half holds the first-person lens fixed.
Both halves play at game speed. These are silent Mac Metal captures.

[![The baskets before and after adoption, the feather and a repeat tap](the-sleepy-paw.jpg)](the-sleepy-paw.jpg)

Cover simulator with UIKit controls. The top row shows the vacancy
in the first basket after choosing Humbug. At the bottom, compare
the resting wand beside the plant with the second wave.

## Six hiding places

[Watch the bookcase turn and the two shop visits](the-bookcase-turn.mp4).
Look at Tor's window as the traveler rounds the books. It used to
jump towards the ceiling. Watch the ends of the other two turns
as the reply appears. The room now holds its position behind
the words.

[Compare all six approaches](six-hiding-places.jpg). Top to bottom,
look for Humbug in the striped jar, Crumb on the bread bin, Shadow
by the bookcase, Upstairs above the wardrobe, Button in the yellow
hat box and Cuckoo on the stopped clock. The small silhouettes still
need work. Shadow is hard to see against the blue boards.

Earlier on the left, new on the right. High Mac Metal. The film
replays the same commands on the mirrored grip at half speed.
The pictures use the same earned positions and look inputs on
the regular grip. The assisted camera itself changes. See
[checks and limitations](../VALIDATION.md#six-hiding-places).

## The Sugar Mouse

[From the door, up at the jars, beside the mouse and facing the west wall](the-sugar-mouse.jpg).
On the left the mouse disappears into a dish, its cushion floats beyond
the counter and Humbug sits on the lemon jar. On the right, look for
the ears just above the striped rim. It is still easy to miss them.

[Pick and mix, the gingerbread street and a side view of the mouse](biscuits-and-boiled-sweets.jpg).
The left column here is the intermediate pass with the shelf already
in place. The little mouse split at the belly in profile. The right
column connects the body and tail, puts different sweets into shallow
trays and pipes icing onto all three houses.

Mac Metal, 2034 × 1398, High, Scout at noon. Both columns use the
same views and gear. First sheet `8f57d1e798a46385`, second
`87ae978521849ec8`, both compared with `397f0352c681bf56`.
[Validation](../VALIDATION.md#the-sugar-mouse) · [Cost](../PERFORMANCE.md#the-sugar-mouse).

## Crossing a threshold

[Opening the clock house, holding Use and coming out](clock-house-hold.jpg).
January 2, iOS cover simulator in landscape. The same hand stays
under the thumb. Each scene updates its own prompt. The third view
shows where the traveler stops after releasing the hold. A separate
tap then entered again. The short camera behind the traveler on the
way back out puts the prompt over the coat. [Checks and limitations](../VALIDATION.md#crossing-a-threshold).

## Within reach

[At the cottage, away and back](within-reach.jpg) on the cover simulator.
The upper row uses the default grip. The lower row puts the stick on
the right and hides names. Both walk out of the same saved cottage
with Reed and Cinder. The hand stays put while the prompt disappears
and returns. The camera follows each grip, so these are interaction
sequences, not matched views for art or timing. Check how the prompt
covers Reed near the door. [Measurements](../PERFORMANCE.md#within-reach).

## Release on the iPhone Duo simulator

The following images come from full-screen XCTest attachments on iOS 27.3
running at 2034 × 1398. The gallery scales them to 1356 × 932. The scripted
journeys use disposable save slots. The UI is the actual Metal and UIKit output.

| Starting a journey | Playing |
|---|---|
| [![Scout on title](sim-scout-title.jpg)](sim-scout-title.jpg) | [![Brindlewick](sim-brindlewick.jpg)](sim-brindlewick.jpg) |
| [![New traveler](sim-new-traveler.jpg)](sim-new-traveler.jpg) | [![Hillside cottage](sim-hillside-cottage.jpg)](sim-hillside-cottage.jpg) |
| [![Waypoints](sim-waypoints.jpg)](sim-waypoints.jpg) | [![Equipment](sim-ash-bow.jpg)](sim-ash-bow.jpg) |
| [![Notices after a drag](sim-notices-after-drag.jpg)](sim-notices-after-drag.jpg) | [![Work](sim-work.jpg)](sim-work.jpg) |

[Pause and navigation](sim-pause-menu.jpg) also shows the touch help entry.

## Movement and recovery

Rio's test includes [travel and jump](sim-travel.jpg), [camera rotation and
Gear](sim-camera-and-gear.jpg), [the hold confirmation](sim-hold-confirmation.jpg)
and [slot recovery](sim-recovery.jpg). The title cards show only travelers
from the simulator test directory.

## Flags and the job board

The map test selects [Blue shell](sim-flag-choice.jpg), saves and follows
the flag, opens the flag list and chooses [Keep it](sim-keep-a-flag.jpg)
before testing removal. Scout accepts [A pot of blue](sim-accepted-job.jpg)
and returns the job to the board using the confirmation.

## Material and touch comparisons

The following captures came from the macOS Metal journey runner. They use
High at 2034 × 1398 with the original campaign, saved states and clock.
The JPEGs are scaled to 1356 pixels wide. UIKit overlays appear only in
the simulator captures above.

| Checkpoint | What to inspect |
|---|---|
| [The village forge](metal-gravel.jpg) | Gravel, warm ground light and shadows |
| [The west road](metal-trail.jpg) | Grass and stone textures, foliage and bow |
| [Minnow bend](metal-tackle.jpg) | Reflected bridge, flexible cane and tappable float |
| [Minnow bend in rain](metal-rain.jpg) | Drop impacts, rain and wet highlights |
| [Paper Lock](metal-lock.jpg) | Boat over the lift, level markers and hint |
| [The Eighth Window](metal-window.jpg) | Turn buttons, puzzle and ring alignment |

The last three use 279 pixels of left inset and 60 pixels at the bottom.

## Timber, stone and the orchard

These High captures use the same Mac runner, resolution and JPEG scale.

| Checkpoint | Detail |
|---|---|
| [Talla at the anvil](metal-casement.jpg) | Sill, glazing bars, plaster, paving and the canopy |
| [Orrin at the bell](metal-valley.jpg) | Slate courses, ridge caps and chimney behind Orrin |
| [West road in leaf](metal-crowns.jpg) | Branches, tree roots, fir sprays and ground detail |

The same [west road before](metal-west-road-before.jpg) and
[after](metal-west-road-after.jpg) show the new fir branches at the
right. In [Scout’s garden](metal-scout-orchard.jpg), follow the reticle
up to the folded leaves. All three use the cover size on the Mac Metal
host at High. The travel buttons are drawn separately by UIKit.

## Compact phone

iPhone 13 mini simulator on iOS 27.3. [Travel](sim-compact-brindlewick.jpg)
and [expanded Gear](sim-compact-camera-and-gear.jpg) show the distance
to the bell clear of the wrapped controls.

## Tablet

The iPad mini simulator shows [travel](sim-tablet-brindlewick.jpg)
and [route inspection](sim-tablet-route-inspection.jpg). The route is
drawn from the actual guide. Its gold cursor is between the start and
the first stop.

## Local lighting and effects

Matched High views from the Metal replay host at 2034 × 1398, reduced to
1356 pixels wide. Compare the earlier [anvil view](metal-casement.jpg)
with [the working forge](metal-fire.jpg). The [night street](metal-lamps.jpg)
shows the window light and chimney smoke. A [perfect guard](metal-impact.jpg)
lights the nearby grass, blade and shield.

## Character detail

[The apprentice](metal-pip.jpg) and [the smith](metal-talla.jpg) show
the curved face panels in conversation. Compare the [equipped traveler](metal-night-kit.jpg)
with the [earlier night view](metal-lamps.jpg) for the changes to the
hair, tunic, cuffs, boots and sword. These are High Mac Metal captures.

## Touch activities

High Metal frames at 2034 × 1398, reduced to 1050 pixels wide. Inspect
[the pinned crossing](metal-crossings.jpg), [the button boat](metal-quay.jpg),
[the water clock](metal-water-clock.jpg) and [wall and roof colors](metal-room-to-grow.jpg).
The replay checks both the coordinates and the results of the taps.

## Doorway framing

Release on the Duo simulator. Walk to the [cottage exit](sim-duo-cottage-exit.jpg),
open [Gear outside](sim-duo-field-equipment.jpg) and see the
[staff impact](sim-duo-after-casting.jpg). The prompt remains below the
action, clear of the movement pad and the expanded controls.

## Shadow detail

Compare the same west road view with the [original single shadow map](metal-road-before.jpg)
and the [two ranges](metal-road-cascades.jpg). Look to the right of the
traveler on the gravel for the individual shadows of the arrows. Both
frames use High and are shown at 1600 pixels wide. On a compact phone the
[staff impact](sim-compact-after-casting.jpg) shows the touch controls
around the same over-the-shoulder camera.

## Ground cover

Compare the [west road](metal-road-cascades.jpg) with [the new verges](metal-meadow.jpg).
The [cottage lawn](metal-cottage-meadow.jpg) shows the open petals in
the foreground and the [forest fight](metal-understory.jpg) shows the
ferns in deep shade. The new frames are High captures reduced from
2034 × 1398 to 1356 pixels wide.

## Weather

The [rain in town](metal-puddles.jpg) shows the wet road and cloud cover.
Compare [evening](metal-evening.jpg) with the lights on and
[the snowman](metal-ice.jpg) during snowfall. All three are High captures
from the same Metal replay tool, scaled from 2034 × 1398 to 1356 pixels wide.

## Compact touch panels

Release on the iPhone 13 mini simulator, using Scout and a new traveler.
The board keeps the selected slip visible while the list scrolls. Place
filters reflect only the player's current discoveries.

| Menus | Reading and travel |
|---|---|
| [![Pause](sim-compact-pause-menu.jpg)](sim-compact-pause-menu.jpg) | [![Work](sim-compact-work.jpg)](sim-compact-work.jpg) |
| [![Settings](sim-compact-game-settings.jpg)](sim-compact-game-settings.jpg) | [![People after a scroll](sim-compact-people.jpg)](sim-compact-people.jpg) |
| [![Quests](sim-compact-quest-filters.jpg)](sim-compact-quest-filters.jpg) | [![Places](sim-compact-places.jpg)](sim-compact-places.jpg) |

## Survey and route detail

Release on the iPhone Duo simulator. The village and regional views show the
same ground at different scales. On this safe area the nearest Waypoints
view covers 132 metres horizontally and 128 metres vertically.

| Chart | Touch interaction |
|---|---|
| [![Village](sim-duo-village.jpg)](sim-duo-village.jpg) | [![Closest zoom](sim-duo-brindlewick-close.jpg)](sim-duo-brindlewick-close.jpg) |
| [![Regions](sim-duo-regions.jpg)](sim-duo-regions.jpg) | [![Route inspection](sim-duo-route-inspection.jpg)](sim-duo-route-inspection.jpg) |
| [![Flag choice](sim-duo-flag-choice.jpg)](sim-duo-flag-choice.jpg) | [![Signed notice](sim-duo-notices-after-drag.jpg)](sim-duo-notices-after-drag.jpg) |

## Travelers

From the iPhone 13 mini simulator. The fitting room and the equipment
panels render the real character. Both a held erasure and a restore were
tested on a separate journey with Rio.

| Pick a traveler | Inspect a detail |
|---|---|
| [![Face](sim-compact-face-and-clothing.jpg)](sim-compact-face-and-clothing.jpg) | [![Turn by touch](sim-compact-turn-by-touch.jpg)](sim-compact-turn-by-touch.jpg) |
| [![Cloak sign](sim-compact-cloak-sign.jpg)](sim-compact-cloak-sign.jpg) | [![Naming](sim-compact-traveler-name.jpg)](sim-compact-traveler-name.jpg) |
| [![Hold confirmation](sim-compact-hold-confirmation.jpg)](sim-compact-hold-confirmation.jpg) | [![Recovery](sim-compact-recovery.jpg)](sim-compact-recovery.jpg) |

## Scout's book

The compact phone's equipped journey uses a separate test save.
Scout tries a bow, checks a skill and previews two outfits. The last
two rows show the companion book and a name change in the test copy.

| Book | Detail |
|---|---|
| [![Journal](sim-compact-book.jpg)](sim-compact-book.jpg) | [![Ash bow](sim-compact-ash-bow.jpg)](sim-compact-ash-bow.jpg) |
| [![Skills](sim-compact-skills.jpg)](sim-compact-skills.jpg) | [![Outfits](sim-compact-outfit-preview.jpg)](sim-compact-outfit-preview.jpg) |
| [![Scrolled wardrobe](sim-compact-outfits-after-drag.jpg)](sim-compact-outfits-after-drag.jpg) | [![Quilt](sim-compact-quilt.jpg)](sim-compact-quilt.jpg) |
| [![Friends](sim-compact-companions.jpg)](sim-compact-companions.jpg) | [![Notes](sim-compact-companion-notes.jpg)](sim-compact-companion-notes.jpg) |

## Cloth in motion

The road image shows the Ash bow case, stitched bands, arrow feathers
and the moving cloak at High. The Ultra preview shows all 18 story
diamonds on Patchwork. Both are offscreen Metal captures on the Mac.

| West road | Fitting room |
|---|---|
| [![Ash bow and quiver](metal-ash-quiver.jpg)](metal-ash-quiver.jpg) | [![Patchwork](metal-patchwork.jpg)](metal-patchwork.jpg) |

## Combat lessons and crafting

Pause during contact, scrub through the strike, or drag the fighter to
turn the scene. These Metal views show the staff's light, the hammer's
impact trail and Talla's live list of requirements in the Scout save.

| Kindle | Great Toll |
|---|---|
| [![Staff](metal-kindle.jpg)](metal-kindle.jpg) | [![Hammer](metal-great-toll.jpg)](metal-great-toll.jpg) |

| Talla's forge | Supplies for a Bell maul |
|---|---|
| [![Smith](metal-smith.jpg)](metal-smith.jpg) | [![Recipe](metal-recipe.jpg)](metal-recipe.jpg) |

The Release build on the Duo simulator shows the same paused bow pose
from two angles. Scout can also set a quick item or scroll to see how
many crafting materials are in storage.

| Release on Duo | After a drag |
|---|---|
| [![Timing](sim-duo-draw-timing.jpg)](sim-duo-draw-timing.jpg) | [![Angle](sim-duo-draw-angle.jpg)](sim-duo-draw-angle.jpg) |
| [![Bag](sim-duo-supplies.jpg)](sim-duo-supplies.jpg) | [![Storage](sim-duo-supply-storage.jpg)](sim-duo-supply-storage.jpg) |

## Pretty things

The fitting room uses the live traveler and companion models. Turn them
to see the light across the straw brim, the spinning blade above the cap
and the way the antler ribbons move. These are High Metal captures.

| Traveler | Friends |
|---|---|
| [![Straw hat](metal-straw.jpg)](metal-straw.jpg) | [![Rowan](metal-antlers.jpg)](metal-antlers.jpg) |
| [![Propeller](metal-propeller.jpg)](metal-propeller.jpg) | [![Crown](metal-bellwing.jpg)](metal-bellwing.jpg) |

## Business and deliveries

The repair list compares the cost of opening the inn with what the
traveler can cover from the pack. The pantry shows both inventories.
The first Metal frame comes from `dinah`, the rest from `odyssey`.

| Estimate | Pantry |
|---|---|
| [![Inn repairs](metal-quote.jpg)](metal-quote.jpg) | [![Cottage](metal-store.jpg)](metal-store.jpg) |

| Basket | Bill |
|---|---|
| [![Choose goods](metal-basket.jpg)](metal-basket.jpg) | [![Confirm payment](metal-invoice.jpg)](metal-invoice.jpg) |

## Through the mill windows

The cottage and the Copper Kettle share a window design. The morning
sun falls across two different woven rugs. The second row follows the
same Scout save through the afternoon and night at a fixed camera.
These frames use High at 2034 × 1398 before scaling for the gallery.

| Brindlewick at 06:22 | Hillside at 08:50 |
|---|---|
| [![The Copper Kettle](metal-kettle.jpg)](metal-kettle.jpg) | [![Window light on the floor](metal-morning.jpg)](metal-morning.jpg) |

| Scout at 16:00 | Scout at 23:00 |
|---|---|
| [![Afternoon](metal-glass.jpg)](metal-glass.jpg) | [![Night](metal-late.jpg)](metal-late.jpg) |

## Footsteps

Frames from the lossless Metal motion recordings at 1080 × 742.
In Brindlewick the heel throws up drops and a pair of rings. In the
snow behind Izzy, the surface keeps the tread of each boot.

| Run through the rain | Snow at the weather station |
|---|---|
| [![Rain splash](metal-splashes.jpg)](metal-splashes.jpg) | [![Boot prints](metal-bootprints.jpg)](metal-bootprints.jpg) |

## Passing the weather station

The weather station walk uses the full 2034 × 1398 target. The screen
pattern reduces foreground coverage only where Izzy moves into the line
of sight. The shadow stays on the snow as the traveler turns back.

| Turning past Izzy | Looking back |
|---|---|
| [![Near the lens](metal-passing.jpg)](metal-passing.jpg) | [![Clear of the camera](metal-station.jpg)](metal-station.jpg) |

## Talking with Orrin

The first four frames follow a new character on the Duo simulator.
The last two show the live choices at the breakfast table and in the
loft, rendered on the Mac with the same point scale and safe area.

| Starting a conversation | Choosing a question |
|---|---|
| [![Orrin](sim-duo-orrin-at-the-bell.jpg)](sim-duo-orrin-at-the-bell.jpg) | [![Questions](sim-duo-orrin-questions.jpg)](sim-duo-orrin-questions.jpg) |
| [![A reply](sim-duo-orrin-answers.jpg)](sim-duo-orrin-answers.jpg) | [![First morning stitched](sim-duo-first-morning.jpg)](sim-duo-first-morning.jpg) |
| [![Mark for the handle](metal-table-choices.jpg)](metal-table-choices.jpg) | [![Paint the cups](metal-cups.jpg)](metal-cups.jpg) |

## World chart

The upper row shows the opening journey in the Duo simulator. The lower
row uses the real day-out route in the offscreen Metal runner at Duo
dimensions. Those stops include late-game destinations. The last two
images show Closer and Stops on the compact simulator.

| Chart | Places |
|---|---|
| [![The world](sim-duo-the-world.jpg)](sim-duo-the-world.jpg) | [![Opening list](sim-duo-world-places.jpg)](sim-duo-world-places.jpg) |
| [![Waybells](metal-waybells.jpg)](metal-waybells.jpg) | [![Waybell list](metal-waybell-index.jpg)](metal-waybell-index.jpg) |
| [![Closer](sim-mini-closer.jpg)](sim-mini-closer.jpg) | [![Local stops](sim-mini-local-stops.jpg)](sim-mini-local-stops.jpg) |

## Quilt reader

| Duo simulator | Metal replay with eleven heard stories |
|---|---|
| [![Vico](sim-duo-quilt-stories.jpg)](sim-duo-quilt-stories.jpg) | [![Fen](metal-fens-quilt.jpg)](metal-fens-quilt.jpg) |

## Nearby people and creatures

High on the offscreen Mac Metal renderer. These four 2034 × 1398
captures from the original journeys are scaled to 1552 pixels wide.
The people and creatures use the curved Metal meshes and the traveler
keeps the animated cloak and separate leather case.

| Talla by the forge | Ivi at the village gate |
|---|---|
| [![Talla](metal-smith-hair.jpg)](metal-smith-hair.jpg) | [![Ivi](metal-copper-comb.jpg)](metal-copper-comb.jpg) |
| Hound about to lunge | Traveler on the road |
| [![Hound](metal-hound-lunge.jpg)](metal-hound-lunge.jpg) | [![Traveler](metal-cape-and-case.jpg)](metal-cape-and-case.jpg) |

## Holding a shot

These simulator captures show the aim after a drag from Draw. The gold
ring indicates full draw, and the release cue occupies the weapon strip.
The shot is still nocked in all three views. Each JPEG is 1356 pixels wide.

| iPhone 13 mini | Duo | iPad mini |
|---|---|---|
| [![Compact](sim-compact-bow-hold.jpg)](sim-compact-bow-hold.jpg) | [![Duo](sim-duo-bow-hold.jpg)](sim-duo-bow-hold.jpg) | [![Tablet](sim-tablet-bow-hold.jpg)](sim-tablet-bow-hold.jpg) |

The release shows Cinder on the left, Reed on the path and the blue
marker near the bottom-right corner. The second view uses the same Scout
journey in first person with the camera turned back toward the cottage.

| Duo simulator after release | Offscreen Metal, first person |
|---|---|
| [![Release](sim-duo-aimed-release.jpg)](sim-duo-aimed-release.jpg) | [![First person](metal-first-draw.jpg)](metal-first-draw.jpg) |

## Duo cover control placement

Run and Guard travel with the action cluster. The free stick on the
other side can trigger a sprint on its own. Both captures come from
the Release Duo simulator at the end of an extended drag.

| Left stick | Right stick |
|---|---|
| [![Left stick](sim-duo-stick-travel.jpg)](sim-duo-stick-travel.jpg) | [![Right stick](sim-duo-right-stick-travel.jpg)](sim-duo-right-stick-travel.jpg) |

[Arrange controls](sim-duo-arrange-controls.jpg) and
[the adjusted layout](sim-duo-adjusted-controls.jpg) were captured
in the Release app on the Duo simulator. The second view shows the
result of dragging the stick, swapping Jump and Dodge, reducing the
center size and changing visibility. The test checks the placement
in the cottage after relaunch, then restores the default.

The cover supports both [camera left](sim-duo-cottage-left.jpg) and
[camera right](sim-duo-cottage-right.jpg). The rank and save messages
at the bell sit below the objective, clear of the two people and the
conversation choices. The second view shows the full equipment tray.

| Approaching Orrin | Equipment and combat |
|---|---|
| [![Exploration rank](sim-duo-approach-to-the-bell.jpg)](sim-duo-approach-to-the-bell.jpg) | [![Gear open](sim-duo-field-equipment.jpg)](sim-duo-field-equipment.jpg) |

## Activities on the cover

Offscreen Metal at 2034 × 1398 with a leading camera inset. The controls
shown here come from the game panels. The keyboard uses the traveler's
earned instruments and tunes.

| The long road | Reflected light |
|---|---|
| [![Four lamps on the road](metal-long-road.jpg)](metal-long-road.jpg) | [![Water and tilt controls](metal-water-wall.jpg)](metal-water-wall.jpg) |
| [![Sasha rolling over](metal-roll-over.jpg)](metal-roll-over.jpg) | [![Bandstand keys](metal-keys.jpg)](metal-keys.jpg) |

## Switching sides

The Duo simulator saved this [right-stick layout](sim-duo-right-stick-arrangement.jpg),
relaunched and walked outside. The field view looks over the other shoulder
to keep the traveler clear of the combat buttons.

| Open Gear | After releasing the arrow |
|---|---|
| [![Gear on the left](sim-duo-right-stick-equipment.jpg)](sim-duo-right-stick-equipment.jpg) | [![Bow on the left](sim-duo-right-stick-bow.jpg)](sim-duo-right-stick-bow.jpg) |

## The high road

The first three images are from the same delivery on the Duo simulator.
The race and Snaplock passes use the Mac Metal renderer at cover resolution.

| Choosing a dragon | Aiming the lamps |
|---|---|
| [![Dragon and route controls](sim-duo-dragon-mail.jpg)](sim-duo-dragon-mail.jpg) | [![Selected lamp and gold links](sim-duo-linked-lamps.jpg)](sim-duo-linked-lamps.jpg) |
| [![The other side of the first reply](sim-duo-first-delivery.jpg)](sim-duo-first-delivery.jpg) | [![The shuttle race](metal-weather-race.jpg)](metal-weather-race.jpg) |
| [![Guarding a lamp from Snaplock](metal-flight-guard.jpg)](metal-flight-guard.jpg) | |

## Shop counters and cottage activities

The Metal replay runner drew these scenes at 2034 × 1398 with the Duo
cover's leading safe inset. The images here are scaled to 1356 × 932.
They show the real campaign state on the Mac host.

| At work | After hours |
|---|---|
| [![Inn ledger and pantry](metal-inn-ledger.jpg)](metal-inn-ledger.jpg) | [![Room colors](metal-room-colors.jpg)](metal-room-colors.jpg) |
| [![Caravan share](metal-caravan-ledger.jpg)](metal-caravan-ledger.jpg) | [![Night glass](metal-night-glass.jpg)](metal-night-glass.jpg) |
| | [![Jigsaw](metal-jigsaw.jpg)](metal-jigsaw.jpg) |

## Investigations

The Metal host rendered these three campaign moments with the Duo
cover geometry at 2034 × 1398. The gallery uses 1356 × 932 copies.

| Comparing notes | Adjusting a hand |
|---|---|
| [![Pin and compare](metal-pinned-evidence.jpg)](metal-pinned-evidence.jpg) | [![Adjust the clock](metal-clock-hands.jpg)](metal-clock-hands.jpg) |
| [![The second boat](metal-weigh-boat.jpg)](metal-weigh-boat.jpg) | |

## Interiors

The Mac Metal replay host rendered these campaign moments at 2034 × 1398
using the cover safe area and High settings. These 1356 × 932 copies show
the game HUD. The live UIKit movement and action controls appear only
in simulator and device captures.

| In the vault | Light through the north arch |
|---|---|
| [![Guardian of the vault](metal-vault.jpg)](metal-vault.jpg) | [![Tall windows and the north stair](metal-north-arch.jpg)](metal-north-arch.jpg) |
| [![The Hanging Sky](metal-hanging-sky.jpg)](metal-hanging-sky.jpg) | [![Vesper at the meridian](metal-meridian.jpg)](metal-meridian.jpg) |
| [![Willowwood](metal-willowwood.jpg)](metal-willowwood.jpg) | [![Bells on the prism walk](metal-choir-loft.jpg)](metal-choir-loft.jpg) |

| Mill and fireside | Shops in Brindlewick |
|---|---|
| [![The white windmill](metal-windmill.jpg)](metal-windmill.jpg) | [![The Sugar Mouse](metal-sugar-mouse.jpg)](metal-sugar-mouse.jpg) |
| [![The Snug](metal-snug.jpg)](metal-snug.jpg) | [![Talla's Kitchen](metal-tallas-kitchen.jpg)](metal-tallas-kitchen.jpg) |

## Cradle Hall on the cover

The Duo simulator continued a real journey at the last stone, woke
the keeper and fought with the Spark staff and Ash bow. The quest
and the loss of health persisted after saving and returning to the title.
These captures include the UIKit controls.

| Before tapping the Sun stone | Opening the seal |
|---|---|
| [![Cradle Hall](sim-duo-cradle-hall.jpg)](sim-duo-cradle-hall.jpg) | [![Three standing medallions](sim-duo-waking-the-keeper.jpg)](sim-duo-waking-the-keeper.jpg) |
| [![View over the folded stones](sim-duo-brass-keeper.jpg)](sim-duo-brass-keeper.jpg) | [![Nest objective on reload](sim-duo-hall-after-reload.jpg)](sim-duo-hall-after-reload.jpg) |

The Metal replay host follows another approach to the keeper. The
gold timer builds above the health bar before the wave reaches the player.

| Warning | Jump |
|---|---|
| [![Wave windup](metal-vault-warning.jpg)](metal-vault-warning.jpg) | [![Clearing the wave](metal-vault-jump.jpg)](metal-vault-jump.jpg) |

## One thumb for Guard and skills

Release on the Duo simulator with Scout. The temporary skill name takes
the place of Attack. Hiding the permanent names leaves room for larger
icons on either side of the screen.

| Hold Guard, slide to Starweave | Right stick with names off |
|---|---|
| ![Starweave in the field](sim-duo-guard-skill.jpg) | ![Right stick in Brindlewick](sim-icons-right-stick-travel.jpg) |

[Arrange controls with names off](sim-icons-adjusted-controls.jpg)

## Gold corners and Emberfall

Metal replays at the Duo cover size. Direct taps follow the reachable
planks and the moving carts. These views show the earned state from
`yard` and `hammer`.

| Dot holds the lamp | Grip preview |
|---|---|
| ![One more step after Brace](metal-bridge-brace.jpg) | ![Reed grip above Sunsteel](metal-blade-grip.jpg) |
| ![Selecting a stone](metal-ember-carts.jpg) | ![Working the bellows](metal-ember-forge.jpg) |

## Warm Rock and Hop Hill

The `wings` Metal run at 2034 × 1398. The upper choice in class follows
the sequence. The move buttons below keep their order. The drawer
close-up leaves room for a label to fall in front of the handle.

| Woven basket and rocking egg | Hatchlings copying the teacher |
|---|---|
| ![Five nest items](metal-egg.jpg) | ![Mind the Curtains](metal-lesson.jpg) |
| ![Cinder on Hop Hill](metal-pick-flyer.jpg) | ![The wrong tag falls](metal-drawer-fall.jpg) |

## Skating, travel and the river

The cover simulator shows the whole ice board between the header and
buttons. The next picture follows the last sun. The combat pair shows
the ordinary and mirrored layouts, including the optional icons-only
setting. The last two pictures use a compact Metal replay.

| Mirror Lake | Return to the pier |
|---|---|
| ![A hint points up the lake](sim-cover-first-glide.jpg) | ![Three suns collected](sim-cover-three-suns.jpg) |
| ![Guard and Starweave](sim-cover-guard-starweave.jpg) | ![Stick on the right, icons enlarged](sim-cover-right-stick-travel.jpg) |
| ![West cistern before the first turn](metal-cistern.jpg) | ![All six pigeonholes](metal-sorting.jpg) |

## Island skies

The same `hereicome` journey on the Metal host at 2034 × 1398, High.
The stars in the second view appear only after the story reveal.

| Teapot flight | The returned stars |
|---|---|
| ![Steam rings above Halfway Rock](metal-steam-sky.jpg) | ![Stars around the kettle](metal-isle-stars.jpg) |
| ![Topsy at sunset](metal-traveler-sunset.jpg) | ![Diving at High Tide](metal-undersea.jpg) |

## Shading below furniture and Tuck’s mirrors

The host views use High at the cover resolution. Look below the stools
and along the underside of the benches. The simulator views show the
last mirror in the lesson and the saved choice after returning to
Hushwater.

| Copper Kettle | Willowwood School |
|---|---|
| [![Stools and table legs](metal-kettle-floor.jpg)](metal-kettle-floor.jpg) | [![Benches and empty desks](metal-willow-school.jpg)](metal-willow-school.jpg) |

| Hushwater | Saved technique |
|---|---|
| [![Pan three in gold](sim-duo-bend-the-light.jpg)](sim-duo-bend-the-light.jpg) | [![Flash is current](sim-duo-flash-after-reload.jpg)](sim-duo-flash-after-reload.jpg) |

## Combat reach

Release simulator captures with the default button size. The large button
takes the equipped weapon. The positions around it stay fixed.

| Duo cover with blade | Duo cover with staff |
|---|---|
| [![Blade and upper arc](sim-duo-arc-blade-controls.jpg)](sim-duo-arc-blade-controls.jpg) | [![Staff on the center control](sim-duo-arc-staff-controls.jpg)](sim-duo-arc-staff-controls.jpg) |

| Compact left stick | Compact right stick with names hidden |
|---|---|
| [![Stick and cast](sim-compact-arc-stick-travel.jpg)](sim-compact-arc-stick-travel.jpg) | [![Mirrored controls](sim-compact-arc-right-stick-travel.jpg)](sim-compact-arc-right-stick-travel.jpg) |

## Touch puzzle boards

Mac Metal captures at the compact phone aspect ratio. The dial shows
a failed test. The sled shows the fare before the move is confirmed.

| Seal | Hares’ Turn |
|---|---|
| [![Choosing a hand](metal-seal-hands.jpg)](metal-seal-hands.jpg) | [![Linked mirrors](metal-skyline.jpg)](metal-skyline.jpg) |

| White Road | Old Bell |
|---|---|
| [![Price at the next post](metal-sled-fare.jpg)](metal-sled-fare.jpg) | [![Shaping the pot](metal-potter-wheel.jpg)](metal-potter-wheel.jpg) |

## Rotating a keepsake

[![The Last Bell in the display case](metal-last-bell.jpg)](metal-last-bell.jpg)

Mac Metal at 1624 × 750. Tap a relic in the tray, swipe the object to
turn it or tap the bottom actions to read the story and practical note.

## Cooking, glass and the river compass

Release on the Duo cover simulator. Each pair comes from a single
journey. The last pair spans a termination and a fresh launch.

| First pot | Recipe with an item in the pantry |
|---|---|
| [![The copper pot](sim-duo-visit-honey-and-starblooms.jpg)](sim-duo-visit-honey-and-starblooms.jpg) | [![Cookbook](sim-duo-visit-second-pot.jpg)](sim-duo-visit-second-pot.jpg) |

| Glass drum hint | Connected circuit |
|---|---|
| [![Five pipe tiles](sim-duo-visit-glass-drum-hint.jpg)](sim-duo-visit-glass-drum-hint.jpg) | [![Ready to listen](sim-duo-visit-glass-connected.jpg)](sim-duo-visit-glass-connected.jpg) |

| Review before choosing | The school after reload |
|---|---|
| [![School or farm](sim-duo-visit-school-water-warning.jpg)](sim-duo-visit-school-water-warning.jpg) | [![Checking the water](sim-duo-visit-school-landing-after-reload.jpg)](sim-duo-visit-school-landing-after-reload.jpg) |

## Leaving Hillside

Same camera position in game as [the earlier cover pair](#combat-reach).
A higher eye keeps the boots in frame under the cedar awning. The view
settles as Scout reaches the orchard.

| Blade | Staff |
|---|---|
| [![Blade at the cottage](sim-duo-porch-blade-controls.jpg)](sim-duo-porch-blade-controls.jpg) | [![Staff at the cottage](sim-duo-porch-staff-controls.jpg)](sim-duo-porch-staff-controls.jpg) |

## Light through the glass

Matching views at the first step through each door in Odyssey. The Metal
host used the cover dimensions at High. The left column shows the West
Window at 09:00, the willow nursery and galley at 16:00. The right column
shows each room at 23:00, with the same furniture, gear and camera.

| Sunlight | Night |
|---|---|
| [![Sun across the writing table](metal-west-light.jpg)](metal-west-light.jpg) | [![The skyline after dark](metal-west-evening.jpg)](metal-west-evening.jpg) |
| [![Light through the nursery ribs](metal-willow-light.jpg)](metal-willow-light.jpg) | [![Cool light between the beds](metal-willow-evening.jpg)](metal-willow-evening.jpg) |
| [![Portholes and copper pot](metal-galley-light.jpg)](metal-galley-light.jpg) | [![Below deck under the lanterns](metal-galley-evening.jpg)](metal-galley-evening.jpg) |

## Hair and equipment

The Metal host opens the actual appearance panel at the cover size on
High, uses Zoom, cycles through the seven styles and turns each one.

| Knot | Waves |
|---|---|
| [![Knot seen from the back](metal-ribbon-knot.jpg)](metal-ribbon-knot.jpg) | [![The locks below the crown](metal-travel-waves.jpg)](metal-travel-waves.jpg) |

| Plaits | Curls |
|---|---|
| [![Plaits and gold bands](metal-travel-plaits.jpg)](metal-travel-plaits.jpg) | [![Rounded curls](metal-travel-curls.jpg)](metal-travel-curls.jpg) |

[Scout leaving Hillside with the Ash bow](metal-ribbon-field.jpg) shows
the hair, ribbon and quiver together with both companions.

## Eyelids in motion

Three frames from the same fitting room blink, sampled on the Metal
host at 120 Hz. The host checks all nine positions.

| Open | Halfway | Closed |
|---|---|---|
| [![Open](metal-blink-open.jpg)](metal-blink-open.jpg) | [![Halfway](metal-blink-mid.jpg)](metal-blink-mid.jpg) | [![Closed](metal-blink-shut.jpg)](metal-blink-shut.jpg) |

## Slopes and surface finishes

Direct Metal captures at the first controllable moment on High. The
landing is four metres above the bottom of Rain Stair. The view at
the press shows the weave continuing from the flat run onto the ramp.

| Rain Stair | Hall of the Last Watch |
|---|---|
| [![Top landing](metal-stair-landing.jpg)](metal-stair-landing.jpg) | [![Red pillars in the floor](metal-watch-floor.jpg)](metal-watch-floor.jpg) |
| **The Night Printer** | **The Tide Caves** |
| [![Woven runner](metal-press-ribbon.jpg)](metal-press-ribbon.jpg) | [![Reflections on slate](metal-tide-floor.jpg)](metal-tide-floor.jpg) |

## Changing weapons while steering

On a Duo cover you can keep your thumb on the stick while switching
weapons with the other hand. Drag from Gear or tap it once and choose.
The right-stick example uses icons. The left-stick example has labels
and a traveler who earned the Bell maul.

| Left stick, four weapons | Right stick, three weapons |
|---|---|
| [![Gear above Attack](sim-duo-four-earned-weapons.jpg)](sim-duo-four-earned-weapons.jpg) | [![Gear above the left thumb](sim-duo-right-stick-equipment.jpg)](sim-duo-right-stick-equipment.jpg) |

## Choosing a weapon

These earlier compact simulator captures show Scout's three weapons and the
set earned on the treasure journey. Gear can be tapped or held and
dragged to a weapon. The selected item has a check mark.

| Scout outside Hillside | After Talla’s forge |
|---|---|
| [![Scout’s open Gear controls](sim-compact-field-equipment.jpg)](sim-compact-field-equipment.jpg) | [![The four earned weapons](sim-compact-four-earned-weapons.jpg)](sim-compact-four-earned-weapons.jpg) |
| After sliding to the maul | The clue inside the rock |
| [![Bell maul at the river](sim-compact-maul-at-the-river.jpg)](sim-compact-maul-at-the-river.jpg) | [![First Number Nine clue](sim-compact-inside-the-rock.jpg)](sim-compact-inside-the-rock.jpg) |

## Shadows from room lights

December 31, High on the Metal host. Each row uses the same save,
clock, entrance and camera position. Look to the right of the waybell
in the Low Crypt and beneath the workbench in the Boat House.

| Camera depth and floor shading | With the room geometry between the light and the surface |
|---|---|
| [![Low Crypt before](metal-lamps-low-crypt-before.jpg)](metal-lamps-low-crypt-before.jpg) | [![Low Crypt after](metal-lamps-low-crypt-after.jpg)](metal-lamps-low-crypt-after.jpg) |
| [![Boat House before](metal-lamps-boat-house-before.jpg)](metal-lamps-boat-house-before.jpg) | [![Boat House after](metal-lamps-boat-house-after.jpg)](metal-lamps-boat-house-after.jpg) |

## Touch feedback

The Duo Release simulator captured the [haptics switch](sim-duo-touch-feedback-off.jpg)
after turning it off. The [paired grips](#switching-sides) and
[doorway views](#leaving-hillside) now show the direct weapon tray
and new tree detail. See [the gesture tests](../VALIDATION-1.x.md#haptics-cover-and-preserved-saves)
for timing.

## Palace walls and stained glass

December 31 Metal host captures on High at 2034 × 1398. The traveler,
camera and game clock match within each pair. In the court, follow the
line of the wall just above the floor and the distant lights beside
the flues. In the vault, look below the bottom edges of the windows.

| Earlier Inverted Court | Inverted Court with the lower walls and pendants |
|---|---|
| [![Old court](metal-court-old.jpg)](metal-court-old.jpg) | [![Window bays across the court](metal-court-light.jpg)](metal-court-light.jpg) |
| **Earlier plumb vault** | **Plumb vault with leaded glass and framed stonework** |
| [![Old vault](metal-plumb-old.jpg)](metal-plumb-old.jpg) | [![Rings and pendants](metal-plumb-light.jpg)](metal-plumb-light.jpg) |
| **The House of Winter** | **The lower regulator** |
| [![View above the glass](metal-council-light.jpg)](metal-council-light.jpg) | [![Bell crews and scales](metal-regulator-light.jpg)](metal-regulator-light.jpg) |
| **Sounding well at noon** | **Sounding well at 23:00** |
| [![Sunlight on the floor](metal-well-noon.jpg)](metal-well-noon.jpg) | [![Night glass](metal-well-night.jpg)](metal-well-night.jpg) |

The new [lighting test](../VALIDATION-1.x.md#the-abbey-works-and-palace)
also exercises the furnace, the flooded store, the relay room and the
walks above and below the Abbey.

## Calling for Tick

These are touch captures from the 2.0 campaign in the iPhone Duo
simulator. The camera turns toward the ring on entry. Guard, Cut,
Spark and Arrow occupy the combat positions. The header keeps the
windup, remaining feathers and the move the Captain expects together.

| At the rail | Watch the wing | After a counter |
|---|---|---|
| [![Call for Tick](sim-duo-at-the-rail.jpg)](sim-duo-at-the-rail.jpg) | [![The Captain winds up](sim-duo-calling-tick.jpg)](sim-duo-calling-tick.jpg) | [![Five feathers remaining](sim-duo-tick-takes-a-turn.jpg)](sim-duo-tick-takes-a-turn.jpg) |

## Longwatch and the returning traveler

The onelamp journey reached Owlhold with the sword and armor earned
in the story. The simulator opened the save through Continue, used
the field prompt to read the recap and opened Pack by touch.

| Back in Owlhold | The recap | Pack |
|---|---|---|
| [![Owlhold with Longwatch](sim-duo-returning-to-owlhold.jpg)](sim-duo-returning-to-owlhold.jpg) | [![Recent progress](sim-duo-the-journey-so-far.jpg)](sim-duo-the-journey-so-far.jpg) | [![The Warden's plate](sim-duo-carrying-longwatch.jpg)](sim-duo-carrying-longwatch.jpg) |

## All nine weapons

One simulator traveler earned all four treasure weapons and Longwatch
on the same journey. Tap either named alternative on the right.
The character in the mirror carries the selected weapon. Heavier
equipment can be inspected by turning the model with a finger.

| Three swords | Bodkin | Number Nine |
|---|---|---|
| [![Two direct choices](sim-duo-all-three-swords.jpg)](sim-duo-all-three-swords.jpg) | [![Dame Pipkin's blade](sim-duo-bodkin.jpg)](sim-duo-bodkin.jpg) | [![Number Nine maul](sim-duo-number-nine.jpg)](sim-duo-number-nine.jpg) |

## Pointing at people and notice boards

Duo simulator, Release. A press and a camera drag over Orrin left him
in the square. Tapping his visible body then started the conversation.

| Beside the bell | After tapping Orrin |
|---|---|
| ![Orrin in the square](sim-duo-orrin-in-hearthvale.jpg) | ![Talking to Orrin](sim-duo-orrin-by-touch.jpg) |

On another walk, a tap on the posted papers opened the board. After
selecting The Forgotten Waterworks and swiping the list, the test used
**Follow + map** on the new selection.

| Papers on the tower | After scrolling | Route to the lead |
|---|---|---|
| ![Bell board in the square](sim-duo-papers-on-the-bell-tower.jpg) | ![Choosing The Twelfth Ring](sim-duo-bell-board-by-touch.jpg) | ![Directions to the honey trail](sim-duo-following-a-notice.jpg) |

## Friends at the hearth

Metal host, High, 2034 × 1398 at 678 × 466 points. These came from the
friends and homestead playthroughs. Turn the sitter with a horizontal drag.
Tap **Say hello** to see Sasha sit up and greet the traveler.

| Reed | Cinder | Stellum |
|---|---|---|
| [![Reed and leaf collar](metal-friends-reed.jpg)](metal-friends-reed.jpg) | [![Cinder with one wing raised](metal-friends-cinder.jpg)](metal-friends-cinder.jpg) | [![Stellum on the perch](metal-friends-stellum.jpg)](metal-friends-stellum.jpg) |

| Claude | Sasha | Andarna |
|---|---|---|
| [![Claude settling in](metal-friends-claude.jpg)](metal-friends-claude.jpg) | [![Sasha saying hello](metal-friends-sasha.jpg)](metal-friends-sasha.jpg) | [![Andarna by the salt crystals](metal-friends-andarna.jpg)](metal-friends-andarna.jpg) |

## The Low Crypt

On the earned `lowcrypt` journey a level 5 traveler enters the gallery,
passes three sentinels, meets Undertow and returns by the west passage.
All three columns use the same campaign, equipment, enemies and ticks.
The Mac rendered High at 2034 × 1398 with the measured left and bottom
insets. The gallery reduces the pictures to 1050 pixels across. These
are offscreen Metal captures. UIKit thumb controls reserve room in the
HUD but aren't composited into the image.

The middle column isolates the art and warnings. An independent build
used the new sources with `src/render/actors.c` and
`ios/Rendering/DFRenderer.c` from `aabd20e0`, retaining its eye and
projection. Use the final column to judge changes in framing, including
the post that obscured the second sentinel. The
[performance comparison](../PERFORMANCE.md#the-low-crypt) uses complete
builds.

| Encounter | aabd20e0 | Same lens with new art | New camera in play |
|---|---|---|---|
| Brass line | ![Original bell](metal-crypt-entry-old.jpg) | ![Warm landing, cold gallery](metal-crypt-entry-art.jpg) | [Walk the entrance](../BUILD.md#comparing-motion-at-60-and-120-hz) |
| Sentinel | ![Watch at the post](metal-crypt-sentinel-old.jpg) | ![Bolt, knocker and vented helm](metal-crypt-sentinel-art.jpg) | ![Second sentinel visible beyond the arch](metal-crypt-sentinel-play.jpg) |
| Undertow | ![Captain in the hall](metal-crypt-captain-old.jpg) | ![Bell, coral and reef beard](metal-crypt-captain-art.jpg) | ![Anchor visible over the crest](metal-crypt-captain-play.jpg) |
| Lantern wisp | ![Original lantern](metal-crypt-wisp-old.jpg) | ![Glass cage and incoming paths](metal-crypt-wisp-art.jpg) | ![Return passage](metal-crypt-wisp-play.jpg) |

The trophy view deliberately changes the camera. The extinguished
helmet on its peg replaces the view into the back of the traveler's hair.

| Original framing | The Tide Clasp |
|---|---|
| ![Original stand](metal-crypt-clasp-old.jpg) | ![The empty helmet](metal-crypt-clasp-play.jpg) |

The sequences below use each build's own framing at the **same ticks**.
Read each strip left to right. The first row in each pair is the
reference. These are 864 × 594 High recordings at 120 samples per
game second. For the full motion use the [replay procedure](../BUILD.md#comparing-motion-at-60-and-120-hz).

The blade crosses the captain's guard. He follows through with the
anchor on tick 57577. Ticks 57552, 57568, 57577 and 57594 show the
wind-up, counter, contact and recovery.

![Original stroke](metal-crypt-strike-old.jpg)
![Anchor and guard](metal-crypt-strike-play.jpg)

Ticks 57700, 57710, 57727 and 57743 show the interrupted second
wind-up. The bell rises while the lanterns answer. Read the summon
beside the captain. His anchor stays down after the interruption.

![Original summon](metal-crypt-summon-old.jpg)
![Ringing the lanterns](metal-crypt-summon-play.jpg)

The near edge of the floor warning can run below the screen at short
range. Close-hit flashes still wash out some armor detail. Check the
[open issues](../KNOWN_ISSUES.md) before accepting this fight on touch.

## The crypt on the cover

The January 1 UTC [Low Crypt journey](../VALIDATION.md#the-low-crypt-journey)
used the Duo simulator at 678 × 466 points, High quality. These are
full 2034 × 1398 game views reduced by half. The black Stop button is
part of the test instrument. It masks the enemy's name during this run.
The other controls are the ordinary touch HUD.

| Raised sword | Anchor | Lanterns |
|---|---|---|
| [![The sentinel's warning runs under the stick and Dodge](sim-crypt-sentinel.jpg)](sim-crypt-sentinel.jpg) | [![The captain raises the anchor in the last hall](sim-crypt-captain.jpg)](sim-crypt-captain.jpg) | [![Switch, a rank increase and the reward for a wisp appear together](sim-crypt-summon.jpg)](sim-crypt-summon.jpg) |

The orange arc remains visible in front of the traveler and passes
under both thumbs in the sentinel fight. The captain's anchor clears
the center, but the nearest part of the arc reaches the bottom edge.
Rank and reward notices compete with Switch just as the lanterns
arrive. Recheck these moments with the mirrored grip and bigger icons.
These are three different moments from a running app. Use the matched
[host captures](#the-low-crypt) to compare revisions.

## String, flight and impact

Metal host at 864 × 594, quality 2, sampled at 120 Hz. Both rows
use the same earned pilot, tick, equipment, pose and camera. First
person follows an independent copy of the ordinary game camera. The
upper row shows the earlier release and the lower the corrected one.
Read across from the last held sample to release and three samples
later. The arrow and ribbon used to persist even after the missile
left. These pictures show the game HUD without UIKit overlays.

![Glasswing, last draw and first flight from the same angle before and after](hunt-release.jpg)

The two quick releases with aim assistance moved the projected point
190 and 189 pixels before the change. They now move 12 and 13 pixels.
The canted upper limb still cuts across part of Glasswing's wing at
this angle. Further sight and aim testing should include moving targets,
narrow passages and climbing ground.

![Charged bird shot across water from the same view before and after](trail-release.jpg)

The charged release moved 127 pixels and now moves 21. The red and
gold target remains visible above the hand. The bottom edge crops the
drawing fingers. Check the cover with both thumb grips.

![Riposte preparation, tick five and tick seven from each camera](riposte-views.jpg)

Here the rows compare cameras on the same build, third person above
and first person below. At contact the flash and damage number appear
while the hand follows through. The sword tip reads more clearly from
the side. In first person it is foreshortened against a very angular
face and the guard fragments crowd the foreground. Keep the original
damage tick. Review wrist angle, finger wrap, blade carry and the
enemy's silhouette in the next motion pass.

## The march in the Low Crypt

[Watch the before and after at quarter speed](watch-march.mp4).
Left is the High build at `d1c7c4a9` with joint measurements added.
Right uses planted boots and articulated arms. The game supplied
the same 60 Hz camera in both runs. Each half is scaled from 864 × 594
to 576 × 396. The video plays all 226 selected frames at 15 per second,
without audio, generated frames or camera changes between takes.

* Ticks 56,645–56,750 show the next sentinel passing the pier.
  Watch the foot nearest the column, the weight coming over the raised
  knee and the sword dipping on alternate steps. The door still covers
  part of the legs head-on. Its face is easier to see from the side.
* Ticks 57,486–57,605 show Undertow clearing the pier and swinging
  the anchor. His hand now takes a curved path up around his shoulder.
  His bell stays in the other hand. The traveler's head still hides the
  nearest part of the captain at close range.

See [the joint checks](../VALIDATION.md#watching-the-boots) for all three
sentinels, the captain and the discarded trials. The comparison shows
the host renderer. Verify how well the movement reads at phone size.

[Compare the Low setting at half speed](watch-low.mp4). This repeats
both cuts at 512 × 352 per side with all 226 real Metal frames. Left
uses `327e549c` and right uses the lighter watch meshes. Look for
the gauntlet behind the door, both boots on the way out from the
column and the captain's coral crest when he lifts the anchor. On
Low the slats and the bell are easier to pick out now, but the visor
is very dark and the shield still hides the knee in a frontal guard.
The scene uses the same illumination and camera either side. See the
[profile checks](../VALIDATION.md#the-watch-at-every-distance).

## The Warden and his tea

[See the greeting and lesson at half speed](warden-and-tea.mp4).
Left uses the earlier Warden. Right uses the new model and oar motion.
Both show the same earned `keeper` route on the Mac Metal renderer,
High at 1080 × 742. The 426 silent frames show ticks 20,102–20,307
and 20,461–20,680. Each half is reduced to 640 × 440 for the film.

[![First meeting with the River Warden, before and after](river-warden.png)](river-warden.png)

Watch his gaze settle on the traveler, his little finger by the teacup
and the separate reeds following his chin. The score used to sit over
the top paddle. Now the overhead windup is easy to follow. The handle
can still pass in front of his face and the camera cuts when the lesson
begins and ends. The [motion check](../VALIDATION.md#padded-oars) covers
all seven catches and an opening miss. Check the size and timing by hand
on both screens.

## Dumpling and the ash wolves

[Watch the matched film at half speed](dumpling-and-ash.mp4).
The earlier models are on the left and the new ones on the right.
Both sides use the same gameplay ticks on Mac Metal, High, 1080 × 742
reduced to 720 × 494 per side. The silent film has 980 frames.
The first-person lens on both sides of the den visit lets us see
Dumpling's legs around the traveler. Both hunts and Kevin's escort
use the ordinary chase camera.

[![Dumpling and the pups after the greeting](dumpling.png)](dumpling.png)

Look for the eye line, the corners of the mouth when the tail starts
to wag, the downhill front paw taking weight and the rear hock folding
under the belly. A short turn precedes Kevin's sit. The sleeping pup's
chin stays above the soil. The ash wolves show amber along the back
and forelegs before a bite. In the second fight one warning cuts short.
The retreat turn is fast and the two wolves can still overlap. The
traveler and the lamp sometimes obscure Kevin. See [the four routes](../VALIDATION.md#four-paws)
and [rendering cost](../PERFORMANCE.md#the-den-and-both-hunts).

## Past the market

[Compare both passes by the stall](market-camera.mp4). Watch the
traveler's head against the horizon when the first upright passes on
the right. The left camera drops abruptly and bobs twice. On the right
the shoulder tucks in, retaining a view of the road above the traveler.
The bottom of the cloak still goes out of frame on this close pass.

Both sides use the same actor fixes, normal chase rig, Sunsteel,
weather and ticks 2480–2588 of `stride`. Only the rendered shoulder
clearance changes. Captured directly on Mac Metal, High, 864 × 594
each at 60 Hz. All 109 frames play in order at one-third speed without
sound. See [camera measurements](../VALIDATION.md#passing-the-market-stall).

## Weight on the road

[Watch the same steps before and after](bell-road.mp4). The left
half shows the [baseline](../VALIDATION.md#bell-road-baseline).
On the right, watch the heel come up, the trailing knee fold and the
shoulders carry Sunsteel through an about-turn. The shield view
shows the outer foot taking the load. In the last pass look at the
leg that leaves the ground first and the toe at the bridge.

All 442 pairs use the same earned wolf hunt, sword, light, market
and camera. From `stride` at High, 1080 × 742 Mac Metal, center crop
800 × 724, scaled equally. Every 60 Hz frame plays in order within
each cut at 20 frames/s, silent. Side 2320–2379 and 2574–2678, front
2681–2771, rear 2810–2866, side 2892–2951 and 2981–3049. The earlier
run also predates the [market pass](#past-the-market). Fixed tracking
angles keep the cameras matched through the changes.

The cape still holds a hard fold when she stops. The ponytail swings
as one section, the shield hides part of the guard, and the point of
the blade can leave the side crop. Check the [joint measurements](../VALIDATION.md#weight-on-the-road)
alongside normal play and repeat the turn on the device.

## Shield on the bridge

[Watch both changes of direction](bridge-guard.mp4). The traveler
stands still with the shield raised, steps right, waits, then steps
back. Watch the boot under the shield just as the step starts.
On the left it snaps in before moving out again. On the right it
holds its place until the other knee can take the weight.
The wide disk still conceals most of the left elbow from here.

Same `stride` ticks 3104–3259, front camera, kit and light in both
runs. Mac Metal High at 1080 × 742. Crop 796 × 718 from each image,
scaled equally. All 156 pairs play at one-third speed, 20 frames/s,
silent. [Guard checks](../VALIDATION.md#shield-on-the-bridge).

## Changing displays

Captured in two [recorded journeys](../VALIDATION.md#changing-displays)
on the dedicated iOS 27.3 simulator. These are full frames downscaled
to 1,248 pixels wide. The screenshots were taken between trace reads,
so use them for checking the layout and visibility at these moments.
The two columns show different scenes. The measurement control marked
Stop occupies Pause during gameplay.

| Cover, 678 × 466 pt | Open, 951 × 669 pt |
|---|---|
| [![Walk the stones with the count at eight of nine](sim-stones-cover.jpg)](sim-stones-cover.jpg) | [![Kindle against the stone hound](sim-hound-open.jpg)](sim-hound-open.jpg) |
| [![Shield up on the bridge](sim-guard-cover.jpg)](sim-guard-cover.jpg) | [![Passing the waybell and the market stall](sim-waybell-open.jpg)](sim-waybell-open.jpg) |

In the top row, the counter and creature name are legible. The cluster
of attacks on the right covers several stones in a puzzle. In the
bottom row the guide crosses the traveler's boots on the bridge, and
Gear sits near a resident's face at the market. Check these scenes
again with lighter exploration controls, actual hands and both grips.

## At the map desk

[Hollis catches sight of a traveler](mapmaker.mp4). Left is
`b91a4943`, right is the revised gesture and turn. Watch the shoulder
as the hand passes the jacket, the fingers shading the brow and the
step back toward the traveler. The old hand closed when raised, and
a second gesture jerked the elbow away after the greeting. The revised
arm settles at the mapmaker's side.

Both runs use the same extended bell road and fixed cameras, first
head-on, then from the left. Mac Metal High at 864 × 594, with the
play HUD omitted for both. Each side takes the same 460 × 594 crop
from x = 184. The silent 920 × 594 film preserves all 458 pairs at
half speed, 30 frames/s. The fingers still switch meshes at the start
and end of the gesture. The cuffs, boots and decoration on the shoulder
can still look angular. See [the ordinary HUD tests](../VALIDATION.md#at-the-map-desk).

## The mantle and Knot

[Run to the bridge](mantle-and-knot.mp4). The traveler on the left
uses `6c11164e`. On the right, look past the brass band at the two
outside waves when the traveler stops. The old loose ends swing as
one piece. Watch the shoulder line as the heels touch down at the
bridge. The crease below the crest and the points of the mantle now
settle in sequence. The side view still shows a sharp corner in the
ribbon, and in the ordinary camera the darker strands can run together.

These are matched 864 × 594 Mac Metal High recordings of one earned
journey, with the play HUD omitted on both sides. Both take the same
480 × 594 crop throughout each shot. At 30 frames/s the silent film
plays all 478 pairs at half speed. Left edges and inclusive game ticks
are x = 187 for the shoulder view (2568–2687), 170 in profile
(2937–3074), 190 behind (2975–3074), then 192 in the ordinary
camera (2568–2687). The last two shots revisit the same jump and
sprint. See [the measured motion](../VALIDATION.md#the-mantle-and-knot)
and [the two camera costs](../PERFORMANCE.md#the-mantle-and-knot).

## The ford and the winding key

[The stone sentry at the ford](ford-and-foundry.mp4) takes the uneven
bank on four paws. Look at the front wrists when the sentry turns and
the line from shoulder to jaw when the shield goes up. The first bite
meets the shield. The second misses. The maul cuts a different encounter
short on the road. The red warning disappears while the paw is still
coming down. The near tree still crosses the rear lens.

[Bolt in the Tin Parade](bolts-winding-key.mp4) turns a brass key against
the spring, gathers the back legs and extends down the painted lane.
Look for the bearings and the little tail at the stop. The cyan shot
briefly hides the face. It is harder to see the change from orange
enamel to warning orange in direct sun than on the stone hound.

Both show the earlier iOS carvings on the left and the articulated
bodies on the right. The camera build is `e0dc71aa` with the same
earned pilots, High setting and 864 × 594 Mac Metal framing. The new
runs also include the title streaming fix. Each frame is shown in
full at 576 × 396 per side. Both silent films play the original
60 Hz samples at 30 frames/s. The fixed lenses follow the opponent,
omitting the HUD. The final shot or shots use normal play and the HUD.
The repeat views intentionally overlap in time.

| Film | Inclusive ticks in playback order | Matched pairs |
| --- | --- | ---: |
| Ford | Front 3406–3489, profile 3382–3579, rear 3567–3649, play 3472–3655, maul in play 3102–3269 | 717 |
| Parade | Front 2256–2332, profile 2236–2388, rear 2286–2352, play 2236–2388 | 450 |

[How to reproduce the pairs](../BUILD.md#at-the-ford-and-the-parade),
[pose checks](../VALIDATION.md#guarded-bite-and-clockwork-rush) and
[render costs](../PERFORMANCE.md#guarded-bite-and-clockwork-rush).

## The first whistle

| Before | After |
|---|---|
| ![On the first visit the Fly button covers the reward](sail-call-before.jpg) | ![A separate gold badge above the choice shows the 40 XP](sail-call-after.jpg) |

Mac Metal High, `sail` at `herdSong`, tick 6,930. Both images show
the same shepherd, kid, equipment, camera and light at
1,152 × 792, scaled to 864 × 594. The left image is from `04567bd3`.
The right image keeps both choices on the card and the reward beside
the title. The close view also exposes the angular shoulder, pointed
feet and rigid-looking folded wing. Inspect those in motion.
[Controls and verification](../VALIDATION.md#the-first-whistle).

## Above the stair

[Center after the long pan, before on the left and after on the right](return-to-the-stair.mp4)

The player looks back at the rider, then asks to face forward.
The original camera jumps from the cliff to the tail in one step.
On the right it sweeps back across the wings and settles over the
same path. Mac Metal High, `sail` ticks 8,182–8,270, 178 pairs from
120 Hz at quarter speed. Both sides use the same pilot, equipment,
population, weather and view size. The camera turn itself changes.
Checked the view before and after the turn at shared game ticks.
The clip is silent. See [the timing measurements](../PERFORMANCE.md#crossing-the-valley).

## The folded wing

[Watch the whistle, rescue, takeoff and turn at half speed](the-shadow-shepherd.mp4)

| Earlier | Current |
|---|---|
| ![Straight folded panels and angular muzzle on the high perch](shepherd-perch-before.jpg) | ![Swept horns, cheek fans, bent legs and individual claws on the slope](shepherd-perch-after.jpg) |
| ![Red and yellow panels in the first climb](shepherd-soar-before.jpg) | ![Cambered sails with honey spots and a scalloped claret edge](shepherd-soar-after.jpg) |
| ![The flint kid waiting below the dragon in darkness](shepherd-night-before.jpg) | ![The moonlit breast, new wing and resting face at the same hour](shepherd-night-after.jpg) |

Matched Mac Metal High views from `33baa4d9` and the new rig.
The first two pairs are `sail` at `highWhistle` and `liftOff`.
The last pair is `odyssey` at `herdSong`. Both sides of each pair use
the same state and camera, captured at 1152 × 792 and shown at 864 × 594.

The silent movie shows 419 pairs on the earned `sail` route. Each
60 Hz frame appears once at 30 fps. Compare the blink, reach of the
back feet, folded wrist, trailing hem and wing tips on the turn.
The whistle uses the earlier recording after the XP fix. The other
three shots include the Center correction on both sides. Matched ticks
6,930–7,041, 6,117–6,204, 7,070–7,187 and 8,166–8,266, in that order.
The ground and folded sail still hide the far claws on the low perch.
The gate looks flat during the high approach.
See the [checks](../VALIDATION.md#the-folded-wing) and
[geometry and cost](../PERFORMANCE.md#the-folded-wing).

## Riding Rowan

An [earned visit to Windmere](../VALIDATION.md#riding-rowan) on the
cover simulator. The same traveler stands at the orchard with the same
camera. Down takes the place of Dodge. The extra lower strip is gone,
so the white stockings and both hind feet are visible. The whistle
ring lives on the antler button and the drawer closes at mount.

| Earlier saddle view | Riding with Down and Gallop |
|---|---|
| [![Guard, Dodge, Run and two prompts across the road](rowan-down-before.jpg)](rowan-down-before.jpg) | [![Rowan and the traveler with feet in view](rowan-down.jpg)](rowan-down.jpg) |

| Gear with the stick on the left | Gear with the stick on the right |
|---|---|
| [![Rowan near the orchard on a left-stick layout](rowan-call.jpg)](rowan-call.jpg) | [![The antlers with the grip reversed](rowan-right.jpg)](rowan-right.jpg) |

## Rowan on the road

[Watch four matched side views](hoofbeats.mp4) at half speed. Each
pair shows the earlier view on the left. Compare a turn, the start
from the next flag, a jump and Bellwater's west abutment. All 250
pairs share the same tracking camera, tick, equipment and action.
The bridge starts from the first gait pass to isolate the new deck.
The diagnostic camera is low enough to see beneath a bank on the
early approach to the jump. The paired passage starts in clear view.
The cape and parcel still ride too stiffly at shoulder height. The
legs have separate bends, but the face, eyes and fetlocks still show
abrupt facets up close.

[Watch the approach to Tor's room](tor-on-the-way-home.mp4) in the
play camera at half speed. This time the camera is the subject. Same
125 ticks and input, old view on the left. Watch for the horn, the
hanging sun and the point where the old view lost the entire mount.
The ordered fade on a screen crossing can still be seen at close
range. [Motion results](../VALIDATION.md#rowan-on-the-road) and
[Mac timings](../PERFORMANCE.md#rowan-on-the-road) are separate from
physical testing.

## Windmere sunharts

[Watch Rowan by the mill, on the meadow course and over the river](windmere.mp4).
The left side starts at `74790138`. Both panels use the same rider,
equipment, weather, camera and simulation tick. The Mac rendered at
864 × 594 on High. The film shows 361 pairs at half speed. Start with
the blink and cheek, follow the knee and hock through the jump, then
watch the pale tip of the tail as the post road bends. The new profile
is rounder along the muzzle and shoulder. The front knee still forms a
corner on the tightest tuck. The rider's stiff cape stands out on landing.

The same anatomy has three other jobs. The [reed fawn](reed-fawn.jpg)
keeps the hole in its shed tine. The [white stag](blackroot-fork.jpg)
carries live visitors in Blackroot. [Mallow](the-wedding-post.jpg)
wears her flowers at the hive. These are separate single views with
the HUD in place. See [motion checks](../VALIDATION.md#windmere-sunharts)
and [render cost](../PERFORMANCE.md#windmere-sunharts).

## The post rider

[Ride the two courses side by side](the-post-rider.mp4). Left is
`0a908574`. The 337 matching ticks run at half speed on High. Both
panels use the same action, lens, outfit and time. The travel mantle
rises after the push-off. The mail sits close to the spine in town
and the map stays strapped down over the river. From behind, watch
the wax seal through the turn. From the side, follow the reins to
the brass studs. At this scale the fine stirrup bars can disappear
against the gold boot trim. Check other outfits and the fit of the
shoulder straps on both displays. [Pose checks](../VALIDATION.md#the-post-rider)
and [Mac timing](../PERFORMANCE.md#the-post-rider).

## Two thumbs in the sky

The same High Metal journeys, 1152 × 792 with zero insets, before
at `8435f277` and after the flight layout change. All pairs use the
same original pilot tick. Compare the space around the left wing,
the opening between the flags and the two ends of the height strip.
[Measurements and controls](../VALIDATION.md#two-thumbs-in-the-sky).

| Flight and tick | Before | After |
| --- | --- | --- |
| Rime, 5624 | ![Buttons beside the wing](rime-above-the-gate-before.jpg) | ![Perch arrows above the wing](rime-above-the-gate-after.jpg) |
| Shuttle, 77338 | ![Home covers the left wing](between-the-flags-before.jpg) | ![A clearer approach between the flags](between-the-flags-after.jpg) |
| Night mail, 89176 | ![Separate height buttons](flight-over-the-ferry-before.jpg) | ![Joined height strip and wind dial](flight-over-the-ferry-after.jpg) |
| Guard duty, 89978 | ![Guard and Strike on the right](night-guard-before.jpg) | ![Slide over both heights above Guard and Strike](night-guard-after.jpg) |
| Linn's letter, 5904 | ![Small letter counter](linns-letter-before.jpg) | ![Direct arrows and separate address control](linns-letter-after.jpg) |

The destination stays readable above the wings. Rime's right tip
can still pass under the height strip. The rear legs hang like straight
sleeves from this angle. On the race, the upper row can still obscure
part of a flag. The night guard is small against the sky and needs a
closer motion review. The letter now covers more of the rider while the
journey is paused, leaving the seal and its clue easier to find.

[Two hedgehogs and a blanket](picnic-aboard.jpg) shows the 640 × 480
Mac check, with the stick on the right. The underline beside Sun
and the passenger message remain visible together. The strip goes
back to steering advice when the notice expires.

The [cover simulator in the orchard](orchard-dismount.jpg) shows
Dismount in both the prompt and the mounted thumb control. Its
condensed caption still needs a real reading and reach check.

## Rime in flight

[Watch the courier at half speed](rime-in-flight.mp4). The left side
is `6fbcc9f6`, the right the coat and rider pass. Follow the wrist as
the wing rises, the overlap of the outer feathers and the hind toes
drawing up on the way out. The camera orbits to the front before the
bank past the post and the fast crossing. Both sides have the original
camera and boost timing. This isolates the new model from the later
[flight corrections](../VALIDATION.md#rime-in-flight).

| Kite Sea | Earlier | New flight coat |
|---|---|---|
| Hover at 5624 | ![Straight legs and sharply divided wing](rime-wings-before.jpg) | ![Jointed hind legs, mail and overlapping feathers](rime-wings-after.jpg) |
| Profile at 5668 | ![Rime and rider above the cloud banks](rime-profile-before.jpg) | ![Boot at the saddle, bent wrist and fanned tail](rime-profile-after.jpg) |
| Twelve plumes at 10282 | ![Indigo and gold reward](rime-swift-before.jpg) | ![The reward on the wing, spine and tail](rime-swift-after.jpg) |

Mac Metal, High. Stills are 1152 × 792 reduced to 864 × 594. The
silent film pairs 683 samples from 864 × 594 at 60 Hz, presented at
1280 × 440 and 30 fps. Both views use the same earned state and
clean scene. The broader shoulder reads more clearly from behind but
the wing hides the boot on part of the upstroke. The claws are small
from the rear. The distant mountain edges still look pixelated above
the very angular cloud banks. [Cost and controls](../PERFORMANCE.md#rime-in-flight).

## White Spine

[Fly through both skies](white-spine.mp4). On the left, `a8f9a61e`.
On the right, the new Metal pass. We turn to face Rime, ride the
fast wind and circle South Gate. The 636 frames use the same camera,
travel state and 60 Hz sampling on both sides. Silent, 1152 × 396,
from two 864 × 594 Mac High sequences.

| Pilot and marker | Painted strip and faceted floor | Folded peaks and moving cloud sea |
|---|---|---|
| Facing the saddle, 5706 | ![Original mountain line and cloud tops](spine-saddle-before.jpg) | ![New ridge and upper wind](spine-saddle-after.jpg) |
| Twelve plumes, 10282 | ![Original sunrise](spine-swift-before.jpg) | ![Two rings and the White Spine](spine-swift-after.jpg) |
| South Gate, 10688 | ![Original faceted clouds](spine-gate-before.jpg) | ![Warm light on the upper curls](spine-gate-after.jpg) |

Mac, High, 1152 × 792 reduced to 922 × 634, clean scene. The peaks
stay still while near clouds pass faster than the lower bank. The
distant clouds still form a regular band at some angles. Check the
pale gold hoops against the sunrise and the legibility of the slates
below the gate on both displays. The [banking view](sky-bank-controls.jpg)
shows the complete HUD during a cover simulator flight, reduced from
2034 × 1398 to 804 × 553. [Measured cost](../PERFORMANCE.md#white-spine).

## Blue feathers over South Gate

[Watch the departure and the turn](sun-hoops.mp4). Left is
`e3326880`, right is the new rim. Same earned flight at High on
Mac Metal, 285 frames at 60 Hz, ticks 5555–5839. No HUD or sound.
Look at the hoop crossing the lower edge of the sun and the feather
just over the rider's head.

| Kite Sea | Original | Cool rim and split vane |
|---|---|---|
| South Gate, 5552 | ![First feather at takeoff](feather-liftOff-before.jpg) | ![Curved quill and close rim](feather-liftOff-after.jpg) |
| Flying north, 5624 | ![Pale hoops against snow and sunlight](feather-wings-before.jpg) | ![Visible outer edges on the high current](feather-wings-after.jpg) |

The [contrast check](../VALIDATION.md#blue-feathers) distinguishes a
lost rim from a bright one. Overlap is still busy on the far streams.
Check the real game view including controls and glare on both displays.

## The courier's return

Matched Mac Metal images, High at 1152 × 792, reduced to 864 × 594.
Rime moves through the first hoop and carries a reply from three
hundred years ago. The story is unchanged.

| Kite Sea | Before | After |
|---|---|---|
| First hoop, 5876 | ![Duplicate Check button and persistent instructions](postcard-hoop-before.jpg) | ![Height on the slide and open space below the wings](postcard-hoop-after.jpg) |
| Tess's reply, 7626 | ![A button hanging below the reply](postcard-warm-before.jpg) | ![A folded reply under the red mill seal](postcard-warm-after.jpg) |
| First fire, 8848 | ![Old reward and return strip](postcard-story-before.jpg) | ![The reward beside the story, above Fly on](postcard-story-after.jpg) |

On the cover simulator, 2034 × 1398 reduced to 864 × 594. The
[return flight](../VALIDATION.md#the-couriers-return) took the wrong
seal to the mills before trying Tess's letter.

| Banking away from the stream | The bell stays quiet |
|---|---|
| ![Banking right past the mill](postcard-starboard-bank.jpg) | ![Linn's letter at the wrong bell](postcard-wrong-seal.jpg) |

[Flight controls](../CONTROLS.md#flying-and-night-deliveries) and
[measured coverage](../PERFORMANCE.md#the-couriers-return).

## A wing over the mills

High on Mac Metal, before at `f2edbec9`, after with the same time,
letter, gear, clouds and banking angle. Stills at 1152 × 792 reduced
to 864 × 594. Look for the blue wing shadow running across the compass
rose, the roof overhang against the plaster and the gaps between eggs.

| Place | Before | With moving light and shade |
| --- | --- | --- |
| The mills, 7394 | ![Two red sails above the compass](morning-sails-before.jpg) | ![A wing sweeps across the mill roof](morning-sails-after.jpg) |
| The nest, 6458 | ![Brass on the landing](morning-eggs-before.jpg) | ![The cast shadow behind the brass](morning-eggs-after.jpg) |

[Watch the four landings at half speed](wing-shadow.mp4). Before at
left, after at right. Both sides show the same 508 × 420 crop at
260,100 of the 864 × 594 render. 435 frames recorded at 60 Hz, played
at 30. No page turns, invented frames or music. The light gives the
turn some depth. The mills, eggs and orchard still look too alike
within each group. See [cost and limits](../PERFORMANCE.md#a-wing-over-the-mills).

## Blankets and bread

Tess asks her brother to keep one mill working and to make blankets
from the other one's sails. The older pair kept both turning. In the
new approach the nearer mill still grinds flour. Look for one strip
of scarlet left on the other frame. The post has a hanging bell and
a flag that leaves the bare frame visible.

[Watch the approach](tess.mp4). The left side is `619942b2`, the
right side the new mills. Each uses the same 544 × 432 crop at 220,92
of the Mac High picture. Ticks 7233 to 7394 at 60 Hz shown at half
speed. Check the cloth under the spar and the gap to the paving.

| High, 1152 × 792 down to 864 × 594 | Before | After |
| --- | --- | --- |
| Arrival, 7394 | ![Windmills turned almost edge on](blankets-sails-before.jpg) | ![One set of red sails and one old wooden frame](blankets-sails-after.jpg) |
| Leaving a reply, 7808 | ![Flag against the roof](blankets-flag-before.jpg) | ![Flag to the right of the bell](blankets-flag-after.jpg) |

The roof can still cover the bottom of the bell at this angle.
[Dimensions and edge checks](../VALIDATION.md#blankets-and-bread) and
[the timing comparison](../PERFORMANCE.md#blankets-and-bread).

## Gran's lamps

[Watch the two arrivals](post-lamps.mp4). On the left is `507b98f2`,
on the right the same flight with the broken eggs and the orchard.
Mac High, ticks 6320–6458 and 8012–8142, a 542 × 432 crop at 238,90
from 864 × 594. Both clips show every 60 Hz frame at half speed.

| High, 1152 × 792 down to 864 × 594 | Before | After |
| --- | --- | --- |
| The Gilded Nest, 6458 | ![Three closed eggs](letters-eggs-before.jpg) | ![A different break in each brass shell inside the woven nest](letters-eggs-after.jpg) |
| Frost Orchard, 8142 | ![Gold fruit dotted around three trees](letters-pears-before.jpg) | ![Silver lamps hanging from forked branches](letters-pears-after.jpg) |

[Read the replies](letters-through-glass.mp4). These are two renders of
the **same new build**. Touch presentation on the left, the view behind
the letter on the right. Mac High, full frame reduced to 672 × 462 per
side. Ticks 6471–6566 and 8371–8470, also half speed. The choir escaped
long ago. Watch for the first amber light as Gran admits what she did.
The lower part of the island stays behind the paper until you fold it.
The rider and branches can obscure some lamps as the wings lift.

[Delivery checks](../VALIDATION.md#grans-lamps) and
[approach timings](../PERFORMANCE.md#grans-lamps).

## The first fire

[Watch the hearth catch](a-sleeping-sun.mp4). Mac Metal High, `6a5f7955`
on the left, with the new hearth on the right. Ticks 8837–8971,
472 × 430 at 270,78 from both 864 × 594 views. Every 60 Hz frame
at half speed. The bowl has depth before the fire, then the carved
sun all but disappears behind the rising flame.

| High, 1152 × 792 down to 864 × 594 | Before | After |
| --- | --- | --- |
| Three seals, 8846 | ![A flat blue cover](wicks-hearth-before.jpg) | ![Sun and charred wood inside the basin](wicks-hearth-after.jpg) |
| Looking back, 9086 | ![A group of cones above the bowl](wicks-fire-before.jpg) | ![Lit pendants around the flickering fire](wicks-fire-after.jpg) |

[Watch through the replies](behind-the-reply.mp4). Same builds and
framing, this time including the HUD. Frost Orchard, ticks 8371–8435,
then the First Hearth, 8835–8925. Both full frames reduced to
672 × 462 per side, also at half speed.

| Cover simulator on the delivery route | |
| --- | --- |
| ![On opening the reply](post-read.jpg) | ![After a drag on the sky](post-look.jpg) |

The following are two **different** host views on the compact stress
layout with Wick's fire in hand and the crown ready. Look at the position
of the paper. The button stays put. Rime's wing or tail can still cover
the post. Try dragging the sky to see past the rider.

| 310 pt safe height, approaching | Directly overhead |
| --- | --- |
| ![Three lines of text below the post](post-short.png) | ![The same reply above the post](post-overhead.png) |

[Touch, camera and reward checks](../VALIDATION.md#the-first-fire)
and [delivery timings](../PERFORMANCE.md#the-first-fire).

## Back to the Spine

[Watch Rime bank over South Gate](the-way-down.mp4). Mac Metal High.
`875e3f57` is on the left, the rebuilt arch on the right. These are
the same ticks 10540–10689 in the same 582 × 502 crop at 224,34 of
both 864 × 594 captures. Every 60 Hz frame plays at half speed. Watch
the right end of the cable as the near wing turns away.

| Last stop, tick 10688 | |
| --- | --- |
| ![Original pillars and lintel](south-gate-before.jpg) | ![Snow, votive cloth and the sun on the return arch](south-gate-after.jpg) |

Both stills come from the same 1152 × 792 view, reduced to 864 × 594.
The crossing wing hides part of the left string. The sun on the
paving remains clear once the wing lifts.

[Approach on the cover simulator](gate-land.jpg). The next two
captures show the **same new build** at two angles. On the right,
the finger has crossed both the world and card and lifted on the
return button. Both choices are still available.

| Choosing a landing | Looking past Rime |
| --- | --- |
| ![The landing question below the arch](gate-choice.jpg) | ![The arch from the other side with the same two choices](gate-view.jpg) |

[Flight checks](../VALIDATION.md#back-to-the-spine) and
[timing and storage](../PERFORMANCE.md#back-to-the-spine).

## A keyhole like the bell

Brindlewick at tick 2,300 on the bell road, Mac Metal at High,
1152 × 792 reduced to 768 × 528 here. The [inspection cameras](../BUILD.md#nine-front-doors)
are on copies of the same traveler. Each row keeps the place, lens,
crowd, gear, time, weather and light. Tor's is the 22:00 visit.
Look for the bell cut into the brass at Hillside, the owl clear of
the Watch arch and the stair cut into the slope at Lost Property.

| Original | New |
|---|---|
| ![Cottage step and square glass](brindle-house-1-threshold-before.jpg) | ![Round glass, iron pins, bell lock and ring pull](brindle-house-1-threshold-after.jpg) |
| ![Tor's street lamp](brindle-house-4-lamp-before.jpg) | ![Tor's colors beside a caged lamp](brindle-house-4-lamp-after.jpg) |
| ![Watch canopy cutting into the owl](brindle-house-5-lane-before.jpg) | ![Cut stone and the owl in full view](brindle-house-5-lane-after.jpg) |
| ![Plain oak at the cat hotel](brindle-house-6-threshold-before.jpg) | ![Paw in the window above the steps](brindle-house-6-threshold-after.jpg) |
| ![Grass coming through the door](brindle-house-7-threshold-before.jpg) | ![Lost Property's striped glass and clear landing](brindle-house-7-threshold-after.jpg) |

The remaining pictures are **simulator** captures from the first
morning. Separate reloads of the original journey cover arrival and
return. The clock room still has a generic exit at this checkpoint.

| Going in | Inside |
|---|---|
| ![Clock House on the hill](brindle-clock-outside.jpg) | ![The earlier way out](brindle-clock-inside.jpg) |
| ![The Sugar Mouse](brindle-sugar.jpg) | ![At the counter after tapping the door](brindle-shop.jpg) |

[Touch checks](../VALIDATION.md#a-keyhole-like-the-bell) and
[rendering cost](../PERFORMANCE.md#all-nine-entrances).

## The view from inside

The first three pairs use the first morning in `opendoors`. Each picture
is the actual last pose before going outside. The traveler can hide part
of the doorway. The fourth pair uses the same staged Scout and Sunsteel
on both sides. It shows the difference from up close, including the
angular knuckles that still need work.

| Original | Return through the same door |
|---|---|
| ![Candy shop with the shared arch](welcome-house-exit-58-before.jpg) | ![Sugar Mouse red boards and bound mat](welcome-house-exit-58-after.jpg) |
| ![Tor’s room before](welcome-house-exit-60-before.jpg) | ![Tor’s blue boards and colored glass](welcome-house-exit-60-after.jpg) |
| ![Lost Property before](welcome-house-exit-62-before.jpg) | ![High striped fanlight and deep green paint](welcome-house-exit-62-after.jpg) |
| ![Earlier first-person view in Tor’s room](welcome-exit-hand-5-before.jpg) | ![Four colors through the spokes](welcome-exit-hand-5-after.jpg) |

The Clock House pair comes from the same simulator return test on
two builds. The handle moves to the other side of the picture when
looking back out at the lane.

| Before | After |
|---|---|
| ![Earlier Clock House return](brindle-clock-inside.jpg) | ![Clock face spokes from inside](brindle-clock-return.jpg) |

[The checks](../VALIDATION.md#the-view-from-inside) and
[Mac measurements](../PERFORMANCE.md#six-household-returns).

## After dark on Low

Same camera, time and route in each pair. The first Low return check
found exactly the same image at 09 and 23 hours. These pairs show 23
hours before and after using the room’s sky fill in the vertex pass.
The simple lighting still lacks moving shadows. [Test and scope](../VALIDATION.md#after-dark-on-low).

| Original at night | Updated at night |
|---|---|
| ![Late visit to Tor, earlier Low](low-door060-23-before.jpg) | ![Cool evening at Tor’s](low-door060-23-after.jpg) |
| ![Late Sleepy Paw, earlier Low](low-door061-23-before.jpg) | ![Fire and evening light at the Sleepy Paw](low-door061-23-after.jpg) |

## Something green by the door

High on Mac Metal. The first three pairs are [review cameras](../BUILD.md#plants-by-the-door)
from the exit tick of each shop. The last pair keeps the exact
traveler and camera from the trip. The veining, curled edges and open
rim need to read at both distances. Other rooms that use these pieces
still need individual art review.

| Earlier | New |
|---|---|
| ![Sugar Mouse flowers](planter-house-pot-58-before.jpg) | ![Pink primroses with curved petals](planter-house-pot-58-after.jpg) |
| ![Tor’s plant](planter-house-pot-60-before.jpg) | ![A fern in a turquoise pot](planter-house-pot-60-after.jpg) |
| ![Sleepy Paw from above](planter-house-rim-61-before.jpg) | ![Overlapping leaves and visible soil](planter-house-rim-61-after.jpg) |
| ![Leaving the Sugar Mouse](planter-house-exit-58-before.jpg) | ![A little color beside the mat](planter-house-exit-58-after.jpg) |

[Room and mesh checks](../VALIDATION.md#something-green-by-the-door)
and [timings](../PERFORMANCE.md#pots-in-three-rooms).

## The bell hits the court

[Across the training yard](great-toll-yard.mp4) · [Through the traveler's eyes](great-toll-hand.mp4)

Great Toll against Captain Clack, in the same 79 frames at 60 Hz. The
Mac Metal host ran High at 960 × 660 on `e4be40a5` with the
[contact audit](../VALIDATION.md#the-bell-hits-the-court). The blue
lift and floor ring read clearly behind the traveler. In first person
the hands stay together on the shaft, but the near cuff fills much of
the lower right and the fingers have flat, squared ends. The sword
instruction belongs to the unfinished court lesson.

## The grip at eye level

The older hand is on the left in each film. The new one is on the
right. Same ticks, equipment, complexion and lens on the Mac Metal
host. The two High 960 × 660 frames run side by side at 60 Hz.

| Motion | Detail to follow |
|---|---|
| [Parry and counter](sword-hold.mp4) | The hilt used to open up as the traveler thrust the sword. Look for the closed gold pommel and curled little finger. |
| [Hunt](bow-tab.mp4) | Watch the two russet fingertips come to the string and the shorter fingers follow. |
| [Copper Bolt](casting-hand.mp4) | A ring on the left hand turns with the finger as the palm closes. |
| [Great Toll](bell-hold.mp4) | A wider grip and two slimmer leather cuffs with the sunrise and the mark colors. |

| Before | After |
|---|---|
| ![Sunsteel inside Tor's house before](visor-exit-hand-5-before.jpg) | ![Sunsteel inside Tor's house after](visor-exit-hand-5-after.jpg) |

The stills use the same 2034 × 1398 doorway capture, reduced to
1356 × 932. A small join at the heel of the thumb still catches the
light. The broad facets of the guard, the imp's feet and the wings
of the glasswing stand out beside the new hands.
[Visibility and playback checks](../VALIDATION.md#the-grip-at-eye-level).

## The Millstone imp

[Side by side in motion](millstone-parry.mp4) · [Four matched angles](millstone-steps.jpg)

![The imp approaching, turning, meeting the shield and raising both hands](millstone-steps.jpg)

Original left, new right. The [hunt](../VALIDATION.md#the-millstone-imp)
runs from the same save state, weather, equipment and camera on Mac
Metal at 960 × 660, High. The strip shows the front, the axle at the
back, the parry and the visor. The 60 Hz film follows ticks 950–1120,
including the final approach, tell, hit, stagger, counter and defeat.
Both halves use the same crop and scale. The chest briefly hides a
boot. From behind the traveler the fir still masks the early approach.
Check the grip in first person and the [additional cost](../PERFORMANCE.md#the-mill-path)
on both displays.

## A close guard from behind the shield

![Original and revised guard at contact and two points in the counter](guard-return.jpg)

The same 60 Hz first-person recording of the [Millstone guard](../VALIDATION.md#the-sun-disk-at-eye-level)
at ticks 1050, 1053 and 1055. Left is `b1eb04c6` with rim telemetry.
On the right the edge meets the flash, then the hand and shield lower
together. The center of the imp's face is covered briefly on the close
block. Its warning and the incoming fists are visible beforehand.

## The trail at release

![Side view of the Glasswing at launch and three and six ticks later](flare-trail.jpg)

Look behind the top wing on the left at launch. The full streak used
to stick out behind the caster, then shorten relative to its body.
The right starts at the source and grows along the flight. Identical
492 × 258 crops of the High side camera at ticks 1946, 1949 and 1952,
from the [hostile trail review](../VALIDATION.md#behind-the-caster).
The original moth model is used in both halves.

## The lantern and the kites

![Glasswing from the front, side and rear](glasswing-panes.jpg)

[Watch both attacks from the front](glasswing-flight.mp4). The eyes
and upper panels change together before the shot. Look at the delayed
outer fold, tucked legs and the swing of the abdomen after it leaves.
The three still pairs show ticks 1922, 1951 and 1900 on `hunt`.

![Peal front, Chime side and Chime rear](tin-and-silk.jpg)

[Watch Chime bank, fire and settle](chime-over-the-ring.mp4).
Peal takes a hit at 2703. Chime skims the ring at 2679 and shows the
turning key from behind at 2781. Look for the two strips streaming
aft as the lower wing approaches the floor.

In both sets the left is `2afdfb1c` and the right is the flight
revision. Same Mac Metal route, time, weather, equipment, tracking
camera and 960 × 660 High viewport. Both films are silent at 60 Hz.
The fir and the pale sky deserve separate review from the normal
camera. See [checks](../VALIDATION.md#lantern-flight) and
[cost](../PERFORMANCE.md#the-lantern-and-the-kites).

## A gap in the fir

[Approach through the counter, 60 Hz](through-the-fir.mp4)

![Millstone approaching and raising its arms beside the fir](through-the-fir.jpg)

![Glasswing passes the trunk as the traveler draws](glasswing-at-the-fir.jpg)

Left is `d27921d3` and right is the new opening, Mac Metal High at
960 × 660, third-person `hunt`, the same camera, equipment and light.
The film covers ticks 872–1118. The stills show ticks 916, 1017 and 1879.
Watch the yellow eyes as the imp starts to move and the raised hand beside
the warning ring. The opening reveals Glasswing for a few frames before
the wings clear the trunk. The trunk can look cut through. Check on both
screens with the thumb overlay. The chest still crosses the imp's boot.
[Matched frames and limits](../VALIDATION.md#a-gap-in-the-fir).

## The river chest

![The river chest before and after collecting the travel money](river-case.jpg)

Left, `e627b9aa`. Right, the new case with a rolling shutter. Top,
approach. Bottom, the first steps after the claim. The original invisible
obstacle is now a visible, open case. Same earned `hunt` journey, field,
time, sun, weather, sword, camera and people. Frames 166 and 198 at
60 Hz, Mac Metal High, 960 × 660 per frame, reduced here.

[Watch the shutter reveal the letter](river-case.mp4). This 71-frame
clip follows the new approach and reply at 60 Hz. The camera cut
in the reply is new, so only the play views above are paired. The
fold and red seal are clear in the close-up. The sword crosses the
edge of the tray on return. The boulder behind it still has a flat
profile. Inspect the short reply, Steady camera and any obstruction
during the imp's approach on device. [Cost and build IDs](../PERFORMANCE.md#the-river-chest).

[Approach with the touch controls](river-hand.jpg) ·
[Reading the letter](river-letter.jpg). Release Duo cover simulator,
2034 × 1398, reloaded at the approach and touched through UIKit.
The near arm covers the left end. The lock and most of the lid stay
clear of the controls. The reply fits below the open tray.

## The Drowned Stage

![The old and new shutter drawings at the inlet, the third catch and the outlet](shutter-board.jpg)

Left, `1b2a0548`. Right, the touch board. Same `odyssey` pilot on
Mac Metal, 800 × 550. Ticks 596438, 597066 and 597146, with the
same equipment, lens, stage lights and water settings. The old
prompt asked for an action the player couldn't tap. Follow the
bright line from left to right and test it. The numbered dials help
separate moving joints from the fixed return on the right. Check
the unfilled brass pipes at low brightness.
[Cost](../PERFORMANCE.md#the-drowned-stage) ·
[Tests](../VALIDATION.md#three-peaceful-catches).

[The red rail](theatre-rail.jpg) · [Freed](theatre-stair.jpg) ·
[The last seat](theatre-seat.jpg). Release Duo cover simulator at
2034 × 1398. The two choices use a new view to keep the paper and
Rattlefin clear of the card. The chair back still has a square edge
and the bright rails compete with the slip. Inspect Rattlefin's
silhouette against the hanging lights while she crosses the stage.

## Arrivals

First playable views in game area order. Mac Metal, High, 960 × 660 at
`6ff0936c`, with the iOS game HUD. Each sheet uses the same thumbnail
width. Use the [route and tick table](../arrivals-6ff0936c.tsv) to
recover the source frame. A location's entry does not establish the
quality of everything in that area.

| Area IDs | Area IDs |
|---|---|
| [000–015](arrivals/areas-000-015.jpg) | [016–031](arrivals/areas-016-031.jpg) |
| [032–047](arrivals/areas-032-047.jpg) | [048–063](arrivals/areas-048-063.jpg) |
| [064–079](arrivals/areas-064-079.jpg) | [080–095](arrivals/areas-080-095.jpg) |
| [096–111](arrivals/areas-096-111.jpg) | [112–127](arrivals/areas-112-127.jpg) |
| [128–143](arrivals/areas-128-143.jpg) | [144–159](arrivals/areas-144-159.jpg) |

## Over the reef

[Watch both arrivals](arrival-shoulder.mp4) · [First frame of each arrival](arrival-shoulder.jpg)

Left is the `6ff0936c` camera. Right is the short outdoor camera
in the same change as this comparison. Mac Metal, High, 960 × 660
per view before scaling. Both clips start before the cut, at 60 Hz
with the game HUD and without the UIKit thumb controls. High Tide
starts at `hereicome` 145384. The Old Post Road starts at `warmrock`
29822. Sound is omitted. The traveler, gear, light, sky, destination
and input match across the pair. The camera is the change.

The pufferfish no longer shows through the back of the traveler's
head. The second view keeps the lantern and the mountain pass above
the cloak. The shoulder still crops part of the traveler this close
to a wall. On the road the young dragon can cross behind the head
when catching up. Check its wing against the lamp and the action
prompt on both grips. See the [measurements](../VALIDATION.md#the-reef-and-the-road).

## Seven turns on the ice

[Matched entrance, gold line and stun](gully-corrie.jpg) ·
[Watch the crossing at half speed](gully-corrie.mp4) ·
[Door on the cover simulator](corrie-closed.jpg) ·
[Picnic with the full controls](corrie-basket.jpg)

Mac Metal, High, 960 × 660 per source, ordinary game HUD without
UIKit. The entrance sheet and the first two cuts pair `16f0d38b`
on the left with the change in this entry on the right. Rows are
`onehotsupper` 3,833 and 4,182, then `dotsbook` 71,507 and 72,352.
The film uses 60 Hz source samples played at 30 Hz, silently.
It covers 4,132–4,251 and 72,240–72,393. The last cut isolates
72,486–72,553. Its left side is the first ice and door iteration
(also built for measurement as `90e008991afc8136`), before the camera
fix and detailing on the unused doors. Same route, time, weather,
equipment and steering. The lens movement is the subject in this cut.

The old regular caps now break into overlapping stones with snow
gathering on the sheltered side. The Corrie’s seven ice tracks fade
into the floor. The working frames stand apart from the sixteen
discarded doors. After the slam the old camera pulled past the back
of the traveler’s head. Now the entire red door clears the view
and returns together. The shadow stays cast on the ground during
the camera cutaway. Review that edge on both phone screens.
Some distant ridges still repeat a diamond silhouette. The basket
can overlap a sleeve on approach. [Measured costs](../PERFORMANCE.md#snow-and-ice-on-mac-metal)
include the additional hardware and foreground work.

## The Crooked Field

![Crossing, rush and return on old and new field surfaces](crooked-field.jpg)

[Walk into the first rush](crooked-field.mp4) · [Cost](../PERFORMANCE.md#the-crooked-field) ·
[Checks](../VALIDATION.md#harvest-at-the-gold-line)

Left to right, `d8810b3a` and Harvest93, Mac Metal at High, 960 × 660
per view. The same traveler crosses the same gold line in `dotsbook`.
The three pairs show ticks 67400, 67690 and 69160. The film slows the
246 consecutive pictures from 67516 through 67761 by half. Both include
the game HUD. UIKit and thumbs are absent.

The far bank now has a horizon above the hedge. Each stack has a
tied waist and a fringe at its foot. Scattered straw gives the gold
line a visible approach without blurring its edge. The furrows still
point straight to the old machine. It can disappear behind the
traveler just as the first rush starts. Check this at full speed
with the cover controls. The farmer's lunch still deserves a closer look.

## One last corner

[Wheels, stamp and return](old-harrow.mp4) · [First rush and camera by the hay](harrow-lane.mp4) ·
[Motion and collision checks](../VALIDATION.md#old-harrow) · [Cost](../PERFORMANCE.md#old-harrow)

The first film holds the original camera fixed between versions. On
the left, `01bade7a` with additional trace fields (Track94). On the right,
Back94. Follow the brass peg through the side pass, the pause as the
Harrow notices you, and the wheels counter-rotating to line up the
next run. The old wheels lifted when it stamped. The new iron stays
on the ground as the beam tips, the lanterns rise and the hat rocks
back. On the last blow it has one more corner to do. Watch where the
teeth go relative to the traveler.

The second film holds the new machine fixed between versions and
compares camera behavior. Back94 on the left, Return94 on the right.
Look for the warning arrows between the shoulders and the running
machine. Then watch the near stack clear the view as the traveler
backs past it. The extra space makes the turnips at the left edge
particularly easy to spot. They still have stiff stems.

Mac Metal, 960 × 660 High per source, same `dotsbook` traveler,
lighting, equipment, input and game HUD. No UIKit. Both films play
the 60 Hz output at 30 Hz, in chronological cuts. Inclusive source
ticks in the first are 67723–67788, 67831–67887, 67907–67964,
68061–68124, 68257–68306 and 68701–68725. In the second they are
67646–67730 and 68510–68581. We still need to check the resting
daisies from up close and the rush under a real thumb.

## Four hidden finds

[Watch the four openings](hidden-finds.mp4) at half speed. Left uses
the room and joinery from `195fa518` with the new reply camera and
marker rule. Right uses Turn95. Both follow the same earned Dot
journey at High, 960 × 660. The paired clips use ticks 68868–68931,
63578–63641, 72721–72784 and 59373–59436, 64 consecutive frames
per view, shown at 30 Hz. See [checks](../VALIDATION.md#four-hidden-finds)
and [cost](../PERFORMANCE.md#four-hidden-finds).

[The four reply cameras on the cover simulator](find-replies.jpg)
compare Four95 and Open95 at the same earned finds. This pair shows
the intentional camera change. Both columns use the same pickup texts.
The clip above isolates changes to the props.

Look for the seal left in the wrapper, the wishes left in the pool,
the snow going up with the lid and the two brass pins behind the
velvet. The surrounding trees, turnips and path still need work.

## Space after a fight

[The wishing pool, lunch and harp stool](hollow-shortcuts.jpg)
on the cover simulator. Open95 at `37bcae21` on the left, Fold96 on the
right. Same earned arrivals, Sunsteel, third person, Gear closed.
Look just above Guard. The player gets the right side of the view
back. The stick still overlaps the near rim and a mushroom. The
traveler still stands in front of the stool from here.
[Footprints](../PERFORMANCE.md#space-after-a-fight) and
[the red door timing case](../VALIDATION.md#space-after-a-fight).

## The Spout

These Mac Metal pairs show `d838e5b7` on the left, the new pump on
the right. Both sides use the same earned traveler and High at 960 × 660.
The films play consecutive 60 Hz frames at half speed.

* [Single-footed pursuit and Dot's bucket](bellwater-pump.mp4) uses a
  fixed following bearing through 63,046–63,126, 63,199–63,256,
  63,334–63,417 and 63,677–63,809. Look for the sleeve compressing
  above a planted foot and the water staying level as the pail tips.
* [Fight, approach and reply](pump-and-bucket.mp4) uses the play camera
  at 63,186–63,250, 63,295–63,409 and 63,822–63,938. The last interval
  compares the intentional change to framing. The Spout can still be
  near the edge as the traveler leads it across the drain.
* [Three releases](spout-pressure.mp4) follows another approach from
  Dot's earned entrance. Same straight walk on both builds. Compare
  touch steps 194–239, 312–362 and 451–509. The red volley still uses
  the shared projectile. Check the water jets near the floor warning
  on a small screen.
* [Tap the pump](pump-cover.jpg) shows the cover simulator in Crank97.
  The right view has the empty pail turning back to collect more water.

See [checks](../VALIDATION.md#the-spout), [Mac timing variation](../PERFORMANCE.md#the-spout)
and [capture commands](../BUILD.md#the-spout).

## Four ways back

[Saved arrivals, half speed](four-ways-back.mp4) ·
[Cover simulator departures](way-back-cover.jpg) ·
[Camera and GPU measurements](../PERFORMANCE.md#four-ways-back) ·
[Checks and limitations](../VALIDATION.md#four-ways-back)

The movie pairs the same four travelers before and after the gate and
lamp work. The left side uses `f6ae1e41` with the recording harness,
the right uses Bronze98. Both sides have the same turn requests and
pitch. The camera can now reach its intended position. Each section
includes frames 0–32, 78–104 and 165–239 of a 240-frame sweep. These
are Mac Metal views at 960 × 660, 60 samples per second played at 30,
without the UIKit controls. Look at the traveler’s feet as the beam
passes the lens. The door at the end uses identical framing.

* Windmere, 0 s. The first brown slab hid the traveler. Pegged braces
  and bound thatch now carry three ears of wheat. A dark backing
  separates the grain from the straw.
* Bellwater, 4.5 s. The lens was in the paddle wheel. The blades
  and bronze axle now sit over blue boards between two piers.
* White Spine, 9 s. The icicles and snow cap clear together.
  The red leaves echo the three working doors beyond the gold line.
* Blackroot, 13.5 s. The lower lens started clear here on both
  versions. Watch the turn near the lamp. A fork of wood and a
  pair of notes sit under the spotted caps.

The cover sheet shows an earned departure on the left and its
destination on the right in each row, captured with the final cache
and jamb hits on the simulator. Book can overlap the crests.
On the Spine the snowy slope fills the right side on arrival.

## The back of the crown

[Swipe comparison](turn-the-crown.mp4) · [Cover simulator](the-back-of-the-crown.jpg) · [Checks](../VALIDATION.md#the-back-of-the-crown) · [Cost](../PERFORMANCE.md#the-back-of-the-crown)

The left shows `cdc63bcd`. The right shows the direct turn. Both
use one earned Odyssey visitor with two lit windows. Each starts
from rest with the same tick and pose, on the same inset cover
layout. The projection now follows that inset. A single 189-point
rightward stroke runs from sample 16 through 63. The Mac host feeds
both paths after gesture recognition. All 96 readbacks are shown at
half speed. The boat and Landing V appear together on the right.
Some of the stones look paper thin during the turn.

On the simulator, read across each row for the front and the drag,
the single tap and the story exit, then Old Bell and Pin. The last
two are snapshots during a trade. The old shell does separate at
the handoff. Inspect the complete motion before judging it.

## The washing line

[Board comparison](the-washing-line.jpg) · [Checks](../VALIDATION.md#the-washing-line)
· [Procedure](../BUILD.md#the-washing-line)

Left to right, `9b1add4d` and the new touch panels. Mac Metal at
800 × 550. The same traveler and command stream reach the windmill
order (8,274), Fen's three clues (12,862), the wrong answer receipt
(12,864) and a Warden eligible for another slip (64,802 on the
Captain's Round route). The purse changes from 77 to 85 on both
sides. The new receipt explains why. Check the longest replies
and the highlighted answer at actual phone size.

## A House with Legs

[Watch the exchange](pass-the-pots.mp4) · [Earlier cover stills](the-back-of-the-crown.jpg) · [Motion tests](../VALIDATION.md#a-house-with-legs) · [Cost](../PERFORMANCE.md#a-house-with-legs)

Mac Metal at 60 Hz, High, 960 × 660 per source. Left is `bafc898d`.
Right uses the new articulated bodies, double hoist and hanging light.
The 13.5-second silent film retains the playing camera on both sides.
The last lighting pass uses a separate test clock.

| Start | Watch for |
|---|---|
| 0 s | The sketch on the salt pans. Legs bend below the pot. The grass still crosses a claw. |
| 2 s | Old Bell puts one set of knees down, then the other. Watch the purple pot all the way back to the shelf. |
| 4.5 s | Button waves Pin over. The upper claw clears the eye. |
| 7 s | Pin hides under the red pot. Two eyes look out above its spout. |
| 9.5 s | Pin's blue cup leaves the shelf on a cord. The first glow comes through the lid. |
| 11.5 s | The same lamp at 23:00. See the [glaze follow-up](#glaze-and-fire). |

## The coast and the pass

[Cold shoreline comparison](salt-on-arrival.mp4) · [Evidence](../VALIDATION.md#the-coast-and-the-pass) · [Cost](../PERFORMANCE.md#the-coast-and-the-pass)

The left side uses `ca4fb353`, the right side uses resident packed
terrain. Both use the Mac Metal host at 800 × 550, the same Kettle
visit and the same fixed camera at tick 7,012. This plays 52 draws
at 12 pictures per second so each streaming step is visible. The
simulation stays still. Watch the water's edge and the cliff behind
the tree. Both sides fill in near geometry over the first 39 draws.
The left side gains its pale salt streaks suddenly at draw 50.
On the right those streaks are present as the scene opens.

This shows a cold jump in the capture tool. Ordinary travel can warm
these pages earlier. The landscape still needs work on the angular
tree, hard edges beneath the water and repetitive cliff texture.

## Glaze and fire

[Watch the wick catch](glaze-and-fire.mp4) · [Checks](../VALIDATION.md#glaze-and-fire) · [Cost](../PERFORMANCE.md#glaze-and-fire)

Left is `574d148d`, right is the revised glaze. High, Mac Metal,
960 × 660 each before reduction, 60 Hz. Compare the honey pot before
the blue kettle lights, then the light across the lid as the wick
catches. In the first two seconds the clock on each isolated copy is
23:00. The second pair uses the earned 11:06 visit. The quiet dark
blues on the right let the wick stand out. The warmth belongs to the
light. The right edge of the pot and the thin bail still look angular
on a close look.

## Return to play

[![Supplies, Draw, Money and the inn](return-to-play.jpg)](return-to-play.jpg)

Left is `7af7bba1`, right is [Return to play](../VALIDATION.md#return-to-play).
Four compact Mac views use the same Scout in the cottage, with
honey cordial, the fifth lesson, the Brindlewick wagon and the
kitchen garden selected. **Play** in the paused lesson restarts
the demonstration. **Resume game** exits it. The cover simulator
also checked the inn and an estimate for the stable. Test the two
meanings of play with a new reader.

## From the string

[Watch willow and Firefly at half speed](from-the-string.mp4) · [Checks](../VALIDATION.md#from-the-string) · [Cost](../PERFORMANCE.md#from-the-string)

Talla's bench at 960 × 660 on the Mac. The left half uses the
`be27a9b3` practice drawing with the new harness and picker in place.
The right half uses the new drawing. Same camera, earned archer, bow,
binding, hold, four pulls and release times in both runs. The clip
keeps the full menu and shows two pulls. On the right the arrow
leaves the string, crosses the scale and lights its final mark. Look
at the timing of **Reached** and at the arrowhead beside the sun.
This measures the trial diagram. Check the same motions in the yard.

## Under the hammer

[The foot of the board](the-foot-of-the-board.jpg) · [Matched motion](under-the-hammer.mp4) · [Checks](../VALIDATION.md#under-the-hammer) · [Cost](../PERFORMANCE.md#under-the-hammer)

At the West Yard, follow the striped board, the shot and the second
catch from top to bottom. The stills compare the previous view on the
left with the new controls and safe framing on the right. Look where the
hint used to cross the traveler. The landscape cutout is on the left.

The film keeps the new camera and controls on both sides to isolate
motion. The right side shows the new steps, overlapping wheel turns,
arrow and shield. The blue arrow is easiest to see just after the bow
reaches **Full**. Six passages at half speed, with all controls visible.
The bar still crosses the raised arm on the middle sweep.
