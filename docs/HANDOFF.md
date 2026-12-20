# The Long Road · 0.49

Use README for commands, ARCHITECTURE for save ownership, VALIDATION for measured results and TEKKO for supervised standalone runs. Development is Linux first. No runtime dependence on the sibling games. No SDKs, device files or private logs in commits.

The original Tekko has [0.49](VALIDATION.md#physical-049) and a second has the 0.30 build at 21f473b. Both use /home/player/hollow-crown-preview and a reversible [menu tile](TEKKO.md#home-menu). Down three times from Barrelwing, then A. Doom is under X → Left → Native. The first ran a full day on 0.33, five routes on 0.34, the towpath investigation on 0.35, both Waterworks endings on 0.36, the guided Fox trip and valley loop on 0.37, the cottage and recovery routes on 0.38, Fox and Detour on 0.39, Naturalist and Detour on 0.40, Fox and the full 18-story Odyssey on 0.41, then Visitors, Quilt and Postmark on 0.42. The first also ran Visitors and Postmark on 0.43.1, then Postmark and the complete nineteen-story Odyssey on 0.45. The 0.46 Wedding and Postmark runs verified the flower wreath and Fox on the original unit. 0.47 repeated both with indexed terrain on the same console. 0.49 verified Fox, the ewes, both records and the east-first ferry. The 0.31 measurements cover the story, Fox, Long Road, Kestrel, Crossing and Ridge. Its previous game and a verified copy of the save directory are alongside their originals with the suffix `.pre-049`. Preserve the older `.pre-047`, `.pre-046`, `.pre-045`, `.pre-0431`, `.pre-042`, `.pre-041`, `.pre-040`, `.pre-039`, `.pre-038`, `.pre-037`, `.pre-036`, `.pre-035`, `.pre-034` and `.pre-031` recovery pairs too. The second ran a 200-frame startup and walk with an isolated profile. Both live menu hashes matched. Keep the previous preview, menu backups and original saves. Recheck device identity and supervisor state before any further work. Never interrupt a game or automate input into a real profile. The test runner uses a temporary directory and the package includes its command traces.

## Current build

0.49 adds [A Hill of Pink Sheep](TRAVELERS_GUIDE.md#a-hill-of-pink-sheep). Check the first morning in pasture. Odyssey finishes on the bridge with all 21 stories and Rowan’s blanket. Try leading several ewes together or walk behind one. Keep the farm ewes distinct from the original three cloud lambs at Len’s village fold. Marn now offers dawn at any stage. Never gate the bloom or the wool behind the other errand.

0.48 keeps Fox’s reply through changes of wing color. The actual next arch owns its travel hint. Check `score` for directions to the other record, `river` for the east ferry first, `glide` for changing wings without rewriting a letter and `postmark` for the trip back with a pin. Add ordinary command routes once to tests/routes.txt. Give each a post-reload check in src/platform/replay.c.

0.47 adds [indexed distant ground and two tree detail levels](ARCHITECTURE.md#distant-ground-and-trees). [Wedding and Postmark on the A23](VALIDATION.md#physical-047) showed fewer late FIELD frames at 480×360. Use odyssey for the busiest views. The quest and save state are unchanged from 0.46.

0.46 adds [The Twelfth Ring](TRAVELERS_GUIDE.md#the-twelfth-ring). All three southern landmarks can start the page. Follow Mallow from the bees on foot in wedding, or discover the tree first and ride with Rowan in odyssey. After the circle the sunhart runs a timed post. The regional chart follows her. Check both the first visit and the return to Jory, and the wreath at home. On expansion, keep parked escorts separate from clock-driven travelers.

0.45 adds [the quest list](TRAVELERS_GUIDE.md#finding-a-quest). Use X from Pause or Fox’s reply, or R2 / C from a quest page. The list is a paused view. It never owns a pin or a reward. The checkpoint tests compare each local distance with its real destination. For Lark, check entry 16 when three earlier pages are missing. For Postmark, check the second reply, pinned route and return to Orrin. For Odyssey, check 19 finished pages and no open tasks. Format 24 is unchanged.

0.44 opens [Willowwood School](TRAVELERS_GUIDE.md#the-eighth-window). Both clue orders work before or after the Waterworks. Take a rubbing on the barge, read the board, connect three rings, then store or take goods in the east cupboard. Odyssey follows one traveler from Fox to all 19 stories. Lark reaches the school before the introduction. Use `journalId` and `journalRow` wherever the visible order matters.

0.43.1 limits the tree shader to the edge of each opening. On the original controller replay this restored the typical play frame to one refresh. Keep measuring the share of frames that need two. Staging with `tools/update.py --reuse-traces` rechecks the installed recordings during reconstruction.

0.43 follows visitors through the cedar wood. The guide and People panel share a resident’s actual activity, even during a delayed walk. Reloads and clock changes give each walker space on the same path. Read the `cover_calls`, `cover_tris` and `cover_fallback` columns when checking the shoulder camera. Format and input traces are unchanged.

0.42 brings [Blue Twine](TRAVELERS_GUIDE.md#blue-twine) to the house in Willowwood. Find any of 16 speakers from the quilt. Visit Eda and Jory for a rest and a working window at the school. The new visitors route follows the twine, inspects a wagon during a conversation and returns to Pip without losing the original objective. The two speakers are the first walking routes beyond town. Keep talk range, visibility, service access and the HUD needle consistent when adding more.

0.41 reconciles both fires, Nim and Fox in different story orders. Turn the band under Skills → Y. The reading changes with Osier evidence. Journal X offers a loose page if all visible stories are done but a hidden one remains. No added save fields. The odyssey replay uses one character from Fox to Nell and confirms all 18 stories after repeated exits and reloads. The route follows a child who looks for Fox before meeting Orrin.

0.40 adds three optional species, location-sensitive calls, a companion gaze cue and Tor's paper window. See [the guide](TRAVELERS_GUIDE.md#tors-window) and [habitat authoring](CONTENT.md#habitats). A species trail is temporary and the first four pages still complete Ivi's original request. Use `ROUTE=naturalist ./build.sh capture` for the route with reading time.

0.39 moves the first-use cost of the old regional gates into startup and the walk up to each arch. The two reusable buffers are on the GLES thread. A completed quest page can no longer take the place of a live journal goal when opening its map. Keep explicit activity starts separate from passing discoveries.

The FIELD simulation now covers a 252 m radius. The [authoring guide](CONTENT.md) covers survey pages, roads, bridge heights and discovery IDs. Format 27 reads 1–26. Four v26 saves check the dyed wing, three animal pictures, wedding and full 20-story trip. Tags 240–243 keep the flock and its loose positions. Four v25 fixtures include both kinds of Fox return, the wedding and all twenty stories. Tag 239 reverses the wing dye without changing tag 226. Three v24 fixtures include Fox, the school and all nineteen earlier stories. Tags 236–238 hold the wedding stage, escort distance or departure time, and living flower mask. Six v23 fixtures include the Blue Twine gift, Fox and both Waterworks outcomes. Tag 235 holds the two marks, the light and three ring settings. Area 18 is the school. Six v22 fixtures include all 18 stories and alternate mill states. Three v21 fixtures check the original field guide, the cottage and Fox. Tags 233 and 234 store hillside sketches and the selected paper lamp. Three v20 fixtures recover both river outcomes and Fox's green drawing. Tag 232 stores the seven sails and Veil's thank-you. The v19 fixture retains the pass and inventory in a fresh process. Areas 14–17 connect the two Hearthvale entrances and bridge shortcut. Tags 230 and 231 store shared water changes and the resumable paper boat. Six 0.34 saves check exact field preservation. The new road uses the existing discovery mask and five bits in tag 229. The 0.31 fixture preserves all seven circuit discoveries and returns to Pip in the south lane. The old 0.28 Kestrel save is exercised in two processes by the return route. Keep each player and version in its own directory during validation. Build and check with `./build.sh test`, `./build.sh emulate`, then `./build.sh package`. A cross build and QEMU run do not verify physical play.

The [traveler's guide](TRAVELERS_GUIDE.md) covers the 21 quests, controls and unlocks. These replay names are also the inputs for `python3 tools/tour.py --route NAME --out build/NAME`.

| Where to resume | Route or tool |
|---|---|
| Gannet Farm, loose sheep, Len and the next morning’s climb | pasture |
| Walk with Mallow from the reeds, stop midway, open the hawk and tell Jory | wedding |
| Follow the ford to school, find the barge, finish the puzzle, send a parcel and walk home | lark |
| Check a walking person and the view through the cedars | visitors |
| Complete every journal story and turn the band before and after the mill | odyssey |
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

1. The Road That Vanished returns an old towpath to service. The two Waterworks endings run through gathering and fishing. The walking guide uses offline collision, and the school roll counts as evidence even on the first visit. The homestead route brings the seven school wishes home. Explore the school and what the class left behind. Preserve the two independent river endings and let a player start at the far end. Check the new cutaway on the panel in both camera modes. The first two regional crossings in postmark fell from 114 and 137 ms on 0.37 to 22 and 19 ms on the same A23. Keep an eye on title returns and synchronous cold loads. Preserve the per-checkpoint journal checks, the secondchance route and explicit tracking through prerequisites. Review both fresh and late dialogue on each new story.
2. Have a player try the right stick, A confirmation, triggers, camera near walls, first quest directions and save/continue on the actual panel. Check analog centering and label comfort. Review a longer thermal run. Confirm the live button by hand, including return to the home screen.
3. The folding cuff, guard transitions and repeatable combat challenges are in. The new assisted camera and attack transitions need a physical controller pass. Leafwing at height still hides whole trees. Enemies use local grid searches around obstacles. Several activities are single interactions. The new score and effects need a listening pass on a small speaker. The river video includes the renderer and game mixer.
4. The 0.34 warmup moved the first field upload earlier. Continue measuring regional gate stalls, including a cold Continue straight into a remote district. Use `./build.sh check-visibility` for the high glide and walking views. Keep GPU sync disabled for endurance measurements and use it separately for desktop GPU stalls. Extend local rhythms into real resident journeys. The Drowned March follows later. Compare cached builds against the 0.28 device results. Maintain the v1 through v24 migration tests when introducing new fields. Follow desktop fault injection with real suspend and recovery testing on expendable storage.
5. Expand relationships and their effect on town life, then extract per-player state for authoritative co-op. No game transport is implemented yet. Do not assume a direct connection between two USB peripherals.
