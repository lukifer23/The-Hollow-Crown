# The finished game

[Start here](START_HERE.md) · [Booklet](manual/hollow-crown.pdf) · [Known issues](KNOWN_ISSUES.md) · [Release evidence](VALIDATION.md)

What had to be true before we called this [2.0](archive/releases/2.0.md), and what shows that it is. Every row passed on the final build itself. That’s the game in [1.125](archive/releases/1.125.md), and 2.0 is the same file. Nothing here is a person’s opinion of the game. Nobody has given us one yet.

## What has to be true

| Promise | What checks it | On the final build |
|---|---|---|
| Every story can be finished, even if it’s the last thing you do | [Every story, left until last](../tests/lastfirst.py) | Passed. 9,653 steps with 93 finished stories underneath |
| Fourteen kinds of people can live here without getting lost | [Lives](../tests/lives.c) | Passed. 121 lives, 39 hours, 195 times put down. Three jumps between rocks in the Starless Isles got lost, where the needle can only point |
| After two fights in the first story, the main story never needs anybody beaten | [Who has to fight](../tests/peace.py) | Passed. The stone hound and the brass keeper |
| Another Dawn leaves the first traveler alone | [Again](../tests/again.c), [old games](../tests/migration.py) | Passed |
| Old travelers open, and damaged ones are refused | [Migration](../tests/migration.py), [save failures](../tests/failures.c) | Passed. 107 old games |
| You can update, go back, and update again | [Handing a traveler over](../tests/handover.py), here and on both Tekkos | Passed. [98 times here and nine on the second’s card](archive/releases/1.125.md#handhelds). [1.124 did it on both cards](archive/releases/1.124.md#going-back) |
| A fresh copy builds | [First build](../tests/firstbuild.py) | Passed |
| The package is what we tested | [Packaged journeys](../tests/packaged.py) and its checksums | Passed |
| It keeps going for hours on a handheld | The whole journey, played by a script on a Tekko | Passed. [Two hours without a stop](archive/releases/2.0.md#tried-on-the-handhelds) on the original |
| It starts, saves, stops and starts again on a handheld | The installed copy and a made-up traveler in a separate folder | Passed. [Three starts](archive/releases/2.0.md#tried-on-the-handhelds) on the second |

## What we know isn’t perfect

* **By the caravan** in Hearthvale about one frame in four arrives late. It looks a little uneven.
* **Save now** and leaving for the title wait for the card. In three two-hour runs, 8 saves of 9,509 took longer than a tenth of a second. Ordinary saves happen behind you.
* **A real power cut** during a save hasn’t been tried. We’ve stopped the program in the middle of one many times, and the other copy was always good.
* **The third Tekko** isn’t connected, and still has 1.101.
* **Other handhelds** haven’t been tried.
* **What it’s like** to look at, listen to and play is for people to say. [Twelve questions](PLAYTESTING.md#twelve-things-we-cant-find-out-by-ourselves).

## If something goes wrong

1. Leave the traveler alone. Don’t delete anything, and don’t pull the power while it says it’s saving.
2. Each traveler is kept twice. If one copy is damaged the game opens the other by itself.
3. Each Tekko keeps the version before, beside the saves that went with it. Put both back together. Copy the newer saves somewhere safe first. [How to go back](TEKKO.md#launcher-and-updates)

## Afterwards

Nothing new gets added after 2.0. Mistakes still get fixed, and travelers keep working. Any fix has to pass the same checks, and read every save that 2.0 can.
