[Current page](../../ARCHITECTURE.md) · [Contents](README.md) · [Previous](wardrobe.md) · [Next](shelf.md)

> Historical record through 1.33. Consult the [current guidance](../../ARCHITECTURE.md) before acting on it.

<!-- retained text begins -->
## Pretty things and the world map

[finery.c](../../../src/game/finery.c) is the list, the prices and who can wear what. [farmap.c](../../../src/game/farmap.c) is the world map and the side notices.

| Key | Stored facts |
|---|---|
| `0x200003` | Sixteen bits, one for each thing bought. Append only. |
| `0x210001` | What's on. Five places of six bits, each holding an item number counted from one. Everything worn must be owned and in its own place. |
| `0x210002` | The area the needle is following, counted from one. It cannot sit beside a flag, a place or a work slip. |

`dawnAgain` carries the first two.

**`farState` stores nothing.** A place has been visited if its own history says so, or if somewhere beyond it does. It's reachable if the story allows the door. Add a new region to `farStops` with the stop its road comes from, then to `steppedIn`, `wayOpen` and `farStopOf`.

**`areaWay` is the only route finder for the map.** It uses `wardensWay` and `roadTo`, which return the next door. `check70` opens every one of those doors and walks all 702 pairs, so a region without a road back fails the test.

**`spots.c` lists what's on a local map.** `spotList` returns the sites standing in an area, ways out first, with the names from `sites`. `siteStands` is the same test the **A** prompt uses, so a new site appears on its map without any extra work. `wayTo` works out where a door leads from the route finder. `SITE_PIN` points the needle at one site anywhere. It's never saved. A save keeps the area instead, so site numbers can still change.

**`journeysEnd` finds where a story carries on.** It asks `questStep` for the next step, goes through that door in its head and asks again. The world map's star and the journal's green line use it. `check74` compares every story's answer with a walk through the real doors.

**Side notices** are numbered from `QUEST_COUNT` in the same list as the stories. `sideOpen` and `sideDone` read existing facts. A new optional adventure needs a line in each.

**Checks live in one table.** `checks` in `tests/adventure.c` is the whole list, `unit` runs all of it and `adventure DIR groups` prints how many there are. Release scripts must ask, not keep a copy.

## Paper and light

The Bell board and the journal use one list of unconfirmed adventures. The first 15 pages are always in the book. For each of the remaining stories, `discoveredPages` derives evidence from existing game state. Opening the board never alters a save. Choosing a lead adds a bit to the relevant format 29 word starting at `0x40011` only if the traveler needs a page. Save just the bits still awaiting evidence. Keep each personal map flag in its own record. A fitted journey bounds the actual walking path in the atlas and can pass its bends on to Trace.

Tor's page uses an existing hillside sketch for discovery and the lamp in the window for completion. Both survive a return from an older release. The conversation at Ivi's earns the paper tree. The room stores only placements. Furniture ID 17 starts at key `0x60013`, leaving the previous unknown-key fixtures intact. A placement without its required conversation is invalid.

The material alpha channel identifies emissive geometry during the scene pass. The final image belongs to an opaque handheld display. Discard that material flag when resolving to the window. For translucent interface pixels mix RGB by source coverage but combine alpha with factors ONE and ONE_MINUS_SRC_ALPHA. Applying the RGB factors to alpha twice punched holes in the result. An opaque desktop window can hide this bug. `--proof-book` asks SDL for eight alpha bits, verifies the prints against the page data, then draws the four lamps through the normal frame path and tests both the silhouettes and their opacity. Keep the original CPU and rendered tests together.

## Two journeys down the Ox road

The 488.27 m line has a checkpoint at 188.91 m. Both runs use FIELD collision, surface, view, streaming and fixed steps. Axle pitch and roll come from opposite ground samples. The moving assembly uses the traveler's position. Each stationary stand owns its own collider. While aboard, the safe position stays at the boarding point. Stops bank the bells from that leg. Retreat cancels only its unbanked notes. X at an end stand after Vico's thanks advances village time by 45 minutes and enters the other end on foot.

Format 29 record `0x20009` keeps stage 1–4 in the low byte and six clean turns above it. A new lead has no cart record until a visit. The first three notes are legal at the birches and the last three at Gannet. The shelf placement for furniture ID 18 starts at `0x60015`, keeping `0x60014` protected. Vico's topic uses slot 7. No extra reward flag is needed. The 0.68 x86_64 build uses 728 bytes for Save and 10,328 for Game. Both 29-story Odyssey banks use 920 bytes. The writer bounds all 167 possible pairs at 1,432 bytes, leaving 333 pairs within the current 4,096-byte limit.

## The six rooms below the Watch

The great hall stair opens after the local refusal. Vault arrivals pair room IDs 23–28 with actual entry sites and offsets. Two side houses connect the central wheel to the post loft. Use the ladder once from below to open the passage by the boots. Use the well lift once to open a door in the courtyard. Outside navigation still reaches the same field coordinates. Quest ID 29 begins on the refusal, 30 on the fifth fire.

* **GPU residency.** `chambers.c` keeps nine original or frequently visited spaces pinned (2,192 KiB here). Four reusable slots serve everything deeper, including the school and older complexes. Reuse an indexed buffer only where it saves bytes. A miss builds on the context thread at a transition. Each unpinned room has a 704 KiB ceiling and the four slots share 2 MiB. Count vertices and indices together. The GLES geometry envelope including the field is 14,735 KiB. Moving between rooms never closes over pointers into a previous slot. Solved mechanisms and actors draw separately. This is synchronous, measured in the seven `room_*` CSV columns.
* **Format 29.** `0x2000a` owns sky evidence, five fires, optional cat clasp, ladder and four three-bit detents at shifts 16, 19, 22 and 25. Reject detents beyond the two rails, either house's work without a visit, a letter before its clasp or a fifth fire without four answered fires and the correct dial. `0x2000b` holds a two-bit count of released locks and eight facts. Require the fifth fire before the heron, all locks before the well, both memories before the joint hearing and at most one signal afterwards. Evidence unlocks the mantle. The wheel, guardian and conversations share those facts. Unknown bits protect future data.
* **Recovery.** A shadow, live coal, held buttons, beams, damage to a closed clasp and time spent at the two bells are transient. A live heron encounter saves a safe entry behind the line. Defeat restores health at that entry. A normal reload retains saved health. Resolved locks survive both. Walking away and trying the other route never costs a permanent item.
* **Combat.** Only the open clasp accepts ordinary attacks. A single returning ray at the current sign releases one clasp. Keep the guide, ray width, shadow cast gate and guard check in agreement. Fan and tide vary by stage and difficulty. On the third release the wing settles. Companion hits cannot spend the last spring. `M_ECLIPSE` follows the active zone, with `M_SKYWORKS` behind the line. The gate horn has a separate three-note counter in the fixed mixer.

## The Underfair

Both the West Weighhouse and the barge hatch load area 29, a 28 × 34 m indoor market on the four-slot room cache. The apron, counters, pennants and great moth window share a static mesh. Each side of the span rotates around its own axis over 105 ticks. Freight, scales and the water surface are drawn separately. The shoulder camera passes over a counter and hides an intervening load. The traveler still collides with the stall. Entering from the west opens the west shortcut. The road can always be reached by the south stair.

* `Save.amber` owns physical evidence, two six-bit freight masks, the deployed span, introductions, the escort, the rule and the homecoming. The market writes optional format 29 tag `0x2000c`. The masks cannot share a load. The crossing must agree with both weight and hook constraints. Restoring a solved crossing skips its animation. Movement keeps both feet on dry ground while it lowers.
* The hand load, motion and following distance are transient. A loose bundle is always represented at its source in the saved state. An unfinished escort resumes on the far bank. The traveler keeps the dry lamp and can follow the needle back to Penny. After the crossing both travelers start by the exit. After leaving, the resident, beetle and prompts use the wagon yard. The final payment is recorded with the meeting.
* Quest ID 31 consumes bit 0 of `0x40012` only while a lead is copied. Its evidence is independent. Two more quilt squares use `0x50002`. Saltwake's two bits per byte in `0x50001` keep their old limits. In 0.70a, x86_64 sizes are 744 bytes for Save and 10,760 for Game. The worst-case bank is 1,472 bytes with 172 pairs, leaving capacity for 328 more within 4,096.

## Six Feet Trading

* The agreement lives with the traveler. The shared world supplies an immutable table of five lines. Destinations use sign keys and the existing visit facts. The desk, map shortcut and book all call the same tests. Nothing runs per distant wagon. The active wagon and the signposts respond to the same record read by the book.
* Format 29 tag `0x90001` stores the funded level in bits 0–2 and a 23-bit balance. Omit for no agreement. Each coin costs 51,840 units, exactly one dawn-to-dawn interval of normal 60 Hz simulation at one coin a day. Add the current rate on an eligible tick. Remainders survive collection, upgrades and either bank. Capacity at the highest rate is 17 × 8 × 51,840 = 7,050,240. Larger agreements and reserved bits invoke future-data protection. Combinations inconsistent with rescue, visits or limits are invalid.
* Use actual movement in `loop.c` with a ten-second allowance for a pause in travel. The allowance is transient. Reading, talking, fishing, sleep, advancing the clock and a cart's passage cannot create credit. No catch-up loop, host time or subtraction of two day counters. Each new whole coin asks the usual save scheduler to write. A full purse leaves the balance with Iris. The 9,999 coin purse accommodates the 250 total investment and 136 maximum float. Retain the stock limits of 99 for now. Check those assumptions before bulk production.
* Optional `0x90002` holds five pantry and five crew receipts (choose either for a given line), Hobb first or last, stairs or hatch first, and Penny asleep. An empty pair of historical flags is a valid answer for a 0.70a visitor. Never deduce order from a completed crossing. The business cannot predate the homecoming. Keep a sale, receipt, inventory and purse in one snapshot. A failed save retains the changed live profile for retry and the last valid disk generation for recovery.
* Cart rides stage a complete game copy, advance the clock, dismount, enter, resolve residents, check collision and the return sign and validate the candidate save before changing the live game. Clearing the guide path keeps the personal flag. This protects both the time and position on a rejected trip.
* Quest 32 uses the second bit in `0x40012`. The three conversations record the wool story. Questions for Hobb and Iris use `0x10015` and `0x10016`. Preserve the spare older furniture tags. A beetle lantern is earned at the basket, placed through `0x60017`, and available even if the traveler receives a deed later.
* On x86_64 in 0.70, Save is 764 bytes and Game is 10,808. The serialized bound including header and CRC is 1,512 bytes (177 pairs), leaving 323 more complete pairs. Measure the encoded profile separately from the size of a C structure.

## Ivi's Grand Bestiary

The 0.71a register uses permanent plate IDs. IDs 0–7 are the eight original animal kinds. `research` reads existing sketches, bond, encounter, rescue, mail and fishing facts. `leafNumbers` only exposes known pages outside the original group. An index of the previous research levels in Game lets checkpoints and opening the book remember a newly earned entry without scanning all plates each frame. Passive sightings share a normal checkpoint. Completing a sketch still asks for a save.

* Format 29 tags `0xa0001..4` pair 16-bit sighting records in plate order, low half first. Within a half, bits 0–11 name a stable district. The next three flags record night, rain and observed behavior. A legacy sketch may acquire a behavior with district zero. It can never acquire a made-up first sighting. Keep old district assignments in the historical range table even if dens move.
* `0xa0101` has the last updated plate plus one in the low 16 bits. Four sighted patrol species occupy bits 16–19, matching attack warnings in bits 20–23. Defeating one in an earlier version also counts for its page. Unknown districts, page IDs, tag numbers or high bits protect both banks. Known impossible combinations fail validation.
* `0xa0201..3` hold one 16-bit first sighting each for the Orchard fan, Bell darner and Hush moth. Their plates are 24–26. A close look needs 26 ticks. Staying through tick 120 adds the behavior. The local host key, species and watch timer live only in Wildlife. A change of visitor, leaving or moving starts a fresh watch. Wings follow local plant anchors and a shared clock with no actor allocation.
* On this x86_64 build Save is 792 bytes and Game 10,880. The serialized upper bound is 1,576 bytes. That leaves 315 records before the 4,096 byte limit. The 1,064 byte 0.70 journey is preserved without adding any records just for reading.
* The renderer keeps one 248×216 RGB decode buffer and two equally sized GLES2 textures with clamp and linear filtering. Each costs 160,704 bytes before driver padding. Allocate on demand. On a cache miss, write only the slot that was idle on the last draw. Notes, the index and flipping straight back reuse a resident plate. The original 0.71a had one texture. The two sheets cover the 640×480 output with opaque paper so we can leave the world resident and skip all scene geometry. L2 and Tor's window retain the live scene. `plate_ms` includes CPU decode and upload submission time. No driver completion is forced.
* `wild_slots` counts simulation residents and `wild_drawn` counts the eight wild species passing the scene cull. `wild_framed` adds a projection test on their centers in benchmark mode. It does not test depth or count the deer train, farm flocks, pets, dragons, or enemies. `wild_tris` is geometry for those eight species. Compare like camera paths and separate ambient effects from this count.

<!-- retained text ends -->

[Current page](../../ARCHITECTURE.md) · [Contents](README.md) · [Previous](wardrobe.md) · [Next](shelf.md)
