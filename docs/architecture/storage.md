# Persistence and recovery

The current disk format is **29**. A player slot has two generations. There are three independent player slots and a fourth pair for settings. Use the [whole data directory](../TEKKO.md#launcher-and-updates) for recovery. On Linux the default comes from SDL_GetPrefPath with Dawnforge and HollowCrown. Keep tests in new disposable folders.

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

In [save.c](../../src/platform/save.c), append a plain journey word to `JOURNEY_WORDS` in tag order. The list drives the reader, writer and maximum encoded size together. Keep conditional pairs and variable ranges in the explicit counts above `MAX_DATA`. [checkplan.py](../../tests/checkplan.py) checks those counts against the branches. Verify the resulting maximum and an actual densely filled traveler in the capacity tests. Keep every old wire ID, including gaps reserved for damage fixtures.

## The pear yard

[Home by Supper](../../src/game/supper.h) uses the low 17 bits at 0x200099. Leave 0x200098 and 0x20009a unknown. A 1.52 traveler has no field and starts outside. Require Nettle’s first crossing for the door. Guest order is free. Serving bread needs both bakers. Stew requires the bread and all four guests. The [reader](../../src/game/supper.c) checks a possible score against that traveler’s four clocks. A durable friendship can explain the extra stroke even after Sasha goes home.

Keep a whole course, its first award and its record together. The hot pot, clock and undo history live only in Game. The tray and the chair exclude each other. Marn and Brim have separate first replies. A visit to the bench can repeat the scene without making a second choice. Exercise the storage failures for both first confirmations and both first replies.

## Commit path

1. A simulation change raises a save request. [finishSave](../../src/game/loop.c) indexes the book and takes a safe profile snapshot. The snapshot must be safe to resume after a ride, trip, fight or puzzle is interrupted.
2. [save.c](../../src/platform/save.c) locks the directory, checks storage, reads both generations and selects the current revision. It checks the tag sequence, checksum, length, slot, ranges, prerequisites, inventory and safe location. The little-endian record starts with DAWN, version, owner and generation. Encoded length varies.
3. Encode and verify. Create the pending file, write, sync it and close it. Preserve a rejected bank in a free .badN when necessary. Rename the new generation and sync the directory. Keep errors visible even when the rename already succeeded. Never let an unverified or newer layout be overwritten.
4. Only a successful return updates the saved state, notices and completed-story feedback. The timed section includes book work and the notice board. A slow finishSave may be CPU work. [Timing definitions](../PERFORMANCE.md)

## Following one write

[The frame loop](../../src/platform/main.c) accepts `--save-times requests.csv` with `--bench frames.csv --trace ...` for an isolated replay. Each request includes the two-tick frame number, simulation tick, trigger, page, area, generation, bytes, completion, eight measured stages, total save work and elapsed time from sampling the command to returning from swap. This last interval excludes time before the input sample and any later display scanout. It is not a measurement of human reaction or button-to-photon time.

[The writer](../../src/platform/save.c) uses the calling thread. It marks completion only after syncing the directory. Ordinary play does no extra stage timing. [Join and check the two files](../../tools/save_report.py) with `python3 tools/save_report.py frames.csv requests.csv`. The script also accepts compressed files and the older diagnostic player's format. A missing or failed request invalidates the run.

## A change to the record

Start at [profile.h](../../src/game/profile.h). Check every reserved range and unknown-data fixture in the **current** reader and writer. 1.34 reserves 0x20005b through 0x20006a for further contact words and 0x40040 through 0x40045 for the map. See [the bounds](../../src/platform/savebounds.h) for the limit shared by the reader and scratch-profile copies. A bank may occupy 8,192 bytes. Old short records still decode with absent words zero. See [capacity and live sizes](capacity.md). Never allocate by copying the next number from an old release note. Keep field order strictly increasing and old meanings stable. An omitted optional value must have a valid default. Recheck both read and write order at an exact word boundary. Count the largest legitimate combination as well as measuring real saves.

[Migration cases](../../tests/migration.py) keep older layouts and malformed variants. [Failures](../../tests/failures.c) exercises writes, file and directory sync, rename and capacity. [Shelf tests](../../tests/shelf.c) cover interrupted erasure, reuse and recovery. Never take a real profile into these tests. A newer or inaccessible bank is protected. With two bad generations keep the slot locked, preserve the directory and explain the error to the player.
