[Current page](../../ARCHITECTURE.md) · [Contents](README.md) · [Previous](budget.md) · [Next](depths.md)

> Historical record through 1.33. Consult the [current guidance](../../ARCHITECTURE.md) before acting on it.

<!-- retained text begins -->
## Best behavior

The four animals at home and on the coast are drawn by code of their own.

| File | What it does |
|---|---|
| [pelt.c](../../../src/render/pelt.c) | One skin over a row of hoops, colored corner by corner, with tufts that start the color the skin is. Eyes with lids that shut. |
| [shaggy.c](../../../src/render/shaggy.c) | Claude and Sasha. The same bones, two coats and two heads. |
| [macaw.c](../../../src/render/macaw.c) | Stellum. Every long feather is blue on top and gold underneath. |
| [sage.c](../../../src/render/sage.c) | Andarna. |

**A pose is only numbers.** `Bones` holds a backbone, four legs, a tail and a face. Each mood says where they should all be, and `settle` moves from the last pose to the next one, so sitting down looks like sitting down. If nobody's been looking for half a second, it starts where it should be.

**Moods still aren't saved,** and nothing in the rules reads a pose. Claude's jump is the one new rule, `leap` in `catTick`. He always lands exactly on his spot.

**Closer means finer, and three distances are enough.** `lookedAt` sets `detail`, and everything asks `sides`. Colors are mixed in whole numbers, because it happens for every corner.

## Four new friends

[pets.c](../../../src/game/pets.c) is the rules and the words. [petsplan.c](../../../src/game/petsplan.c) is the furniture, the perches and the rock, without any rules, because the map tools link it. [render/pets.c](../../../src/render/pets.c) puts the four animals where they belong and [render/bigroom.c](../../../src/render/bigroom.c) draws the big room (area 84) and the yard (area 85).

| Key | Stored facts |
|---|---|
| `0x200018` | 25 bits: who's been met, who's had a treat and a stroke since sunrise, up to four hearts each for the three at home, whether Stellum and Sasha are with you, how many of Andarna's lessons you know and whether you've seen the big room. |

**Moods aren't saved.** `PetsNow` is made afresh by `placePets` whenever you arrive. Nothing counts how long you've been away, so there's nothing for a pet to be unhappy about.

**Closer means finer.** `lookedAt` chooses how many sides an animal's parts have from how far away it is. That took the middle frame of the big room from 19,545 triangles to 14,518. A picture check holds both new places under a limit.

**The Friends pages** run Reed, Cinder, the four, then the quilt. `FIRST_LODGER` is 3, after `PETS`, so older rows keep their numbers and the quilt is still one press up.

**Andarna's rock has to be dry.** The sea in that bay is a rule and not a wall, so a place can look free and still be under water when the tide's in. `tests/pets.c` walks round her at both tides.

## Whatever the weather

[day.c](../../../src/game/day.c) works the weather out from the sunrise count, the clock and the place. Nothing is rolled and nothing about the sky is saved. [skies.c](../../../src/game/skies.c) has Izzy, the hen, the snowman, the book, the umbrella and the musical box. [render/skies.c](../../../src/render/skies.c) draws them, and [weather.c](../../../src/render/weather.c) draws rain, snow and footprints.

| Key | Stored facts |
|---|---|
| `0x200014` | Seven skies, Izzy met, the umbrella and whether it's buttoned, today's snowballs and up to fifteen snowmen. |
| `0x200015`, `0x200016` | One bit for each of 56 tunes that's been heard. |
| `0x200017` | What the musical box is playing, counted from one. It has to be a tune that's been heard. |

**The calendar.** The valley keeps its five days of rain. Every fifth sunrise, starting with the fourth, is a dry one, and `dayInMind` gives those to wind, snow and fog in turn. `elsewhere` gives other regions their own.

**Snow costs nothing on other days.** When the valley's meshes are made, `snowCaps` changes the alpha of sloping corners from 255 to 254. The everyday programs treat both alike. On a snowy day three other programs mix white in at the corners, where this GPU already does its haze.

**The sound of it.** `listenTo` picks the theme. Outdoors a change has to last 150 frames before the tune follows it. Thunder is `FAR_THUNDER`, a sound and never a light.

**Waybells ring three times.** `far.bell` and `far.peal` belong to the session and are never saved. Neighboring stops never share a note.

The next free tags are `0x200019` and `0x210009`.

## Waybells

[waybell.c](../../../src/game/waybell.c) holds the names and the ride, and [render/waybell.c](../../../src/render/waybell.c) draws the post.

`0x20000c` stores one bit for each bell the traveler has rung. It only counts first rings. **Whether a bell can be ridden to comes from `farState`**, the same place that puts a badge on the world map, so an older save knows every place it has already found. A save with no rung bells has no tag and opens in 0.99.

**The map is the menu.** `ringWaybell` opens the world map with `far.ring` set, and `farmap.c` rides instead of following. `rideBell` uses `enter` like any door, so enemies go home and checkpoints work as they always have. The followed pin is kept.

**`sideSite` gives every open side adventure a place.** The needle, the notice, the Side page and the map mark all use it.

**`behindHouse` in [hidden.c](../../../src/render/hidden.c)** leaves out people who are wholly behind a building in Brindlewick.

## The camera and haze

`aim()` works out the turn, tilt, lens and near plane once a frame as four columns, `mx`, `my`, `mz` and `mt`. `place()` in each world program multiplies and adds them and returns the haze. Nothing that is the same for every corner belongs in the vertex program. Lamplight and shadows on the ground don't write depth, so pools can overlap.

## Muddy knees

[trades.c](../../../src/game/trades.c) holds the club and [render/trades.c](../../../src/render/trades.c) draws the beds, rocks, prints and pages.

| Key | Stored facts |
|---|---|
| `0x200007` | `club`. Joined, seven bits of marks for each trade, three things made and the presidency. |
| `0x200008` | `patch`. Seven bits for each of four beds: the plant, nights grown, watered and pleased. |
| `0x200009` | `finds`. Twelve treasures, five secrets, five animals and the six rocks opened today. |
| `0x20000a` | `barrow`. Five bits for each plant, then the five trails walked today. |
| `0x20000b` | `spoor`. Five bits for each present. |

See [trades.h](../../../src/game/trades.h) for the bits.

**Ranks aren't saved.** They come from the marks, with the same steps as every other skill. `validClub` uses them to refuse a marrow in the garden of somebody who couldn't have bought the seeds.

**Today's hollow comes from the day and the rock** in `hollowAt`, so closing the page doesn't move it. A rock is used up by the first knock, whether or not you stay.

**A trail is one site that moves.** `liveSite` puts it at the next clue, so the prompt and the needle follow without any extra sites. Half-walked trails live in `Club` and are forgotten when the game closes.

**The night's work is `clubMorning`,** beside the shop's and the housemate's. Beds and rocks are solid through `clubBlocks`.

## Room for two

[housemate.c](../../../src/game/housemate.c) holds the three newcomers and [render/housemate.c](../../../src/render/housemate.c) draws them, their belongings and the party.

| Key | Stored facts |
|---|---|
| `0x200006` | One word of 17 bits: who you've met, how many favors each has had, who said yes and to which question, the three things a party needs, whether they've moved in and whether they've given you something today. See [housemate.h](../../../src/game/housemate.h). |

**A favor is written down when it's finished.** Corners, pedals, the goose and the audience live in `Company` and are forgotten when the game closes. That keeps half-done errands out of the save.

**`validCompany` knows the order things happen in.** Nobody has a favor done before you've met, nobody says yes without three favors and a loft, and nobody moves in without a party.

**The party is a conversation with a camera.** `partyNext` turns six pages, `partyCamera` picks where to stand and `celebrating` keeps the villagers from being in two places. The save changes on the last page, so closing the game halfway only means having the party again.

**The morning's work is `companyMorning`,** called from the same place as the inn's and the shop's. `companyBlocks` makes the cart, the desk, the horn and the arch solid.

## Room to grow

[hillside.c](../../../src/game/hillside.c) holds the work on the cottage and areas 64 and 65. [annex.c](../../../src/render/annex.c) draws it.

| Key | Stored facts |
|---|---|
| `0x200005` | One word of 25 bits: seven pieces of work, the wall and roof colors, how far each pot has grown and which have had water today. It needs the deed. See [hillside.h](../../../src/game/hillside.h). |

**The cottage isn't part of the village any more.** The other eight houses are baked into the resident village buffer. This one has its own, in `cottageGeometry`, keyed on the first thirteen bits. It's built with the village while the game loads and again only when one of those changes, so nothing is uploaded on a walk. The untouched cottage is the same geometry as before.

**What's built is solid.** `cottageBlocks` answers for the sunroom, the porch posts, the swing and the lamps, and only for a traveler who has them.

**The plans page draws its own picture** from `rect` and `inkFace`, with the row under the cursor faded in.

<!-- retained text ends -->

[Current page](../../ARCHITECTURE.md) · [Contents](README.md) · [Previous](budget.md) · [Next](depths.md)
