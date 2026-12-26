[Current page](../../ARCHITECTURE.md) · [Contents](README.md) · [Previous](companions.md)

> Historical record through 1.33. Consult the [current guidance](../../ARCHITECTURE.md) before acting on it.

<!-- retained text begins -->
## Everybody's opinion

[heard.c](../../../src/game/heard.c) has a line for each of the people in [news.c](../../../src/game/news.c), in the same order. `tellNews` tells the first lot first. A `%s` in a line is whatever you called your stars.

The nine visitors are places of their own from `DAY_OUT` on. They're only solid while they're there, so they're not in the lists in world.c. [render/heard.c](../../../src/render/heard.c) draws them, their suitcases and the paper stars.

`p->heard` is three words: 75 opinions, nine visitors, and Nought.

**Scenery that stands still** is put away in graphics memory the first time it's seen. No more than 240 KB of it goes in one frame now, and the rest waits for the next. See [stills.c](../../../src/render/stills.c).

## Hop Hill

[hophill.c](../../../src/game/hophill.c) has the three lessons, [hillplan.c](../../../src/game/hillplan.c) says where things are, and [render/hophill.c](../../../src/render/hophill.c) draws them. It's a side notice, like the Midwinter Fair, and not part of the campaign.

`p->hop` is 22 bits: been there, met her, five clocks, five finds, seven lamps, measured, grown, and today's present. `validHop` won't have a later lesson without the earlier ones.

`cinderSize` is the only place that says how big she is. `bellwingGrown` in [beasts.c](../../../src/render/beasts.c) gives her the longer neck, crest and horns.

## The Old Post Roads

[postroads.c](../../../src/game/postroads.c) has the story, the sorting and the lamps. [postplan.c](../../../src/game/postplan.c) says where things are, and [render/postroads.c](../../../src/render/postroads.c) draws them.

`p->post` is 22 bits: asked, been in, met Express, sorted, been on the road, nine lamps, six letters, the map and the answer. `validPost` won't have a later step without the earlier ones, or a gap in the lamps.

`postFirst` says which story has to come before this one, so that the needle always has somewhere to go. `roadBlocks` stops you where the light does.

`witnessed()` holds 128 story cards now, and the bestiary has room for 256 people. Tags `0x200049` to `0x200050` are only written when they're needed, so an older save looks the same as it did.

## Warm Rock

[warmrock.c](../../../src/game/warmrock.c) has the story, the taps, the eggs and the lessons. [warmplan.c](../../../src/game/warmplan.c) says where things are, and [render/warmrock.c](../../../src/render/warmrock.c) draws them.

`p->warm` is 15 bits, under save tag `0x200052`. The taps and lessons aren't saved until they're finished.

The dragons are Cinder's model in other colors. `drakeCoat` lends one drawing six colors, and `NULL` gives Cinder hers back. `warmBlocks` only puts a dragon in your way while it's at home.

`ownMap` in [country.h](../../../src/game/country.h) decides whether a place opens its own map. Everywhere does, except for open country, the cottage and the inn, so a new place can't be forgotten.

## Talking, notices and starting up

* **Whoever's talking has the whole view.** `figure()` and a few animals call `noteFace` each time they're drawn. `faceToFace` in [staging.c](../../../src/render/staging.c) stands the camera beside you, looking at that face, and tries other angles if something's in the way. A person with a view of their own keeps it.
* **A notice waits its turn.** `note()` never writes over a line that somebody's saying. It keeps the notice in `later`, and `waitItsTurn` in [loop.c](../../../src/game/loop.c) puts it up once you're walking about again.
* **Far fields are simpler.** From 150 m, a square of ground folds in two if that's out by less than a pixel. Two pages only simplify the edge between them if they're both past 250 m, so there's never a gap. See [horizon.c](../../../src/render/horizon.c).
* **The sound opens to one side.** On a Tekko it can take a second and a half to wake up. The rest of the game doesn't wait for it, and the music starts when it's ready.
* **`Start-up:` in the log** says how long each part of starting took.
* **How a blade is carried** is `carriedBlade` in [fencing.c](../../../src/render/fencing.c). `gait.trail` goes from 0, at your side, to 1, streaming out behind, and `trailBlade` in [motion.c](../../../src/game/motion.c) eases it.
* **There's room to grow.** Tunes have eight words in the save, so 256 of them, under tags `0x200053` to `0x200057`. The board can hold any number of stories and 128 side notices.

## Six kinds of dragon

[kinds.c](../../../src/game/kinds.c) has the story and the sitting still. [kindplan.c](../../../src/game/kindplan.c) says who's where and what's written about them, and [render/kinds.c](../../../src/render/kinds.c) draws what they do.

`p->kinds` is 20 bits, under save tag `0x200058`: asked, eighteen notes, and the picture.

`kindAct` says what a dragon is doing from the clock alone. The drawing, the card and the tests all ask it, so what you see is always what gets written down. `kindPlace` says where each dragon is today, and nothing else decides that.

**Words in a save go in the order of their numbers.** The reader stops at one that's out of order, so a new one goes where its number says and not beside whatever it's like.

## Wings and Weather

[winds.c](../../../src/game/winds.c) has the story, the board and the cupboard. [weatherround.c](../../../src/game/weatherround.c) is the flying. [windplan.c](../../../src/game/windplan.c) says where everything is up there and how each dragon flies, and [render/winds.c](../../../src/render/winds.c) draws it.

`p->winds` is 18 bits, under save tag `0x200059`: asked, four labels, whether you beat the geese, four hooks, the first drawer, finished, today's weather (three bits, gone at sunrise) and who you flew with last (three bits).

**The Weather Round is a page and not a place.** You're still on Hop Hill as far as a save is concerned, so there's no such thing as being saved in midair.

**The clouds are put away.** The sea and the eleven heaps are drawn once and kept on the graphics chip, and only drawn again when the light has changed by a tenth. `sunlit` gives them their colors, so they never go the color of a rock.

`goalSpot` is what the arrow points at, what the D-pad flies you to, and what the tests aim for.

**Nothing here needs drawing twice to be seen from both sides.** The graphics chip never hides the back of anything. Two sheets in one place can flicker.

## The Grumbling Peak

[peak.c](../../../src/game/peak.c) has the story, the squalls, Dudgeon, the lightning and the counting, and [render/peak.c](../../../src/render/peak.c) draws them. It's the same flying as [Wings and Weather](#wings-and-weather), with `winds.peak.here` set.

`p->peak` is 15 bits, under save tag `0x20005a`: asked, five stopped, five stopped by holding steady, been there, Dudgeon stopped, stopped by counting, and told Marn. How many paws are left isn't saved.

**There's no health up there.** `pips` is how much more your dragon can take. It never touches `p->hp`.

**Difficulty** changes how many breaths it takes, how fast the hail flies, how long the air glows before lightning (`boltWarns`), how hard the wind shoves, and whether there's a second ring. The tests fly all seven dragons through it at all three.

**You can't shelter and fight.** `riled` runs for ten seconds after a breath, and nothing lets you ride it out until then.

**Nothing flashes.** The storm lights up over 50 ticks or more, and fades just as slowly. A bolt's a thin line that fades, and the sky never jumps.

**A cloud lights up for every beat,** so you can play it with the sound off.

`peakWall` is how wide the rock is at any height, with the storm on top until it's gone. You slide round it.
<!-- retained text ends -->

[Current page](../../ARCHITECTURE.md) · [Contents](README.md) · [Previous](companions.md)
