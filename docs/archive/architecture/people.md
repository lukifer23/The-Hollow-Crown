[Current page](../../ARCHITECTURE.md) · [Contents](README.md) · [Previous](fights.md) · [Next](country.md)

> Historical record through 1.33. Consult the [current guidance](../../ARCHITECTURE.md) before acting on it.

<!-- retained text begins -->
## People at work

Each of the 22 residents has a facing, a head angle, a proximity flag and a short greeting timer. The simulation moves these toward the traveler or a work position. The enter and leave distances differ so that a small step back won't trigger a second greeting. These values reset on arrival in a region and never go into saves. Talla, Len, Fen, Pip, Eda, Jory, Bess, Kit, Tansy and Joss follow time-stamped paths built by [the itinerary compiler](../../CONTENT.md#brindlewick-itineraries). `liveSite` supplies the same current location to physics, targeting, interaction, guidance, the portrait camera and scene. Landmark discoveries stay with physical places. Character pins take precedence over a nearby item until the player talks to that person. Visits stay attached to a site ID through the paired outdoor arches, the Counting House stairs and the ferries. A visit clears after the greeting, so the choice of resident suppresses a new quest suggestion during that greeting. Tracking a quest explicitly clears the pin. A house or person can be found even if Veil's row has just appeared. The map converts between site IDs and visible rows at the boundary.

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

Version 16 adds quest 14. Tag 225 is the three-bit flower mask. Tag 226 originally recorded the last ink, zero until Fox received a drawing. See [format 26](navigation.md#fox-and-format-26) for the split. A profile cannot have ink without all petals or petals without the second fire. The reply is an ordinary conversation and a change of ink grants no more XP. Earlier profiles with Wick's reward can glide immediately.

<!-- retained text ends -->

[Current page](../../ARCHITECTURE.md) · [Contents](README.md) · [Previous](fights.md) · [Next](country.md)
