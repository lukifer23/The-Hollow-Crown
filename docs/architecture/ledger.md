# The Adventurer’s Ledger

See [the second survey](chapters.md) for changes to story stages, branches, timing, remaining gaps and who follows them.

## Reading the map

A house can have a door, a room, a bell and a story. Counting all four as destinations makes it impossible to see which one a traveler can’t find. Use the [1.76 survey](../../benchmarks/desktop/1.76-ledger.json.gz) as a baseline. With the build environment set, `make ledger` produces a fresh `build/ledger.json.gz`. Compare by table and ID. The program on the handheld never loads this file.

* [ledger.c](../../tools/ledger.c) links the game tables. IDs are strings in these rows, sometimes one-based or sparse. Use the pair of identifiers for a stall row, trade specialty or workshop offer. Zero and empty fields have local meanings. The pack, for example, is in display order.
* [trace](../../tools/trace.sh) binds every recording, point list and the visit stream to their producer. [pilot](../../tests/pilot.c) observes only synthetic inputs. [observe](../../tests/observe.c) records the site that actually received the command. A prompt, pressing A, dispatch, opening a conversation, earning something and a durable write describe different events.
* [ledger.py](../../tools/ledger.py) joins these with the same connected samples used in [reach](../../tests/reach.c) and [coast](../../tests/coast.c). [Checks](../../tests/ledgercheck.py) also reject damaged inputs. In release qualification the native checks supply their own grids. The independent ARM and sanitizer journeys still run.

## What the roads show at 1.76

All 160 area IDs appear in ordinary play with a departure. The combined graph reaches each from Hearthvale and back, with 401 observed directed connections. Its 86 areas with just one recorded way out include 83 with the same single neighbor on entry. A shop may be a perfectly good leaf. Check the actual doors before calling one a trap. A crossing gives origin, destination, count and the first example by route, ending tick, site (or −1) and pages before and after. These journeys can depend on different unlocks or decisions.

* Use `areas` for local groups of sites, people, encounters, landmarks and services. The 35 bells and 81 landmarks already point into the site list. The Kite Sea has no fixed sites. Topsy and its inverted state have separate area IDs. The 175 sampled layouts also include changes to the same ground. Keep variant and sample count together. Water, movement modes, small objects and special conditions preclude converting this to land area.
* `visits` sums actual step displacement in game units during uninterrupted play in one area. Steps over half a unit are excluded. Riding and gliding are separate from the remaining movement, which includes small corrections and swimming. The Glass Coast has 25 sites and about 6,375 units of this latter movement across 19 recordings. A heavily repeated approach increases this number. It says little about a first walk.
* `access` assigns one strongest observation per site. Of 1,592 sites, 1,391 had a command dispatched, 174 more had a standard approach sample and 22 more had a conditional one. Four rely on outlying terrain checks (148, 500, 839 and 990). The housemate at 992 moves with the player and has [a walking test](../../tests/together.c). Check `stands`, `alternate` and `outer` before diagnosing an absent prompt. The linked light on the Glass Coast needs the linked state at either tide.
* All 37 occasions when a displayed target and dispatch differed had L1 held. Thirty were at the rain tub, six at the valve and one beside the old cart. In each case no site got the command. [Field magic and combat](../../src/game/loop.c) can take priority. No recorded A selected a *different* site. The catalogue cannot establish whether the player meant to cast.
* The 156 people rows have 148 distinct home sites. Six judges share site 845. The home site alone cannot identify the speaker, prove attendance or place a visitor on shift. The 181 wildlife placements, eight animal definitions, seven flyers, four pets and two other companions have different scopes. Cinder appears in more than one. Likewise the 152 encounter entries cover 61 kinds. Compare timing and traits before treating variants as distinct opponents.

## Following a possession

`supply` links sources and uses. Sky glass (pack 5) has four gathering points and a market price. It competes between Shale’s spectacles (job 40), workshop improvements, two pieces of furniture, a repair and a club project. Gourds (crop 2) go into compost, dishes 4 and 10 and request 58. The choice to sell matters even when no story is selected. Use the [equipment reference](../roadmap/equipment.md) alongside skills, hands, grips, limbs, techniques, inscriptions and the four named weapon finds. Damage alone ignores range, release, charge, guard and recovery.

`holdings` follows 22 groups. A change is observed between boundaries such as actions, menus or save requests. A transfer and immediate use between observations can cancel. `held_at_continue` gives the first example of a changed value still present at an explicitly checked Continue. At these 4,028 checkpoints the recorder compares the tracked possessions against the departing character. An empty example does not imply a loss. The 170 recordings share openings. The additional visor replay derives from them.

| Evidence in these controller journeys | Gained | Changed and still held at checked Continue |
|---|---:|---:|
| Pack items | 10 of 10 | 8 |
| Skills | 6 of 6 | 6 |
| Field spells | 3 of 3 | 3 |
| Pet tricks | 9 of 9 | 9 |
| Job identities | 12 of 60 | 12 |
| Businesses | 3 of 8 | 2 |
| Crops | 2 of 7 | 2 |
| Recipes | 1 of 10 | 0 |
| Furnishings | 19 of 36 | 19 |

## Decisions from this pass

* **I.a, corrected.** The sunroom, loft and return from the workings needed controller coverage. The sunroom is the shortest ordinary play sample at 224 ticks. Look for the brass telescope, water and revisit the pots, then return home with the same guest. Check the ordinary view separately from grid reach.
* **I.b, corrected.** A near-full barrow could consume a plant while keeping only part of its yield. Picking now requires room for the entire harvest. Selling, making compost, learning the plant’s preference and collecting after a reload have distinct checks. The stall shows the cost or the missing ingredient. See [trades](../../tests/trades.c).
* **Open for I.c, IV and VII.** Mabel, Cobb, Quoits, Bodge, Mr. So-and-So, Rusty, Fizz and Sleet lack direct dispatch at their registered sites in the recorded set. Check who runs the interaction, including shared stages and events, before assuming a missed character. Look at the bakery, Knock-Knock House and Chocolate Tap from the street. Each has one very short recorded visit.
* **Open for I.d, V and VI.** Fill in hand-offs, quest rewards, consumables, work and home services alongside the table links. Check the four special finds against regular weapons after a real return, compare competing uses of shared ingredients and follow a cooked meal and an investment to a later benefit. Separate [isolated job checks](../../tests/jobs.c) from sustained play. These counts alone cannot tell us what is overpowered, enjoyable or hard to learn.
