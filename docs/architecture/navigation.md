# From an intention to a button

[Code map](../ARCHITECTURE.md) · [Review and future choices](../roadmap/whole-road.md#the-travelers-compass) · [Open reports](../KNOWN_ISSUES.md#open-travel-reports)

## What owns the answer in 1.62

1. **The traveler.** [Save](../../src/game/profile.h) owns story facts, jobs, flags, discoveries, bonds and equipment. [Journal](../../src/game/journal.c) derives a chapter’s step with `questStep`. The tracked ID can survive a detour. [Contents](../../src/game/contents.c), [board ideas](../../src/game/whatnext.c), [recaps](../../src/game/recap.c) and [Friends](../../src/game/friends.c) have their own selection and knowledge rules. Looking, learning a name, joining a party and following are different operations.
2. **The current trip.** [Atlas](../../src/game/atlas.c) changes the active pin. [World map](../../src/game/farmap.c) knows reachable stops and side notices. [Spots](../../src/game/spots.c) handles visits. [Resume](../../src/game/loop.c) reconstructs a saved flag, place, job or area. Save a notice or a Friends visit with its area to find the right person inside. A friend can instead be the reason for tracking an earlier story. Only an explicit switch displaces that reason. A local arrival holds the prompt until inspection or departure. It is transient, unlike the pin that brought you here. Ordinary pins and transient overrides do not all have the same lifetime. Recheck both sides of every cancellation and save.
3. **The next step.** Journal `goal` applies current errands, performances and boat rules. `destination` and `waypoint` share `locate`, with local crossing adjustments for the latter. [Directions](../../src/game/directions.c) owns bounded paths. [Needle](../../src/render/guidance.c) and walking lights use the route. An arrow toward a bridge and a journal naming a mill can both be right. Trace the whole handoff, including when an event ends.
4. **The action.** [Sites](../../src/game/sites.c) supplies live positions and availability. [Nearest and interact](../../src/game/story.c) arbitrate visits, facing a guided person and nearby candidates. [Loop](../../src/game/loop.c) chooses a page, computes the target and dispatches input. Check the HUD label against the single resulting action. A site in range proves neither line of sight nor completion.
5. **How much help.** `storyGuide` and `steadyTrail` apply the traveler's preference or inherit the two household settings. Keep aim, danger and rewards independent. [What was I doing?](../../src/game/contents.c) derives a note, clue and immediate action on request. [Compass](../../src/game/compass.h) checks the live prompt, including aliases and landmarks. Present the same turn on the needle. A snapshot of witnessed chapters belongs to one page draw. Never retain it across a change in play.

A manual request for lights can draw one companion's attention to a nearby, unobstructed step. [Reed or Cinder](../../src/game/friends.c) take precedence over [Sasha](../../src/game/pets.c). Use live sightlines during a pause on foot. No path search, extra saved state, automatic movement or dependence on a rendered frame.

## A pin across sheets

[The world map](../../src/game/farmap.c) uses one derived stop for focus, badge and confirmation. A person’s present visit, a field-book search and a job each have their own owner. Re-evaluate at open. Preserve a precise destination if the player confirms the same badge. Browsing another town can still change it explicitly. A waybell trip is a separate action. [The controller checks](../../tests/discover.c) cover a changed wildlife lead and returning through a preview. No new save field.

For an unusual interior, [mapExit](../../src/render/plans.c) names the actual site. Its map position anchors the exit mark and the text describes that route. Compare the ordinary walking transition against both. [The rendering checks](../../tests/faces.py) check that six corrected marks appear at the exits.

## Check a detour

* The [controller walk](../../tests/detour.c) reads about Reed while still following Orrin. It follows the needle over a pass, asks for help, retrieves an old interest and brings two flowers to the lantern. The [field notes](../../src/game/handbook.c) keep commands available in Pause.
* [Save matrix](../../tests/save_matrix.c) reads directions on the actual recorded walks, compares prompts and inspects handoffs through doors. Set `CROWN_DIRECTIONS=1` to print the inventory locally. Report distinct stories, stages visited and returns separately. A recording proves only the branches it actually visits.
* [Forks](../../tests/forks.c) and [job checks](../../tests/jobs.c) vary position and order. A room connected to regional routing should use its available exit, even on a job in another land. Check the reachable approach from both sides. Keep an explanation for an intentional return, such as a newly seated tooth or the ticket in Osier.

[Practice](../../src/game/practice.c) derives its current gear and whether to offer Resume from the stamps and sled moves. The two beacons on the Grey Mile can override the Watchfire step for a live thread. Delivery survives reload. A manual destination still wins. Check the next actual prompt and whether the letter reached Pellen in [the walk](../../tests/watchwalk.c).

## A door can have two answers

In the [palace](../../src/game/housebook.c) the first trip to the table uses both gears. Taking the chain changes the immediate task to an optional weight. Returning to the court restores the next pipe or stair. The table unlocks a return lift. [Roads](../../src/game/roads.c) keeps a route by the stairs. [Spots](../../src/game/spots.c) names both landings explicitly because neither is the normal first step. The map and A prompt use the same live palace label. After signing, follow the lift down, then the chimney out. Reaching the bakery still leaves a stool and a meal.

## Visiting a neighbor

[One bounded choice](../../src/game/callers.c) per invitation. Check an unfinished visit in the current room, then the closest eligible door within 24 game units, then the original order across reached towns. Check at most seven, nine or eight doors. Saltwake shares Hearthvale’s map. The bell, a local approach, a visit or discovering Tide Court can introduce the first group. Blackroot’s shutters and later towns still test their own facts.

[The board](../../src/game/farmap.c) derives the words and host from that answer. A notice pin already owns a room. Restore its host, even after a nearer door appears. A finished or closed room outside the visit must stop owning guidance. A visit fulfilled by entry still needs to point across the room. Hand the host to the normal door resolver and preserve the tracked story. No saved coordinate or new flag.

[Visiting](../../src/render/hud.c) names the host only during a spontaneous arrival with guidance when the current task would point immediately outside. A local objective, a deliberate pin, the exit action or an urgent message takes priority. The town name drops below a sign when the player is in reach of a visiting door. [Tests](../../tests/discover.c) cover all 24 choices beside the door, first approach, inside, after saving at another door and after reload. [Runtime examples](../gallery/doorstep.md)

## Extend one route

Derive the immediate action and any known obstruction from the same stage, prerequisites and live availability as the actual action. Reuse the journal path for each view. Check location, floor, transport, current speaker, movement, inventory, time and changes to story or pin before reusing an answer. Keep work local and bounded. Never promote a cached position, hint string or visible row to a saved fact. See [storage](storage.md) and [capacity](capacity.md) before allocating any new preference or history.

Start with [continuity](../../tests/continuity.c), [visits](../../tests/discover.c), [walks](../../tests/signposts.c), [landings](../../tests/paving.c), [interrupted writes](../../tests/failures.c) and [bank pairs](../../tests/save_matrix.c). These are different kinds of evidence. A list of leads does not exercise every branch. For each new handoff also follow player-visible directions from an ordinary save, take a detour, reload, press the prompted button and verify the state change and next lead independently.
