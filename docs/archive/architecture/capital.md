[Current page](../../ARCHITECTURE.md) · [Contents](README.md) · [Previous](shelf.md) · [Next](hearth.md)

> Historical record through 1.33. Consult the [current guidance](../../ARCHITECTURE.md) before acting on it.

<!-- retained text begins -->
## The lamp road

[The tracks](../../../src/game/roadside.c), five animals, two fishing spots and Pollard's pot share one file. Every record is optional and sits after the older ones.

| Tag | Holds |
|---|---|
| `0x110001` | Ten facts about [the prints](../../guide/watch.md#nobody-trod-on-anybody). Each needs the one before it. |
| `0xa0401..5` | One 16-bit first sighting for plates 29–33, laid out like the small wings. Bit 15 is refused. |
| `0x110011`, `0x110012` | Count and best length of hushfins and stair eels. |
| `0x110013` | Fish and soup, carried and stored. |
| `0x6001a` | The otter print, furniture 21. |

Dumpling's page has no record. It is derived from the lamps and the wardens' owl, so a finished 0.76 traveler opens it at once. Unknown bits or tags protect the bank, and an animal nobody could have met yet fails validation.

An animal is a place worked out from the clock and the traveler, never a stored actor. `roadPerch` in the game and the model in [roadlife.c](../../../src/render/roadlife.c) read the same positions, so what the glass shows is what the book records. Hushfins hide while the bell sounds and cannot be studied until they return.

A print is one list of outlines in [printshape.h](../../../src/render/printshape.h). The page, the answer cards and the ground all draw from it, so the drawing always matches the track. Questions and hints live in memory. Only a finished page is saved.

[The second board](../../../src/game/jobs.c) shares the five slots, their records and the needle with the first. Where the traveler stands decides which five are offered. An offer is only made if its road is open, and either board pays. Each stop carries its own area.

## Room for the rest of the road

Before Emberfall we counted every fixed limit against the chapters still to come. Four needed work. The save format, the bank, the renderer and the frame budget did not.

* **Opponents.** `Foes` remembers who one attack has already met, in 64 bits. `foe()` now wraps the encounter number at `FOE_BITS`, so the table can grow. It holds 72. Two opponents in the same room may never share a bit, and `check41` compares every pair.
* **Traits.** `Species.traits` says what a kind of opponent is: `TALL`, `ROOTED`, `LEADER`, `CHARGER`, `RAMMER` or `MASSIVE`. These replace a dozen scattered lists of names in the combat code. A new opponent needs one row in the table.
* **Dangers.** One table in [crypt.c](../../../src/game/crypt.c) holds each signed area with its gold line and its refuge. The line and the refuge after a fall both read it.
* **Prints.** Story so far has a sheet of eight by five, 1,344 by 960 pixels, and `witnessed()` is 64 bits wide. It held 38 of 40. Since 0.83 the sheet is eight by six, 1,344 by 1,152 pixels, and holds 41 of 48. In 0.84 it holds 44. Since 0.85 the number of rows follows the number of pictures, eight to a row and never past 64. It held 47 in 0.85 and holds 52 in 0.86.

Every command trace that existed in 0.81 was compared on both builds. All but `odyssey`, which gains a chapter, are byte-identical.

Still to come before it is needed: a look at `LOCATIONS`, which was 23 of 32.

## Emberfall

[ember.c](../../../src/game/ember.c) owns the chapter, the seam and the old workings. [heat.c](../../../src/game/heat.c) and [carts.c](../../../src/game/carts.c) are the two boards, each with a solver that also gives the hint. [emberplan.c](../../../src/game/emberplan.c) holds the walls of all three rooms for walking, guidance, maps and pictures. Areas are 41 to 43, one static room each, loaded on entry.

Tag `0x1b0001` holds twenty-six bits. The low twelve are the story in order, then the sign, the workings, three kinds seen and beaten, two finds, the stone, two readings and today's sky glass. `validEmber` refuses any fact without the one before it. The bridge is part of the record, so a save on the far side of a gap with no bridge is refused too.

The story never reads a bit from the workings. The puzzles, the breath and the half-pulled tooth are transient and start again after a reload. The workings use the shared danger table. The Colossus keeps its two extra clinkers only while it is standing.

Trees within a few meters of the door are removed after planting, as they were for the inn. Every other tree is where it has always been.

## Hushwater

[deep.c](../../../src/game/deep.c) owns the chapter, the song, Glow in a peaceful room and the unlit rooms. [pans.c](../../../src/game/pans.c) and [lake.c](../../../src/game/lake.c) are the two boards, each with a solver that also gives the hint. [deepplan.c](../../../src/game/deepplan.c) holds the walls and lamps of all three rooms for walking, guidance, maps and pictures. Areas are 44 to 46, one static room each, loaded on entry.

Tag `0x1c0001` holds twenty-six bits. The low twelve are the story and seven doorsteps. Then come the sign, the rooms, three kinds seen and beaten, two chests, the spare light, a scratched wall, a find in the mine and the new gap. `validDeep` refuses any fact without the one before it, and any of them before the splinter is out. The boards, the lake and the song are transient and start again after a reload.

Glow is `Fight.glow`, a count of ticks. It goes where the traveler goes and is never saved. A dimling, a snuffer or the Big Dim takes full harm only inside that light or beside a waking crystal. The two pretend Dims are ordinary encounters that nothing can hit. All of it uses the shared danger table.

`ENCOUNTERS` was 83 here.

## The Glass Coast

[coast.c](../../../src/game/coast.c) owns the chapter, the tide, the raft, the gull, the blowholes, the mirrors and the looking rooms. [coastplan.c](../../../src/game/coastplan.c) holds walls, water, blowholes and the path of the beam for walking, guidance, maps and pictures. Areas are 47 to 50. The beach is the first static room under an open sky.

Tag `0x1d0001` holds twenty-eight bits. They are the story, five pieces, the tide, a note on the post, the far city, the raft captain, then the sign, the rooms, three kinds seen and beaten, two chests and the hand mirror. `validCoast` refuses any fact without the one before it. It also refuses a traveler standing in the sea, or in the caves with the tide in. The mirrors, the gull's patience and the turning of the tide are transient.

**The sea.** `seaAt` answers for one tide, and `seaStops` for the saved one. The water front is drawn a little below the sand and slides between its two places for a second after the shell. Walking uses the new place at once. Both shells stand on ground that is dry in either.

**Running foes.** Anything with the `CHARGER` trait needs its area's foes named where `encounters.c` steps a run. The Bottlers were missed at first and froze in mid slide. `check43` now starts a run for every charger in every signed place and requires it to finish.

`ENCOUNTERS` was 90 here.

## King's Rest

[city.c](../../../src/game/city.c) owns the chapter, the voice, the rings, the raft and the armory. [cityplan.c](../../../src/game/cityplan.c) holds the walls and the rings for walking, guidance, maps and pictures. Areas are 51 to 54.

Tag `0x1e0001` holds twenty-eight bits. They are thirteen steps of the story, the clock, the letter holes, the far shore, then the sign, the armory, three kinds seen and beaten, two chests, the strap and the cat. `validCity` refuses any fact without the one before it. The rings, the count of standing still and the last weapon used are transient.

**The rings.** `turnRing` moves a ring one eighth and nudges the next one in. A ring is never moved by a smaller one, so working from the outside in always ends.

**The Empty Armor.** `strike` records what it was last hit with, and `emptyMood` answers with the same. `cityTick` counts `STAND_TICKS` of stillness within nine meters and in plain sight, three times over, and then it sits down. Winning that way and winning with a weapon end in the same function and pay the same.

**Pay.** The honeycomb job first paid more than two honeycombs cost at the market. The jobs check found it.

`ENCOUNTERS` was 98 here.

## The last meeting

[table.c](../../../src/game/table.c) owns the chapter, the seats, the choice, the ending and the bad winter. [tableplan.c](../../../src/game/tableplan.c) holds the walls and the seating. Areas are 55 to 57.

Tag `0x1f0001` holds thirty-one bits. They are the invitation, the round room, five guests, the table, the small chair, three answers, the two ideas, one of the two endings, the bell, then the red sign, three kinds seen and beaten, the sledge and the icicle. `validTable` refuses any fact without the one before it, and refuses both endings together. Bit 31 is reserved. The order of the chairs, the stoves and the half-made choice are transient.

**The seats.** `swapChair` puts the chair that belongs at a place into it. All 120 arrangements end.

**The lid.** It used to be baked into the city mesh. Since 0.86 `roundLid` draws it live, so it can slide off and stay off.

**People who travel.** `visitor` draws a resident with their own model away from home, with no occupation. `companyAt` makes guests, Rime and the table on the green solid only while they are there. It is asked through `occupied`, so guidance and movement agree.

**Morning.** The first dawn moves the clock forward to eight o'clock through `passTime`, so crops, the inn and the board see an ordinary night.

`ENCOUNTERS` is 106.

<!-- retained text ends -->

[Current page](../../ARCHITECTURE.md) · [Contents](README.md) · [Previous](shelf.md) · [Next](hearth.md)
