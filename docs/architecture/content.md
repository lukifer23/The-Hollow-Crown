# Stories, places and possessions

Find the stable IDs, sites, movement samples, supply chains and observed inventory changes in [the Ledger](ledger.md). Use a local export when changing a definition.

## Keep one identity through every view

Start with [game.h](../../src/game/game.h), [profile.h](../../src/game/profile.h) and [storypages.h](../../src/game/storypages.h). Choose an unused permanent ID after the last one. Keep older IDs stable when the display order changes. Story leads, a bookmark, a visible row, a story picture and a side notice are different things. Review all [storage fields](storage.md) before adding a bit.

1. Decide how the player hears about a journey, arrives early, declines, leaves, returns and completes it. Check [story](../../src/game/story.c), [journal](../../src/game/journal.c), [contents](../../src/game/contents.c) and [recap](../../src/game/recap.c). Check the next destination after every stage, including completion and an older load.
2. Route hints through [whatnext](../../src/game/whatnext.c), [notices](../../src/game/notices.c) and [map states](../../src/game/farmap.c). A copied lead must survive a detour. Preserve a player's separate pin. When opening a local map, remember the reading position in Game.mapChapter (ID plus one). The world view can return by that map. [backToChapter](../../src/game/journal.c) restores the page without changing the tracked story. A sign or work slip sets zero for the tracked page. Keep this out of the save.
3. Make people present and aware only where appropriate. [Routines](../../src/game/routines.c), [conversations](../../src/game/conversations.c), [Everybody](../../src/game/everybody.c) and [news](../../src/game/news.c) handle different pieces of that job. Set up repeat responses and a remembered consequence in an older place.
4. Link creature knowledge to [folio](../../src/game/folio.c), [habitat](../../src/game/habitat.c), [wildlife](../../src/game/wildlife.c) and [the fieldbook](../../content/fieldbook.json). Contacts, subjects and [people pages](../../content/everybody.txt) are different namespaces. Pair each permanent leaf with an illustration and check the incomplete entry too. [Pets](../../src/game/pets.c), [friends](../../src/game/friends.c) and [together](../../src/game/together.c) distinguish ownership, companionship and tricks.

### Which stories can I follow?

[contents.c](../../src/game/contents.c) orders the bell board and the story rotation. Draw from pending stories outside the book, then open pages, once each. Check leadFirst before offering either. [whatnext.c](../../src/game/whatnext.c) keeps the tracked story in view. The turn number belongs to the open menu. Copying and following can change the save. Looking cannot.

[reader.c](../../tests/reader.c) forks the controller at changes of page set, board, completed stories, area and tracker, and every 127th request. It follows the actual buttons both ways and tries a full rotation. The work board has its own five slots and changing suppliers. Keep its jobs separate from story pages.

## Combat and equipment

[handling.c](../../src/game/handling.c) and [combat.c](../../src/game/combat.c) lead to [encounters.c](../../src/game/encounters.c), [bow.c](../../src/game/bow.c), [maul.c](../../src/game/maul.c), [Frost](../../src/game/frostwork.c) and [techniques](../../src/game/techniques.c). Match tell, hit, evade, block and recovery to the [stance](../../src/render/stance.c) on screen. Test interruption, a second foe, a missed attack and a failed escape. Keep a safe noncombat solution for a required story.

[Items](../../src/game/items.c), [the cellar](../../src/game/trove.c), [finery](../../src/game/finery.c), [trades](../../src/game/trades.c) and [cooking](../../src/game/cooking.c) own distinct counters or bit fields. Show costs and ownership before committing. Confirm the whole transaction fits. Test cancellation, another purchase after a failed save, sell-back and repeated hand-ins. [Planned specialization](../roadmap/equipment.md)

The [west yard](../../src/game/yard.c) saves stamps and purchased fittings once in `trials`. [The masks](../../src/game/padded.c) borrow the guard and recovery rules from Sunsteel. Only the demonstration uses a proposed grip. Keep the committed grip independent of Bobbin’s cosmetics. The current crossing, partner positions, timer and hit counters belong to the room and can be restarted. [Coverage](../../tests/yard.c) includes corner clearance, grip changes, all three boards and a third-word notice.

[The workshop](workshop.md) keeps the bow fittings, Firefly and both repairs in `hammer`. Talla’s [forge](../../src/game/items.c) and the rail in the same yard lead to the floor. Reuse the permanent stamp as evidence for a spare roll. A change of preparation keeps both ownership records.

[Finders](../../src/game/braid.c) use the traveler’s own route to a known site. Save the spacing preference, loop dye, fox progress, first helper and repeat star in `braid`. Clear a live search when a different errand takes over. A call does not move the traveler or collect stock. Preview all five exchanges before accepting the material cost. [Pockets](../../src/render/pockets.c) uses the ear sequence from the simulation for both pose and prompt.

[The third cup](../../src/game/thirdcup.c) shares the casebook controls. Dispatch by the file’s kind. Keep the lower ten bits in step with the river case. The drum positions survive leaving, as do the catch and the two handles. The waiting prompt calls the existing tea routine. It can advance the day and change gifts and visitors. A birthday’s half-finished attempt stays in memory. Its first success sets a bit without touching stock or XP.

[Under the Green Water](../../src/game/curtain.c) gives Osier a second level. [The dive](../../src/game/greenwater.c) keeps coordinates, steering and depth in the active game. Restart at the bank with every find. The theater is a room. Each of three catches can come off by [routing water](../../src/game/stagesluice.c) or [interrupting Rattlefin](../../src/game/rattlefin.c). One word holds permanent choices, progress and five two-bit wheel positions. Reset the wheels when a catch comes free. Keep combat phases transient and the last secured catch durable. The ending uses the existing guest model for Rill.

## Jobs and home

A [job](../../src/game/jobs.c) has a permanent ID and a held slot. [Money](../../src/game/money.c), [freight](../../src/game/freight.c), [the inn](../../src/game/lodge.c) and local visits own credit and payout rules. Protect earned progress through midnight, fast travel and a reload. Test the journey with no investments.

[Hillside](../../src/game/hillside.c), [room](../../src/game/room.c), [layout](../../src/game/layout.c) and [housemate](../../src/game/housemate.c) cover the cottage, occupied bays and shared life. Match interior and exterior changes to the same profile. Leave the door, stairs and companion path usable after every purchase and move. [Another Dawn](../../src/game/again.c) carries only the agreed pieces into a separate slot. Always test the source traveler after starting a replay.
