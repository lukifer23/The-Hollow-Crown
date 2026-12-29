# The three hands

[Code map](../ARCHITECTURE.md) · [How to play](../guide/millrace.md) · [Progression](progression.md) · [Costs and ownership](../roadmap/equipment.md)

## A second use for the Bell

[Watchfire](../../src/game/keepsakes.c) supplies four earned identities. Reuse the saved rescue, lower bout, Bell and frame facts. Build both sides of each note on demand. Y changes the page in hand. Opening a story leaves the saved track and map pin alone. The same awards still work while on display.

[carryLight](../../src/game/deep.c) runs on a paid Glow only. Require the Bell and a position inside the dangerous part of the Unlit Rooms. From 2.1 through 12 paces, pick the best camera dot of at least 0.91 among clear dormant crystals. A line stops just short of the solid base. Ignore a charging or resting crystal. The ordinary contact and bow routes still work without a Bell. [Rendering](../../src/render/deep.c) reads the same signed timer as damage. Let the ring shrink and the light dim without blinking the whole pool off. [Contact, cost and cover tests](../../tests/deep.c) · [Held and moving views](../gallery/note.md)

## Knowing, doing and keeping

[Joss](../../src/game/frostwork.c) teaches Frost at the existing tub. [Tuck](../../src/game/deep.c) teaches Glow. Use the existing flags even on a traveler who learned years ago. The notice needs access to Osier and Glow. [Cress](../../src/game/nursery.c) opens three independent practical lessons. Growing starts at her bed. Keep the original ice crossings, oddities, enemies, teachers and controls available before a visit.

| Owner | State and lifetime |
|---|---|
| [Save.school](../../src/game/profile.h) | One optional 27-bit value under 0x200083, after the XP surplus and before the two clocks in [format 29](../../src/platform/save.c). Absent means no nursery visit. Never emit a zero extension. Keep the neighboring unknown-field probes. |
| [validSchool](../../src/game/nursery.c) | Require an Osier visit for the nursery, Cress before lessons, a lesson before its alternate style, all three before the first catch and a prefix of catches before the willow. The shell mask can only identify open catches. A change of style keeps the lesson. |
| [Casts](../../src/game/millrace.h) | Working counters and positions on Game. The guard and Firefly recovery clocks follow the player through a door. A load starts with no cast in progress. No actor, timer, prop or puzzle cursor supplies durable progress. |
| [Millrace](../../src/game/millrace.c) | The lesson, water table, bench, notes and practice share a page controller. Count a result only on a solved board or finished round. Leave an unfinished board and it resets. Each completed lesson and catch saves independently. |
| [Whorl](../../src/game/whorl.c) | Isolated bells and energy. Round selects the initial tell. Each freed tooth changes the next one. An early cast, a bad angle, a miss and a broken guard have different consequences. Start holds the simulation. The last practice win has a separate flag. |

The lessons give up to 15 XP each. Each of three catches gives up to 20 XP through either approach. Cress gives up to 75 XP and 30 coins once. Full purses and XP caps still allow the story to finish. Rehearsals grant nothing. Use [later.c](../../src/game/later.c) for the next task, [the book](../../src/game/journal.c) for exits and Skills, and [the two prints](../../src/game/recap.c) for the recap.

## Two turns at the wheel

The [table](../../src/game/millrace.c) uses one calculation of lane and obstruction for movement, hints and the button labels. Row zero is the first one above the boat. Read that same row on both banks. The [floor](../../src/game/whorl.c) takes the first two currents at the broken wheel as Whorl’s two exposed sides. Near a wall he turns inward. A miss can add one return charge. A successful strike followed by space at the end of the rest adds 24 ticks to the next warning. The prompt tests the same reach, side, recovery and opening as the cast. All of this lives only for the bout. [Try both ways](../../tests/crosscurrent.c).

## On the road

[loop.c](../../src/game/loop.c) gives the ground gesture priority over a general suggestion once Growing is learned. Keep the existing flight, boat, diving, talk and combat priorities. Frost and Glow still use L1 with A and Y. The safe town uses cupped hands at a valve or in Hushwater. [techniques.c](../../src/game/techniques.c) owns combat windup and contact. Spell costs use ordinary regenerating mana. Lessons, repairs and sparring are free.

* **Frost.** Check range, fan, sight line and chill immunity on contact. Pay once on a hit, an unopened cold pool or Joss’s rain tub, even when the fan reaches several creatures. A cast at the tub sends the paper boat once around the ice. A miss in empty air costs nothing. The valve uses its own immediate cast. [Shared reach](../../src/game/fieldmagic.h) governs both detection and effect. Ordinary cold lasts four seconds at the valve, the narrow seal six.
* **Glow.** Light belongs to the traveler. A beacon has its own position and lifetime. A beam in the pans has a bounded pass through the grid. Glow near the valve and Frost on the pipe, in either order, hold it cold for this visit. The one-time glass and the reversible guard setting have different owners.
* **Growing.** [fieldmagic.c](../../src/game/fieldmagic.c) checks learned state, terrain, proximity and targets before spending mana. Shelter can stand alone. Long roots need a reachable susceptible foe or a valid bed. Use the position of the beacon when waking the pip. A timeout never removes a path beneath a traveler.
* **Binding.** One sky glass buys a reusable setting. A, compare, then A. Removing it clears the selection and keeps the setting. [Combat](../../src/game/combat.c) invokes guardMagic only on a held contact. It cannot trigger a second guard. A five-second recovery follows success. A chilled foe, a pool of light and protection from the next hit are separate outcomes. A practice floor uses its own recovery.

[Glasshouse](../../src/render/glasshouse.c) owns the fixed room. [Nursery](../../src/render/nursery.c) owns moving parts, field props and the floor camera. Keep the arch, boat trough, pans and valve lined up with [world fixtures](../../src/game/world.c). [Millbook](../../src/render/millbook.c) draws lessons, words, shapes and guard choices. Check every label and tell with sound off.

[Firefly](workshop.md#changing-the-bow) is a separate socket. Tuck’s Glow unlocks the order. Equipping or putting away the regular bow changes which shot can trigger it. Never give a lesson from a fitting. A shaft that started in recovery cannot light up on the way down, even if the clock has expired by then.

## Regression routes

Use [crosscurrent.c](../../tests/crosscurrent.c) with the packaged **millrace** and **odyssey** inputs. The first spars and the other completes the table. Check 129 mixes the two, including holds, pauses, cancellation, short casts, interrupted visits, immunity, blocked targets, a full pack and different guard outcomes. Check [interrupted writes](../../tests/failures.c), [earlier positions](../../tests/migration.py) and [the save matrix](../../tests/save_matrix.c). An old traveler standing inside new furniture must load on safe ground, preserving both progress and the older bank.
