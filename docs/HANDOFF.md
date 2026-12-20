# The Long Road · 0.59

Use README for commands, ARCHITECTURE for save ownership, VALIDATION for measured results and TEKKO for supervised standalone runs. Development is Linux first. No runtime dependence on the sibling games. No SDKs, device files or private logs in commits.

The original Tekko has [0.59](VALIDATION.md#physical-059) and a second has the 0.30 build at 21f473b. Both use /home/player/hollow-crown-preview and a reversible [menu tile](TEKKO.md#home-menu). Down three times from Barrelwing, then A. Doom is under X → Left → Native. 0.49 verified the letter and wing color, Gannet, both records and the east-first ferry. 0.50 verified both jumps on the courier route and a trip through the flock on the installed game. 0.51 verified an unarmed watchtower visit, the farm and Long Road. The 0.31 measurements cover the story, Fox, Long Road, Kestrel, Crossing and Ridge. The original unit's previous 0.57 game and verified data snapshot carry the suffix `.pre-059`. Preserve the older `.pre-057`, `.pre-0531`, `.pre-052`, `.pre-051`, `.pre-050`, `.pre-049`, `.pre-047`, `.pre-046`, `.pre-045`, `.pre-0431`, `.pre-042`, `.pre-041`, `.pre-040`, `.pre-039`, `.pre-038`, `.pre-037`, `.pre-036`, `.pre-035`, `.pre-034` and `.pre-031` recovery pairs too. The second ran a 200-frame startup and walk with an isolated profile. Both live menu hashes matched. Keep the previous preview, menu backups and original saves. Recheck device identity and supervisor state before any further work. Never interrupt a game or automate input into a real profile. The test runner uses a temporary directory and the package includes its command traces.

## Current build

0.59 adds [A Room of Your Own](TRAVELERS_GUIDE.md#a-room-of-your-own). Try `decorator` from a fresh slot and `odyssey` for a return to the cottage with every journal story finished. The room book and the reading chair use [domain six](ARCHITECTURE.md#cottage-layout). The GL element buffer must be unbound on return from each room. Check the horizon after using the door. Next, develop the tidal wildlife and coastal shelters within walking distance of Saltwake.

0.58 adds [A Light to Follow](TRAVELERS_GUIDE.md#a-light-to-follow). Try `tern` on a new slot, `line` for the letter and `odyssey` for all 24 stories including the same journey after reading the post. Bess and Kit meet at the lantern loft at midday. Keep the two origin stories, independent cup choice and three permanent lights distinct. See [the salt steps](ARCHITECTURE.md#the-salt-steps).

0.57 adds [My flags](TRAVELERS_GUIDE.md#my-flags). Try `flags` for the first walk from town to Saltwake and back, `flagarch` in the simulation for a side trip, and `make check-map` for the large mounted search sample. Format 29 now has [personal map records](ARCHITECTURE.md#personal-waypoints). Keep the handheld free while its owner is playing.

0.56 opens [Saltwake](TRAVELERS_GUIDE.md#saltwake), reachable on foot on the first day. The third sheet shares a seam at Z −488 and uses the same pool of 36 close pages plus a ring of 24 rows of distant scenery. See [the streaming and save notes](ARCHITECTURE.md#the-salt-reach). The `saltwake` route covers both passes and a save before recording any landmarks. The coast first opened for walking in that version.

0.55 adds [When the Wire Sang](TRAVELERS_GUIDE.md#when-the-wire-sang). The three stations and post cradle are open to every traveler. Only the journal, pieces of the address, solved machinery and letter persist. Save on the wire and Continue at the departure dock. See [Copper post](ARCHITECTURE.md#copper-post). Vico can explain the fare. Ask Pip and then Talla about the stain before showing her the letter. Two 0.54 saves preserve all earlier answers. No further handheld changes during the owner's playtest.

0.54 adds [A Place at the Table](TRAVELERS_GUIDE.md#a-place-at-the-table). The new Questions menu uses a [compiled conversation book](CONTENT.md#conversation-book) and [format 29](ARCHITECTURE.md#conversation-records). Six 0.53 fixtures include the road before the sledge, both water choices, all 21 earlier quests and the cottage. The 22nd story can begin with Pip or Marn. The compass now checks for a person standing in its path. The first handheld remained at 0.53.1 through that update.

0.53.1 prepares every ground painting during startup. Check the load log for `mask 3`. Compare frame 41 in Pasture, 54 in Bellcut and 159 in Long Road to the earlier physical traces. The ridge test now covers nine rays per box and the full-view comparison includes 24 southern views.

0.53 adds [Story so far](TRAVELERS_GUIDE.md#story-so-far). Start then Y. Read [the writer's notes](NARRATIVE.md) before adding reveals. The full 21-story `odyssey` ends with a trip through all nine plates. `twoRivers` is a separate bank test for Veil's answers. The original Tekko is on 0.53.1 for player testing. Wait for the owner to make it available again before further maintenance.

0.52 opens [The Bellcut](TRAVELERS_GUIDE.md#the-bellcut). One continuous field now reaches the salt gate. The [original unit](VALIDATION.md#physical-052) completed `bellcut` with a fresh traveler and a reload on the southern sheet. Check a cold start with a player save in this area when playtesting. The gate and the six observations are available without a quest. Pip can now comment on both the register and the green dust. Look for the next connection at the signal house.

0.51 adds [The Clock Remembers](TRAVELERS_GUIDE.md#the-old-clock-remembers). `beforebell` runs the east wing first, tries the last note without a weapon and visits Orrin for the first time after Cinder. Avoid undoing the older clock unlock by clearing a correct note. On the [original Tekko](VALIDATION.md#physical-051) the barn view held the same cadence with extra calls. Across Pasture there were fewer frames over 27 ms.

0.50 adds [Over the Rails](TRAVELERS_GUIDE.md#a-shadow-for-rowan). Use `hedges` for both kinds of jump and the save on the rail. The cart track and walking lanes are open. The clock in Windmere and the hints on a sunhart depend on whether the traveler has already earned the post coat. Check pins after repeating the ride.

0.49 adds [A Hill of Pink Sheep](TRAVELERS_GUIDE.md#a-hill-of-pink-sheep). Check the first morning in pasture. Odyssey finishes on the bridge with all 21 stories and Rowan’s blanket. Try leading several ewes together or walk behind one. Keep the farm ewes distinct from the original three cloud lambs at Len’s village fold. Marn now offers dawn at any stage. Never gate the bloom or the wool behind the other errand.

0.48 keeps Fox’s reply through changes of wing color. The actual next arch owns its travel hint. Check `score` for directions to the other record, `river` for the east ferry first, `glide` for changing wings without rewriting a letter and `postmark` for the trip back with a pin. Add ordinary command routes once to tests/routes.txt. Give each a post-reload check in src/platform/replay.c.

See [earlier releases](FIELD_NOTES.md) for the artwork, [build commands](BUILD.md) and [validation](VALIDATION.md) for the details. 0.49 above the barley barn is a repeatable high-cost view. Check Pasture frames 3663–4201 as well as Wedding and Postmark in town.

The FIELD simulation spans about 504 × 1,010 m across three joined surveys. The [authoring guide](CONTENT.md) covers survey pages, roads, bridge heights and discovery IDs. Format 28 adds six observations in tag 244. Four format 27 profiles include the unarmed clock route, the pasture, the wedding and Odyssey. Format 27 reads 1–26. Four v26 saves check the dyed wing, three animal pictures, wedding and full 20-story trip. Tags 240–243 keep the flock and its loose positions. Four v25 fixtures include both kinds of Fox return, the wedding and all twenty stories. Tag 239 reverses the wing dye without changing tag 226. Three v24 fixtures include Fox, the school and all nineteen earlier stories. Tags 236–238 hold the wedding stage, escort distance or departure time, and living flower mask. Six v23 fixtures include the Blue Twine gift, Fox and both Waterworks outcomes. Tag 235 holds the two marks, the light and three ring settings. Area 18 is the school. Six v22 fixtures include all 18 stories and alternate mill states. Three v21 fixtures check the original field guide, the cottage and Fox. Tags 233 and 234 store hillside sketches and the selected paper lamp. Three v20 fixtures recover both river outcomes and Fox's green drawing. Tag 232 stores the seven sails and Veil's thank-you. The v19 fixture retains the pass and inventory in a fresh process. Areas 14–17 connect the two Hearthvale entrances and bridge shortcut. Tags 230 and 231 store shared water changes and the resumable paper boat. Six 0.34 saves check exact field preservation. The new road uses the existing discovery mask and five bits in tag 229. The 0.31 fixture preserves all seven circuit discoveries and returns to Pip in the south lane. The old 0.28 Kestrel save is exercised in two processes by the return route. Keep each player and version in its own directory during validation. Build and check with `./build.sh test`, `./build.sh emulate`, then `./build.sh package`. A cross build and QEMU run do not verify physical play.

The [traveler's guide](TRAVELERS_GUIDE.md) covers the 24 quests, controls and unlocks. These replay names are also the inputs for `python3 tools/tour.py --route NAME --out build/NAME`.

| Where to resume | Route or tool |
|---|---|
| Walk down the cut via the high windlass, return by Wickwood and the barley fields | bellcut |
| Watchtower first, before Talla or Orrin, then back to the nest | beforebell |
| Gannet Farm, loose sheep, Len and the next morning’s climb | pasture |
| Walk with Mallow from the reeds, stop midway, open the hawk and tell Jory | wedding |
| Follow the ford to school, find the barge, finish the puzzle, send a parcel and walk home | lark |
| Check a walking person and the view through the cedars | visitors |
| Start at Marn, ask Pip, return at seven, choose a duck and come back for another meal | social |
| Take the southern post, turn back, come home and try again | line |
| Take a flag to the coast, save and walk home | flags |
| Join a fire-tern at the salt steps, then have tea | tern |
| Adopt Reed, make a moth, move a chair and visit Orrin | decorator |
| Play all 24 stories and read five tales at the cottage | odyssey |
| Carry Len's request through all eight arch crossings and return to Reed | detour |
| Walk from Gannet to Veil, launch the paper boats, earn a cottage and feed Reed | homestead |
| Follow the needle from a new game through Fox's reply, restart and walk home | postmark |
| Enter either way, pilot the lock, reload, irrigate or fish | mill, school |
| Any-order evidence, three Toll House sights, both cart trips and Tippet's market | unmarked |
| All blooms used up, dawn with Marn, Len's lamp across two restarts | secondchance |
| Resident routines, the People page, afternoon trout in rain, dusk and a new sunrise | livingday |
| One simulated hour, repeated inn visits and restarts, cache and process memory | `./build.sh endurance` |
| Wick's Leafwing across the valley, save over water | ridge |
| Fast travel on Rowan, reversal, mounted leap, shot across cells and high Kestrel landing | crossing |
| Full eastern road, hill, western return and permanent map entries | longroad |
| Brindlewick, track, road hound, guardian, hatchling choice and cottage | adventure |
| Village economy, cooking, pets and garden | market, village, lamp |
| Hush Below seals, archive and four notes | hunt, score |
| Gannet Farm, the Meridian, Willowwood, calls, Tor and two reloads | naturalist |
| Four field sketches, Windmere courier, Rowan and both arches | wild, ride, roads |
| Bellwater, Counting House, White Spine and the first fire | river, snow, kite |
| High Watch, timed rematch, training poses and Sunwheel | spar, tools/moves.py |
| Sunmarks, first person and three Tin Parade challenges | inscribe, visor, parade |
| Bell maul, road vanes, Sunstring and Starweave | foundry, trail, weave |
| Sixteen residents, two stories each, Patchwork coat | quilt, visitors, tools/lines.py, tools/looks.py |
| Blackroot, four boughs, the second fire and Wick's miniature | forest, tools/branches.py |
| Wind lilies, safe continuation in flight and Fox's two replies | glide |
| Upgraded Sunsteel, aerial cut, guard budget and recoil | kestrel, tools/footwork.py swoop, tests/poses.c |

For a repeatable Linux frame-time run use `CPU_LIST=0,2 SYNC_GPU=1 ROUTE=longroad WIDTHS=480 ./build.sh benchmark` with an appropriate host CPU list. Separate play, menus and transitions. Benchmark logs and private profiles stay in build/. Save representative measurements in benchmarks/desktop.

Next work in priority order

1. Follow the child's letter and the empty fare to Saltwake. Preserve an independent way through for a traveler without wings. Keep Osier at the sunken orchard in the west. Keep the eight arches working. Preserve all 23 stories, both endings of the Waterworks, Tippet, Mallow and the flock.
2. Have a player try the right stick, A confirmation, triggers, camera near walls, first quest directions and save/continue on the actual panel. Check analog centering and label comfort. Review a longer thermal run. Confirm the live button by hand, including return to the home screen.
3. The folding cuff, guard transitions and repeatable combat challenges are in. The new assisted camera and attack transitions need a physical controller pass. Leafwing at height still hides whole trees. Enemies use local grid searches around obstacles. Several activities are single interactions. The new score and effects need a listening pass on a small speaker. The river video includes the renderer and game mixer.
4. The 0.34 warmup moved the first field upload earlier. Continue measuring regional gate stalls, including a cold Continue straight into a remote district. Use `./build.sh check-visibility` for the high glide and walking views. Keep GPU sync disabled for endurance measurements and use it separately for desktop GPU stalls. Extend local rhythms into real resident journeys. The Drowned March follows later. Compare cached builds against the 0.28 device results. Maintain the v1 through v29 migration tests when introducing new fields. Follow desktop fault injection with real suspend and recovery testing on expendable storage.
5. Expand relationships and their effect on town life, then extract per-player state for authoritative co-op. No game transport is implemented yet. Do not assume a direct connection between two USB peripherals.
