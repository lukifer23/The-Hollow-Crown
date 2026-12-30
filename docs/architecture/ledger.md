# The Adventurer’s Ledger

See [the second survey](chapters.md) for changes to story stages, branches, timing, remaining gaps and who follows them.

## Reading the meeting

[1.100 readings](../../benchmarks/desktop/1.100-ledger.json.gz) · [Menu and sound](../../benchmarks/desktop/1.100-sound.json.gz) · [Two outcomes](../gallery/by-hand.md)

Start with [By Hand](../../tests/table.c) and Meeting. A recording can miss an optional line, and the same heading can cover several speakers. The journal depends on delivery as well as departure. Check it before and after calling on Quill and when coming back to Nod. The count reuses the six votes. Its open and confirm flags, like the gesture of rising, are transient. Test the next interaction after closing the page.

## Stories and slips

[Compiled ledger](../../benchmarks/desktop/1.102-ledger.json.gz) · [Readings by ID](../../tools/stories.tsv) · [Four outings](../gallery/errands.md)

Each entry in `chapters.records` keeps a reading alongside its recorded stages and first finish. Match both ID and title before joining. A decision to keep or revise is an editorial judgment. The revisit column names an order, interruption or other condition worth checking. Look for a separate route or test before counting it as exercised. A story can reach a conclusion without a TALK page.

The job table includes the actual task method, weapon requirement, progress mask, first goal and reply. A two-bit mask can mean two sketches, two Crypt enemies or a particular pair of wolves. Read it with the assignment ID. The one-bit challenges use the same slot. [Job and ledger checks](../../tests/ledgercheck.py) reject a conflicting title, missing review or stale join.

## The speaker and the page

In the [1.101 ledger](../../benchmarks/desktop/1.101-ledger.json.gz), a reading joins the active heading and line to the place and moment a page appeared. Keep its index. Look up that index in `readings.changes` for the stories that advanced on **that tick**. More than one can advance together. A nearby line can belong to an entirely different conversation. [The reader](../../tools/ledger.py) takes the difference from [the same stage tracker](../../tools/storygraph.py) that builds the routes.

Use `prompts` and `after_use` with the page names under `presentation` before inferring that a site has no answer. It may open the counter, casebook or hearing. The counts describe routes we ran. A heading may name a seat, the clerk or an object. For a line with two voices check the script, the speaker's span and the [motion](../gallery/voices.md). Use `readings.echoes` to compare exact repeats and overlapping seven-word passages across headings. A repeated warning or receipt may be exactly what the player needs.

## Working hours

[1.99 survey](../../benchmarks/desktop/1.99-ledger.json.gz) · [Counter and cart comparisons](../gallery/neighbors.md)

* Read `tables.rounds` by site. The resident array has 26 slots. Twelve use ordinary timed routes. Maud uses a separate neighbor instance. Pip and Marn have alternatives for wet suppers. The ordinary and alternate plans together contain 387 intervals in `tables.hours`. The [compiler](../../tools/routines.py) supplies both the [simulation](../../src/game/routines.c) and [reader](../../tools/ledger.c). Check [joins and gaps](../../tests/ledgercheck.py) as well as a real walk. An itinerary does not tell you whether someone paused to speak.
* `neighbors.sites` joins 156 book entries to 148 interaction sites. Four sites have multiple entries, including the six judges and the nursery. `pages` indexes headings and lines under `readings.text` at that site. Read them in context through `readings.walks`. A shared site cannot attribute a line to a particular speaker by itself.
* Nine sites have use but no recorded TALK page on these routes. Check other pages and story states for Brim, Madder, Pop, Nibble, Fudge, the small clouds, Venn, Veska and Jemima. `neighbors.connections` links a selection of related favors and witnesses to their test owners. Continue that reading in III.c and III.e.

## Streets and signs

[1.98 survey](../../benchmarks/desktop/1.98-ledger.json.gz) · [Street index](../../benchmarks/desktop/1.98-streets.csv.gz) · [Pictures](../gallery/streets.md) · [Review by area](../../tools/rooms.tsv)

* The three review passes now have notes for all 160 area IDs. Keep the 61 for IV.c, 58 for V.h and 41 for IX.d distinct from buildings or unique trips. The street index joins 223 chosen frames to local minutes, controller digests and the decoded RGB hashes in both releases. The [separate shop trip](../../tests/streetview.py) runs from the end of Odyssey.
* For 66 structures in the surveyed groups, `fronts` pairs 21 with actual thresholds. Eight are scenery, one has an outdoor service and 36 are submerged. A house turning upside down is still one house. In Saltwake and Hushwater the scenery in place of a door uses the same classification as the survey. Check `door` against its building in both directions. These groups only cover the sampled building sets.
* Keep the 48 waymarks separate from the 81 landmarks. The 44 arms on 16 posts may point more than once to a destination. `directions` maps destinations back to their signs. The checks reject a missing arm, repeated target, unknown destination and a real entrance mislabeled as scenery.
* The Making Shed note about rising refers to clearing the view. The corrected camera lifts the eye slightly and orbits sideways. Only Osier retains the higher aim. The landing and departure tests include waiting, skipping, looking back and walking clear. [The first attempt and the correction](../archive/releases/1.98.md#a-way-back).

## Chambers and crossings

[1.97 survey](../../benchmarks/desktop/1.97-ledger.json.gz) · [Review by area](../../tools/rooms.tsv) · [Linked chambers](../../tools/underways.tsv) · [Pictures](../gallery/beneath.md) · [Checks](../../tests/ledgercheck.py)

* The new shoe journey accounts for one additional directed pair. The 404 pairs include travel and other changes of area. For a physical approach, start with `stairways`, which keys observed actions by origin, destination and site. It records 307 distinct actions. An opposite edge elsewhere in the game does not by itself establish a return.
* For 160 actions there is a return on the same journey, possibly across Continue. Of 147 actions touching V.h, 69 have that evidence. Check the samples. A move back between areas need not use the same door. Separate a shortcut, deliberate one-way passage, retreat or untested return before filing a defect. Track unpaired exits in VIII.e and XI.a.
* The [picture index](../../benchmarks/desktop/1.97-underways.csv.gz) joins 326 frames to controller digests, local time and RGB hashes. The two Crypt walks share a beginning. Review the approach, puzzle and return separately. The [room notes](../../tools/rooms.tsv) distinguish the seven changed rooms from 51 sampled rooms. Keep experience, hearing and small-screen clarity open for physical and voluntary review.

## On both sides of a door

[1.96 survey](../../benchmarks/desktop/1.96-ledger.json.gz) · [Reproduction](../../tests/ledgercheck.py) · [Room index](../gallery/doors.md#room-index) · [Dispositions](../../tools/rooms.tsv)

* The compiled door table names the entrance, exit, host and return conversation where present. Join each row by index to `thresholds`. Its counts require the relevant site to have been used on the actual crossing. A bell or a room entered from a different door cannot stand in. Look for `direct` to see the entry and the next exit on one recorded journey. `continued` allows a load in the same room between them. A route change, a new character or a relocation breaks the pair. `reverse_direct` and `reverse_continued` begin on the inside. Each example names the journey and both tick positions. These categories can overlap.
* Nine street buildings and three at the lake match one approach each by position. The 36 exposed upper floors above the drowned streets are scenery. These are the three building arrays. Review individually drawn buildings in IX.d. `tables.floors` samples static collision at radius 0.32 on a half-unit grid, x varying first. A matching `same_floor` entry prompts comparison of lighting, use and dressing. A different mask does not prove that a room feels different.
* Each area has an owner and a review status. `story_targets` records possible shared targets. `first_reading` points to a journey, tick, speaker and text. These are evidence of visits and relationships. Establish prerequisites in the actual stage code. In `chapters.records` each story remains open for a reading in context. Eight go to III.c, 85 to IV.d.
* For the [picture index](../../benchmarks/desktop/1.96-rooms.csv.gz) use the named recording, verify its digest and request the given frame with `--snap`. Compare the uncompressed 640 × 480 RGB bytes, row by row. The frame index and simulation tick are different units. The [gallery](../gallery/doors.md) links the exact comparison scenes and reduced contact sheets. Reproduce the controls and individual shots before inferring a change from a thumbnail.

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

## A way out and another blow

Open the [1.86 Ledger](../../benchmarks/desktop/1.86-ledger.json.gz) with gzip and JSON. See the [release review](../archive/releases/1.86.md) for the tests of timing and the [pictures](../gallery/whorl.md) for the two warnings that led us back to the camera.

### Passages

For each area look under `visits[area]["passages"]`. A witness gives the journey, previous area, tick in, tick out and following area. With `out_and_back` the previous and following areas are the same. With `through` they're different. A room may offer both. `revisit` gives the journey, departure and return ticks. A suffix `_continued` counts only across a verified Continue in the same room. The [reader](../../tools/ledger.py) breaks the chain for an unverified load, another traveler or another recording.

* 129 areas have an example of entry through exit without a load. Another 31 have one across a checked Continue. This includes [the Counting House](../../tests/counting.c), where River goes in at tick 3,855 and out at 5,220, both by area 8. The original journey pressed the right buttons but didn't check what came back. Now it compares the traveler at the far side of that save.
* 103 areas have a separate example of departure and return. A route can finish at home without showing a second visit to every bedroom. Neither the underground flag nor the number of exits counts dungeons. An encounter area can be an open field.
* Follow `crossings` for individual transitions and `access` for actions. Seeing a way out in one state says nothing by itself about a locked shortcut in another.

### Follow a reward

[The four chains and their owners](rewards.md) · [1.105 inventory](../../benchmarks/desktop/1.105-ledger.json.gz) · [XP and practice](../../benchmarks/desktop/1.105-gains.tsv.gz). Join the three steps of each rare arm by site ID. Older first-site columns used prop numbers. Use the new fields when following an arm from its board to its final hiding place.

### At the first call

[1.104 opening survey](blows.md) · [All placements](../../benchmarks/desktop/1.104-reach.csv.gz) · [Scripted timings](../../benchmarks/desktop/1.104-crypt.csv.gz). The 176 journey streams in the latest pressure table include the newer streets and jobs. Keep the earlier counts below with their original workload.

### Warnings

Read `pressure[journey]` alongside `tables.encounters`. Each row gives the encounter ID, first tick, warning ticks, final beats, ticks with another or no framed opponent, shield ticks and dodge ticks in a recorded interval. These are [observations before input](../../tests/pilot.c) in Play with a hostile warning outside the refuge. A long warning may span several intervals. Two attackers can both count the same tick. Framing here is the game's choice of opponent. Test the lens separately to find out what's actually in view.

* Of 170 input journeys, 79 have warnings. Across repeated openings there are 69,064 opponent ticks, 1,572 away from the framed opponent. On Briar, the Gloamcap at ID 42 has 60 of 144 ticks away from focus in the interval beginning at 41,114. On Turnbell the ram has 19 of 19 at 1,830. Look at those frames before assuming a player saw a blow coming.
* This samples 102 of 152 placements and 48 of 61 families. It misses the Old cord, the Spout, Wattle and ten kinds from High Tide through the Dark Bit. The cord doesn't attack. Compare the [Spout](../../tests/hollow.c), [Tooth Gate](../../tests/watchchecks.c) and [Plug](../../tests/sea.c) checks for other resolutions. The [first attack test](../../tests/feel.c) can set up an opponent directly. None of those fixtures establishes a continuous win against every placement.

### After the captain

The [1.93 run](../../benchmarks/desktop/1.93-ledger.json.gz) records 69,168 warning ticks in 79 of the 170 input journeys. As before, 1,572 are away from the framed target. Warnings still cover 102 of 152 placements and 48 of 61 families. Keep those denominators separate from the [21 continuations](../archive/releases/1.93.md#six-ways-through-the-crypt) and the earlier targeted cases. The new [edge check](../../src/render/combat.c) also follows missiles in flight. Enemy preparation counts alone cannot detect a gap after release.

### Places to try

| Journey | Watch for | Check again on the other side |
|---|---|---|
| Adventure, Foundry, Vesper | Cradle Hall, the High Watch and the Noon Cage use different rules for a lone opponent, a group and a shadow. | Leave the Watch, try the [Vault](../guide/mountain.md#the-vault-beneath-the-watch) and take the earlier road home. |
| Low Crypt, Briar, Thorncourt | The line at the refuge, the edge of the hedge, the cords at court. | Retreat with a shot in flight. Change target. Check both resolutions and the return through the thorns. |
| Emberfall, Underdeep, Glasscoast, Kingsrest, Meeting | Heat, light, reflections, armor and winter change how close you want to stand. | Re-enter after a mechanism, find the shortcut and check what's still open. Compare the two preparations in the [forge](../guide/practice.md). |
| River, Millrace, Hammer | A checked Continue indoors, a water puzzle and three rounds on the practice floor. | Stop mid-round. Take the table instead. A freed tooth and the final reward can each count only once. |
| Odyssey, Turnbell | An older traveler with multiple ways through. A ram charging from outside the frame. | Try the safe road. Preserve flight, the Ashen settlements and the choice to stop after breakfast. |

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
