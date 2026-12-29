# From an intention to a button

[Code map](../ARCHITECTURE.md) · [Review and future choices](../roadmap/whole-road.md#the-travelers-compass) · [Open reports](../KNOWN_ISSUES.md#open-travel-reports)

## What owns the answer in 1.62

1. **The traveler.** [Save](../../src/game/profile.h) owns story facts, jobs, flags, discoveries, bonds and equipment. [Journal](../../src/game/journal.c) derives a chapter’s step with `questStep`. The tracked ID can survive a detour. [Contents](../../src/game/contents.c), [board ideas](../../src/game/whatnext.c), [recaps](../../src/game/recap.c) and [Friends](../../src/game/friends.c) have their own selection and knowledge rules. Looking, learning a name, joining a party and following are different operations.
2. **The current trip.** [Atlas](../../src/game/atlas.c) changes the active pin. [World map](../../src/game/farmap.c) knows reachable stops and side notices. [Spots](../../src/game/spots.c) handles visits. [Resume](../../src/game/loop.c) reconstructs a saved flag, place, job or area. Save a notice or a Friends visit with its area to find the right person inside. A friend can instead be the reason for tracking an earlier story. Only an explicit switch displaces that reason. A local arrival holds the prompt until inspection or departure. It is transient, unlike the pin that brought you here. Ordinary pins and transient overrides do not all have the same lifetime. Recheck both sides of every cancellation and save.
3. **The next step.** Journal `goal` applies current errands, performances and boat rules. `destination` and `waypoint` share `locate`, with local crossing adjustments for the latter. [Directions](../../src/game/directions.c) owns bounded paths. [Needle](../../src/render/guidance.c) and walking lights use the route. An arrow toward a bridge and a journal naming a mill can both be right. Trace the whole handoff, including when an event ends.
4. **The action.** [Sites](../../src/game/sites.c) supplies live positions and availability. [Nearest and interact](../../src/game/story.c) arbitrate visits, facing a guided person and nearby candidates. [Loop](../../src/game/loop.c) chooses a page, computes the target and dispatches input. Check the HUD label against the single resulting action. A site in range proves neither line of sight nor completion.
5. **How much help.** `storyGuide` and `steadyTrail` apply the traveler's preference or inherit the two household settings. Keep aim, danger and rewards independent. [What was I doing?](../../src/game/contents.c) derives a note, clue and immediate action on request. [Compass](../../src/game/compass.h) checks the live prompt, including aliases and landmarks. Present the same turn on the needle. A snapshot of witnessed chapters belongs to one page draw. Never retain it across a change in play.

A manual request for lights can draw one companion's attention to a nearby, unobstructed step. [Reed or Cinder](../../src/game/friends.c) take precedence over [Sasha](../../src/game/pets.c). Use live sightlines during a pause on foot. No path search, extra saved state, automatic movement or dependence on a rendered frame.

## One step on request

[What was I doing?](../../src/game/whatnext.c) and [the input handler](../../src/game/loop.c) share the request for a walk. A finished story can still have a way out of the house. A guide choice alone must never offer a trail the player cannot start. The first light and the distance check share [lightsAlong](../../src/game/whatnext.h). Keep the local prompt visible on the last step. Check a return with the same settings after reload.

[The cottage turn](../../src/game/motion.c) rotates the assisted view on the approach from the garden. Hold the view through pin clearance. Respect free look, Steady camera and the turn away from the door. [Tests](../../tests/journal.c) cover both approaches. [Money](../../src/game/money.c) leaves the current pin alone with a full purse. The two collection directions depend on the actual outstanding amounts.

## First steps and first hit

[Prompts](../../src/render/hud.c) give way to actual business. Show the two sticks, then pause and journal on an uncommitted first walk. A close threat has its own controls. Keep the weapon in an earned technique’s instruction. A move and a confirmation together in the [title](../../src/game/shelf.c) or [pause lists](../../src/game/loop.c) should leave the new row visible for a fresh press.

[Combat](../../src/game/combat.c) remembers HP before a positive loss for 48 ticks. The brief rim uses the start of that window and respects Steady camera. The bar works without sound or the rim. Never infer damage from the travel or recovery grace timer. The two bytes fit the existing in-memory layout and expire in play. No new save state.

## Asking for an ingredient

[Read the selected requirement](../../src/game/items.c) in place. Only an explicit A on a missing good with a live source may set the site pin. Keep the chosen story, end the transaction and make no payment. Prefer available stored supplies. School and cottage consult one stock. Check the catch, the two crossings, each flower and each Field forage site with siteStands before offering a pin. Vico is a fallback for the three valley materials. A successful pin follows ordinary doorway and save rules.

## A repair inside an area

[Money](../../src/game/money.c) starts with a pure quote. The five recipes use distinct goods. Copy the traveler once per estimate, charge for keys if needed and pick the cheapest unpaid jobs until the door can open. Goods count only in the pack estimate. Once open, compare a single next job. Preview and selection do not change a pin. Only A calls followSpot.

A plain area cannot distinguish the beds from the hearth. [Saving](../../src/game/leafwing.c) pairs an unfinished job with its area even on arrival. [Continue](../../src/game/loop.c) restores the site and clears the transient save fields. [Mending](../../src/game/lodge.c) releases that target. Test a cold restart outside, standing on the job, a failed write and arriving for a different reason. [Checks](../../tests/money.c)

## A pin across sheets

[The world map](../../src/game/farmap.c) uses one derived stop for focus, badge and confirmation. A person’s present visit, a field-book search and a job each have their own owner. Re-evaluate at open. Preserve a precise destination if the player confirms the same badge. Browsing another town can still change it explicitly. A waybell trip is a separate action. [The controller checks](../../tests/discover.c) cover a changed wildlife lead and returning through a preview. No new save field.

For an unusual interior, [mapExit](../../src/render/plans.c) names the actual site. Its map position anchors the exit mark and the text describes that route. Compare the ordinary walking transition against both. [The rendering checks](../../tests/faces.py) check that six corrected marks appear at the exits.

## A friend in three places

Keep the identity that made the introduction. Resolve the location when asked.

* [mateSite and mateArea](../../src/game/housemate.c) handle the original stall, the kitchen garden, indoors and a walk. The walk wins over the clock. A moving address can leave Brindlewick, so use its current area. [Lost things](../../tests/threads.c), a [page about a person](../../tests/everybody.c), [the fair](../../tests/thursday.c), [two conversations after the ending](../../tests/news.c) and the world map must agree. Preserve the original character’s one-time claims.
* [friendPlace](../../src/game/friends.c) distinguishes home, bed, waiting outside, traveling, guarding the bell and resting before the deed. The [portrait](../../src/render/friends.c) is drawn in a furnished room. Only that picture borrows the room. Restore the traveler before drawing labels. In Notes use the invitation, hearts, daily actions, lessons and tricks the traveler actually has. Up, Down or Back clears the pose. Reading can add time to the journey log. It must never teach, pay, move or write.
* Notes and navigation are separate. Friends can request a story, an introduction or a reunion. [Finders](../../tests/pockets.c) can choose a helper for that walk, including nobody. Asking for a light may get a local response. No hidden clue is required to understand the ordinary instruction.

| Friend | Follow from a new traveler and revisit | Tests and limits |
|---|---|---|
| Reed | Len at work, a flower, the lantern, collar, nickname, treat, call or rest. Check the same rabbit by the pipes or in a basket. | [Lamp](../../tests/friends.c) · [First clues and attention](../../tests/pets.c) · [Pipes](../../tests/watchchecks.c) |
| Cinder | The egg and both answers at the bell. Hear the little voice again. Check the belfry, the nest, waiting and travel, including a grown bellwing. | [Verses, rest, mana and healing](../../tests/friends.c) · [Hear a request for light](../../tests/pets.c) |
| Sasha | Yard, bowl, lead, a search, a walk in company, the return to the gate. Leave the dog at home for the other run. | [Paws and calls](../../tests/pets.c) · [Gusts and catches](../../tests/thursday.c) · [Friends and frogs](../../tests/neighbors.c) |
| Claude and Stellum | Find sun or hearth and the brush, then the perch and nut jar. Check shoulder, dismount, home and the three tins. Claude stays home. | [Day and night](../../tests/pets.c) · [Nine poses and no second payment](../../tests/together.c) |
| Andarna | Follow the first open road to a blue flag. Return to the rock between lessons, with an empty or full purse and after Continue. | [Glass Coast](../../tests/coast.c) · [Coins and practice](../../tests/pets.c) |
| Pockets and walking companions | Keep each dye, ask for a guide or go alone, try a housemate on a walk, then change the job or reload. | [Finder groups](../../tests/pockets.c) · [Six places for two](../../tests/together.c) |
| Rowan and Rime | Revisit the first ride and flight. Check landing, a busy approach, time at the roost and the last letters. | [On the ground](../../tests/hedges.c) · [Kite and cloud](../../tests/crosswinds.c) · [Night escort](../../tests/nightpost.c) |

Check wearable pieces in the [wardrobe](../../src/game/finery.c), on the actual model and after [reload](../../tests/save_matrix.c). Use the [film](../gallery/bonds.md) for motion and [the open questions](../PLAYTESTING.md#two-hats) for unaided discovery. A scripted route can include a direction its author already knows. A sound event or ALSA open does not establish what a person heard.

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
