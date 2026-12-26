[Current page](../../ARCHITECTURE.md) · [Contents](README.md) · [Previous](interiors.md) · [Next](wardrobe.md)

> Historical record through 1.33. Consult the [current guidance](../../ARCHITECTURE.md) before acting on it.

<!-- retained text begins -->
## Near and far in the same square

The country outside Hearthvale is stored in squares of 16 meters. Since 1.01 a square starts with its grass, then its flowers and woodland trees for close to, then simpler ones for far off, then everything else. `Meadow` in `render.h` says how long each part is, and `staticGeometry` in `scenery.c` leaves out what it doesn't need. Nothing is uploaded again.

* **Past 30 meters** grass thins out, a few blades at a time, down to a fifth. Apples become three triangles each.
* **Past 48 meters** a square uses its far flowers, ferns and mushrooms. In Bellbough it also leaves out what's inside the Common Tree.
* **Squares out of sight are skipped exactly,** by their real edges. Portraits push the picture sideways, so they keep the old, looser rule.
* **What's left out has to be listed in the order it's stored,** or a tree that's in the way of the camera won't be hidden.

## Where a frame goes

Measured on a real Tekko, for 1.03. The screen changes every 18.1 ms. The processor gets a frame ready while the graphics chip draws the one before, so together they have two of those, 36.2 ms. **A millisecond saved on either side counts the same.** A frame that needs 37 waits for the next change and takes 36 instead of 18.

* **The graphics chip works through corners, not pixels.** Drawing less than half as many pixels saves 3 ms. Drawing twice as many triangles costs 10.
* **It works through every corner between the lowest and the highest in a draw,** whether or not they're used. The few hill pages that join the near ground to the far mentioned corners all over the sheet, so 300 triangles cost nearly a millisecond. `drawHorizon` in `stream.c` gathers them into a short list first.
* **Whatever moves costs twice.** It's built and copied every frame. A thousand moving triangles take the processor about half a millisecond, and a thousand still ones take it almost nothing.
* **Tell it what to forget.** `forgetDepth` in `gpu.c` says nobody wants the depth of a finished picture, and the screen is cleared before anything's drawn on it. Without that the chip copies both through memory. Two lines, and late frames went from 16% to 10%.

**Things that stand still** go through `stillAgain` and `stillKeep`, in `stills.c`. Draw between the two. The first time, it's put on a shelf in graphics memory, and after that it's only pointed at. Anything that changes the shape has to be in the `look`, and anything that moves has to stay outside.

**Backs nobody sees** are marked when a model is made. `tools/backs.c` looks at each face from behind, in every direction, and if something's always in the way `drawModel` can skip it. That's a fifth of a person. A mirrored hand turns its faces over, so the sign comes from the joint.

**The far countries leave out what's behind you.** Everything built at the start of a district, like mills, arches and hay, used to be drawn whole from anywhere. `buildPart` in `scenery.c` cuts it into at most 96 lumps, in the order it was built, and `drawMonuments` only sends the ones in view. The White Spine's busy view lost 3,700 triangles and looks the same.

**A house hides its own walls.** `sortWalls` in `scenery.c` puts everything on a village house into its body and four walls, going round. Each wall has two parts: what's always drawn, and the small things between the two `upClose` marks in `village.c`, which are left out beyond 28 meters. `visibility.c` already knew what's behind a house, so each wall is one more thing to ask about. Anything on a wall that's no higher than the eaves sorts itself. `tests/twice.c` and `tests/flicker.c` add the houses themselves, because `villageCell` doesn't have them any more.

**Every region has a limit,** `REMOTE_VERTICES`, which is 76,458 triangles. Windmere and Blackroot are within a few hundred of it. Use `linkBeam` where nobody can see the end. On a desktop computer the game stops if there's too much.

**To see how a place looks,** `build/sights` stands a camera anywhere and takes a picture. The line to type is at the top of `tests/sights.c`.

Two things were tried and taken out, because the Tekko said no. Sending each shared corner of a moving thing only once cost the processor 3 ms and saved nothing. Joining the far woods into fewer draws made no difference at all.

## Looking twice

`tests/flicker.c` knows the shapes, and compares them two at a time, a place at a time. It never sees people, creatures or anything that moves, and it lets small patches through. `tests/twice.c` looks at the finished picture instead. It links the real game, plays a recorded journey, and every so often draws the same moment four more times with the camera less than half a millimeter away. An edge hardly moves. Two surfaces in the same place swap over in patches. If it's still happening in the next frame, it counts.

Then it sends a ray through the patch, builds the area again, and prints the addresses that drew whatever the ray hits first. `land.c` and `rig.c` are copied into `build/` with one line added each, so the game itself has no test code in it. The build stops if either line can't be added. Still things are drawn again from the start while it's asking, because what's on the shelf has no address.

`tests/mash.c` has no pictures. It plays part of a journey, then presses buttons at random with the memory checkers on. Every half second there has to be a save that's valid. Every two minutes it has to be able to get back to walking about by pressing B, A and Start.

With `nosy` it looks at things instead. It plays each journey, and every time something new is saved, three copies of the game set out from there. Each works out where it can walk to and goes up to twenty things in a shuffled order. Stories are written in one order and children pick another, and then a save can have something seen with a step missing before it. The game won't write that down. The shuffle matters: things that belong together are numbered in story order.

**How people stand about** is in `src/render/manners.c`. Only drawing knows about it, so nothing there is saved and nobody's day changes. Each person drawn lately has a small memory: which way they've got to in turning round, when they last waved, and where their hands and head were. `mannersOf` turns that into a pose. If a pose changes all at once, `softenPose` and `softenHands` carry on from the old one. Animals use `turnTo` and `easeTo`, and `noticing` says how far to turn a head to look at you.

`tests/film.c` walks up to everybody, talks to them and walks away, and measures every hand, boot and head at every tick. `tests/jerks.c` follows everything with joints through the recorded journeys and compares each corner with where it was two ticks before. It leaves out you, anything beside another just like it, and camera cuts.

## The Starless Isles

`isleplan.c` has nine round islands and nine round things on them. `isleSolid` says no to anywhere that isn't on an island, but only for somebody on the ground. In the air `isleStep` moves the traveler with nothing underneath, and a quarter of the usual weight (`ISLE_FALL`, `ISLE_JUMP`). On landing, `islesTick` checks the ground. A near miss slides to the edge, and a real one is carried back by a cloud to the last place they stood. A save made in mid air keeps that place too.

One word is saved, `isles`: the lamp's three pieces, who's been met, who's been found, how far the giggling one has run, and how many games have been won. `validIsles` checks that they happened in order, and that the ending and Rime came first. Which spots have a star in them during a game isn't saved.

The area has its own sky, `starlessSky` in `gpu.c`, drawn as plain bands behind everything. The gap in the vale's night sky is a hole in the same loop that draws the ordinary stars. `fourStars` fills it once `LOOKED_UP` is set.

`tests/isles.c` walks and jumps off every island in sixteen directions. `tests/reach.c` finds every place to press A, and `tests/discover.c` asks the journal for the next step at each stage from every area.

## The Muddy Show

`show.c` owns the judges, what each entry is like (`entryLikes`), the ribbons and the rivals. `showPlan` in the same file says where the tent stands, and `render/show.c` draws it from there. The seats and tables that stop the traveler are in `world.c`.

Two words are saved. `show` has today's ribbons, the judges who've been pleased, the red ribbons and cups, and how many cloud melons and grumpy sprouts are in the barrow. `showbook` has what's on the tables, the two plants' secrets and the best ribbon from each table. `showMorning` clears the tables. `validShow` refuses ribbons that couldn't have been won.

The judge is chosen by the day, so all six come round in six mornings. `tests/show.c` checks that every judge likes something on every table that can be had without winning anything first.

## Gone fishing

* **[tackle.c](../../../src/game/tackle.c)** has the twenty fish. The first three are the old `Water` catches and still go in the pack. `whoBites` picks one when the line goes in, from the water, the hour and the sky. It never picks a special one before `MET_FATHOM`.
* **`Save.tackle`** (tag `0x20001a`) is Fathom, the float and the golden rod. **`Save.shoal`** (`0x20001b` to `0x20001f`) is the longest of each new kind, seven bits each, four to a word. `validFish` rejects a length that fish can't be.
* **`fishNext`** is the easiest one left. Fathom, the notice board and the needle all ask it, so they always agree.
* **[shoal.c](../../../src/render/shoal.c)** draws one body with twenty sets of clothes. `detail` drops the corners for the tank, where there can be twenty at once.
* **Six slips** follow `COUNT_SWIFTS` in [jobs.c](../../../src/game/jobs.c), in two sets of three. `riverJob` and `clubJob` say who can see them.

## Something in the pot

* **[cooking.c](../../../src/game/cooking.c)** has a larder of ten things: five from the pack and five from the barrow. `stirIt` compares what's in the pot with each recipe, in any order. Ingredients are only used by `useUp`, when something's eaten, kept or sent.
* **`Save.pot`** (tag `0x200019`) holds ten dishes, today's meal, whether today's order went out, how many have, and `BOOKS_RIGHT`. `potMorning` clears the meal and the order.
* **`orderToday`** comes from the sunrise, so it isn't saved. `dishPossible` leaves out anything whose ingredients the traveler couldn't have yet.
* **[money.c](../../../src/game/money.c)** keeps no books. `business` asks each till what it's doing. For an inn that isn't open yet, it adds up everything there is to pay before the first guest.
* **`settleJars`** pays one full jar to a save whose only shares were in the five far shops. It marks the save so that it can't happen twice. Buying any share marks it as well.

<!-- retained text ends -->

[Current page](../../ARCHITECTURE.md) · [Contents](README.md) · [Previous](interiors.md) · [Next](wardrobe.md)
