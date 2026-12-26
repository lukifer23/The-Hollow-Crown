[Current page](../../ARCHITECTURE.md) · [Contents](README.md) · [Previous](engine.md) · [Next](people.md)

> Historical record through 1.33. Consult the [current guidance](../../ARCHITECTURE.md) before acting on it.

<!-- retained text begins -->
## Dressing and locomotion

Creator, wardrobe and loom use a shared portrait stage with a painted backdrop. Each face has separate eyes and mouth patches on a 512-square sheet with variants for blinking, speaking and expression. Close characters blend the face into the surrounding head by tinting it to the same skin tone. Hair, collars, boots and accessories are jointed meshes. Hands and feet use a two-link solve. The gait cycle advances by distance moved after collision. Foot targets follow the surface during stance. Turning, braking, takeoff and landing affect the upper body separately. The simulation buffers an early jump press for six ticks.

Traveler appearance has two pages backed by one row map for both drawing and input. The cottage only exposes hair and clothing. The outfit row cycles through earned designs. The fit affects cloth and shoulder volume after the hand targets and weapon transform are resolved. The shoulder, elbow and wrist stay on the same reach solution for all three builds. `safeProfile` restores the previous outfit, body and threads before serializing a preview. Cancel uses the same snapshot. The recessed wardrobe keeps the old wall and floor clearance. A line of sight to the mirror can win over the adjacent pantry.

`actorHeight` sets stride length for residents as well as render scale. Use measured distance along the walk, retain the resident's identity on a break and leave the job prop at work. Keep the wrists opposite the advancing legs while the pelvis shifts onto the planted foot. Len carries a fitted willow crook. The two hand targets on the maul still come from its handle. The eight-by-eight portrait sheet holds separate lids and iris shapes at the old texture size.

## Old roads

Each original inter-region gate is a pair of sites with an inward normal at each end. When the world is built, a breadth-first search from each landscape records the first hop for each reachable destination. The journal, gate collisions and travel use this table. A crossing places the traveler four metres inside the destination, facing inland. The LANDSCAPES list in country.h connects stable location IDs to compact survey slots, baked ground tiles and independent journal discovery masks. tests/reach.c checks paired arches, mounted arrival clearance and routing between every pair.

The approach uses the same gate list. Within 24 metres of an unprepared destination the renderer reserves an inactive buffer. On the eastward approach from Blackroot it also waits until the traveler is within 20 m of the arch along the X axis. A visitor picking Fox's last petal can turn back without displacing Bellwater. Once the texture is ready, the renderer generates at most six of the 129 geometry sections per presentation. The 64 scenery cells, landmarks and 64 ground cells have stable offsets. Uploads use GLES2 BufferSubData, at most 128 KiB per ordinary frame into one of two 3.5 MiB buffers. CPU staging holds one worst-case section plus one burst. Walking away pauses the one incomplete job. A different request may discard that job. The last used remote buffer is preserved on the way back to town. The renderer adopts only complete buffers. Collision, quest routing and travel use the permanent surveys regardless of readiness. Cold Continue and very short approaches can finish synchronously. This path is separate from the continuous valley's near cells.

The CSV records gate_pieces, gate_pending (includes an outstanding upload), gate_cancel and gate_fallback. Only a synchronous catch-up increments the last one. map_built is a finished buffer, map_hit a change to an already prepared landscape, map_evicted a displaced full buffer. Geometry KiB counts reserved space, including the two inactive slots. Each remote buffer owns a 512-square RGB565 texture with mipmaps. The 1024-square village texture and both remote chains total 4,095 KiB as recorded in `terrain_tex_kib`. Allocating all six chains would take 6,143 KiB. Driver storage may differ. The warmup pass draws from both remote slots. The continuous FIELD sheets have a separate paint budget.

[The arch loader](../../../src/render/scenery.c) writes complete rows into an inactive texture before uploading its matching geometry. One ordinary frame can submit up to 128 KiB of paint or vertices. A matching paint can be reused. An interrupted replacement invalidates the partial texture until all levels finish. The [continuous landscape](../../../src/render/stream.c) uses the same row writer with its own 64 KiB limit. A cold Continue may catch up synchronously. See the [two physical journeys](../validation/14-071.md#physical-073) for measured uploads and gate behavior.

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

<!-- retained text ends -->

[Current page](../../ARCHITECTURE.md) · [Contents](README.md) · [Previous](engine.md) · [Next](people.md)
