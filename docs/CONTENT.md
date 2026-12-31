# Authoring continuous Hearthvale

Edit [hearthvale.json](../content/hearthvale.json). Coordinates are metres. X increases east, Z north. Brindlewick has its original origin. Greywater is a line from west to east with a 7 m collision strip, a pool around Osier and a 19 m shelf above the eastern falls. Bridge entries give crossing X. The dry arch east of Gannet Farm crosses the old cut.

* Roads have a unique key, half-width and connected waypoints. Meet another route at an identical waypoint. The compiler checks connectivity back to the village. Lanes guide ground paint and foliage clearance. They do not constrain walking.
* Places have a permanent number, matching C symbol in hearth.h, model kind, X, Z, half-width, half-depth, title and observation. Depth zero means circular. Width zero leaves a crossing open. Never renumber a published place. Tag 227 owns the first 24 places. Tag 244 owns the southern six, starting with bit zero for ID 24. Discovery and inspection are separate from quest progress. Keep these IDs stable as new catalogues are added.
* The survey checks IDs, names, types, positions, bounding sizes, gradients, crossings and links. It emits immutable quantized pages and a C table in build/geography.inc. Each plant has one 4 m owner square. A separate row mask keeps ground detail off roads. Seeded detail stays identical across loads. Keep all generation at build time and compact mesh construction independent of arrival order.
* A new model needs matching geometry at both distances in wayside.c or roadworks.c. Place animation in countryLife. Keep ordinary ground geometry independent of transient player state. The collision footprint comes from the same table as the visible building. Check both the uphill and downhill approaches.

Check both tree silhouettes from the air and at street height. One close patch has room for 8,000 triangles **including** its middle-distance foliage. Keep distant samples on the shared sheet, with the same heights on both sides of a page. `make check-visibility` compares the same cameras with and without static visibility rejection. Compare tree detail changes separately with the ridge and wedding tours.

Run `./build.sh test` for sign and edge tests, full lane clearance at 20 cm intervals, old profiles, command routes, graphics and cache budgets. To review a change, use `./build.sh desktop && ./build.sh trace` then `python3 tools/tour.py --route longroad --out build/longroad`. The gallery is made by playing the route with the offscreen SDL driver. Use the full-size images to check contact, prompts and legibility. The 352 px journal chart in build/chart.png is painted from the relief, roads, river and village. Neither the authoring files nor a Python installation are required on the handheld.

## The mountain pass

Add height knots to `WATCH_GRADES` in `tools/bellcut.py` when editing the Laurel Stair, cart road or either cut between them. Each meeting point needs a common grade. The height compiler blends the first slopes into Greywater. Keep the court at 72 m. When editing a `last_watch` entry use kind, X, Z, half-width, half-depth and wall height. Towers use their radius for both horizontal values. Preserve a passage under both arches. The C bake includes the piers in routes and the artist’s arch dimensions live beside the collision shape in `hearth.h`.

Use IDs 40–47 for the first eight discoveries on the pass, with the next free bits in the same [east record](archive/architecture/signs.md#terrain-at-the-last-watch). Stage the view in `watchCamera` at the actual location. Verify what the player reads against the physical object, particularly the lowest cup rim, the interrupted circle and the shape inside the frame. Try both `--width 320` and `--width 480` with `tools/tour.py --route watch`. Use the same evidence in question prerequisites. Recheck the visit in either order.

## The Bellcut

The four entries in [bellcut.py](../tools/bellcut.py) define sheet origins in signed 32 m cells and cell counts per side. Keep C `pageIndex`, the draw sheets, the survey bounds, the atlas and the signed Z offset in agreement. Do not allocate cells for the empty corners alongside the southern road. The height compiler evaluates the same point for adjoining pages. Preserve the two-metre seams at Z −232, Z −488 and X +256, even in coarse views.

For `salt_run`, `winch_path`, `pipe_road` and `wick_lane`, put a height in LEVELS for each waypoint and meet the adjacent lane's grade at a fork. Keep each rise below 74 cm per metre. Towers use level foundations. Keep the cable's 24 sections under midpoint ownership in `src/render/bellcut.c`. Check the halo of the anchor cells from the heights and the gate. A near shelf for the camera is as important as clearance for the traveler.

Run `python3 tests/survey.py` and review the `bellcut` route, especially `edgeLook`, `moonGate`, `runner`, `lintel` and `scrollSouth`. In the chart **L1 / R1** resets the selection to show the requested sheet. Browsing a place returns to automatic focus.

## Brindlewick itineraries

Edit `content/brindlewick.json` (schema 1). One record per resident gives a walking speed in m/s, named work stations and timed departures. A station has world x, z, facing in radians and the text in the People page. Departure times are 24-hour village time. Start at the original station at 06:00 and return to it before the next dawn. Add points to the optional third column to walk around walls or turn onto a bridge. A path leg must be at most 24 m. The compiler derives a tick of arrival per point by distance and speed.

`make headless` generates the bounded C table with `tools/routines.py`. Run `python3 tests/routines.py` for schema checks. The unit route checks the first station against the original site, every moving step against real collision and other residents, the 24-hour wrap, and stopping and resuming around the traveler. `./build.sh test` also plays an ordinary day with camera, interactions and save/reload. Update `tests/livingday.c` to visit a changed itinerary when revising a route. The two western workers use their own site IDs beyond the original ten. Use `actorIndex` for the runtime neighbor array and `residentAt` for a People row. `tests/signposts.c` exercises Eda and Jory on foot and on Rowan for 24 start times each. A field site beyond the central flood test must have a real approach test.

### School and voices

The old Osier pupils reached the dry span by boat. A cart took all seven to a second school in Willowwood. Nell and Jory sat together. The teacher rode with them. Veil is Nell's grandchild and Eda is Jory's. The seven stops outside the village and their walking lines belong in `brindlewick.json`. The blue twine follows the trees behind the school to the wagon. Edit its attachment points and static joinery in `src/render/glass.c`. Keep the ground beside the line walkable. The closer of the worker and the wagon need not decide which action is available.

The teacher is Miss Lark. The hull identifies her bird as a parcel carrier. The chalk drawing lacks the key. Keep the name on the hull legible on dry land, regardless of the water choice. Seven books, seven pairs of shoes and seven lamps go with the seven pupils. The eighth light belongs to their teacher.

`content/osier-class.json` schema 2 gives each of three rings a permanent slot, short name, signed bend in eighths of a turn and six-digit RGB color. `tools/classroll.py` checks the source and simulates the ray out to the eighth stop. The window, hint and result share this table. Changing the source or bends after release needs a migration for old rotation bits, even if the path still connects. Edit the three names and colors without moving their IDs. Run `python3 tests/classroll.py` and `./build.sh test`. Review the wall and glass at 320 with `python3 tools/tour.py --route lark --width 320 --out build/lark-320`.

Keep each speaker's patch ID stable in `src/game/memories.c`. The two sides must fit in three lines with the speaker's name. Review the speaking pose, the prompt and the coat. The 16 bits are now used. A seventeenth speaker needs an extension across the three masks and the patch geometry.

```sh
./build.sh trace
python3 tools/lines.py glazier ferryman --out build/tellers
python3 tools/tour.py --width 320 --route visitors --out build/visitors-320
```

## Osier and the Toll House

`content/osier.json` schema 1 names existing waymarks and lanes. Each clue provides a fact and a short reading. Keep one reachable journal lead in each category. Bearing IDs are permanent individual bits 1, 2 and 4. A bearing defines a target, a name, riddle, optional hint and sight height above the local surface in metres. Clear the view in `tools/region.py` and verify all three sightlines at 480×360 plus the native overlay.

The three listed lanes get lamps when the road reopens. Tippet's schedule uses game minutes, road names and zero-based point numbers from hearthvale.json. Repeating a point creates a stop. The return mirrors the 90-minute journey. Check the schedule whenever road points change. `make headless` compiles the tables and `python3 tests/osier.py` exercises invalid content. Use `python3 tools/tour.py --route unmarked --out build/unmarked sightSheaf sightReed sightWheel wren` after the desktop and trace builds.

## Paper Lock

Edit `content/paper-lock.json`. The grid starts in the southwest corner, three cells across and four up. Each basin has a permanent ID, short name and starting level 0–2. A gate joins two edge neighbours in either direction. Local player input uses levels 1–3. A press at a lift cycles the drum in one direction. At the final dock a replay returns to the start.

`tools/paperlock.py` searches from launch, then walks the directed edges in reverse from every reachable delivery. It emits a gate mask, turn weight and name for each basin, plus one hint byte per possible state. The runtime calculates legal moves independently and checks the table on load. Altering IDs, initial levels, lifts or edges affects saved states. Keep the old plan or migrate its reachable states before shipping such an edit.

`make headless` compiles the plan. `python3 tests/paperlock.py` rejects malformed and unreachable plans. The C unit suite independently explores legal inputs, compares reachable states and follows the hint from each one. Both command routes use the real entry, release, replay and save systems.

## Walking routes

`make headless` builds the host tool `tools/footpaths.c` from the same terrain, trees, gates and collisions as the game. Its output in `build/footpaths.inc` is generated. Edit the source geography or fixtures to fix a closed approach. Leave enough space at a door for both a walkable point and a clear line to select it. Check visual clearance, too.

The same build runs `tools/passes.c` on the outdoor graph. A new pass needs enough width along and across the route. The bake checks its own crossing records and access to the border of each 32 m square. Use `make check-map` after editing a mountain, bridge or cliff. To inspect the longest paths, set `MAP_REPORT` to a new disposable CSV path before running the check. Keep the old approach in the tests when adding a new survey.

A named discovery should work from every other discovery. The unit suite checks the generated routes between pairs, then follows the actual HUD turn points to interaction range in the valley and underground. Add new entrances and destinations to `tests/signposts.c`. The command replay `postmark` also checks real objective changes, conversation, play, map and reloading.

## Regional gate signs

In src/game/roads.c every threshold needs a partner, inward direction and clear approach on both sides. The far site's area determines the emblem in src/render/countryside.c. Add a distinct two-sided enamel shape when introducing another destination. Preserve 2.085 m post offsets and test both riding and landing on either side. Rerun detour and check the named arch images. Inspect the GLES geometry high-water mark before adding to the legacy 3.5 MiB slots.

## The class at Osier

Edit `content/osier-class.json`. The slot follows the pupil across reordering and indexes the packed save data. Never reuse a published slot. `tools/classroll.py` compiles the seven names, wishes and suggested folds into a read-only table. Use printable short dialogue up to 48 characters and a fold of sun, swan or moth. Check all wishes on the folding page at 640×480. Test malformed edits with `python3 tests/classroll.py` after building.

## Habitats

Add a den to `content/habitats.json` as `[key, area, species, x, z, scale, district]` in schema 3. The 16-bit key is permanent. The list may change order. Each species needs at least one den in the landscape named on its guide page. Match the symbolic species and primary area tables in tools/habitats.py and src/game/wildlife.c. The first four sketches share the older Ivi quest. Keep their positions, reward and IDs stable.

In the same file add `flowers` as `[key, area, host, x, z, district]`. Choose MEADOW for Orchard fans, REEDS for Bell darners or ECHO in Blackroot. Put them at least 4 m apart with space to watch and a clear approach. Keep the historical ranges in nectar.c when adding homes. The compiler includes a 24 m border around each FIELD page. The runtime may inspect up to fourteen patches at a time. Check both times of day, ground contact and a quiet line of sight with the real camera.

Keep the home clear of walls, trees and steep banks. Walk the approach on foot. An owl needs a clear loop above its rail. Run `./build.sh test` for order, capacity, clearance, roosts, movement and guide limits. The compiler rejects overlaps, missing homes, off-map points and more than 14 residents in a window. The current peak is 14. Keep the authored district valid for that landscape in `DISTRICTS` and the historical species ranges in `folio.c`. Allocate new district IDs for new ranges that an earlier reader would reject. For distant guidance it bakes a shortlist per cell and species. A den farther from the entire page than the farthest corner of another den cannot be closest. Clip each candidate to its nearest-point region on the survey page. Keep points on a bisector, including one square metre of slack in the squared distance comparison. The runtime compares the remaining candidates at the actual player position. The unit route checks those results against a full search near corners, edges and centers.

To review call placement, draw the animal, open its page and press X. Listen for a quieter answer within 25 m after 55 ticks. Move away and try again. Ambient owl calls are nocturnal. A deliberate imitation can get an answer by day.

## Mallow's post

`content/procession.json` contains the walk through three existing stops. In a path, use `[x,z]` for a shoulder or `["south_lane",8,6]` for a stretch of painted road. The numbered road nodes are inclusive and can run backwards. The two paths must meet exactly at the hawk. The beech stop stays outside the playable ring. Keep the approach clear for a rider.

`tools/procession.py` builds two tables of normalized distance. It rejects unknown lanes, gaps, tight reversals and legs over 255 m. `tests/procession.py` also checks that changing the order of independent lanes leaves the result identical. Replay wedding on foot and odyssey on Rowan after editing either file. The unit run checks both lanes with a 0.58 m clearance probe and every edge of the circle. Recheck the six-hour circuit and pace when changing distances.

## New controller routes

Add a lowercase route name on its own line in [tests/routes.txt](../tests/routes.txt), a dispatcher case in tests/adventure.c and a reload assertion in src/platform/replay.c. Give each route named moments with `mark` for the tour viewer. `tests/run.sh` and `tools/trace.sh` allocate a fresh profile for each run. The same list drives recording, benchmarks and the package manifest. The adventure uses two processes. Visor inserts a real camera change into Inscribe. These two exceptions are handled separately.

Run `./build.sh trace` then `python3 tools/tour.py --route score --out build/score` after a desktop build. A complete tour verifies the reload. `./build.sh check-routes` checks every route in a new rendered process. Selecting individual frames only runs to the last requested frame. Use a measured route with `ROUTE=score WIDTHS=480 ./build.sh benchmark` before adding handheld measurements.

## Gannet Farm

`gannetEwes` in src/game/fold.c owns the clover beds, stalls, daily pasture and ribbons. Keep the order stable. These are the identities of tags 241–243. Test start, return and the full walk with `pastureChecks` in tests/pasture.c. Check the flags, the bell colors and space for a group of three in src/render/pasture.c. Keep the ribbon colors on the barn in step with the ewes.

`tools/flock.py` authors the curled horns and plaits on the cloud lamb rig. `tools/stag.py` supplies a separate woven throw. Run `ROUTE=pasture ./build.sh capture` to review against the morning light and `python3 tools/tour.py --route odyssey --out build/odyssey threeOnFoot freshBlanket` for the mounted views. The short route has a different starting character from Odyssey.

## Split rails

Each run in `content/hearthvale.json` uses `[first x, first z, step x, step z, spans]`. A run of three spans has four posts. Put a path through a field by splitting a run. Leave more than 1.67 metres between ends. Red bands mark the gateposts. Keep each run under 24 m or exactly 24 m. Leave at least 0.8 m beyond the full painted road and respect buildings and the rim. The compiler checks the lane every quarter metre or less.

Run `python3 tests/rails.py` for layout rejection. The headless tests sample every span, a post and midspan in both directions. Review `hedges` for an uninterrupted approach, reload, return jump and landing. Keep the clover meadow free of posts so format 27 ewe positions remain legal.

## Story so far

Read the [writer's continuity notes](NARRATIVE.md) before changing facts. A plate in src/game/recap.c has a visibility condition, numbered illustration, associated story ID, short heading, memory and open question. The condition must imply an existing journal row. There is no fixed timeline of discoveries. Link to the next task via questStep, with a check for completed stories. The reader's map pin and active quest survive until they explicitly choose another one.

Keep large headings to 354 pixels, memories to six lines of 354 pixels and questions to two lines of 529 pixels at the native UI size. Stick to printable ASCII on the panel. Author the matching relief print in tools/chapters.py, which draws a 5×5 sheet of 168×192 RGB panels in 0.73. Keep the 22 story prints in reading order and the three inspection panels at the end of the atlas. Inspect build/chapters.png and render the actual book with `python3 tools/tour.py --route odyssey --out build/book dawnCard songCard roadCard waterCard classCard goldCard flightCard cityCard foxCard storyTypes mealPrint letterPrint coastPrint`. Verify the order in tests/graphics.py. The story list groups pages by purpose in src/render/contents.c.

The route harness asks for every visible page at each checkpoint. The twoRivers fixture in tests/homestead.c covers conversations in both channels before and after Jory and the window. The return route reads the old format 16 record in two processes. Include a case where the player has yet to meet the person a new line would name.

## Conversation book

Edit [content/conversations.json](../content/conversations.json). In a speaker record keep the same permanent ID, site and topic slots. Move topics to change presentation order. Never recycle an ID or slot, and keep an earlier question available under its original conditions. Save format 29 uses slot zero to record the meeting.

Use at least one open question per speaker. Give every topic a short prompt, a first reply, a return reply and a permanent evidence condition. `after` names up to two topics heard elsewhere or earlier. Consider what this listener can know before the traveler arrives. For example, a dragon can remember the wool of a flying cap. Orrin can only answer a question about that flight once the traveler heard it from the dragon.

Run `./build.sh headless` to compile the C tables and `python3 tests/conversations.py` after a desktop build for the native font checks. Up to twelve prompts per speaker appear four at a time. Prompts get 468 px. Both replies must fit three lines of 560 px. The compiler checks missing or cyclic references and impossible combinations of river choices. A change to evidence needs a matching check in src/game/conversations.c. Re-run social and odyssey from empty directories and readerChecks on real format 28 data.

### Answers that change

The world moves on and an old answer can start to sound wrong. Add `"later": {"when": EVIDENCE, "say": "..."}` to a topic and that line replaces both replies once the evidence is true. The question, its slot and what the save remembers stay the same. Use it for something the speaker must have noticed, such as a raft that has sailed, a lid that has come off or the bell rung at home. `RAFT_SAILS`, `LID_OFF` and `DAWN_HOME` cover those three. The line obeys the same 145-character limit and must differ from both replies.

## Copper post

Keep the curve in src/game/cable.c. The field artist uses wirePoint and wireHeight in the two distance bands and the ride uses both functions every tick. Changing either dock requires clearance checks along the full route, including the roofs. Keep an unobstructed walking approach within inspection reach.

The three painted pipes are indices 5, 3 and 2 in increasing height. Each needs a permanent bit, word, color, shape and matching pitch in the glass. Their world order reverses from the north. The `line` route covers the windows, brake and voices. The `odyssey` route uses the second brake solution and opens the Leafwing. To inspect the controls, render `counter balanced rainPipe pipeKey wickKey address hanging copperAir` in the first route. The evidence predicate CRADLE_POST requires the letter, so it cannot be satisfied just by passing under the wire.

## Southern coast

The six tracks of Saltwake use `SALT_GRADES`. Grade the entire width through each bend. `salt_houses` holds X, Z, half-width, half-depth, height and roof palette 0–2. The house foundations, paths, chart, collision and both scales of scenery use the same footprints. Keep the alleys clear for Rowan. These homes are exteriors. Only the nine entries in `places` carry discovery IDs. Keep the wind cup, the two bells and the Daymark recognizable at both scales. Check the route `saltwake` through `firstBrine`, `lanternRoad`, `windows`, `causeway`, `wholeCoast` and `dayPin`. Inspect the coast from either side of the seam and compare the 14 named outdoor frames against full submission.

## Chart and waypoint checks

Move homes in the source geography. `tools/atlas.py` reads the surveyed village footprints and road curve from `build/survey.txt`, the same lanes as the village painting from `tools/lanes.py`, and the coast and crossings from the regional document. The chart hides undiscovered names. The inked buildings are silhouettes, not promises of accessible interiors.

Compare `villagePaper`, `byLoft`, `walkPreview`, `southBeyond`, `wholeJourney` and `remembered` from the `flags` route. Inspect the projection at all four scales and both outer edges after a geography change. Keep existing flag slots stable. Run `make check-map` to sample directional reachability. For any new crossing, also walk it with the actual controller command loop and check the route after a cold load.

## Saltwake visitors

Keep the stable contact keys distinct from the quilt positions. Itineraries in `content/brindlewick.json` can use the third survey. The tide court, kite reel, loft, salt pans and tea table have different walk clearances. Confirm two separate work positions at lunch and recheck the 12:40 wait after any move. Verify mid-route greetings, a return from another landscape, both inquiries about Brass and the case of the rider arriving first.

The apron, goggles and cap use the villager palette in `src/render/people.c`. A named dye can exist only on the player's equipped livery. The desktop rig checks every facet against its actual initialized palette in the pose tests and replays. Use `python3 tools/tour.py --route tern --out build/tern` to compare the three lamp closeups with the tea conversation. Keep `tools/readalong.py` in sync with changes to dialogue markers. Wait only on a menu or a conversation.

## A story before bed

Edit `content/bedtime.json` and compile with `tools/bedtime.py` through Make. Match the permanent bit to a source in `PAGES`. Leave room for the optional ending of the first story. Each tale takes two to six pages including any postscript. Write a single short paragraph per page, up to 145 printable ASCII characters. Inspect line breaks on screen. The book is fiction within Avarra. Keep the family memory that supplies the last page separate from the historical evidence the player has found.

Append new furniture with permanent numbers in `src/game/furniture.h`. Set `.nook` only for large pieces in `room.c`. Add the source and cost, an original model in `joinery.c` and a reason to revisit its maker or the place it came from. Preserve existing shelf and nook addresses. Use `decorator` to check a design before and after making it, leaving it in storage and returning. Check old gifts in `tests/fixtures/room-058.hex` and the all-story cottage at the end of `odyssey`. Keep the door clear from every reading seat.

## Borrowers on the west shore

Eleven dens in `content/habitats.json` supply the eighth guide page. Keep claws in front of the body as the legs move sideways. Walk from the old boat and approach each shore without a quest. The fixed occupants on the table are Button, Pin and Old Bell from left to right. Keep the exchange order in `src/game/pottery.c` and share the fitted pot dimensions and glazes between the wheel, the three occupants and the cottage shelf. Firing is the one irreversible color choice. Let the player inspect it beforehand.

Discovery 39 belongs to the Borrowers' Kiln. Preserve the old hull ID. Add sightings and questions without assuming prior lamp or letter progress. Compare `kettle` (first trip, Honey) and `odyssey` (after tea, Plum). The kiln-first case and all 64 shapes are in `tests/pottery.c`. Check earlier flags with `tests/fixtures/kiln-059.hex`.

## The sailback hollow

Keep the skin on the cart road, a readable trail to the kid, and a clear line for a sunhart all the way to the kite drum. The last print and the copper rope should touch the same patch of road. The reel, kid and perches use `sites.c`. The molt stays in `hearthvale.json`. Edit `wingPath` once for the cinematic flight, ride and map. Check the mountain clearance in both directions. Use `sail` to review a missed grip, the clean sweep, the low climb through trees, both sides of the gate and the inset.

Author related questions in `content/conversations.json` and chair stories in `content/bedtime.json`. Use permanent evidence. Len can give the toy before the cottage deed. Test both a saved display and a stored piece with a finished book. `odyssey` takes the other approach on Rowan, follows the return conversation through the toy, reads the last leaf and goes back to ask about it.

## A room in the Watch

A threshold has a place on both sides in `src/game/sites.c`. Author the pair and the landing clearances in `lastwatch.c`. Check positions and camera headings on entry in each direction. Use the same coordinates for the signs on the floor, `footSeal`, `sealCenter`, interaction geometry, map and shadow. The hall climbs to the royal dais. Tables, benches, walls and pillars need matching sight and movement tests. Use `watchstone.c` for the static kit and the two `afterlight.c` files for the moving parts. Keep the seated guest, forge hammer and writing press in the room where they belong.

Check first visit by any door. Check the unarmed approach in `refusal` and the forge first in `odyssey`. Keep optional evidence separate from completion. Compare `watchSupper`, `boots`, `twoGuests`, `guestPrint`, `fenShield` and `fenRecruits`. The original paper, shepherd and guest woodcuts live in `tools/chapters.py`. Coordinate tile dimensions with the recap renderer and the three-line question budget before adding further prints.

## Bell board and lamps

For a story beyond the first shelf, give its stable ID a short handwritten notice and a precise first action in `src/game/notices.c`. Explain a prerequisite before redirecting. Route to something actually available in a fresh game. Keep personal knowledge in the evidence test, separate from copied notes. Test without reading, browsing and backing out, following with and without the fitted map, visiting independently, reloading and completion. See `tests/notices.c`.

The four cut-paper patterns come from the corresponding species. In the list keep Draw first, Ready and Hanging separate. Let A find the animal when a drawing is missing. Acquiring a second drawing must never clear a lamp. See `tests/naturalist.c` for the route using two patterns and `tests/odyssey.c` for the reply from Tor. The paper tree uses the same earned-piece test before and after the deed.

## Work slips

Jobs live in one table in `src/game/jobs.c`. IDs are permanent and stored in saves. The five slots are shared by the village and [the wardens' board](#the-lamp-road). Keep the original assignments available as others open. Give each a client, a request, a reply, pay from 6 to 14 and a goal for every step. A commission that asks for a decision or a rank can pay up to 32, and needs a row in `commissions` too. Its clues must point to one answer in every version, and a wrong answer pays half. `--proof-book` checks that all text fits the slip and the compass line.

Keep stops and goose lanes on open ground, clear of story evidence. Pay for gathered goods must fall between Vico's buying and selling prices, or the board becomes a coin machine. Give each stop its area. Only a den lists two encounters past `ASH_WOLVES`, with no XP, coins or story flag. The fifth slot can instead listen for two sketches, two ordinary Crypt victories or one final-round win. Use the activity's existing success event after acceptance, with no extra enemies or second activity reward. Keep both offer rotations reachable, preserve a held job through travel and load, and distinguish a signed slip from a paid one. `tests/jobs.c` checks all of this. `softprints`, `twosounds`, `loosescrew` and `shortstraw` exercise the four commissions. For the old village slips, `bounties` and `wolfpack` are the controller routes. `wardens` does four jobs from the second board.

## Signed roads

Edit `content/signs.json` alongside `roads` and `places` in `content/hearthvale.json`. A destination uses the permanent waymark key, a public name, two to six carved capitals and a short direction. BRINDLEWICK uses the existing bell route. Preserve the public aliases since earlier travelers can remember them. Leave private discoveries unlisted.

A fork has a permanent positive key, title, post position, exact junction coordinates and two or three arms. An arm names a destination, a lane through that junction and which way to walk along the lane (+1 or −1). Keep the key and arm destinations stable. The road graph uses shared points, including at switchbacks. Crossing paint alone doesn't join two lanes. `tools/signs.py` validates the design and generates the local collision index, letters and directions. Run `make check-map` for all posted journeys, including Rowan. Check both faces of each new arrow in play.

## A song on a road

`tools/coaster.py` walks ox_cart in reverse, follows the charcoal link and turns onto oat_road. It cuts a curve 3.5 m back from each corner and measures the result by chord length. Author a bend on the original line, keep the six keys in their established order and check the generated hand sequence against the view from the seat. Keep the birch stand clear of FIRST_HIDE. After a terrain or lane change run `barley`, `watch`, `sail`, `odyssey` and `make check-map`. Inspect redBrake, rightHand, inTheHem, gannetReturn and sixBrakes at 640×480.

## Beneath the Watch

The two new stories have persistent quest IDs 29 and 30. Their clues on the bell board point to the first unfinished prerequisite. Keep the journal's evidence, navigation targets and map plan in agreement when adding a room. The ridge landmark **The Meridian** is outdoors. The new room is **The Noon Cage** (internal area 27, `MERIDIAN`).

* `orrery.c` owns the two rails, three intersections, windlass and final sky wheel. `skystory.c` owns route and hint choice. Check each change against the actual chart in `skyvault.c`, the room geometry in `vaulthouses.c` and each drawing in the story book. The rider's letter is optional.
* `vesper.c` resolves a lock exactly once for a reflected ray or a successful break. Keep the visible lanes, mirror footprints and the safe line consistent between simulation, `meridian.c`, the map and HUD. The articulated form in `sunheron.c` has a dedicated pose budget. Small-animal palettes don't apply. Test both the armed and empty-handed routes.
* `hourwell.c` pairs the voices and handles the spring. `lastorder.c` chooses journal instructions. In the conversation book keep Fen's two final answers mutually exclusive, Una's experiment behind Orrin's explanation, and Rime's memory behind the rider's letter. Check both the outfit preview and the cheaper traveling mesh in `tools/livery.py`.
* `tools/readalong.py` adds hands-off time only to open text and book pages during recording. Leave real-time arrivals, threats, stuns and moving mechanisms intact. `orbits`, `vesper` and `odyssey` exercise the upper, full peaceful and armed journeys respectively.

## The Underfair

* Place the two road clues and both stairways in `sites.c`. The old school punt has its own approach. Change the signs and the near and far structures together in `weighhouse.c`. Each boot sole samples the bank at its corners. At 320 wide check the missing stud and all three feet of each beetle stride.
* `amber.h` fixes six weights in order from one to six. A hook and a weight are different constraints. Check the counter dots, basket signs, chart, messages, pitches and cargo model together. All 4,096 occupancy pairs run through the same validation as the bank reader. A solved crossing is irreversible.
* Follow a new clue from the slip in `notices.c` through `amberstory.c`, both approaches in `amber.c`, the exit state and the moved speaker on the People page. Hobb and Iris also have two quilt stories each. Keep the alternative introduction when Hobb is the last person met.
* Check `amber` and `barge` with the [capture commands](BUILD.md). Compare `marketStairs`, `lastBundle` and `twoLamps` for the shoulder camera, then `pennyWaits` for the changed direction. Check the genuine 0.69 return in `tests/migration.py`.

## Iris's trading lines

* Keep the order of `runs` in `src/game/freight.c`. The row is the permanent agreement number. Sign keys, existing visit records and the landing points are separate. Check two-way travel at every hour including after a reset. Preserve the ability to walk, supply a stop and ride home without booking an outbound seat.
* Check both supply offers with the pantry discount applied to all five retail prices. Pay for a delivery once, never on opening a panel. Exercise a full purse, empty pack and a full stack. Recheck all Vico recipes as well as the direct sale prices. Measure costs with the actual traveler journeys in [validation](archive/validation/13-069.md#070--six-feet-trading).
* Use `content/conversations.json` for the family and witnesses. `IRIS_RULE` requires the actual inscription. New questions can depend on it across speakers. Leave both order-specific answers hidden if an older save knows neither. The wool handoff is a sequence of remembered answers, so re-reading a question never hands out extra wool. Exercise the final panel and the lamp with `basket` and `odyssey`.

## The bestiary

Edit [the field register](../content/fieldbook.json) in any order. Give each subject an append-only `id` matching its enum and a unique C `key`. Add exactly one corresponding illustration to [fieldink.py](../tools/fieldink.py). Make a pose, silhouette and environment an observer can recognize at 248×216. Use the established ink palette. The compiler binds the name, classification, place or identifying sign, opening observation, next research hint and answer to the same plate. For the first eight it borrows the established name and body text. Portrait names follow the pet's nickname.

In `folio.c`, select evidence for both stages. Require only knowledge the player can actually acquire. A captured, defeated or rescued subject must remain available to an older profile. A secret must stay out of every tab until discovered. Validate the authored poses against the game and test reading hints before and after the interaction. The `leaves` and `odyssey` replays exercise both small and well-filled books. `python3 tests/folio.py` after a desktop build verifies text fit and compression boundaries. Use `--proof-book` to test actual displayed color and opacity.

### The white stag

Keep the 15 `whiteTrail` points in [listener.c](../src/game/listener.c) in order. Stops 4 and 14 face the copper and the hollow. Their numbers persist across visits. Verify the swept path, tree skirts and traveling camera together. Keep the drum call legible with sound off. Check all three rising marks on the moth, the field note and the tapping prompts. A wrong first tap must lead back to a low note. Preserve the early copper and hollow branches.

Ivi uses slots 5–7 and Wick 4–5. Check the direct approach in `listener`, both conversations in `odyssey`, and the saved bend before editing the route. Match the new antler tips and moth anchors in `tools/stag.py` and `src/render/nectar.c`. The picture and both sides of the page share one illustration. The 34-plate book with its eight silhouettes and pencil studies takes 688,695 packed bytes.

### Rolled star pictures

Each stand has one site, one stable bit and an authored name, clue, caption and registration in [printer.c](../src/game/printer.c). Keep the stand sites and three house IDs in matching order. Use [starprint.c](../src/render/starprint.c) for the silhouette and its three asymmetric registration points. Each pen lift separates strokes. The same stitches make the picture in the eyepiece and the image projected at home. Keep the drawing and the halos inside the dial at all four angles and every edge of the travel range. Check the misleading case of turning a slide upside down, the wrong-press hint and readable labels with both keyboard and pad. Exercise each signal, a traveler without a deed, an optional third exposure, cancellation and both banks.

### Clothing, voices and water at the Watch

[The Last Shift](JOURNEY.md#the-last-shift) shows the matched views. The static pieces in [lastshift.c](../src/render/lastshift.c) and [vaultlife.c](../src/render/vaultlife.c) belong in the packed rooms. Check a view from the opposite wall at 480×360 before accepting overlapping planes. The side jets, desks, listening rings and boss floor have to read over the new work. Keep both boots and the blanket scrap visible. The nose of the cat is glass even before the player finds the middle tile.

Use `nightprint` for five finds, `barge` for the sixth and `basket` to walk straight past. Keep each glint on the actual object. Use the full-size note view to check the object, the story text and the amount left behind. Never use the actor's visibility or camera to grant a reward. Check both parts of a [recovery byte](archive/architecture/shelf.md#finds-left-for-travelers) against the full pack tests.

## Bellbough

* Keep the copper spur at the edge of the original Blackroot survey passable. Author the connecting roads and great trees in [country.c](../src/game/country.c), the gate pair in [roads.c](../src/game/roads.c) and the terrain paint in [countryside.py](../tools/countryside.py). Match the bridge in [bellbough.c](../src/render/bellbough.c) to `ropeFloor` and the two usable rims. The old ferry sign is a story clue. Its steps end at the roots.
* The two residents use [Brindlewick's itinerary source](../content/brindlewick.json), their own lanes and [questions](../content/conversations.json). Tansy can share a prompt area with her workbench or the pot. Inspect the look direction and both sides of a quilt visit. Keep her last two questions exclusive to the reply the traveler actually brought back.
* Author the socket masks, initial offsets, tests and replies in [exchange.c](../src/game/exchange.c). Existing orders and angles are persistent. The [panel](../src/render/switchboard.c) draws round and square sockets, matching labels, signed shapes and a hint. The score comes from [score.py](../tools/score.py). Lower the ambient pipes during the test so players can hear the reply notes.
* Use the [capture commands](BUILD.md) for `knock` and `tideletter`. Compare the four doors before and after the answer, both banks, the double circuit and the low-low-low receipt. Check the previous memory pages on `odyssey` and the reordered journey from Joss before adding clues. Preserve all 256 interaction IDs when growing the site list. Check widths before putting a new ID into a byte-sized field.

## Owlhold

* Draw a new lamp map in `nightRoads` in [hold.c](../src/game/hold.c). Posts and dens are bits, so a map holds up to twelve posts. It needs exactly one arrangement that lights every post and leaves every den dark. `tests/owlhold.c` counts the answers. Check the map at 640×480 with every post lit.
* Keep wolves out of the light. A post in `roadPosts` gets a lamp when its road is finished, and Dumpling needs a clear place to sit beside it. She must be able to reach it without crossing the den's stones or a traveler's only way through.
* Brock is careful and dry. Dot is nine and exact. Neither has seen the other end of the road. The blue light stays unexplained until the traveler gets there.
* `owlhold` is the controller route. It finishes the chapter from a first visit, meets Dumpling and reloads.

## The Drowned March

* Draw a new rope board in `tides` in [march.c](../src/game/march.c). A row gives the lift on each boat when that rope is hauled in. `tests/march.c` walks every position, so a board has to be solvable from anywhere a player can get to, and the starred hint has to be a shortest way. Keep decks at four heights.
* Add a message to `blinkWords`. No two questions and no two answers may share their marks. Three blinks at most fit the slate. Always show a dot or a bar. Never rely on color, sound or speed alone.
* Quays are rounded rectangles in `marchHouses` and `marchStreet` in [country.c](../src/game/country.c). Collision, the camera and the picture all read them, so move a house there and nowhere else. The water stops a traveler at the edge and never hurts anyone.
* Objects have to match their words. The yokes on the slipway wall carry knotted rags because the text says there are no bells on them.
* Sedge talks fast and means it. Pollard only worries about soup. Neither knows who gave the order.
* `march` is the controller route. It starts at the wolf, finishes both chapters, takes one round with Dot and reloads.

## The lamp road

* A page of prints is a row in `trackPages` in [roadside.c](../src/game/roadside.c), with two questions. The answer has to be visible in the picture. Give every wrong answer something true to look at next, never a scolding.
* Add a foot to [printshape.h](../src/render/printshape.h) once. The ground, the page and the cards all use it. Two feet have to differ in outline, not only in color.
* A new animal needs a place in `roadPerch`, a model at the same place, a sound, a page and a reason to stand still. If it can hide, it can't be studied while hidden.
* Nobody on this road is ever hunted for a reward. The two ash wolf jobs scare wolves home and Dumpling's family is never on a slip.
* A job on the wardens' board needs a rule in `jobOpen` if a traveler could be offered it before the road there is open. The first of each pair must always be possible.
* The fish are caught in the March and cooked by Pollard. Keep Marn's recipes and the river records apart from them.
* `footprints` is the controller route for the story, pages and fish. `road_opens` starts from a finished 0.76 save.

## Under the March

* A panel saves only when it's finished. Its wrong answers cost nothing, **B** always leaves and Story gets a star.
* The choir is peaceful. The practice bout is by invitation and never worth more than listening.
* Anything hostile needs a sign, a warning the first time, a safe place that nothing can cross and an entry on the map in red. It may never hold something the story needs. Mention it to the player before they reach it.
* Give every hostile attack a drawn warning, a word on screen and an answer that works without a particular weapon.
* Only empty or enchanted things can be destroyed here. People, animals and friendly wolves cannot.
* An enemy's pose has to fit under its own ceiling. `build/poses` checks reach, height and the last frame of a defeat.
* A reward from a dangerous place may help in a fight. It may not make a peaceful route slower or poorer by comparison.
* A job inside a new area needs `workScene` in its picture, or the companion is invisible.
* `keeper` sends the bell home without a weapon. `riverjobs` lets it stay and does three jobs. `lowcrypt` clears the crypt with a sword. `choir_opens` starts from a finished 0.77 save.

## Magic and Briar Edge

* A school of magic needs a teacher, a peaceful use taught first and a safe place to try it. It must work with any weapon and add no button to memorize. Put its name beside the foe when it can be used.
* Anything frozen to walk on stays frozen. Nobody may be stranded by a spell running out.
* Each new enemy does one thing a player can learn by watching once. Give it one good answer that needs no particular weapon, and a second for the curious.
* Never let two warnings begin together. New enemies go through `waitsTurn`.
* A boss repeats the same order of attacks so a child can learn it. Say **Heavy!** when a shield won't help.
* A safe line works both ways.
* Three jobs belong to the lamp post. All can be done without crossing the line.
* Print plates and field plates are fixed numbers in the tests. Append and never renumber.
* `briar` learns Frost, crosses both rows of stones and clears the wood. `frost_opens` starts from a finished 0.78 save. `feel` checks turns, targeting, early presses and broken guards.

## Quiet chapters

* A main chapter may have no fight in it. If danger fits the place, put it behind its own sign and keep every fact the story needs outside.
* The sign is read before it is a door. The first press reads and the second goes in.
* Puzzles about one idea each, three or four short boards, every one a little longer than the last. `check41` solves every board from **every** state a player can reach, so none can be got stuck.
* Waiting is allowed to be the answer. A wrong press during a wait costs nothing and says why.
* In Story mode a timed step holds still until the player is ready.
* An enemy that shrugs off a sword must have two answers, and one of them must need no magic.
* A machine that was never told to stop can be told. It sits down, it doesn't break.
* Put new furniture through `build/poses`. It places every piece in every spot that takes it and fails if nothing can be seen.
* `emberfall` plays the whole chapter and the workings. `ember_opens` starts from a finished 0.81 save asleep on the path.

## Light and shadow

* Glow is a school like Frost. It is taught in the story, uses **L1** and a face button and costs the same magic in every mode. Anything it solves has a second way that needs no magic.
* In a peaceful room Glow simply lights. It never hits, startles or wakes anybody.
* Darkness is an effect of the place, set by the fog and the lamps. It must still be readable at 480 by 360. Lines, doors and the way home stay bright.
* A pretend opponent can't be hurt and can't hurt. Something other than color must tell the real one apart, and here it is the light on the floor and its face.
* A song or a breath is a hold, never a rhythm test. A short line is hummed again, and help comes after two.
* Two opponents in one area must not share a number modulo 64. `check42` compares every pair.
* `underdeep` plays the whole chapter and the unlit rooms. `deep_opens` starts from a finished 0.82 save asleep in the mine.

## Tides, mirrors and waiting

* The sea is a wall that moves. `seaStops` keeps feet out of it, so no one swims, sinks or loses anything. Test both shores with the tide in and out before adding anything to the beach.
* Every shore has its own shell. A traveler must be able to get home from wherever a save was made.
* Guidance crosses water through `overWater`. It names the shell or the raft first when the goal is on the other side. Put anything that depends on the tide in `coastOpen` as well.
* A blowhole is weather, not an attack. Drops come first, it moves people back a few steps and it never costs health.
* Mirrors turn in the room, not on a separate page. The beam shows what the last click did, and the right notch chimes. They go back to where they were after a reload.
* Waiting is a skill. The gull counts stillness on her own clock, says so at once and starts again without a word of blame.
* Anything that only copies or poses has a moment when it stops to look. Show that moment with the body and with words, never with color alone.
* Read every sign aloud before a release, and then once more as a grown-up would.
* `glasscoast` plays the whole chapter and the looking rooms. `coast_opens` starts from a finished 0.83 save asleep beside the gap.

## Warm people and copied moves

* Nobody in King's Rest is a villain. Anyone who is frightened gets to say why, and gets listened to, before anything is proved.
* Proof comes from doing something twice. Listening once gives the words. Listening again gives the cough.
* A coupled puzzle needs one order that always works, and every state must lead home. Test all of them. The rings have 512.
* An opponent that copies must have an answer that isn't a weapon. Count stillness on its own clock, say so each time and never take away what has been counted.
* Close cameras belong to small important things, such as a mark, a clock or a chair. Give a talk page its own camera in `staging.c` whenever the traveler would stand in front of the point.
* Sunlight through a gap is a handful of thin rays. One thick beam looks like a pillar.
* Keep a job's pay below what its goods cost at the market. `check29` refuses anything else.
* `kingsrest` plays the whole chapter and the armory. `city_opens` starts from a finished 0.84 save asleep on the beach.

## Endings and old friends

* A choice that can't be undone says what it costs, in words, before it is made. It asks twice, and B leaves everything as it was.
* The person who wants an outcome explains its price. Two outcomes carry the same reward and the same warmth.
* An ending may only mention what this traveler did. `finaleCard` reads the record and fills the gaps with things that are always true.
* Somebody who already lives in the game keeps their own face and hat wherever they go. Use `visitor` in `people.c` and never a stand-in with the same name.
* The wrong answer gets a kind hint from the person who was asked.
* Anything new and solid in the village must be clear of every resident's daily walk. The table on the green is over six meters from the nearest.
* `meeting` plays the whole chapter, the bad winter and *The Shared Dawn*. `odyssey` ends with *The Returned Hours*. `table_opens` starts from a finished 0.85 save asleep on the quay.

## Second journeys

* **Say what comes along before anything happens.** The page lists both halves. If a new kind of reward is added, decide which half it is in and say so there.
* A second journey is never better or cleverer than a first. It gives no head start in a fight, no money and no keys.
* Nobody remembers. They nearly do. A line for a second journey is a joke or a kindness and never a hint about a puzzle, and it never says which ending was right.
* The lights sit on ground everybody walks over in the ordinary story. None is past a red sign.
* No arrow points at them. The travels page names the next place and the map marks the spot.
* `anotherdawn` plays the title page and the first two lights. `bothjourneys` and `bothreturned` play the whole story twice, once after each ending. `dawn_opens` starts from a finished 0.86 save.

## Owning things

* **Price from play.** Measure what each kind of road earns before choosing a number. A proud purchase should be about a dozen calm jobs away, and no fight may be needed for it. `check40` works the sum out from the jobs themselves and fails if it drifts.
* A place you own never sends a bill, never decays and never punishes anyone for going to bed. If the sum comes out below nothing, it comes out at nothing.
* Everything can be paid for two ways. One of them is always something a child could pick up on a walk.
* Every repair must be visible from where it was bought, and every one gives something small back.
* Give nothing away daily that can be sold daily.
* The seller is a person with a reason. Hettie wants somebody who looked at the fireplace.
* A guest is somebody the traveler has met. Two lines each, and they notice the room.
* Anything dangerous in a home is behind a note, a second choice and a gold line. The place works without it.
* `roadhouse` buys, mends, hires, fights and paints. `inn_opens` starts from a finished 0.80 save that was standing where the house is now.

### What a traveler earns

Whole recorded journeys at normal speed. Coins are what was in the purse at the end, after everything bought on the way.

| Journey | Minutes | Coins | What it is |
|---|---:|---:|---|
| `bounties` | 1.8 | 37 | Jobs from the village board |
| `wardens` | 6.8 | 45 | Lamps and the wardens' board |
| `riverjobs` | 16.7 | 39 | The choir, then jobs on the river |
| `hunt` | 0.8 | 52 | Hollow foes by the road |
| `lowcrypt` | 16.4 | 97 | The choir and the Low Crypt |
| `briar` | 12.2 | 159 | Frost and Briar Edge |
| `thorncourt` | 17.7 | 416 | The same road, on through all three hunts and the king |

`merchant` ends with 3 coins after 8.3 minutes, because it puts everything it earns back into the trade.

Quiet work comes to 11 coins a job. The inn is eleven of those. Mending everything with coins is another 76, or a full pocket instead. A finished inn with a cook, a fiddler and a stocked larder makes 14 coins in a full day of play. That is about one good job, so it never replaces going out.

## Hunts and wardens

* A quarry is something enchanted. Never an animal, never a person and never something that was only minding its business. If it could be a pet, it can't be a quarry.
* Put three signs before every quarry. Each should teach one thing about the fight, so a child who read them already knows the answer.
* A quarry does one odd thing on a count. Three runs and a rest. Two puffs. A whistle for friends.
* A keepsake makes one thing a little easier. It never opens a road that a peaceful traveler would want.
* A rival is good company. Thistle brags, loses well and goes home when their legs say no. They never mock the player.
* The way out of a dangerous place gets as much care as the way in. Say that going home is allowed, and mean it.
* A big fight may end in a conversation.
* `thorncourt` covers both woods, all three hunts, the king and every rank. `wild_opens` starts from a finished 0.79 save.

## The title page

Add a setting to the Settings page rather than the shelf. The safe answer always comes first and is selected when a question opens. An action that can lose a traveler has to be held. Any new line in the ledger goes at the end of `LEDGER_` in [profile.h](../src/game/profile.h). Decide what an older traveler should see there before adding it.
