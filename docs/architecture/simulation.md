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

## The different flights

Follow [flight.c](../../src/game/flight.c) for sky steering and its camera. The Dragon Roads add [Hop Hill](../../src/game/hophill.c), [post](../../src/game/postroads.c), [the school](../../src/game/warmrock.c) and [observations](../../src/game/kinds.c). [winds.c](../../src/game/winds.c) and [winds.h](../../src/game/winds.h) define the Weather Round, seven mounts, labels and chooser. [weatherround.c](../../src/game/weatherround.c) owns the actual course, steering, rescue approach and return. [peak.c](../../src/game/peak.c) owns squalls and Dudgeon. Draw what these systems decide in [render/winds.c](../../src/render/winds.c) and [render/peak.c](../../src/render/peak.c).

Keep flight physics, controls and the camera in agreement across takeoff, slow hover, boost, low approach, missed gates and interrupted landing. Match a visible cue to every sound a player needs. Recheck [the two resolutions](../guide/dragon-roads.md#the-grumbling-peak) and [the latest technical notes](../archive/architecture/post.md) after changes.
