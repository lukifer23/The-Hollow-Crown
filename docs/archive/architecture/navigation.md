[Current page](../../ARCHITECTURE.md) · [Contents](README.md) · [Previous](country.md) · [Next](passes.md)

> Historical record through 1.33. Consult the [current guidance](../../ARCHITECTURE.md) before acting on it.

<!-- retained text begins -->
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

<!-- retained text ends -->

[Current page](../../ARCHITECTURE.md) · [Contents](README.md) · [Previous](country.md) · [Next](passes.md)
