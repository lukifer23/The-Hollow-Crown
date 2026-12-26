[Current page](../../ARCHITECTURE.md) · [Contents](README.md) · [Previous](passes.md) · [Next](interiors.md)

> Historical record through 1.33. Consult the [current guidance](../../ARCHITECTURE.md) before acting on it.

<!-- retained text begins -->
## Terrain at the Last Watch

The fourth sheet appends pages 384–447. Two graded passes grow out of the east shoulder of the old survey. A hill joins their far ends under a court at Y 72. The same work list controls masonry at both distances, collision and the paper map. The arched openings use the shared spring, rise and half width with allowances for the piers. Under the keystone a camera can pass higher than at the sides.

**Resident paint.** The pass and Saltwake are separated by over 340 m between their closest sheet corners. Keep the full northern and Bellcut images. Reserve one more 512² RGB565 slot for either distant end. Both outer sheets keep a 64² fallback with its entire mip chain. Use a single luminance channel for the grayscale brush. Total submitted ground paint remains 4,138 KiB. This counts texels, excluding map UI and driver overhead.

**On the move.** Start with the pass. Switch when the other sheet is within 220 m and at least 20 m closer. The bell lies outside the loading radius. The graphics thread sends up to 64 KiB per free frame through GLES2 `glTexSubImage2D`, at whole row boundaries. Near geometry or a skyline row takes the whole frame’s upload budget first. Draw the fallback from the first replaced row until the last mip finishes. A change of target discards progress. Record slot owner, delivered bytes, remaining bytes and elapsed upload time in `ink_sheet`, `ink_bytes`, `ink_pending` and `ink_ms`. Slot −1 means the paint was in transit or this frame skipped outdoor preparation.

**Save ownership.** Format 29 domain three entry 3 (`0x30003`) holds observations starting at ID 40. Keep entry 2 reserved. Write the record even at zero if the player or any saved flag sits outside the previous boundary. Verify the need for a stamp after decoding the full bank. Protect unknown bits. The ten salt discoveries keep their existing record. When a traveler leaves the new land without any discoveries or pins they need no record for that region.

## Road signs and Places

Each fork stands on a verge next to a real node in the authored road network. The compiler fixes the first leg of each arm, excludes the starting junction from the return search and finds a short continuation to an approach near the destination. Only the resulting points and stable fork key ship. Read access, camera, collision and navigation use a page lookup with a six metre overlap. Scenery owns the post on exactly one page. The near mesh coalesces five-by-seven strokes on both sides. A far board keeps its paint, arrowhead and silhouette.

A posted route rejoins at the nearest point of the selected line within 7.5 m. It uses the ordinary solver for both ends, keeps the 128-bend budget and falls back to walking directions off the road. The general flag planner and its regional edge tables are unchanged. Pressing X at a sign skips the road preference. Only the two short end paths need solving on a fresh road plan. Places sorts by squared distance once per filter and never plans a page of routes.

In domain four, entries `0x40020–21` hold two unsigned words of waymark IDs reached but unread. Reading clears the provisional bit. Prior authored discovery banks own the permanent note and prove the visit on older saves too. The visit check uses the same grounded reach as A. Signs store public destinations as IDs at `0x40022–23`. A visit, lead and sign convey different knowledge. Neither reaching a place nor reading a sign grants story evidence or training.

`0x40030` holds one active place ID plus one, limited to copied or visited places. It excludes an active personal flag or bell. Optional `0x40031` preserves the chosen sign key for a place or the bell. A future itinerary, unknown waymark or new public reference protects the banks. Omit zero records and write keys in strictly increasing order, including when a lead, bell and visit coexist. These additions cost at most 48 bytes. Menu filters, insertion order, cursors, geometry and bends remain transient.

## Personal waypoints

The permanent data is four optional signed whole-metre coordinates and an optional active destination. They belong to one traveler. The cursor, zoom, candidate, search and any unconfirmed edits live in `MapDesk` and end when the map closes. A second `GuidePath` holds a preview so a canceled edit never takes the play HUD away from its course. All searches reuse one workspace on the game thread.

* The Brindlewick inset, regional sheets and four waypoint scales sample a 704×1408 RGB image plus a 352×352 eastern crop. This costs 3,345,408 source bytes with no mip chain. Round the endpoints of each crop in display pixels so adjacent views meet. One north-up projection per view positions the road, cursor, route, symbols and traveler. The full chart spans 1,152 m including margins. Zoom windows span 512, 256 and 128 m. The viewport follows the cursor, allowing space to place it at the limits.
* The closest one-metre node on the riding graph within four metres horizontally and 3.5 vertically becomes the candidate. Reject points beyond the surveyed footprint. A shifted candidate has its own preview before confirmation. A direct bearing is labeled separately from a walk. A direct bearing has no dotted line to inspect.
* L2 in a preview, saved flag, bell plan or active walking route opens a read-only trace. Divide the remaining polyline into intervals no longer than 64 m. Sample by cumulative distance. Restore mode and zoom on Back. The map uses the same points as the compass and labels only nearby landmarks the traveler has already seen.
* `pinDirection` replaces the active route and requests a save on a change to or from a personal flag. This includes animal, quilt and People choices. The previous quest ID remains until a story is deliberately chosen. Opening the current page alone no longer abandons an excursion. An explicit flag can show the compass when general guidance is disabled. A walking arch leads back toward FIELD. The bell route ends on the south side of the tower at (−3, −2). Arrival within 2.25 m near the ground ends the detour and keeps every stored location.
* In format 29, domain four entries `0x40001` through `0x40004` are permanently Red kite, Blue shell, Amber sun and Lilac leaf. Store X plus 32768 in the low half and Z plus 32768 in the high half. Entry `0x40010` records the active slot from one to four or the bell as five. Omit inactive and empty entries. The maximum addition is 40 bytes. `safeProfile` derives this record from the current pin and Continue restores the pin once. Terrain loading, a rider or a midair save cannot change how the saved flag is interpreted. Check for an absent active slot, duplicate positions, points outside the world and reserved future values before accepting a record. Other domain four records can be present without a personal flag.

## The salt steps

The 24th journal story uses slot 23. A traveler can start by inspecting any cold lamp or the nest, or by asking Kit or Bess. The four sites form one path. The only flight state owned by the save is the last completed leg. Each active leg has two intermediate points. The fire-tern waits about 8 m ahead. If overtaken or called he can fly at 11.5 m/s. Only a bird at the next post can finish the 91-count response. Leaving range or jumping high cancels it. On a reload, Brass starts at the last safe perch. Once lit, a post stays lit.

* Format 29 domain 2, entry 3 stores the lead, release, three lights and gift as values 1–6. The last step requires a meeting with Bess. The 25 XP and lamp change together. Domain 2, entry 4 stores a painted pair of cups (1 sun, 2 stars), independent of the lights or cottage but requiring both introductions. Reselection updates this single value.
* Contacts 19 and 20 belong to Bess and Kit. The old Quilt tags keep the low 16 bits each. Domain 5, entry 1 appends a byte apiece for later night, dawn and selected dawn bits in that order from least significant. Only the next two positions of each byte are defined. The speaker order on a coat or in a book never supplies a save ID. Unknown future bits are protected. Continue never infers an answer from a visit.
* Both schedules have to be serving tea before the scene opens. The loft can advance the game clock to 12:40 and rebuild all daily positions. The shared dialogue freezes time, like breakfast. Interrupted tea leaves the previous painted pair intact until the player chooses. The visitors' poses, shared camera, high note and current bird path are transient.

## Cottage layout

The editor records where it opened. A direct R1 press in PLAY snapshots the installed fabrics. Back refreshes the play camera and nearest interaction. Opening from the loom keeps tentative colors and returns to the loom. The top-down plan projects the same bay and display anchors used by the preview, and calls `previewPiece` so a move also empties its source. Carpet stripes and diamonds share edges on one plane to avoid depth ties in the overhead view.

The controller's room editor and the seated reader pause simulation. A piece has a permanent ID and either a default place, an explicit location or a storage record. The two original pieces of furniture and three possible gifts have different default places. A later gift yields to any deliberate occupant. For a replacement, set the old occupant to stored even if it started as a default. Moving the new occupant away must leave the spot empty. Draft changes in a local profile, use carried materials before pantry supplies and validate the resulting profile before changing the live one. The recipe, furniture, cost and crafting practice all belong to the same checkpoint. No payment for a preview, a move or a second look.

* Format 29 domain six tags `0x60001` through `0x6000f` use the piece IDs in `src/game/furniture.h`. Low byte 1–6 selects a case, 7–8 a loom shelf, 9–10 a window and 11–14 a nook. Value 255 means put away. Bits 8–9 select straight, left or right for a shelf piece. The presence of a recipe piece proves it was made. Reject two occupants, pieces without their prerequisites, mismatched places and turned furniture. Protect future IDs, places and bits.
* Record `0x60040` uses bits 0–4 and 6 for reaching the end of each story. Validate each against an earned source, including a ship that must have been crafted. A story stays available when its source goes into storage. The second ending for the first tale belongs to Orrin's existing questions record. Sixteen pieces plus their book take at most seventeen pairs or 136 bytes. The bank still fits 4,096 bytes. Never save the selected preview, player pose, current page turn or camera.
* The four seat centers at X ±5.66 m sit in new alcoves beyond the previous walking volume. The chair has a matching interaction on the inside edge. The player's safe standing position stays unchanged during reading. Either companion can occupy a nook without leaving a second follower in the room. The bell watch takes priority. Outdoor following resumes from the ordinary party rules.

## Reusing indoor vertices

Build each static interior once and compare the complete 16-byte vertex through a bounded 4,096-slot lookup. A collision writes a fresh vertex. Preserve triangle order, winding, tint and alpha. Use the raw triangles if reuse would increase memory or a room needs over 65,535 distinct vertices. At most 600,000 input corners across the interiors. One array buffer and one GLES2 element buffer serve the rooms. Rebase vertex attributes per room and draw with 16-bit offsets. Explicitly unbind the element buffer before drawing the horizon from client memory. No index construction during entry or play. The scenery counters include both buffers.

## A House with Legs

A sketch, a visit to the kiln or an explicit look at the tracks at the old boat opens the personal story in slot 24. Older logbooks that already mention the wreck keep their place. The sketch is permanent. A single tap and wet clay are transient. Firing, each accepted exchange and the mast light request separate checkpoints. The spare is derived from the number of exchanges. There is no free-standing quest item to lose. Validate all preceding observations before accepting any paid state. A lamp earned before a deed becomes available when the loom does.

* Format 29 domain 2 entry 5 (`0x20005`) carries the tracks, supper call, glaze, count of exchanges and mast light in bits 0, 1, 2–3, 4–5 and 6 respectively. Furniture 15 uses `0x6000f`.
* Domain 7 entry 1 (`0x70001`) stores the kettle crab sketch in bit 0 and the matching window in bit 8. The older tags 233 and 234 keep their original range. An unknown critical tag must protect both banks even if an older game can still read one.
* The tenth salt observation, ID 39, uses the next bit of `0x30001`. Existing coordinates can fall underneath the new kiln. Restore to a nearby landing. Keep an existing personal flag's exact position on paper and use the nearest safe approach for its compass and preview.
* Reuse the 27 terrain samples on the camera arm. Track the maximum slope from the lower cloak to the nearest safe height above each ridge. Compare with the lens after ground lift. The salt bank can obscure the traveler halfway along the arm, while the slope behind the school supports the lens at its far end.

### Format 29 capacity

The 0.61 wardrobe uses one optional domain-eight record `0x80001`. Four four-bit fields hold build, trim, streak and cloak sign in order from the low end. Omit all-zero defaults. Unknown values and upper bits protect the bank. A known sign without the corresponding friendship, hatching or kiln outcome fails validation. A traveler's equipment and face remain in their original fields.

The 0.67 x86_64 build uses 692 bytes for a Save and 10,008 for a Game. The encoded base including header and check is 96 bytes. The writer's conservative upper bound adds 159 eight-byte pairs for a total of 1,368. Settings have a separate 84-byte bound. Both 28-story banks from 0.67 Odyssey use 888 bytes. The bank limit is 4,096 bytes, leaving room for 341 further pairs beyond the upper bound. The compile-time assertion in `save.c` includes even records that cannot coexist. These figures exclude filesystem allocation overhead.

The 0.69 x86_64 build uses 736 bytes for a Save and 10,560 for a Game. The base is still 96 bytes and settings still fit in 84. The conservative encoded bound is 1,448 bytes (169 pairs). The 4,096 byte bank still has 331 pairs of headroom. Both banks after the 31-story controller journey used 936 bytes.

After 0.69, `StoryPages` groups append-only story IDs in blocks of 31. Completion and evidence are still derived from facts. Only copied leads need space in the bank. Record `0x40011` keeps its 0.69 bit assignments. `0x40012` starts at ID 31. The high bit stays reserved in every word, so the old future-data test remains meaningful. Missing words are empty. A new word costs eight bytes on disk only while in use. Fifteen tags before `0x40020` allow 465 stories here. Other content budgets are independent.

The 0.73 x86_64 build uses 836 bytes for a Save and 11,696 for a Game. The upper bound is 1,672 bytes including the 96-byte base and 197 pairs, with room for a further 303 pairs. The bound now counts the two recovered-goods words, all five Bellbough records and both new contacts. The byte writer stops at the bank limit. A second check against the schema bound precedes the checksum and the existing decode check. A [0.72 traveler](../validation/14-071.md#073--the-second-knock) grew from 1,136 to 1,184 bytes on completing the new chapter.

The 0.74 x86_64 build uses 860 bytes for a Save and 12,560 for a Game. Five work records raise the bound to 1,712 bytes and 202 pairs, with room for a further 298. A finished 0.73 traveler who takes every kind of work grows from 1,176 to 1,216 bytes.

The 0.75 x86_64 build uses 916 bytes for a Save and 15,688 for a Game. The name, ledger, Owlhold and two new contacts raise the bound to 1,824 bytes and 216 pairs, with room for a further 284. A finished 0.74 traveler grows from 1,216 to 1,272 bytes with a name and an opening guess, and to 1,280 after the first road at Owlhold.

The 0.76 x86_64 build uses 936 bytes for a Save and 16,000 for a Game. Three March records and two contacts raise the bound to 1,864 bytes and 221 pairs, with room for a further 279.

The 0.77 x86_64 build uses 992 bytes for a Save and 16,800 for a Game. Ten records for the lamp road raise the bound to 1,944 bytes and 231 pairs, with room for a further 269. A finished 0.76 traveler grows from 1,320 to 1,328 bytes with the first print.

The 0.78 x86_64 build uses 1,012 bytes for a Save and 18,472 for a Game. Six records raise the bound to 1,992 bytes and 237 pairs, with room for a further 263. A finished 0.77 traveler grows from 1,352 to 1,360 bytes with the first water door.

The 0.79 x86_64 build uses 1,020 bytes for a Save and 20,592 for a Game. Two records raise the bound to 2,008 bytes and 239 pairs, with room for a further 261. A finished 0.78 traveler grows from 1,368 to 1,376 bytes with a lesson in Frost.

The 0.80 x86_64 build uses 1,032 bytes for a Save and 22,880 for a Game. Two history records and a new contact raise the bound to 2,032 bytes and 242 pairs, with room for a further 258. A finished 0.79 traveler grows from 1,384 to 1,400 bytes with a first visit and a word with Thistle.

The 0.81 x86_64 build uses 1,056 bytes for a Save and 23,696 for a Game. Three records and three contacts raise the bound to 2,080 bytes and 248 pairs, with room for a further 252. A finished 0.80 traveler grows from 1,400 to 1,416 bytes with a look round the inn.

The 0.82 x86_64 build uses 1,072 bytes for a Save and 24,976 for a Game. One record, three contacts and a piece of furniture raise the bound to 2,104 bytes and 251 pairs, with room for a further 249. A finished 0.81 traveler grows from 1,408 to 1,424 bytes with a first look at Emberfall.

The 0.83 x86_64 build uses 1,092 bytes for a Save and 26,744 for a Game. One record, three contacts and a piece of furniture raise the bound to 2,144 bytes and 256 pairs, with room for a further 244. A finished 0.82 traveler grows from 1,400 to 1,408 bytes with a first look at Hushwater.

The 0.84 x86_64 build uses 1,104 bytes for a Save and 27,808 for a Game. A finished 0.83 traveler grows from 1,432 to 1,440 bytes with a first look at the beach.

The 0.86 x86_64 build uses 1,128 bytes for a Save and 30,240 for a Game. A finished 0.85 traveler grows by eight bytes when Quill asks about the chairs, from 1,488 to 1,496 in the fixture.

The 0.85 x86_64 build used 1,124 bytes for a Save and 29,056 for a Game. A finished 0.84 traveler grows by eight bytes with a first look at the city, from 1,456 to 1,464 in the fixture.

The current 44 question contacts have one word apiece. Each can remember 31 topics with a smaller authoring limit. Reserve furniture entries 1–63, then a separate key for the reading record. Keep the next survey independent of the existing masks. An extra 100 contacts and 200 one-word quest states would cost 2,400 bytes in a full save even before new furniture. Pack simple completion flags in groups. Keep complex state sparse. A thousand separate object keys would exceed the bank. Reassess the bank bound and older-reader protection before adding those records. No introduced data requires a wider bank yet.

<!-- retained text ends -->

[Current page](../../ARCHITECTURE.md) · [Contents](README.md) · [Previous](passes.md) · [Next](interiors.md)
