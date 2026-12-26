[Current page](../../ARCHITECTURE.md) · [Contents](README.md) · [Previous](navigation.md) · [Next](signs.md)

> Historical record through 1.33. Consult the [current guidance](../../ARCHITECTURE.md) before acting on it.

<!-- retained text begins -->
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

[Recap](../../../src/game/recap.c) projects the current save into an ordered set of witnessed subjects. Reading costs no save writes. The first page always exists. Each visible plate must lead to an available story ID. A page can change subjects between a personal errand and a regional investigation as the player finds new evidence. The question can reflect another subject, but only if its triggering fact exists. The current task comes from the same function that drives the journal, including guidance out of interiors.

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

The [regional search](country.md#walking-directions) now finds the fork and both shoulders of the windlass cliff from collision. Beyond 64 turns, merge nearby bends only with extra clearance on the real triangles. The planner still retains at most 128 turns and never needs a search grid proportional to the world. Changing the survey also requires rechecking unsigned masks, upper bounds, cold starts on isolated banks and all-pairs guidance.

Format 29 domain three entry 1 (`0x30001`) stores nine observations, starting with ID 30. Also write a zero mask for a traveler beyond the former boundary with no notes. This is a critical location marker. Readers through 0.55 then protect the bank without trying to move the traveler back to town. Reject a missing marker at a new position and a redundant empty marker in the old country. Visiting another area without making a discovery needs no new record.

<!-- retained text ends -->

[Current page](../../ARCHITECTURE.md) · [Contents](README.md) · [Previous](navigation.md) · [Next](signs.md)
