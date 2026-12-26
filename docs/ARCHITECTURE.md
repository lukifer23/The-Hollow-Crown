# Dawnforge

## Quest list and destinations

The contents page snapshots only the visible journal IDs, completion mask and distance to each local next step while paused. Rows are temporary. The ID follows a story across different discovery orders. Here skips other landscapes and indoor steps. It uses the same target lookup as travel before any bridge or path adjustment. An animal pin can select a different species during play, so previewing Ivi’s story queries her next species directly. Only X on an unfinished row uses the tracking action. Closing the list restores the caller’s row, including during a letter.

Map headings read the live goal, including a person, a trail or a named place. A pin is separate from the saved quest. At each save request and journal opening outside a mail run the replay checks compare the visible list with the destination after selecting each story on a copy of the game.

## Ownership

The SDL thread polls one active controller plus keyboard and mouse, advances simulation at 60 Hz with a six-step catch-up cap, draws and presents. Real play uses elapsed time. Test replays consume two commands per frame so a frame index identifies a scene. The audio callback shares the game mixer's state under the SDL audio lock. No decoding, allocation or I/O in the callback.

The game layer knows no SDL or GL. Cmd separates held and edge-triggered actions. Game contains transient state, Save holds the persistent subset and Settings belongs to the installation. The UI state machine consumes its own inputs. A held button cannot confirm a new page until released. A separate live controller view displays axis motion before the adjustable dead zone. Journal pages derive objectives from flags, hints from progress and directions from actual landmarks. Skill benefits use points from the normal combat, exploration and crafting systems. Story locations live in the Site table. Independent flags handle reordered quest visits. Combat and steering use visibility queries. A four-metre spatial grid accelerates tree and rock tests. Foot collision, rays to interactions and the camera share obstacle footprints with different height rules. The shoulder camera retracts immediately, then eases back on fixed ticks. Both views consume the same simulation. Dynamic objects are fixed slots. This single-player state still needs explicit actor ownership, command sequencing and separate shared and personal journals before network work.

## Music and sound

The host computes 16 kHz mono signed samples from the instrument definitions and compiles 6/8 notation into timed note lists. The game runs the sequencer and linear interpolator at 22,050 Hz. Fourteen music and ten effects slots have separate room returns. Changing scene shortens the previous notes' release. Position and time control the wind, wheel, birds, fire and water. The mixer attenuates ambient sources, smooths volume changes and applies a soft peak limiter. The SDL callback handles up to 64 frames at a time, stopping at note and effect boundaries. The SDL device requests 512 samples per callback.

Video recording uses the same mixer without opening SDL audio. The command player sends exactly 735 mono samples per two fixed ticks, then FFmpeg combines the raw track with the 30 Hz video. Use `ROUTE=river ./build.sh capture`. The soundtrack export concatenates the pieces in the order in src/audio/mixer.h at full volume. It excludes the location and action effects.

## Drawing

The host creates a Liberation type sheet, title lettering and wraparound painted skyline with tools/art.py. assets.S embeds the bytes. Terrain and props use C geometry functions. Python art tools author indexed character meshes with quantized bind-space points and joint, material and light indices. The CPU poses the joints, including a two-link leg solve for running and dodging. Nearby villagers use a more detailed face and body. Conversation framing checks nearby walls first. A final blended pass grounds actors with fading contact shadows. The scenery cache keeps one indoor VBO and three outdoor slots. Brindlewick has one slot for title and return visits. The remaining two outdoor slots own geometry, cell ranges and tree spans for remote districts. All five original RGB565 maps use mip chains from tools/mipmaps.py and remain resident independently of the slots. The SDL thread uploads these once during startup. Ordinary and Blackroot skies have separate textures. For these original districts, 64 visible cell candidates and a landmark range refer to the current outdoor buffer. The game keeps small height and object surveys available for validating saves even when the corresponding scenery is absent. Current rendering rejects distant or off-axis cells and skips tree spans crossing the camera. Characters, wildlife, particles and other changing shapes share a bounded client buffer. The ES2 vertex shader applies directional palette shading via precolored geometry, day tint and depth fog. The renderer requires a complete RGBA texture and depth16 target. Native type goes on after upscale. The optional `--sync-gpu` flag on benchmark runs resolves GLES2 glFinish on demand. sync_ms measures that call and is part of draw. The normal renderer allows asynchronous submission.

## Data and recovery

Desktop uses SDL_GetPrefPath for Dawnforge/HollowCrown, or an explicit --data directory. Tekko paths are in TEKKO.md. Never point a test at live progress. The game exclusively locks the directory inode. Each of three profiles owns a pair of dawn-SLOT-BANK.save files. The fourth pair stores settings. v1 words are little endian, DAWN magic, version, slot, revision, ordered schema fields, then CRC32. Positions and heading use binary32 bits. Weapons use IDs 11, 22, 33, 44 and zero for unarmed. Flags and location IDs are permanent. Version 2 keeps that ordered core, followed by ascending, unique tag and value pairs before the checksum. Version 3 reserves additional permanent location IDs. It uses the same tagged layout and prevents older clients from treating new locations as corrupt records. Version 4 extends the range of journal and location IDs. Version 5 extends the outdoor areas and protects a future location ID even if the older bank still loads. Version 6 adds the post route and the next journal entry. Riding state is zero on foot, one for open travel, or two plus the next course gate. A resumed trial is untimed so the record can only change on a continuous ride. Version 7 adds wildlife observations, Quiet Step, and protects future tracked quest IDs even when their value precedes an unrecognized tag. Version 8 expands dye and style ranges and adds an independent face, the White Spine, the new quest and ice progress. Version 9 adds the High Watch and The Feather Guard. Tags 191 and 192 hold the four lesson bits and the fastest complete rematch in simulation ticks. Optional tag 193 holds a stable outfit ID, defaulting to Wayfarer. Unknown IDs protect the file, and a known earned outfit requires the matching quest completion. Version 10 adds three act records (tags 200–202) and rosettes (203). A rosette requires a win in that act. Times require all four lesson bits. Version 11 adds the Bell maul at ID 44 and ownership at tag 204. Old profiles start without it. A ready maul requires ownership. Version 12 adds KITE_SEA at area 12 and Letters from the Night at quest 10. Tags 210 through 213 hold altitude in millimetres, delivered addresses, first fire and feathers. These require a completed storm gong. Check the circle, local cloud floor and ceiling on load. Outside the sky altitude must be zero. Version 13 registers quest 11, The Sunstring Trail. Tag 214 stores three permanent signal bits. Each requires equipment and five Archery points per lit bird. Versions 14 and 15 add the quilt and Blackroot as described below. The reader verifies versions 1–29 and supplies zero for missing progression or preference tags. src/game/profile.h owns the stable IDs and bounds. Add a distinct ID for a new optional zero-default value. Bump the format and migrate explicitly for incompatible semantics. Unsupported tags or future versions in either bank block writes. A saved point inside new geometry may move up to eight metres within its existing area. Out-of-bounds or nonfinite positions are rejected. The first upgrade writes the alternate bank. Later saves rotate as usual. Do not roll an old binary back onto updated saves.

Read validates lengths, version, slot, ranges, inventory, current location, prerequisites and checksum. Highest valid revision wins. Failed reads or unknown versions block writes. A single corrupt bank with a good peer is archived as .badN before reuse. Two damaged banks lock the slot. Preserve the entire directory before recovery. The writer flushes a .pending file, replaces the older bank, then syncs the directory. Incomplete pending data is never a committed revision. This reduces exposure on VFAT, with no guarantee against media failure or arbitrary power loss. Enemy damage, cooldowns and animation pose are transient. Defeated enemies stay defeated. No automatic upload.

At the title and again before selecting a slot, check the open directory’s filesystem flags and available blocks. A read-only volume or no available blocks keeps the player at the title. Reads can still verify existing profiles. A successful check cannot guarantee a later write. Preserve the failure reason through file and directory sync, and check again after a failed write in case the card changed to read-only. Retrying **Save now** commits the current in-memory traveler. A failed exit stays paused. None of this changes format 29.

On Tekko, SDL2 supplies the battery state on the main thread immediately after startup, on resume and at 20 s intervals. Show an advisory only on battery and with known charge at or below 15%. Escalate at 5%. The display has no effect on saving, shutdown or simulation. Offscreen tests can exercise the same path with desktop `--tekko`.

## Build and replay

GNU Make 4.3+ tracks separate native, sanitizer and ARM objects. Use `./build.sh clean` if switching compilers, SDKs, flags or fonts. This keeps saves, local toolchains, captures and archives. Headless builds do not generate art. `./build.sh trace` derives the command stream and event index from the adventure test. The six columns are stick X, forward, held mask, pressed mask, turn and tilt. The last two may be omitted. `./build.sh tour` checks the replay and creates a labeled contact sheet. Use `python3 tools/tour.py bridge tower` for a partial capture. Offscreen runs use disposable storage.

Ground shading uses a separate ES2 material. The offline build surveys the actual C tree, house and road positions and paints a 1024-square RGB565 map in world coordinates. It occupies 2 MiB on disk before compression and about 2.67 MiB with mipmaps on a driver that retains 565. Contact shadows and footsteps use the same triangular height function as this surface. Windmere, Bellwater, Blackroot, Bellbough and the White Spine use 512-square bakes, also derived from the C survey. tools/countryside.py paints trails and shadows using the same geometry and canopy locations as the collision code.

The item catalog in src/game/items.c maps stable IDs to bounded counters. Shop, cooking and equipment transactions run on a candidate save. Only a successful exchange replaces the live state and grants training. Tests check reselling, capacity and duplicate upgrades. The village route uses the same recorded sticks, camera and buttons as the bell route.

The watchtower connects four underground rooms with fixed IDs. The footstep puzzle tracks the longest completed prefix. Five two-sided mirrors trace a cardinal grid ray. A visited incoming direction bounds the search. The in-world beam, optional direction hints, map and lens interaction use the same result. Older saves that have already started the cradle clock can re-enter it without the new locks.

Bellwater uses optional v7 tags 170 to 174. Each cistern packs twelve two-bit pipe orientations into one word. A bounded flood follows matching outlets, including the three-way junction. The reader checks that every completion flag matches its actual flow. The Counting House uses a central plaza and three remote islands. Only the rendering copy of a traveler moves over the abyss. The simulation commits a safe dock position when a crossing finishes. Interrupted trips reopen at the last saved foothold. After the weighing, the two locked weights must still satisfy both clues for a save to load.

## Dressing and locomotion

Creator, wardrobe and loom use a shared portrait stage with a painted backdrop. Each face has separate eyes and mouth patches on a 512-square sheet with variants for blinking, speaking and expression. Close characters blend the face into the surrounding head by tinting it to the same skin tone. Hair, collars, boots and accessories are jointed meshes. Hands and feet use a two-link solve. The gait cycle advances by distance moved after collision. Foot targets follow the surface during stance. Turning, braking, takeoff and landing affect the upper body separately. The simulation buffers an early jump press for six ticks.

Traveler appearance has two pages backed by one row map for both drawing and input. The cottage only exposes hair and clothing. The outfit row cycles through earned designs. The fit affects cloth and shoulder volume after the hand targets and weapon transform are resolved. The shoulder, elbow and wrist stay on the same reach solution for all three builds. `safeProfile` restores the previous outfit, body and threads before serializing a preview. Cancel uses the same snapshot. The recessed wardrobe keeps the old wall and floor clearance. A line of sight to the mirror can win over the adjacent pantry.

`actorHeight` sets stride length for residents as well as render scale. Use measured distance along the walk, retain the resident's identity on a break and leave the job prop at work. Keep the wrists opposite the advancing legs while the pelvis shifts onto the planted foot. Len carries a fitted willow crook. The two hand targets on the maul still come from its handle. The eight-by-eight portrait sheet holds separate lids and iris shapes at the old texture size.

## Old roads

Each original inter-region gate is a pair of sites with an inward normal at each end. When the world is built, a breadth-first search from each landscape records the first hop for each reachable destination. The journal, gate collisions and travel use this table. A crossing places the traveler four metres inside the destination, facing inland. The LANDSCAPES list in country.h connects stable location IDs to compact survey slots, baked ground tiles and independent journal discovery masks. tests/reach.c checks paired arches, mounted arrival clearance and routing between every pair.

The approach uses the same gate list. Within 24 metres of an unprepared destination the renderer reserves an inactive buffer. On the eastward approach from Blackroot it also waits until the traveler is within 20 m of the arch along the X axis. A visitor picking Fox's last petal can turn back without displacing Bellwater. Once the texture is ready, the renderer generates at most six of the 129 geometry sections per presentation. The 64 scenery cells, landmarks and 64 ground cells have stable offsets. Uploads use GLES2 BufferSubData, at most 128 KiB per ordinary frame into one of two 3.5 MiB buffers. CPU staging holds one worst-case section plus one burst. Walking away pauses the one incomplete job. A different request may discard that job. The last used remote buffer is preserved on the way back to town. The renderer adopts only complete buffers. Collision, quest routing and travel use the permanent surveys regardless of readiness. Cold Continue and very short approaches can finish synchronously. This path is separate from the continuous valley's near cells.

The CSV records gate_pieces, gate_pending (includes an outstanding upload), gate_cancel and gate_fallback. Only a synchronous catch-up increments the last one. map_built is a finished buffer, map_hit a change to an already prepared landscape, map_evicted a displaced full buffer. Geometry KiB counts reserved space, including the two inactive slots. Each remote buffer owns a 512-square RGB565 texture with mipmaps. The 1024-square village texture and both remote chains total 4,095 KiB as recorded in `terrain_tex_kib`. Allocating all six chains would take 6,143 KiB. Driver storage may differ. The warmup pass draws from both remote slots. The continuous FIELD sheets have a separate paint budget.

[The arch loader](../src/render/scenery.c) writes complete rows into an inactive texture before uploading its matching geometry. One ordinary frame can submit up to 128 KiB of paint or vertices. A matching paint can be reused. An interrupted replacement invalidates the partial texture until all levels finish. The [continuous landscape](../src/render/stream.c) uses the same row writer with its own 64 KiB limit. A cold Continue may catch up synchronously. See the [two physical journeys](VALIDATION.md#physical-073) for measured uploads and gate behavior.

On Mirror Lake the board has nine rows of nine cells. The save contains the last complete stop and three light bits. The skater moves on a rendering copy of the traveler. Hints search a fixed queue of up to 648 position and light combinations on demand. Pending exit waits for the glide to land. Restarts return to the pier without dropping collected suns.

## Steps and turns

The simulation measures horizontal displacement after sliding. Travel distance drives a shared cycle in src/game/footwork.c. The stance phase becomes shorter as the traveler speeds up or moves sideways. The trailing foot gathers underneath the hip on a sidestep. Local ankle goals have a bounded catch-up distance on a reversal. These are transient pose targets. They never pull the player through collision. A pair of damped springs carries the motion into loose hair, cloak and hems.

## Encounters

Encounter definitions bind rewards and permanent victory bits to species and spawn points. Nearby creatures patrol, notice, approach a last known position, wind up and recover or return to their territory. The navigator floods at most 264 local cells per search, with one search per fixed step. Only the next waypoint survives the search. The melee arc follows the attacker until the aim locks. Missiles travel through the world at a fixed speed and use the same obstruction test as the glasswing warning. A ring may touch the player only once per wave. A well-timed guard stuns an attacker. Sixteen missile and twelve impact slots bound activity.

The move table in src/game/techniques.c owns duration, release and hit windows at 60 Hz. The sword samples a changing arc against clear space with a per-swing mask. Attacks can be chained by holding or with a press in the last twelve ticks of recovery. Dodge keeps the requested direction for seven ticks and can interrupt recovery once contact is over. A successful timed guard opens a 50-tick counter opportunity. Projectiles sweep four segments out to the held weapon before continuing at flight speed.

Kestrel starts with a fresh X press at least 42 cm up, 18 stamina and an unobstructed landing. Counter takes priority. Inherited lift and height feed a bounded curve to foot contact at tick 16. The attack advances up to 1.852 m through ordinary collision. Aim help can turn the first four ticks toward a visible foe. The active arc runs from tick 16 to 21, recovery opens at 26 and the motion ends at 40. Near the apex or from a glide, the extra damage also staggers small foes. A ten-step decreasing recoil checks walls, actors and nearby enemies. Incoming low missiles and melee attacks check elevation. Dive and ordinary jumps share gravity outside the move.

Sunwheel is a single grounded L1 + X press with Sunsteel at Blades rank two. Riposte takes precedence. The 44-tick turn costs 32 stamina, sweeps from tick 11 through 27 and permits a defensive exit at tick 35. The traveler, blade trail, projected wrist, damaging arc and spark interception sample the same turn curve. Its angular change stays out of player and camera headings. The shoulder boom makes room for the edge unless Steady camera is on.

The render layer samples hand targets and body weight with monotone cubic interpolation. A two-link solve locates elbows and palms as the shoulders turn. The quiver follows the mantle, the bow tips bend, and the string follows the dominant hand. The move guide shows this same rig and timing on a rendering copy. Only its view and clock change. No practice hit or spell expenditure is committed by this menu.

A live sequence keeps the finishing pose through the recovery window. The next wind-up starts at the wrist angles and weight of the previous tick. The leading foot plants before the damage window, then stays put through a held combo. Hip travel offsets the local ankle goals. Shield visibility rises and falls over five ticks independently of the guard check. A dodge samples one 16-tick displacement curve for both collision and foot placement. Blocked motion still obeys world collision.

In assisted shoulder view, a nearby opponent ahead of the traveler can pull the camera around the player. The boom is collision-tested at the resulting angle. Camera orbit stays out of input, aiming, saves and first-person view. Steady camera suppresses automatic lift and orbit. Combat warnings take the top row while quest directions are hidden. The High Watch keeps both rows so a learner can still see the current exercise.

The pack remembers one weapon. A separate transient grip clock folds the old tool, raises the next and reverses where it is if the player changes their mind. During quick attacks it calculates the travel remaining to finish before contact. It keeps a held quick action visible between attacks. Neither the grip nor a guard or dodge recovery alters the release tick, hit windows or save data. The wrist and cloak stones follow the active Sunmarks. Tools generate indexed field cuts for hair and a 40-triangle rear shield plate. Fitting views and the first-person layer retain the extra close detail.

First-person hands use the same weapon meshes, finishes, finger anchors and timing curves. The shoulder pose drives a second set of wrist goals in eye space. Each sleeve spans its wrist to a point below the view. The renderer clears only depth after drawing the landscape and submits this layer as one batch, so nearby walls cannot cut off the blade. Perspective stays wider on the landscape. Proximity, manual tilt and facing weight a small pitch correction for slopes. Steady camera or disabling aim assistance removes it. Reticle brackets query the same line and range checks as an actual attack. Pitch changes the view. Combat bearings remain horizontal.

## Sunmarks

Optional profile tags 194 and 195 hold the Sun and Moon choices using permanent identifiers from progress.h. Missing values leave the slots empty. Only rank-one or higher marks can be equipped. Swapping moves the displaced mark into the other slot. A repeated or unearned mark fails validation. Unrecognized identities protect the bank from overwrite.

The simulation checks techniques when the player acts. A missile retains its release point and Amber Eye status through gear changes. Range compares that point with the target at impact. Slipcut adds seven collision-tested steps after a dodge. Hearthfire charges on start and heals once on frame 17. Bell Ward intercepts enemy shots in clear space for 42 ticks. Updraft resets on landing. The portable stove reuses the inn's transaction and returns to Supplies.

## Practice on the High Watch

The Captain uses the regular command, targeting, collision, projectile, contact, guard and recovery code. Her hinge stays fixed, her strikes do zero damage and striking the target reports the damage a real foe would take. The archery test records distance on release. The defense test remembers a timely dodge out of the incoming arc. Each ordinary lesson trains its skill once. Completing a rematch brings Blades to at least rank two, including on older profiles. A timed attempt has separate temporary marks and needs a successful riposte. Exiting or reloading cancels the attempt. Quest completion and the reward derive from the permanent four-bit mask.

The practice roof uses the bounded interior mesh buffer with outdoor sky and light. The move guide shares the inlay and rail code at a smaller scale. The clock is omitted when between the shoulder camera and the traveler. Captain Clack uses two indexed body meshes and eleven joints.

## Big opponents

`bigFoe` in combat.c names the twelve that have an entrance and a second half. Two rules apply to them.

* `lands` scales a blow in twentieths: 20 on Story, 12 on Adventure and 9 on Legend, never below one. Health and its bar keep their old numbers, so halfway marks and saves are untouched.
* `staggered` is the only way to stop a foe with a heavy blow. A big one then has `Enemy.steady` for the length of the stagger and 240 ticks more, during which it refuses another. A perfect guard goes round this on purpose.

`Fight.lapse` is set for 20 ticks when a catch window closes on nothing, outside Story. The shield still blocks. None of the three is saved.

## The Tin Parade

The three performance records are 60 Hz simulation ticks. The act table binds each performance to one or two encounter IDs. The same strike, parry, stamina, ranged line checks, defensive skills and camera run here as outside. A missed guard consumes one ribbon and grants the usual hit protection. XP and coin awards occur only while changing a zero time to a positive time. A later flawless win can still add a rosette. Skills gain experience during practice.

Only the curtain writes a result. Cancel, leave, load and defeat clear the temporary opponents and all projectiles. The Captain's spot is walkable while the clockwork players are out. Reloading there moves the player back to the normal starting mark. The mirror shield unlocks from three nonzero records. A successful timed guard reverses ownership of one existing missile, which must still cross the room and hit a body. Bell Ward can catch the next shots.

The clockwork meshes use the same indexed C representation as the traveler's gear. The Rook has 1,810 triangles in three parts, including a fan of nine independent enamel feathers. Its rush lane uses the same travel distance and width as the simulation. The playbill reuses the fitting room and its native-resolution text.

## People at work

Each of the 22 residents has a facing, a head angle, a proximity flag and a short greeting timer. The simulation moves these toward the traveler or a work position. The enter and leave distances differ so that a small step back won't trigger a second greeting. These values reset on arrival in a region and never go into saves. Talla, Len, Fen, Pip, Eda, Jory, Bess, Kit, Tansy and Joss follow time-stamped paths built by [the itinerary compiler](CONTENT.md#brindlewick-itineraries). `liveSite` supplies the same current location to physics, targeting, interaction, guidance, the portrait camera and scene. Landmark discoveries stay with physical places. Character pins take precedence over a nearby item until the player talks to that person. Visits stay attached to a site ID through the paired outdoor arches, the Counting House stairs and the ferries. A visit clears after the greeting, so the choice of resident suppresses a new quest suggestion during that greeting. Tracking a quest explicitly clears the pin. A house or person can be found even if Veil's row has just appeared. The map converts between site IDs and visible rows at the boundary.

Time advances by one tick per 60 Hz PLAY step outdoors and indoors. One day takes 14 min 24 s. Separate activities, conversation, menus, suspension and time away do not advance it. A bed or the learned chime song calls the same time passage routine. The new dawn at 06:00 refreshes gathering and advances the day count. Resting in bed also heals, finishes crops and restores fishing immediately.

The local schedule stops within conversational range. On leaving, the resident walks the missing section at normal speed and uses up waiting time at the next stop. With both current and scheduled positions beyond 40 m, a single timeline lookup places the resident ahead of the 33 m draw limit. Loading, deliberate time skips and transitions also use the nominal schedule. A delay for a greeting can therefore end at reload. The clock and 32-bit day count are saved, starting at zero for older files. Format 18 adds tag 228 (0–99,999 elapsed sunrises before wrapping). Unchanged tagged fields retain their identifiers.

The wrist solver drives both the traveler and the townspeople. Work tools inherit the palm position. Large props use the midpoint of the grips. Talla's lift, strike, rebound and sparks use the same three beat times as the sound event. The model test measures the underside of the hammer in world coordinates. Faces of nearby workers use four spans per half while dialogue retains six. Props disappear past 15.5 m, portrait details past 7.7 m.

## Two-handed attacks and victory

Both maul attacks share the first ten simulation ticks and the front hand's grip. The rear hand fits a point 31.25 cm down the same shaft. The eight-sided shoe is tilted in bind space so it meets a level floor at tick 34, about 1.566 m ahead. The normal and visor poses read one animation clock. The wrist solver and offline mesh generator are covered by head clearance, tilt, floor and two-hand reach checks.

At tick 10, a held X commits 24 stamina on level footing and switches to Great Toll. Releasing during ticks 18–28 earns extra power. The shock wave starts at the first clear point up to the face of the maul and grows once over ticks 34–45. A bit per encounter prevents repeat hits. The short swing follows the visible arc during ticks 14–20. The shoulder camera can keep a finishing blow in frame for 33 ticks. The victim leaves targeting, navigation and damage processing at once. A separate transient 48-tick effect turns the posed triangles into rising embers. Only the victory and rewards survive a save.

## Dragon post

The Kite Sea uses the same 60 Hz command stream as walking and riding. In flight.c the stick controls yaw and thrust, the vertical buttons control climb, and an optional heading controller adjusts for angle, braking distance and height. The wind floor rounds up before each island. Check a feather against a sphere and a post against a horizontal circle with a height limit. The three letters reference permanent address bits. The reply and first fire rewards depend on the old bits and commit only once.

The rider's pelvis is attached to the dragon's chest joint. The inner sail, forewing and outer quills fold in sequence. The tail and the two steering fans follow the bank. The chase view includes a damped approach to a bell and an independent orbit. The wider depth range moves the near plane out to 1.4 m on this view only. The mesh for the cloud deck and five islands shares the indoor vertex buffer. Aircraft, bells, windmill sails, hoops and sparks use the per-frame pool. A loaded flight starts in a hover. No velocity, transient boost, camera animation or page state is trusted from disk.

### Wings and voices

Rime has 31 occupied joint slots out of 32, shared between the lake and the mail route. `tools/windwyrm.py` authors each section in the same reference pose. `src/render/frost.h` names the joint slots. The flight pose couples the main beat to the elbows, lets the pinions twist behind the wrists and brings the hocks down and the tail vanes out under braking. The chase view gives a raised wing more room. Keep the White Spine's distant proxy when working on the close poses.

On the road the two followers keep transient counters in `Buddy`. After 74 quiet ticks they face the traveler. After 166 they can face each other. New wildlife signs take priority. While close and quiet, Cinder descends over 43 ticks, then takes off in 15 on the first step away. Riding, jumping, fighting and changing scenes break the pause. The companion, rest, nickname and guard decisions are in the profile. A fresh pose comes from the simulation.

At the nest both the close view and `shellSongAge` check the same `following` predicate. The note edge in `step` and the open jaw in the pose use the speaking timer, so the world clock and player position stay put. The song reuses the first or final phrase from the bell lesson. Listening never scores a verse. `records.c` draws the note shapes beside the records. The new tower entrance fits just inside the existing four-metre collision radius, including its arch and inlay.

## Sunstring

A new R2 edge with L1 held starts a draw on any armed loadout. R2 alone keeps the regular repeating bow shot. Nocking takes 16 simulation ticks, tension rises for 21 and the last sample waits until release. A tap still has to nock. A full shot gains eight metres and 18 damage. Training is read on release, so reaching rank two on the first impact cannot extend that arrow's flight. Each arrow tracks one passed encounter by stable bit and stops on the next body or solid cover. A canceled draw requires a fresh trigger press.

The accuracy sight projects onto the actual target in both views. Assisted draws favor near-center targets with an unobstructed line. Vanes use the same aim rule inside the corresponding disk. The origin stays with a shot in flight. Ring checks use the projectile path, full tension and disk of origin, independently of tracking and the player's later movement. The presentation layer samples the draw from the same clock, with separate near and field inlays. Two joints on each finger of the draw hand release the tab as the string snaps forward.

## Conversations and Patchwork

A speaker keeps the ordinary TALK camera while asking, answering and turning in the quilt. An explicit conversation takes priority over starting a wildlife sketch on the same button edge. A question cannot invoke trade, arm the player or consume a second quest reward. The first answer from each person sets a default patch. The second unlocks an alternate side. Choose either again in the storybook.

Profile version 14 adds optional tags 215 through 218 for long night, first morning, chosen sunrise patches and the completed coat. Each bit belongs to a permanent speaker ID in memories.c. A side must correspond to a known story. The coat requires Pip, four more distinct speakers and the five awarded Crafting points. Earlier profiles start with an empty book. Timing and page selection stay out of the save.

The portrait renderer shares one 512-square sheet for six faces with eight eye poses and twelve mouth poses. A text clock chooses a mouth shape every three ticks. Hand, posture and eyes share cues. The hand solver derives contact points from the moving head. The UI stays on screen until a player presses a button. The small field coat omits fine tassels and uses 32 extra triangles to carry sixteen two-tone patches on its cape joint.

## Staff casting

Starweave spends mana at attack start. The sequence snapshots damage and records up to three world points. At ticks 18, 25 and 32 it searches from the previous point for a fresh hostile in range with a clear line. The first ray follows the traveler's aim. The next two can turn. The same search builds a temporary preview while guarding. A fallen enemy can pass the light along, a moved enemy can escape, and a miss cannot start a chain. Each link loses 15 percentage points of the initial damage. A guard or dodge can interrupt the recovery after tick 41.

The real staff and the guide share the arm curves in fencing.c. The open hand has four hinged fingers in first person. The glass at the tip bobs at rest and settles at release. The hand pass has its own lens, so visorGlass projects its socket back to the world for the ribbons and first five ticks of the ordinary spark's flight. The simulation always sweeps the entire shot from the body. Enemy missiles keep their full size at close range.

## Blackroot

Format 15 registers area 13 and quest 13. Permanent tags 220–224 hold discoveries, meeting Wick, a four-bit light mask, a subset for perfect rides and the second fire. Four houses can be lit in any order before meeting Wick. Only speaking to Wick with all four lit can set the second fire. The city is a repeatable view with no payouts. The profile stays at ground level at the Oldest Tree until the step-down action moves it to a valid doorstep. Only new stars and windows trigger ride saves. Save failure opens Pause with a retry option.

The fixed tick clock drives the branch curve, descent, steering, jump, swept spark test and landing. The rider, foot tilt, camera, road mesh and sparks all use the same tangent. The 675, 538 and 416 tick courses target different difficulty settings. The GPU skips nearby foliage spans during descent. A 512-square RGB565 survey and 1024 by 256 panorama replace existing outdoor textures at the gate. Both meshes and music are generated offline or on landscape entry. Moving parts use the same bounded frame buffers as the rest of the game.

## The Leafwing

The second fire also enables held jumps in outdoor areas. A wind lily adds impulse to the initial jump. Steering decelerates into a bank, and the glider subtracts changes in terrain height to descend through world space. If the ground is blocked, the simulation remembers the last clear point. The save path takes a copy with that position and keeps the live flight intact. The movement loop discards the displacement of a forced return before computing velocity. Tall obstacles, world bounds and the ice puzzle retain collision.

Version 16 adds quest 14. Tag 225 is the three-bit flower mask. Tag 226 originally recorded the last ink, zero until Fox received a drawing. See [format 26](#fox-and-format-26) for the split. A profile cannot have ink without all petals or petals without the second fire. The reply is an ordinary conversation and a change of ink grants no more XP. Earlier profiles with Wick's reward can glide immediately.

## Continuous Hearthvale

FIELD keeps the original coordinates. The 252 m radius around (0,24) joins the two southern basins and an eastern pass. The bounding extents are 757 m east to west (X −252 to +505) and approximately 1,010 m north to south (Z −733.93 to +276). Allow a collision margin for the traveler. The north survey covers 512 × 512 m. The two narrower southern surveys each cover 256 × 256 m, meeting at Z −488. A fourth 256 × 256 m survey abuts the valley at X +256 from Z −168 to +88. All coordinates are in metres. A 32 m cell spans exactly two old 16 m rendering units and sixteen of the original 2 m height intervals. A rider at 12.4 m/s takes 2.58 s to cover a cell. A 48 m cell cuts across the 128 m village and a 64 m cell quadruples the work of a cache miss. The signed index uses floor with a 24 m offset along Z. The [authoring pipeline](CONTENT.md) checks the schema and fits foundations to the relief.

* The CPU consults immutable 868-byte pages directly in the binary. Height, tree ownership and a verge mask cover 448 cells in 379.75 KiB. The central grove preserves its original collision index. Outside that grove only squares within the query radius and its tree margin are tested. Shared samples have a 1/256 m quantum. The near surface and simulation split quads along the same diagonal. The high bridge, dry span and village bridge supply the appropriate floor height.
* The outdoor cache keeps the central 128 m square. At startup the regional renderer prepares one coarse ground buffer per sheet and the nearest 24 of 40 scenery rows. Ground is always ready. For a distant cold start, a landmark may wait for its row. Within 86 m, heading, movement speed and view direction prioritize missing cells. Each frame redistributes priorities, pins the requested working set and prepares at most one patch. The least recently requested unpinned slot is replaced. A prepared patch takes over inside 79 m. Reversing cannot strand stale queued jobs. The context thread owns all 36 slots and the upload cap of 384,000 bytes per frame. Visibility combines contiguous far ranges and omits intervening trees nearby.
* The unshifted FIELD camera builds six conservative planes from the same angles, zoom and depth as the vertex shader. Actual vertex extents cover every eave and overhanging branch. Ground and props in a page can be rejected independently. River sections and landmarks have their own bounds and adjacent visible spans share a draw. The CPU builder in `fieldmesh.c` also feeds the sanitized whole-region edge test. Run `make check-visibility` to compare the optimized GLES output pixel for pixel with a build that submits all FIELD ranges, keeping the same LOD and camera obstruction rules.
* Each field patch has up to 32 smaller ranges inside the same buffer. The ground uses four 16 m quarters. Crops use 8 m plots, other grass uses 16 m, and rail runs have separate bounds. Foliage keeps its old seed per plant. An unlisted or small gap can draw with the rest. No foreground depth reads or additional uploads.
* Thirteen cross sections per direction can hide distant bounds. Both meshes follow the 8 m lattice. At each half of an 8 m interval, take the minimum of the three close samples and the midpoint on the coarse chord. Both shapes are piecewise linear there. Round down to signed units of 1/128 m. The two floors per interval use 58,624 bytes across four sheets. Project a box from the eye. Only skip it if every covered interval of one nearer line is higher than the highest ray, with extra clearance. Disable this test for a low camera. The CSV counts these ranges in `ridge_cuts`. Solid outer walls of the barley barn, split wheel, woodland house and Seven Eaves also join the village house test.
* The 1024-square RGB565 northern painting shares a feathered join with the higher-detail village. Three 512-square outer paintings have the same density at their edges. All come from a common canvas before independent mip reduction. A repeated 128-square monochrome brush tile gives close detail. See [the pass](#terrain-at-the-last-watch) for the shared slot. The CPU relief, compiled paint, coarse mesh, chart, occlusion and route bake still grow per sheet.
* Discovery IDs and geography are independent of draw order. Save format 17 keeps the previous coordinate and tag layouts. It validates pre-17 FIELD positions against the old radius first. Tag 227 is the 24-bit set of investigated places. Terrain, foliage, GPU slots, cache order and active map selections are never serialized. The map can route through nearby physical bridges. Walking and inspection work before choosing a quest.

### What a frame costs

On the A23 the graphics chip spends far longer on corners than on pixels. It runs the whole vertex program for every corner it is given, whether the triangle faces the eye or not and whether or not the fragment reads the result. An indexed draw also runs every corner between its lowest and highest index. Four rules follow.

* **One small program for each surface.** `PLACE` in `gpu.c` holds the shared projection and haze. Plain color mixes its haze per corner and writes a single value per pixel. Only the ground carries texture coordinates and only printed faces carry a pattern.
* **Nearest first.** Moving things go in before buildings and trees, then the painted ground, then the sky at the far plane with `GL_LEQUAL`. Shadows, weather and other blended pieces follow. The ground also uses `GL_LEQUAL`, so it still wins an exact tie as it did when it was drawn first.
* **Corners are shared.** `weld` in `scenery.c` keeps each repeated corner of the village once and records where the originals went. Cells, trees and landmarks still count original corners. `landBatch` turns a range back into indices. The indices stay in ordinary memory, because the driver has to read them to find their range.
* **The far ground is numbered by row.** `prepareSheet` seats the coarse corners first, row by row from the south, then the fine seams. Each sheet makes one draw for plain pages and one for pages with a seam, so country behind the lens is left out.

The game asks the driver to begin work before it swaps. KMSDRM otherwise waits for the previous picture to appear before it hands over the end of this one. `glFlush` returns at once. Never replace it with `glFinish` in play.

### Large rooms in parts

A room on the four-slot cache with more than 8,000 triangles is sorted into a four by four grid as it is built. Each part has its own bounds, and `submitRoom` draws only the parts the lens can see, joining neighbors into one draw. Triangles in a part keep their order, so painted lines still lie on top. Corners of a part sit together in the buffer, because an indexed draw runs everything between its lowest and highest index.

One room may use 704 KiB. The four together may use 2 MiB, which is the same total as before. `carve` lets the oldest rooms go until a new one fits, and every one it drops is counted in `room_evicted`. The picture suite adds up what is resident on each frame.

### Stone, wood and glass

[masonry.h](../src/render/masonry.h) is a kit for buildings. A `Face` is a point at the foot of a wall and the way the wall looks. Everything else is placed across it, up it and out from it, so the same call works on any side of any house.

* Outside: slabs, corner stones, arches, windows, shutters, doors, flower boxes, climbing plants, lanterns, hanging signs, banners, balconies and gables.
* Inside: `inside` gives the four walls of a room. `linedWall` adds panels and pillars, `barrelVault` a ceiling, and there are paintings and chandeliers.
* Keep new relief within 16 cm of the old wall below head height. Collision comes from the plan, not the picture.
* `ashlar` covers a wall in dressed blocks. `Bond` gives it stone, damp and dry colors, how high the damp goes and a candle color, or zero for no candles.
* Glass that should glow at night goes between `nv` and `aglow`.

[capital.c](../src/render/capital.c) draws the city. [city.c](../src/render/city.c) and [table.c](../src/render/table.c) draw the palace rooms.

### Distant ground and trees

Each sheet has a GLES2 vertex buffer with a coarse lattice (65 × 65 or 33 × 33), one center per square and three intermediate points per 8 m interval along every page boundary. Each of the 448 pages has a bounded plan in `horizon.c`. A flat fan becomes two triangles when a diagonal preserves its center within 12 cm. When intermediate heights diverge by over 15 cm from the edge line, **both** sides retain the fine edge. A close neighbor always gets the complete 2 m seam, even off camera. Rebuild a plan only when its neighbor mask changes. A 172,032 byte scratch array concatenates visible 16-bit indices for up to two `glDrawElements` per visible sheet, one for plain pages and one for pages with a seam. Client index bytes are reported separately from persistent patch uploads.

At startup the renderer draws the village approach and each remaining sheet to the 32 × 24 viewport in the offscreen depth target. A bit is set only after an actual indexed ground draw. Loading checks the full bit set before drawing the menu and restores the counters. No cache slot, save or simulation tick is spent. The CSV records a fresh `survey_mask` per frame for the far mesh (1 north, 2 Bellcut, 4 Saltwake, 8 pass). It does not include close-only terrain.

The camera changes tree detail at 37 m in the village and 51 m in the outer groves, measured to cell centers. Both sets of branches have the same tree owners. Full trees and their cutaways remain available in the near buffer. The middle set shares the same houses and verge. The field lens can drop a whole static range when all eight corners are behind one inset opaque wall and between the planes from the eye to its four edges. Never use a window hole, moving door or a fadeable object as cover. This test has no effect on AI, interactions or the simulation surface.

## Ridge movement

FIELD jumps, folded descents and Leafwing flight subtract the change in the ground surface on each horizontal step. A steep drop no longer clamps the glider to six metres above the new ground. Tall landmarks, village buildings, trees and bridge decks have clearance checks. Gliding does not store a second world position in the profile. The last valid foothold remains authoritative during an obstructed crossing. The old short-area and Kite Sea rules are separate.

Above 6.25 m a held sword dive first folds the wings and descends. Releasing X cancels the approach. The ordinary Kestrel hit window begins only within reach of clear ground. Ground foes lose interest when the traveler passes five metres overhead. High shots and shots leaving the central area use a world-space line. The sweep samples at most 12.5 cm apart, tests ground and obstacles, and supplies a surface-relative offset for the renderer.

## Forecast and light

`weatherAt` samples the same position, area, simulation clock and sunrise count that drive play. Five fronts cycle over five in-game days, one clear. A smooth east-to-west delay shifts the shower by district. A cast samples rain once and scales its existing deterministic delay and catch size. Save format 18 needs no new field. The mixer receives one continuously varying rain level, quieter birds and proximity gains for the river, falls and mill.

The 512×64 cloud mask costs 32 KiB in GL_ALPHA. Clouds drift across the original painted sky. The vertex shader scales light by channel and uses a separate fill on close actors at night. Opaque scenery can set zero vertex alpha for lit windows. Contacts and weather share the transparent pass. Drops use a 21×21 lattice about the eye. River rings use at most 63 cells, fireflies 121. The entire effect yields its allocation to actors if the worst case would overflow the shared vertex array. No cell stores weather state.

## Quest continuity

The journal derives completion from persistent facts. `loosePage` offers a clue when no discovered story is open and another remains hidden. Looking at a clue never awards a discovery. `keepsakes.c` derives the available pages from the existing band, fire and ink fields. Its spin and whether the back has been read are transient. The text is chosen again from the player's own road and mill history whenever they examine the carving. The cupboard, Counting House and case share the crown mesh with small and detailed variants.

`leadQuest` accepts a story lead without displacing a chosen parent during the Blackroot, White Spine and Bellwater prerequisites. `trackQuest` remains an explicit choice. Each launch lane in Blackroot has a bounded radius within which both the journal and compass select its unclaimed petal.

`resume` initializes a transient set of finished stories. A successful checkpoint compares the current set with that set and displays a named completion once. Neither the HUD nor reloading grants rewards. The pilot suite asks for all hints, story text, local sites and waypoints on save requests and journal commands, excluding active time trials on Rowan. Travel in the Kite Sea keeps its own island destination. These checks catch off-map targets but do not establish that every route is navigable. Controller replays cover the actual journey and reward.

## The towpath and save format 19

Evidence comes from the existing 24-bit `placesRead` mask plus Veil's recollection. An old discovery works on the first load. The journal only offers quest 15 after discovery. Eligibility, pointers, dialogue, the map and the glass all query the same facts. The compass chooses one lead per missing category. All alternatives work, including going straight to the Toll House first.

Tag 229 stores the three lamps (1, 2, 4), Veil's lead (8) and Vico's pass (16). Lit lamps require a name, glass, sign of water and recorded Toll House. The pass requires all lamps. A pre-19 record with quest 15 or tag 229 stays protected. No old coordinates move. The survey view is transient and freezes world time. Each match requests a save and the first pass awards experience once. Riding the cart advances the normal clock by 25 game minutes and uses the area arrival logic, including a safe dismount, reset camera and recalculation of residents.

The telescope follows terrain height from the same landmarks as the scene. The player controls yaw. Match within 0.085 radians in any order. Each authored delivery stop names a road point. A pure clock query evaluates Tippet's position with a 48-tick look ahead and behind for heading. Only the nearest presentation needs a mesh, contact shadow and mechanical sound. Trading uses the same transaction and price tables as Vico. Terrain caches do not own lamp states or rebuild when the road changes.

## The Forgotten Waterworks and format 20

The exploration record owns each surface reading. The waterworks become quest 16 on first descent. The entrance stays independent of the towpath quest. Visiting the two wings in either order can open the same north gate. The journal derives the local task from the room plus current facts, including usable exits for every other quest. The old bridge stair opens from inside.

* Areas 14–17 are the Pump Gallery (24 × 28 m), Rain Stair (20 × 28 m, 4 m rise), Paper Lock (22 × 28 m) and Branch House (24 × 28 m). Floor triangles break at the same heights as collision. Water and changes in flow use authored states. No floor disappears under a saved player. The rooms share the existing interior buffer, 91,488 triangles and 4,288 KiB across all indoor areas in this build. Each view draws its own range.
* Tag 230 stores world changes. Bits in increasing order are first descent, lifted driftwood, running intake, delivered post, freed otter, read register, opened shortcut, Gannet branch, Osier branch and today's harvest. Only the last clears at sunrise. The two branches exclude one another and require the register. The register, shortcut and room 17 require both seals. Branch confirmation, animations and the suggested move are transient.
* Tag 231 stores the boat state. The basin is the remainder modulo 12. Four successive base-three digits count turns since the initial levels of Birch, Rush, Alder and Willow. Validate the whole state against the reachable set in the compiled plan. A successful turn or crossing checkpoints the new state. Replaying never undelivers the post or closes an unlocked route. Purl's latch and school delivery grant XP once each.
* Old profiles default to an unvisited mill and a berthed boat. Preserve the old field coordinates, pass and lamp mask. Readers protect the new fields, tracked ID and area IDs in a purported earlier record. Keep the previous binary and save directory together on rollback.

## Walking directions

`destination` gives the actual current target. `guideTurn` resolves the walking route on demand for the HUD and map. `waypoint` retains the simple crossing fallback. The guide never controls a character. Flying, the Counting House ferries, active course gates and aiming from a launch point use the direct bearing. Enemies still use their own short local search.

The host tests cardinal and diagonal links at one metre outdoors and half a metre indoors. Clearance is 65 cm and 58 cm respectively. Outdoor height changes use Rowan's gallop slope. The bake rejects narrow traverses over steep rock and floods the graph from Brindlewick to exclude disconnected shelves. A traveler who lands on one of these can join the reversible network with a one-way descent.

**Across the valley.** Split the outdoor graph into 32 m squares. Keep one crossing per continuous stretch of up to 18 steps on each border. Both banks must allow travel along the stretch. Retain diagonal links without two orthogonal steps around the corner. The local search in `trailgrid.h` assigns 10 to a straight step and 14 to a diagonal. `tools/passes.c` fills each square from each doorway. It stores costs, destinations and runs of up to 32 steps in a single direction. It then walks every encoded connection against the actual grid. A second flood verifies that every point in the field can reach at least one doorway inside its own square.

**In play.** Try weighted A* for nearby trips and smaller maps. For a long trip or a difficult local approach in FIELD, solve only the two endpoint squares. A* follows the baked crossings using exact costs and an octile lower bound. Reconstruct the entry, baked links and exit in order. Both searches reuse the same sparse workspace. The limits are 4,096 visits per search, 4,096 unsmoothed points, and 120 KiB for the principal arrays including local fills. No per-frame allocation. Sheet coordinates are transient. All the planner needs from a saved flag is a world coordinate.

Shortcuts test the baked links around the squares they traverse and recheck the grade of the final segment. The immediate turn also checks live scenery. Only the bends, up to 128 per route, and invalidation state survive in Game. Position, travel mode, target and deviation govern replanning. This is a directional aid. It cannot predict moving occupants or guarantee a shortest path. No walking data enters a save.

## Seven sails and format 21

Tag 232 stores one pattern per profile. Bit 0 records Veil's copies of the class wishes. Bit 1 records the personal keepsake. Pupil i owns bits 2+2i and 3+2i. Codes 1, 2 and 3 are sun, swan and moth. The seven slots are all empty or all filled. The reader requires a water choice and Veil's lead before any pattern, and a launch before the keepsake. Reject tag 232 and tracked quest ID 17 on purported pre-21 records. Earlier profiles keep their positions and default to no pattern.

The brush selection, confirmation and performance are transient. The first launch stages the two stock changes on one copy, commits the design and requests a checkpoint before the first note. A reload during playback returns to the bank with all seven boats. Repeat folding changes the pattern without a second reward. Cottage and river both render from the same value. The loom retains its unsaved decor preview across playback. The bench stands over water to preserve legal pre-21 positions.

## Wildlife and format 22

There are 151 authored dens. Each running game has 14 animal slots. On entering a different 32 m field cell, `surveyDens` copies the animals in both the old and new lists by den identity and remaps the subject of a sketch. The den key seeds each new animal. Only residents within 38 m move. A 48 m overlap covers the walk or flight radius, and the 23 m drawing range stays well inside that. Changes of landscape explicitly reset the pool. No animal coordinates or cell indices belong to a profile.

The first four species still use the original sketches and Quiet Step. Tag 233 is a separate bit mask of the goose (1), owl (2), ibex (4) and crab (8). Tag 234 stores either zero or one of those earned bits. The first paper lamp pays 12 XP and five Crafting points. Replacing it has no cost or payout. Older profiles start with both fields zero. Temporary animal trails, call and reply timers, the chosen book page and a lamp preview are transient. The Y action at Ivi is distinct from X for a quilt story.

## Blue Twine and format 23

Tags 215, 216 and 217 now accept 16 bits. Eda owns 0x4000 and Jory 0x8000 in all three masks. Through format 22 the upper bound remains 0x3fff. No extra tag records the gift. Hearing both speakers grants the sun catcher, patch sides set the glass colors and the same check enables a rest in the field. Rest advances to 19:30 or 06:00 using `passTime`, updates residents, wildlife, interaction and camera, and saves. It never calls the bed's healing or immediate crop completion. A single speaker leaves a clue. A fresh game can take either route and a finished quilt can add more voices.

`windows.c` reads the actual position at the time of greeting. A resident may have stopped to talk beside a different waymark than their next scheduled stop. In this case the ordinary `nearbyPlace` query also supplies a Y reading from the conversation. It calls the same `readPlace` as an approach from the other side, with one discovery reward. Actors pause in the full talk radius when visible. The six routes share the bounded place/advance logic. During continuous play, a resident may jump ahead to their scheduled place only if both ends of the correction are over 40 m away.

## Embedded data

Make knows the inputs to `src/render/assets.S`. Zig 0.14.1 can still reuse an old object when only an assembly `.incbin` input changes. The cross rule now passes a content digest as a compiler argument. `tools/embedded.py` also checks the linked executable against the exact aligned bytes of every source block, including on stripped ARM builds. `./build.sh` serializes shared builds with flock where available. Each Make invocation still runs up to four jobs. Use one Make process when invoking the Makefile directly.

## Passing through Willowwood

Tree spans already partition each scenery buffer. Starting with 0.43.1 the CPU projects each nearby trunk onto the camera axis and a signed perpendicular. It tests the crown against the path to the subject. Leave clear trees in their original opaque batch and skip the entire span for a deep overlap. Only the 0.78 m band around the edge needs a separate GLES2 program after the opaque pass. This limits expensive fragment discard on the original Tekko. Projected distance to the subject, shoulder height and lateral separation control an ordered 4×4 coverage mask. Retained samples write depth. The subject can be the traveler, a speaker or an animal under study. At most 16 contiguous ranges borrow the same buffers each frame. On overflow the nearest obstructing tree can be hidden for a frame. Aerial runs retain their wider exclusion. Boulders still use ordinary camera collision. No extra textures, geometry uploads or per-tree alpha sorting. The new CSV fields count masked ranges, their triangles and overflow events. Calls and triangles in the existing totals include these.

The guide takes a stop's caption from the live resident. A route segment keeps its “On the move” label even while paused to talk. On placement after a reload or a clock change, a scheduled walker cannot occupy the same spot as the player. Search a short distance back along their compiled path, skipping stationary periods in one step. Resume from that time once the player moves. The save still holds the player's position and world clock. Schedule delays remain transient.

## Willowwood School and format 24

Area 18 is an ordinary interior with its own collision, local plan, door and return point. `classroom.c` owns interactions and the task for each side of the river. `shutters.c` handles the three-ring puzzle. Both rendering and hints use the same positions, ray source and signed bends. Only the active animation interpolates. Closing a changed puzzle requests one save. Finishing grants practice and XP once, saves immediately and leaves the wall and both exterior signs lit. The cupboard uses the same bounded transfer as the cottage. It unlocks locally, independently of the deed.

A visible journal row can change when another discovery comes in. Stable quest 18 can be visible at row 15 even with all three earlier river pages hidden. `journalRow`, `journalId` and `journalCount` map between them. The house, a brass rubbing or the pair of family stories reveal the page. A new mark respects a player’s current lead and pin. The boat keeps its separate name clue for the road.

Save tag 235 uses bits 0 and 1 for the chalk and brass, bit 2 for lighting the window and three 3-bit stops from bit 3 upwards. The two marks require the corresponding place records. Rotation requires both marks. A lit window requires an unbroken path. School saves require the school discovery. The cupboard needs no new item storage. `futureField` checks the older journal and tag ranges before decoding, including the original 14-speaker mask. Pre-24 saves retain their exact positions, including the old western approach. A family gift can reveal the new journal page immediately.

## The southern post and format 25

The three existing stops are permanent place IDs. Their first reads open stable journal ID 19, independently of IDs 15–18. An explicit X starts each leg. A further X at a stop can track the story. Calling Mallow retains a chosen active task or pin. The regular people lookup supplies Jory’s location, including during a walk. There is no fourth marker to collect at his house.

`procession.c` samples two short polylines built from the same roads as the ground painting. In escort mode, the simulation advances by distance, turns on the spot at the relay and lets a rider catch up. The guide queries the same point as the actor. The beech uses twelve angular sectors in a disk of radius 6.6 m. Collision keeps the center out of reach. The compass points to the nearest unopened flower. A step into any remaining sector counts. Gliding over one does not. A 72-tick quiet period or leaving the circle checkpoints a partial walk, and the last flower requests an immediate save.

* Tag 236 holds a phase from 0 to 7, from first call through the one-time family gift. It requires the places already read on each completed leg.
* Tag 237 holds distance in 1/16,384 of the current leg, or zero while awaiting an action. From the final flower onward it stores the moment the post resumed modulo 12,960 ticks. Sampling this six-hour circuit from the world clock includes three rests in each direction and costs no offscreen path searches. The field rebuilds the pose on arrival. The chart renders the same position.
* Tag 238 records twelve opened sectors. All twelve are required when regular service runs. A partial mask is only valid at the beech stage.

Older profiles inherit their existing place notes and zero for all three new fields. No prior visit erases a reward or prevents a return. There are no serialized rig poses, lane indices or audio voices.

## Fox and format 26

Tag 226 records the picture in Fox's possession. It is written on first delivery with the one-time 25 XP. Earlier releases encoded only the most recent picture. Preserve exactly that picture and its corresponding reply on upgrade. There is no record of an earlier selection to reconstruct. Optional tag 239 (`otherWing`, zero or one) chooses the alternate dye, and requires a delivered letter. A pre-26 record carrying this tag is incompatible. `wingInk` supplies both cameras, the wing swatch, the letterbox cursor and the list outcome. The keepsake, wax seal, reply and journal always use tag 226. A dye request changes no time, pin, quest, reward or delivery history.

Each paired arch owns a hint alongside its destination and orientation. The journal consults the same first hop as the compass. Other hints can depend on the current room, the bank or the missing record. The journal checks derive from progress, including already consumed materials on a completed quest. A child can read the old reply at any point after delivery.

## Gannet and format 27

An open hill just south of the barley barn holds three ewes distinct from Len's village lambs. Only the nearby rectangle activates their steering. Interactions, drawing and animation consume the simulation's positions. An approach from behind blends the pressure direction into the traveler's actual direction of motion. Straight repulsion amplified rounding errors after a reload. A whistle within 11 m attracts a group. They use the existing bounded local path search, keep soft separation and wait if the traveler gets 14 m ahead. The herd never blocks the player. The flags are a 4.1 m return circle. The barn, clover patches and walking paths are usable without starting another quest.

Quest 20 becomes visible from the dawn story, the barn, a whistle or the first time an ewe moves away. Tag 240 holds called and returned masks, Len's single award and the morning schedule. Tags 241–243 are Bran, Flax and Midge. A nonzero value minus one contains two 12-bit offsets at 64 units per metre from (40, −121). The movement radius includes spare clearance for rounding. Reject impossible mask pairs, off-pasture points, stored loose positions for returned animals and coordinates inside obstacles. A manual save preserves a group in motion. Checkpoints cover a whistle, a pause in movement, a return and leaving the active area.

Returned sheep settle at their stalls. At the first dawn after Len receives the wool, daily outings become a function of the saved valley clock. On later visits no path history is loaded. Marn's Y action now advances the day for every traveler. The separate supply shortage test still picks a journal destination. Asking for a story, cancelling and receiving a gift leave the clock alone.

## Field fences and jumping

Eight authored runs share their endpoints between simulation and rendering. The spare two bytes between each page's height and plant arrays now index a short list with a six-metre border. Each run draws from its midpoint cell. Posts use the same ground samples on both sides of a page boundary. A ray or body checks the upper beam interpolated between the two posts and a higher cap at each post. Treat the volume below the upper rail as solid.

A galloping sunhart covers 5.16 m in the 416 ms lookahead. Test the course of the stick against nearby runs. Ignore shallow angles, walks, combat and clear gaps. Nearby manual jumps use the same stronger lift. Preserve ordinary slide, body separation and terrain checks while clearing a rail. Only the air path across wood uses the lower clearance threshold. Keep the last safe ground under the normal save and recovery rules. A resumed rider needs clearance for a 49 cm radius.

Rowan and the rider share compression on touchdown. The jumping sunhart pitches about the hips, folds the front legs before the rear and reaches on descent. The blanket and post bags ride on the same joint. No additional saved state.

### Hoof placement and combat poses

`src/game/hoofbeat.c` and its header define the walk, diagonal support at a trot and four staggered impacts followed by suspension in a gallop. Move the phase by distance traveled after collision. Every leg uses the same stride and contact fraction for simulation and drawing. Each species has its own scale and each rig has separate front and rear lengths.

Rowan keeps four temporary world contacts in `Locomotion`. Sample the surface on touchdown. Carry the same point around a bend, replant after an abrupt change of direction and release on takeoff. A dismount, a transition or a load clears the tracks. The saddle follows the chest with a separate pose for the mounted traveler. Mallow, grazing fawns, sheep, ibex and hounds use the local grade without allocating tracks. The shoulder slides under the coat to extend reach downhill. An excessive drop leaves a foot in the air. Each animal still collides as one body.

On the sunhart skeleton the stifle (hind knee) and hock now have opposite bends. First solve from hip to ankle with a variable upper span and a backward pole. Use the resulting hock as the endpoint of a second two-bone solve with fixed thigh and shank lengths and a forward pole. This leaves the four existing support tracks and saddle intact.

`src/render/reed.c` drives both Reed and meadow hares. A cycle covers a speed-dependent distance. The front pair lands first. The rear pair comes forward, takes the weight and pushes off. Use the grade under the animal and the distance within the bound to place the sole, then solve from that sole back to the shoulder or haunch. The quiet listening pose lifts only the front feet. A basket uses a separate resting pose. The listening timer and stride are transient.

The stone hound counts fourteen ticks from the damage window to landing. A perfect guard suspends attack recovery while the landing continues. Copper Bolt uses the remaining distance down the painted lane to time a single bound. Neither changes the reach used by combat.

## The Bellcut and format 28

The first pair of signed grids meet at Z −232. The 8 × 8 southern grid adds 64 pages without padding either flank. Page ownership is fixed at build time. Outside the village, a sheet uses its own paint and local shader scale. The 36 close slots stay shared across the seam. Both coarse plans see all close neighbors before visibility filtering. No landscape replacement or mip generation occurs at the join.

ID 24 starts a second discovery mask. Tag 244 records IDs 24–29 independently of the original 24-bit record. A format 27 or earlier FIELD position must still fit its own release's geographic bounds. No progress bit or inferred visit is set on migration. Map scroll and pin are transient. The tide uses the saved game clock. Proximity to the mouths and the air rhythm determine the phrase heard in the hollow, using the existing effects pool.

## Story so far

[Recap](../src/game/recap.c) projects the current save into an ordered set of witnessed subjects. Reading costs no save writes. The first page always exists. Each visible plate must lead to an available story ID. A page can change subjects between a personal errand and a regional investigation as the player finds new evidence. The question can reflect another subject, but only if its triggering fact exists. The current task comes from the same function that drives the journal, including guidance out of interiors.

Reading pauses the world. The page number and return row belong to the menu. Opening the journal never calls trackQuest. B from the book of memories goes back to Pause. In 0.73 the 22 story plates and three clue drawings share one 840×960 RGB texture, 2,419,200 bytes before driver padding, clamped on both axes. Vesper, Penny, the stag, the press and the exchange read existing evidence each time the book opens. The relay and kiln reuse the story drawing path in the inspection panel. The lark in the school and on the boat is geometry in the scene. Its orientation, beak, wards, rings and colors follow the surface and the existing puzzle state. Neither illustration system needs a new save field or streamed terrain pages.

## Conversation records

Format 29 reads formats 1–28. The first 96 bytes including the checksum account for the same character fields as before. Every optional pair still takes eight bytes before that checksum. A 4096-byte bank holds up to 500 pairs. The writer checks the maximum possible encoded size at compile time. The larger limit costs stack space during I/O. Ordinary files contain just the values the player needs. No writes for simply looking at a list or re-reading an answer.

* Domain zero retains every original tag. The upper 16 bits now select a domain. The lower 16 identify an owner within that domain. Unknown contents, unknown topic bits, unsupported versions and oversized records protect both banks against rewriting. Duplicate or out-of-order fields, broken prerequisites, a missing invitation and zero-length memories fail validation.
* Domain one belongs to a traveler. IDs 1–20 are permanent. A first direct interaction sets bit zero. An answer records its own numbered bit in the same word. A cross-speaker question checks the traveler's prior conversation before allowing an introduction. At most 31 topics per contact fit in this form. An absent contact costs nothing.
* Domain two belongs to this world's outcomes. Entry 1 is the stamped ladle. Duck and door each require the entire chain. The permanent choice, cottage gift and 18 XP commit in the same snapshot. The clock can advance on accepting a meal, never while choosing an answer. The chairs, guest poses, active line and preview are temporary. Continue places the traveler in the aisle. The single-player slot still owns both domains.
* A bank full of unrelated values is the wrong representation for thousands of changed objects. At that scale use bounded per-region sections, with their own lengths and unknown-section protection. The regional masks for 24+32 geographic sights need successors before filling. No region is serialized on eviction.

The guide still searches static walking links. When a person pauses for conversation on the next leg, it tries two arcs of at most five points within talking range. Collision, slope and both occupants' radii govern the detour. The display hint never supplies player motion. The dialogue camera also tests the near side of the lamp at the foot of the bell.

## Copper post

Two authored stations span 150 m east and 13 m north. The rendering and movement code use the same 24 chords sagging 11 m below the straight line in the middle. Both docks sit 4% in from the masts. The 138.52 m horizontal journey takes 826 travel ticks plus two 85-tick vertical lifts at 60 Hz. Regular field rendering and streaming follow the traveler throughout. The open cradle adds transient detail to the same scene. The camera can turn while stopped. The three close views reuse the world geometry with the traveler hidden.

Domain two, entry 2 (`0x20002`) records the page, three pipe voices, balanced brake, lit glass and delivered letter. No entry means no attempted mechanism. Every fact requires the relevant visited landmark. The signal requires all three voices. A full crossing requires both working stations. Unknown high bits, unknown entries and later quest IDs preserve the banks. There is no change to the format 29 envelope. The 28 XP and receipt are one checkpoint.

The ride is a single scalar time coordinate in either direction. The clock advances while the brake is down and freezes in Pause. Save projects to the departure dock using the same safe-ground rule as gliding. A premature return or a Leafwing jump earns no letter. Continue calls an empty cradle from either side. The flight transfer keeps the traveler's real altitude and departure fallback. Unfinished brake positions and pane choices reset when the player leaves the mechanism. No location, movement or menu input is restored from an airborne pose.

## The Salt Reach

The third survey appends pages 320 through 383. Walking south down the lamp steps crosses Z −488. A narrower pass connects the earlier and newer basins just north of this join. `beforeSaltwake` describes the complete older footprint. The new ellipse centres on (0, −611). Its two shallow basins use a common 1.25 m brine surface. The causeway is graded rock. Height queries and flight use the ground under the water and the obstacle check includes depth and clearance. Cold loads can always consult the compiled relief.

Ground plans remain resident. A pool of 24 GL buffers holds distant trees and buildings. Rows are keyed by sheet and latitude. Rank the rows by distance to their rectangles in both axes and replace only an owner outside the selected set. An evicted row cannot submit another row's props. Fill the initial window at startup. On movement or Continue give priority to the standing patch, then compare the nearest missing row and the closest predicted detail requests. Use at most one scenery or detail upload per frame even on a distant Continue. This pool never owns lighting, terrain or collision. `cache_rows` counts live slots and `row_pending`, `row_built`, `row_evicted`, `row_bytes`, `row_cpu_ms` and `row_upload_ms` cover the extra work separately. The coarse ground, paint, occlusion and navigation pages still have a fixed cost per added survey.

The [regional search](#walking-directions) now finds the fork and both shoulders of the windlass cliff from collision. Beyond 64 turns, merge nearby bends only with extra clearance on the real triangles. The planner still retains at most 128 turns and never needs a search grid proportional to the world. Changing the survey also requires rechecking unsigned masks, upper bounds, cold starts on isolated banks and all-pairs guidance.

Format 29 domain three entry 1 (`0x30001`) stores nine observations, starting with ID 30. Also write a zero mask for a traveler beyond the former boundary with no notes. This is a critical location marker. Readers through 0.55 then protect the bank without trying to move the traveler back to town. Reject a missing marker at a new position and a redundant empty marker in the old country. Visiting another area without making a discovery needs no new record.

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

The 0.73 x86_64 build uses 836 bytes for a Save and 11,696 for a Game. The upper bound is 1,672 bytes including the 96-byte base and 197 pairs, with room for a further 303 pairs. The bound now counts the two recovered-goods words, all five Bellbough records and both new contacts. The byte writer stops at the bank limit. A second check against the schema bound precedes the checksum and the existing decode check. A [0.72 traveler](VALIDATION.md#073--the-second-knock) grew from 1,136 to 1,184 bytes on completing the new chapter.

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

## A whistle at the pass

* Format 29 domain two record `0x20007` holds the kid, drum, release and call in low-to-high order. The kid and drum may be inspected in either order. Release requires both. The call requires release. Omit zero. Reserve `0x20006`, `0x60010` and bit 5 of the book for the future-data fixtures. Use `0x60011` for furniture 16 and `0x60040` bit 6 for Len’s tale. The writer emits the new story after the pottery record, with the same check and bank verification as the other domains. Reject an impossible combination. Preserve a newer record, including an unexplained journal ID 25.
* Three things can open story 25. Reading the molt already counted in 0.65. The two field interactions record their own evidence. Only an explicit choice can displace an active earlier story. The two marks in Found Places derive from the call together, outside the village's 16-bit survey. The same ground coordinates feed the route preview, gate arrival, zoomed atlas and perch inset.
* The 33.1 m line runs from the drum at (286, −80) to the kid at (316, −94). Keep one transient grip and no distant combat AI. At 60 Hz there are 91 ticks of warning before the downstroke and 18 ticks of grip grace. Story, or two failed attempts in the same visit, gives a steady grip. Leaving the hollow or reloading returns the loop to its drum. Save the release before the shepherd picks up the passenger.
* The lower and upper perches at (300, −66) and (390, −34) are 95.5 m apart horizontally and 63.2 m apart vertically. The authored rise and bank run for 660 ticks each way. Only the rider’s position follows the arc for terrain residency. A save during flight uses the departure coordinates. Arrival puts the traveler on clear ground, resets the follower trail, restores the shoulder camera and checkpoints. The sky road on paper follows the same curve. Rime and Leafwing retain their own flight models.

## Afterlight

The Last Watch uses four separate room IDs, 19–22, plus their own entry and exit sites. Transition through paired sites and face away from the door on arrival. The hall's sloping floor is shared by the room, camera and traveler. A local reflection consumes one R1 edge and 12 mana. It can't repeat on a held button. One reflection plus the traveler's grounded foot must hold opposite rings for 42 simulation ticks. The imprint, its age, partial screw travel, hammer motion, glowing rays and the short reenactments are transient. L1 with R1 retains Hearthfire.

Format 29 record `0x20008` stores the eight stable facts in `afterlight.h`. No record means no entry. Validate the glass on entry, the open press before the slips, and the slips, damaged seal and hearing before the saved refusal. The bowl and the boots are independent. A door on a saved character never requires replaying an earlier visit. `hallGoal` routes between the hall, scribes and bunks, uses the court for the forge and gives a usable exit to someone tracking another story. Evidence controls questions separately from the quest.

The 0.67 static room buffers total 116,160 triangles, 219,035 packed vertices and 348,480 indices (4,103 KiB). Only one space submits its room geometry. The CSV column `render_area` identifies the drawn scene for menus and character previews where it may differ from the traveler's saved area. Use those room loads as the baseline for an on-demand cache.

## Open doors

[homes.c](../src/game/homes.c) holds the six houses in Brindlewick, areas 58 to 63. [render/homes.c](../src/render/homes.c) draws them with the shared half-size room.

| Key | Stored facts |
|---|---|
| `0x200004` | One word of 28 bits: houses seen, kittens found, who lives at the cottage, puzzles done, the thing being carried, things given back and the share in the shop. See [homes.h](../src/game/homes.h). |
| `0x210003` | The sweet shop's jar, in day-ticks. It needs a share. |

Records are written in rising order and the reader insists on it. `check74` saves every kind of late record together, because [one pair was once the wrong way round](VALIDATION.md#0951--a-bow-and-a-needle).

**The puzzles are not saved.** `Household` holds the levers, papers and clock hands and clears on the way in. Only the finished ones are kept.

**`houseOf` and `homesWay` are in `roads.c`.** The map tools link without the game. Any story followed indoors points to the door out.

**The jar fills with the inn and the wagon**, in `serveCustomers`, while the traveler is moving about.

## Do come in

[callers.c](../src/game/callers.c) holds seven more rooms, areas 66 to 72, and [render/callers.c](../src/render/callers.c) draws them, their furniture and the signs outside. The rooms use the same carpentry as the six in Brindlewick, from [joinery.h](../src/render/joinery.h).

| Key | Stored facts |
|---|---|
| `0x20000d` | One word of 16 bits: seven doors seen, five puzzles done and two bits for the share in each shop. See [callers.h](../src/game/callers.h). |
| `0x210004` | The Second Bowl's jar, in day-ticks. It needs a share. |
| `0x210005` | The bakery's jar. |

**One counter serves three shops.** `openCounter` takes a trade and `counters[]` has its goods, its parts and its words. `mindShop` fills all three jars. The sweet shop's own records haven't changed.

**`Call` is not saved.** It holds the ropes, crabs, jars and notes, and clears on the way in. Only a finished puzzle is kept.

**A door faces whichever way its wall does.** `callFacing` is used for the way out, the sign and the tests.

**`journeysEnd` stops when it would go back the way it came.** For a story nobody has begun, two places can point at each other. Where it used to stop depended on how many areas there were.

A new room also needs a case in `plans.c`, and `tests/survey.py` fails without one.

## Nobody ever knocks

[visits.c](../src/game/visits.c) holds nine more, areas 73 to 81, and [render/visits.c](../src/render/visits.c) draws them. They're calls 7 to 15 in the same row as the seven above. `callDoor`, `callOut`, `callAgain`, `callFacing` and `callTown` answer for all sixteen. The shared furniture is in [callroom.h](../src/render/callroom.h).

| Key | Stored facts |
|---|---|
| `0x20000e` | One word of 22 bits: nine doors seen, seven things finished and two bits for the share in each shop. See [visits.h](../src/game/visits.h). |
| `0x210006` | The Toast Works' jar, in day-ticks. It needs a share. |
| `0x210007` | The Midnight Kitchen's jar. |
| `0x210008` | The Chocolate Tap's jar. |

**`visitTick` runs once a step indoors**, for the toaster, the bubbles, Old Moss, the easel and the toys. It keeps its clocks in `Call`, which isn't saved. Nothing in it can fail for good: the clocks wait, or go round again.

**`bubbleAt` and `toyAt` are used by the rules and the pictures**, so what's drawn is what can be walked into.

**The portrait is drawn from the save**: hair, skin and coat. Nothing about it is stored except that it was painted.

The next free tags are in the section below.

## Wild things

[wilds.c](../src/game/wilds.c) has eight neighbors with 33 places to be found. **Nothing about where they are is stored.** Place, pose and shyness come from the clock, so they cost no simulation when nobody's near. [render/wilds.c](../src/render/wilds.c) draws them. They aren't in `habitat[]`, which is still the eight older animals. That table went from 151 dens to 181, and `tools/habitats.py` refuses more than fourteen within reach of any spot.

[gully.c](../src/game/gully.c) has the rules of Snaffle Gully, area 82, and [render/gully.c](../src/render/gully.c) draws it. Its walls and washing lines are in [gullyplan.c](../src/game/gullyplan.c), because the map tools link the world without the fights.

| Key | Stored facts |
|---|---|
| `0xa0501` to `0xa0508` | Where and when each neighbor was first seen, packed like the older field notes. |
| `0x20000f` | Two bits for Ivi's frames: read, and filled. |
| `0x200010` | Sixteen bits for the gully. See [gully.h](../src/game/gully.h). Beating Ma and having supper with her can't both be set. |

**Two ways, one ending.** `gullySettled` is true after either. Everything else asks that, not which one it was.

**The safe line.** Nothing passes `GULLY_LINE`, in any mode, and nothing can be hit from behind it.

**Sheets aren't saved.** `Game.sheets` counts down until each one is hung up again.

**The notice board has 128 places now.** `BoardNews` has one 64-bit word for chapters and one for side notices.

The next free tags are in the section below.

## Finders keepers

[trove.c](../src/game/trove.c) has the rules for treasures, trails, collections and Velvet. [troveplan.c](../src/game/troveplan.c) has the cellar's walls and furniture and the treasures' names, because the map tools link the world without the rules. [render/trove.c](../src/render/trove.c) draws all of it. The cellar is area 83, reached by a hatch in the cottage.

| Key | Stored facts |
|---|---|
| `0x200011` | Fourteen bits for the arms. Two for each trail, one each for which of a pair is in hand, then the cellar seen and Velvet met. |
| `0x200012` | Twelve treasures and six small pools that stay frozen once somebody's frozen them. |
| `0x200013` | Twenty-four small finds, three finished sets on show, and whether Rowan's socks are off. |

**Pairs, not replacements.** A new weapon has the same number as the old one of its kind. `holds(p, SWORD)` says that Bodkin is in hand. Damage, reach, pace and the picture all ask that. A trail has to be finished before its bit is valid.

**Tricks.** `Missile.hops` and `Missile.home` belong to a flight and are never saved. An arrow can hop twice, and only to somebody it could have reached. Light from Come-Back can hit each foe once on the way out and once on the way back.

**Hiding places are data.** `props` says where, what it asks for and what's in it. Nothing about an open one is saved until its treasure is taken.

**Directions.** `roadTo` knows Owlhold's two doors. In `localTask`, a later chapter with no road from an old room lets the room answer.

## Near and far in the same square

The country outside Hearthvale is stored in squares of 16 meters. Since 1.01 a square starts with its grass, then its flowers and woodland trees for close to, then simpler ones for far off, then everything else. `Meadow` in `render.h` says how long each part is, and `staticGeometry` in `scenery.c` leaves out what it doesn't need. Nothing is uploaded again.

* **Past 30 meters** grass thins out, a few blades at a time, down to a fifth. Apples become three triangles each.
* **Past 48 meters** a square uses its far flowers, ferns and mushrooms. In Bellbough it also leaves out what's inside the Common Tree.
* **Squares out of sight are skipped exactly,** by their real edges. Portraits push the picture sideways, so they keep the old, looser rule.
* **What's left out has to be listed in the order it's stored,** or a tree that's in the way of the camera won't be hidden.

## Where a frame goes

Measured on a real Tekko, for 1.03. The screen changes every 18.1 ms. The processor gets a frame ready while the graphics chip draws the one before, so together they have two of those, 36.2 ms. **A millisecond saved on either side counts the same.** A frame that needs 37 waits for the next change and takes 36 instead of 18.

* **The graphics chip works through corners, not pixels.** Drawing less than half as many pixels saves 3 ms. Drawing twice as many triangles costs 10.
* **It works through every corner between the lowest and the highest in a draw,** whether or not they're used. The few hill pages that join the near ground to the far mentioned corners all over the sheet, so 300 triangles cost nearly a millisecond. `drawHorizon` in `stream.c` gathers them into a short list first.
* **Whatever moves costs twice.** It's built and copied every frame. A thousand moving triangles take the processor about half a millisecond, and a thousand still ones take it almost nothing.
* **Tell it what to forget.** `forgetDepth` in `gpu.c` says nobody wants the depth of a finished picture, and the screen is cleared before anything's drawn on it. Without that the chip copies both through memory. Two lines, and late frames went from 16% to 10%.

**Things that stand still** go through `stillAgain` and `stillKeep`, in `stills.c`. Draw between the two. The first time, it's put on a shelf in graphics memory, and after that it's only pointed at. Anything that changes the shape has to be in the `look`, and anything that moves has to stay outside.

**Backs nobody sees** are marked when a model is made. `tools/backs.c` looks at each face from behind, in every direction, and if something's always in the way `drawModel` can skip it. That's a fifth of a person. A mirrored hand turns its faces over, so the sign comes from the joint.

**The far countries leave out what's behind you.** Everything built at the start of a district, like mills, arches and hay, used to be drawn whole from anywhere. `buildPart` in `scenery.c` cuts it into at most 96 lumps, in the order it was built, and `drawMonuments` only sends the ones in view. The White Spine's busy view lost 3,700 triangles and looks the same.

**A house hides its own walls.** `sortWalls` in `scenery.c` puts everything on a village house into its body and four walls, going round. Each wall has two parts: what's always drawn, and the small things between the two `upClose` marks in `village.c`, which are left out beyond 28 meters. `visibility.c` already knew what's behind a house, so each wall is one more thing to ask about. Anything on a wall that's no higher than the eaves sorts itself. `tests/twice.c` and `tests/flicker.c` add the houses themselves, because `villageCell` doesn't have them any more.

**Every region has a limit,** `REMOTE_VERTICES`, which is 76,458 triangles. Windmere and Blackroot are within a few hundred of it. Use `linkBeam` where nobody can see the end. On a desktop computer the game stops if there's too much.

**To see how a place looks,** `build/sights` stands a camera anywhere and takes a picture. The line to type is at the top of `tests/sights.c`.

Two things were tried and taken out, because the Tekko said no. Sending each shared corner of a moving thing only once cost the processor 3 ms and saved nothing. Joining the far woods into fewer draws made no difference at all.

## Looking twice

`tests/flicker.c` knows the shapes, and compares them two at a time, a place at a time. It never sees people, creatures or anything that moves, and it lets small patches through. `tests/twice.c` looks at the finished picture instead. It links the real game, plays a recorded journey, and every so often draws the same moment four more times with the camera less than half a millimeter away. An edge hardly moves. Two surfaces in the same place swap over in patches. If it's still happening in the next frame, it counts.

Then it sends a ray through the patch, builds the area again, and prints the addresses that drew whatever the ray hits first. `land.c` and `rig.c` are copied into `build/` with one line added each, so the game itself has no test code in it. The build stops if either line can't be added. Still things are drawn again from the start while it's asking, because what's on the shelf has no address.

`tests/mash.c` has no pictures. It plays part of a journey, then presses buttons at random with the memory checkers on. Every half second there has to be a save that's valid. Every two minutes it has to be able to get back to walking about by pressing B, A and Start.

With `nosy` it looks at things instead. It plays each journey, and every time something new is saved, three copies of the game set out from there. Each works out where it can walk to and goes up to twenty things in a shuffled order. Stories are written in one order and children pick another, and then a save can have something seen with a step missing before it. The game won't write that down. The shuffle matters: things that belong together are numbered in story order.

**How people stand about** is in `src/render/manners.c`. Only drawing knows about it, so nothing there is saved and nobody's day changes. Each person drawn lately has a small memory: which way they've got to in turning round, when they last waved, and where their hands and head were. `mannersOf` turns that into a pose. If a pose changes all at once, `softenPose` and `softenHands` carry on from the old one. Animals use `turnTo` and `easeTo`, and `noticing` says how far to turn a head to look at you.

`tests/film.c` walks up to everybody, talks to them and walks away, and measures every hand, boot and head at every tick. `tests/jerks.c` follows everything with joints through the recorded journeys and compares each corner with where it was two ticks before. It leaves out you, anything beside another just like it, and camera cuts.

## The Starless Isles

`isleplan.c` has nine round islands and nine round things on them. `isleSolid` says no to anywhere that isn't on an island, but only for somebody on the ground. In the air `isleStep` moves the traveler with nothing underneath, and a quarter of the usual weight (`ISLE_FALL`, `ISLE_JUMP`). On landing, `islesTick` checks the ground. A near miss slides to the edge, and a real one is carried back by a cloud to the last place they stood. A save made in mid air keeps that place too.

One word is saved, `isles`: the lamp's three pieces, who's been met, who's been found, how far the giggling one has run, and how many games have been won. `validIsles` checks that they happened in order, and that the ending and Rime came first. Which spots have a star in them during a game isn't saved.

The area has its own sky, `starlessSky` in `gpu.c`, drawn as plain bands behind everything. The gap in the vale's night sky is a hole in the same loop that draws the ordinary stars. `fourStars` fills it once `LOOKED_UP` is set.

`tests/isles.c` walks and jumps off every island in sixteen directions. `tests/reach.c` finds every place to press A, and `tests/discover.c` asks the journal for the next step at each stage from every area.

## The Muddy Show

`show.c` owns the judges, what each entry is like (`entryLikes`), the ribbons and the rivals. `showPlan` in the same file says where the tent stands, and `render/show.c` draws it from there. The seats and tables that stop the traveler are in `world.c`.

Two words are saved. `show` has today's ribbons, the judges who've been pleased, the red ribbons and cups, and how many cloud melons and grumpy sprouts are in the barrow. `showbook` has what's on the tables, the two plants' secrets and the best ribbon from each table. `showMorning` clears the tables. `validShow` refuses ribbons that couldn't have been won.

The judge is chosen by the day, so all six come round in six mornings. `tests/show.c` checks that every judge likes something on every table that can be had without winning anything first.

## Gone fishing

* **[tackle.c](../src/game/tackle.c)** has the twenty fish. The first three are the old `Water` catches and still go in the pack. `whoBites` picks one when the line goes in, from the water, the hour and the sky. It never picks a special one before `MET_FATHOM`.
* **`Save.tackle`** (tag `0x20001a`) is Fathom, the float and the golden rod. **`Save.shoal`** (`0x20001b` to `0x20001f`) is the longest of each new kind, seven bits each, four to a word. `validFish` rejects a length that fish can't be.
* **`fishNext`** is the easiest one left. Fathom, the notice board and the needle all ask it, so they always agree.
* **[shoal.c](../src/render/shoal.c)** draws one body with twenty sets of clothes. `detail` drops the corners for the tank, where there can be twenty at once.
* **Six slips** follow `COUNT_SWIFTS` in [jobs.c](../src/game/jobs.c), in two sets of three. `riverJob` and `clubJob` say who can see them.

## Something in the pot

* **[cooking.c](../src/game/cooking.c)** has a larder of ten things: five from the pack and five from the barrow. `stirIt` compares what's in the pot with each recipe, in any order. Ingredients are only used by `useUp`, when something's eaten, kept or sent.
* **`Save.pot`** (tag `0x200019`) holds ten dishes, today's meal, whether today's order went out, how many have, and `BOOKS_RIGHT`. `potMorning` clears the meal and the order.
* **`orderToday`** comes from the sunrise, so it isn't saved. `dishPossible` leaves out anything whose ingredients the traveler couldn't have yet.
* **[money.c](../src/game/money.c)** keeps no books. `business` asks each till what it's doing. For an inn that isn't open yet, it adds up everything there is to pay before the first guest.
* **`settleJars`** pays one full jar to a save whose only shares were in the five far shops. It marks the save so that it can't happen twice. Buying any share marks it as well.

## Best behavior

The four animals at home and on the coast are drawn by code of their own.

| File | What it does |
|---|---|
| [pelt.c](../src/render/pelt.c) | One skin over a row of hoops, colored corner by corner, with tufts that start the color the skin is. Eyes with lids that shut. |
| [shaggy.c](../src/render/shaggy.c) | Claude and Sasha. The same bones, two coats and two heads. |
| [macaw.c](../src/render/macaw.c) | Stellum. Every long feather is blue on top and gold underneath. |
| [sage.c](../src/render/sage.c) | Andarna. |

**A pose is only numbers.** `Bones` holds a backbone, four legs, a tail and a face. Each mood says where they should all be, and `settle` moves from the last pose to the next one, so sitting down looks like sitting down. If nobody's been looking for half a second, it starts where it should be.

**Moods still aren't saved,** and nothing in the rules reads a pose. Claude's jump is the one new rule, `leap` in `catTick`. He always lands exactly on his spot.

**Closer means finer, and three distances are enough.** `lookedAt` sets `detail`, and everything asks `sides`. Colors are mixed in whole numbers, because it happens for every corner.

## Four new friends

[pets.c](../src/game/pets.c) is the rules and the words. [petsplan.c](../src/game/petsplan.c) is the furniture, the perches and the rock, without any rules, because the map tools link it. [render/pets.c](../src/render/pets.c) puts the four animals where they belong and [render/bigroom.c](../src/render/bigroom.c) draws the big room (area 84) and the yard (area 85).

| Key | Stored facts |
|---|---|
| `0x200018` | 25 bits: who's been met, who's had a treat and a stroke since sunrise, up to four hearts each for the three at home, whether Stellum and Sasha are with you, how many of Andarna's lessons you know and whether you've seen the big room. |

**Moods aren't saved.** `PetsNow` is made afresh by `placePets` whenever you arrive. Nothing counts how long you've been away, so there's nothing for a pet to be unhappy about.

**Closer means finer.** `lookedAt` chooses how many sides an animal's parts have from how far away it is. That took the middle frame of the big room from 19,545 triangles to 14,518. A picture check holds both new places under a limit.

**The Friends pages** run Reed, Cinder, the four, then the quilt. `FIRST_LODGER` is 3, after `PETS`, so older rows keep their numbers and the quilt is still one press up.

**Andarna's rock has to be dry.** The sea in that bay is a rule and not a wall, so a place can look free and still be under water when the tide's in. `tests/pets.c` walks round her at both tides.

## Whatever the weather

[day.c](../src/game/day.c) works the weather out from the sunrise count, the clock and the place. Nothing is rolled and nothing about the sky is saved. [skies.c](../src/game/skies.c) has Izzy, the hen, the snowman, the book, the umbrella and the musical box. [render/skies.c](../src/render/skies.c) draws them, and [weather.c](../src/render/weather.c) draws rain, snow and footprints.

| Key | Stored facts |
|---|---|
| `0x200014` | Seven skies, Izzy met, the umbrella and whether it's buttoned, today's snowballs and up to fifteen snowmen. |
| `0x200015`, `0x200016` | One bit for each of 56 tunes that's been heard. |
| `0x200017` | What the musical box is playing, counted from one. It has to be a tune that's been heard. |

**The calendar.** The valley keeps its five days of rain. Every fifth sunrise, starting with the fourth, is a dry one, and `dayInMind` gives those to wind, snow and fog in turn. `elsewhere` gives other regions their own.

**Snow costs nothing on other days.** When the valley's meshes are made, `snowCaps` changes the alpha of sloping corners from 255 to 254. The everyday programs treat both alike. On a snowy day three other programs mix white in at the corners, where this GPU already does its haze.

**The sound of it.** `listenTo` picks the theme. Outdoors a change has to last 150 frames before the tune follows it. Thunder is `FAR_THUNDER`, a sound and never a light.

**Waybells ring three times.** `far.bell` and `far.peal` belong to the session and are never saved. Neighboring stops never share a note.

The next free tags are `0x200019` and `0x210009`.

## Waybells

[waybell.c](../src/game/waybell.c) holds the names and the ride, and [render/waybell.c](../src/render/waybell.c) draws the post.

`0x20000c` stores one bit for each bell the traveler has rung. It only counts first rings. **Whether a bell can be ridden to comes from `farState`**, the same place that puts a badge on the world map, so an older save knows every place it has already found. A save with no rung bells has no tag and opens in 0.99.

**The map is the menu.** `ringWaybell` opens the world map with `far.ring` set, and `farmap.c` rides instead of following. `rideBell` uses `enter` like any door, so enemies go home and checkpoints work as they always have. The followed pin is kept.

**`sideSite` gives every open side adventure a place.** The needle, the notice, the Side page and the map mark all use it.

**`behindHouse` in [hidden.c](../src/render/hidden.c)** leaves out people who are wholly behind a building in Brindlewick.

## The camera and haze

`aim()` works out the turn, tilt, lens and near plane once a frame as four columns, `mx`, `my`, `mz` and `mt`. `place()` in each world program multiplies and adds them and returns the haze. Nothing that is the same for every corner belongs in the vertex program. Lamplight and shadows on the ground don't write depth, so pools can overlap.

## Muddy knees

[trades.c](../src/game/trades.c) holds the club and [render/trades.c](../src/render/trades.c) draws the beds, rocks, prints and pages.

| Key | Stored facts |
|---|---|
| `0x200007` | `club`. Joined, seven bits of marks for each trade, three things made and the presidency. |
| `0x200008` | `patch`. Seven bits for each of four beds: the plant, nights grown, watered and pleased. |
| `0x200009` | `finds`. Twelve treasures, five secrets, five animals and the six rocks opened today. |
| `0x20000a` | `barrow`. Five bits for each plant, then the five trails walked today. |
| `0x20000b` | `spoor`. Five bits for each present. |

See [trades.h](../src/game/trades.h) for the bits.

**Ranks aren't saved.** They come from the marks, with the same steps as every other skill. `validClub` uses them to refuse a marrow in the garden of somebody who couldn't have bought the seeds.

**Today's hollow comes from the day and the rock** in `hollowAt`, so closing the page doesn't move it. A rock is used up by the first knock, whether or not you stay.

**A trail is one site that moves.** `liveSite` puts it at the next clue, so the prompt and the needle follow without any extra sites. Half-walked trails live in `Club` and are forgotten when the game closes.

**The night's work is `clubMorning`,** beside the shop's and the housemate's. Beds and rocks are solid through `clubBlocks`.

## Room for two

[housemate.c](../src/game/housemate.c) holds the three newcomers and [render/housemate.c](../src/render/housemate.c) draws them, their belongings and the party.

| Key | Stored facts |
|---|---|
| `0x200006` | One word of 17 bits: who you've met, how many favors each has had, who said yes and to which question, the three things a party needs, whether they've moved in and whether they've given you something today. See [housemate.h](../src/game/housemate.h). |

**A favor is written down when it's finished.** Corners, pedals, the goose and the audience live in `Company` and are forgotten when the game closes. That keeps half-done errands out of the save.

**`validCompany` knows the order things happen in.** Nobody has a favor done before you've met, nobody says yes without three favors and a loft, and nobody moves in without a party.

**The party is a conversation with a camera.** `partyNext` turns six pages, `partyCamera` picks where to stand and `celebrating` keeps the villagers from being in two places. The save changes on the last page, so closing the game halfway only means having the party again.

**The morning's work is `companyMorning`,** called from the same place as the inn's and the shop's. `companyBlocks` makes the cart, the desk, the horn and the arch solid.

## Room to grow

[hillside.c](../src/game/hillside.c) holds the work on the cottage and areas 64 and 65. [annex.c](../src/render/annex.c) draws it.

| Key | Stored facts |
|---|---|
| `0x200005` | One word of 25 bits: seven pieces of work, the wall and roof colors, how far each pot has grown and which have had water today. It needs the deed. See [hillside.h](../src/game/hillside.h). |

**The cottage isn't part of the village any more.** The other eight houses are baked into the resident village buffer. This one has its own, in `cottageGeometry`, keyed on the first thirteen bits. It's built with the village while the game loads and again only when one of those changes, so nothing is uploaded on a walk. The untouched cottage is the same geometry as before.

**What's built is solid.** `cottageBlocks` answers for the sunroom, the porch posts, the swing and the lamps, and only for a traveler who has them.

**The plans page draws its own picture** from `rect` and `inkFace`, with the row under the cursor faded in.

## Pretty things and the world map

[finery.c](../src/game/finery.c) is the list, the prices and who can wear what. [farmap.c](../src/game/farmap.c) is the world map and the side notices.

| Key | Stored facts |
|---|---|
| `0x200003` | Sixteen bits, one for each thing bought. Append only. |
| `0x210001` | What's on. Five places of six bits, each holding an item number counted from one. Everything worn must be owned and in its own place. |
| `0x210002` | The area the needle is following, counted from one. It cannot sit beside a flag, a place or a work slip. |

`dawnAgain` carries the first two.

**`farState` stores nothing.** A place has been visited if its own history says so, or if somewhere beyond it does. It's reachable if the story allows the door. Add a new region to `farStops` with the stop its road comes from, then to `steppedIn`, `wayOpen` and `farStopOf`.

**`areaWay` is the only route finder for the map.** It uses `wardensWay` and `roadTo`, which return the next door. `check70` opens every one of those doors and walks all 702 pairs, so a region without a road back fails the test.

**`spots.c` lists what's on a local map.** `spotList` returns the sites standing in an area, ways out first, with the names from `sites`. `siteStands` is the same test the **A** prompt uses, so a new site appears on its map without any extra work. `wayTo` works out where a door leads from the route finder. `SITE_PIN` points the needle at one site anywhere. It's never saved. A save keeps the area instead, so site numbers can still change.

**`journeysEnd` finds where a story carries on.** It asks `questStep` for the next step, goes through that door in its head and asks again. The world map's star and the journal's green line use it. `check74` compares every story's answer with a walk through the real doors.

**Side notices** are numbered from `QUEST_COUNT` in the same list as the stories. `sideOpen` and `sideDone` read existing facts. A new optional adventure needs a line in each.

**Checks live in one table.** `checks` in `tests/adventure.c` is the whole list, `unit` runs all of it and `adventure DIR groups` prints how many there are. Release scripts must ask, not keep a copy.

## Paper and light

The Bell board and the journal use one list of unconfirmed adventures. The first 15 pages are always in the book. For each of the remaining stories, `discoveredPages` derives evidence from existing game state. Opening the board never alters a save. Choosing a lead adds a bit to the relevant format 29 word starting at `0x40011` only if the traveler needs a page. Save just the bits still awaiting evidence. Keep each personal map flag in its own record. A fitted journey bounds the actual walking path in the atlas and can pass its bends on to Trace.

Tor's page uses an existing hillside sketch for discovery and the lamp in the window for completion. Both survive a return from an older release. The conversation at Ivi's earns the paper tree. The room stores only placements. Furniture ID 17 starts at key `0x60013`, leaving the previous unknown-key fixtures intact. A placement without its required conversation is invalid.

The material alpha channel identifies emissive geometry during the scene pass. The final image belongs to an opaque handheld display. Discard that material flag when resolving to the window. For translucent interface pixels mix RGB by source coverage but combine alpha with factors ONE and ONE_MINUS_SRC_ALPHA. Applying the RGB factors to alpha twice punched holes in the result. An opaque desktop window can hide this bug. `--proof-book` asks SDL for eight alpha bits, verifies the prints against the page data, then draws the four lamps through the normal frame path and tests both the silhouettes and their opacity. Keep the original CPU and rendered tests together.

## Two journeys down the Ox road

The 488.27 m line has a checkpoint at 188.91 m. Both runs use FIELD collision, surface, view, streaming and fixed steps. Axle pitch and roll come from opposite ground samples. The moving assembly uses the traveler's position. Each stationary stand owns its own collider. While aboard, the safe position stays at the boarding point. Stops bank the bells from that leg. Retreat cancels only its unbanked notes. X at an end stand after Vico's thanks advances village time by 45 minutes and enters the other end on foot.

Format 29 record `0x20009` keeps stage 1–4 in the low byte and six clean turns above it. A new lead has no cart record until a visit. The first three notes are legal at the birches and the last three at Gannet. The shelf placement for furniture ID 18 starts at `0x60015`, keeping `0x60014` protected. Vico's topic uses slot 7. No extra reward flag is needed. The 0.68 x86_64 build uses 728 bytes for Save and 10,328 for Game. Both 29-story Odyssey banks use 920 bytes. The writer bounds all 167 possible pairs at 1,432 bytes, leaving 333 pairs within the current 4,096-byte limit.

## The six rooms below the Watch

The great hall stair opens after the local refusal. Vault arrivals pair room IDs 23–28 with actual entry sites and offsets. Two side houses connect the central wheel to the post loft. Use the ladder once from below to open the passage by the boots. Use the well lift once to open a door in the courtyard. Outside navigation still reaches the same field coordinates. Quest ID 29 begins on the refusal, 30 on the fifth fire.

* **GPU residency.** `chambers.c` keeps nine original or frequently visited spaces pinned (2,192 KiB here). Four reusable slots serve everything deeper, including the school and older complexes. Reuse an indexed buffer only where it saves bytes. A miss builds on the context thread at a transition. Each unpinned room has a 704 KiB ceiling and the four slots share 2 MiB. Count vertices and indices together. The GLES geometry envelope including the field is 14,735 KiB. Moving between rooms never closes over pointers into a previous slot. Solved mechanisms and actors draw separately. This is synchronous, measured in the seven `room_*` CSV columns.
* **Format 29.** `0x2000a` owns sky evidence, five fires, optional cat clasp, ladder and four three-bit detents at shifts 16, 19, 22 and 25. Reject detents beyond the two rails, either house's work without a visit, a letter before its clasp or a fifth fire without four answered fires and the correct dial. `0x2000b` holds a two-bit count of released locks and eight facts. Require the fifth fire before the heron, all locks before the well, both memories before the joint hearing and at most one signal afterwards. Evidence unlocks the mantle. The wheel, guardian and conversations share those facts. Unknown bits protect future data.
* **Recovery.** A shadow, live coal, held buttons, beams, damage to a closed clasp and time spent at the two bells are transient. A live heron encounter saves a safe entry behind the line. Defeat restores health at that entry. A normal reload retains saved health. Resolved locks survive both. Walking away and trying the other route never costs a permanent item.
* **Combat.** Only the open clasp accepts ordinary attacks. A single returning ray at the current sign releases one clasp. Keep the guide, ray width, shadow cast gate and guard check in agreement. Fan and tide vary by stage and difficulty. On the third release the wing settles. Companion hits cannot spend the last spring. `M_ECLIPSE` follows the active zone, with `M_SKYWORKS` behind the line. The gate horn has a separate three-note counter in the fixed mixer.

## The Underfair

Both the West Weighhouse and the barge hatch load area 29, a 28 × 34 m indoor market on the four-slot room cache. The apron, counters, pennants and great moth window share a static mesh. Each side of the span rotates around its own axis over 105 ticks. Freight, scales and the water surface are drawn separately. The shoulder camera passes over a counter and hides an intervening load. The traveler still collides with the stall. Entering from the west opens the west shortcut. The road can always be reached by the south stair.

* `Save.amber` owns physical evidence, two six-bit freight masks, the deployed span, introductions, the escort, the rule and the homecoming. The market writes optional format 29 tag `0x2000c`. The masks cannot share a load. The crossing must agree with both weight and hook constraints. Restoring a solved crossing skips its animation. Movement keeps both feet on dry ground while it lowers.
* The hand load, motion and following distance are transient. A loose bundle is always represented at its source in the saved state. An unfinished escort resumes on the far bank. The traveler keeps the dry lamp and can follow the needle back to Penny. After the crossing both travelers start by the exit. After leaving, the resident, beetle and prompts use the wagon yard. The final payment is recorded with the meeting.
* Quest ID 31 consumes bit 0 of `0x40012` only while a lead is copied. Its evidence is independent. Two more quilt squares use `0x50002`. Saltwake's two bits per byte in `0x50001` keep their old limits. In 0.70a, x86_64 sizes are 744 bytes for Save and 10,760 for Game. The worst-case bank is 1,472 bytes with 172 pairs, leaving capacity for 328 more within 4,096.

## Six Feet Trading

* The agreement lives with the traveler. The shared world supplies an immutable table of five lines. Destinations use sign keys and the existing visit facts. The desk, map shortcut and book all call the same tests. Nothing runs per distant wagon. The active wagon and the signposts respond to the same record read by the book.
* Format 29 tag `0x90001` stores the funded level in bits 0–2 and a 23-bit balance. Omit for no agreement. Each coin costs 51,840 units, exactly one dawn-to-dawn interval of normal 60 Hz simulation at one coin a day. Add the current rate on an eligible tick. Remainders survive collection, upgrades and either bank. Capacity at the highest rate is 17 × 8 × 51,840 = 7,050,240. Larger agreements and reserved bits invoke future-data protection. Combinations inconsistent with rescue, visits or limits are invalid.
* Use actual movement in `loop.c` with a ten-second allowance for a pause in travel. The allowance is transient. Reading, talking, fishing, sleep, advancing the clock and a cart's passage cannot create credit. No catch-up loop, host time or subtraction of two day counters. Each new whole coin asks the usual save scheduler to write. A full purse leaves the balance with Iris. The 9,999 coin purse accommodates the 250 total investment and 136 maximum float. Retain the stock limits of 99 for now. Check those assumptions before bulk production.
* Optional `0x90002` holds five pantry and five crew receipts (choose either for a given line), Hobb first or last, stairs or hatch first, and Penny asleep. An empty pair of historical flags is a valid answer for a 0.70a visitor. Never deduce order from a completed crossing. The business cannot predate the homecoming. Keep a sale, receipt, inventory and purse in one snapshot. A failed save retains the changed live profile for retry and the last valid disk generation for recovery.
* Cart rides stage a complete game copy, advance the clock, dismount, enter, resolve residents, check collision and the return sign and validate the candidate save before changing the live game. Clearing the guide path keeps the personal flag. This protects both the time and position on a rejected trip.
* Quest 32 uses the second bit in `0x40012`. The three conversations record the wool story. Questions for Hobb and Iris use `0x10015` and `0x10016`. Preserve the spare older furniture tags. A beetle lantern is earned at the basket, placed through `0x60017`, and available even if the traveler receives a deed later.
* On x86_64 in 0.70, Save is 764 bytes and Game is 10,808. The serialized bound including header and CRC is 1,512 bytes (177 pairs), leaving 323 more complete pairs. Measure the encoded profile separately from the size of a C structure.

## Ivi's Grand Bestiary

The 0.71a register uses permanent plate IDs. IDs 0–7 are the eight original animal kinds. `research` reads existing sketches, bond, encounter, rescue, mail and fishing facts. `leafNumbers` only exposes known pages outside the original group. An index of the previous research levels in Game lets checkpoints and opening the book remember a newly earned entry without scanning all plates each frame. Passive sightings share a normal checkpoint. Completing a sketch still asks for a save.

* Format 29 tags `0xa0001..4` pair 16-bit sighting records in plate order, low half first. Within a half, bits 0–11 name a stable district. The next three flags record night, rain and observed behavior. A legacy sketch may acquire a behavior with district zero. It can never acquire a made-up first sighting. Keep old district assignments in the historical range table even if dens move.
* `0xa0101` has the last updated plate plus one in the low 16 bits. Four sighted patrol species occupy bits 16–19, matching attack warnings in bits 20–23. Defeating one in an earlier version also counts for its page. Unknown districts, page IDs, tag numbers or high bits protect both banks. Known impossible combinations fail validation.
* `0xa0201..3` hold one 16-bit first sighting each for the Orchard fan, Bell darner and Hush moth. Their plates are 24–26. A close look needs 26 ticks. Staying through tick 120 adds the behavior. The local host key, species and watch timer live only in Wildlife. A change of visitor, leaving or moving starts a fresh watch. Wings follow local plant anchors and a shared clock with no actor allocation.
* On this x86_64 build Save is 792 bytes and Game 10,880. The serialized upper bound is 1,576 bytes. That leaves 315 records before the 4,096 byte limit. The 1,064 byte 0.70 journey is preserved without adding any records just for reading.
* The renderer keeps one 248×216 RGB decode buffer and two equally sized GLES2 textures with clamp and linear filtering. Each costs 160,704 bytes before driver padding. Allocate on demand. On a cache miss, write only the slot that was idle on the last draw. Notes, the index and flipping straight back reuse a resident plate. The original 0.71a had one texture. The two sheets cover the 640×480 output with opaque paper so we can leave the world resident and skip all scene geometry. L2 and Tor's window retain the live scene. `plate_ms` includes CPU decode and upload submission time. No driver completion is forced.
* `wild_slots` counts simulation residents and `wild_drawn` counts the eight wild species passing the scene cull. `wild_framed` adds a projection test on their centers in benchmark mode. It does not test depth or count the deer train, farm flocks, pets, dragons, or enemies. `wild_tris` is geometry for those eight species. Compare like camera paths and separate ambient effects from this count.

## The white stag

The second journal word (`0x40012`, bit 2) holds a copied lead for story 33. An independent find goes straight to Stories. The three chart entries and plate 27 derive from evidence. With no ink yet, Legends stays hidden. The last plate pointer never grants evidence.

* Format 29 adds optional `0xa0301`. Bits 0–1 store the length of the correct prefix (0 through 3). Bit 2 records touching either drum, even a wrong note. Bits 3–7 record sketch, band, hollow, word and gift. Bits 8–11 name the last bend reached, 0–14. Higher bits protect newer data. A zero pair, impossible prefix, missing clue, bend beyond the copper stop without reading it, or unsupported reward invalidates that record. There are 62 reachable combinations including absence.
* While the traveler is in Blackroot, the last bend reconstructs one local animal on a 71.28 m trail. Releasing L1, staying near him and resolving the copper stop let him proceed. Return to the last reached bend on load. No skeleton, interpolated foot position, echo timer, camera or input state goes to disk. A watcher does not have to keep the animal loaded.
* The Mosscloak grants quiet movement on foot. Each of the fourteen active wildlife slots can hold four recent steps, drawn within 15 m. Stag marks follow the authored trail. Terrain, the grove seed and existing sites keep their coordinates. On x86_64 the in-memory Save is 796 bytes and Game is 11,440 bytes. The maximum format 29 record now uses 1,584 of 4,096 bytes, leaving 314 complete tag/value pairs.

### Returning to the well

The Night Printer is area 30. It shares the Vault's shell, the four-room cache and transitions. Keep the six contiguous astronomical rooms and their mechanical indexes separate. Area 29 belongs to the Underfair. The new workshop has a surface rise of 1.5 m from z 0 to 4 across a 23 × 27 m floor. The three existing houses have hanging instruments, preserving walking coordinates. The press, ribbon table, drawers and loom have fixtures in the new room only.

Story 34 uses bit 3 of the second lead word (31 bits per word). An optional nonzero format 29 tag `0xb0001` follows the listener. Bits 0–2 remember entry, ribbon and borrowed glass. Bits 3–5 hold the three pictures, bit 6 the model and bits 8–9 the favorite. Signal picture zero comes from the original keeper record. An exposure needs the glass, the rider needs a visit to the loft, the model needs two exposures and a chosen slide needs the appropriate print and a home. ID 20 uses layout tag `0x60019`. Leave `0x60018` reserved. Save no loose eyepiece position or menu preview. The model can be earned before a deed and stored without losing slides. Unset records cost zero, a press with favorite and a placed model uses two eight-byte pairs plus any new journal word.

### Finds left for travelers

A site is an interaction. A permanent find ID is the key to its contents. [salvage.c](../src/game/salvage.c) checks live evidence, matches a site to an explicit ID and moves goods into the normal pack and wallet. The kite strap's single recovered unit is ownership. There is no second flag to reconcile. The low four bits of a recovery byte count goods taken, the high four count coins. A record can contain up to 15 of each. Never change an issued quantity, substitute a new object for it or recycle its ID. Append new records. The bounded six-site lookup runs only for relevant sites. Add an index by site before growing to hundreds of entries.

Format 29 uses tags starting at `0xb0100`. Four IDs occupy one word, least significant byte first. Absent groups mean untouched contents. Unknown nonzero lanes protect the bank as future data. Impossible quantities and missing evidence fail validation. A partial withdrawal and the new counts share a single snapshot, including retries. The first six sites add at most 16 bytes.

The Last Watch and Vault bake masonry, stock, textiles and local light into the existing packed room at first use. Each time a room is drawn, its glints and currently accessible contents use the local actor pass. Keep the updated courses in place of the lower wall surface. Nearly coplanar layers flicker at the opposite end of the Run on a 16-bit depth buffer.

## Bellbough and the return line

Area 31 uses its own collision survey, a bridge with an authored walking height and a local ten-place chart. The two new arch directions connect to the same first-hop table as Bellwater. `Q_KNOCK` is ID 35, bit 4 in the second copied-lead word. First arrival opens the story independently of the board, the stag, the first fire or the Watch. An explicit visit through the quilt can leave a different story tracked.

[The exchange](../src/game/exchange.c) checks connected sockets starting at each source. The third board requires both paths. A hint can guide the cursor toward the authored arrangement without forcing an exact answer. Format 29 omits zero values and adds the following records.

| Key | Stored facts |
|---|---|
| `0xc0001` | Ten place bits for Bellbough. Local visits require entry. |
| `0xc0002` | 17 bits of history. Entry, introductions, activated lines, test receipt, reply, award, local evidence and question choice use bits 0–13. Bits 14–16 keep the signed pattern. Three low knocks equal zero, so only the receipt bit establishes that the trial happened. |
| `0xc0100` to `0xc0102` | Glass, reeds, exchange. Up to twelve cells each use two bits per orientation. Blank positions must stay zero. Straight pipes have two positions. Each live board must still connect. |

The exchange requires both lines for the receipt and a receipt for any bypass work. The coil requires the actual reply and a meeting with Tansy. That same bit completes the journal entry, enables mana recovery and prevents a second XP award. Unsent taps, cursor, repeat playback, the current hint and an unconfirmed question stay in memory. Contacts 23 and 24 and quilt bits 20 and 21 use the existing records. The visual seam grows to two rows of eleven independently of the older patch IDs. [Negative cases and reloads](../tests/knock.c) include a visit before the formal introduction and leaving midway.

## Work slips

[The Work page](../src/game/jobs.c) has five slots, one per kind of job. An untouched slot stores nothing. Its offer is a function of the slot, the sunrise count and the number of jobs already settled there, so reopening the page or reloading never rerolls it. The offer always changes at sunrise and after payment.

Format 29 gains five optional records, `0xd0001` to `0xd0005`, in slot order.

| Bits | Meaning |
|---|---|
| 0–7 | Job ID, 1 to 25. Zero while the slot is open. IDs 16 to 25 belong to the wardens' board. |
| 8–17 | Progress. Stops reached, lane position out of 1,000 or a bit for each wolf. |
| 18 | The compass follows this job. At most one record may set it. |
| 19–26 | Jobs settled in this slot, modulo 240. |

An unknown ID, slot or upper bit protects the bank as newer data. Impossible progress, a job in the wrong slot or two followed jobs fail validation. Gathering stores no progress. It reads the bag.

Accepting, giving back and payment each build a complete copy of the Save before replacing the live one. Goods leave and coins arrive in the same write. A full purse or a missing item changes nothing. Jobs never write XP, quest flags, cleared encounters or journal evidence.

A goose's saved position is its distance along an authored lane, checkpointed on the way. Ten ash wolf encounters follow the permanent ones, two for each hunt. They exist only for the accepted hunt, stay away until the traveler has room, and leave through their own branch in `strike` before any reward code.

## The title page and a slot

[The shelf](../src/game/shelf.c) owns the title page. It reads all three slots without writing, and the traveler on the overlook is a copy. Closing the game from any page of the title never writes a journey.

Erasing renames the two banks from `.save` to `.erased` in [save.c](../src/platform/save.c). The older bank moves first and the newest last, so a loss of power at any point leaves the slot opening at the same moment or empty with both banks set aside. Bringing a traveler back moves the newest bank first. An older erased pair is removed only when another traveler is erased in that slot, when a new journey begins there or when the player asks to forget them. If either bank belongs to a newer version, erase, restore and forget all refuse. [Tests](../tests/shelf.c) fail each of the six file operations alone and as the last before a power cut.

## Names and the ledger

| Key | Stored facts |
|---|---|
| `0xe0001` and `0xe0002` | Twelve letters in base 27, six to a word. A zero digit ends the name. |
| `0xe0101` onward | The [ledger](../src/game/travels.c) in fixed order. First counted day, seconds, metres walked, ridden and flown, foes, coins earned and spent, jumps. |

`keepLedger` compares one tick with the last. Purses are compared as a whole, so a new shop or reward is counted without its own hook. Rests and skipped hours don't add playing time. Fish, days, stories and places are read from existing records and need no new space.

A save from before 0.75 receives one opening guess. Playing time is the lower of two clocks, the days that have passed and the number of times the slot was written. Distance follows from time. Purses, purchases and stilled guardians give the least the other lines can be. The first word records the day counting began and keeps the **~** on the page. The guess lives in memory until the next ordinary save. Defeats are never counted.

## Owlhold

Area 32 is one room with a door on the Bellbough survey. All of its history is [thirteen bits](../src/game/hold.h) in `0xf0001`. An earlier road must be lit before the next. The great lamp needs all three roads and the log. The owl needs the lamp and Brock. The compass, the questions, the lit posts outside and Dumpling's habits all come from these facts. An unknown bit protects the bank.

[A lamp map](../src/game/hold.c) is a small graph. A lamp lights its own post and its neighbors. The solver tries every arrangement and the tests require exactly one answer for each map. Unfinished arrangements stay in memory. Finishing a road is what saves.

[Dumpling](../src/game/wolf.c) isn't in the encounter list. She has no health, attack or saved state. Until the near road is lit she lies beside the path. Afterward she walks to a lit post, sits, and goes home. She stops for people and never pushes them. The knitted owl shortens the distance at which ordinary creatures notice a traveler from dusk to dawn. It doesn't affect guardians.

## The Drowned March

Area 33 is an outdoor landscape behind a door in Owlhold. Record `0x100001` holds [sixteen facts](../src/game/march.h), `0x100002` the seven places on its map and `0x100003` the sunrise when the pups were first seen. Boats, blinks and a walk with Dot stay in memory until they are finished. An unknown bit protects the bank. A fact without the one before it is refused.

The land behind a pair of arches loads as a traveler approaches them. This one has no arches. While a traveler with the knitted owl is inside Owlhold, `warmDoors` in [scenery.c](../src/render/scenery.c) builds whichever neighbor is missing, a slice of at most 128 KiB a frame. Both doors then open on finished country and nothing is uploaded while walking in the March. `tests/graphics.py` checks that on every frame of the route.

[A rope board](../src/game/march.c) has at most five boats at four heights, so every position fits in ten bits and the hint is a breadth-first search over 1,024 states. The three stairs are the only way over three gaps in the quay, and a gap is solid until its stair is set.

[The town](../src/render/drowned.c) is one static mesh of 37,460 triangles. The sea, the boats, the bell and the blue light are drawn live. The sea takes small squares near the camera and wide flat ones beyond. Fog closes in before the edge.

[Dot's round](../src/game/patrol.c) moves the same resident who stands in the hall. She walks four legs, waits for a traveler who falls behind and steps around one who stands in the way. Only finishing is saved. The pups' size comes from the days since `0x100003` and tops out at ten. A traveler who lit the road in 0.75 starts counting on the first visit.

Print plates now sit in a sheet of nine by three.

## The lamp road

[The tracks](../src/game/roadside.c), five animals, two fishing spots and Pollard's pot share one file. Every record is optional and sits after the older ones.

| Tag | Holds |
|---|---|
| `0x110001` | Ten facts about [the prints](TRAVELERS_GUIDE.md#nobody-trod-on-anybody). Each needs the one before it. |
| `0xa0401..5` | One 16-bit first sighting for plates 29–33, laid out like the small wings. Bit 15 is refused. |
| `0x110011`, `0x110012` | Count and best length of hushfins and stair eels. |
| `0x110013` | Fish and soup, carried and stored. |
| `0x6001a` | The otter print, furniture 21. |

Dumpling's page has no record. It is derived from the lamps and the wardens' owl, so a finished 0.76 traveler opens it at once. Unknown bits or tags protect the bank, and an animal nobody could have met yet fails validation.

An animal is a place worked out from the clock and the traveler, never a stored actor. `roadPerch` in the game and the model in [roadlife.c](../src/render/roadlife.c) read the same positions, so what the glass shows is what the book records. Hushfins hide while the bell sounds and cannot be studied until they return.

A print is one list of outlines in [printshape.h](../src/render/printshape.h). The page, the answer cards and the ground all draw from it, so the drawing always matches the track. Questions and hints live in memory. Only a finished page is saved.

[The second board](../src/game/jobs.c) shares the five slots, their records and the needle with the first. Where the traveler stands decides which five are offered. An offer is only made if its road is open, and either board pays. Each stop carries its own area.

## Room for the rest of the road

Before Emberfall we counted every fixed limit against the chapters still to come. Four needed work. The save format, the bank, the renderer and the frame budget did not.

* **Opponents.** `Foes` remembers who one attack has already met, in 64 bits. `foe()` now wraps the encounter number at `FOE_BITS`, so the table can grow. It holds 72. Two opponents in the same room may never share a bit, and `check41` compares every pair.
* **Traits.** `Species.traits` says what a kind of opponent is: `TALL`, `ROOTED`, `LEADER`, `CHARGER`, `RAMMER` or `MASSIVE`. These replace a dozen scattered lists of names in the combat code. A new opponent needs one row in the table.
* **Dangers.** One table in [crypt.c](../src/game/crypt.c) holds each signed area with its gold line and its refuge. The line and the refuge after a fall both read it.
* **Prints.** Story so far has a sheet of eight by five, 1,344 by 960 pixels, and `witnessed()` is 64 bits wide. It held 38 of 40. Since 0.83 the sheet is eight by six, 1,344 by 1,152 pixels, and holds 41 of 48. In 0.84 it holds 44. Since 0.85 the number of rows follows the number of pictures, eight to a row and never past 64. It held 47 in 0.85 and holds 52 in 0.86.

Every command trace that existed in 0.81 was compared on both builds. All but `odyssey`, which gains a chapter, are byte-identical.

Still to come before it is needed: a look at `LOCATIONS`, which was 23 of 32.

## Emberfall

[ember.c](../src/game/ember.c) owns the chapter, the seam and the old workings. [heat.c](../src/game/heat.c) and [carts.c](../src/game/carts.c) are the two boards, each with a solver that also gives the hint. [emberplan.c](../src/game/emberplan.c) holds the walls of all three rooms for walking, guidance, maps and pictures. Areas are 41 to 43, one static room each, loaded on entry.

Tag `0x1b0001` holds twenty-six bits. The low twelve are the story in order, then the sign, the workings, three kinds seen and beaten, two finds, the stone, two readings and today's sky glass. `validEmber` refuses any fact without the one before it. The bridge is part of the record, so a save on the far side of a gap with no bridge is refused too.

The story never reads a bit from the workings. The puzzles, the breath and the half-pulled tooth are transient and start again after a reload. The workings use the shared danger table. The Colossus keeps its two extra clinkers only while it is standing.

Trees within a few meters of the door are removed after planting, as they were for the inn. Every other tree is where it has always been.

## Hushwater

[deep.c](../src/game/deep.c) owns the chapter, the song, Glow in a peaceful room and the unlit rooms. [pans.c](../src/game/pans.c) and [lake.c](../src/game/lake.c) are the two boards, each with a solver that also gives the hint. [deepplan.c](../src/game/deepplan.c) holds the walls and lamps of all three rooms for walking, guidance, maps and pictures. Areas are 44 to 46, one static room each, loaded on entry.

Tag `0x1c0001` holds twenty-six bits. The low twelve are the story and seven doorsteps. Then come the sign, the rooms, three kinds seen and beaten, two chests, the spare light, a scratched wall, a find in the mine and the new gap. `validDeep` refuses any fact without the one before it, and any of them before the splinter is out. The boards, the lake and the song are transient and start again after a reload.

Glow is `Fight.glow`, a count of ticks. It goes where the traveler goes and is never saved. A dimling, a snuffer or the Big Dim takes full harm only inside that light or beside a waking crystal. The two pretend Dims are ordinary encounters that nothing can hit. All of it uses the shared danger table.

`ENCOUNTERS` was 83 here.

## The Glass Coast

[coast.c](../src/game/coast.c) owns the chapter, the tide, the raft, the gull, the blowholes, the mirrors and the looking rooms. [coastplan.c](../src/game/coastplan.c) holds walls, water, blowholes and the path of the beam for walking, guidance, maps and pictures. Areas are 47 to 50. The beach is the first static room under an open sky.

Tag `0x1d0001` holds twenty-eight bits. They are the story, five pieces, the tide, a note on the post, the far city, the raft captain, then the sign, the rooms, three kinds seen and beaten, two chests and the hand mirror. `validCoast` refuses any fact without the one before it. It also refuses a traveler standing in the sea, or in the caves with the tide in. The mirrors, the gull's patience and the turning of the tide are transient.

**The sea.** `seaAt` answers for one tide, and `seaStops` for the saved one. The water front is drawn a little below the sand and slides between its two places for a second after the shell. Walking uses the new place at once. Both shells stand on ground that is dry in either.

**Running foes.** Anything with the `CHARGER` trait needs its area's foes named where `encounters.c` steps a run. The Bottlers were missed at first and froze in mid slide. `check43` now starts a run for every charger in every signed place and requires it to finish.

`ENCOUNTERS` was 90 here.

## King's Rest

[city.c](../src/game/city.c) owns the chapter, the voice, the rings, the raft and the armory. [cityplan.c](../src/game/cityplan.c) holds the walls and the rings for walking, guidance, maps and pictures. Areas are 51 to 54.

Tag `0x1e0001` holds twenty-eight bits. They are thirteen steps of the story, the clock, the letter holes, the far shore, then the sign, the armory, three kinds seen and beaten, two chests, the strap and the cat. `validCity` refuses any fact without the one before it. The rings, the count of standing still and the last weapon used are transient.

**The rings.** `turnRing` moves a ring one eighth and nudges the next one in. A ring is never moved by a smaller one, so working from the outside in always ends.

**The Empty Armor.** `strike` records what it was last hit with, and `emptyMood` answers with the same. `cityTick` counts `STAND_TICKS` of stillness within nine meters and in plain sight, three times over, and then it sits down. Winning that way and winning with a weapon end in the same function and pay the same.

**Pay.** The honeycomb job first paid more than two honeycombs cost at the market. The jobs check found it.

`ENCOUNTERS` was 98 here.

## The last meeting

[table.c](../src/game/table.c) owns the chapter, the seats, the choice, the ending and the bad winter. [tableplan.c](../src/game/tableplan.c) holds the walls and the seating. Areas are 55 to 57.

Tag `0x1f0001` holds thirty-one bits. They are the invitation, the round room, five guests, the table, the small chair, three answers, the two ideas, one of the two endings, the bell, then the red sign, three kinds seen and beaten, the sledge and the icicle. `validTable` refuses any fact without the one before it, and refuses both endings together. Bit 31 is reserved. The order of the chairs, the stoves and the half-made choice are transient.

**The seats.** `swapChair` puts the chair that belongs at a place into it. All 120 arrangements end.

**The lid.** It used to be baked into the city mesh. Since 0.86 `roundLid` draws it live, so it can slide off and stay off.

**People who travel.** `visitor` draws a resident with their own model away from home, with no occupation. `companyAt` makes guests, Rime and the table on the green solid only while they are there. It is asked through `occupied`, so guidance and movement agree.

**Morning.** The first dawn moves the clock forward to eight o'clock through `passTime`, so crops, the inn and the board see an ordinary night.

`ENCOUNTERS` is 106.

## Another dawn

[again.c](../src/game/again.c) decides what a second journey keeps. [shelf.c](../src/game/shelf.c) asks the questions on the title page.

`dawnAgain` takes a finished traveler and returns a new one. It starts from an empty `Save` and copies in only what is meant to come, so a field nobody thought about starts again. The first slot is read and never written. The new traveler goes to the ordinary creation page, and the ordinary first save puts them on the card. Before that, nothing has changed.

| Key | Stored facts |
|---|---|
| `0x200001` | Seventeen bits. A second journey, which ending came last time, one of four keepsakes, how many journeys came before (up to 7), eight lights, the hill. |
| `0x200002` | The trunk. Bits 1 to 15 are coats and 27 to 29 are cloak signs. Only allowed beside `0x200001`. |

Any other bit protects the bank. Tags from `0x200003` belong to [pretty things and the world map](#pretty-things-and-the-world-map).

**Which slot.** `emptySlot` prefers one with no erased traveler still waiting to come back, then the lowest number. With nowhere to go the page says so. The card is read again at the end of the hold, in case it changed.

**Coats.** `canWear` accepts a coat from the trunk or from a finished quest. A quest still has to be done again for its story, but the coat is already there. `STORY_COAT` has no quest and comes from the hill.

**The lights.** `againOpen` hides the nine sites from everybody on a first journey, so nothing can be targeted. `nearest`, the map and the drawing all ask it. The lantern stays while its words are on screen.

**Drawing.** `drawModel` and `modelVertices` write vertices straight into the batch. The pictures are byte-identical and the desktop draw step fell from 0.344 to 0.311 ms. On the handheld it made no difference that could be measured.

The 0.87 x86_64 build uses 1,140 bytes for a Save and 30,304 for a Game. A traveler on their first morning again takes 136 bytes on the card.

## The inn

[lodge.c](../src/game/lodge.c) owns every rule about the inn. [cellarplan.c](../src/game/cellarplan.c) is the floor plan of the cellar, read by walking, enemy guidance, the map and the picture. [lodge.c in the renderer](../src/render/lodge.c) draws the house, the yard, both rooms, the pots and the ledger. Areas 39 and 40 load one static room each, on entry.

| Tag | Holds |
|---|---|
| `0x180001` | Thirty-one bits. The sale, the key, five repairs, two people, today's gifts, the cellar, the name, the paint and the thing over the fireplace. |
| `0x190001` | The till, in coins times ticks of a day. |
| `0x1a0001` | The larder, in ticks. |

All three are absent until earned. `validInn` refuses a mended inn nobody owns, a cook without a kitchen, guests before three repairs or a shelf item that hasn't been found. No story reads any of them.

**Coins and property move together.** `agree` makes the change on a copy of the save, checks it and only then hands it over. A refused write leaves both as they were.

**The sum can't go below nothing.** Income is guests times one, or times two with supper, less wages, and never less than zero. The till holds eight of the best possible days and then stops. It moves only while somebody is playing, on the same clock as [Six Feet Trading](#six-feet-trading), so sleeping doesn't fill it and staying away doesn't cost anything.

**No shop hiding in the gifts.** Tea is given only to a traveler with none, and the garden keeps its bloom from anyone carrying three. Sleeping over and over can't be turned into coins.

**A house on old ground.** The walls stand where there used to be grass. A traveler who saved there is moved to the nearest clear spot by the ordinary recovery and told so. Every old standing place on the plot is tested.

Guests are drawn from the people a traveler has met. `innVisitor` works out who is in from the sunrise count, so nothing about them is saved.

`ENCOUNTERS` was 64 of 64 here. [Since 0.82](#room-for-the-rest-of-the-road) it can grow. Speakers were 33. Print plates sat in a sheet of seven by five, 1,176 by 960 pixels.

## Hunts and the Thorn Court

[thornwild.c](../src/game/thornwild.c) owns the wood, the hunt book, the ranks and the keepsakes. [thorncourt.c](../src/game/thorncourt.c) owns the king. Both floor plans live in [wildplan.c](../src/game/wildplan.c), read by walking, enemy guidance, the map and the picture. Areas 37 and 38 load one static room each, on entry.

| Tag | Holds |
|---|---|
| `0x160001` | Twenty-two facts about [the Thornwild](TRAVELERS_GUIDE.md#the-thornwild). None but the hunt book may exist before Old Hedge has sat down. |
| `0x170001` | Six facts about the court. None may exist before all three hunts are written up. |

No story reads either record. Both are absent until earned, so an older save opens unchanged and stays the same size.

**Signs come first.** Each quarry has three signs that can only be read in order. It isn't in the wood until the third. A sign can't be read while a foe is within nine meters, so A never opens a page in the middle of a fight.

**Ranks are worked out, never stored.** `wardenRank` counts the owl, the hunts written up and the king. `keepsake` reads the same bits, and motion and combat ask it.

**Three cords.** The king can be hurt while a cord stands but not beaten. Cutting one staggers him for 132 ticks. `BEAT_KING` ends the fight and `SENT_WORD` ends the errand, so a save between them opens beside a king who is listening.

**Thistle** is drawn by `traveler` from a private copy of the game that nobody plays. The figure has its own hair, coat and face and shares every joint and animation with the player.

`ENCOUNTERS` is 59 of 64. The next crowd needs a wider `Foes` or a second table. Speakers are 30. Print plates sit in a sheet of eleven by three, 1,848 by 576 pixels.

## Frost, Briar Edge and fair turns

[frostwork.c](../src/game/frostwork.c) owns the lesson, the spell, the ice crossings and the crack. [briar.c](../src/game/briar.c) owns the wood, its four kinds of enemy and its rewards. Area 36 is one static room loaded on entry.

| Tag | Holds |
|---|---|
| `0x140001` | Facts about [Frost](TRAVELERS_GUIDE.md#say-please-to-the-water). The lesson, two frozen crossings, two finds and the first crack. |
| `0x150001` | Fourteen facts about [Briar Edge](TRAVELERS_GUIDE.md#briar-edge). None may exist before the red sign has been read. |

No story reads either record. An unlearned Frost and an unread sign are absent, so an older save opens unchanged and stays the same size.

**Turns.** `waitsTurn` lets one blade and one shot wind up at a time, never starting within 16 ticks of each other. Whoever has had fewer goes steps in first. Story difficulty shows a single warning. A captain waits for nobody. A sentinel holds still behind its shield while the rest step back and circle.

**The chosen foe.** `fight.chosen` holds a foe picked with A until it is beaten, hidden or 15 meters away. It is never saved. With nobody chosen, aim follows the nearest foe as before.

**Guards.** `fight.broken` counts the ticks until a shield arm recovers, 42 or half that in Story difficulty. The camera takes in up to 1.1 meters more when several foes are close, unless Steady camera is on.

**Presses.** A dodge pressed during a cut of 30 ticks or less waits for the cut to finish. Longer techniques remember a late press for ten ticks.

**Frost.** `chill` slows an enemy's movement and wind up. `shatter` ends it with a stun when a heavy hit lands. Neither affects the training captain, Vesper or the parade.

**The gold line.** `BRIAR_LINE` works both ways. Nothing hostile sees or steps past it. `behindLine` stops damage, chill and cracks from the safe side, so there is no sniping.

**Straw.** `strawFriends` counts awake neighbors within ten meters. One alone walks slowly straight ahead. Two or more spread around the traveler. A hedgeback runs in the line it chose, and a wall or a stone stops it for 110 ticks.

## The drowned choir and the low crypt

[choir.c](../src/game/choir.c) owns the hall, its three panels, the practice bout and the choice. [crypt.c](../src/game/crypt.c) owns the optional rooms below. Areas 34 and 35 load one static room each, on entry.

| Tag | Holds |
|---|---|
| `0x120001` | Sixteen facts about [the choir](TRAVELERS_GUIDE.md#the-keeper-under-the-water). Exactly one of the two endings can be set. |
| `0x130001` | Fourteen facts about [the crypt](TRAVELERS_GUIDE.md#the-low-crypt). None may exist before the traveler has met the Warden. |
| `0xa0406`, `0xa0407` | First sightings of the wick snail and the pane fish. |
| `0x6001b` | A pane of choir glass for the cottage, furniture 22. |

The story never reads `0x130001`. A test compares every valid crypt history with none and requires the same next step and the same finished stories.

**One floor plan.** Walls, columns and lamps for the crypt live in [cryptplan.c](../src/game/cryptplan.c). Walking, enemy guidance, the map page and the picture all read that table. It is a separate file because the map tools link the world without the fights.

**The safe line.** Nothing hostile sees, shoots or steps past `CRYPT_LINE`. Defeat puts the traveler back at the lamp with every coin and item. `wakeCrypt` stands the suits up on entry, on a restart and after a defeat. Undertow stays down once `BEAT_UNDERTOW` is saved.

**Shields.** `shieldUp` is worked out from the current state of the sentinel, never stored. It covers the front while the suit is on guard and falls for the swing and the rest after it. A blocked hit does a sixth of its damage. A perfect guard or the maul stuns the suit, which also drops the shield.

`ENCOUNTERS` was 31 here. Since 0.79 it is 43 and `Foes` holds 64 bits.

Board jobs follow the traveler into areas 34 and 35. `goal` asks `workTask` there just as it does outdoors.

Print plates sat in a sheet of six by five. Since 0.79 it is eight by four, 1,344 by 768 pixels.

## Eight more rooms

[parlor.c](../src/game/parlor.c) holds areas 92 to 99 and [render/parlor.c](../src/render/parlor.c) draws them. They're calls 16 to 23, in the same row as the sixteen in `callers.c` and `visits.c`, so going in, coming out, the marks on the map and the way home are all shared. `callArea` turns a call into an area and `callOf` turns it back. Don't add to `NET_LOFT` by hand: the rooms aren't all next to each other any more.

Most of these doors existed already and said something. `g->knocked` remembers that you've heard it, so the second press goes in. What a room is up to lives in `g->call` and is forgotten when you leave. Only what you've finished is saved, in `p->parlors`, with your book in five bits at the top.

## Walking with somebody

[together.c](../src/game/together.c) has the walks, the tricks and the circus, and [render/together.c](../src/render/together.c) draws them. Whoever's with you is `WALK_MATE`, a site that moves: `liveSite` puts it wherever `g->together` says they are, and `nearest` only picks it when you're facing them and there's nothing else to press.

They follow the footprints you leave, so they never have to find a way round anything. If you stop, they stop, even if you turn round. If you're suddenly somewhere else, so are they. `goodForTwo` says which places they'll come to: anywhere outdoors that isn't in the sky. Riding hides them, and they're there when you get down.

A trick is three presses in `petTricks`, with the line for nearly and the line for done. What's saved is in `p->together`: out walking, six places, nine tricks and the circus.

## Osier and the rowing boat

[lakeplan.c](../src/game/lakeplan.c) knows what's dry and what isn't. `decks` is every board you can stand on, `osierSolid` keeps people on them, and `boatClear` keeps the boat off them. [homecoming.c](../src/game/homecoming.c) has the wishes, the houses and the boat's movement, and [render/homecoming.c](../src/render/homecoming.c) draws all of it. The land is drawn once and kept. The lake, the boats and the people are drawn each time.

While you're `rowing`, `rowStep` takes the place of `travel` and `osierCamera` takes the place of the usual one. The boat's position isn't saved. `safeProfile` puts you on the jetty, so a console that's switched off in the middle of the lake opens on dry boards. `tieUp` finds the nearest dry place to step out.

The three houses are visiting rooms like the ones in More Open Doors, from `FIRST_LAKE` on. What's saved is in `p->lake`: seven wishes, three houses and their roofs, the boat's color and name, the basket, and whether everybody's home.

## The fair and the bench

[fairplan.c](../src/game/fairplan.c) knows where the pegs and the tin snowmen are, and which lanterns are up. [snowfair.c](../src/game/snowfair.c) has the three games, the bench and the supper, and [render/snowfair.c](../src/render/snowfair.c) draws them. Every game asks `fairplan.c` where things are, and so does the picture, so what you aim at is what you hit.

What's saved is in `p->made`: twelve things made, six lanterns won and hung, five dishes, the grips you've got on, and whether there's been a supper. `p->fairBest` has the best score at each game. A lantern from a game is only allowed with a score that wins it.

Handmade hats and coats aren't bought, so `ownsFinery` and `canWear` ask `handMade` about them. `BY_HAND` marks the three coats, and a price of nothing marks the hats. Asking about one you haven't got calls `wayToTheFair`.

## The teapot

[teaplan.c](../src/game/teaplan.c) has the rock, the rings and where the sheep stand. [teapot.c](../src/game/teapot.c) has the chapter, the flight and the herding, and [render/teapot.c](../src/render/teapot.c) draws all of it.

**A flight has already landed.** Taking the spoon moves the traveler to the other end first, and the flight is a page on top of that. Whatever happens to the power on the way across, the save is standing somewhere sensible.

The sheep aren't saved, only whether they're in. `sheepAim` tells a sheep which way the gap is, round the fence if it has to be, and a sheep that's been walked into a corner nips back past you. Everything else they do is walking away from you.

`p->teapot` has thirteen steps and the best flight. Two things grew to make room for the islands: `p->moreBells` carries on from `p->bells`, and `p->heardTunes` has a third word. `bellRung` is the only way to ask about a bell.

## The sea

[seaplan.c](../src/game/seaplan.c) has both places and what's solid in them. [sea.c](../src/game/sea.c) has the chapter, the gutters, the bouncing and the Plug, and [render/sea.c](../src/render/sea.c) draws all of it.

**A spoon can go to more than one place,** so `wayTo` isn't enough to say where it leads. `potToward(site, goal)` says which stop gets you closer. Anything that follows a route in its head has to ask it, and `stepsAgree` in [discover.c](../tests/discover.c) checks that every step of this chapter ends up where it should.

`p->wave` has thirteen steps. Which way the gutters have been left isn't saved, only that they've been right.

**Maps of rooms shrink to fit** in `underMap`, whatever scale somebody picked or forgot to pick.

## The playground

[dawdleplan.c](../src/game/dawdleplan.c) has both places and what's solid in them. [dawdle.c](../src/game/dawdle.c) has the chapter, the line, the seesaw and the Headwind, and [render/dawdle.c](../src/render/dawdle.c) draws all of it.

**Small clouds move.** `smallCloudAt` says where one is standing now, and `siteNow` asks it, so talking, the compass and the map all agree. A half-finished line isn't saved.

**The Headwind keeps its own time.** Every five and a half seconds or so it takes a breath and shouts, whether it can see you or not. `behindDesk` is the only thing that decides whether you're sheltered, and the green patches on the floor come from the same desks.

`p->playtime` has eleven steps.

**`throwsBlots` in [encounters.c](../src/game/encounters.c)** lists everybody who throws three things at once. The lines on the floor and the words on the screen read the same list, so they can't disagree.

## Upside down

[topsyplan.c](../src/game/topsyplan.c) has both places and what's solid in them. [topsy.c](../src/game/topsy.c) has the chapter, supper, the lanterns and the Chandelier, and [render/topsy.c](../src/render/topsy.c) draws all of it.

**Everything is built the ordinary way up, then turned over.** `turnOver` gives the whole town half a turn, so one list of houses does for both places. `byTheKnees` flips one person where they're hanging, and puts every triangle's corners back in the right order.

**The needle knows more than the save does.** Which course you're on and which lanterns you've looked at aren't saved. `topsyNow` works out the next one, and `questStep` asks it.

**The candles come back.** `candlelight` lights them again when the dark runs out. Putting one out is worth something once a visit.

`p->topsy` has twelve steps.

## Taking the color out

[umplan.c](../src/game/umplan.c) has both places, what's solid in them and what's on each card. [um.c](../src/game/um.c) has the chapter, the cards, the boxes and the Dust Bunny, and [render/um.c](../src/render/um.c) draws all of it.

**Um is built in color, and then washed.** `wash` turns whatever's just been drawn into pencil. Each quarter is drawn once and kept in graphics memory, gray or colored. For a second and a half after you find a pair, `ripple` draws it again every frame, with the color spreading out from the middle. Faces are printed separately, so they're washed separately.

**The needle remembers cards you've seen, and only those.** `nextCard` sends you to a match if you've already looked at it, and to a new card if you haven't. From any two cards, following it finds all four pairs in 13 more or fewer.

**Under the rug.** `underTheRug` moves the Dust Bunny from rug to rug. The other two lumps are only drawn.

`p->um` has fifteen steps.

## Hiding, and nine stars

[skyplan.c](../src/game/skyplan.c) has the Dark Bit and who can see what. [skyful.c](../src/game/skyful.c) has the chapter, the counting, the page with the stars on and the Shush. [render/skyful.c](../src/render/skyful.c) draws them.

**Where the seekers are depends only on the time left.** `seekerAt` works it out from `hiding`, so there's nothing to save and nothing to drift. `seekerSees` needs three things: close enough, looking your way, and no rock on the line between you. The test hides by looking a few seconds ahead, and it's never found.

**Your constellation is two words.** Nine places on a ten by six grid, six bits each, and four bits for the name. `validSkyful` wants nine different places. The order matters, because that's how they're joined.

**The sky** is drawn with rectangles, as it always was. Once everybody's out there are 2,600 of them round the isles and 1,100 at home, and only the ones in view are sent.

`p->skyful` has fifteen steps, and `p->us` has the stars.

## Everybody's opinion

[heard.c](../src/game/heard.c) has a line for each of the people in [news.c](../src/game/news.c), in the same order. `tellNews` tells the first lot first. A `%s` in a line is whatever you called your stars.

The nine visitors are places of their own from `DAY_OUT` on. They're only solid while they're there, so they're not in the lists in world.c. [render/heard.c](../src/render/heard.c) draws them, their suitcases and the paper stars.

`p->heard` is three words: 75 opinions, nine visitors, and Nought.

**Scenery that stands still** is put away in graphics memory the first time it's seen. No more than 240 KB of it goes in one frame now, and the rest waits for the next. See [stills.c](../src/render/stills.c).

## Hop Hill

[hophill.c](../src/game/hophill.c) has the three lessons, [hillplan.c](../src/game/hillplan.c) says where things are, and [render/hophill.c](../src/render/hophill.c) draws them. It's a side notice, like the Midwinter Fair, and not part of the campaign.

`p->hop` is 22 bits: been there, met her, five clocks, five finds, seven lamps, measured, grown, and today's present. `validHop` won't have a later lesson without the earlier ones.

`cinderSize` is the only place that says how big she is. `bellwingGrown` in [beasts.c](../src/render/beasts.c) gives her the longer neck, crest and horns.

## The Old Post Roads

[postroads.c](../src/game/postroads.c) has the story, the sorting and the lamps. [postplan.c](../src/game/postplan.c) says where things are, and [render/postroads.c](../src/render/postroads.c) draws them.

`p->post` is 22 bits: asked, been in, met Express, sorted, been on the road, nine lamps, six letters, the map and the answer. `validPost` won't have a later step without the earlier ones, or a gap in the lamps.

`postFirst` says which story has to come before this one, so that the needle always has somewhere to go. `roadBlocks` stops you where the light does.

`witnessed()` holds 128 story cards now, and the bestiary has room for 256 people. Tags `0x200049` to `0x200050` are only written when they're needed, so an older save looks the same as it did.

## Warm Rock

[warmrock.c](../src/game/warmrock.c) has the story, the taps, the eggs and the lessons. [warmplan.c](../src/game/warmplan.c) says where things are, and [render/warmrock.c](../src/render/warmrock.c) draws them.

`p->warm` is 15 bits, under save tag `0x200052`. The taps and lessons aren't saved until they're finished.

The dragons are Cinder's model in other colors. `drakeCoat` lends one drawing six colors, and `NULL` gives Cinder hers back. `warmBlocks` only puts a dragon in your way while it's at home.

`ownMap` in [country.h](../src/game/country.h) decides whether a place opens its own map. Everywhere does, except for open country, the cottage and the inn, so a new place can't be forgotten.

## Talking, notices and starting up

* **Whoever's talking has the whole view.** `figure()` and a few animals call `noteFace` each time they're drawn. `faceToFace` in [staging.c](../src/render/staging.c) stands the camera beside you, looking at that face, and tries other angles if something's in the way. A person with a view of their own keeps it.
* **A notice waits its turn.** `note()` never writes over a line that somebody's saying. It keeps the notice in `later`, and `waitItsTurn` in [loop.c](../src/game/loop.c) puts it up once you're walking about again.
* **Far fields are simpler.** From 150 m, a square of ground folds in two if that's out by less than a pixel. Two pages only simplify the edge between them if they're both past 250 m, so there's never a gap. See [horizon.c](../src/render/horizon.c).
* **The sound opens to one side.** On a Tekko it can take a second and a half to wake up. The rest of the game doesn't wait for it, and the music starts when it's ready.
* **`Start-up:` in the log** says how long each part of starting took.
* **How a blade is carried** is `carriedBlade` in [fencing.c](../src/render/fencing.c). `gait.trail` goes from 0, at your side, to 1, streaming out behind, and `trailBlade` in [motion.c](../src/game/motion.c) eases it.
* **There's room to grow.** Tunes have eight words in the save, so 256 of them, under tags `0x200053` to `0x200057`. The board can hold any number of stories and 128 side notices.

## Six kinds of dragon

[kinds.c](../src/game/kinds.c) has the story and the sitting still. [kindplan.c](../src/game/kindplan.c) says who's where and what's written about them, and [render/kinds.c](../src/render/kinds.c) draws what they do.

`p->kinds` is 20 bits, under save tag `0x200058`: asked, eighteen notes, and the picture.

`kindAct` says what a dragon is doing from the clock alone. The drawing, the card and the tests all ask it, so what you see is always what gets written down. `kindPlace` says where each dragon is today, and nothing else decides that.

**Words in a save go in the order of their numbers.** The reader stops at one that's out of order, so a new one goes where its number says and not beside whatever it's like.

## Wings and Weather

[winds.c](../src/game/winds.c) has the story, the board and the cupboard. [weatherround.c](../src/game/weatherround.c) is the flying. [windplan.c](../src/game/windplan.c) says where everything is up there and how each dragon flies, and [render/winds.c](../src/render/winds.c) draws it.

`p->winds` is 18 bits, under save tag `0x200059`: asked, four labels, whether you beat the geese, four hooks, the first drawer, finished, today's weather (three bits, gone at sunrise) and who you flew with last (three bits).

**The Weather Round is a page and not a place.** You're still on Hop Hill as far as a save is concerned, so there's no such thing as being saved in midair.

**The clouds are put away.** The sea and the eleven heaps are drawn once and kept on the graphics chip, and only drawn again when the light has changed by a tenth. `sunlit` gives them their colors, so they never go the color of a rock.

`goalSpot` is what the arrow points at, what the D-pad flies you to, and what the tests aim for.

**Nothing here needs drawing twice to be seen from both sides.** The graphics chip never hides the back of anything. Two sheets in one place can flicker.

## The Grumbling Peak

[peak.c](../src/game/peak.c) has the story, the squalls, Dudgeon, the lightning and the counting, and [render/peak.c](../src/render/peak.c) draws them. It's the same flying as [Wings and Weather](#wings-and-weather), with `winds.peak.here` set.

`p->peak` is 15 bits, under save tag `0x20005a`: asked, five stopped, five stopped by holding steady, been there, Dudgeon stopped, stopped by counting, and told Marn. How many paws are left isn't saved.

**There's no health up there.** `pips` is how much more your dragon can take. It never touches `p->hp`.

**Difficulty** changes how many breaths it takes, how fast the hail flies, how long the air glows before lightning (`boltWarns`), how hard the wind shoves, and whether there's a second ring. The tests fly all seven dragons through it at all three.

**You can't shelter and fight.** `riled` runs for ten seconds after a breath, and nothing lets you ride it out until then.

**Nothing flashes.** The storm lights up over 50 ticks or more, and fades just as slowly. A bolt's a thin line that fades, and the sky never jumps.

**A cloud lights up for every beat,** so you can play it with the sound off.

`peakWall` is how wide the rock is at any height, with the storm on top until it's gone. You slide round it.
