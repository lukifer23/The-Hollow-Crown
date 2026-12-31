# The finished game

[Start here](START_HERE.md) · [Booklet](manual/hollow-crown.pdf) · [Known issues](KNOWN_ISSUES.md) · [Release evidence](VALIDATION.md)

What has to be true before we call this 2.0, and what shows that it is. A row stays **open** until the final build itself has passed. Nothing here is a person’s opinion of the game. Nobody has given us one yet.

## What has to be true

| Promise | What checks it | On the final build |
|---|---|---|
| Every story can be finished, even if it’s the last thing you do | [Every story, left until last](../tests/lastfirst.py) | Open |
| Fourteen kinds of people can live here without getting lost | [Lives](../tests/lives.c) | Open |
| After two fights in the first story, the main story never needs anybody beaten | [Who has to fight](../tests/peace.py) | Open |
| Another Dawn leaves the first traveler alone | [Again](../tests/again.c), [old games](../tests/migration.py) | Open |
| Old travelers open, and damaged ones are refused | [Migration](../tests/migration.py), [save failures](../tests/failures.c) | Open |
| You can update, go back, and update again | [Handing a traveler over](../tests/handover.py), here and on both Tekkos | Open |
| A fresh copy builds | [First build](../tests/firstbuild.py) | Open |
| The package is what we tested | [Packaged journeys](../tests/packaged.py) and its checksums | Open |
| It keeps going for hours on a handheld | The whole journey, played by a script on a Tekko | Open |
| It starts, saves, stops and starts again on a handheld | The installed copy and a made-up traveler in a separate folder | Open |

## What we know isn’t perfect

* **By the caravan** in Hearthvale about one frame in four arrives late. It looks a little uneven.
* **Save now** and leaving for the title wait for the card. About one save in 2,700 takes longer than a tenth of a second. Ordinary saves happen behind you.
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
