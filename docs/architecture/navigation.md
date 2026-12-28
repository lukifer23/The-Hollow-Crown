# From an intention to a button

[Code map](../ARCHITECTURE.md) · [Review and future choices](../roadmap/whole-road.md#the-travelers-compass) · [Open reports](../KNOWN_ISSUES.md#open-travel-reports)

## What owns the answer in 1.61

1. **The traveler.** [Save](../../src/game/profile.h) owns story facts, jobs, flags, discoveries, bonds and equipment. [Journal](../../src/game/journal.c) derives a chapter’s step with `questStep`. The tracked ID can survive a detour. [Contents](../../src/game/contents.c), [board ideas](../../src/game/whatnext.c), [recaps](../../src/game/recap.c) and [Friends](../../src/game/friends.c) have their own selection and knowledge rules. Looking, learning a name, joining a party and following are different operations.
2. **The current trip.** [Atlas](../../src/game/atlas.c) changes the active pin. [World map](../../src/game/farmap.c) knows reachable stops and side notices. [Spots](../../src/game/spots.c) handles visits. [Resume](../../src/game/loop.c) reconstructs a saved flag, place, job or area. A saved invitation adds the notice ID so a specific visit can resume inside. Ordinary pins and transient overrides do not all have the same lifetime. Recheck both sides of every cancellation and save.
3. **The next step.** Journal `goal` applies current errands, performances and boat rules. `destination` and `waypoint` share `locate`, with local crossing adjustments for the latter. [Directions](../../src/game/directions.c) owns bounded paths. [Needle](../../src/render/guidance.c) and walking lights use the route. An arrow toward a bridge and a journal naming a mill can both be right. Trace the whole handoff, including when an event ends.
4. **The action.** [Sites](../../src/game/sites.c) supplies live positions and availability. [Nearest and interact](../../src/game/story.c) arbitrate visits, facing a guided person and nearby candidates. [Loop](../../src/game/loop.c) chooses a page, computes the target and dispatches input. Check the HUD label against the single resulting action. A site in range proves neither line of sight nor completion.
5. **How much help.** Shared settings currently combine guide and trail. Aim assistance is separate. The idea book can request lights. Individual puzzles own their hints. The four planned presentation choices and a returning-player view are still open. In particular, `nearest` reads the guide option. Check crowded prompts across settings before changing that policy.

[Practice](../../src/game/practice.c) derives its current gear and whether to offer Resume from the stamps and sled moves. The two beacons on the Grey Mile can override the Watchfire step for a live thread. Delivery survives reload. A manual destination still wins. Check the next actual prompt and whether the letter reached Pellen in [the walk](../../tests/watchwalk.c).

## A door can have two answers

In the [palace](../../src/game/housebook.c) the first trip to the table uses both gears. Taking the chain changes the immediate task to an optional weight. Returning to the court restores the next pipe or stair. The table unlocks a return lift. [Roads](../../src/game/roads.c) keeps a route by the stairs. [Spots](../../src/game/spots.c) names both landings explicitly because neither is the normal first step. The map and A prompt use the same live palace label. After signing, follow the lift down, then the chimney out. Reaching the bakery still leaves a stool and a meal.

## Extend one route

Derive the immediate action and any known obstruction from the same stage, prerequisites and live availability as the actual action. Reuse the journal path for each view. Check location, floor, transport, current speaker, movement, inventory, time and changes to story or pin before reusing an answer. Keep work local and bounded. Never promote a cached position, hint string or visible row to a saved fact. See [storage](storage.md) and [capacity](capacity.md) before allocating any new preference or history.

Start with [continuity](../../tests/continuity.c), [visits](../../tests/discover.c), [walks](../../tests/signposts.c), [landings](../../tests/paving.c), [interrupted writes](../../tests/failures.c) and [bank pairs](../../tests/save_matrix.c). These are different kinds of evidence. A list of leads does not exercise every branch. For each new handoff also follow player-visible directions from an ordinary save, take a detour, reload, press the prompted button and verify the state change and next lead independently.
