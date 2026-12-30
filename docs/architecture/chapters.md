# The Adventurer’s Ledger · stories and costs

The question that changed a route in Blackroot was simple. What happens if all four windows are bright before anyone has told you the lamplighter’s name? The fourth window left a live errand. We had seen travelers reach it without seeing one follow the clue to its conclusion. The [second approach](../../tests/parlor.c) found directions from the bakery that pointed away from Wick. Both orders now reach him. The last conversation pays 40 XP and 18 coins once. The traveler who has never met him gets an introduction.

## Reading the story records

Rebuild with `./build.sh ledger`. Use [the 1.77 export](../../benchmarks/desktop/1.77-ledger.json.gz) alongside the [world and goods tables](ledger.md). Everything here comes from synthetic travelers. Only the test pilot does this survey.

* `chapters.records[q]` follows the stable story ID in `tables.stories`. Look up its `stages` by index **within that export**. A row holds the current condition, target and wording. Zero condition closes the page. Negative targets are directions and special actions. See [the two early stories](../../src/game/journal.c), [later chapters](../../src/game/later.c) and [the notice board](../../src/game/notices.c).
* `changes` gives source, destination, frequency and the first witness. That witness gives route, controller tick, area, tracked story, dispatched interaction, speaker, and changes in XP and coins at the boundary. A negative speaker or interaction can mean a change during movement. Look up the route in [the journeys](../../tests/itinerary.inc) or [driver](../../tests/adventure.c). Check the receipt and a repeat claim before attributing a payment. Shared openings inflate frequency.
* `visible`, `posted`, `copied` and `tracked` are separate first observations of the book, pending notices, active leads and saved story selection. A manual needle can take precedence. `redirects` records the board’s first step, even for unseen stories. `always_earlier` and `sometimes_earlier` describe order in these runs. Neither establishes a gate. Entering the Ember region lets a traveler pursue [Ashbank](../../src/game/ashbank.c). Warmbrick finishes the seven Ashen stories with the earlier regional adventure still open.
* The [pilot](../../tests/pilot.c) takes a fresh baseline on entry and checks the book on verified Continue. It emits changes at observed save and closing boundaries. The [graph](../../tools/storygraph.py) joins simultaneous changes, separates fresh starts from transitions and locates returns and stages without a witnessed path to completion. [Controls](../../tests/ledgercheck.py) include missing evidence, conflicting IDs, a lost completion, redirects to retired or indirect goals, and a loop with no way out.

Across 170 controller recordings, 28,779 checkpoints cover all 93 stories visible, tracked and finished somewhere. The packaged visor check is separate. There are 813 distinct stage rows, 816 directed changes, 444 nonnegative target sites and 298 distinct board redirects across 58 stories. No sampled redirect ended on a finished page or required another redirect. All observed stages have an observed path to a finish. Some paths combine observations from different travelers. There are 71 changes within cycles in 17 stories. Repeating a challenge or changing a preparation can legitimately return to earlier instructions. The survey cannot rule out an unseen lock or guarantee a specific combination of choices.

Twenty stories show multiple final descriptions. The 114 terminal rows describe wording, destinations and conditions. Choices can converge. For example the [two recorded repairs](../../tests/furnace.c) leave the flower and late shifts. The third, new jaws, has its own [1.56 migration](../../tests/migration.py) outside those counts. Check the actual hearing, oath, repair, service and settlement fields before writing a later reaction. Follow each earlier decision through [the campaign](../lore/campaign.md). Keep both settlements possible.

## What did they hear?

Open the [1.82 Ledger](../../benchmarks/desktop/1.82-ledger.json.gz) at `readings`. Each row in `walks[route]` gives input tick, area, site, dialogue mode and an index into `text`, which holds the heading and the words. Preserve order. A new answer can appear under the same heading. Shared openings account for many repeats. Use the tick with the matching recording for the surrounding scene. Indices are local to this export.

* [The pilot](../../tests/pilot.c) reads an open talk page once, then again on change. It skips the two question pickers and records the answer. It flags a full 159-byte line ending in a letter or number for review. The [word check](../../tests/words.py) also catches overlong literal dialogue before a walk can miss it. Shorter assembled strings, signs in other panels and branches nobody took still need editorial attention.
* [Recording](../../tests/recordings.py) ties the extra file to its run. [The export](../../tools/ledger.py) and [its independent check](../../tests/ledgercheck.py) compare walks and readings. 8,144 readings on 158 routes gave 1,541 distinct pairs. These are automated journeys with synthetic names. Nothing records ordinary play.
* Seven bodies appeared under different headings. Checked the two dawns, the doors in the Last Watch, the two bells repeating the same testimony, either outside reed on the instrument, Nan in either place, a wrong stone with the moon lit and both places Rufus leaves a note. The shared words have a reason in each case. Three readings used all 159 bytes. The Warden’s request, the order cut into the root and the Briar King’s answer all have their endings. Recheck each time the words change.

## Keeping a place

[Story so far](../guide/brindlewick.md#story-so-far) derives a book from the traveler's current progress. The order is by subject. [The page list](../../src/game/recap.c) separates permanent artwork numbers from reading order. A branch can change the words on an existing leaf. The Thornwild shows the camp light until the king hears the word. Opening a picture must never discover an unearned outcome.

* [Read the book on the long journey](../../tests/odyssey.c). The 41 added leaves cover 38 stories without a page plus three that lost their entry as other chapters accumulated. Check all 93 stories against the actual journal target, including late returns. Five optional pages use their own notes. Keep the bookmark, pin and chosen story on a preview.
* [Ring the bell once](../../tests/table.c). Both votes use the same six panels for the original ending and a later reading. Only the original event can award anything or advance the world. The reader owns a temporary return row. Rebuild the “Meanwhile” panel from facts the traveler can see today.
* [My road](../../src/game/recap.c) is rebuilt only on a reread. The first bell owns **Y** for these pictures. Meanwhile owns **Y** for more news. Three overflow slips and five letters precede the new row range. The pictures sit after the extra Thornwild view, outside the numbered memories. No additional bit, journal target or stored row. The order is by subject. Use the current display name for Reed and the current state at the caravan. An eligible title chooses the paper boat, then practice breaks the tie among the other eligible skills when no title applies.
* [Return after breakfast](../../tests/pets.c) with two synthetic Odyssey banks. The separately earned `fence` visit exercises the book before and after a new friendship. [The replay check](../../src/platform/replay.c) must reject a missing paw, an unfinished reading or the wrong traveler. [See both visits](../gallery/myroad.md).
* [Keep three steps separate](../../tests/briar.c). Test yielding, speaking and payment on opposite sides of Continue. Include [the court crossing](../../tests/capacity.mk) in the save matrix. Check the lantern and roses on both sides of the page against the [actual atlas](../../tests/graphics.py).
* The additional row storage brings the embedded resources to 39,690,044 bytes. [The texture cache](capacity.md) keeps four pictures. No extra save record, simulated history or permanent discovery flag is needed.

## What the clock measures

Each row starts its own recording. Divide `journeys[name]` ticks by 60. Play and dialogue are subsets measured by screen mode. The last column counts A presses from play including unsuccessful attempts. Routes include travel, fixed pauses, menus and some shared openings. They run with prior knowledge, very short dialogue holds and deliberately unusual actions. Never add the rows.

| Journey | Example | Simulated seconds | In play | In dialogue | A |
|---|---|---:|---:|---:|---:|
| meeting | To the home bell and back in control | 1,929.7 | 1,652.3 | 119.1 | 282 |
| odyssey | All 93 in one order, including return visits | 13,029.2 | 11,196.0 | 416.9 | 1,946 |
| warmbrick | Ashbank through the watch and services | 627.0 | 572.6 | 22.8 | 236 |
| spar | Practice, equipment and a return | 74.9 | 37.1 | 0.4 | 5 |
| friends | Find companions | 209.0 | 199.5 | 8.4 | 65 |
| gonefishing | Find a fishing place | 181.0 | 170.2 | 3.8 | 40 |
| merchant | Trade and reinvest | 500.2 | 451.9 | 9.3 | 57 |
| muddyshow | Cooking, six judges and a red ribbon | 254.4 | 241.6 | 6.8 | 73 |
| roost | Dragon journeys, rooms and a question | 1,648.6 | 1,226.8 | 107.9 | 345 |

[Count the bell marker](../../tools/journey_time.py) after recording. Meeting spends 1,925.83 simulated seconds getting there. Odyssey takes 6,728.47 to that same bell and 6,300.77 more afterward. Use [local movement](ledger.md#what-the-roads-show-at-176) for walking distances. Use the [release record](../archive/releases/1.77.md) for real elapsed testing, physical frame intervals and storage. Reading pace, missed clues, failures, decisions, free exploration and voluntary replay have no measured human distribution here. We have no defensible estimate of typical, younger or completionist playtime.

## Costs and next decisions

[Packaging](../../tools/package.sh) delivers the native executable, resources and controller journeys. [Embedded assets](../../tools/embedded.py) checks the linked block against 24 inputs including alignment, 35,819,324 bytes. The largest are chapters, field ink and chart. The link proves inclusion. Confirm actual selection before retiring an image or cue. [Simulation](simulation.md), [rendering](../ARCHITECTURE.md), [sound](../../src/game/game.h) and [storage](storage.md) retain their runtime owners. Test instrumentation adds no game file or save record.

The book identifies 141 music themes, 70 effect IDs and 130 page modes. Each mode has a recorded interval. The [word sweep](../../tests/words.py) read 21,244 lines, including interface text. Counts cannot establish voice, animation quality, legibility or audible use. Check [motion and frame cost](../PERFORMANCE.md) with the same route and camera. Recheck the physical controller display, visual equivalents for sound cues, muted play and motion in consecutive frames.

| Owner and priority | Finding at 1.77 | Next action, cost and risk |
|---|---|---|
| I.c · corrected | The last direction to Wick, shared dialogue cursors, losing the Sell row and drawing the same thaw twice all failed in specific repeatable states. | Retain both orders, receipts, exact selection, speaker changes and repeated stills. These used existing story facts or transient state. |
| II.a · medium | The wheel has three recorded conclusions. Later trade and a worker’s day need a traceable shared consequence. | Follow the load to work and back. Reuse the delivery state and keep the price and earnings recoverable. Compare ignoring and returning with old progress before allocating anything. |
| II.b, III · high if contradicted | All campaigns have conclusions. News, unresolved promises, declined meetings and later services still need an editorial check by outcome. | Check a later witness against the actual earlier branch. Resolve necessary hooks locally. Read both orders before adding dialogue. No new campaign. |
| IV, VII · medium | All 156 Friends entries were gained somewhere and all registered home sites saw use. Six judges share one place. Only 127 entries were seen held at a subsequent checked Continue. Six entries changed address in the traces. | Follow the remaining 29 through a later load. Revisit the three short interiors in [the first survey](ledger.md#decisions-from-this-pass), including the view from the street. Check arrivals and absences before changing routines. |
| V · high if progress is lost | All six skill rows and twelve oddities saw use or acquisition. The twelve finds lack a held witness at the next checked Continue. | Compare equipped effects, storage and retrieval against ordinary equipment through a return. Check early arrival and a peaceful alternative. Investigate loss before rebalancing. |
| VI · medium | Sparse sustained evidence for 12 of 60 jobs gained, 2 of 7 crops, 1 of 10 dishes and 1 of 6 investment rows. Isolated [job tests](../../tests/jobs.c) cover other cases. | Follow competing uses of ingredients through cooking, upgrades, a later meal and a business return. Compare earnings and full storage before adjusting rewards. |
| VIII–X · medium | Short holds and complete screen coverage leave comprehension, moving silhouettes, camera, motion, sound and peak costs open. | Revisit one released route at a time using ordinary controls, native size and matched handheld captures. Preserve anonymous questions in [playtesting](../PLAYTESTING.md). |
| XI–XII · release gates | One order reaches all story pages. Alternate branches, continuity, packaging, recovery and endurance have separate evidence. | Run continuous profiles, released fixtures, separate choices, representative hardware and clean final qualification on the candidate. Protect the previous bank throughout. |
