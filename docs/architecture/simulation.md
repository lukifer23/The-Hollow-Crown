# Simulation and controls

## A frame

[main.c](../../src/platform/main.c) chooses the data directory, starts SDL and the renderer, brings up sound and polls events. Normal play uses elapsed time at 60 simulation ticks per second with a six-step catch-up cap. Rendering may run at a different frequency. Benchmarks and snapshots read **two commands per frame**. A replay frame is a position in a recording. It cannot tell us how long an unaided person took to read a clue.

[input.c](../../src/platform/input.c) combines one active controller, keyboard and mouse. Keep held and edge-triggered buttons separate and preserve settings for stick dead zones. [loop.c](../../src/game/loop.c) initializes the traveler, resumes the playable world and routes each step through playTick. Modal pages own their inputs. An action that opens a page must not confirm the next choice. After playTick, the deferred message, bell and travel ledger advance. The platform services a save request before the next presentation. [Storage details](storage.md)

For a new prompt, check the hint, target availability and the exact action that consumes the key. Exercise an NPC, a doorway and a pickup in reach together. Re-enter from Pause or Talk with the button held, disconnect a controller and release. Use [pad.c](../../tests/pad.c), actual controller replays and [interaction testing](../../tests/mash.c).

[onActionFloor](../../src/game/loop.c) keeps timed actions out of the live menu delay. A controller loss and a focus loss can arrive together. A second loss must leave a paused bout alone. Stop a drawn practice shot without releasing it and never answer an order prompt. [Tests](../../tests/hammer.c) also check which pauses stop the [traveler clock](progression.md#the-clock).

[Ground](../../src/game/world.c) reuses four immutable heights per two-metre square, then interpolates at the actual foot or camera position. [Root contacts](../../src/game/region.c) cache up to nine roots in row order around a four-metre square. Both tables use full coordinates to reject aliases. The widest rock or trunk must fit inside 1.61 m. Test clearance, camera and radius on each query. Search the full range for radii over two metres. [Region checks](../../tests/region.c) compare page seams and an independent 25-square scan.

## Movement and travel

* [world.c](../../src/game/world.c) builds the world and spatial queries. Ground collision, flightClear, cameraBlocked, sight lines, swept shots and recovery have different purposes. A decorative omission in the renderer must never open a passage. [region.c](../../src/game/region.c), [sites.c](../../src/game/sites.c) and each local plan keep places aligned with their owning region. The game thread reuses 16 immutable terrain heights at exact two-metre vertices. Interpolation still uses the actual foot or camera position. [Capacity tests](../../tests/headroom.c) compare against direct samples at signed seams and test movement across stationary prompts.
* [motion.c](../../src/game/motion.c) handles people in the way, the traveler, jumping and camera obstruction. Follow [footwork](../../src/game/footwork.c) and [hoofbeats](../../src/game/hoofbeat.c) into the poses. Exercise hills, steps, narrow doorways, landings, camera turns and a companion catching up.
* [navigation.c](../../src/game/navigation.c) and [directions.c](../../src/game/directions.c) handle reachability. Check a destination against [the world map](../../src/game/farmap.c), its local approach, signs, personal flags and [waybells](../../src/game/waybell.c). Test both arrival directions and a fresh load. Keep a safe place to stand when a temporary ride or puzzle ends.

## Local searches

[sites.c](../../src/game/sites.c) keeps at most 96 candidate IDs, in the original order, within reach of a four-metre square in each direction. Moving sites stay in the search. Crossing an edge or changing areas rebuilds it. Overflow uses the full local list. [story.c](../../src/game/story.c) still checks who is present, in reach and available on this tick. A new moving site must declare where it can be and join movesAbout. Keep this scratch list on the simulation thread. The second pass checks a small box before resolving names and availability. Daily positions, including the four musicians, use the same lookup for prompts and live sites. Other movers still get a full check.

[roster.c](../../src/game/roster.c) indexes possible residents, visitors, roadside species and encounters by area. Build once on the simulation thread. Keep the order of set bits and the ascending slice of encounter IDs. Order breaks ties for greetings, targets and collisions. At a crossing initialize everyone, then move local residents. Still check the live site, occupation, story, weather and enemy phase on use. Never cache presence, rewards or access with scenery. Test new locations against the direct list in [livingday.c](../../tests/livingday.c).

[roads.c](../../src/game/roads.c) stores the first arch toward a destination by gate number. Zero means no route. Follow actual doors and story transitions for places without arches. [roadtime.h](../../src/game/roadtime.h) uses minutes from midnight for shifts, inclusive start and exclusive end, wrapping across midnight. The saved day starts at six. Preserve partial minutes when waiting, and test sunrise 99,999 rolling back to zero. Derive the shift after a jump or reload. Keep distant activity off the frame loop.

[region.py](../../tools/region.py) indexes fixed tree bounds with a two-metre margin and a small allowance for rounding. [region.c](../../src/game/region.c) uses the containing cell, including at negative coordinates, and keeps the wider search for larger probes. See the [matched comparison](../archive/releases/1.50.md#time-spent-walking).

## A delivery on the road

[The wheel](../../src/game/wheel.c) is one authored journey. The six sites use the existing local index. A small phase table answers whether to offer a stop. A rain find becomes permanent on the first listen. No periodic world scan, independent scheduler or extra save on a clock edge.

* [The bill](../../src/game/haul.h) is one optional word. Method, milestones and elapsed cart ticks share the record. [Handlers](../../src/game/singing.c) own the purchase, dispatch and receipt. A wheel can arrive before its owner. Only unloading completes the story and grants XP. Keep earlier hand-ins, a concert and a manual pin ahead of incidental dialogue.
* [World time](../../src/game/day.c) advances a dispatched cart up to 2,400 ticks. Waiting advances only the remaining journey. A closed game adds nothing. [Scenery](../../src/render/roadside.c) samples one pose on one side of the gate. The map and Friends use a stationary meeting point. The moving model has no collider, action priority or saved coordinates.
* [The hoop](../../src/game/ironhoop.c) owns three lanes and a short-lived practice state. Nothing is hunting the player on the road. Restart a bout at the rail. Keep the recovered wheel even if the player returns for another round.

Add another road only after checking shared people, anchor clearance, visibility both ways, an absent or busy shopkeeper, re-entry, dispatch and arrival either side of a save. Include day rollover and a clock jump. The merchant, her Friends entry and the delivery stay one identity.

## A working day in Brindlewick

[Stops](../../content/brindlewick.json) name places for the People map, shared visits and a dry or sheltered supper. [The compiler](../../tools/routines.py) emits ordered segments for [routines.c](../../src/game/routines.c). Choose once for that day using [the forecast at 19.05](../../src/game/day.c). A passing shower cannot shift a seated guest. A held conversation or sale keeps its speaker. A delayed walker skips missed waits, walks each leg and joins tomorrow’s plan at home. Reloads reconstruct from the world clock and leave space for the traveler. No new people or position saves.

[One More Setting](../../src/game/setting.c) opens after unloading, independently of Talla’s bucket hooks. Either Pip or the lid can come first. Respect the earlier pipes and Ivi’s request. [The press](../../src/game/lidwork.c) uses the midpoint between the solder and bill. The player can turn the duck away from steam or ask Ivi for felt. Confirm the knock to wait. A concert or running course takes priority. Later suppers remember the knock and the mark on the old ladle. [Walk both forecasts](../../tests/livingday.c) and [test late departures, overnight waits and full purses](../../tests/settingchecks.c).

The [address press](../../src/game/addresses.c) by the forge takes space in the lane. [Check the residents’ walks](../../tests/livingday.c) against the press and the chairs that appear after the homecoming, including turns at the end of a shift and in rain. The [walking guide](../../src/game/directions.c) invalidates its route when the table appears and checks the bends and shortcuts around it. [Return from an older seat](../../tests/table.c) as well as arriving from the road.

## A change of watch

[Three shop effects](../../src/game/callers.c) are read from existing progress and the local clock. They have no timer or saved claim. One change in the [street](../../src/render/callers.c), a neighbor’s words and the [counter](../../src/render/homes.c) use the same decision. At the bottom of the basket’s arc the bell may use a free sound cue. It yields to a fight and stops at dusk.

[Cart relief](../../src/game/convoy.c) is part of an attempt. The cart page holds the clock still. Show the required side and the partner before the input window. [Shelter](../../src/game/shelter.c) restores the state on undo. A refill may save the serving but cannot restore the clean crossing. [Tests](../../tests/driverchecks.c) include the last legal guard tick and the first miss. No fields were added to Save.

## Two sides of Tooth Gate

* [Reed](../../src/game/friends.c) follows on the near bank. A short look requires a visible pipe, a quiet moment and story guidance. Leave an explicit pin, another interaction, a found crack and combat alone. The lamp still owns the journey. [Detour](../../tests/detour.c) checks the first listen, Continue and return with both starblooms.
* [The watch](../../src/game/ironwatch.c) hears a fresh step in either patch of barley when Wattle is free to move off. One signed counter lasts 146 ticks. Holding still won’t renew it. The shield follows its bearer. Test collisions with a shoulder against each side, the feint, the handoff, retreat and reset in [Watch](../../tests/watchchecks.c) and [Hurdle](../../tests/flockwalk.c). No extra work outside this field or extra save record.
* [Mitten foxes](../../src/game/wilds.c) listen, leap on one cycle in four even without a watcher and hold still on landing. The same clock places the paws and drives the [pose](../../src/render/wilds.c). [Neighbors](../../tests/neighbors.c) checks five dens with and without a closer look.

## Visiting after work

Use the [1.80 Ledger](../../benchmarks/desktop/1.80-ledger.json.gz) to join rooms through the door sites and crossings. Saltwake and Brindlewick have separate lives on one sheet. A roster entry, a conversation and a passing figure can refer to the same resident. These checks establish behavior at particular places and times.

| Where to look | What changes | How to check it |
|---|---|---|
| Brindlewick, the inn and the green | Weather chooses a seat. The concert temporarily owns speakers. Talking holds the walker or seller through a change of plan. | [Walk a day and return](../../tests/livingday.c), [hear the band](../../tests/band.c) and check Orrin after the music. |
| Windmere and Bellwater Falls | A sleeping mouse gives way to a flour hoist. Three single socks become pairs. The windmill’s sails, rope, bag and pawl use [one phase](../../src/game/sails.h). | [Visit both mills](../../tests/parlor.c) and [check the mix](../../tests/audio.c). Follow Barley separately for the Dragon House. |
| Saltwake, Bellbough, Blackroot and Owlhold | A kitchen, a knot, the echo keeper, a dark shop, a lamp and a book all compete with earlier errands. | [Carry the lunch pin](../../tests/callers.c) and [light the lamps first](../../tests/parlor.c). Check shutters, counters, paid work and a stranger’s welcome. |
| White Spine, the March and the coast | A sledge, a boat seat, a misty shore. A quiet return can suggest fishing. | [Repeat visits](../../tests/news.c) sample sixteen days from morning to midnight. [Weather and catches](../../tests/market.c) compare fishing before and after rain. |
| Emberfall, Hushwater and King’s Rest | A sound can come from the furnace district, a kitchen or a newt. Distant invitations wait for the town. The iron chair remembers the capital. | [Nine doors](../../tests/visits.c), [local reminders](../../tests/news.c) and [the return ride](../gallery/hearth.md). |
| Fair, Osier, the post road, Hares’ Turn, Farstep and Ashbank | These visits have their own event clocks, departures, bell times and decisions. A notice supplies directions. The shift, hearing or delivery owns the resident. | Carry forward the [fair](../../tests/snowfair.c), [Osier](../guide/visitors.md), [post road](#the-post-road), [deliveries](../guide/wheel.md) and [breakfast](../guide/winter.md#at-the-table) routes. |

The [chair](../../src/game/news.c) first records an inscription. A later sit restores health, stamina and mana, reads the local weather and work and leaves the earlier reward alone. Sixteen days of samples do not cover every weather seed or every visitor. Special travel, the high roosts and the islands retain their own hosts. Assess the stretches between settlements separately.

## The post road

[Both gates](../../src/game/roads.c) use the same first step as the world map, including the choir stairs. Until signing, [the needle and work slips](../../src/game/journal.c) redirect an exit to the entry gate. Neither choice retires an older road. Discovering a post leaves the previous story selected unless the traveler asks to follow the survey.

[The witness](../../src/game/hareturn.c) walks with the player. Check the actual distance at the stone. A mirror turn moves a pair of disks. The hint solves one move from the current state. [Swift and Sure](../../src/game/postguard.c) share two lights. The first successful counter sends the pair across, even for a fast weapon. A survivor can be guarded alone. Preserve the safe side of the line, the sleeping pair and the option to return with a different approach.

## Two lamps on the same road

[The driver](../../src/game/roadlight.c) waits at supper, then by the first sign, then at the latest arrival. At either lamp call the other inn. Daytime travel advances to dusk, then every trip advances the existing clock by half an hour. A wrong answer, opening the menu and stepping away advance no trip. The [cut tin](../../src/render/stencils.h) uses the same picture on the bench, cart and street. Keep the posts clear of the ordinary doors.

[Guest selection](../../src/game/lodge.c) gives Dinah the same three chairs as earlier friends once the inn is open and Rufus is driving. Ask that same rotation before drawing her by the bowls. The visit creates no wages or sales. Keep the first meeting, keys, repairs and dawn help available.

## Holding the line

In the Slate Cut [two slots](../../src/game/tollgate.c) cover either patrol. Behind gold, clear both threats before they can hurt the traveler. Crossing back wakes the current patrol. The last fallback uses the same strip of ground for three shield positions. [The rack](../../src/game/slate.c) has three rows of five holes. Its masks drive the pins, latch and requested hint. The two approaches meet at one crossing check. While the wheels turn, ignore a second crossing. Restore only completed crossings, never a half-finished fight, a half-set shutter or a cart in motion.

## Watching the neighbors

[The watching rule](../../src/game/wilds.c) uses the current observation, a nearby companion and a clear sight line. Give an action, fight, drawn weapon, walking lights or track priority. Turn a head without moving the feet. Sasha needn’t cross a rock to take notice. Cinder may follow the raft to the streets, with the palace still off limits. The middle pigeon circles near the center, the others keep angular separation. Mother pig brakes before the rest and checks the rear. Test both with and without company in [neighbors.c](../../tests/neighbors.c).

Clear the close view before each subject search and when placing wildlife after travel. Keep the local shyness timers. The lens, roof, traveler and prompts all use `neighborInView`, which checks the one-based index and the area before any lookup. [Compare the street view](../gallery/button.md#back-in-brindlewick).

[Plimsoll’s boat](../../src/game/button.c) runs on the action floor for 148 ticks per crossing. Freeze the weather for that load. Change the visible weight of the cup in rain and use the same signed balance for the tilt, text, sound, help and decision to sail. Keep [the close view](../../src/render/picnic.c) separate from the schoolyard. A landing is the first durable step. B before landing leaves that load at the start. [Save limits](storage.md#the-button-ferry).

## The Tooth Gate

[The watch](../../src/game/ironwatch.c) uses three existing enemy slots local to the gap. One whistle orders turns. Its receiver needs range, a clear view and room on screen to begin a tell. A missed turn passes on after 132 ticks. During the last 34 ticks of a handoff, a clean hit on the receiver buys 72 ticks of rest. The [shield](../../src/game/ironwatch.c) tests the direction and the actual line to the shooter. Reuse weapon, magic, guard, contact, damage and recovery. Never let recoil push a sentinel through the line.

Gold stops attacks both ways. Retreat clears the warning. Reopening a live encounter starts behind gold. [Save only the result](storage.md) of the watch or repair. The [gate](../../src/game/drove.c) borrows the cart controls for four elbows and a two-step confirmation. [Eleven sheep](../../src/render/toothgate.c) move on a short local clock. Ringing again calls them back without paying again. The [patrol tests](../../tests/watchchecks.c) exercise every surviving subset and both turn timings.

## The different flights

Follow [flight.c](../../src/game/flight.c) for sky steering and its camera. The Dragon Roads add [Hop Hill](../../src/game/hophill.c), [post](../../src/game/postroads.c), [the school](../../src/game/warmrock.c) and [observations](../../src/game/kinds.c). [winds.c](../../src/game/winds.c) and [winds.h](../../src/game/winds.h) define the Weather Round, seven mounts, labels and chooser. [weatherround.c](../../src/game/weatherround.c) owns the actual course, steering, rescue approach and return. [peak.c](../../src/game/peak.c) owns squalls and Dudgeon. Draw what these systems decide in [render/winds.c](../../src/render/winds.c) and [render/peak.c](../../src/render/peak.c).

Keep flight physics, controls and the camera in agreement across takeoff, slow hover, boost, low approach, missed gates and interrupted landing. Match a visible cue to every sound a player needs. Recheck [the two resolutions](../guide/dragon-roads.md#the-grumbling-peak) and [the latest technical notes](../archive/architecture/post.md) after changes.
