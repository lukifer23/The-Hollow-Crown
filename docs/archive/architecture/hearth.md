[Current page](../../ARCHITECTURE.md) · [Contents](README.md) · [Previous](capital.md) · [Next](companions.md)

> Historical record through 1.33. Consult the [current guidance](../../ARCHITECTURE.md) before acting on it.

<!-- retained text begins -->
## Another dawn

[again.c](../../../src/game/again.c) decides what a second journey keeps. [shelf.c](../../../src/game/shelf.c) asks the questions on the title page.

`dawnAgain` takes a finished traveler and returns a new one. It starts from an empty `Save` and copies in only what is meant to come, so a field nobody thought about starts again. The first slot is read and never written. The new traveler goes to the ordinary creation page, and the ordinary first save puts them on the card. Before that, nothing has changed.

| Key | Stored facts |
|---|---|
| `0x200001` | Seventeen bits. A second journey, which ending came last time, one of four keepsakes, how many journeys came before (up to 7), eight lights, the hill. |
| `0x200002` | The trunk. Bits 1 to 15 are coats and 27 to 29 are cloak signs. Only allowed beside `0x200001`. |

Any other bit protects the bank. Tags from `0x200003` belong to [pretty things and the world map](depths.md#pretty-things-and-the-world-map).

**Which slot.** `emptySlot` prefers one with no erased traveler still waiting to come back, then the lowest number. With nowhere to go the page says so. The card is read again at the end of the hold, in case it changed.

**Coats.** `canWear` accepts a coat from the trunk or from a finished quest. A quest still has to be done again for its story, but the coat is already there. `STORY_COAT` has no quest and comes from the hill.

**The lights.** `againOpen` hides the nine sites from everybody on a first journey, so nothing can be targeted. `nearest`, the map and the drawing all ask it. The lantern stays while its words are on screen.

**Drawing.** `drawModel` and `modelVertices` write vertices straight into the batch. The pictures are byte-identical and the desktop draw step fell from 0.344 to 0.311 ms. On the handheld it made no difference that could be measured.

The 0.87 x86_64 build uses 1,140 bytes for a Save and 30,304 for a Game. A traveler on their first morning again takes 136 bytes on the card.

## The inn

[lodge.c](../../../src/game/lodge.c) owns every rule about the inn. [cellarplan.c](../../../src/game/cellarplan.c) is the floor plan of the cellar, read by walking, enemy guidance, the map and the picture. [lodge.c in the renderer](../../../src/render/lodge.c) draws the house, the yard, both rooms, the pots and the ledger. Areas 39 and 40 load one static room each, on entry.

| Tag | Holds |
|---|---|
| `0x180001` | Thirty-one bits. The sale, the key, five repairs, two people, today's gifts, the cellar, the name, the paint and the thing over the fireplace. |
| `0x190001` | The till, in coins times ticks of a day. |
| `0x1a0001` | The larder, in ticks. |

All three are absent until earned. `validInn` refuses a mended inn nobody owns, a cook without a kitchen, guests before three repairs or a shelf item that hasn't been found. No story reads any of them.

**Coins and property move together.** `agree` makes the change on a copy of the save, checks it and only then hands it over. A refused write leaves both as they were.

**The sum can't go below nothing.** Income is guests times one, or times two with supper, less wages, and never less than zero. The till holds eight of the best possible days and then stops. It moves only while somebody is playing, on the same clock as [Six Feet Trading](depths.md#six-feet-trading), so sleeping doesn't fill it and staying away doesn't cost anything.

**No shop hiding in the gifts.** Tea is given only to a traveler with none, and the garden keeps its bloom from anyone carrying three. Sleeping over and over can't be turned into coins.

**A house on old ground.** The walls stand where there used to be grass. A traveler who saved there is moved to the nearest clear spot by the ordinary recovery and told so. Every old standing place on the plot is tested.

Guests are drawn from the people a traveler has met. `innVisitor` works out who is in from the sunrise count, so nothing about them is saved.

`ENCOUNTERS` was 64 of 64 here. [Since 0.82](capital.md#room-for-the-rest-of-the-road) it can grow. Speakers were 33. Print plates sat in a sheet of seven by five, 1,176 by 960 pixels.

## Hunts and the Thorn Court

[thornwild.c](../../../src/game/thornwild.c) owns the wood, the hunt book, the ranks and the keepsakes. [thorncourt.c](../../../src/game/thorncourt.c) owns the king. Both floor plans live in [wildplan.c](../../../src/game/wildplan.c), read by walking, enemy guidance, the map and the picture. Areas 37 and 38 load one static room each, on entry.

| Tag | Holds |
|---|---|
| `0x160001` | Twenty-two facts about [the Thornwild](../../guide/nightwardens.md#the-thornwild). None but the hunt book may exist before Old Hedge has sat down. |
| `0x170001` | Six facts about the court. None may exist before all three hunts are written up. |

No story reads either record. Both are absent until earned, so an older save opens unchanged and stays the same size.

**Signs come first.** Each quarry has three signs that can only be read in order. It isn't in the wood until the third. A sign can't be read while a foe is within nine meters, so A never opens a page in the middle of a fight.

**Ranks are worked out, never stored.** `wardenRank` counts the owl, the hunts written up and the king. `keepsake` reads the same bits, and motion and combat ask it.

**Three cords.** The king can be hurt while a cord stands but not beaten. Cutting one staggers him for 132 ticks. `BEAT_KING` ends the fight and `SENT_WORD` ends the errand, so a save between them opens beside a king who is listening.

**Thistle** is drawn by `traveler` from a private copy of the game that nobody plays. The figure has its own hair, coat and face and shares every joint and animation with the player.

`ENCOUNTERS` is 59 of 64. The next crowd needs a wider `Foes` or a second table. Speakers are 30. Print plates sit in a sheet of eleven by three, 1,848 by 576 pixels.

## Frost, Briar Edge and fair turns

[frostwork.c](../../../src/game/frostwork.c) owns the lesson, the spell, the ice crossings and the crack. [briar.c](../../../src/game/briar.c) owns the wood, its four kinds of enemy and its rewards. Area 36 is one static room loaded on entry.

| Tag | Holds |
|---|---|
| `0x140001` | Facts about [Frost](../../guide/nightwardens.md#say-please-to-the-water). The lesson, two frozen crossings, two finds and the first crack. |
| `0x150001` | Fourteen facts about [Briar Edge](../../guide/nightwardens.md#briar-edge). None may exist before the red sign has been read. |

No story reads either record. An unlearned Frost and an unread sign are absent, so an older save opens unchanged and stays the same size.

**Turns.** `waitsTurn` lets one blade and one shot wind up at a time, never starting within 16 ticks of each other. Whoever has had fewer goes steps in first. Story difficulty shows a single warning. A captain waits for nobody. A sentinel holds still behind its shield while the rest step back and circle.

**The chosen foe.** `fight.chosen` holds a foe picked with A until it is beaten, hidden or 15 meters away. It is never saved. With nobody chosen, aim follows the nearest foe as before.

**Guards.** `fight.broken` counts the ticks until a shield arm recovers, 42 or half that in Story difficulty. The camera takes in up to 1.1 meters more when several foes are close, unless Steady camera is on.

**Presses.** A dodge pressed during a cut of 30 ticks or less waits for the cut to finish. Longer techniques remember a late press for ten ticks.

**Frost.** `chill` slows an enemy's movement and wind up. `shatter` ends it with a stun when a heavy hit lands. Neither affects the training captain, Vesper or the parade.

**The gold line.** `BRIAR_LINE` works both ways. Nothing hostile sees or steps past it. `behindLine` stops damage, chill and cracks from the safe side, so there is no sniping.

**Straw.** `strawFriends` counts awake neighbors within ten meters. One alone walks slowly straight ahead. Two or more spread around the traveler. A hedgeback runs in the line it chose, and a wall or a stone stops it for 110 ticks.

## The drowned choir and the low crypt

[choir.c](../../../src/game/choir.c) owns the hall, its three panels, the practice bout and the choice. [crypt.c](../../../src/game/crypt.c) owns the optional rooms below. Areas 34 and 35 load one static room each, on entry.

| Tag | Holds |
|---|---|
| `0x120001` | Sixteen facts about [the choir](../../guide/watch.md#the-keeper-under-the-water). Exactly one of the two endings can be set. |
| `0x130001` | Fourteen facts about [the crypt](../../guide/watch.md#the-low-crypt). None may exist before the traveler has met the Warden. |
| `0xa0406`, `0xa0407` | First sightings of the wick snail and the pane fish. |
| `0x6001b` | A pane of choir glass for the cottage, furniture 22. |

The story never reads `0x130001`. A test compares every valid crypt history with none and requires the same next step and the same finished stories.

**One floor plan.** Walls, columns and lamps for the crypt live in [cryptplan.c](../../../src/game/cryptplan.c). Walking, enemy guidance, the map page and the picture all read that table. It is a separate file because the map tools link the world without the fights.

**The safe line.** Nothing hostile sees, shoots or steps past `CRYPT_LINE`. Defeat puts the traveler back at the lamp with every coin and item. `wakeCrypt` stands the suits up on entry, on a restart and after a defeat. Undertow stays down once `BEAT_UNDERTOW` is saved.

**Shields.** `shieldUp` is worked out from the current state of the sentinel, never stored. It covers the front while the suit is on guard and falls for the swing and the rest after it. A blocked hit does a sixth of its damage. A perfect guard or the maul stuns the suit, which also drops the shield.

`ENCOUNTERS` was 31 here. Since 0.79 it is 43 and `Foes` holds 64 bits.

Board jobs follow the traveler into areas 34 and 35. `goal` asks `workTask` there just as it does outdoors.

Print plates sat in a sheet of six by five. Since 0.79 it is eight by four, 1,344 by 768 pixels.

## Eight more rooms

[parlor.c](../../../src/game/parlor.c) holds areas 92 to 99 and [render/parlor.c](../../../src/render/parlor.c) draws them. They're calls 16 to 23, in the same row as the sixteen in `callers.c` and `visits.c`, so going in, coming out, the marks on the map and the way home are all shared. `callArea` turns a call into an area and `callOf` turns it back. Don't add to `NET_LOFT` by hand: the rooms aren't all next to each other any more.

Most of these doors existed already and said something. `g->knocked` remembers that you've heard it, so the second press goes in. What a room is up to lives in `g->call` and is forgotten when you leave. Only what you've finished is saved, in `p->parlors`, with your book in five bits at the top.

<!-- retained text ends -->

[Current page](../../ARCHITECTURE.md) · [Contents](README.md) · [Previous](capital.md) · [Next](companions.md)
