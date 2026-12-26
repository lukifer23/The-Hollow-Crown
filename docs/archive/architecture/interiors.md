[Current page](../../ARCHITECTURE.md) · [Contents](README.md) · [Previous](signs.md) · [Next](budget.md)

> Historical record through 1.33. Consult the [current guidance](../../ARCHITECTURE.md) before acting on it.

<!-- retained text begins -->
## A whistle at the pass

* Format 29 domain two record `0x20007` holds the kid, drum, release and call in low-to-high order. The kid and drum may be inspected in either order. Release requires both. The call requires release. Omit zero. Reserve `0x20006`, `0x60010` and bit 5 of the book for the future-data fixtures. Use `0x60011` for furniture 16 and `0x60040` bit 6 for Len’s tale. The writer emits the new story after the pottery record, with the same check and bank verification as the other domains. Reject an impossible combination. Preserve a newer record, including an unexplained journal ID 25.
* Three things can open story 25. Reading the molt already counted in 0.65. The two field interactions record their own evidence. Only an explicit choice can displace an active earlier story. The two marks in Found Places derive from the call together, outside the village's 16-bit survey. The same ground coordinates feed the route preview, gate arrival, zoomed atlas and perch inset.
* The 33.1 m line runs from the drum at (286, −80) to the kid at (316, −94). Keep one transient grip and no distant combat AI. At 60 Hz there are 91 ticks of warning before the downstroke and 18 ticks of grip grace. Story, or two failed attempts in the same visit, gives a steady grip. Leaving the hollow or reloading returns the loop to its drum. Save the release before the shepherd picks up the passenger.
* The lower and upper perches at (300, −66) and (390, −34) are 95.5 m apart horizontally and 63.2 m apart vertically. The authored rise and bank run for 660 ticks each way. Only the rider’s position follows the arc for terrain residency. A save during flight uses the departure coordinates. Arrival puts the traveler on clear ground, resets the follower trail, restores the shoulder camera and checkpoints. The sky road on paper follows the same curve. Rime and Leafwing retain their own flight models.

## Afterlight

The Last Watch uses four separate room IDs, 19–22, plus their own entry and exit sites. Transition through paired sites and face away from the door on arrival. The hall's sloping floor is shared by the room, camera and traveler. A local reflection consumes one R1 edge and 12 mana. It can't repeat on a held button. One reflection plus the traveler's grounded foot must hold opposite rings for 42 simulation ticks. The imprint, its age, partial screw travel, hammer motion, glowing rays and the short reenactments are transient. L1 with R1 retains Hearthfire.

Format 29 record `0x20008` stores the eight stable facts in `afterlight.h`. No record means no entry. Validate the glass on entry, the open press before the slips, and the slips, damaged seal and hearing before the saved refusal. The bowl and the boots are independent. A door on a saved character never requires replaying an earlier visit. `hallGoal` routes between the hall, scribes and bunks, uses the court for the forge and gives a usable exit to someone tracking another story. Evidence controls questions separately from the quest.

The 0.67 static room buffers total 116,160 triangles, 219,035 packed vertices and 348,480 indices (4,103 KiB). Only one space submits its room geometry. The CSV column `render_area` identifies the drawn scene for menus and character previews where it may differ from the traveler's saved area. Use those room loads as the baseline for an on-demand cache.

## Open doors

[homes.c](../../../src/game/homes.c) holds the six houses in Brindlewick, areas 58 to 63. [render/homes.c](../../../src/render/homes.c) draws them with the shared half-size room.

| Key | Stored facts |
|---|---|
| `0x200004` | One word of 28 bits: houses seen, kittens found, who lives at the cottage, puzzles done, the thing being carried, things given back and the share in the shop. See [homes.h](../../../src/game/homes.h). |
| `0x210003` | The sweet shop's jar, in day-ticks. It needs a share. |

Records are written in rising order and the reader insists on it. `check74` saves every kind of late record together, because [one pair was once the wrong way round](../validation/20-094.md#0951--a-bow-and-a-needle).

**The puzzles are not saved.** `Household` holds the levers, papers and clock hands and clears on the way in. Only the finished ones are kept.

**`houseOf` and `homesWay` are in `roads.c`.** The map tools link without the game. Any story followed indoors points to the door out.

**The jar fills with the inn and the wagon**, in `serveCustomers`, while the traveler is moving about.

## Do come in

[callers.c](../../../src/game/callers.c) holds seven more rooms, areas 66 to 72, and [render/callers.c](../../../src/render/callers.c) draws them, their furniture and the signs outside. The rooms use the same carpentry as the six in Brindlewick, from [joinery.h](../../../src/render/joinery.h).

| Key | Stored facts |
|---|---|
| `0x20000d` | One word of 16 bits: seven doors seen, five puzzles done and two bits for the share in each shop. See [callers.h](../../../src/game/callers.h). |
| `0x210004` | The Second Bowl's jar, in day-ticks. It needs a share. |
| `0x210005` | The bakery's jar. |

**One counter serves three shops.** `openCounter` takes a trade and `counters[]` has its goods, its parts and its words. `mindShop` fills all three jars. The sweet shop's own records haven't changed.

**`Call` is not saved.** It holds the ropes, crabs, jars and notes, and clears on the way in. Only a finished puzzle is kept.

**A door faces whichever way its wall does.** `callFacing` is used for the way out, the sign and the tests.

**`journeysEnd` stops when it would go back the way it came.** For a story nobody has begun, two places can point at each other. Where it used to stop depended on how many areas there were.

A new room also needs a case in `plans.c`, and `tests/survey.py` fails without one.

## Nobody ever knocks

[visits.c](../../../src/game/visits.c) holds nine more, areas 73 to 81, and [render/visits.c](../../../src/render/visits.c) draws them. They're calls 7 to 15 in the same row as the seven above. `callDoor`, `callOut`, `callAgain`, `callFacing` and `callTown` answer for all sixteen. The shared furniture is in [callroom.h](../../../src/render/callroom.h).

| Key | Stored facts |
|---|---|
| `0x20000e` | One word of 22 bits: nine doors seen, seven things finished and two bits for the share in each shop. See [visits.h](../../../src/game/visits.h). |
| `0x210006` | The Toast Works' jar, in day-ticks. It needs a share. |
| `0x210007` | The Midnight Kitchen's jar. |
| `0x210008` | The Chocolate Tap's jar. |

**`visitTick` runs once a step indoors**, for the toaster, the bubbles, Old Moss, the easel and the toys. It keeps its clocks in `Call`, which isn't saved. Nothing in it can fail for good: the clocks wait, or go round again.

**`bubbleAt` and `toyAt` are used by the rules and the pictures**, so what's drawn is what can be walked into.

**The portrait is drawn from the save**: hair, skin and coat. Nothing about it is stored except that it was painted.

The next free tags are in the section below.

## Wild things

[wilds.c](../../../src/game/wilds.c) has eight neighbors with 33 places to be found. **Nothing about where they are is stored.** Place, pose and shyness come from the clock, so they cost no simulation when nobody's near. [render/wilds.c](../../../src/render/wilds.c) draws them. They aren't in `habitat[]`, which is still the eight older animals. That table went from 151 dens to 181, and `tools/habitats.py` refuses more than fourteen within reach of any spot.

[gully.c](../../../src/game/gully.c) has the rules of Snaffle Gully, area 82, and [render/gully.c](../../../src/render/gully.c) draws it. Its walls and washing lines are in [gullyplan.c](../../../src/game/gullyplan.c), because the map tools link the world without the fights.

| Key | Stored facts |
|---|---|
| `0xa0501` to `0xa0508` | Where and when each neighbor was first seen, packed like the older field notes. |
| `0x20000f` | Two bits for Ivi's frames: read, and filled. |
| `0x200010` | Sixteen bits for the gully. See [gully.h](../../../src/game/gully.h). Beating Ma and having supper with her can't both be set. |

**Two ways, one ending.** `gullySettled` is true after either. Everything else asks that, not which one it was.

**The safe line.** Nothing passes `GULLY_LINE`, in any mode, and nothing can be hit from behind it.

**Sheets aren't saved.** `Game.sheets` counts down until each one is hung up again.

**The notice board has 128 places now.** `BoardNews` has one 64-bit word for chapters and one for side notices.

The next free tags are in the section below.

## Finders keepers

[trove.c](../../../src/game/trove.c) has the rules for treasures, trails, collections and Velvet. [troveplan.c](../../../src/game/troveplan.c) has the cellar's walls and furniture and the treasures' names, because the map tools link the world without the rules. [render/trove.c](../../../src/render/trove.c) draws all of it. The cellar is area 83, reached by a hatch in the cottage.

| Key | Stored facts |
|---|---|
| `0x200011` | Fourteen bits for the arms. Two for each trail, one each for which of a pair is in hand, then the cellar seen and Velvet met. |
| `0x200012` | Twelve treasures and six small pools that stay frozen once somebody's frozen them. |
| `0x200013` | Twenty-four small finds, three finished sets on show, and whether Rowan's socks are off. |

**Pairs, not replacements.** A new weapon has the same number as the old one of its kind. `holds(p, SWORD)` says that Bodkin is in hand. Damage, reach, pace and the picture all ask that. A trail has to be finished before its bit is valid.

**Tricks.** `Missile.hops` and `Missile.home` belong to a flight and are never saved. An arrow can hop twice, and only to somebody it could have reached. Light from Come-Back can hit each foe once on the way out and once on the way back.

**Hiding places are data.** `props` says where, what it asks for and what's in it. Nothing about an open one is saved until its treasure is taken.

**Directions.** `roadTo` knows Owlhold's two doors. In `localTask`, a later chapter with no road from an old room lets the room answer.

<!-- retained text ends -->

[Current page](../../ARCHITECTURE.md) · [Contents](README.md) · [Previous](signs.md) · [Next](budget.md)
