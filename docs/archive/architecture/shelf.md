[Current page](../../ARCHITECTURE.md) · [Contents](README.md) · [Previous](depths.md) · [Next](capital.md)

> Historical record through 1.33. Consult the [current guidance](../../ARCHITECTURE.md) before acting on it.

<!-- retained text begins -->
## The white stag

The second journal word (`0x40012`, bit 2) holds a copied lead for story 33. An independent find goes straight to Stories. The three chart entries and plate 27 derive from evidence. With no ink yet, Legends stays hidden. The last plate pointer never grants evidence.

* Format 29 adds optional `0xa0301`. Bits 0–1 store the length of the correct prefix (0 through 3). Bit 2 records touching either drum, even a wrong note. Bits 3–7 record sketch, band, hollow, word and gift. Bits 8–11 name the last bend reached, 0–14. Higher bits protect newer data. A zero pair, impossible prefix, missing clue, bend beyond the copper stop without reading it, or unsupported reward invalidates that record. There are 62 reachable combinations including absence.
* While the traveler is in Blackroot, the last bend reconstructs one local animal on a 71.28 m trail. Releasing L1, staying near him and resolving the copper stop let him proceed. Return to the last reached bend on load. No skeleton, interpolated foot position, echo timer, camera or input state goes to disk. A watcher does not have to keep the animal loaded.
* The Mosscloak grants quiet movement on foot. Each of the fourteen active wildlife slots can hold four recent steps, drawn within 15 m. Stag marks follow the authored trail. Terrain, the grove seed and existing sites keep their coordinates. On x86_64 the in-memory Save is 796 bytes and Game is 11,440 bytes. The maximum format 29 record now uses 1,584 of 4,096 bytes, leaving 314 complete tag/value pairs.

### Returning to the well

The Night Printer is area 30. It shares the Vault's shell, the four-room cache and transitions. Keep the six contiguous astronomical rooms and their mechanical indexes separate. Area 29 belongs to the Underfair. The new workshop has a surface rise of 1.5 m from z 0 to 4 across a 23 × 27 m floor. The three existing houses have hanging instruments, preserving walking coordinates. The press, ribbon table, drawers and loom have fixtures in the new room only.

Story 34 uses bit 3 of the second lead word (31 bits per word). An optional nonzero format 29 tag `0xb0001` follows the listener. Bits 0–2 remember entry, ribbon and borrowed glass. Bits 3–5 hold the three pictures, bit 6 the model and bits 8–9 the favorite. Signal picture zero comes from the original keeper record. An exposure needs the glass, the rider needs a visit to the loft, the model needs two exposures and a chosen slide needs the appropriate print and a home. ID 20 uses layout tag `0x60019`. Leave `0x60018` reserved. Save no loose eyepiece position or menu preview. The model can be earned before a deed and stored without losing slides. Unset records cost zero, a press with favorite and a placed model uses two eight-byte pairs plus any new journal word.

### Finds left for travelers

A site is an interaction. A permanent find ID is the key to its contents. [salvage.c](../../../src/game/salvage.c) checks live evidence, matches a site to an explicit ID and moves goods into the normal pack and wallet. The kite strap's single recovered unit is ownership. There is no second flag to reconcile. The low four bits of a recovery byte count goods taken, the high four count coins. A record can contain up to 15 of each. Never change an issued quantity, substitute a new object for it or recycle its ID. Append new records. The bounded six-site lookup runs only for relevant sites. Add an index by site before growing to hundreds of entries.

Format 29 uses tags starting at `0xb0100`. Four IDs occupy one word, least significant byte first. Absent groups mean untouched contents. Unknown nonzero lanes protect the bank as future data. Impossible quantities and missing evidence fail validation. A partial withdrawal and the new counts share a single snapshot, including retries. The first six sites add at most 16 bytes.

The Last Watch and Vault bake masonry, stock, textiles and local light into the existing packed room at first use. Each time a room is drawn, its glints and currently accessible contents use the local actor pass. Keep the updated courses in place of the lower wall surface. Nearly coplanar layers flicker at the opposite end of the Run on a 16-bit depth buffer.

## Bellbough and the return line

Area 31 uses its own collision survey, a bridge with an authored walking height and a local ten-place chart. The two new arch directions connect to the same first-hop table as Bellwater. `Q_KNOCK` is ID 35, bit 4 in the second copied-lead word. First arrival opens the story independently of the board, the stag, the first fire or the Watch. An explicit visit through the quilt can leave a different story tracked.

[The exchange](../../../src/game/exchange.c) checks connected sockets starting at each source. The third board requires both paths. A hint can guide the cursor toward the authored arrangement without forcing an exact answer. Format 29 omits zero values and adds the following records.

| Key | Stored facts |
|---|---|
| `0xc0001` | Ten place bits for Bellbough. Local visits require entry. |
| `0xc0002` | 17 bits of history. Entry, introductions, activated lines, test receipt, reply, award, local evidence and question choice use bits 0–13. Bits 14–16 keep the signed pattern. Three low knocks equal zero, so only the receipt bit establishes that the trial happened. |
| `0xc0100` to `0xc0102` | Glass, reeds, exchange. Up to twelve cells each use two bits per orientation. Blank positions must stay zero. Straight pipes have two positions. Each live board must still connect. |

The exchange requires both lines for the receipt and a receipt for any bypass work. The coil requires the actual reply and a meeting with Tansy. That same bit completes the journal entry, enables mana recovery and prevents a second XP award. Unsent taps, cursor, repeat playback, the current hint and an unconfirmed question stay in memory. Contacts 23 and 24 and quilt bits 20 and 21 use the existing records. The visual seam grows to two rows of eleven independently of the older patch IDs. [Negative cases and reloads](../../../tests/knock.c) include a visit before the formal introduction and leaving midway.

## Work slips

[The Work page](../../../src/game/jobs.c) has five slots, one per kind of job. An untouched slot stores nothing. Its offer is a function of the slot, the sunrise count and the number of jobs already settled there, so reopening the page or reloading never rerolls it. The offer always changes at sunrise and after payment.

Format 29 gains five optional records, `0xd0001` to `0xd0005`, in slot order.

| Bits | Meaning |
|---|---|
| 0–7 | Job ID, 1 to 25. Zero while the slot is open. IDs 16 to 25 belong to the wardens' board. |
| 8–17 | Progress. Stops reached, lane position out of 1,000 or a bit for each wolf. |
| 18 | The compass follows this job. At most one record may set it. |
| 19–26 | Jobs settled in this slot, modulo 240. |

An unknown ID, slot or upper bit protects the bank as newer data. Impossible progress, a job in the wrong slot or two followed jobs fail validation. Gathering stores no progress. It reads the bag.

Accepting, giving back and payment each build a complete copy of the Save before replacing the live one. Goods leave and coins arrive in the same write. A full purse or a missing item changes nothing. Jobs never write XP, quest flags, cleared encounters or journal evidence.

A goose's saved position is its distance along an authored lane, checkpointed on the way. Ten ash wolf encounters follow the permanent ones, two for each hunt. They exist only for the accepted hunt, stay away until the traveler has room, and leave through their own branch in `strike` before any reward code.

## The title page and a slot

[The shelf](../../../src/game/shelf.c) owns the title page. It reads all three slots without writing, and the traveler on the overlook is a copy. Closing the game from any page of the title never writes a journey.

Erasing renames the two banks from `.save` to `.erased` in [save.c](../../../src/platform/save.c). The older bank moves first and the newest last, so a loss of power at any point leaves the slot opening at the same moment or empty with both banks set aside. Bringing a traveler back moves the newest bank first. An older erased pair is removed only when another traveler is erased in that slot, when a new journey begins there or when the player asks to forget them. If either bank belongs to a newer version, erase, restore and forget all refuse. [Tests](../../../tests/shelf.c) fail each of the six file operations alone and as the last before a power cut.

## Names and the ledger

| Key | Stored facts |
|---|---|
| `0xe0001` and `0xe0002` | Twelve letters in base 27, six to a word. A zero digit ends the name. |
| `0xe0101` onward | The [ledger](../../../src/game/travels.c) in fixed order. First counted day, seconds, metres walked, ridden and flown, foes, coins earned and spent, jumps. |

`keepLedger` compares one tick with the last. Purses are compared as a whole, so a new shop or reward is counted without its own hook. Rests and skipped hours don't add playing time. Fish, days, stories and places are read from existing records and need no new space.

A save from before 0.75 receives one opening guess. Playing time is the lower of two clocks, the days that have passed and the number of times the slot was written. Distance follows from time. Purses, purchases and stilled guardians give the least the other lines can be. The first word records the day counting began and keeps the **~** on the page. The guess lives in memory until the next ordinary save. Defeats are never counted.

## Owlhold

Area 32 is one room with a door on the Bellbough survey. All of its history is [thirteen bits](../../../src/game/hold.h) in `0xf0001`. An earlier road must be lit before the next. The great lamp needs all three roads and the log. The owl needs the lamp and Brock. The compass, the questions, the lit posts outside and Dumpling's habits all come from these facts. An unknown bit protects the bank.

[A lamp map](../../../src/game/hold.c) is a small graph. A lamp lights its own post and its neighbors. The solver tries every arrangement and the tests require exactly one answer for each map. Unfinished arrangements stay in memory. Finishing a road is what saves.

[Dumpling](../../../src/game/wolf.c) isn't in the encounter list. She has no health, attack or saved state. Until the near road is lit she lies beside the path. Afterward she walks to a lit post, sits, and goes home. She stops for people and never pushes them. The knitted owl shortens the distance at which ordinary creatures notice a traveler from dusk to dawn. It doesn't affect guardians.

## The Drowned March

Area 33 is an outdoor landscape behind a door in Owlhold. Record `0x100001` holds [sixteen facts](../../../src/game/march.h), `0x100002` the seven places on its map and `0x100003` the sunrise when the pups were first seen. Boats, blinks and a walk with Dot stay in memory until they are finished. An unknown bit protects the bank. A fact without the one before it is refused.

The land behind a pair of arches loads as a traveler approaches them. This one has no arches. While a traveler with the knitted owl is inside Owlhold, `warmDoors` in [scenery.c](../../../src/render/scenery.c) builds whichever neighbor is missing, a slice of at most 128 KiB a frame. Both doors then open on finished country and nothing is uploaded while walking in the March. `tests/graphics.py` checks that on every frame of the route.

[A rope board](../../../src/game/march.c) has at most five boats at four heights, so every position fits in ten bits and the hint is a breadth-first search over 1,024 states. The three stairs are the only way over three gaps in the quay, and a gap is solid until its stair is set.

[The town](../../../src/render/drowned.c) is one static mesh of 37,460 triangles. The sea, the boats, the bell and the blue light are drawn live. The sea takes small squares near the camera and wide flat ones beyond. Fog closes in before the edge.

[Dot's round](../../../src/game/patrol.c) moves the same resident who stands in the hall. She walks four legs, waits for a traveler who falls behind and steps around one who stands in the way. Only finishing is saved. The pups' size comes from the days since `0x100003` and tops out at ten. A traveler who lit the road in 0.75 starts counting on the first visit.

Print plates now sit in a sheet of nine by three.

<!-- retained text ends -->

[Current page](../../ARCHITECTURE.md) · [Contents](README.md) · [Previous](depths.md) · [Next](capital.md)
