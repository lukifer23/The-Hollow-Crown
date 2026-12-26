# The Hollow Crown · 1.33 · The Grumbling Peak

<!-- tekkos -->**1.33 is verified in isolated folders.** Here are the last confirmed installations.

| Tekko | Installed | Last checks |
|---|---|---|
| Original | [1.32](VALIDATION.md#physical-132) | Started after installation. [1.33 peak](VALIDATION.md#physical-133) in isolation. |
| Second | [1.28](VALIDATION.md#physical-128) | Ran [1.31 sixkinds](VALIDATION.md#physical-131) separately. Absent for the upgrades. |
| Third | [1.32](VALIDATION.md#physical-132) | Started after installation. [1.33 peak](VALIDATION.md#physical-133) in isolation. |

Next is [Room to Grow](ROADMAP.md). Check the device, supervisor and backups before any upgrade.<!-- /tekkos -->

Use README for commands, ARCHITECTURE for save ownership, VALIDATION for measured results and TEKKO for supervised standalone runs. Development is Linux first. No runtime dependence on the sibling games. No SDKs, device files or private logs in commits.

**What each one kept, up to 1.28.** [Since then](TEKKO.md#kept-since-128). The original Tekko had [1.28](VALIDATION.md#physical-128), with 1.27 under `.pre-128`, 1.26 under `.pre-127`, 1.25 under `.pre-126`, 1.24 under `.pre-125`, 1.23 under `.pre-124`, 1.22 under `.pre-123`, 1.11 under `.pre-122`, 1.10 under `.pre-111`, 1.07 under `.pre-110`, 1.06 under `.pre-107`, 1.05 under `.pre-106`, 1.04 under `.pre-105`, 1.03 under `.pre-104`, 0.994 under `.pre-103`, 0.993 under `.pre-0994`, 0.992 under `.pre-0993`, 0.991 under `.pre-0992`, 0.99 under `.pre-0991`, 0.97 under `.pre-099` and 0.94 under `.pre-097`. The [third](VALIDATION.md#physical-110) has 1.10, with 1.09 under `.pre-110`, 1.08 under `.pre-109`, 1.05 under `.pre-108`, 0.94 under `.pre-105`, 0.93 under `.pre-094` and 0.76 under `.pre-093`. The [second](VALIDATION.md#physical-128) had 1.28, with 1.27 under `.pre-128`, 1.26 under `.pre-127`, 1.25 under `.pre-126`, 1.24 under `.pre-125`, 1.23 under `.pre-124`, 1.22 under `.pre-123`, 1.21 under `.pre-122`, 1.20 under `.pre-121`, 1.19 under `.pre-120`, 1.18 under `.pre-119`, 1.17 under `.pre-118`, 1.16 under `.pre-117`, 1.15 under `.pre-116`, 1.14 under `.pre-115`, 1.13 under `.pre-114`, 1.12 under `.pre-113`, 1.11 under `.pre-112`, 1.10 under `.pre-111`, 1.09 under `.pre-110`, 1.08 under `.pre-109`, 1.07 under `.pre-108`, 1.03 under `.pre-107`, 1.01 under `.pre-103`, 0.97 under `.pre-101` and 0.76 under `.pre-097`. Each keeps its older game and saves under `.pre-076`. All three use /home/player/hollow-crown-preview and a reversible [menu tile](TEKKO.md#home-menu). Down three times from Barrelwing, then A. Doom is under X → Left → Native. 0.49 verified the letter and wing color, Gannet, both records and the east-first ferry. 0.50 verified both jumps on the courier route and a trip through the flock on the installed game. 0.51 verified an unarmed watchtower visit, the farm and Long Road. The 0.31 measurements cover the story, Fox, Long Road, Kestrel, Crossing and Ridge. The original unit's previous 0.67 game and verified data snapshot carry the suffix `.pre-069`. Preserve the older `.pre-093`, `.pre-092`, `.pre-091`, `.pre-090`, `.pre-089`, `.pre-088`, `.pre-087`, `.pre-086`, `.pre-085`, `.pre-084`, `.pre-083`, `.pre-082`, `.pre-081`, `.pre-080`, `.pre-079`, `.pre-078`, `.pre-077`, `.pre-076`, `.pre-075`, `.pre-074`, `.pre-073`, `.pre-072`, `.pre-071`, `.pre-071a`, `.pre-067`, `.pre-066`, `.pre-061`, `.pre-060`, `.pre-059`, `.pre-057`, `.pre-0531`, `.pre-052`, `.pre-051`, `.pre-050`, `.pre-049`, `.pre-047`, `.pre-046`, `.pre-045`, `.pre-0431`, `.pre-042`, `.pre-041`, `.pre-040`, `.pre-039`, `.pre-038`, `.pre-037`, `.pre-036`, `.pre-035`, `.pre-034` and `.pre-031` recovery pairs too. The second ran a 200-frame startup and walk with an isolated profile. On the third, story and score (0.63), signs and lamps (0.68) ran with temporary profiles. All three menu hashes matched on their last checks. Keep the previous preview, menu backups and original saves. Recheck device identity and supervisor state before any further work. Never interrupt a game or automate input into a real profile. The test runner uses a temporary directory and the package includes its command traces.

## Current build

1.33 is The Grumbling Peak. See [validation](VALIDATION.md#133--the-grumbling-peak).

* **[How it works](ARCHITECTURE.md#the-grumbling-peak).**
* **`PEAK=bits` with `WINGS="..."` and `build/sights`** photographs the peak at any moment. See `tests/sights.c`.
* **Run `build/crown --hidden --proof-book` whenever a page is added to the bestiary.** It says which names don't fit.
* **Windmere is nearly full:** 40,461 submitted triangles at the 95th percentile on readyornot, against a budget of 40,500. Measure before adding detail.
* **Save format 29.** 1.33 took tag `0x20005a`. The next free save tag is `0x20005b`, the next free job is 61, contact is `0x1002d` and furniture is `0x60027`.
* The local archive is `build/archive/Long-Road-1.33.tar.gz`.

## Previous build · 1.32

1.32 is Wings and Weather. See [validation](VALIDATION.md#132--wings-and-weather).

* **[How it works](ARCHITECTURE.md#wings-and-weather).**
* **`WINGS="..."` with `build/sights`** photographs the flying, the hill and the cupboard at any moment. See `tests/sights.c`.
* **Windmere is nearly full.** The higher of the two 95th percentiles in `tests/weight.py` is 40,461 submitted triangles out of 40,500. Recover headroom before adding scenery.
* **Save format 29.** 1.32 took tag `0x200059`. The next free save tag is `0x20005a`, the next free job is 61, contact is `0x1002d` and furniture is `0x60027`.
* The local archive is `build/archive/Long-Road-1.32.tar.gz`.

## Previous build · 1.31

1.31 is Six Kinds of Dragon. See [validation](VALIDATION.md#131--six-kinds-of-dragon).

* **[How it works](ARCHITECTURE.md#six-kinds-of-dragon).**
* **`SIX="..."` with `build/sights`** photographs any dragon at any moment. See `tests/sights.c`.
* **Windmere is nearly full:** 40,453 triangles out of 40,500. Take something away before adding anything.
* **Save format 29.** 1.31 took tag `0x200058`. The next free save tag is `0x200059`, the next free job is 61, contact is `0x1002d` and furniture is `0x60027`.
* The local archive is `build/archive/Long-Road-1.31.tar.gz`.

## Previous build · 1.30

1.30 has no new story. It's repairs, and there are more of them than you'd think. See [validation](VALIDATION.md#130--safe-and-sound-again).

* **[How it works](ARCHITECTURE.md#talking-notices-and-starting-up).**
* **`CHAT="0 127"` with `build/sights`** photographs everybody in the bestiary saying hello. `python3 tests/faces.py` walks up to all of them from every side.
* **`ARM=11 WALK="..."` with `build/sights`** photographs the traveler walking or running with a weapon, and `BLOW=1` adds a swing. 11 is a sword, 22 a bow, 33 a staff and 44 the maul.
* **Anybody new who isn't drawn by `figure()`** needs a `noteFace` where they're drawn, or a camera of their own. The check says so if they haven't.
* **Save format 29.** 1.30 took tags `0x200053` to `0x200057` for more tunes, and nothing uses them yet. The next free save tag is `0x200058`, the next free job is 61, contact is `0x1002d` and furniture is `0x60027`.
* The local archive is `build/archive/Long-Road-1.30.tar.gz`.

## Previous build · 1.29

1.29 is Warm Rock, where the old post roads go. See [validation](VALIDATION.md#129--warm-rock).

* **[How it works](ARCHITECTURE.md#warm-rock).**
* **`WARM="..."` with `build/sights`** photographs the valley, and `map` with an area number opens any place's map. See `atWarmRock` in `tests/sights.c`.
* **The bestiary has 127 pages.** Page 129 starts a new word in the save, so the save probes in `tests/migration.py` have to move to `0x200049` then.
* **Save format 29.** 1.29 took tag `0x200052`. The next free save tag is `0x200053`, the next free job is 61, contact is `0x1002d` and furniture is `0x60027`.
* The local archive is `build/archive/Long-Road-1.29.tar.gz`.

## Previous build · 1.28

1.28 is the Old Post Roads, the first campaign of the Dragon Roads. See [validation](VALIDATION.md#128--the-old-post-roads).

* **[How it works](ARCHITECTURE.md#the-old-post-roads).**
* **`POST="..."` with `build/sights`** photographs the office and the road. See `onTheRoad` in `tests/sights.c`.
* **New tunes and new people go on the end of their lists.** Saves keep them by number. A static assertion in `skies.c` holds the tunes in place.
* **Save format 29.** 1.28 took tags `0x200049` to `0x200051`. The next free save tag is `0x200052`, the next free job is 61, contact is `0x1002d` and furniture is `0x60027`.
* The local archive is `build/archive/Long-Road-1.28.tar.gz`.

## Previous build · 1.27

1.27 is Hop Hill, and a Cinder who can grow up. It adds one word to a save. See [validation](VALIDATION.md#127--flying-lessons).

* **[How it works](ARCHITECTURE.md#hop-hill).**
* **`HILL="..."` with `build/sights`** photographs the hill. See `onTheHill` in `tests/sights.c`.
* **There's no room for another story card, and little for people.** `witnessed()` holds 64, and all 64 are used. The bestiary has 123 pages of 128. Widen both before adding a campaign.
* **Save format 29.** 1.27 took tag `0x200048`. The next free save tag is `0x200049`, the next free job is 61, contact is `0x1002d` and furniture is `0x60027`.
* The local archive is `build/archive/Long-Road-1.27.tar.gz`.

## Previous build · 1.26

1.26 is what everybody thought of the Isles, and starts the Dragon Roads. It adds three words to a save. See [validation](VALIDATION.md#126--everybody-heard).

* **[How it works](ARCHITECTURE.md#everybodys-opinion).**
* **The list of 75 people in `news.c` is closed.** `heard.c` follows the same order, and the bits after them are taken in both.
* **`what` can be `supper`** in `SEA="..."` with `build/sights`, for when all nine have been found.
* **Save format 29.** 1.26 took tags `0x200045` to `0x200047`. The next free save tag is `0x200048`, the next free job is 61, contact is `0x1002d` and furniture is `0x60027`.
* The local archive is `build/archive/Long-Road-1.26.tar.gz`.

## Previous build · 1.25

1.25 finishes the Starless Isles. It adds three things to a save. See [validation](VALIDATION.md#125--here-i-come).

* **[How it works](ARCHITECTURE.md#hiding-and-nine-stars).**
* **`SEA="..."` with `build/sights`** photographs this too. Bits from `1000000` up are `skyful`, in any place, with everything before it done.
* **The Story So Far is full** at 64 pictures. `witnessed` needs more than 64 bits before there's another. There's room for six more people in the Book of Everybody.
* **Hearthvale is nearly full.** Take something away before adding anything to the village.
* **Save format 29.** 1.25 took tags `0x200042` to `0x200044`. The next free save tag is `0x200045`, the next free job is 61, contact is `0x1002d` and furniture is `0x60027`.
* **Test runs need room.** `/tmp` is memory with a limit for each person. If pictures come out cut short, look at how full it is before looking at the game.
* The local archive is `build/archive/Long-Road-1.25.tar.gz`.

## Previous build · 1.24

1.24 is Um, the island nobody remembers. It adds one thing to a save. See [validation](VALIDATION.md#124--on-the-tip-of-my-tongue).

* **[How it works](ARCHITECTURE.md#taking-the-color-out).**
* **`SEA="..."` with `build/sights`** photographs this one too. From area 114 on, the bits are `um`.
* **There's room for two more pictures** in The Story So Far before `witnessed` needs more than 64 bits, and six more people in the Book of Everybody.
* **Hearthvale is nearly full.** Take something away before adding anything to the village.
* **Save format 29.** 1.24 took tag `0x200041`. The next free save tag is `0x200042`, the next free job is 61, contact is `0x1002d` and furniture is `0x60027`.
* The local archive is `build/archive/Long-Road-1.24.tar.gz`.

## Previous build · 1.23

1.23 is the Other Way Up, the island whose arrow is upside down. It adds one thing to a save. See [validation](VALIDATION.md#123--the-other-way-up).

* **[How it works](ARCHITECTURE.md#upside-down).**
* **`SEA="..."` with `build/sights`** photographs this one too. From area 112 on, the bits are `topsy`.
* **There's room for four more pictures** in The Story So Far before `witnessed` needs more than 64 bits, and nine more people in the Book of Everybody.
* **Hearthvale is nearly full.** Take something away before adding anything to the village.
* **Save format 29.** 1.23 took tag `0x200040`. The next free save tag is `0x200041`, the next free job is 61, contact is `0x1002d` and furniture is `0x60027`.
* The local archive is `build/archive/Long-Road-1.23.tar.gz`.

## Previous build · 1.22

1.22 is the Longest Playtime, the island with a bell on its arrow. It adds one thing to a save. See [validation](VALIDATION.md#122--the-longest-playtime).

* **[How it works](ARCHITECTURE.md#the-playground).**
* **`SEA="..."` with `build/sights`** photographs this one too. From area 110 on, the bits are `playtime`.
* **A longer campaign needs a new ending in the check.** `"odyssey"` in `replay.c` says where the traveler finishes, and with how many coins. The picture tests stop without it.
* **Hearthvale is nearly full.** Take something away before adding anything to the village.
* **Save format 29.** 1.22 took tag `0x20003f`. The next free save tag is `0x200040`, the next free job is 61, contact is `0x1002d` and furniture is `0x60027`.
* The local archive is `build/archive/Long-Road-1.22.tar.gz`.

## Previous build · 1.21

1.21 is the Sea That Fell Up, the first of the islands on Halfway Rock's signpost. It adds one thing to a save. See [validation](VALIDATION.md#121--the-sea-that-fell-up).

* **[How it works](ARCHITECTURE.md#the-sea).** Read the part about spoons before adding the next island.
* **`SEA="..."` with `build/sights`** photographs it, and takes the same line as `POT`.
* **The next islands:** add a stop to `potPlaces`, `potToward` and `takeSpoon`, a list of its steps to `spotChecks`, and a walk to the odyssey.
* **Hearthvale is nearly full.** Take something away before adding anything to the village.
* **Save format 29.** 1.21 took tag `0x20003e`. The next free save tag is `0x20003f`, the next free job is 61, contact is `0x1002d` and furniture is `0x60027`.
* The local archive is `build/archive/Long-Road-1.21.tar.gz`.

## Previous build · 1.20

1.20 is the Flying Teapot, and it starts the sky island chapters. It adds three things to a save. See [validation](VALIDATION.md#120--the-flying-teapot).

* **[How it works](ARCHITECTURE.md#the-teapot).** A flight has already landed before it starts.
* **`POT="name bits area x z yaw what n ex ey ez yaw pitch"` with `build/sights`** photographs any step of it: `map`, `book`, `recap`, `pretty`, `talk` or `walk`. `bits` is in hexadecimal.
* **The next four chapters hang off the signpost.** The big spoon only goes to one place so far. It'll need a choice.
* **There's room for bells and tunes again:** 64 bells and 96 tunes.
* **Hearthvale is nearly full.** Take something away before adding anything to the village.
* **Save format 29.** 1.20 took tags `0x20003b` to `0x20003d`. The next free save tag is `0x20003e`, the next free job is 61, contact is `0x1002d` and furniture is `0x60027`.
* The local archive is `build/archive/Long-Road-1.20.tar.gz`.

## Previous build · 1.19

1.19 is the Midwinter Fair. It adds two things to a save. See [validation](VALIDATION.md#119--made-by-hand).

* **[How it works](ARCHITECTURE.md#the-fair-and-the-bench).** `fairplan.c` has the layout, so `build/footpaths` can use it too.
* **`FAIR="name made area x z yaw what n clock ex ey ez yaw pitch"` with `build/sights`** photographs the fair in any state: `page`, `talk`, `stall`, `bench`, `shop`, `pretty` or `walk`. `made` is in hexadecimal.
* **A recorded journey has to earn what it spends.** `changeStock` in a walk isn't recorded, and the replay won't have it.
* **Two bits of `p->bells` and two of 64 tunes are left.** Both have to grow before the Starless Isles.
* **Hearthvale is nearly full.** Take something away before adding anything to the village.
* **Save format 29.** 1.19 took tags `0x200039` and `0x20003a`. The next free save tag is `0x20003b`, the next free job is 61, contact is `0x1002d` and furniture is `0x60027`.
* The local archive is `build/archive/Long-Road-1.19.tar.gz`.

## Previous build · 1.18

1.18 is Osier. It adds one thing to a save. See [validation](VALIDATION.md#118--osier-comes-home).

* **[How it works](ARCHITECTURE.md#osier-and-the-rowing-boat).** `lakeplan.c` has the layout, so `build/footpaths` can use it too.
* **Anything that asks `callOf(area) >= FIRST_PARLOR`** has to stop at `EVERY_CALL`. Osier's rooms come after it.
* **`LAKE="name bits area x z yaw what n clock ex ey ez yaw pitch"` with `build/sights`** photographs Osier in any state: `row`, `page`, `stick`, `weave`, `talk` or `walk`.
* **Two bits of `p->bells` are left.** It has to grow before the Starless Isles get map stops of their own.
* **Three of 64 tunes are left.**
* **Hearthvale is nearly full:** 36 triangles under its limit at the last count. Take something away before adding anything to the village.
* **Save format 29.** 1.18 took tag `0x200038`. The next free save tag is `0x200039`, the next free job is 61, contact is `0x1002d` and furniture is `0x60024`.
* The local archive is `build/archive/Long-Road-1.18.tar.gz`.

## Previous build · 1.17

1.17 is walks for two, tricks and a circus. It adds one thing to a save. See [validation](VALIDATION.md#117--better-together).

* **The rules are in `src/game/together.c`** and the pictures are in `src/render/together.c`. [How it works](ARCHITECTURE.md#walking-with-somebody).
* **`visitor()` can only draw people it has a face for.** Dilly isn't one. The assertion in `expression.c` says so, loudly.
* **`TWO=0`, `1` or `2` with `build/sights`** photographs all six places with Juniper, Hollis or Perrin.
* **Save format 29.** 1.17 took tag `0x200037`. The next free save tag is `0x200038`, the next free job is 61, contact is `0x1002d` and furniture is `0x60024`.
* The local archive is `build/archive/Long-Road-1.17.tar.gz`.

## Previous build · 1.16

1.16 is eight more rooms. It adds one thing to a save. See [validation](VALIDATION.md#116--more-open-doors).

* **The rules are in `src/game/parlor.c`** and the rooms are in `src/render/parlor.c`. [How they fit in](ARCHITECTURE.md#eight-more-rooms).
* **`parlorCamera` in `src/render/staging.c`** is where each game gets its view.
* **`liveSite` can be called with no game at all,** by the checks that look at the map. Look before you read `g->p` in it.
* **Every new journey goes in `tests/routes.txt`,** or it never reaches the handheld.
* **`tools/faces.py` takes its names in capitals** and stops if it doesn't know one.
* **The Book of Everybody has 96 pages,** which fills three words exactly. The next person needs the fourth.
* **Save format 29.** 1.16 took tag `0x200036`. The next free save tag is `0x200037`, the next free job is 61, contact is `0x1002d` and furniture is `0x60024`.
* The local archive is `build/archive/Long-Road-1.16.tar.gz`.

## Previous build · 1.15

1.15 is the bandstand. It adds one thing to a save. See [validation](VALIDATION.md#115--a-song-for-everyone).

* **The rules are in `src/game/band.c`** and everything you see is in `src/render/band.c`. `bandTunes` holds the notes. No tune may be hidden inside another, and a check makes sure.
* **`onStage`** says who has left their own place for the bandstand. `liveSite` moves them there, and nobody can be talked to in the middle of a song.
* **`BAND_NOTE`** in the mixer plays whatever the page has just asked for. The scale is D pentatonic, so any two notes go together. Keep it that way.
* **`nearest` looks at the arrow first.** Whoever it's sending you to wins if you're within 1.3 m and facing them.
* **In `fixtures` in `src/game/world.c`,** a second size of 0 means round and anything else means a box.
* **Four bits of music are left** in `heardTunes`: 60 of 64 tunes. It has to grow before the Starless Isles.
* **Save format 29.** 1.15 took tag `0x200035`. The next free save tag is `0x200036`, the next free job is 61, contact is `0x1002d` and furniture is `0x60024`.
* The local archive is `build/archive/Long-Road-1.15.tar.gz`.

## Previous build · 1.14

1.14 is the year wheel. It adds one thing to a save. See [validation](VALIDATION.md#114--four-seasons).

* **The rules are in `src/game/seasons.c`** and the wheel and its eight sights in `src/render/seasons.c`. `blooming(area)` says where the seasons happen.
* **Leaves turn in the vertex shader.** `turns` in `src/render/gpu.c` has a row for each season. Whatever is greener than it's anything else counts as a leaf.
* **Snow lies on whatever `snowCaps` has marked.** Regions other than Hearthvale are marked in `buildPart`.
* **`plump` and `inSeason`** are the only two things a season does to the game. Neither may ever keep anything away.
* **Save format 29.** 1.14 took tag `0x200034`. The next free save tag is `0x200035`, the next free job is 61, contact is `0x1002d` and furniture is `0x60024`.
* The local archive is `build/archive/Long-Road-1.14.tar.gz`.

## Previous build · 1.13

1.13 is Mabel's bottom drawer. It adds one thing to a save. See [validation](VALIDATION.md#113--loose-threads).

* **All of it is in `src/game/threads.c`:** eight rows, with who has it, who it's for and what they say. A ninth would need more bits in `threads`, and `THREADS` is used for the wool as well.
* **`tellThread` speaks before `tellNews`,** and hello comes before both. Each line is said once.
* **`ready` decides where the needle may send somebody.** Anywhere new that can't always be reached needs a line in it.
* **"What next?"** keeps its place from page to page in `whatNext`. Don't go back to multiplying by the number of lines: `everySideComesUp` will stop you.
* **`catchUp` in the tests** walks to somebody who's on the move. `strollTo` goes to where they usually stand.
* **Save format 29.** 1.13 took tag `0x200033`. The next free save tag is `0x200034`, the next free job is 61, contact is `0x1002d` and furniture is `0x60024`.
* The local archive is `build/archive/Long-Road-1.13.tar.gz`.

## Previous build · 1.12

1.12 is Dot's hunt book. It adds two things to a save. See [validation](VALIDATION.md#112--the-second-hunt-book).

* **The rules are in `src/game/hollow.c`.** Where things stand is in `src/game/hollowplan.c`, by itself, because the map tools need that part and nothing else. Everything is drawn in `src/render/hollow.c`.
* **Dot's song** is `lullSpell`. `tired` decides who it works on. Anything new that leads others or is a friend belongs in the list at the top of it.
* **The hollows aren't on the world map** as places of their own. They belong to the country they're in, through `farStopOf`. A new stop needs a waybell, and `bells` has room for three more.
* **Entries in a save go in order of their tags.** `decode` won't open one that's out of order, and `accessSlot` won't write it.
* **Windmere is nearly full** in `tests/weight.py`: 40,070 triangles of 40,500.
* **Save format 29.** 1.12 took tags `0x200031` and `0x200032`. The next free save tag is `0x200033`, the next free job is 61, contact is `0x1002d` and furniture is `0x60024`.
* The local archive is `build/archive/Long-Road-1.12.tar.gz`.

## Previous build · 1.11

1.11 is about staying at home. It adds two things to a save. See [validation](VALIDATION.md#111--home-sweet-home).

* **The Snug is in `src/game/fireside.c`,** and its games are in `src/game/tabletop.c`. They're drawn in the files of the same names in `src/render`.
* **A new color** goes in `choiceColors`, with its ink next to the others in `src/render/fireside.c`. Each choice has three bits, so there's room for eight. A new choice needs three more bits in `snug`.
* **A new jigsaw** needs a print that somebody can earn and a line in `jigsaws`. `games` has sixteen bits for them, and they're all taken.
* **Rooms are built once and kept.** Whatever changes with a choice is drawn in `snugScene` with `stillAgain`, not in `snugRoom`.
* **The tower and the parlor are solid.** `outOfTheWay` in `tests/fireside.c` tries every spot under them, to be sure that an old save there wakes up outside.
* **Brindlewick is close to its limit** in `tests/weight.py`: 43,256 triangles of 44,000.
* **Save format 29.** 1.11 took tags `0x20002f` and `0x200030`. The next free save tag is `0x200031`, the next free job is 61, contact is `0x1002d` and furniture is `0x60024`.
* The local archive is `build/archive/Long-Road-1.11.tar.gz`.

## Previous build · 1.10

1.10 is about keeping things safe. Nothing about a traveler's save has changed. See [validation](VALIDATION.md#110--safe-and-sound).

* **`tests/battered.c` spoils saves.** It's part of `make test`, and `make check-battered` does more. A new tag in a save is covered as soon as a journey in `tests/routes.txt` uses it.
* **`tests/run.sh` gives every journey and check a folder of its own,** and runs four at once. `JOBS=` changes that. Never let two share a folder: they'll find each other's saves.
* **The clock for movement starts again at a doorway** once `POSE_HOUR` has gone by, in `enter`. So never keep a `poseTime` for later. Keep how long is left instead.
* **`drawModel` in `rig.c` works on four numbers at a time,** with the compiler's own vectors. They work the same on a desktop and on the handheld.
* **Save format 29.** 1.10 took no tags. The next free save tag is `0x20002f`, the next free job is 61, contact is `0x1002d` and furniture is `0x60024`.
* The local archive is `build/archive/Long-Road-1.10.tar.gz`.

## Previous build · 1.09

1.09 is about things going by, and about how the pets move. It adds one thing to a save. See [validation](VALIDATION.md#109--a-world-thats-busy).

* **The twelve comings and goings are in `src/game/bustle.c`** and drawn in `src/render/bustle.c`. Each is a route, a pace and some hours, and where it's got to is worked out from the clock, so there's nothing to save or to get stuck. `bustleChecks` in `tests/bustle.c` walks every route with everything solid in place. A new one needs a line in `outings`, a page in `spied`, somebody to draw, and room in the save: `spied` has 32 bits and uses 12.
* **How fast Sasha's legs go is worked out from how far she went,** in `dogPhase` in `pets.c`. The drawing and the test both read `dogGait`. Don't move her without `dogStep`.
* **`onTheirFeet` in `tests/pets.c` is permanent.** No paw slides, no leg stops before she does, and Stellum always gets where she was flying to, whatever page is open. Pets used to stop dead whenever somebody else started talking. That's what floating was.
* **Whoever sits on a shoulder uses `shoulderNow`,** which the last person drawn leaves behind. Call `petsAlong` straight after `traveler`.
* **`build/sights` takes moving pictures now.** `WALK=` goes for a walk with the dog, `PET=` goes round Stellum or Claude, and `SPY=` opens a page.
* **Landmarks in the far countries are skipped when they're out of view.** See [where a frame goes](ARCHITECTURE.md#where-a-frame-goes). That made room in Windmere, Bellwater and the White Spine.
* **Save format 29.** 1.09 took tag `0x20002e`. The next free save tag is `0x20002f`, the next free job is 61, contact is `0x1002d` and furniture is `0x60024`.
* The local archive is `build/archive/Long-Road-1.09.tar.gz`.

## Previous build · 1.08

1.08 is about how the early places look. Nothing about a traveler's save has changed. See [validation](VALIDATION.md#108--big-and-beautiful).

* **What hangs on a village house is in `dressed`, in `src/render/village.c`,** made from the pieces in `wall.h`. The new things to walk to are in `src/render/landmarks.c`, and what's solid about them is in `fixtures`, in `world.c`.
* **Windmere and Blackroot are nearly full,** and busy views in Windmere are close to their limit in `tests/weight.py`. Read [where a frame goes](ARCHITECTURE.md#where-a-frame-goes) before adding anything that stands still.
* **Save format 29.** 1.08 took no tags.
* The local archive is `build/archive/Long-Road-1.08.tar.gz`.

## Previous build · 1.07

1.07 is about how everybody moves. Nothing about a traveler's save has changed. See [validation](VALIDATION.md#107--in-motion).

* **How people stand, turn, wave and talk is in `src/render/manners.c`.** Anybody drawn with `figure` or `visitor` gets it for free. See [the notes](ARCHITECTURE.md).
* **Never turn anything straight to face you.** Give `turnTo` a key that's only theirs. A place in a list isn't one, because lists get shuffled.
* **Never multiply the time by something that changes,** like how happy a dog is. Time is a big number, so everything jumps. Use `twoSpeeds` in `rig.h`. For a spin that winds up, add whole turns.
* **`make check-jerks` finds both of those.** It follows everything with joints through every journey. `tests/film.py` films the townspeople and is part of `make test`.

## Previous build · 1.06

1.06 helps people find things. A traveler's save hasn't changed. The settings file has three new lines. See [validation](VALIDATION.md#106--never-lost).

* **The five ideas are in `src/game/whatnext.c`,** and so are the lists for "Where can I...?" and "Where's...?". Something new to do belongs in one of them. If it has a notice, a page in the book or a quest, it's there already.
* **Every idea has to lead somewhere.** `whatNextChecks` in `tests/whatnext.c` sets the needle for each one and follows it door by door. It checks the notice board's side adventures and everybody with a page as well. That's how four old faults in the needle were found.
* **The needle goes indoors now.** `roadTo` in `roads.c` can go into and out of the cottage and the Copper Kettle. A pin in an old room uses `visitGoal`.
* **The pause menu has seven lines.** Save now is the fourth and Settings is the fifth. Tests that press Down have to count them.
* **`make check-nosy` looks at everything in any order** and checks that it can be saved. It takes a quarter of an hour. Run it after adding a story. If looking at B says that you've seen A, set A too.
* **`WONDER` is the new button,** either stick clicked, or H. The replay reader accepts it.
* **The lights** are placed by `wayLights`, counted back from the far end so that they stay still while you walk. `wayLightsDrawn` draws them. A corner with no alpha shines by itself.
* **New settings are only written when they're used.** An older version that reads them goes back to its usual settings. Travelers aren't touched.
* **Save format 29.** 1.06 took no tags.
* **Run `make test` right to the end.** From 1.03 to 1.05 it stopped at `build/poses`, and nothing after that ran from it. `build/flicker` was broken for all three. See [what was missed](VALIDATION.md#what-was-missed).
* **Something new that stands about goes in `tests/flicker.c`.** It has the twelve chairs and everything for the corners of the cottage now.
* The local archive is `build/archive/Long-Road-1.06.tar.gz`.

## Previous build · 1.05

1.05 is the Book of Everybody. It adds saved state. See [validation](VALIDATION.md#105--the-book-of-everybody).

* **The people are in `content/everybody.txt`,** one line each, and `src/game/everybody.c` knows who's been met. **The order is for good,** because each has one saved bit. New people go at the end of the file, wherever they live, and `FOLK_PAGES` grows. At 129 it needs another word and another tag.
* **Anybody new in a town needs a page.** `aPageEach` in `tests/everybody.c` fails for anybody with news or stories who hasn't got one.
* **`sayHello` runs at the start of `interact`,** before the news. It sets a bit and changes nothing else.
* **The portraits are photographs, inked.** `make build/sitting`, then run it with `SITTERS=folder`, then `python3 tools/faces.py folder`. The results are kept in `content/faces`, so this only needs doing for somebody new or somebody with a new hat. A scene has the first 40 colors of each page and the person has the rest, and that's how the shadows are made. `PAGES=row:view` photographs pages of the book instead.
* **The index scrolls,** and **Y** opens all the sections. The creatures' half could already run off the bottom of the page.
* **Save format 29.** 1.05 took tags `0x200026` to `0x20002d` and furniture `0x60023`.
* The local archive is `build/archive/Long-Road-1.05.tar.gz`.

## Previous build · 1.04

1.04 is what happens after the ending. It adds saved state. See [validation](VALIDATION.md#104--what-happened-next).

* **News is in `src/game/news.c`:** one line each for 75 people, with a second for the few whose news depends on the ending. `tellNews` runs at the start of `interact`, once, and changes nothing else. A new person in a town should get a line there, and then `NEWS_FOLK` and the saved bits grow. **Add new people after the last one and move the chairs' bits only with a new tag.** Old saves count on the order.
* **The chairs** are twelve sites from `VISITOR_CHAIR`. The first is the sixth chair at the green table. They're drawn in `src/render/chairs.c`, which also draws the speech bubbles. If somebody stands back from where you talk to them, put it in `behindCounter`, and the camera and the bubble will both know.
* **A test that talks to somebody after the ending** hears their news first. `readSite` in `tests/briar.c` allows for it.
* **Save format 29.** 1.04 took tags `0x200023` to `0x200025` and furniture `0x60022`.
* The local archive is `build/archive/Long-Road-1.04.tar.gz`.

## Previous build · 1.03

1.03 is speed, and the glass tracks. No new saved state. See [validation](VALIDATION.md#103--a-lighter-valley) and [where a frame goes](ARCHITECTURE.md#where-a-frame-goes).

* **Adding something to the village?** If it stands still, draw it between `stillAgain` and `stillKeep`. If it moves, it costs twice, and `tests/weight.py` has a limit.
* **`make` marks the backs of faces** in the 12 model headers with `tools/backs.c`. A new model header needs the same line in the Makefile.
* **Time it on a real Tekko before believing it.** Three good ideas made no difference or made it worse.
* **Run three or four picture checks at a time, not ten.** `/tmp` is memory on the development computer.
* The local archive is `build/archive/Long-Road-1.03.tar.gz`.

## Previous build · 1.02

1.02 is the story pass. Words, a few conditions on them and one crash. No new saved state. See [validation](VALIDATION.md#102--tied-together).

* **`tests/words.py` reads every line** in the source and the content. It's part of `make test`. If it's wrong about a line, fix the rule, not the line.
* **A topic in `conversations.json` can have a `later`:** an answer that takes over when something else has happened. Never tighten a topic's `when` or `after`. `validConversations` would refuse a save that has already heard it.
* **`homeWords` in `table.c` is where people hear how the story ended.** One morning in four it says nothing, so older news still gets a turn. `villageRequest` asks it last.
* **Crops aren't items.** `item()` gives nothing back for a crop. Use `crops[id - CROP_GOODS]`, and `jobGoods` to count them.
* **The front page is short now.** The story in pictures is in [JOURNEY](JOURNEY.md), old releases in [CHANGELOG](CHANGELOG.md), measurements in [SPEED](SPEED.md) and pictures in [GALLERY](GALLERY.md). A new release adds a row at the top of both tables, and the front page keeps five.
* **Save format 29.**
* The local archive is `build/archive/Long-Road-1.02.tar.gz`.

## Previous build · 1.01

1.01 draws less in six places. No rules, words or saves changed. See [validation](VALIDATION.md#101--light-on-its-feet) and [architecture](ARCHITECTURE.md#near-and-far-in-the-same-square).

* **`tests/weight.py` is part of `make test`.** It fails if a busy view in any of seven places gets heavier. Raise a limit only on purpose.
* **Blackroot's buffer is nearly full.** It uses 227,070 of 229,376 corners, and Windmere 223,557. Anything new there needs something else to get smaller, or `REMOTE_VERTICES` to grow. That costs memory twice, because two places are kept.
* **Check the disk before a full run.** The picture checks need about 3 GB of temporary space. Without it they stop with status 4 or 5, which looks like a crash.

* **The package is repeatable.** `tools/package.sh` leaves out the clock and the owner's name, so the same source makes the same file. If the hash changes, something in the game did.
* The local archives are `build/archive/Long-Road-1.01.tar.gz` and `Long-Road-1.0.tar.gz`.

## Before that · 0.9999

0.9999 is the candidate for 1.0. Nothing new to play and nothing new in the save. See [validation](VALIDATION.md#09999--nothing-flickers).

* **`make check-flashes` plays every journey and looks at the picture.** It prints the addresses of the two things that are fighting. Give them to `addr2line -f -i -e build/twice`. See [architecture](ARCHITECTURE.md#looking-twice).
* **`make check-mash` presses everything,** starting from a different moment in each journey.
* **What to do about a flash:** draw a flat thing once, or put the second one at least 5 mm in front. On floors, rugs end at .021, painted lines are at .023 and shadows are at .0255.
* **Don't run the endurance check while anything else is using the graphics card.** Without a screen to wait for, it gets ahead of the card, and the driver's queue looks just like a leak.
* **Fixtures** are the same as in 0.999.
* The local archive is `build/archive/Long-Road-09999.tar.gz`.

## Before that · 0.999

0.999 adds journal chapter 46, `Q_STARS`, and its place, `STARLESS`. The save gains tag `0x200022`. See [validation](VALIDATION.md#0999--ready-or-not).

* **`isles.c` is the rules and the words, `isleplan.c` is where the ground is, `render/isles.c` draws it.** See [architecture](ARCHITECTURE.md#the-starless-isles).
* **It opens after `journeyDone` and `WOKE_RIME`,** and reads which ending it was for one line only. Never rank them.
* **The void is solid.** On the ground `isleSolid` keeps people on the islands. In the air `isleStep` moves them, and `islesTick` sends the cloud. Saving in mid jump keeps the last ground, by `isleFooting`.
* **The games won aren't worth anything,** on purpose. Don't add a prize.
* **The gap in the night sky is there from the first evening.** It's in `gpu.c`, with the four stars.
* **Fixtures:** the next free save tag is `0x200023`, and the next free job is 61. The next free contact tag is `0x1002d`, and furniture is `0x60022`. There are 29 waybells, 57 tunes and 55 prints.
* The local archive is `build/archive/Long-Road-0999.tar.gz`.

## Before that · 0.9987

0.9987 adds the Muddy Show: a tent, six judges, ribbons, cups and two plants. The save gains tags `0x200020` and `0x200021`. See [validation](VALIDATION.md#09987--the-muddy-show).

* **`show.c` is the rules and the words, `render/show.c` is the tent.** See [architecture](ARCHITECTURE.md#the-muddy-show).
* **`BARROW_CROPS` is five and `CROPS` is seven.** The wheelbarrow's word was full, so the two show plants are counted in `p->show`. Use `cropsHeld` and `useCrop`, and never read `p->barrow` for a count.
* **The yard south of the gate is busy.** Iris's wagon company gathers at the north edge of the tent, and the first set of footprints ends just west of it. Move the tent and four old routes will tell you.
* **Nothing is culled.** Draw a flat thing once. Drawing the back as well makes it flash, and `tests/flicker.c` says so.
* **Fixtures:** the next free save tag is `0x200022`, and the next free job is 61. The next free contact tag is `0x1002d`, and furniture is `0x60022`.
* The local archive is `build/archive/Long-Road-09987.tar.gz`.

## Before that · 0.9985

0.9985 adds seventeen fish, six waters, Fathom, a tank, a book and six slips. The save gains tags `0x20001a` to `0x20001f`. See [validation](VALIDATION.md#09985--gone-fishing).

* **`tackle.c` is the rules, `tackleplan.c` is where the stools are, `shoal.c` draws the fish and `angler.c` draws everything else.** See [architecture](ARCHITECTURE.md#gone-fishing).
* **The special fish only bite once somebody's met Fathom.** Every older route still catches what it always caught.
* **`stock` doesn't know about vegetables.** A slip asks `jobGoods`, and anything over `CROP_GOODS` comes out of the barrow.
* **A probe that links the rules without the trees will put things inside them.** Ask `solid` from `tests/`, where the valley's been grown.
* **Fixtures:** the next free save tag is `0x200020`, and the next free job is 61. The next free contact tag is `0x1002d`, and furniture is `0x60022`.
* The local archive is `build/archive/Long-Road-09985.tar.gz`.

## Before that · 0.998

0.998 adds a cooking pot and a Money page, and mends five shops that never paid. The save gains tag `0x200019`. See [validation](VALIDATION.md#0998--something-in-the-pot).

* **`cooking.c` has the ten dishes, `money.c` reads out the eight businesses.** See [architecture](ARCHITECTURE.md#something-in-the-pot).
* **`fedOn(p, dish)` is how a rule asks what somebody had for dinner.** `promises` in `tests/cooking.c` walks, runs, jumps, dodges and rests on every dish. A new effect goes in there too.
* **`inBusiness` decides whether the tills run.** The old guard only knew about three of the eight. `tests/money.c` takes each one for a walk by itself.
* The local archive is `build/archive/Long-Road-0998.tar.gz`.

## Before that · 0.9975

0.9975 makes Stellum, Claude, Sasha and Andarna again. Nothing new is saved, and format 29 stays. See [validation](VALIDATION.md#09975--best-behavior).

* **`pelt.c` is the skin, the fur and the eyes. `shaggy.c` is Claude and Sasha, `macaw.c` is Stellum and `sage.c` is Andarna.** See [architecture](ARCHITECTURE.md#best-behavior).
* **`beasts.c` is somebody else.** It's the older animals. Look before naming a new file.
* **A line that says what a pet does has to say which mood it is.** `wordsAndDeeds` in `tests/pets.c` holds them together.
* **The bench won't write over an old results file.** Delete it first, or you'll read last time's numbers.
* The local archive is `build/archive/Long-Road-09975.tar.gz`.

## Before that · 0.997

0.997 adds Stellum, Claude, Sasha and Andarna, the big room, the back yard and four pages in the Friends book. One new record, and format 29 stays. See [validation](VALIDATION.md#0997--four-new-friends).

* **`pets.c` is the rules, `petsplan.c` is the furniture, and the pictures are `render/pets.c` and `render/bigroom.c`.** See [architecture](ARCHITECTURE.md#four-new-friends).
* **Nothing a pet feels depends on time away.** Keep it like that.
* **On the Glass Coast, ask `seaStops` as well as `solid`** before putting anything down.
* **Rebuild a test program before you believe it.** `tests/fresh.py` stops the picture checks if `build/crown`, `build/fullview` or `build/twice` is older than the source.
* The local archive is `build/archive/Long-Road-0997.tar.gz`.

## Previous build · 0.996

0.996 adds weather, fifteen tunes, the weather book and the musical box. Four new records, and format 29 stays. See [validation](VALIDATION.md#0996--whatever-the-weather).

* **`day.c` decides the weather and `skies.c` is what people do about it.** Pictures are in `render/skies.c` and `weather.c`. See [architecture](ARCHITECTURE.md#whatever-the-weather).
* **Weather is worked out from the clock, never stored or rolled.** Barometer reads the same calendar, so a change to `dayInMind` keeps her honest by itself. `tests/skies.c` checks her for fifteen days.
* **`snowCaps` marks whatever slopes** when the valley's meshes are made. Any new buffer of valley scenery has to call it, or it stays bare in the snow.
* **Tunes live in the `TUNES` list in `skies.h`.** The number of a tune is saved, so add new ones at the end.
* **Old saves pick up weather and tune records by themselves** as they're played. `tests/migration.py` allows those and nothing else.
* The local archive is `build/archive/Long-Road-0996.tar.gz`.

## Previous build · 0.995

0.995 adds the Treasure Cellar, twelve treasures, four weapons and three collections. Three new records, and format 29 stays. See [validation](VALIDATION.md#0995--finders-keepers).

* **`trove.c` is the rules, `troveplan.c` is the floor and the names, and `render/trove.c` is the pictures.** See [architecture](ARCHITECTURE.md#finders-keepers).
* **Ask `holds`, not `p->weapon`,** when it matters which of a pair is in hand. The four new weapons share the old four's numbers.
* **Every chapter has to give a direction from every place.** `waysFromEverywhere` in `tests/discover.c` asks 14,300 times. It found chapters that said "Explore the valley" from inside Owlhold and the older rooms.
* **Little pools are solid until they're frozen.** The road tools know. The simple walker in the older tests doesn't, so keep pools off its lines.
* **`flicker` now looks at everything on show and at every hiding place, shut and open,** with a limit for small things. It also fails if opening one adds nothing that can be seen.
* The local archive is `build/archive/Long-Road-0995.tar.gz`.

## Previous build · 0.994

0.994 adds eight wild neighbors, thirty more of the older animals and Snaffle Gully. Ten new records, and format 29 stays. See [validation](VALIDATION.md#0994--wild-things).

* **`wilds.c` and `gully.c` are the rules**, with pictures of the same names in `render/`. See [architecture](ARCHITECTURE.md#wild-things).
* **Two ways, one ending.** Anything that follows the gully should ask `gullySettled`, never which way it went.
* **A new region with its own errand needs a line in `journal.c`.** Without one the needle points at the main story from the wrong place. The route test found it.
* **`make trace` failing on a different route each time means the disk is full.** The game says "Storage is full" in the log.
* **Hearthvale is nearly full of animals in places.** `tools/habitats.py` refuses more than fourteen within reach of any spot.
* The local archive is `build/archive/Long-Road-0994.tar.gz`.

## Previous build · 0.993

0.993 opens nine doors in Emberfall, Hushwater and King's Rest. Four new records, and format 29 stays. See [validation](VALIDATION.md#0993--nobody-ever-knocks).

* **`visits.c` is the rules and `render/visits.c` is the pictures.** They're calls 7 to 15, beside the seven in `callers.c`. See [architecture](ARCHITECTURE.md#nobody-ever-knocks).
* **`visitTick` moves things indoors.** Anything new that moves by itself there should wait for the traveler or go round again. Nothing can be lost.
* **Stand in front of a new door and take a picture.** Two were on the backs of their houses and every test had passed.
* **Names of recorded pictures must be unique across a whole route**, or the picture tests stop.
* The local archive is `build/archive/Long-Road-0993.tar.gz`.

## Previous build · 0.992

0.992 opens seven doors in Saltwake and Bellbough. Three new records, and format 29 stays. See [validation](VALIDATION.md#0992--do-come-in).

* **`callers.c` is the rules and `render/callers.c` is the pictures.** See [architecture](ARCHITECTURE.md#do-come-in).
* **A new room needs:** an area at the end of the enum, a row in `places`, its sites, `callOf` and `callTown`, fixtures in `world.c`, a sheet in `plans.c`, a flood in `tests/reach.c` and a door in `tests/callers.c`. The tests name whatever's missing.
* **Look at a door from the place a child would stand.** The first signs were behind a lantern, a window and a soup pot, and every test had passed.
* **Run `make trace` before packaging.** Old recordings fail their own replay.
* The local archive is `build/archive/Long-Road-0992.tar.gz`.

## Previous build · 0.991

0.991 adds fast travel by waybell, a Side page in the quest list, furniture for six rooms and a cheaper vertex program. It fixes flashing across the game. One new record, `0x20000c`, and format 29 stays. See [validation](VALIDATION.md#0991--quick-ways-round).

* **`waybell.c` is the rules and `render/waybell.c` is the post and bell.** A new region needs a site in the `WAYBELL` block and a name. See [architecture](ARCHITECTURE.md#waybells).
* **`tests/discover.c` guards discovery.** Every side adventure must be on a notice, in the list and on a map, and every pair of bells is ridden. Never weaken it. Add new content to the tables and it checks the rest.
* **`make build/flicker` looks for flashing.** Two surfaces in the same plane, or a pool of light that hides another, will fail it.
* **The camera is four columns worked out once a frame** in `aim()`. A new world program must use `place()`, which returns haze, not a position.
* **Rooms are furnished in `render/furnish.c`.** The owner wants every room detailed and with a purpose.
* The local archive is `build/archive/Long-Road-0991.tar.gz`.

## Previous build · 0.99

0.99 turns gardening, prospecting and tracking into three skills, taught by a club with one member. Five new records, and format 29 stays. See [validation](VALIDATION.md#099--muddy-knees).

* **`trades.c` is the rules and `render/trades.c` is the pictures.** See [architecture](ARCHITECTURE.md#muddy-knees).
* **Keep new outdoor things away from enemies.** One rock was five steps from a hollow wolf. Nothing a child stops to puzzle over should be within 14 m of one.
* **Start a test traveler on open ground.** A save half inside a boulder or in the river is refused, and the test fails somewhere that looks unrelated.
* The local archive is `build/archive/Long-Road-099.tar.gz`.

## Previous build · 0.98

0.98 adds three grown-up newcomers, nine favors, a wedding or a moving-in party, and somebody who looks after the garden. There are rainbows after rain, and Brindlewick is lighter to draw. One new record, and format 29 stays. See [validation](VALIDATION.md#098--room-for-two).

* **`housemate.c` is the rules and `render/housemate.c` is everybody and everything they own.** See [architecture](ARCHITECTURE.md#room-for-two).
* **Whoever moves in only ever adds.** The pantry gets the harvest, the bed is planted again, and nothing the traveler could do before has gone.
* **Build for ARM before the long checks.** 0.97 passed everything on the desktop with a missing header that only the ARM compiler refused.
* The local archive is `build/archive/Long-Road-098.tar.gz`.

## Previous build · 0.97

0.97 lets the player pay for a bigger cottage: seven pieces of work, twelve colors, a loft and a sunroom. One new record, and format 29 stays. See [validation](VALIDATION.md#097--room-to-grow).

* **`hillside.c` is the rules and `render/annex.c` is everything Talla builds.** The cottage left the village's fixed geometry and has a buffer of its own, made again only when something changes. See [architecture](ARCHITECTURE.md#room-to-grow).
* Another piece of work needs a bit, a price, two lines of Talla's and a drawing on the plans. Bits 25 and up are free.
* The local archive is `build/archive/Long-Road-097.tar.gz`.

## Previous build · 0.96

0.96 opens six houses in Brindlewick, each with a sign, somebody to meet and something to do. Two new records, and format 29 stays. See [validation](VALIDATION.md#096--open-doors).

* **`homes.c` is the rules and `render/homes.c` is the rooms.** A house in another town needs an area, a door, a way out, a map page and a line in `houseOf`. See [architecture](ARCHITECTURE.md#open-doors).
* **Check the package fingerprint against the last one.** It must change when the code does. The first 0.95.1 test run had been read too early and described the 0.95 package.
* The local archive is `build/archive/Long-Road-096.tar.gz`.

## Previous build · 0.95.1

0.95 joins the maps together. Every local map has names, the world map opens any place you've been, and a gold star marks where the story goes on. No record changed. See [validation](VALIDATION.md#095--finding-your-way).

* **`spots.c` is the one list of named places.** A new site shows up on its map by itself. See [architecture](ARCHITECTURE.md#pretty-things-and-the-world-map).
* The local archive is `build/archive/Long-Road-0951.tar.gz`.

## Previous build · 0.94

0.94 makes the later game easy to find. There's a map of the whole world, twelve side adventures on the notice board, more work from the later places and sixteen pretty things to buy. Nothing was removed. See [validation](VALIDATION.md#094--a-proper-map).

* **`farmap.c` holds the world map and the side notices.** A new region or optional adventure needs a line there. See [architecture](ARCHITECTURE.md#pretty-things-and-the-world-map).
* **The release scripts had been leaving out 23 groups of checks** since 0.80. They're in the one table in `tests/adventure.c` now. Ask the program for the count.
* The local archive is `build/archive/Long-Road-094.tar.gz`. The private pre-update saves are in `build/archive/saves`.

**The owner's direction, 23 December 2026.** Everything must be easy to find: quests, chapters, areas, pages and jobs. When a build has been tested on one Tekko, the others only need their saves backed up, the installation and a check that the saves are unchanged. What they've asked for next is on the [roadmap](ROADMAP.md#asked-for-next).

## Earlier build · 0.93

0.93 takes the picture pass to the older country. Leafy trees have new crowns at walking and middle distance, Saltwake's houses look lived in and eight small creatures are dressed. No rule, route, person or record changed. See [validation](VALIDATION.md#093--leaves-and-little-things).

* **`foliage` in `countryside.c` draws every broad-leaved crown.** The near and middle trees share it, so nothing changes shape on the way in.
* **A page of Hearthvale holds 8,000 triangles** and `build/poses` stops if one goes over. The busiest page of Saltwake is close to that.
* The README starts with what is new, then how to play. Old measurements are folded at the bottom. Add a line to its table for each release.
* The local archive is `build/archive/Long-Road-093.tar.gz`. The private pre-update saves are in `build/archive/saves`.

## Earlier build · 0.92

0.92 carries the picture pass through the later country. Emberfall and Hushwater climb their walls, the Glass Coast has real chalk, and the choir, crypt and cellar are dressed stone. The three woods have leafier hedges and trees. The inn and the March have been furnished. No rule, route, person or record changed. See [validation](VALIDATION.md#092--somebody-lives-here).

* **`cavern` and `flagstones` in `ember.c` serve five places.** Rock comes in level beds, hard and soft. Nothing stands more than 16 cm out below head height.
* **`ashlar` in the building kit lays dressed stone** with a damp line and an optional candle in a slot here and there.
* **`hedgerow`, `woodTrunk` and `woodBeyond` serve three woods.** Use `woodBeyond` for a tree that stands behind a hedge. The rooms are close to their limit, so measure before adding to them.
* **Build `build/fullview` again before the visibility test.** An old copy draws old pictures and fails for no reason. `make check-visibility` does it for you.
* The local archive is `build/archive/Long-Road-092.tar.gz`. The private pre-update saves are in `build/archive/saves`.

## Earlier build · 0.91

0.91 is the first release of the picture pass. King's Rest has real buildings, its palace rooms have walls, windows and ceilings, and ten of the bosses have been drawn again. No rule, route, person or record changed. See [the building kit](ARCHITECTURE.md#stone-wood-and-glass) and [validation](VALIDATION.md#091--best-clothes).

* **Build with `masonry.h`.** Windows, doors, shutters, signs, flower boxes, panelled walls, vaults, chandeliers and paintings are all there. Give a wall a `Face` and work across it.
* **A large room is kept in sixteen parts** and only the ones in view are drawn. One room may use 704 KiB, but the four together still stop at 2 MiB. An older room goes early if it has to.
* **Bosses stay between the floor and 4.7 m, smoke included.** `build/poses` checks this through every move and the fade.
* Collision is untouched. New stonework stays within the old walls up to head height.
* The local archive is `build/archive/Long-Road-091.tar.gz`. The private pre-update saves are in `build/archive/saves`.

## Earlier build · 0.90

0.90 makes the twelve big opponents last long enough to be seen, and gives the Briar King a shape of his own. Story difficulty is unchanged. Nothing was removed or renumbered and the save format is the same. See [the rules](ARCHITECTURE.md#big-opponents) and [validation](VALIDATION.md#090--a-proper-fight).

* **A new boss goes in `bigFoe`.** That gives it both rules. `Enemy.hp` still starts at the number in the table, so bars and halfway marks never need changing.
* **Stun through `staggered`**, never by writing `stun`. A perfect guard is the one exception and always works.
* Tests that count blows on a big opponent set Story difficulty first, so they measure the opponent and not the setting.
* `king()` in `thornwild.c` takes the number of cords left. Ropes, roses, inner light and the tilt of the crown all come from it. Nothing is stored.
* The lens never draws a large opponent it is standing inside.
* The local archive is `build/archive/Long-Road-090.tar.gz`. The private pre-update saves are in `build/archive/saves`.

## Earlier build · 0.89

0.89 is the first set of repairs from the [audit](AUDIT.md). Twelve work slips can be finished that never could be. The inn earns without a trading company. Friends across the valley have heard how the story ended. Nothing was removed or renumbered and the save format is unchanged. See [validation](VALIDATION.md#089--honest-work).

* **A check has to go through `step()`.** Both serious faults hid because older tests called the inner function directly. `everyStop` in `tests/jobs.c` now stands on all 70 stops of all 28 slips that have them. A new slip is covered as soon as it is in the table.
* **An answer can change once.** Give a conversation topic a `later` entry with evidence and a line. See [conversations](CONTENT.md#answers-that-change).
* `homeWords` in `table.c` holds what eight friends say after the bell is rung at home. It is quiet one sunrise in four, so older lines still come round.
* Time passes only after the bell. Between the choice and the bell nobody may speak of a year having gone by.
* Quill stamped forty-one letters. The traveler carried the forty-second.
* The local archive is `build/archive/Long-Road-089.tar.gz`. The private pre-update saves are in `build/archive/saves`.

## Earlier build · 0.88

0.88 draws the same pictures with less work. Nothing was added, removed or renumbered, and no rule or save changed. See [how a frame is ordered](ARCHITECTURE.md#what-a-frame-costs) and [validation](VALIDATION.md#088--the-clear-road).

* **Every vertex pays for its whole program on this graphics chip.** Give a new surface its own small shader. Never add an output to all of them.
* **Draw order is nearest first.** Moving things, then buildings and trees, then ground, then sky. Ground is drawn last but wins a tie. Keep both halves of that rule.
* **Village ranges are counted in original corners** and drawn through `landBatch`. A plain `batch` on the village buffer would draw the wrong triangles.
* The village is held at 36.8 FPS by the rhythm of the screen, not by any one thing in view. The [experiments](VALIDATION.md#where-the-village-settles) say what it would take to pass that.

## Earlier build · 0.87

0.87 adds [Another Dawn](TRAVELERS_GUIDE.md#another-dawn), an optional second journey from a finished traveler into an empty slot. Nothing earlier was removed or renumbered. See the [records](ARCHITECTURE.md#another-dawn), the [authoring rules](CONTENT.md#second-journeys), the [story notes](NARRATIVE.md#another-dawn) and [validation](VALIDATION.md#087--another-dawn).

* **The first slot is never written.** `dawnAgain` builds the new traveler in memory and the ordinary first save writes it. Keep it that way.
* Outfits run to 16, furniture to 28 and Story pictures to 50. Stories stay at 45. Append only. The next free save records are `0x20000e` and `0x210006`. Next contact tag `0x1002d`, next furniture tag `0x60022`.
* **A new reward has to say whether it comes along.** Coats earned from a quest do, through `trunk`. Everything else starts again unless `dawnAgain` copies it. Coat bits run to 15 in `TRUNK_HISTORY`, and the next coat needs its own bit there.
* A talk topic for a second journey uses the evidence `SECOND_TIME`. Orrin already has twelve topics, which is the most a person can hold.
* "I know this road" is always the second page of Story so far, so the last page is still the latest news.
* The village green is still below 40 FPS on the handheld. Read [what was tried](VALIDATION.md#the-village-green) before trying again.
* The local archive is `build/archive/Long-Road-087.tar.gz`. The private pre-update saves are in `build/archive/saves`.
* Human checks remain for finding *Another dawn* on the travels page, trusting that the first traveler is safe, spotting the lights at arm's length and finding the hill.

**The owner's direction, December 2026.** Effort is split 35% campaign and country, 30% combat, magic, enemies, hunting, bosses and guild, 20% economy, ownership and equipment, 15% environment, art and activities. The river chapter and combat feel with more enemies and magic are done. The Nightwardens, their hunts and the Briar King are done. An inn to own is done, with the economy measured. Emberfall, the Underdeep, the Glass Coast and King's Rest are done. The last meeting, both endings and an optional second journey are done. Next comes a review of the whole game. Danger stays optional and signed. Friendly animals and people can never be hunted. The owner has asked for each release to follow the last, on to the end of the campaign, without waiting to be asked. Keep handheld tests to a minute or two.

## Earlier build · 0.86

0.86 adds [the last meeting](TRAVELERS_GUIDE.md#the-last-meeting), story 45. The campaign now has an ending, in fact two. Five guests, a seating puzzle, a very small chair, a tired old order that gets up, a choice, a sky, the bell, and an optional signed bad winter. Nothing earlier was removed or renumbered. See the [records](ARCHITECTURE.md#the-last-meeting), the [authoring rules](CONTENT.md#endings-and-old-friends), the [story notes](NARRATIVE.md#the-last-meeting) and [validation](VALIDATION.md#086--the-last-meeting).

* Field plates run to 70, jobs to 54, places to area 57, speakers to 44, stories to 45 (`Q_MEETING`), outfits to 15, furniture to 27 and Story pictures to 48. Append only. The next free save record is `0x200001`. Bit 31 of `0x1f0001` is reserved.
* `ENCOUNTERS` is 106. Two opponents in one area must not share a number modulo 64.
* `Q_TABLE` is the older breakfast story. The meeting is `Q_MEETING` and `meetingChapter`.
* **Who tied and untied the bell rope is never answered.** Keep it that way.
* The two endings are equals. No later text, reward or price may favor one.
* While the meeting is on, Sedge and Yara can still be met at home too. That is deliberate, so no older errand is blocked.
* The local archive is `build/archive/Long-Road-086.tar.gz`. The private pre-update saves are in `build/archive/saves`.
* Human checks remain for the seating, the three answers, whether both costs are understood before choosing, lighting a stove without being told, and the four new tunes by ear.

## Earlier build · 0.85

0.85 adds [King's Rest](TRAVELERS_GUIDE.md#letter-forty-two), story 44. A raft, a city under a lid, a letter read out loud, a voice that coughs in the same place, three coupled rings, a very small chair, and an optional signed armory. Nothing earlier was removed or renumbered. See the [records](ARCHITECTURE.md#kings-rest), the [authoring rules](CONTENT.md#warm-people-and-copied-moves), the [story notes](NARRATIVE.md#letter-forty-two) and [validation](VALIDATION.md#085--letter-forty-two).

* Field plates run to 66, jobs to 51, places to area 54, speakers to 44, stories to 44 (`Q_CITY`), outfits to 14, furniture to 26 and Story pictures to 43. Append only. The next free save record is `0x1f0001`.
* `ENCOUNTERS` is 98. Two opponents in one area must not share a number modulo 64.
* The sheet of prints holds 47 of 64 and adds its own rows.
* **The pipes are still on.** Nothing about the reserve, the debt, the endings or the bell rope is settled. Quill is "working out the chairs" and has written to all five valleys.
* Frame names must be unique inside a whole recorded route. The odyssey plays nearly all of them in one go.
* The local archive is `build/archive/Long-Road-085.tar.gz`. The private pre-update saves are in `build/archive/saves`.
* Human checks remain for listening twice, turning the big ring first, reading the small chair, trying nothing at all in the armory and the three new tunes by ear.

## Earlier build · 0.84

0.84 adds [the Glass Coast](TRAVELERS_GUIDE.md#whose-chair-is-it), story 43. A beach, a tide that turns when asked, a gull, a raft, three real mirrors, the original picture of the sixth chair, and an optional signed hall of mirrors. Nothing earlier was removed or renumbered. See the [records](ARCHITECTURE.md#the-glass-coast), the [authoring rules](CONTENT.md#tides-mirrors-and-waiting), the [story notes](NARRATIVE.md#whose-chair-is-it) and [validation](VALIDATION.md#084--whose-chair-is-it).

* Field plates run to 62, jobs to 48, places to area 50, speakers to 41, stories to 43 (`Q_COAST`), outfits to 13, furniture to 25 and Story pictures to 40. Append only. The next free save record is `0x1e0001`.
* `ENCOUNTERS` is 90. Two opponents in one area must not share a number modulo 64.
* **Four places are left on the sheet of prints.** King's Rest and both endings will need more. Widen it first.
* Letter forty-two is still in the traveler's pocket (`TOLD_NOD`). Deliver it by hand in King's Rest.
* The city drawn across the water, with something round above it and one lit window, is what King's Rest must look like from outside.
* The local archive is `build/archive/Long-Road-084.tar.gz`. The private pre-update saves are in `build/archive/saves`.
* Human checks remain for finding the shell, sitting still for the gull, following the beam, spotting when a Bottler takes a bow and both new tunes by ear.

## Earlier build · 0.83

0.83 adds [Hushwater](TRAVELERS_GUIDE.md#somebody-singing-low), story 42. A town that whispers, two quiet puzzles, a song for somebody very large, a second school of magic, and an optional signed dungeon full of lost dark. Nothing earlier was removed or renumbered. See the [records](ARCHITECTURE.md#hushwater), the [authoring rules](CONTENT.md#light-and-shadow), the [story notes](NARRATIVE.md#somebody-singing-low) and [validation](VALIDATION.md#083--somebody-singing-low).

* Field plates run to 58, jobs to 45, places to area 46, speakers to 39, stories to 42 (`Q_DEEP`), outfits to 12, furniture to 24 and Story pictures to 37. Append only. The next free save record is `0x1d0001`.
* `ENCOUNTERS` is 83. Two opponents in one area must not share a number modulo 64.
* Seven places are left on the sheet of prints, which is now eight by six.
* Letter forty-two is in the traveler's pocket. It is a story fact, `TOLD_NOD`, and has to be delivered by hand in King's Rest.
* The local archive is `build/archive/Long-Road-083.tar.gz`. The private pre-update saves are in `build/archive/saves`.
* Human checks remain for finding the lid, humming with the breath, how dark the unlit rooms look in daylight, telling the real Big Dim apart and both new tunes by ear.

## Earlier build · 0.82

0.82 adds [Emberfall](TRAVELERS_GUIDE.md#a-splinter-in-the-mountain), story 41. A town inside the White Spine, three quiet puzzles, a breathing wall, a splinter, and an optional signed dungeon with a machine that sits down. Nothing earlier was removed or renumbered. See the [records](ARCHITECTURE.md#emberfall), the [authoring rules](CONTENT.md#quiet-chapters), the [story notes](NARRATIVE.md#a-splinter-in-the-mountain) and [validation](VALIDATION.md#082--emberfall).

* The owner asked whether wider changes were needed to carry the whole roadmap. [Four fixed limits were raised](ARCHITECTURE.md#room-for-the-rest-of-the-road). The save format was not touched.
* Field plates run to 54, jobs to 42, places to area 43, speakers to 36, stories to 41 (`Q_EMBER`), outfits to 11, furniture to 23 and Story pictures to 34. Append only. The next free save record is `0x1c0001`.
* `ENCOUNTERS` is 72 and can grow. Two opponents in one area must not share a number modulo 64.
* The local archive is `build/archive/Long-Road-082.tar.gz`. The private pre-update saves are in `build/archive/saves`.
* Human checks remain for finding the door in the snow, reading the scales at arm's length, the timing of the slow pull, the difficulty of the Colossus for a young player and both new tunes by ear.

## Earlier build · 0.81

0.81 adds [an inn of your own](TRAVELERS_GUIDE.md#an-inn-of-your-own). A shuttered house at Bellwater with a retiring keeper, five repairs, a cook, a fiddler, a pony, a ledger, six friends at supper and an optional cellar. Nothing earlier was removed or renumbered. See the [records](ARCHITECTURE.md#the-inn), the [authoring rules and the measured economy](CONTENT.md#owning-things), the [story notes](NARRATIVE.md#the-inn-at-bellwater) and [validation](VALIDATION.md#081--an-inn-of-your-own).

* Field plates run to 50, jobs to 39, places to area 40, speakers to 33 and Story pictures to 31. Stories stay at 40, outfits at ten. Append only. The next free save record is `0x1b0001`.
* `ENCOUNTERS` is full at 64 of 64. **Widen it before adding any opponent.**
* The local archive is `build/archive/Long-Road-081.tar.gz`. The private pre-update saves are in `build/device-backup`.
* Human checks remain for finding the sale board, reading the ledger at arm's length, the lid's two lanes for a young player and Fig's tune by ear.

## Earlier build · 0.80

0.80 adds [the Nightwardens](TRAVELERS_GUIDE.md#the-nightwardens). A hunt book and a trophy board at Owlhold, four ranks, the Thornwild with three quarries, a rival called Thistle, and the Thorn Court with the Briar King. Nothing earlier was removed or renumbered. See the [records](ARCHITECTURE.md#hunts-and-the-thorn-court), the [authoring rules](CONTENT.md#hunts-and-wardens), the [story notes](NARRATIVE.md#the-nightwardens-and-the-briar-king) and [validation](VALIDATION.md#080--the-nightwardens).

* Field plates run to 47, jobs to 36, places to area 38, speakers to 30 and Story pictures to 29. Stories stay at 40, outfits at ten. Append only.
* `ENCOUNTERS` is 59 of 64. Widen it before adding another crowd.
* The local archive is `build/archive/Long-Road-080.tar.gz`. The private pre-update saves are in `build/device-backup`.
* Human checks remain for reading the signs in order, the double jump at Lampwick, the gap in the king's thorns, the difficulty of both for a young player and the new music by ear.

## Earlier build · 0.79

0.79 adds [Frost](TRAVELERS_GUIDE.md#say-please-to-the-water) and [Briar Edge](TRAVELERS_GUIDE.md#briar-edge), and makes every earlier fight fairer. Foes take turns, a tap of A picks one, an early dodge always comes and a broken guard is announced. Nothing earlier was removed or renumbered. See the [records](ARCHITECTURE.md#frost-briar-edge-and-fair-turns), the [authoring rules](CONTENT.md#magic-and-briar-edge), the [story notes](NARRATIVE.md#briar-edge-and-the-first-lesson) and [validation](VALIDATION.md#079--a-fair-fight).

* Field plates run to 43, jobs to 33, places to area 36 and Story pictures to 28. Stories stay at 40, outfits at ten. Append only.
* `ENCOUNTERS` is 43 of 64.
* The local archive is `build/archive/Long-Road-079.tar.gz`. The private pre-update saves are in `build/device-backup`.
* Human checks remain for switching foes in a crowd, reading **Heavy!** and the gold line, the difficulty of Old Hedge for a young player and the sound of Frost.

## Earlier build · 0.78

0.78 adds [The Keeper Under the Water](TRAVELERS_GUIDE.md#the-keeper-under-the-water) and [the Low Crypt](TRAVELERS_GUIDE.md#the-low-crypt). Joss's ferry, a flooded choir with three puzzles, the River Warden, a choice that changes two places, and the first signed danger zone with a captain of its own. Nothing earlier was removed or renumbered. See the [records](ARCHITECTURE.md#the-drowned-choir-and-the-low-crypt), the [authoring rules](CONTENT.md#under-the-march), the [story notes](NARRATIVE.md#the-keeper-under-the-water) and [validation](VALIDATION.md#078--the-keeper-under-the-water).

* Field plates run to 39, stories to 39 (`Q_KEEPER`), jobs to 30, outfits to ten and furniture to 22. Append only.
* The local archive is `build/archive/Long-Road-078.tar.gz`. The private pre-update saves are in `build/device-backup`.
* Human checks remain for the water doors, reading a raised shield, the difficulty of Undertow for a young player and the two bells by ear.

## Earlier build · 0.77

0.77 adds [Nobody Trod on Anybody](TRAVELERS_GUIDE.md#nobody-trod-on-anybody) and fills in the wardens' road. Six pages in Ivi's book, five sets of prints to read, an otter family with three borrowed lamps, a second work board with ten jobs, two fish and Pollard's soup. Nothing earlier was removed or renumbered. See the [records](ARCHITECTURE.md#the-lamp-road), the [authoring rules](CONTENT.md#the-lamp-road), the [story notes](NARRATIVE.md#nobody-trod-on-anybody) and [validation](VALIDATION.md#077--who-lives-along-the-road).

* Field plates run to 33, stories to 38 (`Q_TRACKS`), jobs to 25 and outfits to nine. Append only.
* The slot of an untouched job now depends on which board the traveler reads. A job already taken never changes.
* Hushfins hide while the bell sounds. Any test that studies them has to wait for the bell to stop.
* The local archive is `build/archive/Long-Road-077.tar.gz`. The private pre-update saves are in `build/device-backup`.
* Human checks remain for telling old prints from new ones, the loudness of the small animals and reading the notes at arm's length.

## Earlier build · 0.76

0.76 adds [The Bell in the Water](TRAVELERS_GUIDE.md#the-bell-in-the-water). Owlhold's east doors open on the Drowned March. Three rope boards, a conversation in blinks, Sedge, Pollard and Osier's bell. Dot takes a round after dark, the pups grow and Tansy's third cup lights the ground. Nothing there can be fought. See the [records and loading](ARCHITECTURE.md#the-drowned-march), the [authoring rules](CONTENT.md#the-drowned-march), the [story notes](NARRATIVE.md#the-bell-in-the-water) and [validation](VALIDATION.md#076--the-bell-in-the-water).

* `PATCHES` is full at 26. The next resident with a quilt square needs another pair of records.
* `tools/trace.sh` now records four routes at a time. Set `JOBS=1` on a small machine.
* The local archive is `build/archive/Long-Road-076.tar.gz`. The private pre-update saves are in `build/device-backup`.
* Human checks remain for the arrows under the boats, dots and bars at arm's length, following Dot in the dark and the sound of the bell.

## Earlier build · 0.75

0.75 adds [Leave a Light On](TRAVELERS_GUIDE.md#leave-a-light-on), the road fort east of Bellbough. Two wardens, three lamp maps, a great lamp, a knitted owl and a wolf called Dumpling. Nothing there can be fought. The [title page](TRAVELERS_GUIDE.md#the-title-page) shows the chosen traveler on an overlook, with hours on each card, [a ledger](TRAVELERS_GUIDE.md#your-travels), names and [a two-step erase](TRAVELERS_GUIDE.md#erase-a-traveler) that can be undone. See the records for [the slot](ARCHITECTURE.md#the-title-page-and-a-slot), [names and the ledger](ARCHITECTURE.md#names-and-the-ledger) and [Owlhold](ARCHITECTURE.md#owlhold), the [authoring rules](CONTENT.md#owlhold), the [story notes](NARRATIVE.md#leave-a-light-on) and [validation](VALIDATION.md#075--leave-a-light-on).

* The owner asked that the game never count defeats. Keep it that way in the ledger and anywhere else.
* Older travelers get one opening guess, marked **~**. Never recalculate it once counting has begun.
* The goose on the Work page is Biscuit. The wolf is Dumpling.
* The local archive is `build/archive/Long-Road-075.tar.gz`. The private pre-update saves are in `build/device-backup`.
* Human checks remain for reading the lamp maps at arm's length, meeting Dumpling in the dark, spelling a name with the D-pad and finding the erase page only on purpose.

## Earlier build · 0.74

0.74 adds [Work at the bell](TRAVELERS_GUIDE.md#work-at-the-bell). **Y** on the Bell board opens five slips from a pool of 15 jobs. See the [records](ARCHITECTURE.md#work-slips), [authoring rules](CONTENT.md#work-slips) and [validation](VALIDATION.md#074--work-at-the-bell). `bounties` does four peaceful jobs without a weapon. `wolfpack` takes the hunt. No existing story, map or route changed. On the original Tekko the same older route runs at 51 FPS on both builds. The local archive is `build/archive/Long-Road-074.tar.gz` and the private pre-update saves are in `build/device-backup`. Human checks remain for finding the page, the pace of a goose and the wolves' warning. All 69 earlier command traces are byte-identical to the 0.73 package.

## Earlier build · 0.73

0.73 [The Second Knock](TRAVELERS_GUIDE.md#the-second-knock) begins Act IV in Bellbough. Find Tansy's slip via **Select → L2** and press **X**, or go east through Bellwater Falls and Blackroot. Joss and the two banks can come first. Follow the stamped refusal through Sedge’s live reply, report to Tansy and check the coil on a real dodge. [The story audit](NARRATIVE.md#where-the-traveler-can-go-in-087) records which questions remain open. The Drowned March is still beyond the playable boundary.

[Validated](VALIDATION.md#073--the-second-knock) on Linux, ARM simulation and the original handheld. 69 desktop replays passed including the 36-story Odyssey. The original ran `knock` from staging and `tideletter` after installation. Both verified a new traveler on reload. Gameplay averaged 44.94 and 48.20 FPS respectively. Preserve the [arch texture budget](ARCHITECTURE.md#old-roads) and [format 29 records](ARCHITECTURE.md#bellbough-and-the-return-line). Keep an eye on the two approaches with a frame above 50 ms. Human checks remain for reading the circuits, hearing the signed reply and navigating both rims unaided.

Both complete manifests, six original save files, private backup, matching pre-update snapshot and launcher checked. Temporary transfer files cleared, filesystem synced and connection closed at the idle launcher. The local release archive is `build/archive/Long-Road-073.tar.gz`. Back up new play before any future change.

## Earlier checkpoints

0.72 adds [six finds](TRAVELERS_GUIDE.md#the-last-shift) and a new art pass across eleven rooms. The storage fault route opens the soot drawer three times, with an intervening spend. Keep `barge` on the optional float and `basket` on the penniless route. Check the cat's bead, hems, bellows, the iron feathers and both signals. [Compare the rooms](JOURNEY.md#the-last-shift). The original unit passed `nightprint` through reload at 54.26 FPS in play and the installed display proof. Six original profile files match both backups. Staging was cleared and the connection closed. Recheck identity and idle state on any return.

0.72a adds [the Night Printer](TRAVELERS_GUIDE.md#a-pocketful-of-sky). Use the western shutter after either signal, even on an existing save. `nightprint` follows the unarmed wing path. `odyssey` follows the armed horn path and sets the cottage projection. `skyhome` is a separate migration run from the 0.70 trading fixture. New profile data first appears on copying the notice or entering the room. Test older builds only on their own compatible banks.

0.71 has [151 dens](VALIDATION.md#following-ivis-trails), local guide targets for secondary populations and size-aware sketch framing. The [nectar journey](VALIDATION.md#small-wings) adds three insect studies across 100 patches. [The White Stag expedition](TRAVELERS_GUIDE.md#an-ear-to-the-ground) follows the moth song to a borrowed winter, a hidden 28th plate, three new map entries and the Mosscloak. Play `listener` from a fresh traveler. `odyssey` now returns to Wick and Ivi with evidence from both the Vault and the hollow. Keep the bend camera, 62 legal snapshots and earlier owl close-up under test.

0.71a [The Grand Bestiary](TRAVELERS_GUIDE.md#ivis-field-guide) draws 24 plates and reads older sketches, bonds and story evidence. `leaves` studies the stone hound without a fight. `odyssey` finishes 33 stories and turns every page it earned. Keep the bit assignments and the four-lamp test. [The book](ARCHITECTURE.md#ivis-grand-bestiary) uses one RGB sheet. On the A23 consecutive turns reached 19.22 ms for decode and texture submission. Two alternating slots now pass the desktop proof. The same `leaves` input on 0.71 brought peak decode and submission down to 4.63 ms. See the [art pipeline](CONTENT.md#the-bestiary) and the [wildlife count](../benchmarks/desktop/0.70-wildlife.txt).

0.70 [Six Feet Trading](TRAVELERS_GUIDE.md#six-feet-trading) adds Iris and Hobb to Questions, a new personal story and the wagon desk. `merchant` brings two trout out to Three woods, supplies Gannet, collects and reopens the desk. `basket` takes the other door and helps Penny without spending. `odyssey` now places the lamp and reaches all five lines. The 0.70a fixture can go straight to the wagon. Linux, the standalone package and ARM simulation passed [0.70 validation](VALIDATION.md#070--six-feet-trading). The original Tekko ran `merchant` in 0.71a. Keep the [credit and delivery records](ARCHITECTURE.md#six-feet-trading) with their traveler.

0.70a [The Amber Caravan](TRAVELERS_GUIDE.md#the-amber-caravan) opens the Underfair. Two entrances lead to the same market. Bring Iris and Penny home to Hobb in either order of discovery. Use `amber`, `barge`, and the full `odyssey` journey. `old_heron` and `heron_rescue` in the headless executable extend the 0.69 fixture into this story. Recheck for an idle launcher before using the original handheld.

0.69 [The Vault Beneath the Watch](TRAVELERS_GUIDE.md#the-vault-beneath-the-watch) opens six chambers. Follow The Right to Refuse, A Sky to Share, then The Hour They Kept. Enter with A then Y at the sun in the great hall. `orbits` solves the two houses, loft and dial. `vesper` goes on to the three clasps, the paired bells, wing, lift and mantle. `odyssey` solves the alternate puzzle order, uses weapons, sounds the gate horn and visits the people at home. Never automate against a player's slot.

0.68.1 adds [storage and battery warnings](TRAVELERS_GUIDE.md#before-you-put-the-game-away). Full Linux suite, visibility, QEMU and package passed. The third handheld has 0.68. Never run injected storage faults on a handheld.

0.68 [Wake Me at the Barley](TRAVELERS_GUIDE.md#wake-me-at-the-barley) follows the actual supply road for 488 m in two legs. The shortcut needs Vico, the shelf gift also needs six clean bends. No fee or equipment gate. The ordinary controller route `barley` starts at the board. `odyssey` finishes all 29 and plays the box after a reload.

0.68 [road signs and map](TRAVELERS_GUIDE.md#my-flags) connect 16 junctions. `signs` walks from Brindlewick to Gannet and back, then reopens Places after a restart. Copied signs, heard leads, passing a place and actually examining it have independent effects. The first navigation checkpoint passed on Linux.

0.67 [The Right to Refuse](TRAVELERS_GUIDE.md#the-right-to-refuse) opens the four buildings in the court, including two passages between them. Tap R1 inside for Afterlight. Read under the press, free a die, hear the order and give the guest a voice in any order the mechanisms allow. The bowl and the boots are optional. Seven questions travel back to the settlements. The raised stair now opens into the Hanging Sky. Record 0x20008 in [format 29](ARCHITECTURE.md#afterlight) protects the story. Use `refusal` for the first approach, `odyssey` for the other direction and `old_sail` in the simulation for migration. The original unit passed the staged interiors and lamp run, then the installed notices and lamps traces. Human checks should cover puzzle legibility, navigation and controller timing.

Open the Bell board with Select → L2 or read it at the bell. Choose a lead to keep it and fit a walk. Q_TOR is story 27 counting from zero. Ivi's Y action also opens before an eligible sketch. Check all four patterns in `--proof-book` on an actual alpha surface. Read the [rendering notes](ARCHITECTURE.md#paper-and-light) before touching the final pass. `notices`, `lamps`, `naturalist` and `odyssey` cover the new paths. The last ends with Ivi’s gift in the cottage. Preserve spare keys 0x60010 and 0x60012.

0.66 [The Shadow Shepherd](TRAVELERS_GUIDE.md#the-shadow-shepherd) follows the molt into the birches. Start with the molt, kid or drum. A rescue opens a two-way sailback flight and a map inset. Ask Len about the call, bring a wooden sailback home, read the sixth story and return to Len. The two approaches are in `sail` and `odyssey`. Both flights and the 20,066-frame courtyard journey verified on the original A23. Check the L1 reaction window by hand.

0.65 [The Laurel Stair](TRAVELERS_GUIDE.md#two-roads-to-the-last-watch) connects two approaches to the Citadel courtyard. The high road, supply entrance, drover's path, shepherd's track and eight observations are reachable from the start. Ask Fen, Vico, Una and Bess about the evidence. The six new topics use existing contact IDs. Protect the east with [the pass record](ARCHITECTURE.md#terrain-at-the-last-watch) in format 29.

0.64 [Trace the road](TRAVELERS_GUIDE.md#my-flags) finds crossings from terrain and collision. The compass no longer needs explicit detours at Greywater or the windlass cliff. In Waypoints press L2 on a planned walk or a saved flag, then Left / Right to follow the dots and B to return without choosing. Save format stays 29. The land is unchanged in this update.

0.63.1 [Muddy paws at the door](TRAVELERS_GUIDE.md#a-room-of-your-own) gives Rowan separate knees and hocks. Reed bounds and sits up to listen. Press R1 in the cottage to arrange furniture with the floor plan, or A at the loom for fabric and windowsills. A player who left Cinder on watch now hears the distant bell at the broken egg. No new save fields. The three handheld installations above are unchanged.

0.63 [The shell that sings](ARCHITECTURE.md#wings-and-voices) connects the first three chimes to the broken shell and the chart in Singing Rill. Try taking Cinder along, sending your friend back for a rest and returning to the nest after playing the final verse. Compare the road companions, Rime's wings and the [tower entrance](shots/watchGate-pair.png) on kite, lamp, adventure and score. No new save fields.

0.62 [Four feet off the ground](ARCHITECTURE.md#hoof-placement-and-combat-poses) changes the shared quadruped rig. Ride from the eighth gate to the falls, find the reed fawn, jump on a slope and parry the stone hound. Check `tests/footwork.c` for stance drift, slope contact and settling after a jump. Capture `corral` and `quarry` with `tools/castbook.py`. No change to saves, attack reach or profile ownership.

0.61.1 [What did the bird carry?](TRAVELERS_GUIDE.md#the-eighth-window) fixes the chalkboard, rubbing, glass, cupboard, rooftop, hawk's map tube and potter's plan. Replay lark and odyssey for the two clue orders, wedding for the locked hawk first and kettle for the kiln. Save format 29 is unchanged.

0.61 [A coat of your own](TRAVELERS_GUIDE.md#the-cottage-wardrobe) shares two pages of choices between the creator, new cottage wardrobe and loom. Appearance stays inside format 29. Verify `coatHook`, `closetOutfit` and `kettleThread` on `odyssey`. Compare faces, walking, handholds and a full swing with `tools/castbook.py` and [paired recordings](BUILD.md). Use **Start → Settings → Up → A** to switch camera. An older build may say *Shoulder*.

0.60 [A House with Legs](TRAVELERS_GUIDE.md#a-house-with-legs) adds the west kiln, kettle crabs, a ceramic lamp, a personal story and three conversations about the ferry family. The eighth sketch, quest, layout and window use [format 29](ARCHITECTURE.md#a-house-with-legs). Use `kettle` from a fresh slot and `odyssey` for the opposite discovery order after tea. Preserve earlier flags under the kiln. Check the full roof at the school as well as the camera near the boat. The sheltered spot is for the crabs. There is no overnight shelter for the traveler there.

* **World.** The FIELD spans about 757 × 1,010 m across four connected surveys. The [survey notes](CONTENT.md) cover roads, bridge heights and IDs. The [salt reach](ARCHITECTURE.md#the-salt-reach) shares the pool of 36 near pages with all three other sheets. Use `make check-map` for the mounted routing sample, `flags` for an ordinary trip south and `flagarch` in the simulation to check a return from a separate landscape.
* **Persistence.** Read formats 1–29. Preserve the migration fixtures, deliberate unknown-record protections and disposable failures. Compare the [conversation book](CONTENT.md#conversation-book), [personal map](ARCHITECTURE.md#personal-waypoints) and [cottage records](ARCHITECTURE.md#cottage-layout) before appending keys. A gift can arrive before or after the deed. Never conflate a copy in the cottage with Fox's original drawing.
* **Performance.** The barn is a repeatable high-cost view. Compare Pasture frames 3663–4201 and the outdoor sequences in Decorator. Recheck the horizon on the way out of each room. Element indices belong to interiors. Keep the full-view test, `mask f` at startup and precomputed ground paints. See [previous releases](FIELD_NOTES.md), [builds](BUILD.md) and [measurements](VALIDATION.md).
* **Verification.** Add command routes to `tests/routes.txt` and check their reloaded profiles in `src/platform/replay.c`. Run `./build.sh test`, `./build.sh check-routes`, `./build.sh check-visibility`, `./build.sh emulate` and `./build.sh package`. QEMU executes the ARM simulation and mixer. Verify the actual GLES2 build on an idle, identified handheld with disposable saves.

The [traveler's guide](TRAVELERS_GUIDE.md) covers the 36 quests, controls and unlocks. These replay names are also the inputs for `python3 tools/tour.py --route NAME --out build/NAME`.

| Where to resume | Route or tool |
|---|---|
| Walk down the cut via the high windlass, return by Wickwood and the barley fields | bellcut |
| Watchtower first, before Talla or Orrin, then back to the nest | beforebell |
| Gannet Farm, loose sheep, Len and the next morning’s climb | pasture |
| Walk with Mallow from the reeds, stop midway, open the hawk and tell Jory | wedding |
| Follow the ford to school, find the barge, finish the puzzle, send a parcel and walk home | lark |
| Check a walking person and the view through the cedars | visitors |
| Start at Marn, ask Pip, return at seven, choose a duck and come back for another meal | social |
| Take the southern post, turn back, come home and try again | line |
| Place a flag at the Watch, enter one gate, leave through the other, carry the clues to Saltwake, walk back to the bell | watch |
| Take a flag to the coast, save and walk home | flags |
| Join a fire-tern at the salt steps, then have tea | tern |
| Adopt Reed, make a moth, move a chair and visit Orrin | decorator |
| Sketch a kettle crab, shape a pot, pass on the shells and visit Ivi | kettle |
| Rescue a kid without equipment, miss and catch a gust, fly twice and mark a perch | sail |
| Walk east from a new file, learn Afterlight, try a wrong die, save and open the hall | refusal |
| Read a note at the bell, route to the pass and confirm two leads | notices |
| All four patterns, directions, one drawing, hanging and reload | lamps |
| Unarmed Watch, first stair, climb both houses, loft, seals, Vesper, bells, signal and lift | orbits, vesper |
| Bring the carter's family home, both routes and weight solutions | amber, barge |
| Rescue, sell, invest, deliver two orders, collect and ride | merchant |
| Visit Len and give Penny a bed after a barge-first rescue | basket |
| Take three star pictures without a weapon or a cottage | nightprint |
| Read Tansy's slip, fix the glass first, cross the bridge, ask about supper and bring the reply back | knock |
| Follow Joss before meeting Orrin, repair the reeds, walk both rims, leave and return for the blue cup | tideletter |
| Pass a sleeping wolf, light three roads, read the log, blink goodnight and tell Brock | owlhold |
| Play 45 stories, free Vesper with weapons, run a trading company, light the cottage rafters, wake the great lamp, name the bell, find the lamps and let the bell stay | odyssey |
| Pay Joss a tale, three puzzles, a practice bout, ask Sedge and Jory, send the bell home | keeper |
| Let the bell stay, then three jobs in and under the March, paid at Owlhold | riverjobs |
| The low crypt with a sword, every foe, both chests, Undertow and the short way back | lowcrypt |
| Learn Frost, cross both rows of ice, every foe at Briar Edge, both finds, Old Hedge and the Bramble step | briar |
| Read five sets of prints, meet the otters, fill six pages, catch both March fish, cook Bell soup and become a Junior Nightwarden | footprints |
| Four jobs from the board at Owlhold, Kevin walked home, two ash wolves scared off, paid at both boards | wardens |
| The March from an empty slot, every sight, three stairs, the slate, the bell, the cup and one round with Dot | march |
| Carry Len's request through all eight arch crossings and return to Reed | detour |
| Walk from Gannet to Veil, launch the paper boats, earn a cottage and feed Reed | homestead |
| Follow the needle from a new game through Fox's reply, restart and walk home | postmark |
| Enter either way, pilot the lock, reload, irrigate or fish | mill, school |
| Any-order evidence, three Toll House sights, both cart trips and Tippet's market | unmarked |
| All blooms used up, dawn with Marn, Len's lamp across two restarts | secondchance |
| Resident routines, the People page, afternoon trout in rain, dusk and a new sunrise | livingday |
| One simulated hour, repeated inn visits and restarts, cache and process memory | `./build.sh endurance` |
| Wick's Leafwing across the valley, save over water | ridge |
| Fast travel on Rowan, reversal, mounted leap, shot across cells and high Kestrel landing | crossing |
| Full eastern road, hill, western return and permanent map entries | longroad |
| Brindlewick, track, road hound, guardian, hatchling choice and cottage | adventure |
| Village economy, cooking, pets and garden | market, village, lamp |
| Hush Below seals, archive and four notes | hunt, score |
| Gannet Farm, the Meridian, Willowwood, calls, Tor and two reloads | naturalist |
| Four field sketches, Windmere courier, Rowan and both arches | wild, ride, roads |
| Bellwater, Counting House, White Spine and the first fire | river, snow, kite |
| High Watch, timed rematch, training poses and Sunwheel | spar, tools/moves.py |
| Sunmarks, first person and three Tin Parade challenges | inscribe, visor, parade |
| Bell maul, road vanes, Sunstring and Starweave | foundry, trail, weave |
| First sixteen residents, two stories each, Patchwork coat | quilt, visitors, tools/lines.py, tools/looks.py |
| Blackroot, four boughs, the second fire and Wick's miniature | forest, tools/branches.py |
| Wind lilies, safe continuation in flight and Fox's two replies | glide |
| Upgraded Sunsteel, aerial cut, guard budget and recoil | kestrel, tools/footwork.py swoop, tests/poses.c |

For a repeatable Linux frame-time run use `CPU_LIST=0,2 SYNC_GPU=1 ROUTE=longroad WIDTHS=480 ./build.sh benchmark` with an appropriate host CPU list. Separate play, menus and transitions. Benchmark logs and private profiles stay in build/. Save representative measurements in benchmarks/desktop.

## Next

The owner has asked for the whole existing game to be made as good as it can be before anything new is opened. The [refinement pass](ROADMAP.md#the-refinement-pass) holds the order of work and the [audit](AUDIT.md) holds the findings. The Age of Dawn starts with [0.998](ROADMAP.md#the-road-to-10) and not before.

1. **Fix what the audit has found**, most serious first. Add a check for each defect that would have caught it.
2. **Play every act as somebody new**, without the recorded routes. Then again peacefully, for the fighting, off the road, as a collector, as a trader, after a long break and as somebody who never does the expected thing.
3. **Put meat on the bones.** King's Rest and most of the bosses are done in 0.91, and the later towns, woods and interiors in 0.92. Valley trees, Saltwake and eight small creatures followed in 0.93. The older rooms were looked at and hold up well.
4. **Balance gear, difficulty and money** from measurements.
5. **Read every page at handheld size**, then check the whole game again and write the playtest guide.

Start older-save tests from `tests/fixtures/odyssey-086.hex`, and from `tests/fixtures/hill-087.hex` for a second journey with all eight lights.

The merchant, naturalist and returning traveler journeys in [A living kingdom](ROADMAP.md#a-living-kingdom) are in. Keep both signals, Watch, Vault, Underfair, Bellbough, Owlhold, the March, the lamp road, the choir, the crypt, Briar Edge, the Thornwild, the Thorn Court, the inn, Emberfall, Hushwater, the Glass Coast, King's Rest and the last meeting in regression. Keep the farmer, miner, peaceful trader and angler paths alongside the campaign.

Compare the same camera paths and distinguish large subjects from ambient life. Teach every new spell school through an environmental problem, as Frost does. See [The Age of Shadows](ROADMAP.md#from-the-watch-to-a-new-dawn). Check both Vault signals, guard and Afterlight timing, the Bell board, market, both ways home, display ink and battery notice with the physical controls. Recheck identity, activity, power, storage and matched backups each time.
