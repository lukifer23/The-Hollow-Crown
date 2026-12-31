# Persistence and recovery

The current disk format is **29**. A player slot has two generations. There are three independent player slots and a fourth pair for settings. Use the [whole data directory](../TEKKO.md#launcher-and-updates) for recovery. On Linux the default comes from SDL_GetPrefPath with Dawnforge and HollowCrown. Keep tests in new disposable folders.

## The ink on a ticket

Keep 0x2000c3 unknown. Optional 0x2000c4 holds up to 2,160 travel ticks in 12 bits. [Writer and reader](../../src/platform/save.c) · [ownership](../../src/game/trove.c) · [travel](../../src/game/freight.c). A positive payment sets the counter. Only travel reduces it. No ticket means no wet stamp. Zero takes no space and is also the older default. Never infer a past payment. See [earlier readers, retry and rollback](../archive/releases/1.94.md#qualification).

## Jobs and unpaid prizes

[Format 29](../../src/platform/save.c) still omits zero. Tag 0x2000bf pairs a one-based repair with its area, only while owned and unfinished. Keep 0x2000be and 0x2000c0 for unknown fields. Two seven-bit remainders at 0x2000c1 and 0x2000c2 are bounded by the first catches actually recorded and by membership or presidency. Fathom can hold up to 104 coins and Burdock 65. They start empty on older saves. No second record of past awards.

[First awards](../../src/game/progress.c) fill the purse and put just the excess aside. Collect only what fits, leaving the difference with its keeper. Save the award or collection along with the corresponding state change. [Failure cases](../../tests/failures.c) · [Changed records and older banks](../../tests/migration.py). Keep the old executable with the bank pair from before upgrading. An earlier reader cannot spend a new record.

## Directions and friends

Format 29 adds two optional words in 1.62. Each costs eight bytes including its tag. Omit unused words. Preserve gaps 0x2000ae and 0x2000b0 as unknown. Older saves inherit the handheld guide and resume their existing trip.

* `0x2000af` stores the chosen guide, 1 through 4. A new mode outside the supported range needs forward protection. Keep guidance per slot and independent of the shared camera and combat options.
* `0x2000b1` names a friend by stable pet ID plus one. With an area it identifies a reachable visit. Without an area it explains the earlier chapter being followed. [Validate both forms](../../src/game/friends.c). Never combine this with a competing flag, job, notice or place. A completed visit clears the ID.
* Keep older packages and their **matching saves** for rollback. An older reader can protect an unfamiliar word without knowing how to play the traveler who wrote it.

[Saved notices](../../src/game/conversations.c) have two jobs. Active leads supply directions. An answered question may also need its original evidence after the journal retires the lead. Retain Ivi’s copied notice only when the answer still depends on it. A first sign or qualifying sighting makes it redundant. Compare both the book and the evidence after reload in [the matrix](../../tests/save_matrix.c).

## Time in a slot

From 1.43b, format 29 can store two unsigned tenths-of-a-second values, 0x200085 (foreground) and 0x200086 (recent input). Both default to zero. Never exceed 3,599,999,999 or allow active time to exceed foreground time. The [old ledger and the clock](progression.md#the-clock) have different units and provenance. A reading alone never requests a write.

The [schools](magic.md) use 0x200083 before both clocks. Require actual visits and lessons. A guard setting and the material it used share a transaction. The [old positions test](../../tests/migration.py) moves a synthetic 1.43b traveler out of each new solid fixture without altering the earlier bank.

[The forge and spare roll](workshop.md#what-fits-in-the-roll) add optional words 0x200088 and 0x200089. An old traveler keeps an ash bow and an empty spare. Check the roll against current ownership after decoding the complete traveler. Preserve the unknown-field probes at 0x200082, 0x200084, 0x200087 and 0x20008a. Never reuse a probe for a new story.

[The fair ticket](../../src/game/thursday.h) uses 0x20008b. Validate Knot’s rescue, each gold edge against its stamp, the town, leader, completed parade, wave and later conversations. Keep the game in progress out of the save. Leave 0x20008c as a reader probe. [Failures](../../tests/failures.c) check the decision and its reward through every write stage.

[The Long Table](../../src/game/passage.h) adds a 27-bit word at 0x20008d. Keep 0x20008c unknown. [Check](../../src/game/bearing.c) the lamps, boarding, dinner, completed watches and the evidence behind each comparison. Losing a bearing during a watch cannot cost an earlier leg. The tiller, moving counterweight and questions still open on the page belong to the current visit.

[Tallrain](../../src/game/tallrain.h) uses 25 bits in 0x20008f. Keep 0x20008e and the current future-reader probe 0x200090 unknown. [The validator](../../src/game/river.c) checks the voyage, each chart and the lesson before either knot. A partial set of muffles can precede a bout. Only the first resolution changes the channel. The return, cargo, map and conversations are separate. Never save the position of a swinging bell or a partly rolled strip.

[Sundrift](../../src/game/sundrift.h) takes 24 bits at 0x200091. Zero omits the field. The river must already have a ferry home. The two waterlines share five bits, four times the tall level plus the short level. Store on leaving the handles or catching a level. The optional star requires six moves in one sitting from empty without a Frost pour. Turning a dial, following a hint, taking tea and passing the sugar never write. [Validation](../../src/game/sundrift.c) checks the order of discoveries, one garden, reachable levels, lens and blossom. Keep 0x200090 and 0x200092 unknown. [The 1.47 fixture](../../tests/fixtures/river-147.hex) is synthetic.

[Trestle](../../src/game/trestle.h) uses 27 bits at 0x200093 after either garden. Zero omits the field. Keep 0x200092 and 0x200094 unknown. The tide is local. A bow on the ring remembers the original landing. A bow on the door follows the shop. [Validation](../../src/game/slip.c) requires the notes behind each comparison, two comparisons for the theory, a single marker, a dry roll before either naming and a sewn tail before wearing it. Wind, aim and missed throws belong to the current attempt. The two case awards, first line reward and naming choice persist. [Previous traveler](../../tests/fixtures/garden-148.hex) is synthetic.

[Farstep](../../src/game/farstep.h) uses 19 bits at 0x200095. Zero omits it. Keep 0x200094 and 0x200096 unknown. Either Trestle name opens the wood. Both ledges survive leaving early. Calls need both, the fight can start at either or neither. Keep first crossing, practice, honors, trail and the two conversations distinct. Never save a moving foot, shot or attack. [Reader checks](../../tests/migration.py) start with a [Trestle traveler](../../tests/fixtures/trestle-149.hex).

[Threads Together](../../src/game/sleeve.h) uses 23 bits at 0x200097. Absent means the tin is untouched. Reserve 0x200096 and 0x200098 for unknown-field tests. Require Farstep’s trail, the invitation and consecutive sleeves. A star requires its sleeve. Record the first landing separately from all visits. A button requires the corresponding trip and the final thanks need all four and Nettle’s first story. Hints, light in motion and dial positions are transient. Never reconstruct earlier decisions from a pattern. Load the [Farstep profile](../../tests/fixtures/farstep-150.hex) before trying the new word.

## Beyond the white ridge

[Ashbank](../../src/game/ashbank.h) occupies 24 bits at 0x20009b. Leave 0x20009a and 0x20009c unknown. A traveler without this field starts at the arch if they have visited Emberfall. Save the feeds, crossover, proof, conversations and reversible copper ring. Recompute the heat balance from the feed settings. A lit wick survives a change to the supply. The gallery ending needs a hot den, the road ending needs a real attempt, and neither can coexist with the other. The first loaf requires the oven, the baker, a clue and the parcel. The moving hound, timing windows and unconfirmed choices are local to an attempt.

[The Grey Mile](../../src/game/bellows.c) uses 26 bits at 0x20009d after the oven. Keep the screens, route taken, lift teeth and counterweights, shortcut, delivery, clean carry and practice distinctions. An open road needs a completed approach. A delivery needs the two teeth and the strip. Reject an upstairs or underground arrival without its visit. Wind position, heat changes, leaps, shutters and a half-finished ride stay in the scene. Test interrupted writes on both approaches with [failures.c](../../tests/failures.c).

[The Glass Abbey](../../src/game/abbey.c) uses 27 bits at 0x20009f. Leave 0x20009e and 0x2000a0 unknown. A missing word starts with the blue door shut until the count comes home. The [casebook](../../src/game/debt.c) keeps six observations, their matches and the accepted explanation. The well needs either stair. The drop and the explanation can come in either order. Both are required at the bench. Keep the verdict, request and supper. Forget the pin, dial cursor, conversation and motion of the drop. Reopening a page earns nothing. [Damage and future fields](../../tests/migration.py) use the previous journey as the other bank.

[The First Furnace](../../src/game/furnace.c) adds 25 bits at 0x2000a1. Leave 0x2000a2 unknown. A missing word gives access after the hearing. A visit comes before any other bit, all taps open before two warm houses and exactly one clearance before any repair. Keep the first jaw, reachable crane stops, cuts and the finished work. Only a prepared repair may set the wheel. Derive the shift from that choice and local time. Restart a fight or a moving bar safely. [Tests](../../tests/furnace.c) traverse the crane graph and all 1,440 minutes per shift.

[The Audience](../../src/game/relay.c) adds 27 bits at 0x2000a3. Leave 0x2000a4 unknown. Derive the first ember from the chosen repair. Each pull occupies four bits, one per house and one for the box. Replay the contiguous pulls to check heat, supply and the fourth bell. A reply citing the Abbey needs that particular deduction. A sealed reply can only coexist with a first greeting after the oath. Either oath requires a reply and four valid pulls. [Tests](../../tests/audience.c) check all seven replies across hearings, repairs and oaths. Unpulled marks, hints and the moving light are transient.

[Board directions](../../src/game/farmap.c) use 0x2000a5 alongside the existing area word. Keep 0x2000a4 reserved. Store the one-based invitation, never a scenery index. Append new notices without reordering old IDs. [Resume](../../src/game/loop.c) finds the live step or falls back to the area. A visit counted at the door still leads to the host inside. Local map pins, moving I Spy subjects and the last A prompt are temporary. [Busted writes](../../tests/failures.c) must preserve both the right area and the right person. New saves using this tag need a supporting reader. Keep the older game with its own backup pair.

[The House of Winter](../../src/game/palace.c) uses 25 bits at 0x2000a7. Keep 0x2000a6 reserved. No word means a fresh court, including a [1.59 oath](../../tests/fixtures/oath-159.hex). Store two fire counts relative to the repair. Derive the third from the total of six. The only unfinished gear owns the seven score bits. A released gear records its method and clears its score. The table requires two releases. Signing needs the table and exactly one settlement, breakfast needs the signature. Only the first plate awards experience. Discard temporary armor, menu and casting state on return. [Interrupted saves](../../tests/failures.c) cover every step on both routes.

[Practice](../../src/game/practice.c) follows the plate. The optional word at 0x2000a9 has four stamps, four matching stars, bell, frame, which upper course relieved the watch first, sheltered apple tree, landed letter and dispatch. The first sled and lower rail stamps own the Needle and spring. [Sled paths](../../src/game/whiteroad.c) at 0x2000ab and 0x2000ad store a leading one then at most 14 two-bit steps, plus bit 29 for using the Needle. Replay the path to derive riders, stoves, thread and coal. Reject impossible or finished paths and honors without their stamps. Absent words mean no practice. Keep 0x2000a8, 0x2000aa and 0x2000ac unknown. New cottage positions use 0x60028 to 0x6002a, leaving 0x60027 for the forward-record check. Lines in the ash, guesses, bell charge and sparring time never enter a bank. [Breakfast fixture](../../tests/fixtures/breakfast-160.hex) · [Interrupted saves](../../tests/failures.c)

[Jemima’s receipt](../../src/game/haul.h) uses optional tag `0x2000b3`. Keep b2 unassigned. Bits 0–13 record the means of repair and the meetings, delivery, commission and discoveries. Bits 16–27 hold 0–2,400 ticks of travel. [Validation](../../src/game/wheel.c) requires a fitted wheel before departure, arrival before unloading and an order before the music. An older traveler starts without a receipt. The moving cart, yard bout and puzzle cursor are derived or temporary.

[The duck](../../src/game/setting.c) follows in optional tag `0x2000b4`. Bits 0–6 hold Pip’s design, spare lid, felt, successful lift, east-facing bill, first supper and two taps. Every nonzero state needs Jemima’s unloaded cart. An east-facing bill needs felt and a finished handle. Two taps needs a meal. Validate the notice even before work starts. Existing travelers with the delivery can take up the new lead. The [press](../../src/game/lidwork.c) forgets failed lifts and never spends supplies. The meal, knock, clock and actual XP award save together.

[The Tooth Gate](../../src/game/drove.c) uses optional tag `0x2000b5`. Bit 0 records the warning. Require it inside the gap. Bit 1 means someone found the split. Bits 2 and 3 are exclusive ways to quiet the watch. Repair requires the split. Bit 4 swings the gate once and needs a quiet watch. Bit 5 selects the spring and needs an open gate. Commit the choice and XP together. Rebuild the sheep from that choice. A borrowed lead alone permits tracking before a visit. Older travelers start outside with no new history.

[The driver’s supper](../../src/game/convoy.h) uses optional tag `0x2000b7` in format 29. Leave b6 unknown. From low to high, store the introduction, bowl and first finish on guard, then four groups of three bits for shelter, guard and their clean runs. Six bits remember lessons, six select up to two qualified boats and three select a title or none. Reject the top two bits. [Require](../../src/game/convoy.c) continuous combined stops, a stamp under each star, the matching first finish and a complete crossing before the cup. Lessons alone leave the story unopened. No gear, temporary boat use, spills, clock or oar phase is stored here. [Older positions](../archive/releases/1.68.md#under-the-cart) can overlap the new axle.

## The address press

[The address press](../../src/game/consignment.h) uses optional tag `0x2000b8` in format 29. Bits 0–1 copy the orchard and inn labels. Bit 2 remembers an inn start. Both labels precede the stamp in bit 3. Hang the bell and fit the shutter in bits 4–5, either order. Bits 6–13 are outward loads and 14–21 their paid returns, indexed by the eight permanent business IDs. [Require](../../src/game/addresses.c) the first label, both fittings before trading, a visit for each shop and a sale for every return. A lead may predate both labels. Reject unknown high bits. The preview, wheel positions, receipt text and current discounts stay off disk. [Exercise all pairs](../../tests/parcelchecks.c) and [interrupt each signature](../../tests/failures.c).

## Adding a journey word

## Breakfast at the turn

[The back of the menu](../../src/game/postscript.h) is the six-bit word at 0x2000bd in format 29. Zero omits it. A signed road opens the story. Bit 0 means both parcels taken, bit 1 the chosen direction until the first delivery, then the actual first writer. Bits 2 and 3 mark Marn’s knocker and Hettie’s cushion. Require both for bit 4, the last page and the one XP award. Only then may either kitchen set bit 5. [Dawn](../../src/game/day.c) clears just that serving. A visit, hint, wrong guess or full traveler turning down a meal spends nothing.

[Check all words](../../tests/letterchecks.c) against the signature, first writer and delivery order. [Recover](../../tests/failures.c) the last complete step after interruption. [Derive the addresses](../../src/game/postscript.c) from the two inns even if the traveler holds the keys. Neither package needs a bag slot. Dialogue cursors and guesses stay local to the visit.

## Hares’ Turn

[The survey](../../src/game/hareturn.h) uses tag 0x2000bc after entering the post road. Bits 0–1 mark entry and which gate, 2–3 the witness, 4–7 the two independent methods, 8–11 the stamps and sightings, 12–13 the permanent choice. Require a first night ride. Either method allows a witness to stamp each stone, in either order. Both stamps are required before signing. [Construct reachable records](../../tests/postchecks.c) and compare all 16,384 patterns. Rebuild traffic and the stall from the choice. Keep the signature, reward and new service together through write failure.

[The 1.72 ride](../../tests/fixtures/lampglass-172.hex) has no survey. Resave it exactly and walk up to the west post. Existing saves keep their banks, preferences, progress and ordinary routes.

## A Light for Rufus

[Two windows](../../src/game/roadlight.h) occupy tag 0x2000bb only after a decision. Bits 0–2 remember declining, accepting and an intervening dawn. Keep a refusal even after acceptance. Bits 3–5 and 6–8 carry distinct, known pictures at the Kettle and Bellwater. The last two bits mark the first ride and the driver’s east stop. [Validate](../../src/game/roadlight.c) these against supper, the finished lids, market delivery and actual breakfast. Changing a sign keeps the fare paid in full. Commit the crossing, time and first award together before the ride plays.

[The 1.71 supper](../../tests/fixtures/shutters-171.hex) has no lamp word. Resave unchanged before accepting at one end and following the other. Keep the older plate checks. A loaf can also be a legitimate consequence of the first ordinary morning.

## The Last Cart

Format 29 adds optional tag `0x2000ba`. [The night cart record](../../src/game/cutroad.h) keeps the letter, mitten, warning, request to wait, entry, passing dawn and supper in bits 0–6. Bits 7–9 are the stones. From bit 10 each of the three drivers has two bits in order. Zero waits, one takes shelter and two stand for a guarded crossing.

[Check](../../src/game/slate.c) each occupied slot and the order. Require the warning for entry and all three stones for a sheltered crossing. Supper needs the letter and three safe drivers. Departure and credit share a save. A later visit derives the welcome from the same record. The clock counts dawn only while someone still needs help. A traveler can know about supper before leaving home. Older saves need no new record until the first clue.

## The Button Ferry

Format 29 adds optional tag `0x2000b9`. Low four bits record who landed. Bits 4–6 count trips. [The first waiting passenger](../../src/game/button.c) always boards, joined by at most one other. After n trips the first n must all have arrived and no more than 2n can have landed. A lead alone works before boarding. An older save starts with no crossings. No dependency on the school window.

Land passengers and add the final XP in the same activity save. Keep spool, passenger choice, animation, weather at launch and practice off disk. [Test the full mask](../../tests/buttonchecks.c), partial rewards at the cap, the old schoolyard, replay and [failure at each write step](../../tests/failures.c).

In [save.c](../../src/platform/save.c), append a plain journey word to `JOURNEY_WORDS` in tag order. The list drives the reader, writer and maximum encoded size together. Keep conditional pairs and variable ranges in the explicit counts above `MAX_DATA`. [checkplan.py](../../tests/checkplan.py) checks those counts against the branches. Verify the resulting maximum and an actual densely filled traveler in the capacity tests. Keep every old wire ID, including gaps reserved for damage fixtures.

## The pear yard

[Home by Supper](../../src/game/supper.h) uses the low 17 bits at 0x200099. Leave 0x200098 and 0x20009a unknown. A 1.52 traveler has no field and starts outside. Require Nettle’s first crossing for the door. Guest order is free. Serving bread needs both bakers. Stew requires the bread and all four guests. The [reader](../../src/game/supper.c) checks a possible score against that traveler’s four clocks. A durable friendship can explain the extra stroke even after Sasha goes home.

Keep a whole course, its first award and its record together. The hot pot, clock and undo history live only in Game. The tray and the chair exclude each other. Marn and Brim have separate first replies. A visit to the bench can repeat the scene without making a second choice. Exercise the storage failures for both first confirmations and both first replies.

## Commit path

1. A simulation change raises a save request. [pageToSave](../../src/game/loop.c) indexes the book and takes a safe profile snapshot. The snapshot must be safe to resume after a ride, trip, fight or puzzle is interrupted.
2. [save.c](../../src/platform/save.c) locks the directory, checks storage, reads both generations and selects the current revision. It checks the tag sequence, checksum, length, slot, ranges, prerequisites, inventory and safe location. The little-endian record starts with DAWN, version, owner and generation. Encoded length varies.
3. Encode and verify. Create the pending file, write, sync it and close it. Preserve a rejected bank in a free .badN when necessary. Rename the new generation and sync the directory. Keep errors visible even when the rename already succeeded. Never let an unverified or newer layout be overwritten.
4. Only a successful return updates the saved state, notices and completed-story feedback, in saveWritten. In the foreground the timed section includes book work and the notice board. A slow finishSave may be CPU work. [Timing definitions](../PERFORMANCE.md)

## While the ink dries

Since 1.108 [scribe.c](../../src/platform/scribe.c) does steps 2 and 3 of an autosave on a second thread. The bytes, banks, order and both syncs are the same. The main thread makes the copy, so the writer never sees the live game.

* **One page at a time.** A request that arrives while a page is being written stays raised. The next copy is taken once the first is heard from, and holds everything since. Nothing queues up.
* **Saved means saved.** The notice, the finished story and the notice board wait for the card’s answer, as before.
* **Everything else waits its turn.** Loading, the title’s three slots, settings, erasing and restoring go through clearDesk in [save.c](../../src/platform/save.c), which waits for the page to dry. Call it from any new function that opens the folder.
* **By hand is still in the foreground.** Save now, Save and return to title, a new traveler’s first page and the finale wait for the answer. So does closing the game, which also writes a request that was waiting.
* **A failure** opens the menu on Save now, a few frames later than it used to. The request isn’t repeated by itself, as before. If the player has moved to another slot or the title, the news is dropped and the shelf checks the card for itself.
* **If no thread can be started,** saves happen in the foreground.

A replay saves in the foreground unless given `--background-saves`, so its stages can be timed and its pictures repeat. [The test](../../tests/scribe.c) makes the card stall and fail, and runs under a thread checker. [Killing the process](../../tests/scribe.py) at random moments never lost a page that had been called saved. That isn’t a power cut. Nobody has pulled the battery on purpose.

## Following one write

[Both complete 1.90 trips](../archive/releases/1.90.md#two-full-journeys) have the same four double writes. Count individual revisions separately from presentations carrying a write. [Seven matched routes](../archive/releases/1.91.md#comparing-the-same-journeys) use the same production timing paths.

[The frame loop](../../src/platform/main.c) accepts `--save-times requests.csv` with `--bench frames.csv --trace ...` for an isolated replay. Each request includes the two-tick frame number, simulation tick, trigger, page, area, generation, bytes, completion, eight measured stages, total save work and elapsed time from sampling the command to returning from swap. This last interval excludes time before the input sample and any later display scanout. It is not a measurement of human reaction or button-to-photon time.

`--save-times` keeps [the writer](../../src/platform/save.c) on the calling thread. It marks completion only after syncing the directory. Ordinary play does no extra stage timing. [Join and check the two files](../../tools/save_report.py) with `python3 tools/save_report.py frames.csv requests.csv`. The script also accepts compressed files and the older diagnostic player's format. A missing or failed request invalidates the run. [save_tails.py](../../tools/save_tails.py) puts any number of these files together and shows how often a save is slow and which stage held it up.

## A change to the record

Start at [profile.h](../../src/game/profile.h). Check every reserved range and unknown-data fixture in the **current** reader and writer. 1.34 reserves 0x20005b through 0x20006a for further contact words and 0x40040 through 0x40045 for the map. See [the bounds](../../src/platform/savebounds.h) for the limit shared by the reader and scratch-profile copies. A bank may occupy 8,192 bytes. Old short records still decode with absent words zero. See [capacity and live sizes](capacity.md). Never allocate by copying the next number from an old release note. Keep field order strictly increasing and old meanings stable. An omitted optional value must have a valid default. Recheck both read and write order at an exact word boundary. Count the largest legitimate combination as well as measuring real saves.

[Migration cases](../../tests/migration.py) keep older layouts and malformed variants. [Failures](../../tests/failures.c) exercises writes, file and directory sync, rename and capacity. [Shelf tests](../../tests/shelf.c) cover interrupted erasure, reuse and recovery. Never take a real profile into these tests. A newer or inaccessible bank is protected. With two bad generations keep the slot locked, preserve the directory and explain the error to the player.
